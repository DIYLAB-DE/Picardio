"""Verwendet neutrale Dateipfade in Compilerdiagnosen und Firmwaremeldungen."""
Import('env')

for variable, replacement in (('PROJECT_PACKAGES_DIR', 'platformio'), ('PROJECT_DIR', 'Picardio')):
    source = env.subst('$' + variable).replace('\\', '/').rstrip('/')
    prefixes = (source, '/' + source) if source.startswith('/') else (source,)
    env.Append(CCFLAGS=[f'-ffile-prefix-map={prefix}/={replacement}/' for prefix in prefixes])
