import sys; sys.path.insert(0,'/tmp/own')
from kit import *
A=sys.argv[1]; parts={'truck':['P_body','P_door'],'cargo':['P_wheel','P_cargo','P_cactus','P_toolbox','P_hammer','P_pack']}[A]; SIZE=2048
bpy.ops.wm.open_mainfile(filepath='/tmp/own/tk/truck_raw.blend')
import os
if A=='cargo': 
    import props; props.build()
H=dict(teal='3C8F8C',cream='EBDDBC',primer='8F8B84',chrome='C4CBCB',rubber='1B1C1E',steel='8D9092',rust='7A4430',wood='8A6242',seat='7C4632',dash='22252A',lens='FFF2C4',red='A8231C',grille='121417',plate='E9B45A',
 board='8A5634',mattress='DCD0B8',ladder='DB9A3C',can='B9BEBE',lidt='1D8283',lido='CD7342',rug='A93A26',rugend='A98046',terra='B0603D',cactus='587F52',soil='38281F',bed='555555',
 toolred='B4321F',canvas='9C7A45',strap='5E4226',brass='C99A45',grip='2A2A2C')
R=dict(teal=.42,cream=.45,primer=.8,chrome=.22,rubber=.88,steel=.4,rust=.85,wood=.75,seat=.55,dash=.6,lens=.15,red=.25,grille=.7,plate=.5,mattress=.9,ladder=.55,can=.35,rug=.95,rugend=.85,terra=.85,cactus=.6,soil=.95,toolred=.4,canvas=.9,strap=.65,brass=.35,grip=.7)
M=dict(chrome=1,steel=.8,can=.7,brass=.9)
# how much rust chips through at the edges, and how much road dust settles low down
RUST=dict(teal=1,cream=.8,primer=.5,chrome=.45,steel=.8,can=.4,toolred=.8,brass=.2)
lin=lambda h:[((int(h[i:i+2],16)/255+.055)/1.055)**2.4 if int(h[i:i+2],16)>10 else int(h[i:i+2],16)/255/12.92 for i in (0,2,4)]+[1]
objs=[bpy.data.objects[n] for n in parts]
for o in list(bpy.data.objects):
    if o not in objs: bpy.data.objects.remove(o)
used={s.material.name for o in objs for s in o.material_slots if s.material}
img={k:bpy.data.images.new(f'{A}_{k}',SIZE,SIZE,float_buffer=False) for k in ('BaseColor','ORM','Normal')}
for k in ('ORM','Normal'): img[k].colorspace_settings.name='Non-Color'
def build(m):
    n=m.name; m.use_nodes=True; T=m.node_tree; T.nodes.clear(); N=T.nodes.new; K=T.links.new
    out=N('ShaderNodeOutputMaterial'); em=N('ShaderNodeEmission'); co=N('ShaderNodeTexCoord').outputs['Object']
    sep=N('ShaderNodeSeparateXYZ'); K(co,sep.inputs[0])
    def noise(scale,detail=6,rough=.6,vec=None,dist=0):
        q=N('ShaderNodeTexNoise'); q.inputs['Scale'].default_value=scale; q.inputs['Detail'].default_value=detail; q.inputs['Roughness'].default_value=rough; q.inputs['Distortion'].default_value=dist; K(vec or co,q.inputs['Vector']); return q.outputs[0]
    def ramp(v,a,b,c=0,d=1):
        q=N('ShaderNodeMapRange'); q.interpolation_type='SMOOTHSTEP'; K(v,q.inputs[0]); 
        for i,x in enumerate((a,b,c,d)): q.inputs[i+1].default_value=x
        return q.outputs[0]
    def math_(op,a,b):
        q=N('ShaderNodeMath'); q.operation=op; q.use_clamp=False
        for i,x in enumerate((a,b)):
            if isinstance(x,(int,float)): q.inputs[i].default_value=x
            else: K(x,q.inputs[i])
        return q.outputs[0]
    def mix(f,a,b,mode='MIX'):
        q=N('ShaderNodeMix'); q.data_type='RGBA'; q.blend_type=mode
        if isinstance(f,(int,float)): q.inputs[0].default_value=f
        else: K(f,q.inputs[0])
        for s,x in ((6,a),(7,b)):
            if isinstance(x,(list,tuple)): q.inputs[s].default_value=x
            else: K(x,q.inputs[s])
        return q.outputs[2]
    def scaled(v):
        q=N('ShaderNodeMapping'); q.inputs['Scale'].default_value=v; K(co,q.inputs[0]); return q.outputs[0]
    ao=N('ShaderNodeAmbientOcclusion'); ao.samples=8; ao.inputs['Distance'].default_value=14
    ed=N('ShaderNodeAmbientOcclusion'); ed.samples=8; ed.inside=True; ed.inputs['Distance'].default_value=1.6
    base=lin(H[n]); big=noise(.035,3); fine=noise(.35,8,.7); col=mix(ramp(big,.35,.65),[c*.86 for c in base[:3]]+[1],[min(1,c*1.12) for c in base[:3]]+[1])
    rough=R.get(n,.6); r=math_('ADD',rough,math_('MULTIPLY',math_('SUBTRACT',fine,.5),.25)); metal=M.get(n,0); h=math_('MULTIPLY',fine,.05)
    z=sep.outputs[2]
    if n=='teal':   # cream roof over teal, sun-faded on top
        roof=ramp(z,180.6,181.0); col=mix(roof,col,lin('E9DBBB'))
        up=N('ShaderNodeNewGeometry'); s2=N('ShaderNodeSeparateXYZ'); K(up.outputs['Normal'],s2.inputs[0])
        fade=math_('MULTIPLY',ramp(s2.outputs[2],.3,1),ramp(noise(.05,5),.35,.7,.1,.55)); col=mix(fade,col,mix(.5,col,lin('B9D2C6')))
        r=math_('ADD',r,math_('MULTIPLY',fade,.25))
    if n in ('wood','board'):
        g=noise(1,6,.7,scaled((.02,.55,.55)),1.2); col=mix(ramp(g,.35,.65),lin('5E4330'),lin('A98362')); h=math_('MULTIPLY',g,.4)
    if n in ('mattress','rug','rugend','canvas'):
        w=N('ShaderNodeTexWave'); w.inputs['Scale'].default_value=1.2; w.inputs['Distortion'].default_value=.4; K(co,w.inputs[0]); h=math_('MULTIPLY',w.outputs[1],.12)
        if n=='mattress':
            st=N('ShaderNodeTexWave'); st.inputs['Scale'].default_value=.055; K(co,st.inputs[0]); col=mix(ramp(st.outputs[1],.86,.92,0,.75),col,lin('6E8FA6')); col=mix(ramp(noise(.03,4),.56,.7,0,.35),col,lin('A98B5A'))
        if n=='rug':
            st=N('ShaderNodeTexWave'); st.inputs['Scale'].default_value=.09; K(co,st.inputs[0]); col=mix(ramp(st.outputs[1],.7,.75),col,lin('E0B45C')); 
    if n=='seat':
        st=N('ShaderNodeTexWave'); st.bands_direction='Y'; st.inputs['Scale'].default_value=.05; K(co,st.inputs[0]); col=mix(ramp(st.outputs[1],.0,.06,.6,0),col,lin('3A2018')); h=math_('ADD',h,math_('MULTIPLY',ramp(st.outputs[1],0,.25),.8)); col=mix(ramp(noise(.12,6),.6,.66,0,.5),col,lin('B07A58'))
    if n=='cactus': col=mix(ramp(ao.outputs[1],.55,.95),lin('33552F'),lin('6F9560'))
    if n in RUST:
        k=RUST[n]
        edge=ramp(ed.outputs[1],.93,.72); chip=ramp(math_('ADD',noise(.16,9,.72),math_('MULTIPLY',edge,.16)),.655-.0*k,.69)
        low=ramp(z,75,42,0,.10) if A=='truck' else 0
        spots=ramp(math_('ADD',math_('ADD',noise(.055,10,.7,None,.6),low),math_('MULTIPLY',edge,.07)),.665,.70) 
        rs=math_('MULTIPLY',math_('MAXIMUM',chip,spots),k); rc=mix(ramp(noise(.5,6),.3,.7),lin('5A2E1E'),lin('A35A35'))
        halo=math_('MULTIPLY',ramp(math_('ADD',noise(.055,10,.7,None,.6),low),.61,.69),.45*k); col=mix(halo,col,lin('9C6A48'))
        col=mix(rs,col,rc); r=mix(rs,r,(.9,.9,.9,1)) if 0 else math_('ADD',math_('MULTIPLY',r,math_('SUBTRACT',1,rs)),math_('MULTIPLY',rs,.9)); metal=math_('MULTIPLY',math_('SUBTRACT',1,rs),metal); h=math_('SUBTRACT',h,math_('MULTIPLY',rs,.25))
    if A=='truck' or n in('rubber','chrome'):
        d=ramp(z,96,34,0,.62) if A=='truck' else .28
        dust=math_('MULTIPLY',d,ramp(noise(.07,8,.65),.3,.68)); 
        if n not in('lens',): col=mix(dust,col,lin('BE9468')); r=math_('ADD',r,math_('MULTIPLY',dust,.4)); metal=math_('MULTIPLY',metal,math_('SUBTRACT',1,dust))
    grime=ramp(ao.outputs[1],.25,.8,.35,1); gm=N('ShaderNodeCombineColor'); 
    for i in range(3): K(grime,gm.inputs[i])
    col=mix(.75,col,gm.outputs[0],'MULTIPLY')
    cc=N('ShaderNodeCombineColor'); K(ramp(ao.outputs[1],0,1),cc.inputs[0]); K(math_('MINIMUM',r,1),cc.inputs[1])
    if isinstance(metal,(int,float)): cc.inputs[2].default_value=metal
    else: K(metal,cc.inputs[2])
    bs=N('ShaderNodeBsdfDiffuse'); bp=N('ShaderNodeBump'); bp.inputs['Distance'].default_value=1; bp.inputs['Strength'].default_value=.6; K(h,bp.inputs['Height']); K(bp.outputs[0],bs.inputs['Normal'])
    t=N('ShaderNodeTexImage'); T.nodes.active=t
    return dict(T=T,out=out,em=em,col=col,orm=cc.outputs[0],bs=bs,t=t)
W={n:build(bpy.data.materials[n]) for n in used}
# unwrap everything together so the parts share one sheet
bpy.context.scene.render.engine='CYCLES'
for o in objs:
    for l in list(o.data.uv_layers): o.data.uv_layers.remove(l)
    o.data.uv_layers.new(name='UVMap')
select(objs); bpy.ops.object.mode_set(mode='EDIT'); bpy.ops.mesh.select_all(action='SELECT'); bpy.ops.uv.smart_project(angle_limit=math.radians(58),island_margin=.0015,area_weight=.3); bpy.ops.object.mode_set(mode='OBJECT')
sc=bpy.context.scene; sc.cycles.use_denoising=False; sc.render.bake.margin=6; sc.render.bake.use_clear=True
import time
# keep parts from shading each other: lay them apart is not needed for the truck; the cargo sheet is spread out
if A=='cargo':
    for i,o in enumerate(objs): o.location.x=i*2000
def go(k,typ,spp):
    t0=time.time(); sc.cycles.samples=spp
    for w in W.values():
        w['t'].image=img[k]; L=w['T'].links
        for l in list(w['out'].inputs[0].links): L.remove(l)
        if typ=='EMIT': L.new(w['col'] if k=='BaseColor' else w['orm'],w['em'].inputs[0]); L.new(w['em'].outputs[0],w['out'].inputs[0])
        else: L.new(w['bs'].outputs[0],w['out'].inputs[0])
    kw=dict(normal_g='NEG_Y') if typ=='NORMAL' else {}
    select(objs); bpy.ops.object.bake(type=typ,**kw)
    img[k].filepath_raw=f'/tmp/own/tk/{NAME}_{k if k!="Normal" else "Normal_DX"}.png'; img[k].file_format='PNG'; img[k].save(); print(k,round(time.time()-t0,1),flush=True)
NAME={'truck':'opening_truck','cargo':'opening_props'}[A]
go('BaseColor','EMIT',4); go('ORM','EMIT',4); go('Normal','NORMAL',2)
for o in objs:
    o.location=(0,0,0)
m=bpy.data.materials.new(NAME); m.use_nodes=True; T=m.node_tree; b=T.nodes['Principled BSDF']
def tx(k,nc):
    t=T.nodes.new('ShaderNodeTexImage'); t.image=bpy.data.images.load(f'/tmp/own/tk/{NAME}_{k}.png'); 
    if nc: t.image.colorspace_settings.name='Non-Color'
    return t.outputs[0]
T.links.new(tx('BaseColor',0),b.inputs['Base Color']); s=T.nodes.new('ShaderNodeSeparateColor'); T.links.new(tx('ORM',1),s.inputs[0]); T.links.new(s.outputs[1],b.inputs['Roughness']); T.links.new(s.outputs[2],b.inputs['Metallic'])
for o in objs:
    o.data.materials.clear(); o.data.materials.append(m)
    for p in o.data.polygons: p.material_index=0
bpy.ops.wm.save_as_mainfile(filepath=f'/tmp/own/tk/{NAME}.blend')
