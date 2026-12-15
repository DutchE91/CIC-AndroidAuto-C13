"""Assemble the CIC-AndroidAuto-C13 USB stick folder (and optionally its zip).

usage:
  python tools/make_stick.py --aa <aa build out>/usb/AAP --video <dir> --blob <h264blob.bin>
                             --out <new folder> [--aa14 <AAPlugin 1.4 AAP dir>] [--zip <file.zip>]

  --aa     AAP folder of the AA build (aa/tools/build.py --out <dir>): AAPlugin.so, libcicaa.so, cicaalive,
           dspload, AAPlugin.xml, AAPlugin.manifest, aapsplash.
  --video  folder with the video engine binaries from CPL-CIC_Plugin (wdijahah/bmw-cic-mmi release):
           libcicplay.so, auxsrc, cicaalive, dspload
  --blob   h264blob.bin built by dsp/build.sh
  --aa14   optional AAP folder of the AAPlugin 1.4 package (josemalm32): its aapsplash and dspload are used
           instead of the ones from --aa (the published 1.1.2C13 zip does this)
Never put BMW firmware (dsp_e9x.bin, dvd_dm642*.bin) or key/certificate files on the stick: this script refuses.
"""
import argparse, hashlib, shutil, sys, zipfile
from pathlib import Path

repo = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(repo / 'aa' / 'tools'))
import encdec_sh  # noqa: E402

ap = argparse.ArgumentParser()
ap.add_argument('--aa', required=True, type=Path)
ap.add_argument('--video', required=True, type=Path)
ap.add_argument('--blob', required=True, type=Path)
ap.add_argument('--aa14', type=Path)
ap.add_argument('--out', required=True, type=Path)
ap.add_argument('--zip', type=Path)
ap.add_argument('--version', default='AA 1.1.2C13 FULL')
a = ap.parse_args()
assert not a.out.exists(), f'{a.out} exists'

sha = lambda p: hashlib.sha256(Path(p).read_bytes()).hexdigest()
aap, vid, sets = a.out / 'AAP', a.out / 'AAVIDEO', a.out / 'AAVSET'
for d in (aap, vid, sets):
    d.mkdir(parents=True)
for n in ('AAPlugin.so', 'AAPlugin.xml', 'AAPlugin.manifest', 'libcicaa.so', 'cicaalive'):
    shutil.copyfile(a.aa / n, aap / n)
for n in ('aapsplash', 'dspload'):
    shutil.copyfile((a.aa14 or a.aa) / n, aap / n)
for n in ('libcicplay.so', 'auxsrc', 'cicaalive', 'dspload'):
    shutil.copyfile(a.video / n, vid / n)
shutil.copyfile(a.blob, vid / 'h264blob.bin')
shutil.copyfile(repo / 'installer' / 'AAVIDEO' / 'install.sh', vid / 'install.sh')
for f in (repo / 'installer' / 'AAVSET').iterdir():
    shutil.copyfile(f, sets / f.name)
plain = (repo / 'installer' / 'copie_scr.plain.sh').read_bytes()
enc = encdec_sh.transform(plain)
assert encdec_sh.transform(enc) == plain, 'encode roundtrip'
(a.out / 'copie_scr.sh').write_bytes(enc)
(a.out / 'VERSION').write_bytes(a.version.encode())
# licences travel with the binaries (PolyForm NC, GPL-3.0, Apache-2.0 for mbed TLS, upstream notices)
lic = a.out / 'LICENSES'
shutil.copytree(repo / 'LICENSES', lic)
shutil.copyfile(repo / 'NOTICE.md', lic / 'NOTICE.md')
shutil.copyfile(repo / 'aa' / 'NOTICE.md', lic / 'AAPLUGIN-NOTICE.md')

files = sorted(p for p in a.out.rglob('*') if p.is_file())
for p in files:
    low = p.name.lower()
    assert not (low.startswith(('dsp_e9x', 'dvd_dm642', 'aahu', 'identity', 'hu.'))
                or low.endswith(('.key', '.pk8', '.pem', '.crt', '.p7b'))), f'refusing to ship {p.name}'
for p in files:
    print(f'{sha(p)}  {p.relative_to(a.out).as_posix()}')
if a.zip:
    with zipfile.ZipFile(a.zip, 'w', zipfile.ZIP_DEFLATED) as z:
        for p in files:
            z.write(p, p.relative_to(a.out).as_posix())
    print(f'{sha(a.zip)}  {a.zip.name}  ({a.zip.stat().st_size} bytes)')
