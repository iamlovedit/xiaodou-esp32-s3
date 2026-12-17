"""Build, verify, or back up and flash one explicitly named ESP32-S3 serial port."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import struct
import subprocess
import sys
import time

ROOT = Path(__file__).resolve().parents[1]
PROJECT = ROOT/'firmware'
BUILD = PROJECT/'build'
CACHE = Path.home()/'.cache'/'deskbot-idf55'
RELEASE = ROOT/'releases'/'firmware'/'deskbot-s3-v1.0.0.bin'
BUILT = BUILD/'merged.bin'


def verify(data):
    """Verify the IDF app/boot headers, appended digests, and default factory partition."""
    for offset, limit in [(0, 0x8000), (0x10000, len(data))]:
        if (data[offset] != 0xe9 or data[offset+12:offset+14] != b'\x09\x00'
                or data[offset+23] != 1):
            raise ValueError('Expected a hashed ESP32-S3 image')
        pos = offset + 24
        for _ in range(data[offset+1]):
            pos += 8 + struct.unpack_from('<I',data,pos+4)[0]
        end = (pos+16) & ~15  # Padding through the XOR checksum byte
        if end+32>limit or hashlib.sha256(data[offset:end]).digest()!=data[end:end+32]:
            raise ValueError(f'Invalid image digest at {offset:#x}')
        if offset and end+32!=len(data):
            raise ValueError('Unexpected bytes after app')
    if struct.unpack_from('<HBBII',data,0x8040)!=(0x50aa,0,0,0x10000,0x100000):
        raise ValueError('Unexpected factory partition')
    if hashlib.md5(data[0x8000:0x8060]).digest()!=data[0x8070:0x8080]:
        raise ValueError('Partition table checksum mismatch')
    return hashlib.sha256(data).hexdigest()


def check(image):
    print('Image:', image, flush=True)
    if image == BUILT and not image.is_file():
        raise SystemExit('Run python tools/deskbot.py build first.')
    digest = verify(image.read_bytes())
    if image.with_suffix('.sha256').read_text(encoding='ascii').split()[0] != digest:
        raise ValueError('Bundle checksum mismatch')
    print('ESP32-S3 | bootloader, partition table, app OK |',digest,flush=True)


def environment():
    env=os.environ.copy()
    python=Path(sys.executable)
    if not env.get('IDF_PATH') and (CACHE/'esp-idf-v5.5.3/tools/idf.py').is_file():
        # The isolated SDK cache on the development PC. No global PATH changes.
        venv=CACHE/'python_env/idf5.5_py3.11_env'
        python=venv/'Scripts/python.exe'
        paths=[python.parent,CACHE/'tools/xtensa-esp-elf/esp-14.2.0_20251107/xtensa-esp-elf/bin',
               CACHE/'tools/ninja/1.12.1',CACHE/'tools/cmake/3.30.2/bin']
        env.update(IDF_PATH=str(CACHE/'esp-idf-v5.5.3'),IDF_TOOLS_PATH=str(CACHE),
                   IDF_COMPONENT_MANAGER='0',IDF_PYTHON_ENV_PATH=str(venv),
                   ESP_ROM_ELF_DIR=str(CACHE/'tools/esp-rom-elfs/20241011'),
                   PATH=os.pathsep.join([*(str(p) for p in paths),env['PATH']]))
    env.update(IDF_TARGET='esp32s3',PYTHONUTF8='1')
    return python,env


def build():
    python,env=environment()
    if not env.get('IDF_PATH'):
        raise SystemExit('Run this command from an ESP-IDF 5.5 terminal.')
    dest=BUILD
    idf=Path(env['IDF_PATH'])/'tools/idf.py'
    subprocess.run([python,idf,'-B',dest,'-D',f'SDKCONFIG={dest / "sdkconfig"}','build'],
                   env=env,cwd=PROJECT,check=True)
    merged=BUILT
    subprocess.run([python,'-m','esptool','--chip','esp32s3','merge_bin','-o',merged,
                    '@flash_args'],env=env,cwd=dest,check=True)
    data=merged.read_bytes()
    digest=verify(data)
    sources=json.loads((dest/'flasher_args.json').read_text(encoding='utf8'))
    for addr,filename in sources['flash_files'].items():
        start=int(addr,0)
        part=(dest/filename).read_bytes()
        if data[start:start+len(part)] != part:
            raise ValueError('Image differs at '+addr)
    merged.with_suffix('.sha256').write_text(digest+'  '+merged.name+'\n',encoding='ascii')
    check(merged)
    print('Use --built with check or flash to select this build. The release is unchanged.')


def flash(port, image):
    check(image)
    python,env=environment()
    def esptool(*args):
        subprocess.run([python,'-m','esptool','--chip','esp32s3','--port',port,
                        '--baud','460800',*args],env=env,cwd=ROOT,check=True)
    backups=Path.home()/'DeskBot-backups'
    backups.mkdir(exist_ok=True)
    saved=backups/f's3-{time.time_ns()}.bin'
    esptool('read_flash','0','ALL',saved)
    if saved.stat().st_size < 2*1024*1024:
        raise ValueError('Incomplete backup or unsupported flash capacity')
    print('Backup saved:',saved,flush=True)
    esptool('write_flash','0x0',image)


if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    commands=parser.add_subparsers(dest='command',required=True)
    commands.add_parser('build')
    for name in ('check','flash'):
        command=commands.add_parser(name)
        command.add_argument('--built',action='store_true',
                             help='Use firmware/build/merged.bin instead of the bundled v1.0.0 image')
        if name=='flash':
            command.add_argument('port',help='Board serial port, for example COM5')
    args=parser.parse_args()
    if args.command=='build': build()
    elif args.command=='check': check(BUILT if args.built else RELEASE)
    else: flash(args.port, BUILT if args.built else RELEASE)
