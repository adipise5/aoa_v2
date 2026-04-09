#!/usr/bin/env python3
"""
send_sim.py - Send simulation UART frames to ESP32 over serial port.

Usage: python3 send_sim.py /dev/ttyUSB0 [--delay 0.1]

Reads sim_frames.txt and sends each line with configurable delay.
Also prints any responses from the ESP32 (log output).
"""
import serial
import time
import sys
import threading
import argparse

def reader(ser):
    """Background thread: print everything ESP32 sends back."""
    while True:
        try:
            line = ser.readline()
            if line:
                print(f"[ESP] {line.decode(errors='replace').strip()}")
        except Exception:
            break

def main():
    p = argparse.ArgumentParser(description="Send AoA sim frames to ESP32")
    p.add_argument("port", help="Serial port, e.g. /dev/ttyUSB0 or COM3")
    p.add_argument("--baud", type=int, default=115200)
    p.add_argument("--delay", type=float, default=1, help="Delay between frames (s)")
    p.add_argument("--file", default="sim_frames.txt", help="Frames file")
    args = p.parse_args()

    ser = serial.Serial(args.port, args.baud, timeout=0.1)
    time.sleep(2)  # wait for ESP32 boot

    # start reader thread
    t = threading.Thread(target=reader, args=(ser,), daemon=True)
    t.start()

    with open(args.file) as f:
        lines = [l.strip() for l in f if l.strip()]

    print(f"Sending {len(lines)} frames with {args.delay}s delay...")
    for i, line in enumerate(lines):
        ser.write((line + "\n").encode())
        if (i + 1) % 50 == 0:
            print(f"  sent {i+1}/{len(lines)}")
        time.sleep(args.delay)

    print("Done sending. Listening for 5s...")
    time.sleep(5)
    ser.close()

if __name__ == "__main__":
    main()
