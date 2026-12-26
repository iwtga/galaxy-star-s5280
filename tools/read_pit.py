#!/usr/bin/env python3
"""Read (never write) the partition table from Samsung Download mode over raw USB, without a USB reset."""
import ctypes as C, struct, sys, time
SESSION, PIT = 0x64, 0x65
BEGIN = 0                               # session: begin
DUMP, PART, END = 1, 2, 3               # PIT: read requests only (0 would be a write; never used)

L = C.CDLL("libusb-1.0.so.0")
L.libusb_open_device_with_vid_pid.restype = C.c_void_p
L.libusb_open_device_with_vid_pid.argtypes = [C.c_void_p, C.c_uint16, C.c_uint16]
L.libusb_bulk_transfer.argtypes = [C.c_void_p, C.c_ubyte, C.c_char_p, C.c_int, C.POINTER(C.c_int), C.c_uint]
for f in ("libusb_claim_interface", "libusb_release_interface", "libusb_set_auto_detach_kernel_driver"):
    getattr(L, f).argtypes = [C.c_void_p, C.c_int]
L.libusb_error_name.restype = C.c_char_p

def xfer(h, ep, buf, n, t):
    got = C.c_int(0); r = L.libusb_bulk_transfer(h, ep, buf, n, C.byref(got), t)
    if r and r != -7: sys.exit("usb error on %02x: %s" % (ep, L.libusb_error_name(r).decode()))
    return got.value

def rd(h, n, t=4.0):
    out, end = b"", time.time() + t
    while len(out) < n and time.time() < end:
        b = C.create_string_buffer(1024); g = xfer(h, 0x81, b, 1024, 500); out += b.raw[:g]
    return out[:n]

def wr(h, d): return xfer(h, 0x02, C.create_string_buffer(d, len(d)), len(d), 3000)

def req(h, *vals): wr(h, struct.pack("<%dI" % len(vals), *vals).ljust(1024, b"\0"))

def main(out):
    L.libusb_init(None); fd = L.libusb_open_device_with_vid_pid(None, 0x04E8, 0x685D)
    if not fd: sys.exit("phone not found or no access")
    L.libusb_set_auto_detach_kernel_driver(fd, 1); print("claim:", L.libusb_claim_interface(fd, 0), L.libusb_claim_interface(fd, 1))
    # Standard CDC serial setup: 115200 8N1, then DTR+RTS on. Then clear any stalled endpoint.
    ctl = L.libusb_control_transfer
    ctl.argtypes = [C.c_void_p, C.c_ubyte, C.c_ubyte, C.c_uint16, C.c_uint16, C.c_char_p, C.c_uint16, C.c_uint]
    print("line coding:", ctl(fd, 0x21, 0x20, 0, 0, struct.pack("<IBBB", 115200, 0, 0, 8), 7, 1000))
    print("line state:", ctl(fd, 0x21, 0x22, 3, 0, None, 0, 1000))
    L.libusb_clear_halt.argtypes = [C.c_void_p, C.c_ubyte]
    print("clear halt:", L.libusb_clear_halt(fd, 0x02), L.libusb_clear_halt(fd, 0x81))
    print("sent:", wr(fd, b"ODIN")); r = rd(fd, 4); print("handshake reply:", r)
    if r != b"LOKE": sys.exit("no handshake")
    req(fd, SESSION, BEGIN); r = rd(fd, 8); print("session reply:", r.hex())
    if len(r) != 8: sys.exit("no session")
    req(fd, PIT, DUMP); r = rd(fd, 8); print("pit reply:", r.hex())
    if len(r) != 8 or struct.unpack("<I", r[:4])[0] != PIT: sys.exit("no PIT")
    size = struct.unpack("<I", r[4:])[0]; print("pit size:", size)
    if not 0 < size <= 65536: sys.exit("implausible size")
    data = b""
    while len(data) < size:
        req(fd, PIT, PART, len(data) // 500); c = rd(fd, min(500, size - len(data)))
        if not c: sys.exit("read stopped at %d" % len(data))
        data += c
    req(fd, PIT, END); print("end reply:", rd(fd, 8, 1).hex())
    open(out, "wb").write(data); print("saved", len(data), "bytes")

main(sys.argv[1])
