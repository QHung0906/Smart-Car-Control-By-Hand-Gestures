from __future__ import annotations

from datetime import datetime
from threading import Lock

EVENT_LOG_LIMIT = 200

_event_log = []
_log_lock = Lock()

status = {
    "mode": "AUTO",
    "gesture": "STOP",
    "speed": 0,
    "mqtt": "OK",
    "camera": "OK",
    "system": "ONLINE",
}


def add_event(level: str = "INFO", message: str = "System event"):
    timestamp = datetime.now().strftime("%Y-%m-%d %H:%M:%S")
    entry = {
        "time": timestamp,
        "level": str(level).upper(),
        "message": str(message),
    }
    with _log_lock:
        _event_log.append(entry)
        if len(_event_log) > EVENT_LOG_LIMIT:
            _event_log.pop(0)
    return entry


def get_events():
    with _log_lock:
        return list(_event_log)


def update_status(**kwargs):
    for key, value in kwargs.items():
        if value is not None:
            status[key] = value
    return status.copy()


def get_status():
    return status.copy()
