#!/usr/bin/env python3
"""Build a V10.x image with the pinned Ubuntu toolchain and selected profile.

This command builds only. Flashing remains a separate, explicitly selected ELF
operation through download_py32_ubuntu.sh.
"""
import argparse
import atexit
import datetime
import hashlib
import json
from pathlib import Path
import re
import shlex
import struct
import subprocess
import tarfile

ROOT = Path(__file__).resolve().parents[1]
FLAGS = [
    'LTO=1', 'BOARD_TSSOP20_DEBUG_PINS=1',
    'SERVO_ENABLE_LCDM_RUNTIME_UI_TEST=1', 'SERVO_ENABLE_PA0_POT_POWER=1',
    'SERVO_TJC_UART_ALT_PINS=1', 'TJC_LCDM_BAUD_OVERRIDE=230400',
    'SERVO_TJC_RX_ENABLE=1', 'SERVO_ENABLE_COMM=0',
]
PRODUCTION_LCDM_FLAGS = [
    'LTO=1', 'BOARD_TSSOP20_DEBUG_PINS=1', 'SERVO_ENABLE_TJC_LCDM=1', 'SERVO_PRODUCTION_LCDM=1',
    'SERVO_ENABLE_PA0_POT_POWER=1', 'SERVO_TJC_UART_ALT_PINS=1',
    'TJC_LCDM_BAUD_OVERRIDE=230400', 'SERVO_TJC_RX_ENABLE=1',
    'SERVO_ENABLE_COMM=1',
]
GENERIC_FLAGS = [
    'LTO=0', 'BOARD_TSSOP20_DEBUG_PINS=0', 'BOARD_SOP8_PINOUT=1',
    'SERVO_ENABLE_LCDM_RUNTIME_UI_TEST=0', 'SERVO_ENABLE_TJC_LCDM=0',
    'SERVO_ENABLE_PA0_POT_POWER=0', 'SERVO_ENABLE_COMM=1',
]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--host', default='andrew@10.211.55.4')
    parser.add_argument('--output', type=Path)
    parser.add_argument('--profile', choices=['lcdm', 'generic'], default='lcdm',
                        help='lcdm: TSSOP20 field build; generic: SOP8 pinout build')
    parser.add_argument('--production-lcdm', action='store_true',
                        help='build the TJC LCDM application path without the runtime-UI test harness')
    parser.add_argument('--production-feedback-phase', action='store_true',
                        help='opt in to the production feedback phase controller (build only)')
    parser.add_argument('--lcdm-motion-phase-test', action='store_true',
                        help='build a SWD-armed LCDM phase test, capped at 250 permille, 8 ADC counts, and 500 ms')
    parser.add_argument('--motion-phase-duty', type=int, default=200,
                        help='motion-phase test drive/brake cap in permille (180..450; default 200; 180 is the reversal gate)')
    parser.add_argument('--motion-phase-timeout-ms', type=int, default=500,
                        help='motion-phase test hard cutoff in ms (60..800; default 500)')
    parser.add_argument('--motion-phase-step-us', type=int, default=50,
                        help='internal motion-phase PWM offset from 1500 us (10..300; default 50)')
    parser.add_argument('--motion-phase-direction', choices=['forward', 'reverse'], default='forward',
                        help='direction of the internal motion-phase PWM step (default forward)')
    parser.add_argument('--motion-phase-base-pulse-us', type=int, default=1500,
                        help='first internal command pulse (500..2200 us; default 1500)')
    parser.add_argument('--motion-phase-position-limit-adc', type=int, default=8,
                        help='motion-phase absolute ADC displacement guard (8..500; default 8)')
    parser.add_argument('--production-loop-r01-test', action='store_true',
                        help='build production TJC LCDM and Servo_Control with an explicitly armed internal 1500/1510 us source')
    parser.add_argument('--r01-external-input-test', action='store_true',
                        help='use real PA3/TIM1 PWM capture in a bounded, explicitly armed R01 production-loop diagnostic')
    parser.add_argument('--r01-high-res-trace', action='store_true',
                        help='record one-millisecond raw/filtered ADC, VDD and signed H-bridge on-tick deltas in the R01 bench image')
    parser.add_argument('--r01-disable-micro-trace', action='store_true',
                        help='omit the redundant RAM microstep trace only for an explicitly armed <=3 us staircase with paired ADC/VDD snapshot diagnostics')
    parser.add_argument('--r01-center-return-test', action='store_true',
                        help='single armed 1500 us return from a measured low-end position')
    parser.add_argument('--internal-step-test', action='store_true',
                        help='build the guarded center-only LCDM diagnostic sequence')
    parser.add_argument('--r01-test-max-duty', type=int, default=40,
                        help='maximum absolute R01 diagnostic duty in permille (1..350 step, 1..500 return)')
    parser.add_argument('--r01-counterdrive-duty', type=int, default=220,
                        help='explicit R01 diagnostic counterdrive brake duty in permille (1..220; default 220)')
    parser.add_argument('--r01-test-deadband-count', type=int, default=0,
                        help='explicitly armed TSSOP20 R01 diagnostic deadband in ADC counts (1..8; 0 keeps production default)')
    parser.add_argument('--r01-test-close-boost-duty', type=int, default=0,
                        help='explicitly armed TSSOP20 R01 close-range breakaway duty (1..220 permille; 0 keeps production default)')
    parser.add_argument('--r01-active-brake-lead-adc', type=int, default=0,
                        help='diagnostic-only start distance for speed-gated active counter-drive (0 disables; 1..64 ADC)')
    parser.add_argument('--r01-active-brake-duty', type=int, default=0,
                        help='diagnostic-only counter-drive duty while measured velocity carries toward target (0..220 permille)')
    parser.add_argument('--r01-position-limit-adc', type=int, default=8,
                        help='latched coast limit from the measured R01 start position (1..32 ADC counts)')
    parser.add_argument('--r01-absolute-anchor-adc', type=int, default=0,
                        help='fixed absolute ADC reference for cross-run R01 travel guard (0 disables; 1..4095 enables)')
    parser.add_argument('--r01-fixed-feedback-origin', action='store_true',
                        help='map the internal-test anchor pulse to --r01-absolute-anchor-adc so each paired trial returns to the same feedback origin')
    parser.add_argument('--r01-anchor-pulse-us', type=int, default=1500,
                        help='live ADC anchor pulse in the normal operating range (600..2400 us)')
    parser.add_argument('--r01-explicit-arm', action='store_true',
                        help='disable automatic R01 motion and wait for a live SWD arm request; capped at 150 permille')
    parser.add_argument('--r01-test-step-us', type=int, default=None,
                        help='signed R01 step in microseconds (staircase 1..50; direct 10..100, guarded direct 101..200; direct micro 1..8 either sign)')
    parser.add_argument('--r01-direct-micro-sensitivity', action='store_true',
                        help='allow only an explicitly armed direct 1..8 us micro-sensitivity characterization (duty cap up to 220 permille)')
    parser.add_argument('--r01-micro-counterdrive-ms', type=int, default=0,
                        help='diagnostic-only direct-micro counter-drive duration override (1..8 ms; production default unchanged)')
    parser.add_argument('--r01-test-dwell-ms', type=int, default=1000,
                        help='time to hold each internal R01 pulse width before switching')
    parser.add_argument('--r01-staircase-prehold-ms', type=int, default=250,
                        help='hold the cumulative staircase base pulse before the first increment (0..5000 ms)')
    parser.add_argument('--r01-staircase-range-us', type=int, default=50,
                        help='total excursion of the cumulative staircase (10..200 us normally; 1..200 for endpoint-hold or stop-on-motion characterization)')
    parser.add_argument('--r01-staircase-hold-ms', type=int, default=0,
                        help='hold at the staircase endpoint before returning (0..5000 ms)')
    parser.add_argument('--r01-direct-hold-ms', type=int, default=300,
                        help='hold a direct command after its 250 ms anchor (100..5000 ms)')
    parser.add_argument('--r01-direct-prehold-ms', type=int, default=250,
                        help='hold the direct-test base pulse before the step (0..5000 ms)')
    parser.add_argument('--r01-preload-step-us', type=int, default=0,
                        help='diagnostic-only signed same-direction preload before a direct microstep (0 disables; -20..20 us)')
    parser.add_argument('--r01-preload-hold-ms', type=int, default=0,
                        help='hold preload before the measured microstep (0 disables; 20..1000 ms)')
    parser.add_argument('--r01-preload-force-ramp', action='store_true',
                        help='during an explicitly armed, anchored direct-micro preload, raise take-up duty 400→450→500‰ every 200 ms')
    parser.add_argument('--r01-test-micro-kick-ms', type=int, default=0,
                        help='diagnostic-only continuous initial 3-us kick window (0 disables; 1..10 ms)')
    parser.add_argument('--r01-test-micro-window-ms', type=int, default=60,
                        help='direct microstep active window in an explicitly armed diagnostic (60..250 ms)')
    parser.add_argument('--r01-micro-prebrake-lead-adc', type=int, default=3,
                        help='microstep raw-feedback prebrake lead in ADC counts (0..16; default 3)')
    parser.add_argument('--r01-test-timeout-ms', type=int, default=1000,
                        help='maximum staircase active time (1000..15000 ms)')
    parser.add_argument('--r01-adc-jump-limit-count', type=int, default=0,
                        help='diagnostic-only feedback ADC jump clamp (0 disables; 1..16 counts)')
    parser.add_argument('--r01-test-reverse-pause-ms', type=int, default=4,
                        help='R01 explicitly armed bench reversal pause in ms (0..8; product default unchanged)')
    parser.add_argument('--r01-filter-shift', type=int, choices=[1, 2, 3],
                        help='override ADC IIR shift for an explicitly armed R01 diagnostic only (1..3; product default 3)')
    parser.add_argument('--r01-test-staircase', action='store_true',
                        help='armed cumulative positive staircase followed by return to 1500 after feedback confirmation')
    parser.add_argument('--r01-staircase-hold-endpoint', action='store_true',
                        help='coast at the cumulative endpoint after its hold instead of returning to 1500 us')
    parser.add_argument('--r01-staircase-direction', choices=['toward-center', 'increasing', 'decreasing'],
                        default='toward-center', help='armed endpoint-hold direction; default preserves legacy toward-1500 behavior')
    parser.add_argument('--r01-staircase-stop-on-motion', action='store_true',
                        help='for a backlash scan, coast after configured fresh filtered samples confirm commanded ADC motion')
    parser.add_argument('--r01-motion-confirm-adc', type=int, default=1,
                        help='filtered ADC displacement required for each fresh sample in stop-on-motion staircase confirmation (1..16)')
    parser.add_argument('--r01-motion-confirm-samples', type=int, default=3,
                        help='number of fresh matching feedback samples required before stop-on-motion (1..3)')
    parser.add_argument('--r01-stop-brake-ms', type=int, default=0,
                        help='diagnostic-only reverse counterdrive after stop-on-motion confirmation (0..8 ms; 0 coasts)')
    parser.add_argument('--r01-staircase-micro-60ms', action='store_true',
                        help='diagnostic-only: give each cumulative microstep the 60 ms characterization window')
    parser.add_argument('--r01-staircase-micro-window-ms', type=int,
                        help='diagnostic-only staircase microstep window (20..60 ms; requires guarded endpoint hold)')
    parser.add_argument('--r01-touch-jog', action='store_true',
                        help='add LCDM FWD/REV momentary jog controls with position and time limits')
    parser.add_argument('--r01-touch-jog-target-step-adc', type=int, default=8,
                        help='touch-jog feedback target step in ADC counts (1..32)')
    parser.add_argument('--r01-touch-jog-brake-lead-adc', type=int, default=3,
                        help='begin touch-jog active braking this many ADC counts before target')
    parser.add_argument('--r01-touch-jog-brake-duty', type=int, default=120,
                        help='touch-jog peak counter-drive duty in permille (1..300)')
    parser.add_argument('--r01-touch-jog-max-brake-ms', type=int, default=15,
                        help='touch-jog maximum active-braking duration in milliseconds')
    parser.add_argument('--r01-touch-jog-min-brake-duty', type=int, default=100,
                        help='touch-jog minimum counter-drive duty while measured motion remains (1..300 permille)')
    parser.add_argument('--r01-touch-jog-max-duty', type=int, default=100,
                        help='touch-jog duty cap in permille (1..300)')
    parser.add_argument('--r01-touch-jog-position-limit-adc', type=int, default=8,
                        help='touch-jog auto-coast displacement limit (1..32 ADC counts)')
    parser.add_argument('--r01-touch-jog-max-ms', type=int, default=150,
                        help='touch-jog auto-coast timeout in milliseconds (1..400)')
    parser.add_argument('--r01-touch-jog-max-drive-ms', type=int, default=35,
                        help='touch-jog same-direction drive cutoff before reverse braking; must be less than hard timeout')
    parser.add_argument('--r01-lcd-only-test', action='store_true',
                        help='show 1500/1550 us on the V9.x P50 LCD layout with the H-bridge held coast')
    parser.add_argument('--r04-ui-redraw-stress', action='store_true',
                        help='repaint the LCDM diagnostic page every 250 ms for R04 load testing')
    parser.add_argument('--force-coast', action='store_true',
                        help='force H-bridge outputs to coast for non-moving diagnostics')
    parser.add_argument('--r15-adc-fault-injection', action='store_true',
                        help='add explicit-key SWD ADC override for R15 fault-path testing; requires production LCDM and force-coast')
    parser.add_argument('--disable-tjc-rx', action='store_true',
                        help='omit LCDM touch UART RX to reduce RAM/Flash for read-only diagnostics')
    parser.add_argument('--disable-tjc-lcdm', action='store_true',
                        help='omit the LCD UI from an explicitly armed production-loop diagnostic image')
    parser.add_argument('--tjc-soft-tx', action='store_true',
                        help='drive LCDM TX on PA7 by GPIO bit-banging, matching the V9.x path')
    parser.add_argument('--direction-probe', action='store_true',
                        help='build explicitly armed hardware single-pulse diagnostic')
    parser.add_argument('--pa6-single-pulse', action='store_true',
                        help='build a one-shot direct PA6 GPIO pulse diagnostic (no servo/H-bridge logic)')
    parser.add_argument('--probe-pulse-us', type=int, choices=[80, 120, 160], default=80,
                        help='one timer pulse width for direction diagnostics')
    parser.add_argument('--vrefint-settle-fix', action='store_true',
                        help='wait for the PY32F002A VREFINT startup time before VDD sampling')
    parser.add_argument('--adc-pair-time-tag', action='store_true',
                        help='tag the paired ADC timestamp diagnostic image as P160H')
    parser.add_argument('--adc-subsample-diagnostic', action='store_true',
                        help='record position ADC conversions and Q4 timestamps')
    parser.add_argument('--adc-sample-count', type=int, choices=[4, 8], default=4,
                        help='position ADC conversions per batch (8 is restricted to explicitly armed R01 diagnostics)')
    parser.add_argument('--adc-vdd-each-batch', action='store_true',
                        help='refresh VREFINT immediately before every position ADC batch')
    parser.add_argument('--r01-adc-capture-on-output', action='store_true',
                        help='capture one coherent PA4/VDD batch after guarded R01 bridge output begins')
    parser.add_argument('--adc-long-sample-diagnostic', action='store_true',
                        help='use maximum ADC acquisition time for force-coast diagnostics')
    args = parser.parse_args()
    if args.r01_test_step_us is None:
        args.r01_test_step_us = 10 if (args.production_loop_r01_test or args.r01_explicit_arm) else 1
    if not 600 <= args.r01_anchor_pulse_us <= 2400:
        parser.error('--r01-anchor-pulse-us must be in the 600..2400 us normal operating range')
    preload_force_ramp_allowed = (
        args.r01_preload_force_ramp and args.production_loop_r01_test and
        args.r01_explicit_arm and args.r01_direct_micro_sensitivity and
        args.r01_preload_step_us != 0 and args.r01_preload_hold_ms >= 20 and
        args.r01_test_step_us is not None and 1 <= abs(args.r01_test_step_us) <= 3 and
        args.r01_position_limit_adc <= 32 and args.r01_absolute_anchor_adc > 0 and
        args.r01_test_timeout_ms <= 6000)
    if not 1 <= args.r01_test_max_duty <= (500 if (args.r01_center_return_test or preload_force_ramp_allowed) else 350):
        parser.error('--r01-test-max-duty exceeds the selected R01 diagnostic range')
    if not 1 <= args.r01_counterdrive_duty <= 220:
        parser.error('--r01-counterdrive-duty must be in 1..220 permille')
    if not 0 <= args.r01_test_deadband_count <= 8:
        parser.error('--r01-test-deadband-count must be in 0..8')
    if args.r01_test_deadband_count and not (
            args.production_loop_r01_test and args.r01_explicit_arm):
        parser.error('--r01-test-deadband-count requires an explicitly armed production-loop R01 test')
    if not 0 <= args.r01_test_close_boost_duty <= (500 if preload_force_ramp_allowed else 350):
        parser.error('--r01-test-close-boost-duty exceeds the selected R01 diagnostic range')
    course_direction = (1 if args.r01_staircase_direction == 'increasing' else
                        -1 if args.r01_staircase_direction == 'decreasing' else
                        (-1 if args.r01_anchor_pulse_us > 1500 else 1))
    course_endpoint_pulse_us = (args.r01_anchor_pulse_us +
                                 args.r01_preload_step_us +
                                 course_direction * args.r01_staircase_range_us)
    explicit_absolute_course_staircase = (
        args.production_loop_r01_test and args.r01_explicit_arm and
        args.r01_test_staircase and args.r01_staircase_hold_endpoint and
        args.r01_test_step_us == 1 and
        1 <= args.r01_staircase_range_us <= 120 and
        args.r01_absolute_anchor_adc > 0 and
        args.r01_position_limit_adc <= 212 and
        args.r01_test_timeout_ms <= 6000 and
        600 <= course_endpoint_pulse_us <= 2400)
    if args.r01_test_close_boost_duty > 220 and not (
            args.production_loop_r01_test and args.r01_explicit_arm and
            args.r01_test_staircase and args.r01_staircase_hold_endpoint and
            (args.r01_staircase_micro_60ms or args.r01_staircase_micro_window_ms is not None) and
            1 <= args.r01_staircase_range_us <= 3 and
            args.r01_position_limit_adc <= 32 and
            args.r01_absolute_anchor_adc > 0 and
            args.r01_test_timeout_ms <= 6000) and not (
            args.production_loop_r01_test and args.r01_explicit_arm and
            args.r01_test_staircase and args.r01_staircase_hold_endpoint and
            args.r01_staircase_stop_on_motion and args.r01_test_step_us == 1 and
            1 <= args.r01_staircase_range_us <= 20 and
            args.r01_position_limit_adc <= 24 and
            args.r01_absolute_anchor_adc > 0 and
            args.r01_test_timeout_ms <= 6000 and
            args.r01_test_max_duty <= 260) and not (
            args.production_loop_r01_test and args.r01_explicit_arm and
            args.r01_direct_micro_sensitivity and
            args.r01_preload_step_us != 0 and
            1 <= abs(args.r01_test_step_us) <= 3 and
            args.r01_position_limit_adc <= 32 and
            args.r01_absolute_anchor_adc > 0 and
            args.r01_test_timeout_ms <= 6000 and
            args.r01_test_max_duty <= (500 if preload_force_ramp_allowed else 350)):
        if not (explicit_absolute_course_staircase and
                args.r01_test_close_boost_duty <= 350 and
                args.r01_test_max_duty <= 350):
            parser.error('close boost above 220 permille requires a guarded clearance or absolute-anchor course staircase')
    if args.r01_test_close_boost_duty and not (
            args.production_loop_r01_test and args.r01_explicit_arm):
        parser.error('--r01-test-close-boost-duty requires an explicitly armed production-loop R01 test')
    if not 0 <= args.r01_active_brake_lead_adc <= 64:
        parser.error('--r01-active-brake-lead-adc must be in 0..64')
    if not 0 <= args.r01_active_brake_duty <= 220:
        parser.error('--r01-active-brake-duty must be in 0..220 permille')
    if (args.r01_active_brake_lead_adc == 0) != (args.r01_active_brake_duty == 0):
        parser.error('active brake lead and duty must both be enabled or both be zero')
    if args.r01_active_brake_lead_adc and not (
            args.production_loop_r01_test and args.r01_explicit_arm and
            args.r01_position_limit_adc <= 212 and
            args.r01_absolute_anchor_adc > 0 and args.r01_test_timeout_ms <= 6000 and
            (args.r01_test_max_duty <= 220 or
             (explicit_absolute_course_staircase and
              args.r01_test_max_duty <= 350))):
        parser.error('active brake requires an explicitly armed production-loop R01 test with <=212 ADC guard, absolute anchor, and <=6s timeout; course duty up to 350 permille is limited to a <=120us endpoint-hold staircase')
    if not 20 <= args.r01_test_dwell_ms <= 10000:
        parser.error('--r01-test-dwell-ms must be in 20..10000')
    if (args.r01_test_staircase and args.r01_staircase_stop_on_motion and
            args.r01_explicit_arm and args.production_loop_r01_test):
        sweep_budget_ms = (args.r01_staircase_prehold_ms +
                           (args.r01_staircase_range_us // args.r01_test_step_us + 1) *
                           args.r01_test_dwell_ms + args.r01_staircase_hold_ms)
        if sweep_budget_ms > args.r01_test_timeout_ms:
            parser.error('--stop-on-motion staircase must finish within the hard-coast timeout')
    if not 0 <= args.r01_staircase_prehold_ms <= 5000:
        parser.error('--r01-staircase-prehold-ms must be in 0..5000 ms')
    min_staircase_range_us = 1 if args.r01_staircase_hold_endpoint else 10
    if not min_staircase_range_us <= args.r01_staircase_range_us <= 200:
        parser.error(f'--r01-staircase-range-us must be in {min_staircase_range_us}..200 us')
    if not 0 <= args.r01_staircase_hold_ms <= 5000:
        parser.error('--r01-staircase-hold-ms must be in 0..5000 ms')
    if not 100 <= args.r01_direct_hold_ms <= 5000:
        parser.error('--r01-direct-hold-ms must be in 100..5000 ms')
    if not 0 <= args.r01_direct_prehold_ms <= 5000:
        parser.error('--r01-direct-prehold-ms must be in 0..5000 ms')
    if not -20 <= args.r01_preload_step_us <= 20:
        parser.error('--r01-preload-step-us must be in -20..20 us')
    if args.r01_preload_hold_ms != 0 and not 20 <= args.r01_preload_hold_ms <= 1000:
        parser.error('--r01-preload-hold-ms must be 0 or 20..1000 ms')
    if (args.r01_preload_step_us == 0) != (args.r01_preload_hold_ms == 0):
        parser.error('preload step and hold must both be enabled or both be zero')
    preload_course_direction = (
        course_direction * args.r01_test_step_us if args.r01_test_staircase
        else args.r01_test_step_us)
    preload_endpoint_pulse_us = (
        args.r01_anchor_pulse_us + args.r01_preload_step_us +
        (course_direction * args.r01_staircase_range_us
         if args.r01_test_staircase else args.r01_test_step_us))
    preloaded_micro_guard = (
        args.r01_direct_micro_sensitivity and
        args.r01_position_limit_adc <= 32 and
        args.r01_absolute_anchor_adc > 0)
    preload_duty_limit = (500 if preload_force_ramp_allowed else 350) if preloaded_micro_guard else 220
    preload_allowed = (
        args.production_loop_r01_test and args.r01_explicit_arm and
        args.r01_test_step_us != 0 and args.r01_absolute_anchor_adc > 0 and
        args.r01_position_limit_adc <= (32 if preloaded_micro_guard else 212) and
        args.r01_test_max_duty <= preload_duty_limit and
        args.r01_test_timeout_ms <= 6000 and
        preload_course_direction * args.r01_preload_step_us > 0 and
        600 <= args.r01_anchor_pulse_us + args.r01_preload_step_us <= 2400 and
        600 <= preload_endpoint_pulse_us <= 2400)
    if args.r01_preload_step_us and args.r01_test_staircase:
        preload_allowed = preload_allowed and (
            args.r01_staircase_hold_endpoint and args.r01_test_step_us == 1 and
            1 <= args.r01_staircase_range_us <= 120 and
            args.r01_test_timeout_ms >= (
                args.r01_staircase_prehold_ms + args.r01_preload_hold_ms +
                (args.r01_staircase_range_us // args.r01_test_step_us + 1) *
                args.r01_test_dwell_ms + args.r01_staircase_hold_ms))
    elif args.r01_preload_step_us:
        preload_allowed = preload_allowed and not args.r01_test_staircase
    if args.r01_preload_step_us and not preload_allowed:
        parser.error('same-direction preload requires an explicitly armed guarded R01 course with matching direction, valid pulses, and sufficient timeout (<=260 permille and <=32 ADC for direct micro; otherwise <=220 permille and <=212 ADC)')
    if not 0 <= args.r01_test_micro_kick_ms <= 10:
        parser.error('--r01-test-micro-kick-ms must be in 0..10 ms')
    if args.r01_test_micro_kick_ms and not (
            args.production_loop_r01_test and args.r01_explicit_arm and
            args.r01_direct_micro_sensitivity and args.r01_position_limit_adc <= 32 and
            args.r01_absolute_anchor_adc > 0 and args.r01_test_max_duty <= 260 and
            args.r01_test_timeout_ms <= 6000):
        parser.error('micro kick override requires an explicitly armed, guarded R01 direct-microstep test')
    if not 60 <= args.r01_test_micro_window_ms <= 250:
        parser.error('--r01-test-micro-window-ms must be in 60..250 ms')
    if args.r01_test_micro_window_ms != 60 and not (
            args.production_loop_r01_test and args.r01_explicit_arm and
            args.r01_direct_micro_sensitivity and args.r01_position_limit_adc <= 32 and
            args.r01_absolute_anchor_adc > 0 and args.r01_test_max_duty <= 260 and
            args.r01_test_timeout_ms <= 6000 and
            args.r01_direct_hold_ms >= args.r01_test_micro_window_ms):
        parser.error('extended microstep window requires an explicitly armed, guarded R01 direct-microstep test')
    if not 0 <= args.r01_micro_prebrake_lead_adc <= 16:
        parser.error('--r01-micro-prebrake-lead-adc must be in 0..16')
    if args.r01_micro_prebrake_lead_adc != 3 and not (
            args.production_loop_r01_test and args.r01_explicit_arm and
            args.r01_direct_micro_sensitivity and args.r01_position_limit_adc <= 32 and
            args.r01_absolute_anchor_adc > 0 and args.r01_test_max_duty <= 260 and
            args.r01_test_timeout_ms <= 6000):
        parser.error('micro prebrake override requires an explicitly armed, guarded R01 direct-microstep test')
    if not 1000 <= args.r01_test_timeout_ms <= 15000:
        parser.error('--r01-test-timeout-ms must be in 1000..15000 ms')
    if args.r01_center_return_test and not args.production_loop_r01_test:
        parser.error('--r01-center-return-test requires --production-loop-r01-test')
    if args.r01_test_staircase and (not args.production_loop_r01_test or args.r01_center_return_test):
        parser.error('--r01-test-staircase requires --production-loop-r01-test and excludes --r01-center-return-test')
    if args.r01_staircase_hold_endpoint and not args.r01_test_staircase:
        parser.error('--r01-staircase-hold-endpoint requires --r01-test-staircase')
    if args.r01_staircase_direction != 'toward-center' and not (
            args.r01_test_staircase and args.r01_staircase_hold_endpoint and args.r01_explicit_arm):
        parser.error('explicit staircase direction requires an explicitly armed endpoint-hold staircase')
    if args.r01_staircase_stop_on_motion and not (
            args.r01_test_staircase and args.r01_staircase_hold_endpoint):
        parser.error('--r01-staircase-stop-on-motion requires --r01-test-staircase and --r01-staircase-hold-endpoint')
    if not 1 <= args.r01_motion_confirm_adc <= 16:
        parser.error('--r01-motion-confirm-adc must be 1..16')
    if not 1 <= args.r01_motion_confirm_samples <= 3:
        parser.error('--r01-motion-confirm-samples must be 1..3')
    if args.r01_motion_confirm_samples != 3 and not args.r01_staircase_stop_on_motion:
        parser.error('--r01-motion-confirm-samples is only valid with --r01-staircase-stop-on-motion')
    if args.r01_motion_confirm_adc != 1 and not args.r01_staircase_stop_on_motion:
        parser.error('--r01-motion-confirm-adc is only valid with --r01-staircase-stop-on-motion')
    if args.r01_staircase_micro_window_ms is not None and args.r01_staircase_micro_60ms:
        parser.error('choose either --r01-staircase-micro-window-ms or --r01-staircase-micro-60ms')
    if args.r01_staircase_micro_window_ms is not None and not 20 <= args.r01_staircase_micro_window_ms <= 60:
        parser.error('--r01-staircase-micro-window-ms must be 20..60')
    if (args.r01_staircase_micro_60ms or args.r01_staircase_micro_window_ms is not None) and not (
            args.r01_staircase_stop_on_motion or
            (args.r01_explicit_arm and args.production_loop_r01_test and
             args.r01_test_staircase and args.r01_staircase_hold_endpoint and
             args.r01_test_step_us == 1 and
             1 <= args.r01_staircase_range_us <= 3 and
             args.r01_absolute_anchor_adc > 0 and
             args.r01_position_limit_adc <= 212 and
             args.r01_test_timeout_ms <= 6000)):
        parser.error('staircase micro window requires stop-on-motion or a guarded 1..3 us endpoint-hold staircase')
    if not 0 <= args.r01_micro_counterdrive_ms <= 8:
        parser.error('--r01-micro-counterdrive-ms must be 0..8')
    if args.r01_micro_counterdrive_ms and not (
            args.production_loop_r01_test and
            (args.r01_direct_micro_sensitivity or args.r01_staircase_hold_endpoint)):
        parser.error('--r01-micro-counterdrive-ms requires an explicitly armed micro-step R01 diagnostic')
    if args.r01_lcd_only_test and not args.production_loop_r01_test:
        parser.error('--r01-lcd-only-test requires --production-loop-r01-test')
    if args.r01_test_reverse_pause_ms < 0 or args.r01_test_reverse_pause_ms > 8:
        parser.error('--r01-test-reverse-pause-ms must be 0..8')
    if args.r01_stop_brake_ms < 0 or args.r01_stop_brake_ms > 8:
        parser.error('--r01-stop-brake-ms must be 0..8')
    if args.r01_stop_brake_ms and not args.r01_staircase_stop_on_motion:
        parser.error('--r01-stop-brake-ms requires --r01-staircase-stop-on-motion')
    if args.r01_filter_shift is not None and not args.production_loop_r01_test:
        parser.error('--r01-filter-shift requires --production-loop-r01-test')
    if args.internal_step_test and args.profile != 'lcdm':
        parser.error('--internal-step-test requires --profile lcdm')
    if args.pa6_single_pulse and (args.direction_probe or args.internal_step_test or args.force_coast or args.r04_ui_redraw_stress):
        parser.error('--pa6-single-pulse is an isolated GPIO test; do not combine with other diagnostics')
    if args.r01_direct_micro_sensitivity:
        valid_step = 1 <= abs(args.r01_test_step_us) <= 8
    elif args.r01_test_step_us > 100:
        valid_step = (args.r01_test_step_us <= 200 and
                      args.r01_explicit_arm and args.production_loop_r01_test and
                      args.r01_absolute_anchor_adc > 0 and
                      args.r01_position_limit_adc <= 64 and
                      args.r01_test_timeout_ms <= 6000)
    else:
        valid_step = 1 <= args.r01_test_step_us <= 100
    if not valid_step:
        parser.error('--r01-test-step-us must be 1..100 us; guarded explicit direct steps may be 101..200 us, or signed 1..8 us in direct micro mode')
    if not 1 <= args.r01_position_limit_adc <= 300:
        parser.error('--r01-position-limit-adc must be in 1..300 ADC counts')
    if not 0 <= args.r01_absolute_anchor_adc <= 4095:
        parser.error('--r01-absolute-anchor-adc must be 0..4095')
    if not 0 <= args.r01_adc_jump_limit_count <= 16:
        parser.error('--r01-adc-jump-limit-count must be in 0..16')
    if args.r01_adc_jump_limit_count and not (
            args.production_loop_r01_test and args.r01_explicit_arm and
            args.r01_absolute_anchor_adc > 0 and args.r01_position_limit_adc <= 24 and
            args.r01_test_timeout_ms <= 6000):
        parser.error('ADC jump clamp requires an explicitly armed R01 test with absolute anchor, <=24 ADC guard and <=6s timeout')
    if args.r01_absolute_anchor_adc and not args.production_loop_r01_test:
        parser.error('--r01-absolute-anchor-adc requires --production-loop-r01-test')
    if args.r01_fixed_feedback_origin and not (
            args.production_loop_r01_test and args.r01_explicit_arm and
            args.r01_absolute_anchor_adc > 0 and args.r01_position_limit_adc <= 212 and
            args.r01_test_timeout_ms <= 6000):
        parser.error('--r01-fixed-feedback-origin requires explicit guarded R01, an absolute ADC origin, <=212 ADC travel and <=6s timeout')
    explicit_bounded_direct = (args.r01_explicit_arm and args.production_loop_r01_test and
                               not args.r01_test_staircase and
                               not args.r01_direct_micro_sensitivity and
                               10 <= args.r01_test_step_us <= 200 and
                               (args.r01_test_step_us <= 100 or
                                (args.r01_absolute_anchor_adc > 0 and
                                 args.r01_position_limit_adc <= 64 and
                                 args.r01_test_timeout_ms <= 6000)))
    explicit_endpoint_micro_staircase = (args.r01_explicit_arm and
                                          args.production_loop_r01_test and
                                          args.r01_test_staircase and
                                          args.r01_staircase_hold_endpoint and
                                          1 <= args.r01_staircase_range_us <= 3)
    explicit_stop_on_motion_staircase = (args.r01_explicit_arm and
                                         args.production_loop_r01_test and
                                         args.r01_test_staircase and
                                         args.r01_staircase_hold_endpoint and
                                         args.r01_staircase_stop_on_motion)
    explicit_guarded_clearance_staircase = (explicit_stop_on_motion_staircase and
                                            args.r01_test_step_us == 1 and
                                            1 <= args.r01_staircase_range_us <= 20 and
                                            args.r01_position_limit_adc <= 24 and
                                            args.r01_absolute_anchor_adc > 0 and
                                            args.r01_test_timeout_ms <= 6000)
    staircase_direction = (1 if args.r01_staircase_direction == 'increasing' else
                           -1 if args.r01_staircase_direction == 'decreasing' else
                           (-1 if args.r01_anchor_pulse_us > 1500 else 1))
    staircase_endpoint_pulse_us = (args.r01_anchor_pulse_us +
                                   staircase_direction * args.r01_staircase_range_us)
    explicit_absolute_guarded_staircase = (args.r01_explicit_arm and
                                           args.production_loop_r01_test and
                                           args.r01_test_staircase and
                                           args.r01_staircase_hold_endpoint and
                                           1 <= args.r01_staircase_range_us <=
                                           (160 if args.r01_test_max_duty <= 220 else 120) and
                                           args.r01_test_step_us == 1 and
                                           args.r01_absolute_anchor_adc > 0 and
                                           args.r01_position_limit_adc <= 212 and
                                           args.r01_test_timeout_ms <= 6000 and
                                           600 <= staircase_endpoint_pulse_us <= 2400)
    explicit_guarded_target_staircase = (args.r01_explicit_arm and
                                           args.production_loop_r01_test and
                                           args.r01_test_staircase and
                                           args.r01_staircase_hold_endpoint and
                                           not args.r01_staircase_stop_on_motion and
                                           args.r01_test_step_us == 1 and
                                           1 <= args.r01_staircase_range_us <= 20 and
                                           args.r01_position_limit_adc <= 32 and
                                           args.r01_absolute_anchor_adc > 0 and
                                           args.r01_test_timeout_ms <= 6000 and
                                           600 <= staircase_endpoint_pulse_us <= 2400)
    explicit_guarded_micro_boost = (args.r01_explicit_arm and
                                    args.production_loop_r01_test and
                                    args.r01_test_staircase and
                                    args.r01_staircase_hold_endpoint and
                                    (args.r01_staircase_micro_60ms or args.r01_staircase_micro_window_ms is not None) and
                                    args.r01_test_step_us == 1 and
                                    1 <= args.r01_staircase_range_us <= 3 and
                                    args.r01_position_limit_adc <= 32 and
                                    args.r01_absolute_anchor_adc > 0 and
                                    args.r01_test_timeout_ms <= 6000)
    explicit_preloaded_micro_boost = (args.r01_explicit_arm and
                                      args.production_loop_r01_test and
                                      args.r01_direct_micro_sensitivity and
                                      args.r01_preload_step_us != 0 and
                                      args.r01_preload_hold_ms >= 20 and
                                      args.r01_position_limit_adc <= 32 and
                                      args.r01_absolute_anchor_adc > 0 and
                                      args.r01_test_timeout_ms <= 6000)
    explicit_direct_micro_boost = (args.r01_explicit_arm and
                                   args.production_loop_r01_test and
                                   args.r01_direct_micro_sensitivity and
                                   args.r01_preload_step_us == 0 and
                                   abs(args.r01_test_step_us) == 3 and
                                   args.r01_test_micro_kick_ms <= 10 and
                                   args.r01_test_micro_window_ms <= 250 and
                                   args.r01_position_limit_adc <= 24 and
                                   args.r01_absolute_anchor_adc > 0 and
                                   args.r01_test_timeout_ms <= 6000)
    explicit_postcoast_adc_snapshot = (
        args.adc_subsample_diagnostic and args.adc_vdd_each_batch and
        not args.r01_adc_capture_on_output and
        args.production_loop_r01_test and args.r01_explicit_arm and
        args.r01_test_staircase and args.r01_staircase_hold_endpoint and
        args.r01_staircase_stop_on_motion and args.r01_test_step_us == 1 and
        1 <= args.r01_staircase_range_us <= 3 and
        args.r01_position_limit_adc <= 24 and
        args.r01_absolute_anchor_adc > 0 and
        args.r01_test_max_duty <= 220 and args.r01_test_timeout_ms <= 4000)
    explicit_bounded_direct_no_trace = (
        args.r01_explicit_arm and args.production_loop_r01_test and
        not args.r01_test_staircase and not args.r01_direct_micro_sensitivity and
        10 <= args.r01_test_step_us <= 100 and
        args.r01_absolute_anchor_adc > 0 and args.r01_position_limit_adc <= 24 and
        args.r01_test_max_duty <= 220 and args.r01_test_timeout_ms <= 4000)
    if args.r01_disable_micro_trace and not (
            explicit_postcoast_adc_snapshot or explicit_bounded_direct_no_trace):
        parser.error('--r01-disable-micro-trace requires a guarded single direct step or paired post-coast ADC/VDD staircase')
    explicit_diagnostic_duty_limit = (500 if preload_force_ramp_allowed else
                                      350 if (explicit_guarded_target_staircase or
                                               explicit_absolute_course_staircase) else
                                      350 if (explicit_preloaded_micro_boost or
                                               explicit_direct_micro_boost or
                                               explicit_guarded_clearance_staircase) else
                                     240 if explicit_guarded_micro_boost else
                                      220 if (explicit_absolute_guarded_staircase or
                                              args.r01_direct_micro_sensitivity or
                                             explicit_bounded_direct or
                                             explicit_stop_on_motion_staircase or
                                             explicit_endpoint_micro_staircase or
                                             explicit_absolute_guarded_staircase) else 150)
    if args.r01_explicit_arm and (not (args.internal_step_test or args.production_loop_r01_test) or (args.force_coast and not args.r01_lcd_only_test) or
                                  args.direction_probe or args.r04_ui_redraw_stress or
                                  (args.adc_subsample_diagnostic and
                                   not (args.r01_adc_capture_on_output or
                                        explicit_postcoast_adc_snapshot)) or
                                  args.r01_test_max_duty > explicit_diagnostic_duty_limit or
                                  (args.r01_test_staircase and not 1 <= args.r01_test_step_us <= 50) or
                                  (not args.r01_test_staircase and not args.r01_direct_micro_sensitivity and not explicit_bounded_direct) or
                                  (args.r01_direct_micro_sensitivity and not 1 <= abs(args.r01_test_step_us) <= 8)):
        parser.error('--r01-explicit-arm requires a bounded LCDM step, no force-coast/direction/timing/subsample mode, and duty within its guarded diagnostic limit')
    if args.r01_direct_micro_sensitivity and not (args.production_loop_r01_test and args.r01_explicit_arm and 1 <= abs(args.r01_test_step_us) <= 8 and (not args.r01_test_staircase or (args.r01_staircase_stop_on_motion and args.r01_staircase_hold_endpoint and args.r01_test_step_us == 1))):
        parser.error('--r01-direct-micro-sensitivity requires an explicitly armed 1..8 us test; staircase mode requires 1-us stop-on-motion')
    production_loop_duty_limit = (500 if preload_force_ramp_allowed else
                                  350 if (explicit_guarded_target_staircase or
                                          explicit_absolute_course_staircase) else
                                  350 if (explicit_preloaded_micro_boost or
                                          explicit_direct_micro_boost or
                                          explicit_guarded_clearance_staircase) else
                                  240 if explicit_guarded_micro_boost else
                                  220 if (explicit_absolute_guarded_staircase or
                                          args.r01_direct_micro_sensitivity or
                                          explicit_bounded_direct or
                                          explicit_stop_on_motion_staircase or
                                          explicit_endpoint_micro_staircase or
                                          explicit_absolute_guarded_staircase) else 150)
    if args.production_loop_r01_test and (args.r01_test_max_duty > production_loop_duty_limit or
            (args.r01_test_staircase and not 1 <= args.r01_test_step_us <= 50) or
            (not args.r01_test_staircase and not args.r01_direct_micro_sensitivity and not explicit_bounded_direct) or
            (args.r01_direct_micro_sensitivity and not 1 <= abs(args.r01_test_step_us) <= 8)):
        parser.error('--production-loop-r01-test requires a bounded staircase/direct step and the configured diagnostic duty limit')
    if args.production_lcdm and args.profile != 'lcdm':
        parser.error('--production-lcdm requires --profile lcdm')
    if args.production_feedback_phase and not (args.production_lcdm or args.production_loop_r01_test):
        parser.error('--production-feedback-phase requires --production-lcdm or the guarded production-loop R01 test')
    if args.r15_adc_fault_injection and not (
            args.profile == 'lcdm' and args.production_lcdm and args.force_coast):
        parser.error('--r15-adc-fault-injection requires --profile lcdm --production-lcdm --force-coast')
    if args.production_lcdm and (args.internal_step_test or args.r04_ui_redraw_stress):
        parser.error('--production-lcdm cannot be combined with diagnostic test modes')
    if args.lcdm_motion_phase_test and (args.profile != 'lcdm' or args.production_lcdm or
                                        args.internal_step_test or args.production_loop_r01_test or
                                        args.force_coast or args.r01_touch_jog):
        parser.error('--lcdm-motion-phase-test requires the LCDM runtime feedback loop and cannot combine with other motion diagnostics')
    if not 180 <= args.motion_phase_duty <= 450:
        parser.error('--motion-phase-duty must be in 180..450 permille to pass the H-bridge reversal gate')
    if not 60 <= args.motion_phase_timeout_ms <= 800:
        parser.error('--motion-phase-timeout-ms must be in 60..800 ms')
    if not 10 <= args.motion_phase_step_us <= 300:
        parser.error('--motion-phase-step-us must be in 10..300 us')
    if (not 500 <= args.motion_phase_base_pulse_us <= 2500 or
            (args.motion_phase_direction == 'forward' and
             args.motion_phase_base_pulse_us + args.motion_phase_step_us > 2500) or
            (args.motion_phase_direction == 'reverse' and
             args.motion_phase_base_pulse_us - args.motion_phase_step_us < 500)):
        parser.error('motion-phase base and signed step must stay within 500..2500 us')
    if not 8 <= args.motion_phase_position_limit_adc <= 500:
        parser.error('--motion-phase-position-limit-adc must be in 8..500 counts')
    if args.production_loop_r01_test and (args.profile != 'lcdm' or args.internal_step_test or args.production_lcdm or args.r04_ui_redraw_stress):
        parser.error('--production-loop-r01-test selects its own production LCDM and internal step flags')
    if args.disable_tjc_lcdm and not (args.production_loop_r01_test and args.r01_explicit_arm):
        parser.error('--disable-tjc-lcdm is limited to an explicitly armed production-loop R01 diagnostic')
    if args.r01_external_input_test and not (
            args.production_loop_r01_test and args.r01_explicit_arm and
            not args.r01_test_staircase and args.r01_direct_micro_sensitivity and
            args.r01_position_limit_adc <= 32 and args.r01_absolute_anchor_adc > 0 and
            args.r01_test_max_duty <= 220 and args.r01_test_timeout_ms <= 6000):
        parser.error('--r01-external-input-test requires an explicitly armed, bounded TSSOP20 production-loop R01 test with no internal sweep')
    if args.r01_high_res_trace and not args.production_loop_r01_test:
        parser.error('--r01-high-res-trace requires --production-loop-r01-test')
    if args.r01_touch_jog and not args.production_loop_r01_test:
        parser.error('--r01-touch-jog requires --production-loop-r01-test')
    if not 1 <= args.r01_touch_jog_max_duty <= 300:
        parser.error('--r01-touch-jog-max-duty must be in 1..300 permille')
    if args.r01_touch_jog and not 1 <= args.r01_touch_jog_brake_duty <= args.r01_touch_jog_max_duty:
        parser.error('--r01-touch-jog-brake-duty must be positive and no larger than max duty')
    if args.r01_touch_jog and not 1 <= args.r01_touch_jog_max_brake_ms < args.r01_touch_jog_max_ms:
        parser.error('--r01-touch-jog-max-brake-ms must be positive and less than the hard timeout')
    if args.r01_touch_jog and not 1 <= args.r01_touch_jog_min_brake_duty <= args.r01_touch_jog_brake_duty:
        parser.error('--r01-touch-jog-min-brake-duty must be positive and no larger than brake duty')
    if not 1 <= args.r01_touch_jog_position_limit_adc <= 32:
        parser.error('--r01-touch-jog-position-limit-adc must be in 1..32 ADC counts')
    if not 1 <= args.r01_touch_jog_target_step_adc <= args.r01_touch_jog_position_limit_adc:
        parser.error('--r01-touch-jog-target-step-adc must be positive and no larger than the position limit')
    if not 1 <= args.r01_touch_jog_brake_lead_adc < args.r01_touch_jog_target_step_adc:
        parser.error('--r01-touch-jog-brake-lead-adc must be positive and less than the target step')
    if not 1 <= args.r01_touch_jog_max_ms <= 400:
        parser.error('--r01-touch-jog-max-ms must be in 1..400 milliseconds')
    if not 1 <= args.r01_touch_jog_max_drive_ms < args.r01_touch_jog_max_ms:
        parser.error('--r01-touch-jog-max-drive-ms must be positive and less than the hard timeout')
    if args.adc_subsample_diagnostic and not (args.internal_step_test or args.production_loop_r01_test):
        parser.error('--adc-subsample-diagnostic requires --internal-step-test or a guarded R01 production-loop test')
    if args.adc_vdd_each_batch and not args.adc_subsample_diagnostic:
        parser.error('--adc-vdd-each-batch requires --adc-subsample-diagnostic')
    if args.adc_sample_count != 4 and not (
            args.production_loop_r01_test and args.r01_explicit_arm and
            args.adc_subsample_diagnostic and args.adc_vdd_each_batch):
        parser.error('--adc-sample-count 8 requires explicitly armed R01 with paired ADC/VDD diagnostics')
    if args.r01_adc_capture_on_output and not (
            args.production_loop_r01_test and args.r01_explicit_arm and
            args.adc_subsample_diagnostic and args.adc_vdd_each_batch and
            args.r01_test_timeout_ms <= 6000 and
            (args.r01_position_limit_adc <= 24 or
             explicit_guarded_target_staircase or
             explicit_absolute_guarded_staircase or
             (args.r01_test_staircase and args.r01_staircase_stop_on_motion and
              args.r01_staircase_hold_endpoint and
              args.r01_staircase_range_us <= 200 and
              args.r01_absolute_anchor_adc > 0 and
              args.r01_position_limit_adc <= 212))):
        parser.error('--r01-adc-capture-on-output requires guarded explicit R01 plus paired PA4/VDD diagnostics')
    if args.adc_long_sample_diagnostic and not (
            (args.force_coast and args.profile == 'lcdm') or
            (args.adc_subsample_diagnostic and args.production_loop_r01_test)):
        parser.error('--adc-long-sample-diagnostic requires force-coast LCDM or paired ADC diagnostics in guarded production-loop R01 test')
    if args.r04_ui_redraw_stress and not (args.internal_step_test and args.profile == 'lcdm'):
        parser.error('--r04-ui-redraw-stress requires --profile lcdm --internal-step-test')
    source = (ROOT / 'src/app_entry.c').read_text()
    match = re.search(r'#define LCDM_SERVO_FW_TAG " (V10\.[0-9]+)[A-Za-z0-9]*"', source)
    if not match:
        parser.error('Expected the current V10.x version in src/app_entry.c')
    version = match.group(1)
    flags = (PRODUCTION_LCDM_FLAGS if (args.production_lcdm or args.production_loop_r01_test) else
             (FLAGS if args.profile == 'lcdm' else GENERIC_FLAGS))
    if args.production_feedback_phase:
        flags = flags + ['SERVO_ENABLE_LCDM_PRODUCTION_PHASE=1']
    if args.r01_disable_micro_trace:
        flags = flags + ['SERVO_R01_TEST_DISABLE_MICRO_TRACE=1']
    if args.tjc_soft_tx:
        if args.profile != 'lcdm':
            parser.error('--tjc-soft-tx requires the TSSOP20 LCDM profile')
        flags = flags + ['SERVO_TJC_SOFT_TX=1']
    if args.production_loop_r01_test:
        flags = flags + ['SERVO_ALLOW_INTERNAL_STEP_TEST=1', 'SERVO_ENABLE_INTERNAL_STEP_TEST=1',
                         'SERVO_R01_EXPLICIT_ARM=1', 'SERVO_R01_PRODUCTION_LOOP_TEST=1',
                         f'SERVO_R01_TEST_POSITION_LIMIT_ADC={args.r01_position_limit_adc}',
                         f'SERVO_R01_TEST_ABSOLUTE_ANCHOR_ADC={args.r01_absolute_anchor_adc}',
                         f'SERVO_R01_TEST_FIXED_FEEDBACK_ORIGIN={1 if args.r01_fixed_feedback_origin else 0}',
                         f'SERVO_R01_TEST_ANCHOR_PULSE_US={args.r01_anchor_pulse_us}',
                         f'SERVO_R01_TEST_MAX_DUTY={args.r01_test_max_duty}',
                         f'SERVO_R01_TEST_COUNTERDRIVE_DUTY={args.r01_counterdrive_duty}',
                         f'SERVO_R01_TEST_STEP_US={args.r01_test_step_us}',
                         f'SERVO_R01_TEST_REVERSE_PAUSE_MS={args.r01_test_reverse_pause_ms}U',
                         f'SERVO_R01_TEST_DWELL_MS={args.r01_test_dwell_ms}U',
                         f'SERVO_R01_TEST_STAIRCASE_RANGE_US={args.r01_staircase_range_us}',
                         f'SERVO_R01_TEST_STAIRCASE_HOLD_MS={args.r01_staircase_hold_ms}',
                         f'SERVO_R01_TEST_DIRECT_HOLD_MS={args.r01_direct_hold_ms}',
                         f'SERVO_R01_TEST_DIRECT_PREHOLD_MS={args.r01_direct_prehold_ms}',
                         f'SERVO_R01_TEST_PRELOAD_STEP_US={args.r01_preload_step_us}',
                         f'SERVO_R01_TEST_PRELOAD_HOLD_MS={args.r01_preload_hold_ms}',
                         f'SERVO_R01_TEST_PRELOAD_FORCE_RAMP={1 if args.r01_preload_force_ramp else 0}',
                         f'SERVO_R01_TEST_MICRO_KICK_MS={args.r01_test_micro_kick_ms}',
                         f'SERVO_R01_TEST_DIRECT_MICRO_WINDOW_MS={args.r01_test_micro_window_ms}',
                         f'SERVO_R01_TEST_MICRO_PREBRAKE_LEAD_ADC={args.r01_micro_prebrake_lead_adc}',
                         f'SERVO_R01_TEST_ACTIVE_BRAKE_LEAD_ADC={args.r01_active_brake_lead_adc}',
                         f'SERVO_R01_TEST_ACTIVE_BRAKE_DUTY={args.r01_active_brake_duty}',
                         f'SERVO_R01_TEST_TIMEOUT_MS={args.r01_test_timeout_ms}',
                         f'SERVO_R01_TEST_ADC_JUMP_LIMIT_COUNT={args.r01_adc_jump_limit_count}']
        if args.r01_direct_micro_sensitivity:
            flags.append('SERVO_R01_TEST_DIRECT_MICRO_SENSITIVITY=1')
        if args.r01_micro_counterdrive_ms:
            flags.append(f'SERVO_R01_TEST_MICRO_COUNTERDRIVE_MS={args.r01_micro_counterdrive_ms}')
        if args.r01_filter_shift is not None:
            flags.append(f'SERVO_ADC_FILTER_SHIFT_OVERRIDE={args.r01_filter_shift}')
        if args.r01_high_res_trace:
            flags.append('SERVO_R01_HIGH_RES_TRACE=1')
        if args.r01_external_input_test:
            flags.append('SERVO_R01_EXTERNAL_INPUT_TEST=1')
        if args.r01_touch_jog:
            flags += ['SERVO_R01_TOUCH_JOG_TEST=1',
                      f'SERVO_R01_TOUCH_JOG_TARGET_STEP_ADC={args.r01_touch_jog_target_step_adc}',
                      f'SERVO_R01_TOUCH_JOG_BRAKE_LEAD_ADC={args.r01_touch_jog_brake_lead_adc}',
                      f'SERVO_R01_TOUCH_JOG_BRAKE_DUTY={args.r01_touch_jog_brake_duty}',
                      f'SERVO_R01_TOUCH_JOG_MAX_BRAKE_MS={args.r01_touch_jog_max_brake_ms}',
                      f'SERVO_R01_TOUCH_JOG_MIN_BRAKE_DUTY={args.r01_touch_jog_min_brake_duty}',
                      f'SERVO_R01_TOUCH_JOG_MAX_DUTY={args.r01_touch_jog_max_duty}',
                      f'SERVO_R01_TOUCH_JOG_POSITION_LIMIT_ADC={args.r01_touch_jog_position_limit_adc}',
                      f'SERVO_R01_TOUCH_JOG_MAX_MS={args.r01_touch_jog_max_ms}',
                      f'SERVO_R01_TOUCH_JOG_MAX_DRIVE_MS={args.r01_touch_jog_max_drive_ms}']
        if args.r01_test_staircase:
            flags.append('SERVO_R01_TEST_STAIRCASE=1')
            flags.append(f'SERVO_R01_TEST_STAIRCASE_PREHOLD_MS={args.r01_staircase_prehold_ms}')
        if args.r01_staircase_hold_endpoint:
            flags.append('SERVO_R01_TEST_STAIRCASE_HOLD_ENDPOINT=1')
        staircase_direction = {'toward-center': 0, 'increasing': 1, 'decreasing': -1}[
            args.r01_staircase_direction]
        if args.r01_test_staircase:
            flags.append(f'SERVO_R01_TEST_STAIRCASE_DIRECTION={staircase_direction}')
        if args.r01_staircase_stop_on_motion:
            flags += ['SERVO_R01_TEST_STAIRCASE_STOP_ON_MOTION=1',
                      f'SERVO_R01_TEST_MOTION_CONFIRM_ADC={args.r01_motion_confirm_adc}U',
                      f'SERVO_R01_TEST_MOTION_CONFIRM_SAMPLES={args.r01_motion_confirm_samples}U']
        if args.r01_stop_brake_ms:
            flags.append(f'SERVO_R01_TEST_STOP_BRAKE_MS={args.r01_stop_brake_ms}U')
        if args.r01_staircase_micro_60ms:
            flags.append('SERVO_R01_TEST_STAIRCASE_MICRO_WINDOW_MS=60')
        if args.r01_staircase_micro_window_ms is not None:
            flags.append(f'SERVO_R01_TEST_STAIRCASE_MICRO_WINDOW_MS={args.r01_staircase_micro_window_ms}')
        if args.r01_lcd_only_test:
            flags.append('SERVO_R01_LCD_ONLY_TEST=1')
        if args.r01_center_return_test:
            flags.append('SERVO_R01_CENTER_RETURN_TEST=1')
    if args.lcdm_motion_phase_test:
        flags = [flag for flag in flags if flag != 'SERVO_TJC_RX_ENABLE=1']
        flags += ['SERVO_TJC_RX_ENABLE=0', 'SERVO_ENABLE_LCDM_MOTION_PHASE_TEST=1',
                  f'SERVO_LCDM_MOTION_PHASE_TIMEOUT_MS={args.motion_phase_timeout_ms}',
                  f'SERVO_LCDM_MOTION_PHASE_MAX_DUTY_PERMILLE={args.motion_phase_duty}',
                  f'SERVO_LCDM_MOTION_PHASE_STEP_US={args.motion_phase_step_us}',
                  f'SERVO_LCDM_MOTION_PHASE_DIRECTION={1 if args.motion_phase_direction == "reverse" else 0}',
                  f'SERVO_LCDM_MOTION_PHASE_BASE_PULSE_US={args.motion_phase_base_pulse_us}',
                  f'SERVO_LCDM_MOTION_PHASE_POSITION_LIMIT_ADC={args.motion_phase_position_limit_adc}']
    if args.pa6_single_pulse:
        flags = ['LTO=1', 'BOARD_TSSOP20_DEBUG_PINS=1', 'SERVO_ENABLE_LCDM_RUNTIME_UI_TEST=0',
                 'SERVO_ENABLE_TJC_LCDM=0', 'SERVO_ENABLE_COMM=0',
                 'SERVO_PA6_SINGLE_PULSE_TEST=1', 'SERVO_PA6_SINGLE_PULSE_WIDTH_US=100']
    if args.internal_step_test:
        # The diagnostic is armed and observed over SWD; touch RX is unused and
        # reserving it costs scarce RAM needed by the telemetry/stack budget.
        flags = [flag for flag in flags if flag != 'SERVO_TJC_RX_ENABLE=1']
        flags = flags + ['SERVO_TJC_RX_ENABLE=0']
        flags = flags + ['SERVO_ALLOW_INTERNAL_STEP_TEST=1', 'SERVO_ENABLE_INTERNAL_STEP_TEST=1',
                         'SERVO_R01_TEST_DUTY_INVERT=1',
                         f'SERVO_R01_TEST_MAX_DUTY={args.r01_test_max_duty}',
                         f'SERVO_R01_TEST_STEP_US={args.r01_test_step_us}']
        if args.r01_explicit_arm:
            flags = flags + ['SERVO_R01_EXPLICIT_ARM=1']
    if args.disable_tjc_rx:
        flags = [flag for flag in flags if not flag.startswith('SERVO_TJC_RX_ENABLE=')]
        flags = flags + ['SERVO_TJC_RX_ENABLE=0']
    if args.disable_tjc_lcdm:
        flags = [flag for flag in flags if not flag.startswith('SERVO_ENABLE_TJC_LCDM=')]
        flags += ['SERVO_ENABLE_TJC_LCDM=0', 'SERVO_TJC_RX_ENABLE=0']
    if args.production_loop_r01_test:
        flags = [flag for flag in flags if not flag.startswith('SERVO_R01_TEST_DEADBAND_COUNT=')]
        flags = flags + [f'SERVO_R01_TEST_DEADBAND_COUNT={args.r01_test_deadband_count}U']
        flags = [flag for flag in flags if not flag.startswith('SERVO_R01_TEST_CLOSE_BOOST_DUTY=')]
        flags = flags + [f'SERVO_R01_TEST_CLOSE_BOOST_DUTY={args.r01_test_close_boost_duty}']
    if args.r04_ui_redraw_stress:
        flags = flags + ['SERVO_R04_UI_REDRAW_STRESS=1', 'SERVO_R04_TIMING_TRACE=1']
    if args.adc_subsample_diagnostic:
        flags = flags + ['SERVO_ADC_SUBSAMPLE_DIAGNOSTIC=1']
    flags = flags + [f'SERVO_ADC_SAMPLE_COUNT={args.adc_sample_count}']
    if args.adc_vdd_each_batch:
        flags = flags + ['SERVO_ADC_VDD_EACH_DIAG_BATCH=1']
    if args.r01_adc_capture_on_output:
        flags = flags + ['SERVO_R01_ADC_CAPTURE_ON_OUTPUT=1']
    if args.adc_long_sample_diagnostic:
        flags = flags + ['SERVO_ADC_LONG_SAMPLE_DIAGNOSTIC=1']
    if args.force_coast:
        flags = flags + ['SERVO_HBRIDGE_FORCE_COAST=1']
    if args.r15_adc_fault_injection:
        flags = flags + ['SERVO_R15_ADC_FAULT_INJECTION=1']
    if args.direction_probe:
        if not args.force_coast or not args.internal_step_test:
            parser.error('--direction-probe requires --internal-step-test --force-coast')
        flags = flags + ['SERVO_DIRECTION_PROBE=1', f'SERVO_DIRECTION_PULSE_US={args.probe_pulse_us}']
    if args.vrefint_settle_fix:
        if not ((args.direction_probe and args.probe_pulse_us == 160) or
                (args.production_loop_r01_test and args.r01_touch_jog) or
                (args.production_loop_r01_test and args.r01_explicit_arm and
                 args.r01_test_max_duty <= 180 and args.r01_position_limit_adc <= 212 and
                 args.r01_absolute_anchor_adc > 0 and args.r01_test_timeout_ms <= 6000)):
            parser.error('--vrefint-settle-fix requires a coast-only probe, bounded touch jog, or explicitly armed <=180 permille R01 test with absolute position guard and <=6s timeout')
        flags = flags + ['SERVO_VREFINT_SETTLE_FIX=1']
    if args.adc_pair_time_tag:
        if not args.vrefint_settle_fix or not args.direction_probe:
            parser.error('--adc-pair-time-tag requires --vrefint-settle-fix and --direction-probe')
        flags = flags + ['SERVO_ADC_PAIR_TIME_TAG=1']
    default_name = ('V10.6_TSSOP20_PA6_SINGLE_PULSE_100US' if args.pa6_single_pulse else
                    ('V10.6_R10_R16_MOTION_PHASE_CANDIDATE_20261125' if args.lcdm_motion_phase_test else
                    (version + '_internal_step' if args.internal_step_test else
                     (version if args.profile == 'lcdm' else version + '_generic'))))
    out = args.output or ROOT / 'build/releases' / default_name
    out.mkdir(parents=True, exist_ok=False)
    sdk_dir = ROOT / 'firmware/toolchains'
    sdk_meta = json.loads((sdk_dir / 'manifest.json').read_text())
    sdk = sdk_dir / sdk_meta['archive']
    if hashlib.sha256(sdk.read_bytes()).hexdigest() != sdk_meta['sha256']:
        raise SystemExit('Pinned SDK checksum mismatch')
    files = [ROOT / 'Makefile']
    for folder in ['src', 'inc', 'ld']:
        files += sorted(p for p in (ROOT / folder).rglob('*') if p.is_file())
    hashes = {str(p.relative_to(ROOT)): hashlib.sha256(p.read_bytes()).hexdigest() for p in files}
    archive = out / 'source.tar.gz'
    with tarfile.open(archive, 'w:gz') as tar:
        for path in files:
            tar.add(path, arcname=str(path.relative_to(ROOT)))
    ssh = ['ssh', '-o', 'BatchMode=yes', '-o', 'ConnectTimeout=8', args.host]
    remote = subprocess.check_output(ssh + ['mktemp -d /tmp/servo_v10_build.XXXXXX'], text=True).strip()
    if not re.fullmatch(r'/tmp/servo_v10_build\.[A-Za-z0-9]+', remote):
        raise SystemExit('Unexpected Ubuntu build directory')

    def cleanup_remote_build():
        cleanup = subprocess.run(ssh + ['rm -rf -- ' + shlex.quote(remote)],
                                 capture_output=True, text=True)
        if cleanup.returncode:
            print('WARNING: Ubuntu temporary build directory cleanup failed:', remote)
            if cleanup.stderr:
                print(cleanup.stderr.strip())
        return cleanup.returncode == 0

    atexit.register(cleanup_remote_build)
    for path, name in [(archive, 'source.tar.gz'), (sdk, 'sdk.tar.gz')]:
        subprocess.run(['scp', str(path), args.host + ':' + remote + '/' + name], check=True)
    command = (
        f'cd {shlex.quote(remote)} && mkdir project sdk && '
        'tar -xzf source.tar.gz -C project && tar -xzf sdk.tar.gz -C sdk && '
        'arm-none-eabi-gcc --version && cd project && '
        f'make -j4 PY32_SDK={shlex.quote(remote + "/sdk")} ' + ' '.join(flags)
    )
    print(f'Building {version} ({args.profile}) in Ubuntu: {remote}', flush=True)
    with (out / 'build.log').open('w') as log:
        result = subprocess.run(ssh + [command], stdout=log, stderr=subprocess.STDOUT)
    if result.returncode:
        print((out / 'build.log').read_text()[-4000:])
        raise SystemExit(result.returncode)
    build_log = (out / 'build.log').read_text(errors='replace')
    if args.r15_adc_fault_injection and '-DSERVO_R15_ADC_FAULT_INJECTION=1' not in build_log:
        raise SystemExit('R15 ADC injection macro is absent from the compiler command; candidate rejected')
    if args.production_feedback_phase and '-DSERVO_ENABLE_LCDM_PRODUCTION_PHASE=1' not in build_log:
        raise SystemExit('Production feedback-phase macro is absent from the compiler command; candidate rejected')
    if args.lcdm_motion_phase_test and (
            '-DSERVO_ENABLE_LCDM_MOTION_PHASE_TEST=1' not in build_log or
            '-DSERVO_ENABLE_LCDM_RUNTIME_UI_TEST=1' not in build_log or
            f'-DSERVO_LCDM_MOTION_PHASE_TIMEOUT_MS={args.motion_phase_timeout_ms}U' not in build_log or
            f'-DSERVO_LCDM_MOTION_PHASE_MAX_DUTY_PERMILLE={args.motion_phase_duty}U' not in build_log):
        raise SystemExit('Motion-phase candidate is missing its feature, timeout, duty cap, or runtime-feedback macro; candidate rejected')
    if args.lcdm_motion_phase_test and (
            f'-DSERVO_LCDM_MOTION_PHASE_STEP_US={args.motion_phase_step_us}U' not in build_log or
            f'-DSERVO_LCDM_MOTION_PHASE_DIRECTION={1 if args.motion_phase_direction == "reverse" else 0}' not in build_log or
            f'-DSERVO_LCDM_MOTION_PHASE_BASE_PULSE_US={args.motion_phase_base_pulse_us}U' not in build_log or
            f'-DSERVO_LCDM_MOTION_PHASE_POSITION_LIMIT_ADC={args.motion_phase_position_limit_adc}U' not in build_log):
        raise SystemExit('Motion-phase candidate is missing its PWM step or ADC travel guard; candidate rejected')
    if args.r01_lcd_only_test and '-DSERVO_R01_LCD_ONLY_TEST=1' not in build_log:
        raise SystemExit('Requested LCD-only test macro is absent from the compiler command; candidate rejected')
    if args.production_loop_r01_test and f'-DSERVO_R01_TEST_POSITION_LIMIT_ADC={args.r01_position_limit_adc}' not in build_log:
        raise SystemExit('Requested R01 ADC displacement guard is absent from the compiler command; candidate rejected')
    if args.production_loop_r01_test and f'-DSERVO_R01_TEST_ABSOLUTE_ANCHOR_ADC={args.r01_absolute_anchor_adc}U' not in build_log:
        raise SystemExit('Requested R01 absolute travel anchor is absent from the compiler command; candidate rejected')
    if args.production_loop_r01_test and f'-DSERVO_R01_TEST_FIXED_FEEDBACK_ORIGIN={1 if args.r01_fixed_feedback_origin else 0}' not in build_log:
        raise SystemExit('Requested R01 fixed feedback-origin mode is absent from the compiler command; candidate rejected')
    if args.production_loop_r01_test and f'-DSERVO_R01_TEST_ANCHOR_PULSE_US={args.r01_anchor_pulse_us}U' not in build_log:
        raise SystemExit('Requested R01 anchor pulse is absent from the compiler command; candidate rejected')
    if args.production_loop_r01_test and f'-DSERVO_R01_TEST_TIMEOUT_MS={args.r01_test_timeout_ms}U' not in build_log:
        raise SystemExit('Requested R01 hard timeout is absent from the compiler command; candidate rejected')
    if args.production_loop_r01_test and f'-DSERVO_R01_TEST_DIRECT_HOLD_MS={args.r01_direct_hold_ms}U' not in build_log:
        raise SystemExit('Requested R01 direct-command limit is absent from the compiler command; candidate rejected')
    if args.production_loop_r01_test and f'-DSERVO_R01_TEST_PRELOAD_STEP_US={args.r01_preload_step_us}' not in build_log:
        raise SystemExit('Requested R01 preload step is absent from the compiler command; candidate rejected')
    if args.production_loop_r01_test and f'-DSERVO_R01_TEST_PRELOAD_HOLD_MS={args.r01_preload_hold_ms}U' not in build_log:
        raise SystemExit('Requested R01 preload duration is absent from the compiler command; candidate rejected')
    if args.production_loop_r01_test and f'-DSERVO_R01_TEST_PRELOAD_FORCE_RAMP={1 if args.r01_preload_force_ramp else 0}' not in build_log:
        raise SystemExit('Requested R01 preload-force mode is absent from the compiler command; candidate rejected')
    if args.production_loop_r01_test and f'-DSERVO_R01_TEST_MICRO_KICK_MS={args.r01_test_micro_kick_ms}U' not in build_log:
        raise SystemExit('Requested R01 diagnostic micro kick is absent from the compiler command; candidate rejected')
    if args.production_loop_r01_test and f'-DSERVO_R01_TEST_DIRECT_MICRO_WINDOW_MS={args.r01_test_micro_window_ms}U' not in build_log:
        raise SystemExit('Requested R01 direct microstep window is absent from the compiler command; candidate rejected')
    if args.production_loop_r01_test and f'-DSERVO_R01_TEST_MICRO_PREBRAKE_LEAD_ADC={args.r01_micro_prebrake_lead_adc}U' not in build_log:
        raise SystemExit('Requested R01 micro prebrake lead is absent from the compiler command; candidate rejected')
    if args.production_loop_r01_test and f'-DSERVO_R01_TEST_DEADBAND_COUNT={args.r01_test_deadband_count}U' not in build_log:
        raise SystemExit('Requested R01 diagnostic deadband is absent from the compiler command; candidate rejected')
    if args.production_loop_r01_test and f'-DSERVO_R01_TEST_CLOSE_BOOST_DUTY={args.r01_test_close_boost_duty}' not in build_log:
        raise SystemExit('Requested R01 diagnostic close boost is absent from the compiler command; candidate rejected')
    if args.production_loop_r01_test and f'-DSERVO_R01_TEST_ADC_JUMP_LIMIT_COUNT={args.r01_adc_jump_limit_count}U' not in build_log:
        raise SystemExit('Requested R01 ADC jump clamp is absent from the compiler command; candidate rejected')
    if args.production_loop_r01_test and f'-DSERVO_R01_TEST_ACTIVE_BRAKE_LEAD_ADC={args.r01_active_brake_lead_adc}U' not in build_log:
        raise SystemExit('Requested R01 active-brake lead is absent from the compiler command; candidate rejected')
    if args.production_loop_r01_test and f'-DSERVO_R01_TEST_ACTIVE_BRAKE_DUTY={args.r01_active_brake_duty}U' not in build_log:
        raise SystemExit('Requested R01 active-brake duty is absent from the compiler command; candidate rejected')
    if args.production_loop_r01_test and f'-DSERVO_R01_TEST_DIRECT_PREHOLD_MS={args.r01_direct_prehold_ms}U' not in build_log:
        raise SystemExit('Requested R01 direct base hold is absent from the compiler command; candidate rejected')
    if args.r01_staircase_hold_endpoint and '-DSERVO_R01_TEST_STAIRCASE_HOLD_ENDPOINT=1' not in build_log:
        raise SystemExit('Requested R01 staircase endpoint hold is absent from the compiler command; candidate rejected')
    if args.r01_test_staircase and f'-DSERVO_R01_TEST_STAIRCASE_DIRECTION={staircase_direction}' not in build_log:
        raise SystemExit('Requested R01 staircase direction is absent from the compiler command; candidate rejected')
    if args.r01_test_staircase and f'-DSERVO_R01_TEST_STAIRCASE_PREHOLD_MS={args.r01_staircase_prehold_ms}U' not in build_log:
        raise SystemExit('Requested R01 staircase base prehold is absent from the compiler command; candidate rejected')
    if args.r01_staircase_stop_on_motion and '-DSERVO_R01_TEST_STAIRCASE_STOP_ON_MOTION=1' not in build_log:
        raise SystemExit('Requested R01 staircase stop-on-motion is absent from the compiler command; candidate rejected')
    if args.r01_staircase_stop_on_motion and f'-DSERVO_R01_TEST_MOTION_CONFIRM_ADC={args.r01_motion_confirm_adc}U' not in build_log:
        raise SystemExit('Requested R01 motion-confirm ADC threshold is absent from the compiler command; candidate rejected')
    if args.r01_staircase_stop_on_motion and f'-DSERVO_R01_TEST_MOTION_CONFIRM_SAMPLES={args.r01_motion_confirm_samples}U' not in build_log:
        raise SystemExit('Requested R01 motion-confirm sample count is absent from the compiler command; candidate rejected')
    if args.r01_stop_brake_ms and f'-DSERVO_R01_TEST_STOP_BRAKE_MS={args.r01_stop_brake_ms}U' not in build_log:
        raise SystemExit('Requested R01 stop-brake duration is absent from the compiler command; candidate rejected')
    expected_micro_window = (60 if args.r01_staircase_micro_60ms else
                             args.r01_staircase_micro_window_ms)
    if expected_micro_window is not None and f'-DSERVO_R01_TEST_STAIRCASE_MICRO_WINDOW_MS={expected_micro_window}' not in build_log:
        raise SystemExit('Requested R01 staircase micro window is absent from the compiler command; candidate rejected')
    if args.r01_micro_counterdrive_ms and f'-DSERVO_R01_TEST_MICRO_COUNTERDRIVE_MS={args.r01_micro_counterdrive_ms}' not in build_log:
        raise SystemExit('Requested diagnostic-only R01 micro counter-drive duration is absent from the compiler command; candidate rejected')
    if args.r01_high_res_trace and '-DSERVO_R01_HIGH_RES_TRACE=1' not in build_log:
        raise SystemExit('R01 high-resolution trace define missing from the compiler command')
    if args.r01_external_input_test and '-DSERVO_R01_EXTERNAL_INPUT_TEST=1' not in build_log:
        raise SystemExit('R01 external-input test define missing from the compiler command')
    if args.r01_filter_shift is not None and f'-DSERVO_ADC_FILTER_SHIFT={args.r01_filter_shift}' not in build_log:
        raise SystemExit('Requested R01 ADC filter shift is absent from the compiler command')
    if f'-DSERVO_ADC_SAMPLE_COUNT={args.adc_sample_count}U' not in build_log:
        raise SystemExit('Requested ADC sample count is absent from the compiler command; candidate rejected')
    if args.tjc_soft_tx and '-DSERVO_TJC_SOFT_TX=1' not in build_log:
        raise SystemExit('Requested PA7 software-TX macro is absent from the compiler command; candidate rejected')
    if args.adc_vdd_each_batch:
        if '-DSERVO_ADC_VDD_EACH_DIAG_BATCH=1' not in build_log:
            raise SystemExit('Requested VDD-per-batch macro is absent from the compiler command; candidate rejected')
    if args.adc_subsample_diagnostic and '-DSERVO_ADC_SUBSAMPLE_DIAGNOSTIC=1' not in build_log:
        raise SystemExit('Requested ADC sub-sample diagnostic macro is absent from the compiler command; candidate rejected')
    if args.r01_adc_capture_on_output and '-DSERVO_R01_ADC_CAPTURE_ON_OUTPUT=1' not in build_log:
        raise SystemExit('Requested output-triggered ADC capture macro is absent from the compiler command; candidate rejected')
    if args.adc_long_sample_diagnostic and '-DSERVO_ADC_LONG_SAMPLE_DIAGNOSTIC=1' not in build_log:
        raise SystemExit('Requested long ADC sample-time diagnostic macro is absent from the compiler command; candidate rejected')
    artifacts = {}
    for ext in ['elf', 'bin', 'hex', 'map']:
        name = 'py32f002_servo.' + ext
        subprocess.run(['scp', args.host + ':' + remote + '/project/build/' + name, str(out / name)], check=True)
        data = (out / name).read_bytes()
        artifacts[name] = {'bytes': len(data), 'sha256': hashlib.sha256(data).hexdigest()}
    image = (out / 'py32f002_servo.bin').read_bytes()
    sp, pc = struct.unpack_from('<II', image)
    if not (8 <= len(image) <= 20096 and sp == 0x20000c00 and pc & 1
            and 0x08000000 <= (pc & ~1) < 0x08000000 + len(image)):
        raise SystemExit('Invalid PY32F002A application size/vector')
    versions = re.findall(rb'P50 V[0-9A-Za-z.]+', image)
    direction_suffix = ('SIMB2P' + str(args.probe_pulse_us) +
                        ('H' if args.adc_pair_time_tag else ('G' if args.vrefint_settle_fix else 'F')))
    expected_suffix = ('R10R16P' if args.lcdm_motion_phase_test else
                       ('SIMB2PA6P' if args.pa6_single_pulse else
                       ('SIMB2R30D' if args.r01_explicit_arm else
                       (direction_suffix if args.direction_probe else
                       ('SIMB2C' if args.force_coast else ('SIMB2' if args.internal_step_test else '')))
                       )))
    expected_version_text = ('P50 V10.6R10R16P' if args.lcdm_motion_phase_test else
                             ('P50 V10.6LCDP50' if args.r01_lcd_only_test else
                             ('P50 V10.6R13LCD' if args.production_loop_r01_test else
                              'P50 ' + version + ('' if args.production_lcdm else expected_suffix))))
    expected_version = expected_version_text.encode()
    if (args.profile == 'lcdm' and not args.pa6_single_pulse and versions != [expected_version]) or (
            args.pa6_single_pulse and versions not in ([], [expected_version])) or (
            args.profile == 'generic' and versions not in ([], [expected_version])):
        raise SystemExit('Unexpected firmware version strings: ' + repr(versions))
    remote_build_cleaned = cleanup_remote_build()
    atexit.unregister(cleanup_remote_build)
    report = dict(version=args.pa6_single_pulse and 'V10.6_SIMB2PA6P' or version, profile=args.profile, pa6_single_pulse=args.pa6_single_pulse, pa6_pulse_width_us=100 if args.pa6_single_pulse else None, production_lcdm=(args.production_lcdm or args.production_loop_r01_test), production_feedback_phase=args.production_feedback_phase, production_loop_r01_test=args.production_loop_r01_test, r01_external_input_test=args.r01_external_input_test, r01_direct_micro_sensitivity=args.r01_direct_micro_sensitivity, r01_micro_counterdrive_ms=args.r01_micro_counterdrive_ms, r01_counterdrive_duty=args.r01_counterdrive_duty, r01_test_deadband_count=args.r01_test_deadband_count, r01_test_close_boost_duty=args.r01_test_close_boost_duty, r01_active_brake_lead_adc=args.r01_active_brake_lead_adc, r01_active_brake_duty=args.r01_active_brake_duty, r01_high_res_trace=args.r01_high_res_trace, r01_adc_filter_shift=args.r01_filter_shift, r01_adc_jump_limit_count=args.r01_adc_jump_limit_count, lcdm_motion_phase_test=args.lcdm_motion_phase_test, motion_phase_duty_permille=args.motion_phase_duty if args.lcdm_motion_phase_test else None, motion_phase_timeout_ms=args.motion_phase_timeout_ms if args.lcdm_motion_phase_test else None, r01_lcd_only_test=args.r01_lcd_only_test, r01_touch_jog=args.r01_touch_jog, r01_touch_jog_target_step_adc=args.r01_touch_jog_target_step_adc if args.r01_touch_jog else None, r01_touch_jog_brake_lead_adc=args.r01_touch_jog_brake_lead_adc if args.r01_touch_jog else None, r01_touch_jog_max_duty=args.r01_touch_jog_max_duty if args.r01_touch_jog else None, r01_touch_jog_position_limit_adc=args.r01_touch_jog_position_limit_adc if args.r01_touch_jog else None, r01_touch_jog_max_ms=args.r01_touch_jog_max_ms if args.r01_touch_jog else None, r01_touch_jog_max_drive_ms=args.r01_touch_jog_max_drive_ms if args.r01_touch_jog else None, tjc_soft_tx=args.tjc_soft_tx, r01_center_return_test=args.r01_center_return_test, r01_test_staircase=args.r01_test_staircase, r01_staircase_hold_endpoint=args.r01_staircase_hold_endpoint, r01_staircase_stop_on_motion=args.r01_staircase_stop_on_motion, r01_motion_confirm_adc=args.r01_motion_confirm_adc, r01_motion_confirm_samples=args.r01_motion_confirm_samples, internal_step_test=(args.internal_step_test or args.production_loop_r01_test), r01_explicit_arm=(args.r01_explicit_arm or args.production_loop_r01_test), r01_test_step_us=args.r01_test_step_us, r01_staircase_range_us=args.r01_staircase_range_us, r01_staircase_hold_ms=args.r01_staircase_hold_ms, r01_test_timeout_ms=args.r01_test_timeout_ms, r01_test_max_duty=args.r01_test_max_duty, r01_test_dwell_ms=args.r01_test_dwell_ms, r01_test_reverse_pause_ms=args.r01_test_reverse_pause_ms, r01_position_limit_adc=args.r01_position_limit_adc, r01_absolute_anchor_adc=args.r01_absolute_anchor_adc, r01_anchor_pulse_us=args.r01_anchor_pulse_us, r04_ui_redraw_stress=args.r04_ui_redraw_stress, adc_subsample_diagnostic=args.adc_subsample_diagnostic, adc_vdd_each_batch=args.adc_vdd_each_batch, r01_adc_capture_on_output=args.r01_adc_capture_on_output, adc_long_sample_diagnostic=args.adc_long_sample_diagnostic, force_coast=args.force_coast, direction_probe=args.direction_probe, probe_pulse_us=args.probe_pulse_us if args.direction_probe else None,
                  r01_staircase_micro_60ms=args.r01_staircase_micro_60ms,
                  r01_staircase_micro_window_ms=expected_micro_window,
                  r01_stop_brake_ms=args.r01_stop_brake_ms,
                  date=datetime.datetime.now().isoformat(), target='py32f002ax5',
                  flags=flags, sdk=sdk_meta, source_files=hashes, artifacts=artifacts,
                  lcdm_version_string_present=bool(versions),
                  initial_sp=hex(sp), reset_pc=hex(pc), remote_build_dir=remote,
                  remote_build_cleaned=remote_build_cleaned,
                  built=True, flashed=False, hardware_stability_verified=False,
                  provenance='Reconstructed V9.6 behavior; not a byte-exact recovery of the original C source')
    report['diagnostic_lcd_ui_disabled'] = args.disable_tjc_lcdm
    report['adc_sample_count'] = args.adc_sample_count
    report['r15_adc_fault_injection'] = args.r15_adc_fault_injection
    report['r01_fixed_feedback_origin'] = args.r01_fixed_feedback_origin
    report['r01_staircase_direction'] = args.r01_staircase_direction
    report['r01_test_micro_kick_ms'] = args.r01_test_micro_kick_ms
    report['r01_test_micro_window_ms'] = args.r01_test_micro_window_ms
    report['r01_micro_prebrake_lead_adc'] = args.r01_micro_prebrake_lead_adc
    report['r01_touch_jog_brake_duty'] = args.r01_touch_jog_brake_duty if args.r01_touch_jog else None
    report['r01_touch_jog_max_brake_ms'] = args.r01_touch_jog_max_brake_ms if args.r01_touch_jog else None
    report['r01_touch_jog_min_brake_duty'] = args.r01_touch_jog_min_brake_duty if args.r01_touch_jog else None
    report['r01_staircase_prehold_ms'] = args.r01_staircase_prehold_ms
    report['r01_direct_prehold_ms'] = args.r01_direct_prehold_ms
    report['r01_preload_step_us'] = args.r01_preload_step_us
    report['r01_preload_hold_ms'] = args.r01_preload_hold_ms
    report['r01_preload_force_ramp'] = args.r01_preload_force_ramp
    (out / 'manifest.json').write_text(json.dumps(report, indent=2) + '\n')
    print((out / 'build.log').read_text()[-650:])
    print('Release saved:', out)
    print('Build passed; not flashed.')


if __name__ == '__main__':
    main()
