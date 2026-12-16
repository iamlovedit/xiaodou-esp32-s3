"""Build the offline local test page. No web server or assets needed at runtime."""
import base64
from pathlib import Path
import subprocess
import sys

root = Path(__file__).resolve().parent.parent
out = root/'out'
out.mkdir(exist_ok=True)
zig = sys.argv[1] if len(sys.argv)>1 else 'zig'
wasm = out/'core.wasm'
subprocess.run([zig,'cc','--target=wasm32-freestanding','-Oz','-fno-builtin',
                '-nostdlib','-Wl,--no-entry','-Wl,--export-memory','-I','main/core',
                'main/core/robot.c','main/core/face.c','lab/device.c','-o',str(wasm)],
               cwd=root,check=True)
template = (root/'lab/index.html').read_text(encoding='utf8')
for tag, path in [('CORE',wasm)] + [(n.upper(),root/f'main/voice/{n}.pcm')
                                    for n in ['hello','quiet','rest']]:
    data=path.read_bytes()
    if tag!='CORE' and not (0<len(data)<=98304 and len(data)%2==0):
        raise ValueError('Invalid PCM length')
    placeholder='{{'+tag+'}}'
    assert template.count(placeholder)==1, tag
    template=template.replace(placeholder,base64.b64encode(data).decode('ascii'))
(root/'DeskBot.html').write_text(template,encoding='utf8')
print('DeskBot.html written')
