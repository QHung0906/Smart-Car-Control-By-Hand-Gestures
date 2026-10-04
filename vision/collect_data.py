import cv2
import mediapipe as mp
import csv
import os
from utils.normalizer import normalize_landmarks, LABEL_NAMES

RAW_DIR = os.path.join("vision", "data", "raw")
os.makedirs(RAW_DIR, exist_ok=True)

OUTPUT_FILE = os.path.join(RAW_DIR, "data_collected.csv")
HEADER = [f"{axis}_{i}" for i in range(21) for axis in ("x", "y", "z")] + ["label"]


def ensure_header(filepath: str):
    if not os.path.exists(filepath):
        with open(filepath, "w", newline="") as f:
            csv.writer(f).writerow(HEADER)


def load_existing_counts(filepath: str):
    counts = {k: 0 for k in LABEL_NAMES}
    if os.path.exists(filepath):
        try:
            with open(filepath, "r", newline="") as f:
                reader = csv.reader(f)
                next(reader, None)  # Bỏ qua header
                for row in reader:
                    if row and len(row) == len(HEADER):
                        label = int(row[-1])
                        if label in counts:
                            counts[label] += 1
        except Exception:
            pass
    return counts


def collect():
    ensure_header(OUTPUT_FILE)

    mp_hands = mp.solutions.hands
    mp_draw = mp.solutions.drawing_utils
    hands = mp_hands.Hands(static_image_mode=False, max_num_hands=1,
                           min_detection_confidence=0.7, min_tracking_confidence=0.6)

    cap = cv2.VideoCapture(0)
    counts = load_existing_counts(OUTPUT_FILE)


    with open(OUTPUT_FILE, "a", newline="") as f:
        writer = csv.writer(f)

        while cap.isOpened():
            ret, frame = cap.read()
            if not ret:
                break

            frame = cv2.flip(frame, 1)
            rgb = cv2.cvtColor(frame, cv2.COLOR_BGR2RGB)
            results = hands.process(rgb)

            landmarks = None
            if results.multi_hand_landmarks:
                for lm in results.multi_hand_landmarks:
                    mp_draw.draw_landmarks(frame, lm, mp_hands.HAND_CONNECTIONS)
                landmarks = results.multi_hand_landmarks[0].landmark

            for i, name in LABEL_NAMES.items():
                cv2.putText(frame, f"[{i}] {name}: {counts[i]}",
                            (10, 30 + i * 24), cv2.FONT_HERSHEY_SIMPLEX, 0.52, (220, 220, 0), 1)

            cv2.imshow("Collect Data | Hold 0-6 | Q to quit", frame)
            key = cv2.waitKey(1) & 0xFF

            if key == ord('q'):
                break

            if ord('0') <= key <= ord('6') and landmarks is not None:
                label = key - ord('0')
                row = normalize_landmarks(landmarks) + [label]
                writer.writerow(row)
                counts[label] += 1

    cap.release()
    cv2.destroyAllWindows()
    print("\nFinal counts:")
    for k, v in counts.items():
        print(f"  [{k}] {LABEL_NAMES[k]}: {v} samples")

if __name__ == "__main__":
    collect()
