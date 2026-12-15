#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Analyze a saved CAPTURE850 or CAPTURE1000 transcript. No serial access."""
import argparse
import json
from pathlib import Path


def require(ok, message):
    if not ok:
        raise ValueError(message)


def parse(text):
    rows = text.strip().splitlines()
    require(len(rows) >= 3, "missing capture data")
    tag, rpm, size = rows[0].split()
    require(tag == 'CAPTURE' and rows[-1] == "END 0", "incomplete run or pins did not return low")
    require(int(size) == len(rows) - 2, "truncated capture")
    return int(rpm), [tuple(map(int, row.split())) for row in rows[1:-1]]


def analyze(rpm, edges):
    require(rpm in (850, 1000), "unsupported speed")
    turn = round(60_000_000 / rpm)
    slot = 1_000_000 / rpm
    require(len(edges) > 2 and edges[0][0] == 0, "missing first sample")
    previous, mask = edges[0]
    changes = {bit: [] for bit in (1, 2, 4)}
    for t, value in edges[1:]:
        require(t > previous and 0 <= value < 8 and value != mask, "invalid samples")
        for bit in changes:
            if (mask ^ value) & bit:
                changes[bit].append((t, bool(value & bit)))
        previous, mask = t, value
    # Positive GPIO edges are falling edges at a hypothetical inverting driver.
    crank = [t for t, high in changes[1] if high]
    starts = [b for a, b in zip(crank, crank[1:]) if b - a > 2 * slot]
    require(len(starts) == 7 or len(starts) == 8, "need seven or eight crank gaps")
    require(edges[0][1] == 7, "first symbols did not start high")
    require(0 < changes[1][0][0] <= slot/2 + 35, "late first crank edge")
    require(len([t for t, _ in changes[1] if t < starts[0]]) == 115, "first turn tooth count")
    require(abs(starts[0] - turn) <= 300, "first gap arrived late")
    periods, errors = [], []
    for a, b in zip(starts, starts[1:]):
        periods.append(b - a)
        teeth = [(t-a, high) for t, high in changes[1] if a <= t < b]
        require(len(teeth) == 116, f"expected 58 teeth at {a}, found {len(teeth)/2}")
        for i, (t, high) in enumerate(teeth):
            require(high == (i % 2 == 0), "wrong crank polarity")
            errors.append(abs(t - i*slot/2))
    require(max(abs(p-turn) for p in periods) <= 35, "crank period error above 35 us")
    require(max(errors) <= 45, f"crank edge deviates by {max(errors):.1f} us")
    # Use the first complete cycle following two observed gaps so that each
    # window contains the same intake and exhaust phase as the sketch.
    cycles = list(zip(starts[1::2], starts[3::2]))
    if len(cycles) < 3:
        # Sampling can finish slightly before gap 8. Include that last cycle
        # only when the capture includes all its cam edges.
        cycles.append((starts[5], starts[5] + 2 * turn))
    require(len(cycles) >= 3, "short capture")
    out = dict(rpm=rpm, revolutions=len(periods), cam_cycles=len(cycles), crank_period_us=periods,
               max_tooth_error_us=round(max(errors), 2))
    for bit, name, eighths in [(2, "intake", 1953), (4, "exhaust", 804)]:
        target = (2 * turn * eighths + 2880) // 5760
        require(len(changes[bit]) == 8, f"{name} must toggle exactly eight times")
        phase, widths = [], []
        for a, b in cycles:
            pulse = [(t, level) for t, level in changes[bit] if a <= t < b]
            require(len(pulse) == 2 and not pulse[0][1] and pulse[1][1], f"{name} edge count or polarity")
            phase.append(pulse[0][0] - a - target)
            widths.append(pulse[1][0] - pulse[0][0])
        require(max(abs(i) for i in phase) <= 100, f"{name} phase error above 100 us: {phase}")
        require(max(abs(d-turn) for d in widths) <= 35, f"{name} width inconsistent: {widths}")
        require(max(phase)-min(phase) <= 35, f"{name} phase changed: {phase}")
        out[name+"_error_us"] = phase
        out[name+"_width_us"] = widths
    return out


def replay(rpm, edges):
    """Align the sampled trace on the first tooth after the second gap."""
    analyze(rpm, edges)
    rises = [t for (_, a), (t, b) in zip(edges, edges[1:]) if (a ^ b) & b & 1]
    starts = [b for a, b in zip(rises, rises[1:]) if b - a > 2_000_000/rpm]
    require(len(starts) == 8, "need eight gaps to replay three complete cam cycles")
    a, b = starts[1], starts[7]
    return b-a, [(t-a, bits) for t, bits in edges if a <= t < b]


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("capture", type=Path)
    cli.add_argument("--replay", type=Path, help="write a six-revolution window for the offline emulator")
    args = cli.parse_args()
    rpm, edges = parse(args.capture.read_text())
    print(json.dumps(analyze(rpm, edges), indent=2))
    if args.replay:
        duration, window = replay(rpm, edges)
        with args.replay.open("x") as f:
            print(rpm, duration, file=f)
            for t, bits in window:
                print(t, bits, file=f)
