#!/usr/bin/env python3
"""Package the reviewed source and locally built universal macOS binaries."""
from pathlib import Path
import hashlib, json, plistlib, subprocess, sys, zipfile
ROOT = Path(__file__).resolve().parents[1]
VERSION = 'v0.1.0-preview.1'
OUT = Path(sys.argv[1]).resolve() if len(sys.argv) > 1 else ROOT / 'release'
OUT.mkdir(parents=True, exist_ok=True)
NAMES = ['BurstLoop', 'BlockShuffleArea', 'PersonCopies', 'PersonCut', 'PersonCutRVM', 'CopiesTimecode', 'ShowRecorder']
def source_files():
    return sorted(p for p in ROOT.rglob('*') if p.is_file() and not any(part in ('build', 'dist', '.git', 'release', '.DS_Store') for part in p.relative_to(ROOT).parts))
manifest = []
for name in NAMES:
    bundles = list((ROOT / 'tools' / name / 'dist').glob('*.bundle')) + list((ROOT / 'tools' / name / 'dist').glob('*.app'))
    if len(bundles) != 1:
        raise SystemExit(f'Expected one built product for {name}')
    bundle = bundles[0]
    subprocess.run(['codesign', '--verify', '--deep', '--strict', str(bundle)], check=True)
    info = plistlib.loads((bundle / 'Contents/Info.plist').read_bytes())
    binary = bundle / 'Contents/MacOS' / info['CFBundleExecutable']
    arches = subprocess.check_output(['lipo', '-archs', str(binary)], text=True).split()
    if set(arches) != {'arm64', 'x86_64'}:
        raise SystemExit(f'Expected universal binary for {name}, got {arches}')
    manifest.append({'tool': name, 'bundle': bundle.name, 'version': info['CFBundleShortVersionString'], 'architectures': arches, 'sha256': hashlib.sha256(binary.read_bytes()).hexdigest()})
source_zip = OUT / f'public-tools-{VERSION}-source.zip'
with zipfile.ZipFile(source_zip, 'w', zipfile.ZIP_DEFLATED) as z:
    for p in source_files():
        z.write(p, 'public-tools/' + str(p.relative_to(ROOT)))
binary_zip = OUT / f'public-tools-{VERSION}-macos-universal.zip'
with zipfile.ZipFile(binary_zip, 'w', zipfile.ZIP_DEFLATED) as z:
    for name in NAMES:
        for p in sorted((ROOT / 'tools' / name / 'dist').rglob('*')):
            if p.is_file() and p.name != '.DS_Store':
                z.write(p, 'public-tools-macos/' + name + '/' + str(p.relative_to(ROOT / 'tools' / name / 'dist')))
    for p in source_files():
        z.write(p, 'public-tools-macos/source/' + str(p.relative_to(ROOT)))
    z.writestr('public-tools-macos/BUILD-MANIFEST.json', json.dumps(manifest, indent=2) + '\n')
    z.writestr('public-tools-macos/START-HERE.txt', 'PUBLIC TOOLS — early preview\nRead source/README.md and source/docs/INSTALLATION.md before installing.\nAll corresponding source and licenses are included under source/.\nBinaries are ad-hoc signed, not notarized. Rehearse in Arena before live use.\n')
checksums = OUT / 'SHA256SUMS.txt'
checksums.write_text(''.join(f'{hashlib.sha256(p.read_bytes()).hexdigest()}  {p.name}\n' for p in (source_zip, binary_zip)))
for p in (source_zip, binary_zip):
    with zipfile.ZipFile(p) as z:
        if z.testzip() is not None:
            raise SystemExit(f'Archive verification failed: {p.name}')
    print(p.name, p.stat().st_size, 'bytes')
print(checksums.name)
