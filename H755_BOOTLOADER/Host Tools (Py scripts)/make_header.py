#Writes one 32-byte flash word flashed at 0x08020000: 20 byte header + 0xFF padding
#<application.bin> <header.bin> <version> [ota_flag: 0 = none (default), 1 = update pending]
import zlib, struct, sys

APP_MAGIC_NUMBER = 0xABCDEFAB
OTA_REQUEST_NONE = 0
OTA_REQUEST_PENDING = 1
HEADER_FORMAT = '<IIIII' #little-endian: flag, magic, size, crc32, version
FLASH_WORD_BYTES = 32    #H7 programs flash in 256-bit words
ERASED_BYTE = b'\xFF'    #same fill the bootloader's Write_Flash uses

def build_header(firmware: bytes, version: int, ota_flag: int) -> bytes:
	crc32 = zlib.crc32(firmware) & 0xFFFFFFFF
	return struct.pack(HEADER_FORMAT, ota_flag, APP_MAGIC_NUMBER, len(firmware), crc32, version)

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
		sys.exit('usage: make_header.py <application.bin> <header.bin> <version> [ota_flag]')
	firmware_path, header_path, version = argv[1], argv[2], int(argv[3])
	ota_flag = parse_ota_flag(argv)
	with open(firmware_path, 'rb') as firmware_file:
		firmware = firmware_file.read()
	with open(header_path, 'wb') as header_file:
		header_file.write(pad_to_flash_word(build_header(firmware, version, ota_flag)))

if __name__ == '__main__':
	main(sys.argv)