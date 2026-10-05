import os
import sys
import numpy as np

# Thêm thư mục root vào path
sys.path.append(os.path.abspath(os.path.join(os.path.dirname(__file__), "..")))
from vision.utils.classifier import GestureClassifier

def test_inference():
    print("=== TEST MO HINH DUDOAN THOI GIAN THUC ===")
    classifier = GestureClassifier()

    # Matrix 21 landmarks x 3 xyz ngẫu nhiên đã qua chuẩn hóa
    dummy_features = np.random.uniform(-1.0, 1.0, size=63).tolist()

    label_id, label_name, confidence = classifier.predict_raw(dummy_features)
    print(f"Du doan thu nghiem:")
    print(f"  - Label ID   : {label_id}")
    print(f"  - Gesture Name: {label_name}")
    print(f"  - Confidence  : {confidence*100:.2f}%")
    print("\n[OK] Module GestureClassifier hoat dong tot!")

if __name__ == "__main__":
    test_inference()
