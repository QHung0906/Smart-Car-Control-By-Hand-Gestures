import logging
import os
import joblib
import json
import numpy as np
from .normalizer import normalize_landmarks, LABEL_NAMES

logger = logging.getLogger("smartcar.classifier")

BASE_DIR = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", ".."))
DEFAULT_MODEL_PATH = os.path.join(BASE_DIR, "vision", "models", "gesture_classifier.pkl")
DEFAULT_META_PATH = os.path.join(BASE_DIR, "vision", "models", "model_metadata.json")


class GestureClassifier:
    """Wrapper class nạp mô hình đã train và thực hiện dự đoán thời gian thực từ webcam."""

    def __init__(self, model_path=DEFAULT_MODEL_PATH, metadata_path=DEFAULT_META_PATH):
        if not os.path.exists(model_path):
            raise FileNotFoundError(
                f"Khong tim thay file mo hinh: {model_path}. Vui long chay 'python vision/train.py' truoc!"
            )
        
        self.model = joblib.load(model_path)
        self.metadata = {}
        if os.path.exists(metadata_path):
            with open(metadata_path, "r", encoding="utf-8") as f:
                self.metadata = json.load(f)
        
        self.model_name = self.metadata.get("model_name", "Unknown Model")
        logger.info("Loaded gesture model: %s", self.model_name)

    def predict(self, landmarks):
        """
        Nhận vào danh sách 21 điểm mốc (MediaPipe landmarks object).
        Trả về: (label_id, label_name, confidence_score)
        """
        features = normalize_landmarks(landmarks)
        return self.predict_raw(features)

    def predict_raw(self, features_63):
        """
        Nhận vào list/array 63 giá trị tọa độ đã qua chuẩn hóa.
        Trả về: (label_id, label_name, confidence_score)
        """
        X = np.array(features_63).reshape(1, -1)
        pred_label = int(self.model.predict(X)[0])
        label_name = LABEL_NAMES.get(pred_label, "UNKNOWN")

        confidence = 1.0
        if hasattr(self.model, "predict_proba"):
            probs = self.model.predict_proba(X)[0]
            confidence = float(np.max(probs))

        return pred_label, label_name, confidence
