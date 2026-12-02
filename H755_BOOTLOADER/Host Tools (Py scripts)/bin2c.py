#bin2c.py ota_image.bin -> ota_image.h

import sys

BYTES_PER_LINE = 12

def format_c_array(image: bytes) -> str:
	lines = []
	for start in range(0, len(image), BYTES_PER_LINE):
		row = image[start:start + BYTES_PER_LINE]
		lines.append('   ' + ', '.join('0x%02X' % value for value in row) + ',')
	return '\n'.join(lines)


def main(argv):
	with open(argv[1], 'rb') as image)file:
		image = image_file.read()
	with open(argv[2], 'w') as header_file:
		header_file.write('#include <stdint.h>\n')
		header_file.write('static const uint8_t ota_image_bin[] = {\n')
		header_file.write(format_c_array(image) + '\n};\n')
		header_file.write('static const uint32_t ota_image_bin_len = %d;\n' % len(image))

if __name__ == '__main__':
	main(sys.argv)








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

