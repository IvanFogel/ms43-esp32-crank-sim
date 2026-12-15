# SPDX-License-Identifier: GPL-3.0-only
import unittest
from wheel_decode import decode


def fake(cmd):
    rows = [f'WHEEL {cmd} 10332']
    for f in range(574):
        wire = 0xfe
        if cmd != 'WHEEL':
            if 190 <= f < 335 or 421 <= f < 499:
                wire = 0xb6
            if 369 <= f < 387:
                wire = 0xb6 if cmd == 'NEXT' else 0xfc
        wire |= (f // 60) & 1
        t = 16320 * f
        rows.append(f'{t} 1')
        for k in range(8):
            leading = t + 336 + 672 * k
            rows.append(f'{leading} 0')
            rows.append(f'{leading + (336 if wire & (128 >> k) else 168)} 1')
        rows.append(f'{t+5712} 0')
    return rows + ['END 0']


class TestWheel(unittest.TestCase):
    def test_patterns(self):
        for cmd in ('NEXT', 'PREV', 'WHEEL'):
            report = decode('\n'.join(fake(cmd)))
            self.assertEqual(report['frames'], 574)
            self.assertEqual(report['plus_frames'], {'NEXT':241, 'PREV':223, 'WHEEL':0}[cmd])
            self.assertEqual(report['minus_frames'], 18 if cmd == 'PREV' else 0)

    def test_bad_trace(self):
        for n, value in [(0,'WHEEL PREV 10332'),(0,'WHEEL NEXT 10331'),(0,'WHEEL X 10332'),
                         (1,'0 0'), (2,'336 1'),(3,'536 1'), (3,'504 1'), (3,'901 1'),
                         (19,'15000 1'), (20,'17222 0'), (-1,'END 1')]:
            rows = fake('NEXT')
            rows[n] = value
            with self.assertRaises(ValueError):
                decode('\n'.join(rows))

if __name__ == '__main__':
    unittest.main()
