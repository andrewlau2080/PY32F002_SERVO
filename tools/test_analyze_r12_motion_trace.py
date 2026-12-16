#!/usr/bin/env python3
"""Small deterministic checks for R12 trace metrics (no hardware claims)."""

import unittest

from analyze_r12_motion_trace import analyze


class AnalyzeR12MotionTraceTests(unittest.TestCase):
    def test_metrics_and_settle(self):
        points = [
            {"t": 0, "feedback": 100, "velocity_q4": 32},
            {"t": 5, "feedback": 94, "velocity_q4": 16},
            {"t": 10, "feedback": 90, "velocity_q4": 4},
            {"t": 15, "feedback": 90, "velocity_q4": 0},
            {"t": 20, "feedback": 91, "velocity_q4": 0},
        ]
        result = analyze(90, points, 2, 4, 10, 5)
        self.assertEqual(result["max_overshoot_adc"], 0)
        self.assertEqual(result["end_error_adc"], 1)
        self.assertEqual(result["peak_abs_velocity_q4_per_ms"], 32)
        self.assertEqual(result["settle_time_ms"], 10)
        self.assertEqual(result["static_jitter_peak_to_peak_adc"], 1)
        self.assertEqual(result["pass_fail"], "not_assessed")

    def test_overshoot_in_both_directions(self):
        positive = analyze(20, [
            {"t": 0, "feedback": 0, "velocity_q4": 0},
            {"t": 5, "feedback": 23, "velocity_q4": 0},
        ], 1, 4, 5, 5)
        negative = analyze(0, [
            {"t": 0, "feedback": 20, "velocity_q4": 0},
            {"t": 5, "feedback": -2, "velocity_q4": 0},
        ], 1, 4, 5, 5)
        self.assertEqual(positive["max_overshoot_adc"], 3)
        self.assertEqual(negative["max_overshoot_adc"], 2)

    def test_sparse_trace_refuses_settle_estimate(self):
        points = [
            {"t": 0, "feedback": 11, "velocity_q4": 0},
            {"t": 40, "feedback": 10, "velocity_q4": 0},
            {"t": 80, "feedback": 10, "velocity_q4": 0},
        ]
        result = analyze(10, points, 1, 4, 20, 5)
        self.assertIsNone(result["settle_time_ms"])
        self.assertIsNone(result["static_jitter_peak_to_peak_adc"])


if __name__ == "__main__":
    unittest.main()
