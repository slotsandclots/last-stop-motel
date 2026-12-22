"""Paints the toolbox's grey end plates the same red as its sides on the props' maps, so it is one red box from every side."""
import bpy,sys,numpy as np
from PIL import Image,ImageDraw,ImageFilter
bpy.ops.wm.open_mainfile(filepath='/tmp/own/tk/opening_props.blend'); o=bpy.data.objects['P_toolbox']; m=o.data; uv=m.uv_layers.active.data
D='/tmp/own/tk/opening_props_'; B=Image.open(D+'BaseColor.png').convert('RGB'); O=Image.open(D+'ORM.png').convert('RGB'); W,H=B.size
ends=Image.new('L',(W,H)); side=Image.new('L',(W,H)); de,ds=ImageDraw.Draw(ends),ImageDraw.Draw(side); n=[0,0]; k=max(abs(v.co.x) for v in m.vertices)/23.1
for p in m.polygons:
    pts=[(uv[i].uv.x*W,(1-uv[i].uv.y)*H) for i in p.loop_indices]; c=p.center
    if abs(p.normal.x)>.8 and abs(c.x)>21*k and p.area>20*k*k: de.polygon(pts,fill=255); n[0]+=1
    elif abs(p.normal.y)>.8 and abs(c.x)<19*k and -30*k<c.z<-15*k and p.area>150*k*k: ds.polygon(pts,fill=255); n[1]+=1
print('faces',n,'scale',k); assert min(n)>0
b,r=np.asarray(B,np.float32),np.asarray(O,np.float32); sm=np.asarray(side)>0; em=np.asarray(ends.filter(ImageFilter.MaxFilter(5)))>0
red=np.median(b[sm],0); orm=np.median(r[sm],0); g=b.mean(-1); mid=np.median(g[em]); lum=np.clip(g/mid,.75,1.2)[...,None]
b2,r2=b.copy(),r.copy(); b2[em]=np.clip(red*(lum[em]*.35+.65),0,255); r2[em]=np.stack([r[em][:,0],np.full(em.sum(),orm[1]),np.full(em.sum(),orm[2])],-1); print('red',red,'grey',np.median(b[em],0))
Image.fromarray(np.uint8(b2)).save(D+'BaseColor.png'); Image.fromarray(np.uint8(r2)).save(D+'ORM.png')
