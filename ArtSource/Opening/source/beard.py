"""Softens the owner's beard on the skin's colour map: a feathered, stranded edge, a little brown in it, and none on the neck.
beard.py in.png out.png"""
import sys,numpy as np
from PIL import Image,ImageFilter
im=Image.open(sys.argv[1]).convert('RGB'); K=im.width/1000
rng=np.random.default_rng(4)
def blur(a,r): return np.asarray(Image.fromarray(np.uint8(np.clip(a,0,1)*255)).filter(ImageFilter.GaussianBlur(r)),np.float32)/255
def strands(shape,length):
    # fine hairs running down the face, which is along x on this map
    n=rng.random(shape,np.float32); c=np.cumsum(np.pad(n,((0,0),(length,0)),'wrap'),1,dtype=np.float64); n=((c[:,length:]-c[:,:-length])/length).astype(np.float32); return (n-n.mean())/n.std()
def fill(a,mask,r):
    # skin from round about, spread in under the mask
    keep=1-mask; w=blur(keep,r)+1e-3; return np.stack([blur(a[...,c]*keep,r)/w for c in range(3)],-1)
# the face
x0,y0,x1,y1=[int(v*K) for v in(845,340,1000,690)]; box=(x0,y0,x1,y1); a=np.asarray(im.crop(box),np.float32)/255; lum=a.mean(-1)
xs0=(np.arange(x0,x1)/K-862)[None,:]
dark=(lum<.45).astype(np.float32); core=(blur(dark,3*K)>.55).astype(np.float32); near=(blur(core,7*K)>.02)&(xs0>0); wide=np.maximum(np.maximum((blur(core,2*K)>.02),dark),near*(lum<.80))
skin=fill(a,np.float32(blur(wide.astype(np.float32),1.5*K)>.05),16*K); skin=np.where(wide[...,None]>0,skin*.97,a)
s=strands(lum.shape,int(9*K)); d=blur(core,6.5*K); xs=(np.arange(x0,x1)/K)[None,:]
throat=1-np.clip((xs-948)/30,0,1)            # thins out under the jaw instead of ending in a line
m=np.clip((d*throat-.50+.10*s)/.55+.5,0,1); m=m*m*(3-2*m); shadow=np.clip(blur(core,11*K)*1.1,0,1)*throat*.30
tone=np.clip(.205+.045*s,.09,.40)[...,None]*np.array([1.12,.98,.86],np.float32)
out=skin*(1-shadow[...,None]*np.array([.75,.9,1.],np.float32)); out=out*(1-m[...,None])+tone*m[...,None]
# lips stay
lx0,ly0,lx1,ly1=[int(v*K) for v in(893,497,923,537)]; lm=np.zeros(lum.shape,np.float32); lm[ly0-y0:ly1-y0,lx0-x0:lx1-x0]=1; lm=blur(lm*(lum>.42),.8*K)[...,None]; out=out*(1-lm)+a*lm
im.paste(Image.fromarray(np.uint8(np.clip(out,0,1)*255)),box)
# the strip of it on the front of the neck
box=tuple(int(v*K) for v in(325,22,435,80)); a=np.asarray(im.crop(box),np.float32)/255; mk=np.float32(blur(np.float32(a.mean(-1)<.72),2*K)>.04); f=fill(a,mk,9*K); w=blur(mk,1.5*K)[...,None]
im.paste(Image.fromarray(np.uint8(np.clip(a*(1-w)+f*w,0,1)*255)),box); im.save(sys.argv[2])
