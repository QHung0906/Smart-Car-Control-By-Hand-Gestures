import numpy as np


LABEL_NAMES = {
    0: "STOP",
    1: "FORWARD",
    2: "BACKWARD",
    3: "FORWARD_LEFT",
    4: "FORWARD_RIGHT",
    5: "BACKWARD_LEFT",
    6: "BACKWARD_RIGHT",
}


def normalize_landmarks(landmarks):
    coords = np.array([[lm.x, lm.y, lm.z] for lm in landmarks])
    coords -= coords[0]
    max_val = np.max(np.abs(coords))
    if max_val > 0:
        coords /= max_val
    return coords.flatten().tolist()
