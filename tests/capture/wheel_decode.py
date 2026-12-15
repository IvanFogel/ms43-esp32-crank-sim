#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Check one saved READNEXT or READPREV capture. All times are GPIO pad times."""
import argparse
from collections import Counter
import json
from pathlib import Path


def require(test, error):
    if not test:
        raise ValueError(error)


def decode(text):
    rows = text.strip().splitlines()
    require(len(rows) == 10334 and rows[-1] == "END 0", "incomplete capture or pad not low")
    tag, cmd, count = rows[0].split()
    require(tag == 'WHEEL' and cmd in ('NEXT', 'PREV', 'WHEEL') and int(count) == 10332,
            'unexpected header')
    data = [tuple(map(int, row.split())) for row in rows[1:-1]]
    require(data[0] == (0, 1), 'expected initial sync')
    for i, (t, level) in enumerate(data):
        require((not i or t > data[i-1][0]) and level == 1 - i % 2, f'bad edge {i}')
    widths = {0: [], 1: []}
    gaps, periods, buttons = [], [], Counter()
    for f in range(574):
        times = [v for v, _ in data[f*18:(f+1)*18]]
        start = times[0]
        if f:
            gaps.append(start - data[f*18-1][0])
            periods.append(start - data[f*18-18][0])
            require(9880 <= gaps[-1] <= 11140, f'frame delimiter at frame {f}')
            require(abs(periods[-1] - 16320) <= 50, f'frame period at frame {f}')
        word = 0
        for bit in range(8):
            i = bit*2 + 1
            require(abs(times[i] - start - 336 - 672*bit) <= 50, f'bit grid at frame {f} bit {bit}')
            duration = times[i+1] - times[i]
            if 139 <= duration <= 197:
                value = 0
            elif 203 <= duration <= 363:
                value = 1
            else:
                raise ValueError(f'frame {f} bit {bit} high time {duration} us')
            widths[value].append(duration)
            word = (word << 1) | value
        require(abs(times[-1] - start - 5712) <= 50, f'end bit at frame {f}')
        target = 0xfe
        if cmd != 'WHEEL':
            if 190 <= f < 335 or 421 <= f < 499:
                target = 0xb6
            if 369 <= f < 387:
                target = 0xb6 if cmd == 'NEXT' else 0xfc
        require((word & 254) == target, f'button at frame {f} was {word:02X}')
        require((word & 1) == ((f//60) & 1), f'heartbeat at frame {f}')
        buttons[word & 254] += 1
    def limits(values):
        return [min(values), max(values)]
    return dict(command=cmd, frames=sum(buttons.values()), plus_frames=buttons[0xb6],
                minus_frames=buttons[0xfc], idle_frames=buttons[0xfe],
                zero_us=limits(widths[0]), one_us=limits(widths[1]),
                separator_us=limits(gaps), period_us=limits(periods))


if __name__ == '__main__':
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument('capture', type=Path)
    print(json.dumps(decode(cli.parse_args().capture.read_text()), indent=2))
