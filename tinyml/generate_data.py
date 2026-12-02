import csv
import math
import os
import random

def generate_ei_dataset(output_dir, samples_per_class=50, duration_sec=2, sample_rate=50):
    random.seed(42)
    os.makedirs(output_dir, exist_ok=True)
    total_samples = duration_sec * sample_rate
    dt_ms = int(1000 / sample_rate)

    labels = ["normal", "crash", "stuck"]

    for label in labels:
        for file_idx in range(1, samples_per_class + 1):
            filename = os.path.join(output_dir, f"{label}.{file_idx}.csv")

            with open(filename, mode="w", newline="") as file:
                writer = csv.writer(file)
                writer.writerow(["timestamp", "distance"])

                for i in range(total_samples):
                    timestamp_ms = i * dt_ms
                    t_sec = i / sample_rate

                    if label == "normal":
                        distance = 1000 - (300 * t_sec) + random.uniform(-5, 5)
                    
                    elif label == "crash":
                        if t_sec < 0.8:
                            distance = 1000 - (400 * t_sec) + random.uniform(-5, 5)
                        elif 0.8 <= t_sec <= 1.0:
                            time_since_crash = t_sec - 0.8
                            distance = 600 * math.exp(-15 * time_since_crash) + random.uniform(-2, 2)
                        else:
                            distance = random.uniform(30, 50)
                    
                    elif label == "stuck":
                        distance = 400 + 50 * math.sin(t_sec * 2 * math.pi * 10) + random.uniform(-15, 15)

                    distance = max(30.0, min(2000.0, distance))

                    writer.writerow([
                        timestamp_ms,
                        round(distance, 2)
                    ])

    print(f"-> Đã tạo thành công dữ liệu tại '{output_dir}'!")

if __name__ == "__main__":
    current_dir = os.path.dirname(os.path.abspath(__file__))
    generate_ei_dataset(output_dir=current_dir)