#!/usr/bin/env python3
"""Erzeugt Webtexte, die unveränderte Grundpalette und komprimierte Firmware-Ressourcen."""
import gzip
import hashlib
import json
from pathlib import Path
import re

ROOT = Path(__file__).resolve().parents[1]


def generate(destination):
    destination = Path(destination)
    destination.mkdir(parents=True, exist_ok=True)
    header = (ROOT / 'include/I18n.h').read_text()
    enum = header.split('enum class UiText')[1].split('{', 1)[1].split('};', 1)[0]
    keys = re.findall(r'^\s*(\w+)\s*,', enum, re.M)
    rows = re.findall(r'\{\s*("(?:[^"\\]|\\.)*")\s*,\s*("(?:[^"\\]|\\.)*")\s*\}', (ROOT / 'src/I18n.cpp').read_text())
    assert len(keys) == len(rows), 'Textkatalog und Schlüssel stimmen nicht überein'
    texts = {key: [json.loads(a), json.loads(b)] for key, (a, b) in zip(keys, rows)}
    assert all(all(pair) for pair in texts.values())
    resources = {name: (ROOT / 'web' / name).read_bytes() for name in ('index.html', 'setup.html', 'app.css', 'app.js', 'wifi.js', 'setup.js')}
    resources['texts.js'] = ('window.PICARDIO_TEXTS=' + json.dumps(texts, ensure_ascii=False, separators=(',', ':')) + ';\n').encode()
    colors = re.findall(r'constexpr uint32_t (\w+) = 0x([0-9A-F]{6})', (ROOT / 'include/LcarsPalette.h').read_text())
    resources['theme.css'] = (':root{' + ''.join('--' + key.lower() + ':#' + value + ';' for key, value in colors) + '}\n').encode()
    resources['antonio.ttf'] = (ROOT / 'assets/fonts/Antonio[wght].ttf').read_bytes()
    resources['noto.ttf'] = (ROOT / 'assets/fonts/NotoSans-Regular.ttf').read_bytes()
    resources['OFL-Antonio.txt'] = (ROOT / 'assets/fonts/OFL-Antonio.txt').read_bytes()
    resources['OFL-NotoSans.txt'] = (ROOT / 'assets/fonts/OFL-NotoSans.txt').read_bytes()
    resources['OFL-Dosis.txt'] = (ROOT / 'assets/fonts/OFL-Dosis.txt').read_bytes()
    for page in ('index.html', 'setup.html'):
        html = resources[page].decode()
        for name in ('app.js', 'wifi.js', 'setup.js', 'texts.js', 'app.css', 'theme.css'):
            version = hashlib.sha256(resources[name]).hexdigest()[:12]
            html = html.replace('/' + name + '"', '/' + name + '?v=' + version + '"')
        resources[page] = html.encode()
    types = {'html': 'text/html; charset=utf-8', 'css': 'text/css; charset=utf-8', 'js': 'text/javascript; charset=utf-8', 'ttf': 'font/ttf', 'txt': 'text/plain; charset=utf-8'}
    output = ['// Automatisch aus web/, I18n und LcarsPalette erzeugt.\n#ifndef PICARDIO_WEB_ASSETS_H\n#define PICARDIO_WEB_ASSETS_H\n#include <cstddef>\n#include <cstdint>\n']
    table = []
    for index, (name, data) in enumerate(resources.items()):
        (destination / name).write_bytes(data)
        packed = gzip.compress(data, mtime=0)
        output.append(f'static const uint8_t WEB_ASSET_{index}[] = {{' + ','.join(str(b) for b in packed) + '};\n')
        path = '/' if name == 'index.html' else '/' + name
        table.append(f'{{"{path}", "{types[name.rsplit(".", 1)[1]]}", WEB_ASSET_{index}, sizeof(WEB_ASSET_{index})}}')
    output.append('struct WebAsset { const char *path; const char *type; const uint8_t *data; size_t size; };\nstatic const WebAsset WEB_ASSETS[] = {' + ','.join(table) + '};\n#endif\n')
    target = destination / 'WebAssets.h'
    content = ''.join(output)
    if not target.exists() or target.read_text() != content:
        target.write_text(content)
    return destination


if __name__ == '__main__':
    generate(ROOT / '.pio/web')
