"""Read-only PC serial capture for a disconnected logger or standalone CH343P."""
import argparse
import datetime
import time


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("port", help="Windows COM port, e.g. COM4")
    parser.add_argument("--seconds", type=int, default=120)
    args = parser.parse_args()
    if not 1 <= args.seconds <= 3600:
        parser.error("--seconds must be 1..3600")
    import serial
    port = serial.Serial()
    port.port = args.port
    port.baudrate = 9600
    port.bytesize = serial.EIGHTBITS
    port.parity = serial.PARITY_NONE
    port.stopbits = serial.STOPBITS_ONE
    port.timeout = 0.05
    port.dtr = False
    port.rts = False
    port.open()
    try:
        print(f"PASSIVE RX: {args.port}, 9600 8N1, {args.seconds} s. No application TX.", flush=True)
        end = time.monotonic() + args.seconds
        total = 0
        try:
            while time.monotonic() < end:
                data = port.read(max(1, min(256, port.in_waiting)))
                if data:
                    total += len(data)
                    stamp = datetime.datetime.now().isoformat(timespec="milliseconds")
                    print(f"{stamp} {data.hex(' ').upper()}", flush=True)
        except KeyboardInterrupt:
            pass
        print(f"Received: {total} bytes", flush=True)
    finally:
        port.close()

if __name__ == "__main__":
    main()
