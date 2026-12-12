"""Create the editable Windows-style SVG templates. Green/blue are palette slots."""
from pathlib import Path
import json

folder=Path(__file__).parent/'themes/windows'
frames={'32512':[['arrow.svg',3,2,0]]}
arrow=(folder/'arrow.svg').read_text().split('>',1)[1].split('</svg>')[0]
def path(d):
    return f'<path d="{d}" fill="#00FF00" stroke="#0000FF" stroke-width="1.4" stroke-linejoin="round"/>'
def put(role,name,body,x=16,y=16,delay=0):
    svg=f'<svg xmlns="http://www.w3.org/2000/svg" width="32" height="32" viewBox="0 0 32 32">{body}</svg>'
    (folder/(name+'.svg')).write_text(svg)
    frames.setdefault(str(role),[]).append([name+'.svg',x,y,delay])

put(32513,'text',path('M10 3h4l2 2 2-2h4v2h-3l-2 2v18l2 2h3v2h-4l-2-2-2 2h-4v-2h3l2-2V7l-2-2h-3z'))
put(32515,'cross',path('M15 2h2v12h13v3H17v13h-2V17H2v-3h13z'))
double=path('M2 16l7-6v4h14v-4l7 6-7 6v-4H9v4z')
for role,angle,name in [(32644,0,'horizontal'),(32645,90,'vertical'),(32642,45,'diagonal-down'),(32643,-45,'diagonal-up')]:
    put(role,name,f'<g transform="rotate({angle} 16 16)">{double}</g>')
put(32646,'move',path('M16 1l5 6h-3v7h7v-3l6 5-6 5v-3h-7v7h3l-5 6-5-6h3v-7H7v3l-6-5 6-5v3h7V7h-3z'))
put(32516,'up',path('M16 2L4 15h8v15h8V15h8z'),16,2)
put(32649,'hand',path('M11 18V5c0-3 4-3 4 0v8-3c0-3 4-3 4 0v3-2c0-2 4-2 4 0v3-1c1-2 4-1 4 1v7c0 3-3 6-3 9H12c-1-5-7-9-8-13-1-3 2-4 4-2z'),12,4)
put(32648,'unavailable','<circle cx="16" cy="16" r="11" fill="none" stroke="#0000FF" stroke-width="5"/><circle cx="16" cy="16" r="11" fill="none" stroke="#00FF00" stroke-width="3"/>'+path('M7 9l2-2 16 16-2 2z'))
put(32631,'pen',path('M4 28l2-8L23 3l6 6-17 17z'),4,28)
put(32651,'help',f'<g transform="scale(.77)">{arrow}</g>'+path('M21 8c0-7 11-7 11 0 0 4-5 5-5 9h-3c0-6 5-7 5-9 0-3-5-3-5 0z M24 20h3v3h-3z'),2,2)
for i in range(12):
    ring=f'<circle cx="16" cy="16" r="10" fill="none" stroke="#7897a8" stroke-opacity=".45" stroke-width="3.8"/><path d="M16 6a10 10 0 0 1 10 10" fill="none" stroke="#168bce" stroke-width="3.8" stroke-linecap="round" transform="rotate({i*30} 16 16)"/>'
    put(32514,f'wait-{i}',ring,16,16,50)
    put(32650,f'busy-{i}',f'<g transform="scale(.82)">{arrow}</g><g transform="translate(15 9) scale(.50)">{ring}</g>',2.5,1.6,50)
(folder/'frames.json').write_text(json.dumps(frames,indent=1))
