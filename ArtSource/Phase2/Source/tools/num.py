import bpy,sys,math,numpy as np
from mathutils.bvhtree import BVHTree
F=sys.argv[-1];N=F.split('/')[-3]
bpy.ops.wm.open_mainfile(filepath=F)
a=bpy.data.objects['Armature'];sc=bpy.context.scene;a.animation_data_create()
acts=[x.name for x in bpy.data.actions]
print('==',N,{x.name:int(x.frame_range[1]) for x in bpy.data.actions})
want=[c for c in ('A_Idle','A_Brisk','A_Talk','A_IdleStaff','A_Walk') if c in acts]
if 'A_Brisk' in acts and 'A_Walk' in want: want.remove('A_Walk')
def ang(u,v): return math.degrees(math.acos(max(-1,min(1,np.dot(u,v)/np.linalg.norm(u)/np.linalg.norm(v)))))
for c in want:
    A=bpy.data.actions[c];a.animation_data.action=A;a.animation_data.action_slot=A.slots[0]
    n=int(A.frame_range[1]);P={};bn=['pelvis','spine_03','head','hand_l','hand_r','lowerarm_l','lowerarm_r','upperarm_l','upperarm_r','foot_l','foot_r','ball_l','ball_r','calf_l','calf_r','thigh_l','thigh_r','middle_01_l','middle_01_r','thumb_01_l','index_01_r']
    Q={b.name:[] for b in a.pose.bones};T={b:[] for b in bn};TB=[] ;HD=[]
    for f in range(n+1):
        sc.frame_set(f)
        for b in a.pose.bones: Q[b.name].append(np.array(b.matrix.to_quaternion()))
        for b in bn:T[b].append(np.array(a.pose.bones[b].head))
        TB.append([np.array(a.pose.bones[b].tail) for b in('ball_l','ball_r')])
        HD.append(np.array(a.pose.bones['head'].tail))
    T={k:np.array(v) for k,v in T.items()};TB=np.array(TB);HD=np.array(HD)
    L={k:v[:n] for k,v in T.items()}
    # seam
    gap=max(np.linalg.norm(T[b][n]-T[b][0]) for b in bn)
    def circ(x): 
        v=(np.roll(x,-1,0)-x)*30; ac=(np.roll(v,-1,0)-v)*30; return np.linalg.norm(v,axis=1),np.linalg.norm(ac,axis=1)
    s='%s n=%d seamgap=%.1fmm'%(c,n,gap*1000)
    print(s)
    for b in ['pelvis','head','hand_l','hand_r','foot_l','foot_r']:
        v,ac=circ(L[b]);k=int(ac.argmax());med=np.median(ac)
        print('   %-7s vmax %.2f@%d vmed %.2f | acc max %.0f@%d p95 %.0f med %.1f seam %.0f | still<2cm/s %.0f%%'%(b,v.max(),v.argmax(),np.median(v),ac.max(),(k+1)%n,np.percentile(ac,95),med,max(ac[-2:]),100*(v<.02).mean()))
    # angular pops
    R=[]
    for b,q in Q.items():
        q=np.array(q[:n]);d=2*np.degrees(np.arccos(np.clip(np.abs((q*np.roll(q,-1,0)).sum(1)),0,1)));j=np.abs(np.roll(d,-1)-d);R.append((round(float(j.max()),1),b,int(j.argmax()+1)%n,round(float(d.max()),1)))
    R.sort(reverse=True);print('   angpop deg/f change:',R[:5])
    for s_ in 'lr':
        el=[ang(T['upperarm_'+s_][i]-T['lowerarm_'+s_][i],T['hand_'+s_][i]-T['lowerarm_'+s_][i]) for i in range(n)]
        kn=[ang(T['thigh_'+s_][i]-T['calf_'+s_][i],T['foot_'+s_][i]-T['calf_'+s_][i]) for i in range(n)]
        wr=[ang(T['hand_'+s_][i]-T['lowerarm_'+s_][i],T['middle_01_'+s_][i]-T['hand_'+s_][i]) for i in range(n)]
        ab=[ang(np.array([0,0,-1.]),T['lowerarm_'+s_][i]-T['upperarm_'+s_][i]) for i in range(n)]
        print('   %s elbow %.0f-%.0f knee %.0f-%.0f wristbend max %.0f@%d upperarm-from-down %.0f-%.0f handheight %.2f-%.2f'%(s_,min(el),max(el),min(kn),max(kn),max(wr),int(np.argmax(wr)),min(ab),max(ab),T['hand_'+s_][:,2].min(),T['hand_'+s_][:,2].max()))
    print('   head range xyz cm',np.round((np.ptp(HD,axis=0))*100,1),'pelvis',np.round(np.ptp(T['pelvis'],axis=0)*100,1))
    if c in('A_Brisk','A_Walk'):
        sp=2.3 if c=='A_Brisk' else 2.1
        for si,s_ in enumerate('lr'):
            z=T['ball_'+s_][:n,2];x=T['ball_'+s_][:n];v=(np.roll(x,-1,0)-x)*30
            st=np.where((z<z.min()+.015)&(np.roll(z,-1)<z.min()+.015))[0]
            an=T['foot_'+s_][:n];hz=an[:,2];va=(np.roll(an,-1,0)-an)*30
            print('   %s stance frames %s ballvx %s vy %s toez min %.3f; ankle xrange %.2f'%(s_,list(map(int,st)),np.round(v[st,0],2),np.round(v[st,1],2),z.min(),np.ptp(an[:,0])))
        print('   step width cm',round(float(np.mean(T['foot_l'][:,1]-T['foot_r'][:,1])*100),1),'min',round(float(np.min(T['foot_l'][:,1]-T['foot_r'][:,1])*100),1),'handl x range',round(float(np.ptp(T['hand_l'][:,0])),2),'handr',round(float(np.ptp(T['hand_r'][:,0])),2))
    else:
        for s_ in 'lr':
            x=T['foot_'+s_];print('   foot',s_,'drift cm',np.round(np.ptp(x,axis=0)*100,1))
