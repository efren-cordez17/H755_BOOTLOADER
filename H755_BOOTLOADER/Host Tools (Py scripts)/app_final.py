# app_final.py <application.bin> <ota_image.bin> <version>
import struct 
import sys
import zlib

APP_MAGIC_NUMBER = 0xABCDEFAB
PREFIX_FORMAT = '<IIII16x' #little-endian: magic, payload size, payload CRC-32, version,
			   #then 16 zero bytes so the prefix is one 32-byte flash word


def build_ota_image(firmware: bytes, version: int) -> bytes:
	crc32 = zlib.crc32(firmware) & 0xFFFFFFFF
	prefix = struct.pack(PREFIX_FORMAT, APP_MAGIC_NUMBER, len(firmware), crc32, version)
	return prefix + firmware


def main(argv):
	firmware_path, image_path, version = argv[1], argv[2], int(argv[3])
	with open(firmware_path, 'rb') as firmware_file:
		firmware = firmware_file.read()
	with open(image_path, 'wb') as image_file:
		image_file.write(build_ota_image(firmware, version))


if __name__ == '__main__':
	main(sys.argv)



