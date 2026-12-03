#!/usr/bin/env python3
"""Makes the STM32CubeProgrammer test files from the outputs of make_header.py and app_final.py.

Usage:   python make_test_variants.py <header.bin> <ota_image.bin>
Example: python make_test_variants.py header.bin ota_image.bin

header.bin    : 20 B app_header_t from make_header.py (flag, magic, size, crc32, version)
ota_image.bin : 32 B ota_image_prefix_t + payload from app_final.py
Every header file is padded to 32 B with 0xFF, one STM32H7 flash word.
"""
import struct
import sys

APP_MAGIC = 0xABCDEFAB
APP_MAX_SIZE = 256 * 1024             # APP_MAX_SIZE_BYTES in flash_layout.h
WRONG_MAGIC = 0x12345678


def pad32(data):
    return data + b'\xFF' * (32 - len(data))


def header_with(header, index, value):
    words = list(struct.unpack('<5I', header))
    words[index] = value
    return pad32(struct.pack('<5I', *words))


if len(sys.argv) != 3:
    sys.exit(__doc__)

header = open(sys.argv[1], 'rb').read()
image = open(sys.argv[2], 'rb').read()
flag, magic, size, crc, version = struct.unpack('<5I', header)
p_magic, p_size, p_crc, p_version = struct.unpack_from('<4I', image, 0)
if len(header) != 20 or magic != APP_MAGIC:
    sys.exit('header.bin is not a 20-byte header from make_header.py')
if p_magic != APP_MAGIC or len(image) != 32 + p_size:
    sys.exit('ota_image.bin is not a 32-byte-prefix image from app_final.py')
print('header   : size %d, CRC 0x%08X, version %d' % (size, crc, version))
print('ota image: size %d, CRC 0x%08X, version %d' % (p_size, p_crc, p_version))

bad_payload = bytearray(image)
bad_payload[-1] ^= 0xFF
bad_magic = bytearray(image)
bad_magic[0:4] = struct.pack('<I', WRONG_MAGIC)

files = [
    ('header32.bin',      pad32(header),                         '0x08020000', 'v1 header, no update requested'),
    ('ota_request.bin',   header_with(header, 0, 1),             '0x08020000', 'v1 header, update requested (flag 1)'),
    ('hdr_bad_magic.bin', header_with(header, 1, WRONG_MAGIC),   '0x08020000', 'Test 2: wrong magic'),
    ('hdr_size_zero.bin', header_with(header, 2, 0),             '0x08020000', 'Test 3a: size 0'),
    ('hdr_size_big.bin',  header_with(header, 2, APP_MAX_SIZE + 1), '0x08020000', 'Test 3b: size above 256 KB'),
    ('hdr_bad_crc.bin',   header_with(header, 3, crc ^ 0xFFFFFFFF), '0x08020000', 'Test 4: wrong CRC'),
    ('ota_bad_crc.bin',   bytes(bad_payload),                    '0x081C0000', 'Test 6: payload changed, prefix CRC kept'),
    ('ota_bad_magic.bin', bytes(bad_magic),                      '0x081C0000', 'Test 6b: prefix magic wrong'),
    ('ff32.bin',          b'\xFF' * 32,                          '0x08020000', 'Test 7: blank sector 1'),
]
for name, data, address, purpose in files:
    open(name, 'wb').write(data)
    print('%-18s %6d B  write at %s  %s' % (name, len(data), address, purpose))