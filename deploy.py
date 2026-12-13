from pathlib import Path
import shutil
import sys
qt=Path(sys.argv[1])
out=Path(sys.argv[2])
crt=Path(sys.argv[3])
out.mkdir(exist_ok=True,parents=True)
for module in ['Core','Gui','Widgets','Network']:
    shutil.copy2(qt/'bin'/f'Qt6{module}.dll',out)
for rel in ['platforms/qwindows.dll','styles/qmodernwindowsstyle.dll','imageformats/qico.dll','tls/qschannelbackend.dll']:
    (out/rel).parent.mkdir(exist_ok=True)
    shutil.copy2(qt/'plugins'/rel,out/rel)
(out/'translations').mkdir(exist_ok=True)
shutil.copy2(qt/'translations/qtbase_ru.qm',out/'translations')
for lib in crt.glob('*.dll'):
    shutil.copy2(lib,out)
(out/'qt.conf').write_text('[Paths]\nPrefix=.\nPlugins=.\nTranslations=translations\n')
