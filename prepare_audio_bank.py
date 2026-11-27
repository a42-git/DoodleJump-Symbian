"""Pack existing raw 44.1 kHz mono signed 16-bit LE PCM, unchanged."""
from pathlib import Path
import struct
ROOT = Path(__file__).resolve().parent
IDS = tuple(i for i in range(4,25) if i != 18)
MAGIC = b'DJPCM001'
MAX = 16 * 1024 * 1024

def build(root=ROOT):
    samples = [(root/'audio'/('%d.pcm'%i)).read_bytes() for i in IDS]
    if any(not s or len(s)%2 for s in samples) or sum(map(len,samples)) > MAX:
        raise ValueError('Invalid PCM lengths')
    header = MAGIC + struct.pack('<20I', *map(len,samples))
    path = root/'audio'/'classic.pak'
    tmp = path.with_suffix('.tmp')
    tmp.write_bytes(header+b''.join(samples))
    tmp.replace(path)
    print('PASS: packed 20 unchanged PCM samples, %d bytes' % path.stat().st_size)
    return path

if __name__ == '__main__':
    build()
