#!/usr/bin/env python3
"""
Reset an nRF52832 board, run it and capture RTT up channel 0 to a file,
using the SEGGER J-Link library (libjlinkarm) directly through ctypes.

For interactive use, `make gdb-server` and `make rttc` (with gdb attached
and the target running) are the usual way. This script needs no gdb and
captures from reset, so it suits unattended runs of two boards at once.
With J-Link V10.12, JLinkRTTLogger -RTTAddress and `exec SetRTTAddr` did
not deliver data; the address given here does.

usage: rtt_capture.py <usb_serial> <rtt_address> <seconds> <out_file>

    usb_serial   The J-Link serial number, e.g. 682762758.
                 JLinkExe's ShowEmuList command lists them.
    rtt_address  The address of the RTT control block; find it with:
                 arm-none-eabi-nm <app>.elf | grep rtt_control_block
    seconds      How long to capture.
    out_file     The file to write the RTT output to.

Example, two boards at once:
    scripts/rtt_capture.py 682762758 0x200047c0 45 peripheral.txt &
    scripts/rtt_capture.py 682117419 0x20007f68 45 central.txt

The board is reset and started by this script. Without a reader the
firmware's RTT up buffer fills and later output is dropped, so start the
capture before the output of interest.
"""
import ctypes
import sys
import time

JLINK_LIB = "/Applications/SEGGER/JLink/libjlinkarm.dylib"
DEVICE    = b"NRF52832_XXAA"
SPEED_KHZ = 4000
TIF_SWD   = 1

RTT_CMD_START = 0
RTT_CHANNEL   = 0


class RttStart(ctypes.Structure):
    """JLINK_RTTERMINAL_START: the control block address; 0 to search."""
    _fields_ = [("ConfigBlockAddress", ctypes.c_uint32),
                ("Dummy0", ctypes.c_uint32),
                ("Dummy1", ctypes.c_uint32),
                ("Dummy2", ctypes.c_uint32)]


def check(result, what):
    """Exit if a J-Link library call failed."""
    if result < 0:
        sys.exit(f"rtt_capture: {what} failed: {result}")


def main(argv):
    if len(argv) != 5:
        sys.exit(__doc__)

    serial   = int(argv[1])
    address  = int(argv[2], 0)
    seconds  = float(argv[3])
    out_path = argv[4]

    lib = ctypes.cdll.LoadLibrary(JLINK_LIB)
    lib.JLINKARM_OpenEx.restype = ctypes.c_char_p

    check(lib.JLINKARM_EMU_SelectByUSBSN(serial), f"select J-Link {serial}")
    error = lib.JLINKARM_OpenEx(None, None)
    if error:
        sys.exit(f"rtt_capture: open failed: {error.decode()}")

    try:
        result = ctypes.create_string_buffer(256)
        lib.JLINKARM_ExecCommand(b"device = " + DEVICE, result, len(result))
        lib.JLINKARM_TIF_Select(TIF_SWD)
        lib.JLINKARM_SetSpeed(SPEED_KHZ)
        check(lib.JLINKARM_Connect(), "connect")

        lib.JLINKARM_Reset()                    # Reset and halt.
        lib.JLINKARM_Go()

        start = RttStart(address, 0, 0, 0)
        check(lib.JLINK_RTTERMINAL_Control(RTT_CMD_START, ctypes.byref(start)),
              "RTT start")

        data = ctypes.create_string_buffer(4096)
        end  = time.time() + seconds
        with open(out_path, "wb") as out:
            while time.time() < end:
                count = lib.JLINK_RTTERMINAL_Read(RTT_CHANNEL, data, len(data))
                check(count, "RTT read")
                if count > 0:
                    out.write(data.raw[:count])
                    out.flush()
                else:
                    time.sleep(0.01)
    finally:
        lib.JLINKARM_Close()


if __name__ == "__main__":
    main(sys.argv)
