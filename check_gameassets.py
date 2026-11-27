"""Validate local bank against PCM inputs and generated deployment template."""
from pathlib import Path
import argparse,re,struct
from prepare_audio_bank import IDS,MAGIC
p=argparse.ArgumentParser();p.add_argument('--target',default='DoodleJump');p.add_argument('--dir',default='.',help='directory containing generated package template');a=p.parse_args();root=Path(__file__).resolve().parent
bank=root/'audio'/'classic.pak'; bg=root/'assets'/'offline_background.png'
b=bank.read_bytes()
if len(b)<88 or b[:8]!=MAGIC: raise SystemExit('Invalid bank header')
sizes=struct.unpack_from('<20I',b,8);pos=88
for i,n in zip(IDS,sizes):
    if not n or n%2 or b[pos:pos+n]!=(root/'audio'/('%d.pcm'%i)).read_bytes():raise SystemExit('Invalid or stale bank sample: %d'%i)
    pos+=n
if pos!=len(b):raise SystemExit('Invalid bank size')
if not bg.is_file() or not bg.stat().st_size:raise SystemExit('Missing offline background')
pkg=Path(a.dir).resolve()/(a.target+'_template.pkg')
if not pkg.is_file():raise SystemExit('Run qmake first: missing '+str(pkg))
s=pkg.read_text(encoding='utf-8-sig',errors='replace').replace('\\','/').lower()
for f in [bank,bg]:
    if not re.search(r'"[^"\n]*"\s*-\s*"[^"\n]*/doodle_assets/'+re.escape(f.name.lower())+r'"',s):raise SystemExit('Missing deployment entry: '+f.name)
print('PASS: 20 byte-identical PCM samples in bank; bank and background present in SIS template.')
