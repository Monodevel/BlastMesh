#!/usr/bin/env python3
"""Materializa el upstream fijado y aplica los archivos completos de la integración."""
import argparse
import hashlib
import io
import re
import shutil
import tarfile
import urllib.request
from pathlib import Path

ROOT=Path(__file__).resolve().parents[1]
COMMIT='860011d2dc4d01ecc3719f795821e4a755970a53'
SHA256='03a11d922c6f900a574dc34bf2965b9b2e4d241d9cb52fcd2755389ebf28f89c'
URL=f'https://codeload.github.com/agessaman/MeshCore/tar.gz/{COMMIT}'

def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--archive',type=Path,help='Archivo upstream local; siempre verifica SHA256')
    args=parser.parse_args()
    archive=args.archive or ROOT/'.cache'/'meshcore.tar.gz'
    if not archive.exists():
        archive.parent.mkdir(parents=True,exist_ok=True)
        with urllib.request.urlopen(URL,timeout=60) as response:
            data=response.read(20*1024*1024+1)
        if len(data)>20*1024*1024:raise SystemExit('Archivo demasiado grande')
        if hashlib.sha256(data).hexdigest()!=SHA256:raise SystemExit('SHA256 upstream incorrecto')
        archive.write_bytes(data)
    data=archive.read_bytes()
    if hashlib.sha256(data).hexdigest()!=SHA256:raise SystemExit('SHA256 upstream incorrecto')
    target=ROOT/'.build'/'MeshCore'
    stage=ROOT/'.build'/'staging'
    if stage.exists():shutil.rmtree(stage)
    stage.mkdir(parents=True)
    with tarfile.open(fileobj=io.BytesIO(data),mode='r:gz') as tar:
        # Extract only regular source files. Reject links and path traversal.
        for member in tar:
            path=Path(member.name)
            if path.is_absolute() or '..' in path.parts:raise SystemExit('Ruta upstream insegura')
            if not member.isfile():continue
            relative=Path(*path.parts[1:])
            if relative.parts[0] in ('.cursor','.github','.devcontainer'):continue
            dest=stage/relative;dest.parent.mkdir(parents=True,exist_ok=True)
            with tar.extractfile(member) as src,dest.open('wb') as out:shutil.copyfileobj(src,out)
    shutil.copytree(ROOT/'firmware'/'overlay',stage,dirs_exist_ok=True)
    # Diagnostics go to a silent Stream; keep the real UART exclusive for binary frames.
    # Apply only to application sources, never to Arduino SDK or libraries.
    candidates=list((stage/'src').rglob('*.h'))+list((stage/'src').rglob('*.cpp'))
    candidates.append(stage/'examples/simple_repeater/MyMesh.cpp')
    for path in candidates:
        if 'blastmesh' in path.relative_to(stage).parts:continue
        text=path.read_text();modified=re.sub(r'\bSerial\b','blastLog',text)
        if modified!=text:path.write_text('#include <blastmesh/QuietSerial.h>\n'+modified)
    if target.exists():
        # Keep PlatformIO dependency/build cache across preparation; no deployed configuration lives here.
        cache=target/'.pio'
        if cache.exists():shutil.move(str(cache),stage/'.pio')
        shutil.rmtree(target)
    stage.rename(target)
    print('Preparado:',target)
if __name__=='__main__':main()
