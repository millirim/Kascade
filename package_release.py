"""Make the release archives from a verified x64 Release build."""
from pathlib import Path
from zipfile import ZipFile, ZIP_DEFLATED
import json
import subprocess
import sys

root = Path(__file__).resolve().parent
output = Path(sys.argv[1]).resolve()
output.mkdir(exist_ok=True,parents=True)
build = Path(sys.argv[2]).resolve() if len(sys.argv)>2 else root/'build/Release'
stage = root/'release-templates'
stage.mkdir(exist_ok=True)
presets = [('KDE-Breeze',None,None),('KDE-Breeze-Light','breeze-light',None),
           ('GNOME-Adwaita','adwaita',None),('macOS-Dark','macos',('#000000','#FFFFFF')),
           ('macOS-Light','macos',('#FFFFFF','#000000')),('Windows-White','windows',('#FFFFFF','#000000')),
           ('Windows-Black','windows',('#000000','#FFFFFF')),('Windows-Color','windows',('#2DB9F4','#000000'))]
with ZipFile(output/'Kascade-Windows-x64.zip','w',ZIP_DEFLATED) as z:
    z.write(build/'Kascade.exe','Kascade.exe')
    for file in [build/'qt.conf',*build.glob('*.dll'),*build.glob('platforms/*.dll'),
                 *build.glob('tls/*.dll'),*build.glob('styles/*.dll'),*build.glob('imageformats/*.dll'),build/'translations/qtbase_ru.qm']:
        z.write(file,file.relative_to(build))
    for name in ['Qt-LGPL.txt','Qt-GPL.txt']:
        z.write(root/name,'licenses/'+name)
    z.write(root/'README.txt','README.txt')
    z.write(root/'LICENSE','LICENSE')
    z.write(root/'themes/ATTRIBUTION.txt','ATTRIBUTION.txt')
    for license in (root/'themes/licenses').iterdir(): z.write(license,'licenses/'+license.name)
    for f in ['art/COPYING','art/AUTHORS','art/COPYING-ICONS','lunasvg/LICENSE','lunasvg/plutovg/LICENSE']:
        z.write(root/f,'licenses/'+f.replace('/','-'))
    for label,family,palette in presets:
        if family:
            base=root/'themes'/family
            filename,x,y,_=json.loads((base/'frames.json').read_text())['32512'][0]
            src=base/filename
        else:
            base=root/'art/default'
            info=json.loads((base/'metadata.json').read_text())[0]
            src=base/info['filename']; x=info['hotspot_x']; y=info['hotspot_y']
        svg=src.read_text(encoding='utf8')
        if palette: svg=svg.replace('#00FF00','@fill@@').replace('#0000FF',palette[1]).replace('@fill@@',palette[0])
        pair=stage/label
        pair.mkdir(exist_ok=True)
        (pair/'arrow.svg').write_text(svg,encoding='utf8')
        subprocess.run([build/'shape_tool.exe','cur',pair/'arrow.svg',pair/'base.cur',str(x),str(y)],check=True)
        for name in ['base.cur','arrow.svg']: z.write(pair/name,f'Templates/{label}/{name}')

files='LICENSE README.md README.ru.md README.txt CMakeLists.txt main.cpp animation.hpp timing.hpp gesture.hpp artwork.hpp preferences.hpp settings.hpp icons.hpp base_cursor.hpp app.rc app-icon.svg tray.svg shape_tool.cpp embed.py check_motion.cpp package_release.py windows_art.py deploy.py Qt-LGPL.txt Qt-GPL.txt .github/workflows/windows.yml .gitignore .gitattributes'.split()
files.extend(['styles.hpp','kde_gesture.hpp','updater.hpp','update_test.cpp','setup.iss', 'build_setup.ps1', 'test_setup.ps1'])
with ZipFile(output/'Kascade-source.zip','w',ZIP_DEFLATED) as z:
    for f in files: z.write(root/f,f)
    for folder in ['art','themes','lunasvg','docs']:
        for p in (root/folder).rglob('*'):
            rel=p.relative_to(root)
            if p.is_file() and not any(part.startswith('.') for part in rel.parts): z.write(p,rel)
for name in ['Kascade-Windows-x64.zip','Kascade-source.zip']:
    with ZipFile(output/name) as z:
        if z.testzip() is not None:
            raise ValueError(f'Corrupt archive: {name}')
        if name.endswith('x64.zip'):
            required = {'Qt6Network.dll','tls/qschannelbackend.dll','Kascade.exe', 'msvcp140.dll', 'vcruntime140.dll', 'Qt6Core.dll',
                        'Qt6Gui.dll', 'Qt6Widgets.dll', 'platforms/qwindows.dll',
                        'styles/qmodernwindowsstyle.dll', 'translations/qtbase_ru.qm'}
            if missing := required.difference(z.namelist()):
                raise ValueError(f'Missing runtime files: {missing}')
