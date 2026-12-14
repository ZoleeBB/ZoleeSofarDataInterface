"""CH343P PC-only synthetic inverter simulator; never connect the inverter."""
import argparse
import struct
import time

def crc(data):
    c = 0xFFFF
    for b in data:
        c ^= b
        for _ in range(8):
            c = (c >> 1) ^ (0xA001 if c & 1 else 0)
    return c

def frame(data):
    return data + struct.pack("<H", crc(data))

def reply(q):
    """Only the two captured unit 1 FC03 requests; never process writes."""
    if len(q) != 8 or q[0] != 1 or q[1] != 3 or crc(q):
        return None
    start, count = struct.unpack(">HH", q[2:6])
    if (start, count) not in ((0x0440, 29), (0x1044, 19)):
        return None
    # Deliberately synthetic: register value equals its address.
    return frame(bytes([1, q[1], 2 * count]) + struct.pack(">" + "H" * count, *range(start, start + count)))

def self_test():
    for q, start, count in [(bytes.fromhex("01 03 04 40 00 1D 85 27"), 0x0440, 29),
                            (bytes.fromhex("01 03 10 44 00 13 40 D2"), 0x1044, 19)]:
        assert crc(q) == 0
        r = reply(q)
        assert r is not None and crc(r) == 0 and len(r) == count * 2 + 5
        assert struct.unpack(">" + "H" * count, r[3:-2]) == tuple(range(start, start + count))
    assert reply(frame(bytes.fromhex("01 06 04 40 00 01"))) is None
    assert reply(frame(bytes.fromhex("01 03 04 40 00 01"))) is None
    assert reply(frame(bytes.fromhex("01 04 04 40 00 1D"))) is None
    assert reply(bytes.fromhex("01 03 04 40 00 1D 85 26")) is None
    print("Synthetic RTU tests passed.")

def simulate(port, baud=115200, stop=1):
    import serial
    s = serial.Serial()
    s.port = port
    s.baudrate = baud
    s.bytesize = serial.EIGHTBITS
    s.parity = serial.PARITY_NONE
    s.stopbits = stop
    s.timeout = 0.1
    s.write_timeout = 1
    s.dtr = False
    s.rts = False
    s.open()
    try:
        # Clear stale bytes from the PC port before the manual probe.
        time.sleep(2)
        s.reset_input_buffer()
        print(f"PC TEST: {port} {baud} 8N{stop:g}. Synthetic values only. Ctrl+C to stop.")
        pending = bytearray()
        while True:
            pending.extend(s.read(max(1, min(256, s.in_waiting))))
            while len(pending) >= 8:
                q = bytes(pending[:8])
                r = reply(q)
                if r is None:
                    del pending[0]
                    continue
                del pending[:8]
                print("RX", q.hex(" ").upper(), flush=True)
                # Split the response to exercise packet fragmentation.
                half = min(7, len(r))
                s.write(r[:half])
                s.flush()
                time.sleep(0.012)
                s.write(r[half:])
                s.flush()
                print("TX", r.hex(" ").upper(), flush=True)
    finally:
        s.close()

if __name__ == "__main__":
    p = argparse.ArgumentParser(description=__doc__)
    sub = p.add_subparsers(dest="mode", required=True)
    sub.add_parser("self-test")
    sim = sub.add_parser("simulate")
    sim.add_argument("port")
    sim.add_argument("--baud", type=int, choices=(4800, 9600, 19200, 38400, 57600, 115200), default=115200)
    sim.add_argument("--stop", type=float, choices=(1, 1.5, 2), default=1)
    a = p.parse_args()
    if a.mode == "self-test":
        self_test()
    else:
        try:
            simulate(a.port, a.baud, a.stop)
        except KeyboardInterrupt:
            pass

