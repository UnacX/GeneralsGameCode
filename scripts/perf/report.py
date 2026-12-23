#!/usr/bin/env python3
"""Summarise a ZH_PERF CSV file. Usage: report.py perf.csv [first_minute [last_minute]]"""
import collections
import csv
import sys

LOGIC_FPS = 30


def main():
    if len(sys.argv) < 2:
        sys.exit(__doc__)
    first = float(sys.argv[2]) if len(sys.argv) > 2 else 0.0
    last = float(sys.argv[3]) if len(sys.argv) > 3 else 1e9

    totals = collections.defaultdict(lambda: [0, 0.0, 0.0])  # calls, total ms, max ms
    counts = collections.defaultdict(list)
    frames = set()
    with open(sys.argv[1], newline="") as f:
        for row in csv.reader(f):
            if not row or row[0] == "frame":
                continue
            frame, kind, name = int(row[0]), row[1], row[2]
            if not first <= frame / LOGIC_FPS / 60 <= last:
                continue
            frames.add(frame)
            if kind == "count":
                counts[name].append(int(row[3]))
                continue
            t = totals[(kind, name)]
            t[0] += int(row[3])
            t[1] += float(row[4])
            t[2] = max(t[2], float(row[5]))

    if not frames:
        sys.exit("No data in this range.")
    steps = len(frames) * 300  # one report covers 300 game steps
    print(f"Game minutes {min(frames) / 1800:.1f} to {max(frames) / 1800:.1f}")
    for name, values in counts.items():
        print(f"{name}: average {sum(values) / len(values):.0f}, most {max(values)}")
    for kind in ("section", "module"):
        print(f"\n{kind:<36}{'ms per step':>12}{'calls':>12}{'worst ms':>10}")
        rows = sorted(((t, n) for (k, n), t in totals.items() if k == kind), reverse=True,
                      key=lambda r: r[0][1])
        for (calls, ms, worst), name in rows[:40]:
            print(f"{name:<36}{ms / steps:>12.3f}{calls:>12}{worst:>10.1f}")


if __name__ == "__main__":
    main()
