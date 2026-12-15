import subprocess, numpy as np, os, sys
os.environ['NOCOMP']='1'
R=128
def ev(*a): return list(a)
S={}  # name -> (params dict, events list, dur)
def add(name,params,events,dur=2.0): S[name]=(params,events,dur)
on=lambda t,n,v=1.0:f"on {t} {n} {v}"; off=lambda t,n:f"off {t} {n}"
base=dict(vcfreso=0,chorus=0)
add('saw1_res', dict(vcfreso=60,chorus=0), [on(0,60),off(44160,60)])
add('saw2', dict(base,saw=2), [on(0,55),off(44160,55)])
add('saw3', dict(base,saw=3), [on(0,55),off(44160,55)])
add('saw4', dict(base,saw=4), [on(0,55),off(44160,55)])
add('saw5', dict(base,saw=5), [on(0,55),off(44160,55)])
add('pulse1', dict(base,saw=0,pulse=1), [on(0,60),off(44160,60)])
add('pulse2', dict(base,saw=0,pulse=2), [on(0,60),off(44160,60)])
add('pwm_static', dict(base,saw=0,pulse=3,pwpwm=80,pwmrate=0), [on(0,60),off(44160,60)])
add('pwm_lfo', dict(base,saw=0,pulse=3,pwpwm=80,pwmrate=40), [on(0,60),off(44160,60)])
add('sub', dict(base,saw=1,sublevl=2,sub=1), [on(0,60),off(44160,60)])
add('sub4', dict(base,saw=0,sublevl=3,sub=4), [on(0,60),off(44160,60)])
add('lfo_vib', dict(base,dcolfo=60,lforate=50,lfodely=0), [on(0,60),off(44160,60)])
add('lfo_delay', dict(base,dcolfo=60,lforate=50,lfodely=40,vcflfo=40), [on(0,60),off(88192,60)],3.0)
add('dco_env', dict(base,dcoenv=0,dcoenvd=50), [on(0,60),off(44160,60)])
add('dco_env_inv_vel', dict(base,dcoenv=3,dcoenvd=50), [on(0,60,0.6),off(44160,60)])
add('vcf_env_inv', dict(base,vcfenv=1,vcfenvd=90,vcffreq=60), [on(0,60),off(44160,60)])
add('vcf_env_dnorm', dict(base,vcfenv=2,vcfenvd=90,vcffreq=50), [on(0,60,0.5),off(44160,60)])
add('vcf_env_dyn', dict(base,vcfenv=3,vcfenvd=90,vcffreq=50), [on(0,60,0.5),off(44160,60)])
add('hpf0', dict(base,hpf=0), [on(0,48),off(44160,48)])
add('hpf2', dict(base,hpf=2), [on(0,48),off(44160,48)])
add('hpf3', dict(base,hpf=3), [on(0,48),off(44160,48)])
add('chorus', dict(vcfreso=0,chorus=1,crs=60), [on(0,60),off(44160,60)])
add('gate', dict(base,vcaenv=1), [on(0,60),off(44160,60)])
add('envd_vel', dict(base,vcaenv=2), [on(0,60,0.4),off(44160,60)])
add('gate_d_vel', dict(base,vcaenv=3), [on(0,60,0.4),off(44160,60)])
add('keyfollow_hi', dict(base,vcfkybd=15,vcffreq=50), [on(0,84),off(44160,84)])
add('keyfollow_lo', dict(base,vcfkybd=15,vcffreq=50), [on(0,36),off(44160,36)])
add('env_shape', dict(base,envl1=100,envl2=127,envt1=60,envt2=70,envt3=80,envl3=30,envt4=90), [on(0,60),off(88192,60)],4.0)
add('env_shape_down', dict(base,envl1=127,envl2=30,envt1=30,envt2=40,envt3=60,envl3=80,envt4=60), [on(0,60),off(88192,60)],4.0)
add('poly3', dict(base), [on(0,60),on(2048,64,0.8),on(4096,67,0.6),off(44160,60),off(44160,64),off(44160,67)])
add('steal7', dict(base,envt4=70,envt2=10), [on(i*1024,48+4*i) for i in range(8)]+[off(30720,48+4*i) for i in range(8)],3.0)
add('retrig_same', dict(base), [on(0,60),on(8192,60),off(30720,60)])
add('rng32', dict(base,dcorng=3), [on(0,36),off(44160,36)])
add('rng4', dict(base,dcorng=0), [on(0,72),off(44160,72)])
add('combo', dict(vcfreso=80,chorus=1,crs=40,saw=5,pulse=3,pwpwm=70,pwmrate=20,sublevl=1,sub=2,dcolfo=30,lforate=45,lfodely=30,vcflfo=30,vcfenv=2,vcfenvd=70,vcffreq=45,hpf=2,vcaenv=0), [on(0,52,0.9),on(4096,59,0.7),off(60032,52),off(60032,59)],3.0)
for k in range(2,8):
    add(f'stag{k}', dict(base,envt4=70,envt2=10), [on(i*1024,48+4*i) for i in range(k)]+[off(30720,48+4*i) for i in range(k)],1.0)
add('stag7b', dict(base,envt4=70,envt2=10), [on(i*1024,48+4*i) for i in range(6)]+[off(5632,48)]+[on(6144,72),off(30720,52),off(30720,56),off(30720,60),off(30720,64),off(30720,68),off(30720,72)],1.0)
add('stag6off', dict(base,envt4=70,envt2=10), [on(i*1024,48+4*i) for i in range(6)]+[off(5632,48)]+[off(30720,52),off(30720,56),off(30720,60),off(30720,64),off(30720,68)],1.0)
add('two_a', dict(base), [on(0,60),on(1024,64),off(30720,60),off(30720,64)],1.0)
add('two_b', dict(base,envt2=10), [on(0,60),on(1024,64),off(5632,60),off(30720,64)],1.0)
add('two_c', dict(base,envt2=10), [on(0,60),off(5632,60),on(7168,64),off(30720,64)],1.0)
add('two_d', dict(base,envt2=10), [on(0,60),on(1024,64),off(5632,64),off(30720,60)],1.0)
only=sys.argv[1:]
def run(name):
    params,events,dur=S[name]
    lines=[f"dur {dur}"]+[f"p {k} {v}" for k,v in params.items()]+events
    open(f'scn_{name}.txt','w').write('\n'.join(lines)+'\n')
    subprocess.run(['./EngineRender',f'scn_{name}.txt',f'o_{name}_c.f32'],check=True,stdout=subprocess.DEVNULL)
    subprocess.run(['node','tests/ref/render_ref.js',f'scn_{name}.txt',f'o_{name}_r.f32'],check=True,stdout=subprocess.DEVNULL,stderr=subprocess.DEVNULL)
    n=int(dur*44100)
    a=np.fromfile(f'o_{name}_c.f32',dtype=np.float32)[:n].astype(float); b=np.fromfile(f'o_{name}_r.f32',dtype=np.float32)[:n].astype(float)
    best=(-1,0)
    for d in range(0,1):
        m=min(len(a),len(b))-d
        c=np.dot(a[:m][4000:20000],b[d:d+m][4000:20000]); 
        if c>best[0]: best=(c,d)
    lag=best[1]; bb=b[lag:]; aa=a[:len(bb)]
    cr=np.corrcoef(aa,bb)[0,1] if aa.std()>1e-9 and bb.std()>1e-9 else float('nan')
    rr=np.sqrt(np.mean(aa**2))/(np.sqrt(np.mean(bb**2))+1e-12)
    pk=max(np.abs(bb).max(),1e-9); md=np.abs(aa-bb).max()/pk
    return lag,cr,rr,md,np.abs(aa).max(),np.abs(bb).max()
names=only or list(S)
print('%-16s %4s %9s %7s %9s %8s %8s'%('scenario','lag','corr','rms_c/r','maxdiff/pk','peak_c','peak_r'))
for nme in names:
    try:
        lag,cr,rr,md,pc,pr=run(nme)
        print('%-16s %4d %9.5f %7.4f %9.4f %8.4f %8.4f'%(nme,lag,cr,rr,md,pc,pr))
    except Exception as e: print(nme,'ERR',e)
