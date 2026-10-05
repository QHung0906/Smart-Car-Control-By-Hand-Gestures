"""
Script Huấn luyện, So sánh chọn mô hình và Phân tích Confusion Matrix
cho dự án Smart Car Control By Hand Gestures.

Nhiệm vụ:
1. Load dataset tọa độ chuẩn hóa gestures_dataset.csv (63 features: 21 landmarks x 3 xyz).
2. Huấn luyện & So sánh 5 mô hình ML phổ biến:
   - Random Forest (RF)
   - Support Vector Machine (SVM RBF)
   - Multi-Layer Perceptron (MLP Neural Net)
   - K-Nearest Neighbors (KNN)
   - Hist Gradient Boosting (GBM)
3. Đánh giá các chỉ số: Train Acc, Test Acc, Precision, Recall, Macro F1, 5-Fold CV Score, Inference Latency (ms).
4. Tự động chọn mô hình tối ưu nhất và lưu vào vision/models/gesture_classifier.pkl.
5. Vẽ & xuất hình ảnh Confusion Matrix (vision/models/confusion_matrix.png).
6. Phân tích chẩn đoán độ mất cân bằng dataset & các cặp nhãn dễ bị nhận diện nhầm.
"""

import os
import sys
import time
import json
import joblib
import numpy as np
import pandas as pd
import matplotlib.pyplot as plt

if hasattr(sys.stdout, "reconfigure"):
    try:
        sys.stdout.reconfigure(encoding="utf-8")
    except Exception:
        pass

from sklearn.model_selection import train_test_split, cross_val_score, StratifiedKFold
from sklearn.metrics import accuracy_score, precision_score, recall_score, f1_score, confusion_matrix, classification_report
from sklearn.ensemble import RandomForestClassifier, HistGradientBoostingClassifier
from sklearn.svm import SVC
from sklearn.neural_network import MLPClassifier
from sklearn.neighbors import KNeighborsClassifier

# Import nhãn từ utils
sys.path.append(os.path.abspath(os.path.join(os.path.dirname(__file__), "..")))
from vision.utils.normalizer import LABEL_NAMES

DATA_PATH = os.path.join("vision", "data", "processed", "gestures_dataset.csv")
MODEL_DIR = os.path.join("vision", "models")
os.makedirs(MODEL_DIR, exist_ok=True)

MODEL_SAVE_PATH = os.path.join(MODEL_DIR, "gesture_classifier.pkl")
METADATA_SAVE_PATH = os.path.join(MODEL_DIR, "model_metadata.json")
CONFUSION_MATRIX_PATH = os.path.join(MODEL_DIR, "confusion_matrix.png")
COMPARISON_REPORT_PATH = os.path.join(MODEL_DIR, "model_comparison.json")


def load_and_validate_dataset():
    """Kiểm tra và nạp tập dữ liệu."""
    if not os.path.exists(DATA_PATH):
        print(f"[X] Khong tim thấy dataset tai: {DATA_PATH}")
        print("    Vui long chay 'python vision/merge_data.py' hoac 'python vision/generate_sample_data.py' truoc!")
        sys.exit(1)

    df = pd.read_csv(DATA_PATH)
    print(f"[+] Da nap dataset thành cong: {df.shape[0]} mau, {df.shape[1]} cot.")

    feature_cols = [col for col in df.columns if col != "label"]
    if len(feature_cols) != 63:
        print(f"[!] Canh bao: So luong dac trung ({len(feature_cols)}) khong bang 63 (21 landmarks x 3 coordinates).")

    X = df[feature_cols].values
    y = df["label"].values

    return X, y, feature_cols


def analyze_dataset_balance(y):
    """Phân tích mức độ cân bằng của Dataset."""
    unique_labels, counts = np.unique(y, return_counts=True)
    total_samples = len(y)

    print("\n" + "=" * 60)
    print(" 📊 THONG KE PHAN BO DATASET ")
    print("=" * 60)
    for label, count in zip(unique_labels, counts):
        name = LABEL_NAMES.get(label, f"Label_{label}")
        pct = (count / total_samples) * 100
        print(f"  Nhan [{label}] {name:<18}: {count:>5} mau ({pct:>5.1f}%)")

    max_count = np.max(counts)
    min_count = np.min(counts)
    imbalance_ratio = max_count / min_count if min_count > 0 else float("inf")

    print("-" * 60)
    print(f"  -> Tong so mau: {total_samples}")
    print(f"  -> Imbalance Ratio (Max/Min): {imbalance_ratio:.2f}")

    if imbalance_ratio > 1.5:
        print("  ⚠️  [DANH GIA]: Dataset dang bi MAT CAN BANG (Imbalance Ratio > 1.5).")
        print("      Mo hinh co the bi thien vi nghieng ve cac nhãn co nhieu mau hon!")
    else:
        print("  ✅ [DANH GIA]: Dataset PHAN BO DEU & CAN BANG tot!")

    return imbalance_ratio, counts



def benchmark_models(X_train, X_test, y_train, y_test):
    """Huấn luyện và so sánh các mô hình Machine Learning."""
    models = {
        "Random Forest": RandomForestClassifier(n_estimators=100, max_depth=15, random_state=42, n_jobs=-1),
        "SVM (RBF)": SVC(kernel="rbf", C=1.5, probability=False, random_state=42),
        "MLP (Neural Net)": MLPClassifier(hidden_layer_sizes=(64, 32), max_iter=200, early_stopping=True, random_state=42),
        "KNN": KNeighborsClassifier(n_neighbors=5, weights="distance", n_jobs=-1),
        "Hist Gradient Boosting": HistGradientBoostingClassifier(random_state=42)
    }

    results = {}
    best_model_name = None
    best_f1_score = -1.0
    best_model_obj = None

    print("\n" + "=" * 80)
    print(f"{'MO HINH':<24} | {'TRAIN ACC':<10} | {'TEST ACC':<9} | {'F1-SCORE':<9} | {'5-CV MEAN':<10} | {'LATENCY (ms)':<12}")
    print("=" * 80)

    cv_strat = StratifiedKFold(n_splits=5, shuffle=True, random_state=42)
    
    # Subsample cho Cross Validation (500 mẫu) để đạt tốc độ tức thì
    cv_subsample_len = min(500, len(X_train))
    X_cv = X_train[:cv_subsample_len]
    y_cv = y_train[:cv_subsample_len]

    for name, model in models.items():
        # Train model trên toàn bộ tập train
        t0 = time.time()
        model.fit(X_train, y_train)
        train_time = time.time() - t0

        # Predict train & test
        y_train_pred = model.predict(X_train)
        y_test_pred = model.predict(X_test)

        train_acc = accuracy_score(y_train, y_train_pred)
        test_acc = accuracy_score(y_test, y_test_pred)
        precision = precision_score(y_test, y_test_pred, average="macro", zero_division=0)
        recall = recall_score(y_test, y_test_pred, average="macro", zero_division=0)
        f1 = f1_score(y_test, y_test_pred, average="macro", zero_division=0)

        # Fast 5-Fold Cross Validation
        cv_scores = cross_val_score(model, X_cv, y_cv, cv=cv_strat, scoring="f1_macro", n_jobs=1)
        cv_mean = cv_scores.mean()
        cv_std = cv_scores.std()

        # Measure inference latency (predict sample batch)
        sample_batch = X_test[:min(500, len(X_test))]
        t_infer_start = time.time()
        for _ in range(2):
            model.predict(sample_batch)
        infer_latency_ms = ((time.time() - t_infer_start) / (len(sample_batch) * 2)) * 1000.0

        results[name] = {
            "train_acc": float(train_acc),
            "test_acc": float(test_acc),
            "precision": float(precision),
            "recall": float(recall),
            "f1_score": float(f1),
            "cv_mean": float(cv_mean),
            "cv_std": float(cv_std),
            "latency_ms": float(infer_latency_ms),
            "train_time_s": float(train_time)
        }

        print(f"{name:<24} | {train_acc*100:>9.2f}% | {test_acc*100:>8.2f}% | {f1*100:>8.2f}% | {cv_mean*100:>5.2f}±{cv_std*100:<3.1f}% | {infer_latency_ms:>10.4f} ms")

        # Tiêu chuẩn chọn mô hình tốt nhất: F1-score cao nhất
        if f1 > best_f1_score:
            best_f1_score = f1
            best_model_name = name
            best_model_obj = model

    print("=" * 80)
    print(f"\n[+] MO HINH TOT NHAT DUOC CHON: [{best_model_name}] (Macro F1: {best_f1_score*100:.2f}%)")

    # Nếu mô hình tốt nhất là SVC, refit với probability=True để phục vụ predict_proba
    if isinstance(best_model_obj, SVC):
        best_model_obj = SVC(kernel="rbf", C=1.5, probability=True, random_state=42)
        best_model_obj.fit(X_train, y_train)

    return results, best_model_name, best_model_obj




def plot_and_save_confusion_matrix(y_true, y_pred, model_name, test_acc):
    """Vẽ và xuất hình ảnh Confusion Matrix trực quan nâng cao."""
    labels_sorted = sorted(list(LABEL_NAMES.keys()))
    target_names = [LABEL_NAMES[i] for i in labels_sorted]

    cm = confusion_matrix(y_true, y_pred, labels=labels_sorted)
    cm_norm = cm.astype('float') / cm.sum(axis=1)[:, np.newaxis]
    cm_norm = np.nan_to_num(cm_norm) # Tránh chia cho 0 nếu class trống

    fig, ax = plt.subplots(figsize=(10, 8), dpi=150)
    im = ax.imshow(cm, interpolation='nearest', cmap=plt.cm.Blues)

    ax.figure.colorbar(im, ax=ax)
    ax.set(xticks=np.arange(cm.shape[1]),
           yticks=np.arange(cm.shape[0]),
           xticklabels=target_names, yticklabels=target_names,
           title=f"Confusion Matrix - {model_name}\nTest Accuracy: {test_acc*100:.2f}%",
           ylabel="Nhãn thực tế (True Label)",
           xlabel="Nhãn dự đoán (Predicted Label)")

    plt.setp(ax.get_xticklabels(), rotation=45, ha="right", rotation_mode="anchor")

    # Hiển thị số lượng mẫu và phần trăm trong từng ô
    thresh = cm.max() / 2.0
    for i in range(cm.shape[0]):
        for j in range(cm.shape[1]):
            count = cm[i, j]
            pct = cm_norm[i, j] * 100
            text_str = f"{count}\n({pct:.1f}%)" if count > 0 else "0"
            ax.text(j, i, text_str,
                    ha="center", va="center",
                    color="white" if cm[i, j] > thresh else "black",
                    fontsize=9, fontweight="bold" if i == j else "normal")

    fig.tight_layout()
    plt.savefig(CONFUSION_MATRIX_PATH)
    plt.close()
    print(f"[+] Da luu bieu do Confusion Matrix tai: {CONFUSION_MATRIX_PATH}")

    return cm, cm_norm


def diagnose_misclassifications(cm, cm_norm, y_test, y_pred):
    """Chẩn đoán chi tiết các nhầm lẫn cử chỉ & gợi ý khắc phục."""
    labels_sorted = sorted(list(LABEL_NAMES.keys()))
    print("\n" + "=" * 60)
    print(" 🔍 CHAN DOAN NHAM LAN CU CHI & GOI Y KHAC PHUC ")
    print("=" * 60)

    misclassified_pairs = []

    for i, true_label in enumerate(labels_sorted):
        for j, pred_label in enumerate(labels_sorted):
            if i != j and cm[i, j] > 0:
                true_name = LABEL_NAMES[true_label]
                pred_name = LABEL_NAMES[pred_label]
                count = cm[i, j]
                pct = cm_norm[i, j] * 100
                misclassified_pairs.append((true_name, pred_name, count, pct))

    # Sắp xếp các cặp nhầm lẫn nhiều nhất lên đầu
    misclassified_pairs.sort(key=lambda x: x[3], reverse=True)

    if not misclassified_pairs:
        print("  🎉 CHUC MUNG! Khong co mau nao bi nhan diện nham trong tap test!")
    else:
        print(f"  ⚠️  Phat hien {len(misclassified_pairs)} cap nhan bi nhan dien nham:")
        for true_n, pred_n, count, pct in misclassified_pairs[:5]: # Top 5 cặp nhầm
            print(f"     - Nhan thuc [{true_n}] bi doan nham thanh [{pred_n}]: {count} mau ({pct:.1f}%)")

        print("\n  💡 GOI Y KHAC PHUC DANG KEO (DATASET & MODEL):")
        print("     1. Neu cu chi nghieng trai/phai (FORWARD_LEFT / FORWARD_RIGHT) bi nham voi FORWARD:")
        print("        -> Thu thu thap them mau voi goc nghieng co tay ro rang hon (15-30 độ).")
        print("     2. Neu nhan STOP bi nham lan voi cac nhan huong di:")
        print("        -> Thu thap them du 3 bien the nhan 0 (nam tay, ngón cai+út, tay mo) cho tat ca thanh vien.")
        print("     3. Neu dataset bi mat can bang giua cac thanh vien:")
        print("        -> Huong dan cac thanh vien dung script collect_data.py va giu phim deu cho moi nhan (~400-500 mau).")

    print("-" * 60)


def main():
    print("=" * 60)
    print(" 🚀 CHUONG TRINH HUAN LUYEN & SO SANH MO HINH NHAN DIEN CU CHI ")
    print("=" * 60)

    # 1. Load data
    X, y, feature_cols = load_and_validate_dataset()

    # 2. Imbalance check
    imbalance_ratio, counts = analyze_dataset_balance(y)

    # 3. Train / Test split (80% train, 20% test with stratification)
    X_train, X_test, y_train, y_test = train_test_split(
        X, y, test_size=0.2, random_state=42, stratify=y
    )

    # 4. Benchmark models
    results, best_model_name, best_model_obj = benchmark_models(X_train, X_test, y_train, y_test)

    # 5. Evaluate best model detailed
    y_pred = best_model_obj.predict(X_test)
    test_acc = accuracy_score(y_test, y_pred)

    print("\n" + "=" * 60)
    print(f" 📋 BAO CAO CHI TIET (CLASSIFICATION REPORT) - {best_model_name}")
    print("=" * 60)
    target_names = [LABEL_NAMES[i] for i in sorted(list(LABEL_NAMES.keys()))]
    print(classification_report(y_test, y_pred, target_names=target_names, digits=4))

    # 6. Confusion matrix & plot
    cm, cm_norm = plot_and_save_confusion_matrix(y_test, y_pred, best_model_name, test_acc)

    # 7. Diagnose misclassifications
    diagnose_misclassifications(cm, cm_norm, y_test, y_pred)

    # 8. Save model and metadata
    joblib.dump(best_model_obj, MODEL_SAVE_PATH)
    print(f"[+] Da luu trọng so mo hinh tot nhat tai: {MODEL_SAVE_PATH}")

    metadata = {
        "model_name": best_model_name,
        "test_accuracy": float(test_acc),
        "f1_score_macro": float(results[best_model_name]["f1_score"]),
        "imbalance_ratio": float(imbalance_ratio),
        "num_features": len(feature_cols),
        "label_map": {str(k): v for k, v in LABEL_NAMES.items()},
        "all_model_results": results
    }

    with open(METADATA_SAVE_PATH, "w", encoding="utf-8") as f:
        json.dump(metadata, f, indent=4, ensure_ascii=False)
    print(f"[+] Da luu metadata mo hinh tai: {METADATA_SAVE_PATH}")

    with open(COMPARISON_REPORT_PATH, "w", encoding="utf-8") as f:
        json.dump(results, f, indent=4)
    print(f"[+] Da luu ket qua so sanh mo hinh tai: {COMPARISON_REPORT_PATH}")

    print("\n" + "=" * 60)
    print(" ✨ HOAN THANH QUA TRINH TRAIN & SO SANH MO HINH! ✨")
    print("=" * 60)


if __name__ == "__main__":
    main()
