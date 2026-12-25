"""Offline only. Simulate when the final black digits settle, not transient flashes."""
from statistics import median


def schedule(samples, adaptive):
    recent = []
    ready = 0
    for minute, duration in enumerate(samples, 1):
        # Use the last five observations. Leave a small margin for slow changes.
        lead = max(0, min(55, int(median(recent[-5:])) - 2)) if adaptive and recent else 0
        target = minute * 60
        start = max(ready, target - lead)
        # If the previous wave occupied a whole minute, skip the stale slot.
        if start >= target + 60:
            continue
        ready = start + duration
        recent.append(duration)
        yield target, start, ready


def display_time(day, second):
    return day + second // 86400, second // 3600 % 24, second // 60 % 60


if __name__ == "__main__":
    assert display_time(20812, 86400) == (20813, 0, 0)
    assert display_time(20812, 3600) == (20812, 1, 0)
    for name, durations in (
        ("steady", [39] * 60),
        ("variable", [39, 38, 40, 41, 38] * 12),
        ("abrupt", [39] * 30 + [21] * 30),
        ("overrun", [39, 85, 85, 85, 85, 39] * 10),
    ):
        for adaptive in (False, True):
            rows = list(schedule(durations, adaptive))
            assert all(a[2] <= b[1] for a, b in zip(rows, rows[1:]))
            error = [finish - target for target, _, finish in rows]
            print(name, "predict" if adaptive else "normal",
                  "median", median(error), "earliest", min(error),
                  "latest", max(error), "skipped", len(durations)-len(rows))
