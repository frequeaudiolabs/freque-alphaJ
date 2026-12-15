import sys, numpy as np
a=np.fromfile(sys.argv[1],dtype=np.float32); b=np.fromfile(sys.argv[2],dtype=np.float32)
n=min(len(a),len(b))//2; sr=float(sys.argv[3]) if len(sys.argv)>3 else 44100
A=a[:n].astype(np.float64); B=b[:n].astype(np.float64)
# 本物側(Node)はAudioWorkletで少し遅れるので、遅れを見つけてそろえる
x=A[3000:15000]; best=max(((float(np.dot(x,B[3000+d:15000+d])),d) for d in range(0,300)))
lag=best[1]; print('lag(ref早い=負)',lag)
B=np.roll(B,-lag) if lag!=0 else B
print('samples',n)
def rms(x): return float(np.sqrt(np.mean(x.astype(np.float64)**2)))
seg=int(sr*0.25)
print('seg   t(s)  rms_cpp  rms_ref  ratio  maxdiff   corr')
for i in range(0,n-seg+1,seg):
    x=A[i:i+seg].astype(np.float64); y=B[i:i+seg].astype(np.float64)
    c=np.corrcoef(x,y)[0,1] if x.std()>1e-9 and y.std()>1e-9 else float('nan')
    print('%5d %5.2f %8.5f %8.5f %6.3f %8.5f %7.4f'%(i//seg,i/sr,rms(x),rms(y),rms(x)/(rms(y)+1e-12),np.max(np.abs(x-y)),c))
print('peak cpp %.4f ref %.4f'%(np.max(np.abs(A)),np.max(np.abs(B))))
