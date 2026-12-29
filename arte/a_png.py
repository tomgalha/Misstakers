import sys, glob, os
from PIL import Image
for f in glob.glob(sys.argv[1] + '/*.rgba'):
    with open(f, 'rb') as h: w, k = map(int, h.readline().split()); im = Image.frombytes('RGBA', (w, k), h.read())
    n = os.path.basename(f)[:-5]
    if n == 'fondo': bg = Image.new('RGBA', im.size, 'white'); bg.alpha_composite(im); im = bg.convert('RGB')
    im.save(f'{sys.argv[2]}/{n}.png', optimize=True)
