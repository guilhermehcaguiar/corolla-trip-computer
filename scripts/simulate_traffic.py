"""Drives the C3 bench simulator through stop-and-go traffic over USB.

Usage: python scripts/simulate_traffic.py heavy|light [--port PORT] [--calc]
Needs pyserial. Runs until Ctrl+C, then leaves the C3 idling. Bench only: the
shapes are plausible, not recorded from a vehicle.
"""

import argparse
import signal
import sys
import time

ESPRESSIF_USB_VID = 0x303A
STEP_S = 0.2
# Mirrors shared/protocols/BenchProfile.h: 4 injectors x 200 cc/min, 1 injection/rev.
FLOW_LITERS_PER_MIN = 0.8

# Each phase: seconds, km/h from-to, rpm from-to, injector ms.
HEAVY = [
    (4, (0, 15), (900, 1700), 4.0),
    (5, (15, 15), (1300, 1300), 2.8),
    (3, (15, 0), (1300, 800), 0.0),
    (10, (0, 0), (800, 800), 2.6),
    (7, (0, 30), (1000, 2300), 4.5),
    (8, (30, 30), (1700, 1700), 2.8),
    (5, (30, 0), (1700, 800), 0.0),
    (8, (0, 0), (800, 800), 2.6),
]
LIGHT_BASE = [
    (3, (0, 15), (1000, 2200), 4.7),
    (3, (15, 30), (1500, 2200), 4.7),
    (4, (30, 45), (1600, 2200), 4.7),
    (22, (45, 45), (1700, 1700), 3.2),
    (7, (45, 0), (1700, 800), 0.0),
    (6, (0, 0), (800, 800), 2.6),
]
# First, second and third gears stretched to 4000-5000 rpm.
LIGHT_STRETCH = [
    (3, (0, 35), (1200, 5000), 8.0),
    (4, (35, 65), (2900, 4800), 8.0),
    (3, (65, 75), (3300, 4000), 8.0),
    (18, (75, 60), (2300, 1900), 2.6),
    (9, (60, 0), (1900, 800), 0.0),
    (6, (0, 0), (800, 800), 2.6),
]
PROFILES = {"heavy": HEAVY, "light": LIGHT_BASE * 2 + LIGHT_STRETCH}


def state_at(profile, seconds):
    seconds %= sum(phase[0] for phase in profile)
    for duration, speed, rpm, pulse_ms in profile:
        if seconds < duration:
            k = seconds / duration
            return speed[0] + (speed[1] - speed[0]) * k, rpm[0] + (rpm[1] - rpm[0]) * k, pulse_ms
        seconds -= duration
    return profile[0][1][0], profile[0][2][0], profile[0][3]


def summary(profile):
    seconds = sum(phase[0] for phase in profile)
    km = sum(d * sum(v) / 2 / 3600 for d, v, _, _ in profile)
    liters = sum(d * sum(r) / 2 / 60 * ms / 60000 * FLOW_LITERS_PER_MIN for d, _, r, ms in profile)
    return f"cycle {seconds} s, {km / seconds * 3600:.1f} km/h average, {km / liters:.1f} km/L"


def find_port():
    from serial.tools import list_ports

    ports = [p.device for p in list_ports.comports() if p.vid == ESPRESSIF_USB_VID]
    if len(ports) != 1:
        sys.exit(f"expected one ESP32-C3, found {ports or 'none'}; use --port")
    return ports[0]


def run(profile, port_name):
    import serial

    port = serial.Serial()
    port.port = port_name
    port.baudrate = 115200
    port.timeout = 0
    port.write_timeout = 2
    port.dtr = False
    port.rts = False
    port.exclusive = True
    port.open()
    signal.signal(signal.SIGTERM, lambda *_: sys.exit(0))
    try:
        time.sleep(1.5)  # Opening the port may restart the board.
        port.read(4096)
        port.write(b"status\n")
        time.sleep(0.3)
        if b"SPD" not in port.read(4096):
            sys.exit("no answer from the simulator console")
        start = time.monotonic()
        last = None
        while True:
            values = tuple(f"{v:.1f}" for v in state_at(profile, time.monotonic() - start))
            if values != last:
                port.write("speed {}\nrpm {}\ninj {}\n".format(*values).encode())
                last = values
            time.sleep(STEP_S)
            if b"invalido" in port.read(4096):
                print("the simulator rejected a command", file=sys.stderr)
    except KeyboardInterrupt:
        pass
    finally:
        try:
            port.write(b"scenario idle\n")
            port.flush()
            time.sleep(0.3)
        except serial.SerialException:
            pass
        port.close()


def main():
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("profile", choices=PROFILES)
    parser.add_argument("--port", help="C3 serial port; found automatically by default")
    parser.add_argument("--calc", action="store_true", help="only print the expected averages")
    args = parser.parse_args()
    profile = PROFILES[args.profile]
    print(f"{args.profile}: {summary(profile)}", flush=True)
    if not args.calc:
        run(profile, args.port or find_port())


if __name__ == "__main__":
    main()
