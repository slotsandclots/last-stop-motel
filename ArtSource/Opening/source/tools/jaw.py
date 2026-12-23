import bpy,sys; exec(open('/tmp/own/see.py').read().split("i=0\nfor v")[0].replace("sys.argv[1]","'/tmp/own/tk/owner.blend'").replace("sys.argv[3]","'900x700'"))
sc.cycles.samples=24; arm=bpy.data.objects['Armature']
for k,(f,e) in enumerate(((round((29.64-10.4)*30),0),(round((30.93-10.4)*30),0),(round((32.0-10.4)*30),0))):
    sc.frame_set(f); b=arm.matrix_world@arm.pose.bones['head'].matrix; p=b.translation; q=(b.to_quaternion()@arm.data.bones['head'].matrix_local.to_quaternion().inverted())
    for j,(o,t,l) in enumerate(((V_:=Vector((.75,.30,.02)),Vector((.12,0,.03)),110),(Vector((.6,.12,.0)),Vector((.12,0,.03)),200))):
        c.location=p+q@o; tt=p+q@t; c.rotation_euler=(tt-c.location).to_track_quat('-Z','Y').to_euler(); c.data.lens=l; sc.render.filepath=f'/tmp/own/tk/j_{k*2+j:02d}.jpg'; bpy.ops.render.render(write_still=True)
