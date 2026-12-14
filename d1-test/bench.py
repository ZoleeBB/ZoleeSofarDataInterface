"""PC-only synthetic inverter simulator and Modbus TCP verification."""
import argparse
import socket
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
    """Only unit 1, FC03/04 and valid request CRC; never process writes."""
    if len(q) != 8 or q[0] != 1 or q[1] not in (3, 4) or crc(q):
        return None
    start, count = struct.unpack(">HH", q[2:6])
    if not 1 <= count <= 125 or start + count > 65536:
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
    assert reply(bytes.fromhex("01 03 04 40 00 1D 85 26")) is None
    print("Synthetic RTU tests passed.")

def simulate(port):
    import serial
    s = serial.Serial()
    s.port = port
    s.baudrate = 9600
    s.bytesize = serial.EIGHTBITS
    s.parity = serial.PARITY_NONE
    s.stopbits = serial.STOPBITS_ONE
    s.timeout = 0.1
    s.write_timeout = 1
    s.dtr = False
    s.rts = False
    s.open()
    try:
        # Opening CH340C may briefly reset D1; discard the ROM boot log.
        time.sleep(2)
        s.reset_input_buffer()
        print(f"PC TEST: {port} 9600 8N1. Synthetic values only. Ctrl+C to stop.")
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

def recv_exact(sock, n):
    b = bytearray()
    while len(b) < n:
        x = sock.recv(n - len(b))
        if not x:
            raise ConnectionError("TCP closed")
        b.extend(x)
    return bytes(b)

def request(sock, tid, pdu):
    sock.sendall(struct.pack(">HHH", tid, 0, len(pdu) + 1) + b"\x01" + pdu)
    a, protocol, length = struct.unpack(">HHH", recv_exact(sock, 6))
    if a != tid or protocol != 0 or not 2 <= length <= 254:
        raise ValueError("Invalid MBAP")
    data = recv_exact(sock, length)
    if data[0] != 1:
        raise ValueError("Invalid unit")
    return data[1:]

def tcp_test(ip, port):
    # Only use the D1 IP while attached to the PC simulator, never an inverter.
    with socket.create_connection((ip, port), timeout=5) as s:
        for i, (start, count) in enumerate(((0x0440, 29), (0x1044, 19)), 1):
            pdu = request(s, i, struct.pack(">BHH", 3, start, count))
            expected = bytes([3, count * 2]) + struct.pack(">" + "H" * count, *range(start, start + count))
            if pdu != expected:
                raise ValueError(f"{start:#06x}: unexpected synthetic response {pdu.hex(' ')}")
            print(f"{start:#06x}: OK, {count} registers")
    # Write rejection is covered by the shared native protocol tests, not sent here.
    print("Modbus TCP -> UART -> PC simulator -> TCP: OK")

if __name__ == "__main__":
    p = argparse.ArgumentParser(description=__doc__)
    sub = p.add_subparsers(dest="mode", required=True)
    sub.add_parser("self-test")
    sim = sub.add_parser("simulate")
    sim.add_argument("port")
    tcp = sub.add_parser("tcp")
    tcp.add_argument("ip")
    tcp.add_argument("--port", type=int, default=13031)
    a = p.parse_args()
    if a.mode == "self-test":
        self_test()
    elif a.mode == "simulate":
        try:
            simulate(a.port)
        except KeyboardInterrupt:
            pass
    else:
        tcp_test(a.ip, a.port)
