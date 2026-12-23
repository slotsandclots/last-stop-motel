import numpy as np,subprocess
b=np.frombuffer(open('/tmp/op/op.jsonl.pcm','rb').read(),'<i2').astype(float)
for f,t in(('better_in_the_ad',16.95),('fix_this_place_up',29.5)):
    r=subprocess.run(['ffmpeg','-v','error','-i',f'/tmp/op/voice/owner_deep_{f}.wav','-f','s16le','-ar','32000','-ac','1','-'],capture_output=True).stdout
    v=np.frombuffer(r,'<i2').astype(float); i=int(t*32000); b[i-3200:i+len(v)+3200]*=.6; b[i:i+len(v)]+=v
np.clip(b,-32700,32700).astype('<i2').tofile('/tmp/op/mix.pcm')
