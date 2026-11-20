import os
import sys
import time
import math
import json
import socket
from collections import deque

import cv2
import mediapipe as mp

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
if ROOT not in sys.path:
    sys.path.append(ROOT)

try:
    from utils.classifier import GestureClassifier
    from utils.normalizer import LABEL_NAMES
except ImportError:
    from vision.utils.classifier import GestureClassifier
    from vision.utils.normalizer import LABEL_NAMES

try:
    from gateway.Script_Gateway_Bridge import send_data_to_car_and_server
    from gateway.dashboard_state import add_event, update_status
except ImportError:
    send_data_to_car_and_server = None
    add_event = None
    update_status = None


CALIBRATE_MODE = False
DEBUG_PRINT_STATE = False
DEFAULT_SPD = 50

CAMERA_INDEX = 0

PINCH_MIN = 0.1
PINCH_MAX = 1.60
PINCH_EMA_ALPHA = 0.40
MISSING_FRAMES_TOL = 3

DIR_WINDOW = 5
DIR_MIN_VOTES = 4
DIR_MIN_CONF = 0.60
HAND_RESET_FRAMES = 3

HANDEDNESS_MIN_SCORE = 0.70


class ScalarEMA:
    def __init__(self, alpha=0.4):
        self.alpha = alpha
        self.value = None

    def update(self, x):
        if x is None:
            return self.value
        if self.value is None:
            self.value = x
        else:
            self.value = self.alpha * x + (1 - self.alpha) * self.value
        return self.value

    def reset(self):
        self.value = None


class SpeedController:
    def __init__(self, pinch_min, pinch_max, alpha, missing_tol=MISSING_FRAMES_TOL):
        self.pinch_min = pinch_min
        self.pinch_max = pinch_max
        self.ema = ScalarEMA(alpha)
        self.missing_tol = missing_tol
        self.missing_count = 0
        self.last_spd = 0

    @staticmethod
    def pinch_ratio(landmarks, aspect=1.0):
        if landmarks is None or len(landmarks) < 21:
            return None
        t, i = landmarks[4], landmarks[8]
        w, m = landmarks[0], landmarks[9]

        dx_p, dy_p = (t.x - i.x) * aspect, (t.y - i.y)
        dx_m, dy_m = (w.x - m.x) * aspect, (w.y - m.y)

        pinch = math.hypot(dx_p, dy_p)
        palm = math.hypot(dx_m, dy_m)
        if palm < 1e-6:
            return None
        return pinch / palm

    def map_speed(self, ratio):
        if ratio is None or ratio <= self.pinch_min:
            return 0
        if ratio >= self.pinch_max:
            return 100
        t = (ratio - self.pinch_min) / (self.pinch_max - self.pinch_min)
        if t < 0.3:
            return int(round((t / 0.3) * 25))
        if t < 0.7:
            return int(round(25 + ((t - 0.3) / 0.4) * 45))
        return int(round(70 + ((t - 0.7) / 0.3) * 30))

    def update(self, landmarks, aspect=1.0):
        if landmarks is None:
            self.missing_count += 1
            if self.missing_count >= self.missing_tol:
                self.ema.reset()
                self.last_spd = 0
            return self.last_spd

        self.missing_count = 0
        r = self.ema.update(self.pinch_ratio(landmarks, aspect))
        self.last_spd = self.map_speed(r)
        return self.last_spd

    def current_ratio(self):
        return self.ema.value


class GestureDebouncer:
    def __init__(self, window=5, min_votes=4, min_conf=0.6):
        self.window = window
        self.min_votes = min_votes
        self.min_conf = min_conf
        self.buffer = deque(maxlen=window)
        self.label = 0
        self.conf = 0.0

    def update(self, label, confidence):
        self.buffer.append(label if confidence >= self.min_conf else None)
        valid = [x for x in self.buffer if x is not None]
        if len(valid) < self.min_votes:
            return self.label, self.conf
        counts = {}
        for x in valid:
            counts[x] = counts.get(x, 0) + 1
        best, n = max(counts.items(), key=lambda kv: kv[1])
        if n >= self.min_votes:
            self.label, self.conf = best, n / len(valid)
        return self.label, self.conf

    def reset(self):
        self.buffer.clear()
        self.label, self.conf = 0, 0.0


def split_hands(results):
    if not results.multi_hand_landmarks or not results.multi_handedness:
        return None, None
    right, left = None, None
    for hlm, hd in zip(results.multi_hand_landmarks, results.multi_handedness):
        if hd.classification[0].score < HANDEDNESS_MIN_SCORE:
            continue
        if hd.classification[0].label == "Right":
            right = hlm.landmark
        else:
            left = hlm.landmark
    return right, left


def run():
    classifier = GestureClassifier()
    speed_ctrl = SpeedController(PINCH_MIN, PINCH_MAX, PINCH_EMA_ALPHA)
    debouncer = GestureDebouncer(DIR_WINDOW, DIR_MIN_VOTES, DIR_MIN_CONF)
    right_missing = 0
    spd_out = 0.0

    last_send_time = 0.0
    last_gesture = None
    udp_sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    UDP_TARGET = ("127.0.0.1", 5005)

    mp_hands = mp.solutions.hands
    mp_draw = mp.solutions.drawing_utils
    hands = mp_hands.Hands(
        static_image_mode=False,
        max_num_hands=2,
        min_detection_confidence=0.7,
        min_tracking_confidence=0.7,
    )

    cap = cv2.VideoCapture(CAMERA_INDEX)
    if not cap.isOpened():
        print(f"[!] Không mở được camera {CAMERA_INDEX}")
        return

    try:
        while cap.isOpened():
            ok, frame = cap.read()
            if not ok:
                break

            frame = cv2.flip(frame, 1)
            h, w = frame.shape[:2]
            aspect = w / h if h else 1.0

            rgb = cv2.cvtColor(frame, cv2.COLOR_BGR2RGB)
            results = hands.process(rgb)
            right_lms, left_lms = split_hands(results)

            # --- DIRECTION ---
            if right_lms is None:
                right_missing += 1
                if right_missing >= HAND_RESET_FRAMES:
                    debouncer.reset() # Reset debouncer sẽ tự động ép dir_label về 0
                dir_label, dir_conf = debouncer.label, debouncer.conf
            else:
                right_missing = 0
                label_id, _, conf = classifier.predict(right_lms)
                dir_label, dir_conf = debouncer.update(label_id, conf)

            # --- SPEED LOGIC ---
            pinch_r = None
            
            if right_lms is None:
                # Mất dấu tay -> Không ép spd_out = 0 ngay, để debouncer xử lý
                speed_ctrl.ema.reset()
            else:
                if dir_label == 0:
                    # Cử chỉ STOP: Giảm dần đều về 0
                    speed_ctrl.ema.reset()
                    if spd_out > 0:
                        spd_out = max(0, spd_out - 5)
                else:
                    # Cử chỉ di chuyển bình thường
                    if left_lms is None:
                        speed_ctrl.ema.reset()
                        if spd_out < DEFAULT_SPD:
                            spd_out = min(DEFAULT_SPD, spd_out + 3)
                        elif spd_out > DEFAULT_SPD:
                            spd_out = max(DEFAULT_SPD, spd_out - 3)
                    else:
                        spd_out = speed_ctrl.update(left_lms, aspect=aspect)
                        pinch_r = speed_ctrl.current_ratio()

            # Nếu mất dấu tay phải hoàn toàn, debouncer sẽ reset dir_label về 0
            # Dòng dưới đây đảm bảo nếu mất tay, vòng lặp sau nó vẫn giảm dần
            if right_missing >= HAND_RESET_FRAMES and spd_out > 0:
                spd_out = max(0, spd_out - 5)

            if CALIBRATE_MODE:
                dir_label, dir_conf, spd_out = 0, 0.0, 0
                if pinch_r is not None:
                    print(f"pinch_ratio={pinch_r:.4f}  [MIN={PINCH_MIN}, MAX={PINCH_MAX}]")

            if DEBUG_PRINT_STATE:
                print(f"dir={dir_label} spd={spd_out}")

            if results.multi_hand_landmarks:
                for hlm in results.multi_hand_landmarks:
                    mp_draw.draw_landmarks(frame, hlm, mp_hands.HAND_CONNECTIONS)

            if left_lms is not None:
                t, i = left_lms[4], left_lms[8]
                pt1 = (int(t.x * w), int(t.y * h))
                pt2 = (int(i.x * w), int(i.y * h))
                cv2.line(frame, pt1, pt2, (255, 0, 0), 3)
                cv2.circle(frame, pt1, 9, (0, 255, 255), -1)
                cv2.circle(frame, pt2, 9, (0, 255, 255), -1)

            dir_name = LABEL_NAMES.get(dir_label, "?")
            cv2.putText(
                frame,
                f"DIR [{dir_label}] {dir_name} ({dir_conf*100:.0f}%)",
                (10, 35),
                cv2.FONT_HERSHEY_SIMPLEX,
                0.75,
                (0, 220, 0) if right_lms else (0, 80, 180),
                2,
            )

            pinch_str = f"{pinch_r:.2f}" if pinch_r is not None else "None"
            cv2.putText(
                frame,
                f"SPD {spd_out}%  pinch={pinch_str}",
                (10, 70),
                cv2.FONT_HERSHEY_SIMPLEX,
                0.7,
                (0, 220, 0) if left_lms else (0, 80, 180),
                2,
            )
            
            try:
                udp_data = json.dumps({"dir": int(dir_label), "spd": int(spd_out)}).encode()
                udp_sock.sendto(udp_data, UDP_TARGET)
            except Exception:
                pass

            now = time.time()
            if dir_name != last_gesture or (now - last_send_time) >= 0.25:
                if send_data_to_car_and_server:
                    try:
                        send_data_to_car_and_server(dir_name, spd_out)
                    except Exception:
                        pass
                if update_status:
                    try:
                        update_status(gesture=dir_name, speed=spd_out, mqtt="OK")
                    except Exception:
                        pass
                if add_event and dir_name != last_gesture:
                    try:
                        add_event("INFO", f"Gesture detected: {dir_name} | speed={spd_out}")
                    except Exception:
                        pass
                last_gesture = dir_name
                last_send_time = now

            cv2.imshow("Smart Car Control - q: quit", frame)
            if cv2.waitKey(1) & 0xFF == ord('q'):
                break

    finally:
        cap.release()
        cv2.destroyAllWindows()
        hands.close()


if __name__ == "__main__":
    run()