import os
import sys
import time
import cv2
import mediapipe as mp

from dashboard_state import add_event, update_status

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
if ROOT not in sys.path:
    sys.path.append(ROOT)

from vision.utils.classifier import GestureClassifier
from firmware.src.Script_Gateway_Bridge import send_data_to_car_and_server

SPEED_MAP = {
    "STOP": 0,
    "FORWARD": 80,
    "BACKWARD": 60,
    "FORWARD_LEFT": 50,
    "FORWARD_RIGHT": 50,
    "BACKWARD_LEFT": 40,
    "BACKWARD_RIGHT": 40,
}


def run_live_control():
    print("[INFO] Khởi động vòng lặp MediaPipe để điều khiển xe...")

    classifier = GestureClassifier()

    mp_hands = mp.solutions.hands
    hands = mp_hands.Hands(
        static_image_mode=False,
        max_num_hands=1,
        min_detection_confidence=0.7,
        min_tracking_confidence=0.6,
    )

    cap = cv2.VideoCapture(0)
    if not cap.isOpened():
        raise RuntimeError("Không thể mở webcam. Kiểm tra camera.")

    last_send_time = 0.0
    last_gesture = None

    while cap.isOpened():
        ret, frame = cap.read()
        if not ret:
            break

        frame = cv2.flip(frame, 1)
        rgb = cv2.cvtColor(frame, cv2.COLOR_BGR2RGB)
        results = hands.process(rgb)

        if results.multi_hand_landmarks:
            landmarks = results.multi_hand_landmarks[0].landmark
            label_id, label_name, confidence = classifier.predict(landmarks)
            gesture_name = str(label_name).upper()
            speed = SPEED_MAP.get(gesture_name, 0)

            now = time.time()
            if gesture_name != last_gesture or (now - last_send_time) >= 0.25:
                send_data_to_car_and_server(gesture_name, speed)
                update_status(gesture=gesture_name, speed=speed, mqtt="OK")
                add_event("INFO", f"Gesture detected: {gesture_name} | speed={speed}")
                last_gesture = gesture_name
                last_send_time = now

            cv2.putText(
                frame,
                f"{gesture_name} ({confidence:.2f})",
                (20, 60),
                cv2.FONT_HERSHEY_SIMPLEX,
                0.8,
                (0, 255, 0),
                2,
            )
        else:
            if last_gesture != "NO_HAND":
                update_status(gesture="NO_HAND", speed=0, mqtt="OK")
                add_event("WARNING", "No hand detected, sending STOP")
                send_data_to_car_and_server("STOP", 0)
                last_gesture = "NO_HAND"
            cv2.putText(
                frame,
                "No hand detected",
                (20, 60),
                cv2.FONT_HERSHEY_SIMPLEX,
                0.8,
                (0, 0, 255),
                2,
            )

        cv2.imshow("Gesture Car Control - Live", frame)
        key = cv2.waitKey(1) & 0xFF
        if key == ord('q'):
            break

    cap.release()
    cv2.destroyAllWindows()
    print("[INFO] Dừng vòng lặp MediaPipe.")


if __name__ == "__main__":
    run_live_control()
