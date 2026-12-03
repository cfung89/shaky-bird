#!/usr/bin/env python3

import argparse
import sys
import termios
import threading
import tty
import serial

DEFAULT_PORT = "/dev/ttyACM0"
DEFAULT_BAUD = 230400


def parse_args():
    parser = argparse.ArgumentParser(description="Simple ANSI Serial Terminal Client")

    parser.add_argument(
        "-p",
        "--port",
        type=str,
        default=DEFAULT_PORT,
        help=f"Serial port path (default: {DEFAULT_PORT})",
    )

    parser.add_argument(
        "-b",
        "--baud",
        type=int,
        default=DEFAULT_BAUD,
        choices=[9600, 19200, 38400, 57600, 115200, 230400, 460800, 921600],
        help=f"UART baud rate (default: {DEFAULT_BAUD})",
    )

    return parser.parse_args()


def uart_receiver(ser: serial.Serial):
    while True:
        try:
            raw = ser.read(ser.in_waiting or 1)
            if raw:
                sys.stdout.write(raw.decode("latin1", errors="replace"))
                sys.stdout.flush()

        except Exception:
            break


def main():
    args = parse_args()

    try:
        ser = serial.Serial(args.port, args.baud, timeout=0.1)
    except serial.SerialException as e:
        print(f"Error opening port {args.port} at {args.baud} baud: {e}")
        sys.exit(1)

    # Set local host terminal to raw unbuffered mode (instant keystrokes)
    orig_settings = termios.tcgetattr(sys.stdin)
    tty.setraw(sys.stdin)

    t = threading.Thread(target=uart_receiver, args=(ser,), daemon=True)
    t.start()

    try:
        # Send keypresses via UART
        while True:
            char = sys.stdin.read(1)
            if char == "\x03":
                break
            ser.write(char.encode("latin1"))

    except Exception as e:
        print(f"Error: {e}")

    finally:
        termios.tcsetattr(sys.stdin, termios.TCSADRAIN, orig_settings)
        ser.close()
        print("\033[?25h")  # restore cursor


if __name__ == "__main__":
    main()
