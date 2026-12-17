"""Build the offline local test page. No web server or assets needed at runtime."""
import base64
from pathlib import Path
import shutil
import subprocess
import sys

root = Path(__file__).resolve().parent.parent
firmware = root/'firmware'/'main'
simulator = root/'simulator'
out = root/'out'/'simulator'
out.mkdir(parents=True,exist_ok=True)
zig = sys.argv[1] if len(sys.argv)>1 else shutil.which('zig')
if not zig:
    zig = Path.home()/'.cache'/'deskbot-idf55'/'zig'/'ziglang'/'zig.exe'
    if not zig.is_file():
        raise SystemExit('Install Zig or pass its executable path to tools/build_lab.py.')
wasm = out/'core.wasm'
core = firmware/'core'
subprocess.run([zig,'cc','--target=wasm32-freestanding','-Oz','-fno-builtin',
                '-nostdlib','-Wl,--no-entry','-Wl,--export-memory','-I',core,
                core/'robot.c',core/'face.c',simulator/'src'/'device.c','-o',wasm],
               cwd=root,check=True)
template = (simulator/'src'/'index.html').read_text(encoding='utf8')
for tag, path in [('CORE',wasm)] + [(n.upper(),firmware/'voice'/f'{n}.pcm')
                                    for n in ['hello','quiet','rest']]:
    data=path.read_bytes()
    if tag!='CORE' and not (0<len(data)<=98304 and len(data)%2==0):
        raise ValueError('Invalid PCM length')
    placeholder='{{'+tag+'}}'
    assert template.count(placeholder)==1, tag
    template=template.replace(placeholder,base64.b64encode(data).decode('ascii'))
(simulator/'DeskBot.html').write_text(template,encoding='utf8',newline='\r\n')
print('simulator/DeskBot.html written')
