"""Remove samples of specific labels from the collected dataset.

Usage:
    python vision/reset_label.py 1        # delete all FORWARD samples
    python vision/reset_label.py 1 2      # delete FORWARD and BACKWARD samples
    python vision/reset_label.py all      # delete everything (keep header)
"""
import csv
import os
import shutil
import sys

from utils.normalizer import LABEL_NAMES

DATA_FILE = os.path.join("vision", "data", "raw", "data_collected.csv")


def main():
    if len(sys.argv) < 2:
        print(__doc__)
        for k, v in LABEL_NAMES.items():
            print(f"  {k} = {v}")
        return

    if not os.path.exists(DATA_FILE):
        print(f"Not found: {DATA_FILE}")
        return

    with open(DATA_FILE, newline="") as f:
        rows = list(csv.reader(f))
    header, data = rows[0], rows[1:]

    if sys.argv[1].lower() == "all":
        targets = {str(k) for k in LABEL_NAMES}
    else:
        targets = set(sys.argv[1:])

    shutil.copy(DATA_FILE, DATA_FILE + ".bak")  # backup before modifying

    kept = [r for r in data if r and r[-1] not in targets]
    removed = len(data) - len(kept)

    with open(DATA_FILE, "w", newline="") as f:
        writer = csv.writer(f)
        writer.writerow(header)
        writer.writerows(kept)

    names = ", ".join(LABEL_NAMES.get(int(t), t) for t in sorted(targets) if t.isdigit())
    print(f"Removed {removed} samples ({names}). Remaining: {len(kept)}")
    print(f"Backup saved to {DATA_FILE}.bak")


if __name__ == "__main__":
    main()
