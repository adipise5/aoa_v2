#!/usr/bin/env python3
"""
run_simulator.py - Host-side simulator of AoA pipeline

Reads `sim_frames.txt` (generate with `generate_sim.py`) and runs a
simplified version of the firmware pipeline on the host:
  - per-sensor circular buffer + median + confidence
  - weighted fusion + 1-D Kalman filter
  - FSM evaluation using thresholds in data/thresholds.csv
  - elevator command computation

Prints periodic status messages similar to the firmware's log output.
"""
import csv
import os
import sys
import math
from collections import deque

SENSOR_BUF_SIZE = 5
OUTLIER_THRESH = 5.0
K_Q = 0.1
K_R = 1.0

MODE_MAP = {"TAKEOFF":0, "CLIMB":1, "CRUISE":2, "LANDING":3, "":4}
LEVEL_NAMES = ["NORM","CAUT","PROT","OVER"]
MODE_NAMES = ["TOFF","CLMB","CRSE","LAND","????"]


class SensorBuf:
    def __init__(self):
        self.buf = deque(maxlen=SENSOR_BUF_SIZE)

    def push(self, v):
        self.buf.append(v)

    def get_result(self):
        if not self.buf:
            return { 'median': 0.0, 'confidence': 0.0, 'valid': False }
        arr = list(self.buf)
        tmp = sorted(arr)
        n = len(tmp)
        median = tmp[n // 2]
        good = sum(1 for x in tmp if abs(x - median) < OUTLIER_THRESH)
        confidence = float(good) / float(SENSOR_BUF_SIZE)
        valid = (confidence > 0.2)
        return { 'median': median, 'confidence': confidence, 'valid': valid }


class Kalman1D:
    def __init__(self):
        self.k_x = 0.0
        self.k_p = 1.0

    def update(self, meas):
        # if measurement is None: do predict only (but here we need meas)
        self.k_p += K_Q
        k_gain = self.k_p / (self.k_p + K_R)
        self.k_x = self.k_x + k_gain * (meas - self.k_x)
        self.k_p = (1.0 - k_gain) * self.k_p
        return self.k_x


def load_thresholds(path="../data/thresholds.csv", aircraft_id=0):
    target = 'A' if aircraft_id == 0 else 'B'
    th = {0:{},1:{},2:{},3:{}}
    p = os.path.join(os.path.dirname(__file__), path)
    if not os.path.exists(p):
        p = os.path.join(os.path.dirname(os.path.dirname(__file__)), 'data', 'thresholds.csv')
    with open(p) as f:
        r = csv.DictReader(f)
        for row in r:
            if row['aircraft'] != target: continue
            mode = row['mode']
            m = MODE_MAP.get(mode, 4)
            if m < 4:
                th[m] = { 'low': float(row['aoa_low']), 'high': float(row['aoa_high']) }
    return th


def parse_line(line):
    line = line.strip()
    if not line: return None
    if line.startswith('$AOA,'):
        body = line[5:]
        parts = {}
        for part in (p for p in body.split(',') if '=' in p):
            k, v = part.split('=', 1)
            v = v.strip()
            if v.endswith('*'):
                v = v[:-1]
            parts[k] = v
        s1 = float(parts.get('S1', '0')) if parts.get('S1', '') != '0' else 0.0
        s2 = float(parts.get('S2', '0')) if parts.get('S2', '') != '0' else 0.0
        s3 = float(parts.get('S3', '0')) if parts.get('S3', '') != '0' else 0.0
        ts = int(parts.get('TS', '0'))
        return ('AOA', ts, (s1, s2, s3))
    if line.startswith('$FLIGHT_PARAMS,'):
        body = line[15:]
        parts = {}
        for part in (p for p in body.split(',') if '=' in p):
            k, v = part.split('=', 1)
            v = v.strip()
            if v.endswith('*'):
                v = v[:-1]
            parts[k] = v
        spd = float(parts.get('AIRSPEED', '0'))
        ts = int(parts.get('TS', '0'))
        return ('PARAMS', ts, spd)
    if line.startswith('$FLIGHT_MODE,'):
        body = line[13:]
        parts = {}
        for part in (p for p in body.split(',') if '=' in p):
            k, v = part.split('=', 1)
            v = v.strip()
            if v.endswith('*'):
                v = v[:-1]
            parts[k] = v
        mode = parts.get('MODE', '')
        ts = int(parts.get('TS', '0'))
        return ('MODE', ts, mode)
    return None


def fsm_evaluate(est_valid, aoa_deg, mode, thresholds):
    # est_valid: bool
    if not est_valid:
        return 3
    th = thresholds.get(mode, thresholds[2])
    lo = th['low']; hi = th['high']
    if aoa_deg < lo or aoa_deg > hi:
        return 3
    if aoa_deg < lo + 0.5 or aoa_deg > hi - 0.5:
        return 2
    if aoa_deg < lo + 2.0 or aoa_deg > hi - 2.0:
        return 1
    return 0


def elevator_compute(level, est_valid, aoa_deg, mode, thresholds):
    cmd_deg = 0.0
    override = False
    if not est_valid:
        return -5.0, True
    th = thresholds.get(mode, thresholds[2])
    mid = (th['low'] + th['high']) / 2.0
    if level in (0,1):
        return 0.0, False
    if level == 2:
        return (mid - aoa_deg) * 0.5, True
    return -5.0, True


def main():
    # defaults
    frames_file = os.path.join(os.path.dirname(__file__), 'sim_frames.txt')
    if not os.path.exists(frames_file):
        print("sim_frames.txt not found — run `python3 generate_sim.py` in test/ first")
        sys.exit(1)

    thresholds = load_thresholds()

    sensors = [SensorBuf(), SensorBuf(), SensorBuf()]
    kalman = Kalman1D()
    airspeed = None
    mode = 4  # unknown

    last_ts = None
    cycle = 0

    with open(frames_file) as f:
        lines = [l.strip() for l in f if l.strip()]

    for line in lines:
        item = parse_line(line)
        if not item: continue
        typ, ts, val = item
        if typ == 'AOA':
            s1, s2, s3 = val
            # push non-zero entries (generator uses '0' when missing)
            if s1 != 0.0: sensors[0].push(s1)
            if s2 != 0.0: sensors[1].push(s2)
            if s3 != 0.0: sensors[2].push(s3)
        elif typ == 'PARAMS':
            airspeed = val
        elif typ == 'MODE':
            mode = MODE_MAP.get(val, 4)

        # run coordinator step for each new TS (or every line)
        if last_ts is None:
            last_ts = ts
        if ts != last_ts:
            # snapshot
            sv = [s.get_result() for s in sensors]
            # fusion: weighted by confidence
            sum_w = 0.0; sum_val = 0.0
            for r in sv:
                if r['valid']:
                    sum_w += r['confidence']
                    sum_val += r['median'] * r['confidence']
            if sum_w < 0.01:
                est_valid = False
                aoa = 0.0
                conf = 0.0
            else:
                meas = sum_val / sum_w
                aoa = kalman.update(meas)
                conf = sum_w / 3.0
                if conf > 1.0: conf = 1.0
                est_valid = True

            level = fsm_evaluate(est_valid, aoa, mode, thresholds)
            elev_cmd, ovr = elevator_compute(level, est_valid, aoa, mode, thresholds)

            cycle += 1
            if cycle % 50 == 0:
                print(f"[SIM] AoA={aoa:.2f}° conf={conf:.2f} [{LEVEL_NAMES[level]}] mode={MODE_NAMES[mode]} elev={elev_cmd:.1f}°{' OVR' if ovr else ''}")

            last_ts = ts

    print("Simulation completed.")


if __name__ == '__main__':
    main()
