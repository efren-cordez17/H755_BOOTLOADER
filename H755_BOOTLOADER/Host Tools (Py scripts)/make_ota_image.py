"""Build firmware.bin (32-byte prefix + app) and manifest.json for the H755 OTA.

Usage:
    python make_ota_image.py <app.bin> <version> [--url URL] [--fw-version TEXT] [--out DIR]
Example:
    python make_ota_image.py arQ2.bin 1.0.1 --url https://example.com/v1.0.1/firmware.bin
"""
import argparse
import hashlib
import json
import re
import struct
import sys
import zlib
from pathlib import Path

IMAGE_FILE_NAME = "firmware.bin"
MANIFEST_FILE_NAME = "manifest.json"

PREFIX_MAGIC = 0xABCDEFAB           # same value as APP_MAGIC_NUMBER in app_header.h
PREFIX_PAD = b"\xFF" * 16           # erased-flash value, keeps the prefix one 32 B flash word
PREFIX_FORMAT = "<4I"               # little-endian: magic, size, crc32, version
STAGING_SIZE_BYTES = 256 * 1024     # OTA_STORAGE_SIZE_BYTES (B2 S6-S7)
PREFIX_SIZE_BYTES = 32
MAX_APP_SIZE_BYTES = STAGING_SIZE_BYTES - PREFIX_SIZE_BYTES  # 262,112 B

MAJOR_MAX, MINOR_MAX, PATCH_MAX = 0xFF, 0xFF, 0xFFFF   # 8 / 8 / 16 bits
VERSION_INVALID = 0xFFFFFFFF        # erased flash; reserved, never a real release
SEMVER_PATTERN = re.compile(r"^(0|[1-9]\d*)\.(0|[1-9]\d*)\.(0|[1-9]\d*)$")

DEFAULT_URL = "<release asset URL>"
DEFAULT_FW_VERSION = "7.1.1"        # config sector (B1 S7) version, unchanged for now
UNSIGNED = ""                       # signature left blank until signing is in scope


def Parse_Semver(text):
    """'1.0.1' -> (1, 0, 1). Plain MAJOR.MINOR.PATCH only: no -rc or +build."""
    match = SEMVER_PATTERN.match(text)
    if match is None:
        sys.exit(f"version '{text}' is not MAJOR.MINOR.PATCH (e.g. 1.0.1)")
    major, minor, patch = (int(part) for part in match.groups())
    if major > MAJOR_MAX or minor > MINOR_MAX or patch > PATCH_MAX:
        sys.exit(f"version '{text}' out of range: max {MAJOR_MAX}.{MINOR_MAX}.{PATCH_MAX}")
    return major, minor, patch


def Pack_Version(major, minor, patch):
    """Same layout as FW_VERSION_PACK() in firmware_version.h: 0xMMmmPPPP."""
    packed = (major << 24) | (minor << 16) | patch
    if packed == VERSION_INVALID:
        sys.exit("255.255.65535 is reserved (looks like erased flash)")
    return packed


def Build_Prefix(app, packed_version):
    """32 B prefix read by the bootloader. Its CRC32 covers the app only."""
    crc32 = zlib.crc32(app) & 0xFFFFFFFF
    return struct.pack(PREFIX_FORMAT, PREFIX_MAGIC, len(app), crc32, packed_version) + PREFIX_PAD


def Build_Manifest(version_text, url, image, fw_version_text):
    """Read by the app's downloader, never by the bootloader.
    SHA256 covers the whole firmware.bin (prefix + app), the exact bytes at url."""
    return {
        "version": version_text,
        "url": url,
        "SHA256": hashlib.sha256(image).hexdigest(),
        "signature": UNSIGNED,
        "FW_Version": fw_version_text,
    }


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("app_bin", help="application binary from STM32CubeIDE")
    parser.add_argument("version", help="MAJOR.MINOR.PATCH, e.g. 1.0.1")
    parser.add_argument("--url", default=DEFAULT_URL, help="release asset URL of firmware.bin")
    parser.add_argument("--fw-version", default=DEFAULT_FW_VERSION, help="config sector version text")
    parser.add_argument("--out", default=".", help="output folder")
    args = parser.parse_args()

    app = Path(args.app_bin).read_bytes()
    if not 0 < len(app) <= MAX_APP_SIZE_BYTES:
        sys.exit(f"app is {len(app)} B; must be 1..{MAX_APP_SIZE_BYTES} B")

    major, minor, patch = Parse_Semver(args.version)
    packed_version = Pack_Version(major, minor, patch)

    image = Build_Prefix(app, packed_version) + app
    manifest = Build_Manifest(args.version, args.url, image, args.fw_version)

    out = Path(args.out)
    out.mkdir(parents=True, exist_ok=True)
    (out / IMAGE_FILE_NAME).write_bytes(image)
    (out / MANIFEST_FILE_NAME).write_text(json.dumps(manifest, indent=2) + "\n")

    print(f"version {args.version} -> 0x{packed_version:08X}")
    print(f"{IMAGE_FILE_NAME} {len(image)} B (prefix {PREFIX_SIZE_BYTES} B + app {len(app)} B)")
    print(json.dumps(manifest, indent=2))


if __name__ == "__main__":
    main()