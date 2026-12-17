"""Make the GitHub release zip of CIC-AndroidAuto-C13 FULL7 from the car-tested FULL7 stick folder.

usage: python tools/make_release_full7.py <STICK_AA_C13_FULL7 folder> <out.zip>

Everything on the stick is copied unchanged, except files that may never be published: BMW firmware
(dsp_e9x.bin, dvd_dm642*.bin, HmiMain, fs0 dumps), head-unit keys/certificates (AAHU.*, hu.*), MFI files,
logs and core dumps. The licences of this repository are added under LICENSES/.
"""
import hashlib, re, sys, zipfile
from pathlib import Path

repo = Path(__file__).resolve().parent.parent
stick, out = Path(sys.argv[1]), Path(sys.argv[2])
assert not out.exists(), f'{out} exists'
BAD = re.compile(r'(dsp_e9x|dvd_dm642|hmimain|fs0|aahu|^hu\.|mfi|identity|\.pk8$|\.pem$|\.crt$|\.key$|\.core$|'
                 r'aalogs|aavlogs|install\.txt|cicinfo|\.log$)', re.I)
files, skipped = [], []
for p in sorted(stick.rglob('*')):
    if p.is_file():
        rel = p.relative_to(stick).as_posix()
        (skipped if any(BAD.search(part) for part in rel.split('/')) else files).append((rel, p))
lic = [(f'LICENSES/{p.name}', p) for p in sorted((repo / 'LICENSES').iterdir())]
lic += [('LICENSES/NOTICE.md', repo / 'NOTICE.md'), ('LICENSES/AAPLUGIN-NOTICE.md', repo / 'aa' / 'NOTICE.md')]
with zipfile.ZipFile(out, 'w', zipfile.ZIP_DEFLATED) as z:
    for rel, p in files + lic:
        z.write(p, rel)
for rel, _ in skipped:
    print('LEFT OUT', rel)
for rel, p in files + lic:
    print(hashlib.sha256(p.read_bytes()).hexdigest(), rel)
print('zip', hashlib.sha256(out.read_bytes()).hexdigest(), out.name)
