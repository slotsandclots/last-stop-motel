from find import *
def go(n):
    try:
        if not os.path.exists(path(n)) or os.path.getsize(path(n))>5e7: return
        m=load(n); P=m['P'][1:]; ix=m['ix']; h=P[:,ix['LeftUpLeg']]-P[:,ix['RightUpLeg']]; yaw=np.unwrap(np.arctan2(-h[:,0],h[:,1])); p=P[:,ix['Hips']]; st=np.percentile(p[:,2],80); o=[]
        for f in range(20,len(P)-48,4):
            if np.linalg.norm(p[f+6,:2]-p[f-6,:2])>.12: continue
            d=p[f+45,:2]-p[f,:2]; L=np.linalg.norm(d)
            if not .7<L<1.9: continue
            a=np.degrees((np.arctan2(d[1],d[0])-yaw[f]+np.pi)%(2*np.pi)-np.pi); y=np.degrees(yaw[f+45]-yaw[f])
            if 55<a<125 and 50<y<130: o.append((round(f/30,1),round(L,2),round(a),round(y),'rise %.2f'%(st-p[max(0,f-22):f,2].min())))
            if -125<a<-55 and -130<y<-50: o.append((round(f/30,1),round(L,2),round(a),round(y),'rise %.2f'%(st-p[max(0,f-22):f,2].min()),'MIR'))
        return n,T.get(n,''),o
    except Exception as e: return n,str(e),[]
if __name__=='__main__':
    N=[n for n in T if int(n.split('_')[0]) in S|{16,35,36,37,54,75,76,82,83,111,113}-{29,30,31,32,33,34,26}]
    with Pool(4) as p:
        for r in p.imap(go,N,4):
            if r and r[2]: print(r[0],r[1][:36],r[2][:7])
