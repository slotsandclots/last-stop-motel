"""sheet.py name [n] [a b]: stick figures, each from the front-left of the body's own heading, left limbs blue, right red."""
import sys,numpy as np; from PIL import Image,ImageDraw; from mocap import load
def draw(n,cnt=24,a=None,b=None,cell=(150,200),out=None):
    m=load(n); P=m['P'][1:]; ix=m['ix']; F=len(P); a=int((a or 0)*30); b=min(F-1,int(b*30) if b else F-1); fs=np.linspace(a,b,cnt).astype(int); cols=12; W,H=cell; rows=-(-cnt//cols); im=Image.new('RGB',(W*cols,H*rows+14),'white'); d=ImageDraw.Draw(im); d.text((3,1),f'{n} {F/30:.1f}s',fill='black')
    fl=np.percentile(P[:,:,2],1)
    for i,f in enumerate(fs):
        p=P[f]; h=p[ix['LeftUpLeg']]-p[ix['RightUpLeg']]; yaw=np.arctan2(-h[0],h[1]); fw=np.array([np.cos(yaw),np.sin(yaw)]); lf=np.array([-fw[1],fw[0]]); v=np.radians(35); cx=lf*np.cos(v)-fw*np.sin(v)   # camera to the front, slightly to the side
        c=p[ix['Hips']]; X=W*(i%cols)+W/2; Y=14+H*(i//cols)+H-14; k=(H-24)/2.15
        pt=lambda q:(X+((q[:2]-c[:2])@cx)*k, Y-(q[2]-fl)*k)
        d.line((X-60,Y,X+60,Y),fill='#ccc')
        for j,pj in enumerate(m['par']):
            if pj<0: continue
            nm=m['names'][j]; 
            if 'Thumb' in nm or 'Finger' in nm or 'Index' in nm: continue
            d.line(pt(p[pj])+pt(p[j]),fill='#2060ff' if 'Left' in nm else '#e02020' if 'Right' in nm else 'black',width=3)
        q=pt(p[ix['Head']]); d.ellipse((q[0]-8,q[1]-16,q[0]+8,q[1]),outline='black'); d.text((X-20,Y+1),f'{f/30:.1f}',fill='gray')
    return im
def many(names,cnt=12,out='s.jpg'):
    ims=[draw(n,cnt) if isinstance(n,str) else draw(n[0],n[3] if len(n)>3 else cnt,n[1],n[2]) for n in names]; o=Image.new('RGB',(ims[0].width,sum(i.height for i in ims)),'white'); y=0
    for i in ims: o.paste(i,(0,y)); y+=i.height
    o.save(out,quality=80)
if __name__=='__main__': many(sys.argv[2:],12,sys.argv[1])
