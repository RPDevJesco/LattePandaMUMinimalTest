#!/usr/bin/env python3
import sys, os, struct, subprocess, tempfile

efi_src   = sys.argv[1]
img_path  = sys.argv[2]
img_mb    = int(sys.argv[3]) if len(sys.argv) > 3 else 64

SECTOR      = 512
TOTAL_SECS  = img_mb * 1024 * 1024 // SECTOR
FAT_START   = 2048
FAT_OFFSET  = FAT_START * SECTOR

# 1. Create blank image
with open(img_path, 'wb') as f:
    f.write(bytes(img_mb * 1024 * 1024))
print(f"  Created {img_path} ({img_mb} MiB)")

def lba_to_chs(lba):
    if lba >= 1024 * 255 * 63:
        return (0xFE, 0xFF, 0xFF)
    c = lba // (255 * 63)
    r = lba % (255 * 63)
    h = r // 63
    s = (r % 63) + 1
    return (h & 0xFF, (s & 0x3F) | ((c >> 2) & 0xC0), c & 0xFF)

fat_size = TOTAL_SECS - FAT_START
h1, s1, c1 = lba_to_chs(FAT_START)
h2, s2, c2 = lba_to_chs(FAT_START + fat_size - 1)
entry = struct.pack('<BBBBBBBBII',
                    0x80, h1, s1, c1, 0x0C, h2, s2, c2, FAT_START, fat_size)

with open(img_path, 'r+b') as f:
    f.seek(0x1BE)
    f.write(entry)
    f.write(bytes(48))
    f.seek(510)
    f.write(b'\x55\xAA')
print(f"  MBR written (FAT32 LBA, start={FAT_START}, size={fat_size} sectors)")

mtoolsrc = img_path + '.mtoolsrc'
with open(mtoolsrc, 'w') as f:
    f.write(f'mtools_skip_check=1\n')
    f.write(f'drive c: file="{os.path.abspath(img_path)}" offset={FAT_OFFSET}\n')

env = os.environ.copy()
env['MTOOLSRC'] = mtoolsrc

def run(cmd):
    r = subprocess.run(cmd, env=env, capture_output=True, text=True)
    if r.returncode != 0:
        print(f"  ERROR: {' '.join(cmd)}")
        print(r.stdout)
        print(r.stderr)
        sys.exit(1)
    return r

run(['mformat', '-F', '-v', 'LPEFI', 'c:'])
print("  FAT32 formatted")
run(['mmd', 'c:/EFI'])
run(['mmd', 'c:/EFI/BOOT'])
run(['mcopy', efi_src, 'c:/EFI/BOOT/BOOTX64.EFI'])
print(f"  Copied {efi_src} -> EFI/BOOT/BOOTX64.EFI")

r = subprocess.run(['mdir', 'c:/EFI/BOOT/'], env=env, capture_output=True, text=True)
print("  VERIFY:")
print(r.stdout.strip())
os.unlink(mtoolsrc)
print(f"  Image ready: {img_path}")