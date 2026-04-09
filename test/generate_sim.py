#!/usr/bin/env python3
"""
Generate ~200 rows of UART simulation data covering a full flight:
TAKEOFF -> CLIMB -> CRUISE -> LANDING
Includes missing values, stall-approaching conditions, sensor disagreements.
Output: sim_input.csv and sim_frames.txt (raw UART frames).
"""
import csv, random, math

random.seed(42)
rows = []
frames = []

phases = [
    ("TAKEOFF", 40, 5.0, 14.0, 80),
    ("CLIMB",   50, 4.0, 11.0, 150),
    ("CRUISE",  60, 3.0,  8.0, 250),
    ("LANDING", 50, 8.0, 17.5, 90),
]

ts = 1000
idx = 0

for mode, count, aoa_ctr, aoa_max, spd_base in phases:
    for i in range(count):
        ts += random.randint(80, 200)
        idx += 1
        progress = i / count
        aoa_base = aoa_ctr + (aoa_max - aoa_ctr) * progress * 0.6

        if mode in ("LANDING", "TAKEOFF") and progress > 0.8:
            aoa_base = aoa_max + random.uniform(-0.5, 1.5)

        s1 = round(aoa_base + random.gauss(0, 0.3), 2)
        s2 = round(aoa_base + random.gauss(0, 0.3), 2)
        s3 = round(aoa_base + random.gauss(0, 0.3), 2)
        spd = round(spd_base + random.gauss(0, 5), 1)

        if idx % 30 == 0:
            s2 = round(s2 + random.uniform(4, 7), 2)

        miss_s1 = random.random() < 0.08
        miss_s2 = random.random() < 0.08
        miss_s3 = random.random() < 0.08
        miss_spd = random.random() < 0.06
        miss_mode = random.random() < 0.04

        s1_s = "" if miss_s1 else str(s1)
        s2_s = "" if miss_s2 else str(s2)
        s3_s = "" if miss_s3 else str(s3)
        spd_s = "" if miss_spd else str(spd)
        mode_s = "" if miss_mode else mode

        rows.append([idx, ts, mode_s, s1_s, s2_s, s3_s, spd_s])

        if s1_s or s2_s or s3_s:
            v1 = s1_s if s1_s else "0"
            v2 = s2_s if s2_s else "0"
            v3 = s3_s if s3_s else "0"
            frames.append(f"$AOA,S1={v1},S2={v2},S3={v3},TS={ts}*")

        if spd_s:
            frames.append(f"$FLIGHT_PARAMS,AIRSPEED={spd_s},TS={ts}*")

        if mode_s:
            frames.append(f"$FLIGHT_MODE,MODE={mode_s},TS={ts}*")

with open("sim_input.csv", "w", newline="") as f:
    w = csv.writer(f)
    w.writerow(["idx","ts","mode","s1","s2","s3","airspeed"])
    w.writerows(rows)

with open("sim_frames.txt", "w") as f:
    f.write("\n".join(frames) + "\n")

print(f"Generated {len(rows)} rows, {len(frames)} UART frames")
