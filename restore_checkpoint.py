#!/usr/bin/env python3
"""Validate and extract the exact Recovery46 release into a new directory."""
import argparse
import hashlib
import json
import shutil
import tempfile
import zipfile
from pathlib import Path, PurePosixPath

ARCHIVE_SHA = 'c3825a189406f77c760c01b33d0f601cf930e30493c341993832fee0328adc99'
MANIFEST_SHA = '5e8848f223dbf3cf69c708415668ddc7e6401e2fbc89f79da03bc4da3b237fa1'


def digest(data):
    return hashlib.sha256(data).hexdigest()


def restore(archive, destination):
    destination = destination.resolve()
    if destination.exists():
        raise FileExistsError(destination)
    with archive.open('rb') as source:
        if hashlib.file_digest(source, 'sha256').hexdigest() != ARCHIVE_SHA:
            raise ValueError('Archive SHA-256 mismatch')
    with zipfile.ZipFile(archive) as bundle:
        manifest = bundle.read('candidate46/manifest.json')
        if digest(manifest) != MANIFEST_SHA:
            raise ValueError('Manifest SHA-256 mismatch')
        pins = json.loads(manifest)['files']
        expected = {'candidate46/' + name for name in pins} | {'candidate46/manifest.json'}
        members = bundle.namelist()
        if len(pins) != 1545 or len(members) != len(expected) or set(members) != expected:
            raise ValueError('Archive member set differs from manifest')
        destination.parent.mkdir(parents=True, exist_ok=True)
        stage = Path(tempfile.mkdtemp(prefix='.recovery46-', dir=destination.parent))
        try:
            for member in members:
                name = PurePosixPath(member)
                if name.is_absolute() or '..' in name.parts or '\\' in member:
                    raise ValueError(f'Unsafe member name: {member}')
                data = bundle.read(member)
                pin = MANIFEST_SHA if member == 'candidate46/manifest.json' else pins[member.removeprefix('candidate46/')]
                if digest(data) != pin:
                    raise ValueError(f'Hash mismatch: {member}')
                target = stage.joinpath(*name.parts)
                target.parent.mkdir(parents=True, exist_ok=True)
                target.write_bytes(data)
            stage.rename(destination)
        finally:
            if stage.exists():
                shutil.rmtree(stage)
    print(f'Verified all {len(pins)} pinned files plus manifest; restored to {destination / "candidate46"}')


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('archive', type=Path)
    parser.add_argument('destination', type=Path, help='New, nonexistent output directory')
    args = parser.parse_args()
    restore(args.archive, args.destination)


if __name__ == '__main__':
    main()
