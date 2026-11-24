"""Stellt ausschließlich die geprüften MP3s im generierten Flashverzeichnis bereit."""
from pathlib import Path
import runpy
Import('env')
root = Path(env.subst('$PROJECT_DIR'))
generator = runpy.run_path(str(root / 'tools/build_startsound.py'))
generator['prepare'](Path(env.subst('$PROJECT_DATA_DIR')))
