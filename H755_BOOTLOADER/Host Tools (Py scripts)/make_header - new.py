#Writes one 32-byte flash word flashed at 0x08020000: 20 byte header + 0xFF padding
#<application.bin> <header.bin> <version MAJOR.MINOR.PATCH> [ota_flag: 0 = none (default), 1 = update pending]
import re, struct, sys, zlib

APP_MAGIC_NUMBER = 0xABCDEFAB
OTA_REQUEST_NONE = 0
OTA_REQUEST_PENDING = 1
HEADER_FORMAT = '<IIIII' #little-endian: flag, magic, size, crc32, version
FLASH_WORD_BYTES = 32    #H7 programs flash in 256-bit words
ERASED_BYTE = b'\xFF'    #same fill the bootloader's Write_Flash uses

# Packed version 0xMMmmPPPP: same layout as FW_VERSION_PACK() in firmware_version.h
# and Pack_Version() in make_ota_image.py, so header and prefix always agree.
VERSION_MAJOR_SHIFT = 24
VERSION_MINOR_SHIFT = 16
MAJOR_MAX, MINOR_MAX, PATCH_MAX = 0xFF, 0xFF, 0xFFFF   # 8 / 8 / 16 bits
VERSION_UNSET = 0xFFFFFFFF   # erased flash; the bootloader reads it as "unset"
SEMVER_PATTERN = re.compile(r'^(0|[1-9]\d*)\.(0|[1-9]\d*)\.(0|[1-9]\d*)$')

def parse_semver(text: str) -> tuple:
	match = SEMVER_PATTERN.match(text)
	if match is None:
		sys.exit(f"version '{text}' is not MAJOR.MINOR.PATCH (e.g. 7.1.1)")
	major, minor, patch = (int(part) for part in match.groups())
	if major > MAJOR_MAX or minor > MINOR_MAX or patch > PATCH_MAX:
		sys.exit(f"version '{text}' out of range: max {MAJOR_MAX}.{MINOR_MAX}.{PATCH_MAX}")
	return major, minor, patch

def pack_version(major: int, minor: int, patch: int) -> int:
	packed = (major << VERSION_MAJOR_SHIFT) | (minor << VERSION_MINOR_SHIFT) | patch
	if packed == VERSION_UNSET:
		sys.exit('255.255.65535 is reserved (reads as erased flash)')
	return packed

def build_header(firmware: bytes, packed_version: int, ota_flag: int) -> bytes:
	crc32 = zlib.crc32(firmware) & 0xFFFFFFFF
	return struct.pack(HEADER_FORMAT, ota_flag, APP_MAGIC_NUMBER, len(firmware), crc32, packed_version)

def pad_to_flash_word(data: bytes) -> bytes:
	remainder = len(data) % FLASH_WORD_BYTES
	if remainder == 0:
		return data
	return data + ERASED_BYTE * (FLASH_WORD_BYTES - remainder)

def parse_ota_flag(argv) -> int:
	if len(argv) < 5:
		return OTA_REQUEST_NONE
	ota_flag = int(argv[4])
	if ota_flag not in (OTA_REQUEST_NONE, OTA_REQUEST_PENDING):
		sys.exit('ota_flag must be 0 (none) or 1 (update pending)')
	return ota_flag

def main(argv):
	if len(argv) not in (4, 5):
		sys.exit('usage: make_header.py <application.bin> <header.bin> <MAJOR.MINOR.PATCH> [ota_flag]')
	firmware_path, header_path = argv[1], argv[2]
	packed_version = pack_version(*parse_semver(argv[3]))
	ota_flag = parse_ota_flag(argv)
	with open(firmware_path, 'rb') as firmware_file:
		firmware = firmware_file.read()
	with open(header_path, 'wb') as header_file:
		header_file.write(pad_to_flash_word(build_header(firmware, packed_version, ota_flag)))
	print(f'version {argv[3]} -> 0x{packed_version:08X}, ota_flag {ota_flag}')

if __name__ == '__main__':
	main(sys.argv)