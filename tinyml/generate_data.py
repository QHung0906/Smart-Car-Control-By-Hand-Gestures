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
                writer.writerow(["timestamp", "accX", "accY", "accZ", "gyroX", "gyroY", "gyroZ"])

                for i in range(total_samples):
                    timestamp_ms = i * dt_ms
                    t_sec = i / sample_rate

                    accX = random.uniform(-0.05, 0.05)
                    accY = random.uniform(-0.05, 0.05)
                    accZ = 1.0 + random.uniform(-0.05, 0.05)
                    gyroX, gyroY, gyroZ = 0.0, 0.0, 0.0

                    if label == "normal":
                        accX += 0.08 * math.sin(t_sec * 2 * math.pi)
                        accY += 0.08 * math.cos(t_sec * 2 * math.pi)
                        gyroZ += 0.01 * math.sin(t_sec * 2 * math.pi)

                    elif label == "stuck":
                        accX += 0.4 * math.sin(t_sec * 2 * math.pi * 20) + random.uniform(-0.3, 0.3)
                        accY += 0.4 * math.cos(t_sec * 2 * math.pi * 20) + random.uniform(-0.3, 0.3)
                        accZ += random.uniform(-0.2, 0.2)
                        gyroX += random.uniform(-0.1, 0.1)

                    elif label == "crash":
                        if 0.1 <= t_sec <= 0.8:
                            time_since_crash = t_sec - 0.1
                            impact = 6.0 * math.exp(-4 * time_since_crash)
                            
                            accX += impact * random.uniform(0.8, 1.2)
                            accY += impact * random.uniform(-1.2, -0.8)
                            accZ += impact * 0.5
                            gyroX += impact * random.uniform(1.0, 2.0)
                        else:
                            accX += random.uniform(-0.02, 0.02)
                            accY += random.uniform(-0.02, 0.02)

                    writer.writerow([
                        timestamp_ms,
                        round(accX, 4), round(accY, 4), round(accZ, 4),
                        round(gyroX, 4), round(gyroY, 4), round(gyroZ, 4)
                    ])

    print(f"-> Đã tạo thành công dữ liệu tại '{output_dir}'!")

if __name__ == "__main__":
    current_dir = os.path.dirname(os.path.abspath(__file__))
    generate_ei_dataset(output_dir=current_dir)