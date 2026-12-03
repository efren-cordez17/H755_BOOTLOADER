#Writes 20 byte header that is flashed at 0x08020000
#<application.bin> <header.bin> <version>
import zlib, struct, sys

APP_MAGIC_NUMBER = 0xABCDEFAB
OTA_REQUEST_NONE = 0
HEADER_FORMAT = '<IIIII' #little-endian: flag, magic, size, crc32, version

def build_header(firmware: bytes, version: int) -> bytes:
	crc32 = zlib.crc32(firmware) & 0xFFFFFFFF
	return struct.pack(HEADER_FORMAT, OTA_REQUEST_NONE, APP_MAGIC_NUMBER, len(firmware), crc32, version)

def main(argv):
	firmware_path, header_path, version = argv[1], argv[2], int(argv[3])
	with open(firmware_path, 'rb') as firmware_file:
		firmware = firmware_file.read()
	with open(header_path, 'wb') as header_file:
		header_file.write(build_header(firmware, version))
		
if __name__ == '__main__':
	main(sys.argv)

