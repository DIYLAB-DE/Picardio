#!/usr/bin/env python3
"""Erzeugt und prüft die Flash-MP3s aus den angenommenen WAV-Hörfassungen."""
import argparse
import hashlib
import json
from pathlib import Path
import subprocess
import wave

ROOT = Path(__file__).resolve().parents[1]
ASSETS = ROOT / 'assets/audio/startsound'
OUTPUT = ASSETS / 'firmware'
MANIFEST = ASSETS / 'firmware.json'
OPTIONS = ['-map_metadata', '-1', '-vn', '-codec:a', 'libmp3lame', '-b:a', '128k',
           '-ar', '44100', '-ac', '1', '-write_xing', '1', '-id3v2_version', '0', '-write_id3v1', '0']


def sha256(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def sources():
    provenance = json.loads((ASSETS / 'herkunft-und-einstellungen.json').read_text())
    records = {item['sprache']: item for item in provenance['dateien']}
    result = []
    for language in ('de', 'en'):
        name = f'startsound-{language}.wav'
        source = ASSETS / name
        expected = records[language]
        if expected['hoerfassung'] != name or sha256(source) != expected['sha256_hoerfassung']:
            raise ValueError(f'Hörfassung stimmt nicht mit der Freigabe überein: {name}')
        with wave.open(str(source)) as audio:
            if (audio.getnchannels(), audio.getsampwidth(), audio.getframerate(), audio.getcomptype()) != (1, 2, 44100, 'NONE'):
                raise ValueError(f'Unerwartetes WAV-Format: {name}')
        result.append(source)
    return result


def encode():
    inputs = sources()
    version = subprocess.check_output(['ffmpeg', '-version'], text=True).splitlines()[0]
    OUTPUT.mkdir(parents=True, exist_ok=True)
    records = []
    for source in inputs:
        target = OUTPUT / source.with_suffix('.mp3').name
        subprocess.run(['ffmpeg', '-nostdin', '-hide_banner', '-loglevel', 'error', '-y',
                        '-i', str(source), *OPTIONS, str(target)], check=True)
        records.append({'quelle': source.name, 'sha256_quelle': sha256(source),
                        'datei': target.name, 'sha256': sha256(target), 'bytes': target.stat().st_size})
    MANIFEST.write_text(json.dumps({'ffmpeg': version, 'optionen': OPTIONS, 'dateien': records},
                                   ensure_ascii=False, indent=2) + '\n')


def prepare(destination=None):
    inputs = sources()
    manifest = json.loads(MANIFEST.read_text())
    records = manifest['dateien']
    names = {source.with_suffix('.mp3').name for source in inputs}
    if manifest['optionen'] != OPTIONS or len(records) != 2 or {item['datei'] for item in records} != names:
        raise ValueError('MP3-Manifest enthält nicht die erwarteten zwei Fassungen oder Einstellungen')
    for source in inputs:
        item = next(item for item in records if item['datei'] == source.with_suffix('.mp3').name)
        target = OUTPUT / item['datei']
        if (item['quelle'] != source.name or item['sha256_quelle'] != sha256(source) or
                item['sha256'] != sha256(target) or item['bytes'] != target.stat().st_size):
            raise ValueError(f'MP3 oder WAV stimmt nicht mit dem Manifest überein: {target.name}')
    if destination is not None:
        destination = Path(destination)
        destination.mkdir(parents=True, exist_ok=True)
        if any(path.name not in names or not path.is_file() or path.is_symlink() for path in destination.iterdir()):
            raise ValueError(f'Unerwarteter Inhalt im erzeugten Flashverzeichnis: {destination}')
        for name in sorted(names):
            content = (OUTPUT / name).read_bytes()
            target = destination / name
            if not target.exists() or target.read_bytes() != content:
                target.write_bytes(content)
    print(f'Startsound: zwei geprüfte MP3s, {sum(item["bytes"] for item in records)} Bytes')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--encode', action='store_true', help='MP3s und Manifest mit FFmpeg erneut erzeugen')
    parser.add_argument('--prepare', type=Path, help='Geprüfte MP3s für den Dateisystembuild bereitstellen')
    args = parser.parse_args()
    if args.encode:
        encode()
    prepare(args.prepare)
