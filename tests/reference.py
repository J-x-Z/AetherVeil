"""Independent dense-state reference for the AetherLang program. numpy is used only by this test."""
import ctypes as c, numpy as np, sys, pathlib, time
m=c.CDLL(sys.argv[1]); f=m.loom_field
f.argtypes=[c.c_double,c.c_void_p]; f.restype=c.c_int
def run(t):
    v=np.empty(80,dtype=np.float32)
    assert f(t,v.ctypes.data)==0
    assert np.all(np.isfinite(v)) and np.min(v[32:64])>=0 and abs(np.sum(v[32:64])-1)<1e-6
    return v
ids=np.arange(256)
bits=(ids[:,None]>>np.arange(8))&1
def reference(t):
    th=t*2*np.pi/120
    j=np.arange(8)
    tilt=1.51+.68*np.sin(2.37*j+th*(2+j))+.12*np.cos(3*th-j)
    az=np.array([1,2,3,5,7,11,17,23])*th+1.712*j-.49
    link=.55+.18*np.cos(th*3+1.57*j)
    # Direct product multiplied by CP phases. No shared gate implementation.
    amp=np.prod(np.where(bits!=0,np.sin(tilt/2),np.cos(tilt/2)),axis=1)*np.exp(1j*(bits@az+(bits*np.roll(bits,-1,axis=1))@link))
    cross=np.array([np.vdot(amp[bits[:,i]==0],amp[bits[:,i]==1])*2 for i in j])
    z=(1-2*bits).T@(abs(amp)**2)
    p=abs(np.fft.ifft(amp,norm='ortho'))**2
    return np.r_[(cross/abs(cross)).view('float64'),np.column_stack((z,abs(cross))).ravel(),p.reshape(32,8).sum(1),(np.fft.fft(z)/8).view('float64')]
for bad in (-1,120.1,np.nan,np.inf):
    assert f(bad, np.empty(80,dtype=np.float32).ctypes.data)!=0
assert f(0,None)!=0
times=np.r_[np.arange(361)/3,[.001,12.3456,119.9999]]
outs=np.stack([run(t) for t in times])
diff=np.max(np.abs(outs-np.array([reference(t) for t in times])),axis=0)
print('max |native-ref| Bloch, QFT, DFT',diff[:32].max(),diff[32:64].max(),diff[64:].max())
assert diff.max()<2e-6 and np.max(abs(run(0)-run(120)))<1e-6
print('band p quantiles',np.quantile(outs[:,32:64],[.05,.5,.8,.99,1]))
np.column_stack((times,outs)).astype('<f8').tofile(sys.argv[2])
t0=time.perf_counter()
for t in np.arange(1200)/10:run(t)
print('us/sample incl. checks',round((time.perf_counter()-t0)*1e6/1200,1))
seal=m.loom_seal
seal.argtypes=f.argtypes
seal.restype=f.restype
for t in np.linspace(0,80,81):
    a=np.empty(80,dtype=np.float32); b=np.empty_like(a)
    assert seal(t,a.ctypes.data)==0 and seal(t+40,b.ctypes.data)==0
    th=(t%40)*np.pi/20-.49
    assert abs(a[0]+1j*a[1]-np.exp(1j*th))<2e-6
    assert np.max(abs(a[2:]-reference((t%40)*3)[2:]))<2e-6
    assert np.array_equal(a,b)
print("PASS Proteus 40 s cycle and QFT spectrum")
