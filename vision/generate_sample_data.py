import numpy as np
import pandas as pd
import os
import sys

sys.path.append(os.path.abspath(os.path.join(os.path.dirname(__file__), "..")))
from vision.utils.normalizer import LABEL_NAMES
RAW_DIR = os.path.join("vision", "data", "raw")
os.makedirs(RAW_DIR, exist_ok=True)
def generate_base_hand_shape(label):
    coords = np.zeros((21, 3))
    coords[0] = [0.0, 0.0, 0.0]
    coords[1:5] = np.column_stack([np.linspace(0.1, 0.25, 4), np.linspace(-0.05, -0.2, 4), np.linspace(0.0, -0.05, 4)])
    coords[5:9] = np.column_stack([np.linspace(0.05, 0.1, 4), np.linspace(-0.1, -0.4, 4), np.linspace(0.0, -0.05, 4)])
    coords[9:13] = np.column_stack([np.linspace(0.0, 0.0, 4), np.linspace(-0.12, -0.45, 4), np.linspace(0.0, -0.05, 4)])
    coords[13:17] = np.column_stack([np.linspace(-0.05, -0.1, 4), np.linspace(-0.1, -0.4, 4), np.linspace(0.0, -0.05, 4)])
    coords[17:21] = np.column_stack([np.linspace(-0.1, -0.2, 4), np.linspace(-0.08, -0.35, 4), np.linspace(0.0, -0.05, 4)])
    
    if label == 0:  # STOP (nắm tay / mở tay)
        coords[5:9, 1] *= -0.3   # gập ngón trỏ
        coords[9:13, 1] *= -0.3  # gập ngón giữa
        coords[13:17, 1] *= -0.3 # gập ngón nhẫn
        coords[17:21, 1] *= -0.3 # gập ngón út
    elif label == 1:  # FORWARD (ngón trỏ chỉ lên)
        coords[9:13, 1] *= -0.3  # gập ngón giữa
        coords[13:17, 1] *= -0.3 # gập ngón nhẫn
        coords[17:21, 1] *= -0.3 # gập ngón út
    elif label == 2:  # BACKWARD (ngón trỏ chỉ xuống)
        coords[5:9, 1] *= 0.8    # ngón trỏ duỗi xuống
        coords[9:13, 1] *= -0.3
        coords[13:17, 1] *= -0.3
        coords[17:21, 1] *= -0.3
    elif label == 3:  # FORWARD_LEFT (cái + trỏ chỉ lên)
        coords[9:13, 1] *= -0.3
        coords[13:17, 1] *= -0.3
        coords[17:21, 1] *= -0.3
        coords[1:5, 0] += 0.1    # ngón cái xòe ra trái
    elif label == 4:  # FORWARD_RIGHT (trỏ + út chỉ lên)
        coords[9:13, 1] *= -0.3
        coords[13:17, 1] *= -0.3
    elif label == 5:  # BACKWARD_LEFT (cái + trỏ chỉ xuống)
        coords[5:9, 1] *= 0.8
        coords[1:5, 1] *= 0.5
        coords[9:13, 1] *= -0.3
        coords[13:17, 1] *= -0.3
        coords[17:21, 1] *= -0.3
    elif label == 6:  # BACKWARD_RIGHT (trỏ + út chỉ xuống)
        coords[5:9, 1] *= 0.8
        coords[17:21, 1] *= 0.8
        coords[9:13, 1] *= -0.3
        coords[13:17, 1] *= -0.3

    coords -= coords[0]
    max_val = np.max(np.abs(coords))
    if max_val > 0:
        coords /= max_val
    return coords.flatten()

def generate_user_data(user_name, samples_per_label=300):
    header = [f"{axis}_{i}" for i in range(21) for axis in ("x", "y", "z")] + ["label"]
    rows = []
    
    np.random.seed(hash(user_name) % (2**32))
    
    for label in LABEL_NAMES.keys():
        base_features = generate_base_hand_shape(label)
        for _ in range(samples_per_label):
            noise = np.random.normal(0, 0.035, size=base_features.shape)
            features = base_features + noise
            rows.append(list(features) + [label])
            
    df = pd.DataFrame(rows, columns=header)
    filepath = os.path.join(RAW_DIR, f"data_{user_name}.csv")
    df.to_csv(filepath, index=False)
    print(f"Da tao du lieu giam dinh cho {user_name}: {len(df)} dong -> {filepath}")

if __name__ == "__main__":
    print("Tao du lieu mau thu nghiem")
    generate_user_data("hung", 400)
    generate_user_data("huy", 350)
    generate_user_data("duong", 450)
    print("\nTao du lieu done")
