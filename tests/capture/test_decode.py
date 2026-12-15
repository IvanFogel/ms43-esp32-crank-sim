# SPDX-License-Identifier: GPL-3.0-only
import unittest
from decode import analyze, parse

def synthetic(rpm, shift_i=-28, shift_e=-15, drift=0):
    period = round(60_000_000/rpm)
    changes = {}
    def add(t, bit):
        if 0 < t <= period * 8:
            changes[t] = changes.get(t, 0) ^ bit
    for rev in range(9):
        for i in range(58):
            for half in (0,1):
                add(rev*period+round((i+half/2)*1_000_000/rpm),1)
    for cycle in range(4):
        for bit, angle, shift in [(2,244.125,shift_i), (4,100.5,shift_e)]:
            for half in (0,1):
                add(int(2*period*angle/720 + .5) + (cycle*2+half)*period + shift + cycle*drift, bit)
    mask = 7
    edges = [(0, mask)]
    for t, change in sorted(changes.items()):
        mask ^= change
        edges.append((t,mask))
    return edges

class TestDecode(unittest.TestCase):
    def test_correct_patterns_both_rates(self):
        for rpm in (850,1000):
            report = analyze(rpm, synthetic(rpm))
            self.assertEqual(report["revolutions"], 7)
            self.assertEqual(report["cam_cycles"], 3)
            self.assertEqual(report["intake_error_us"], [-28]*3)
            self.assertEqual(report["exhaust_error_us"], [-15]*3)

    def test_rejects_bad_edges(self):
        for bad in (synthetic(850)[:400], synthetic(850, 200),
                    synthetic(850, drift=100), synthetic(1000)):
            with self.assertRaises(ValueError):
                analyze(850, bad)
        e = synthetic(1000)
        for mask in (1,2,4,6):
            with self.assertRaises(ValueError):
                analyze(1000, [(t,b^mask) for t,b in e])
        with self.assertRaises(ValueError):
            analyze(1000, e[:371] + e[373:])
        with self.assertRaises(ValueError):
            analyze(1000, e[:235]+[(e[235][0]+190,e[235][1])]+e[236:])

    def test_first_cycle_and_replay(self):
        edges = synthetic(1000)
        for malformed in ([(0, 4)] + edges[1:], edges[:1] + edges[3:], [(0, 7), (250, 6), (280, 7)] + edges[1:]):
            with self.assertRaises(ValueError):
                analyze(1000, malformed)
        from decode import replay
        length, window = replay(1000, edges)
        self.assertEqual(length, 360000)
        self.assertEqual(window[0], (0, 7))
        self.assertEqual(len(window), 708)

    def test_reject_truncated_or_unclean(self):
        for text in ("", "CAPTURE 1000 2\n0 7\nEND 0", "CAPTURE 850 1\n0 7\nEND 1", "CAPTURE 850 1\n0 7"):
            with self.assertRaises(ValueError):
                parse(text)
        self.assertEqual(parse("CAPTURE 850 2\n0 7\n500 6\nEND 0"), (850, [(0,7),(500,6)]))

if __name__ == "__main__":
    unittest.main()
