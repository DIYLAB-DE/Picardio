"""Bindet die lokal erzeugten Webressourcen in den Firmwarebuild ein."""
from pathlib import Path
import runpy
Import('env')
root = Path(env.subst('$PROJECT_DIR'))
generator = runpy.run_path(str(root / 'tools/build_web.py'))
destination = generator['generate'](root / '.pio/web')
env.Append(CPPPATH=[str(destination)])
