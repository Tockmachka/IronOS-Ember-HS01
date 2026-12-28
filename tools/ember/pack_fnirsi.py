#!/usr/bin/env python3
"""Packs a firmware linked at 0x4000 for FNIRSI's own HS-01 bootloader and updater.
   pack_fnirsi.py <FNIRSI HS01_V0.3.s19> <firmware.bin> <out.s19>
The file is: 32-byte header, the first 32 bytes of the image again, the image; all but the header XOR 0xA4.
The header is taken from FNIRSI's file: what it checks is not known."""
import sys

KEY = 0xA4
stock = open(sys.argv[1], "rb").read()
dec = lambda b: bytes(x ^ KEY for x in b)
size = len(stock) - 64
assert size > 0 and stock[32:64] == stock[64:96], "not the expected FNIRSI file"
assert dec(stock[64:68]) == bytes.fromhex("6f000065"), "wrong key for this FNIRSI file"
image = open(sys.argv[2], "rb").read()
assert image[3] & 0x7F in (0, 0x65) or image[0] == 0x6F, "not a CH571 image"
assert len(image) <= size, "firmware is larger than FNIRSI's"
image = dec(image.ljust(size, b"\xff"))  # same length as FNIRSI's file
open(sys.argv[3], "wb").write(stock[:32] + image[:32] + image)
