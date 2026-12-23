import glob,sys
from PIL import Image
# zz.py dir out x0 y0 x1 y1 cols frames...
d,o,*r=sys.argv[1:]; x0,y0,x1,y1=map(float,r[:4]); c=int(r[4]); fs=list(map(int,r[5:])); W=[]
g=sorted(glob.glob(d+'/*.jpg')); by={int(p[-9:-4]):p for p in g}
for i in fs:
    im=Image.open(by[i]); w,h=im.size; im=im.crop((int(w*x0),int(h*y0),int(w*x1),int(h*y1))); s=1920//c; W.append(im.resize((s,im.height*s//im.width)))
a,b=W[0].size; S=Image.new('RGB',(a*c,b*-(-len(W)//c)))
for k,im in enumerate(W): S.paste(im,(k%c*a,k//c*b))
S.save(o)
