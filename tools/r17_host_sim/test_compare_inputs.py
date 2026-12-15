#!/usr/bin/env python3
"""Repeatable input-parser checks for customer waveform comparison."""
import sys
import tempfile
import unittest
from pathlib import Path

TOOLS = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(TOOLS))

from render_customer_channel_compare import customer_csv_tracks, customer_vcd_tracks


class CompareInputTests(unittest.TestCase):
    def test_vcd_channel_mapping_and_unknown_level(self):
        vcd = """$timescale 1 us $end
$scope module tb $end
$var wire 1 a Channel 2 $end
$var wire 1 b Ch3 $end
$var wire 1 c Channel 6 $end
$var wire 1 d Ch7 $end
$upscope $end
$enddefinitions $end
#0
0a
0b
0c
0d
#100
1a
1b
1c
1d
#200
xa
#300
0a
#400
1a
"""
        with tempfile.TemporaryDirectory() as folder:
            path = Path(folder) / "customer.vcd"
            path.write_text(vcd)
            timescale, seconds, start, end, duration, tracks = customer_vcd_tracks(path)
        self.assertEqual(timescale, "1 us")
        self.assertEqual(seconds, 1e-6)
        self.assertEqual((start, end), (0, 400))
        self.assertAlmostEqual(duration, 0.4)
        self.assertEqual([row[0] for row in tracks], [2, 3, 6, 7])
        self.assertIn((200, "x"), tracks[0][2])

    def test_vcd_rejects_missing_channel(self):
        vcd = """$timescale 1 ns $end
$var wire 1 a Channel 2 $end
$enddefinitions $end
#0
0a
#1
1a
"""
        with tempfile.TemporaryDirectory() as folder:
            path = Path(folder) / "incomplete.vcd"
            path.write_text(vcd)
            with self.assertRaisesRegex(SystemExit, "missing digital channel"):
                customer_vcd_tracks(path)

    def test_csv_ns_unit_and_channel_mapping(self):
        csv_text = "Time [ns],Channel 2,Channel 3,Channel 6,Channel 7\n0,0,0,0,0\n1000,1,0,1,0\n2000,1,1,0,1\n"
        with tempfile.TemporaryDirectory() as folder:
            path = Path(folder) / "customer.csv"
            path.write_text(csv_text)
            unit, scale, start, end, duration, tracks = customer_csv_tracks(path)
        self.assertEqual(unit, "CSV seconds")
        self.assertEqual(scale, 1.0)
        self.assertEqual(start, 0.0)
        self.assertAlmostEqual(end, 2e-6)
        self.assertAlmostEqual(duration, 0.002)
        self.assertEqual([row[0] for row in tracks], [2, 3, 6, 7])
        self.assertEqual(tracks[0][2][0], (0.0, "0"))
        self.assertEqual(tracks[0][2][1][1], "1")
        self.assertAlmostEqual(tracks[0][2][1][0], 1e-6)

    def test_csv_microsecond_symbol_unit(self):
        csv_text = "Time [µs],Ch2,Ch3,Ch6,Ch7\n0,0,0,0,0\n1,1,0,0,0\n"
        with tempfile.TemporaryDirectory() as folder:
            path = Path(folder) / "customer.csv"
            path.write_text(csv_text)
            _, _, start, end, duration, tracks = customer_csv_tracks(path)
        self.assertEqual((start, end), (0.0, 1e-6))
        self.assertAlmostEqual(duration, 0.001)
        self.assertEqual(tracks[0][2][-1], (1e-6, "1"))

    def test_csv_rejects_unsupported_time_unit(self):
        csv_text = "Time [ticks],Ch2,Ch3,Ch6,Ch7\n0,0,0,0,0\n"
        with tempfile.TemporaryDirectory() as folder:
            path = Path(folder) / "customer.csv"
            path.write_text(csv_text)
            with self.assertRaisesRegex(SystemExit, "Unsupported CSV time unit"):
                customer_csv_tracks(path)

    def test_csv_rejects_missing_channel(self):
        csv_text = "Time [ms],Ch2,Ch3,Ch6\n0,0,0,0\n1,1,0,1\n"
        with tempfile.TemporaryDirectory() as folder:
            path = Path(folder) / "customer.csv"
            path.write_text(csv_text)
            with self.assertRaisesRegex(SystemExit, "missing channel"):
                customer_csv_tracks(path)


if __name__ == "__main__":
    unittest.main(verbosity=2)
