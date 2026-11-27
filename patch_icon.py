"""Patch qmake-generated icon references; --check never modifies files."""
from pathlib import Path
import argparse, hashlib, re
ap=argparse.ArgumentParser()
ap.add_argument('--check',action='store_true')
ap.add_argument('--target',choices=['DoodleJump'],default='DoodleJump')
ap.add_argument('--dir',default='.',help='directory containing generated RSS and PKG files')
a=ap.parse_args(); root=Path(a.dir).resolve(); source=Path(__file__).resolve().parent
mbm=source/'DoodleJump.mbm'; digest='5b9ce09731fe5bbb65cbb74f3416d396c1630582f142d3dede3231829d1324cc'
if not mbm.is_file() or hashlib.sha256(mbm.read_bytes()).hexdigest()!=digest: raise SystemExit('Verified MBM missing or changed.')
t=a.target.encode('ascii'); rss=root/(a.target+'.rss'); pkg=root/(a.target+'_template.pkg')
if not rss.is_file() or not pkg.is_file(): raise SystemExit('Generated RSS/template PKG missing. Run qmake and use --dir if needed.')
# Use the existing application icon name.
icon=t+b'.mbm'; old=t+b'.mif'; path=mbm.as_posix().encode('ascii')
r=rss.read_bytes(); p=pkg.read_bytes()
r2,n=re.subn(rb'number_of_icons\s*=\s*[01];',b'number_of_icons = 1;',r)
r2,k=re.subn(rb'(icon_file\s*=\s*"[^"\r\n]*?)'+re.escape(t)+rb'\.(?:mif|mbm)(";)',lambda m:m.group(1)+icon+m.group(2),r2)
# Install the supplied verified MBM.
pattern=rb'(?m)^"[^"\r\n]*DoodleJump\.(?:mif|mbm)"\s*-\s*"!:[^"\r\n]*'+re.escape(t)+rb'\.(?:mif|mbm)"'
line=b'"'+path+b'" - "!:\\resource\\apps\\'+icon+b'"'
p2,j=re.subn(pattern,lambda m:line,p)
if (n,k,j)!=(1,1,1): raise SystemExit('Unexpected generated resource structure; no edits made.')
changes=[(rss,r,r2),(pkg,p,p2)]
stub=root/(a.target+'_stub.pkg')
if stub.exists():
    b=stub.read_bytes(); changes.append((stub,b,b.replace(old,icon)))
if a.check:
    if any(before!=after for _,before,after in changes): raise SystemExit('FAIL: icon patch absent or overwritten. Run patch_icon.py again.')
    # Check any actual application PKG created by the build (not the installer wrapper).
    final=root/(a.target+'.pkg')
    if final.exists():
        f=final.read_bytes()
        if old in f or icon not in f: raise SystemExit('FAIL: final application PKG does not reference raster icon. Repackage after patch.')
    print('PASS: MBM SHA256, RSS, template and available stub/final PKG references.')
else:
    for f,b,c in changes:
        backup=f.with_suffix(f.suffix+'.bak')
        if not backup.exists(): backup.write_bytes(b)
        if b!=c: f.write_bytes(c)
    print('Patched RSS/template/stub. Build without qmake; run --check after build.')
