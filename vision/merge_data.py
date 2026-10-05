import pandas as pd
import os

RAW_DIR = os.path.join("vision", "data", "raw")
PROCESSED_DIR = os.path.join("vision", "data", "processed")
os.makedirs(PROCESSED_DIR, exist_ok=True)

OUTPUT_FILE = os.path.join(PROCESSED_DIR, "gestures_dataset.csv")


def merge_and_clean():
    # Lấy các file CSV cá nhân (bỏ qua file tạm data_collected.csv nếu còn sót)
    csv_files = [
        f for f in os.listdir(RAW_DIR)
        if f.startswith("data_") and f.endswith(".csv") and f != "data_collected.csv"
    ]

    if not csv_files:
        return

    dfs = []
    for fname in csv_files:
        path = os.path.join(RAW_DIR, fname)
        df = pd.read_csv(path)
        df.dropna(inplace=True)
        dfs.append(df)
        print(f"  + {fname}: {len(df)} rows")

    merged = pd.concat(dfs, ignore_index=True)
    merged.to_csv(OUTPUT_FILE, index=False)

    print(f"\nDa luu {len(merged)} dong vao: {OUTPUT_FILE}")
    print("Phan bo nhan:")
    print(merged["label"].value_counts().sort_index().to_string())


if __name__ == "__main__":
    merge_and_clean()

