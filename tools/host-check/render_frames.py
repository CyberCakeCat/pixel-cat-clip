# Turns the frames from harness.cpp into PNG and GIF pictures.
# Needs Python 3 with numpy and Pillow. Run from this folder:  python3 render_frames.py out
import sys, pathlib
import numpy as np
from PIL import Image

src = pathlib.Path(sys.argv[1] if len(sys.argv) > 1 else 'out')

def rgb(a):
    a = a.astype(np.uint32)
    r = (a >> 11) & 31; g = (a >> 5) & 63; b = a & 31
    return np.stack([(r << 3) | (r >> 2), (g << 2) | (g >> 4), (b << 3) | (b >> 2)], -1).astype(np.uint8)

cats = np.fromfile(src / 'cat.bin', dtype='<u2').reshape(3, 150, 34, 64)
for m, name in enumerate(['slept-well', 'so-so', 'rough-night']):
    frames = [Image.fromarray(rgb(cats[m, i])).resize((320, 170), Image.NEAREST) for i in range(0, 150, 2)]
    frames[20].save(src / f'{name}.png')
    frames[0].save(src / f'{name}.gif', save_all=True, append_images=frames[1:], duration=80, loop=0)
surv = src / 'surv.bin'
if surv.exists():
    s = np.fromfile(surv, dtype='<u2').reshape(-1, 170, 320)
    Image.fromarray(rgb(s[1])).save(src / 'we-survived.png')
print('saved to', src)
