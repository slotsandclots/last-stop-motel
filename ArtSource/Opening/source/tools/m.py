import sys; from sheet import *
def split(n,parts): 
    F=load(n)['F']/30; return [(n,F*i/parts,F*(i+1)/parts) for i in range(parts)]
out=sys.argv[1]; L=[]
for a in sys.argv[2:]:
    n,k=(a.split(':')+['1'])[:2]
    if '-' in k: x,y=map(float,k.split('-')); L.append((n,x,y,12))
    else: L+=[(*s,12) for s in split(n,int(k))]
many(L,12,out)
