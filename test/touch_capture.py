"""Records the raw touch stream (serial R) and summarises the noise on each pad.

usage: python touch_capture.py <port> <logfile> <seconds>

Needs pyserial, which PlatformIO's Python already has. The board is reset first,
so keep your hands off the pads until the recording starts.
"""
import statistics
import sys
import time

import serial

BOOT_S = 5


def record(port, seconds):
    link = serial.Serial()
    link.port, link.baudrate, link.timeout = port, 115200, 0.1
    link.dtr = link.rts = False
    link.open()
    link.rts = True      # pulse reset
    time.sleep(0.2)
    link.rts = False

    data, start, streaming = b"", time.time(), False
    while time.time() - start < BOOT_S + seconds:
        data += link.read(8192)
        if not streaming and time.time() - start > BOOT_S:
            link.write(b"R\r")
            streaming = True
    link.close()
    return data


def summarise(text):
    rows = [line.split(",") for line in text.splitlines()
            if line.startswith("TOUCH,") and line.count(",") == 7]
    rows = [r for r in rows if all(field.isdigit() for field in r[1:5])]
    if not rows:
        sys.exit("No touch data received. Check the port and that no monitor is open.")
    print(f"{len(rows)} samples")
    for pad in range(3):
        values = [int(r[2 + pad]) for r in rows]
        median = statistics.median(values)
        drop = [100 * (1 - v / median) for v in values]
        noise = 100 * statistics.pstdev(values) / median
        print(f"pad {pad + 1}: median {median:.0f}, sd {noise:.2f}%, "
              f"largest dip {max(drop):.1f}%, largest rise {-min(drop):.1f}%")


if __name__ == "__main__":
    if len(sys.argv) != 4:
        sys.exit(__doc__)
    port, logfile, seconds = sys.argv[1], sys.argv[2], float(sys.argv[3])
    data = record(port, seconds)
    with open(logfile, "wb") as f:
        f.write(data)
    summarise(data.decode(errors="replace"))
