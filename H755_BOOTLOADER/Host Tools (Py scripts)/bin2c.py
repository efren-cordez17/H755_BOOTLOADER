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
	with open(argv[1], 'rb') as image_file:
		image = image_file.read()
	with open(argv[2], 'w') as header_file:
		header_file.write('#include <stdint.h>\n')
		header_file.write('static const uint8_t ota_image_bin[] = {\n')
		header_file.write(format_c_array(image) + '\n};\n')
		header_file.write('static const uint32_t ota_image_bin_len = %d;\n' % len(image))

if __name__ == '__main__':
	main(sys.argv)