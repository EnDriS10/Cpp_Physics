import numpy as np, json, glob
import matplotlib; matplotlib.use('Agg')
import matplotlib.pyplot as plt
from matplotlib import font_manager as fm
for f in glob.glob('/usr/share/texmf/fonts/opentype/public/lm/lmroman10-*.otf'): fm.fontManager.addfont(f)
plt.rcParams.update({'font.family':'Latin Modern Roman','mathtext.fontset':'cm','axes.unicode_minus':False,'font.size':9.5,
 'axes.labelsize':10,'axes.titlesize':10,'legend.fontsize':8.5,'xtick.labelsize':8.5,'ytick.labelsize':8.5,
 'axes.spines.top':False,'axes.spines.right':False,'axes.grid':True,'grid.alpha':.25,'grid.linewidth':.6,
 'pdf.fonttype':42,'savefig.bbox':'tight','savefig.pad_inches':.03})
COL={'Al':'#0072B2','O':'#D55E00','C':'#009E73'}
S={'Al':0.193,'O':0.711,'C':0.296}
NAME={'Al':r'Al 2p','O':r'O 1s','C':r'C 1s'}
FILE={'Al':'Al2p.dat','O':'O1s.dat','C':'C1s.dat'}
D={k:np.loadtxt(FILE[k]) for k in S}
def trap(x,y):
    h=(x[-1]-x[0])/(len(x)-1);return h*(0.5*(y[0]+y[-1])+y[1:-1].sum())
def simp(x,y):
    m=len(x)-1;h=(x[-1]-x[0])/m;ms=m-m%2
    r=h/3*(y[0]+y[ms]+sum((2 if i%2==0 else 4)*y[i] for i in range(1,ms)))
    if m%2: r+=(x[m]-x[m-1])*(y[m-1]+y[m])/2
    return r
def conc(I):
    kk={k:I[k]/S[k] for k in I};kt=sum(kk.values());return {k:kk[k]/kt for k in kk}
R={'N':{},'h':{},'xmin':{},'xmax':{},'xpk':{},'ypk':{},'T':{},'S':{}}
for k,d in D.items():
    x,y=d[:,0],d[:,1];R['N'][k]=len(x);R['h'][k]=float(np.mean(np.diff(x)));R['xmin'][k]=x[0];R['xmax'][k]=x[-1]
    R['xpk'][k]=x[y.argmax()];R['ypk'][k]=y.max();R['T'][k]=trap(x,y);R['S'][k]=simp(x,y)
CT,CS=conc(R['T']),conc(R['S'])
# ---- ruido: mediana de |segundas diferencias|
sig={}
for k,d in D.items():
    y=d[:,1];d2=y[2:]-2*y[1:-1]+y[:-2];sig[k]=float(np.median(np.abs(d2))/0.6745/np.sqrt(6))
print('sigma',sig)
# ---- MC
rng=np.random.default_rng(12);res=[]
for _ in range(20000):
    I={k:simp(D[k][:,0],D[k][:,1]+rng.normal(0,sig[k],len(D[k]))) for k in D};c=conc(I);res.append([c['Al'],c['O'],c['C'],c['O']/c['Al']])
res=np.array(res);mc_mean,mc_std=res.mean(0),res.std(0)
resT=[]
for _ in range(20000):
    I={k:trap(D[k][:,0],D[k][:,1]+rng.normal(0,sig[k],len(D[k]))) for k in D};c=conc(I);resT.append([c['Al'],c['O'],c['C'],c['O']/c['Al']])
mcT_std=np.array(resT).std(0)
sigI_T={k:R['h'][k]*sig[k]*np.sqrt(R['N'][k]-1) for k in D}  # aprox
def sigI_S(k):
    m=R['N'][k]-1;w2=2*(1/3)**2+(m/2)*(4/3)**2+(m/2-1)*(2/3)**2;return R['h'][k]*sig[k]*np.sqrt(w2)
def sigD(k):
    m=R['N'][k]-1;return R['h'][k]*sig[k]*np.sqrt(1/18+(m-1)/9)
# ---- sensibilidad a fondo
def conc_with(Ibase): return conc(Ibase)
sens=[]
base=dict(R['S']);c=conc(base);sens.append(('Caso base (sin fondo)',c))
for b in (25,50,100):
    I={k:R['S'][k]-b*(R['xmax'][k]-R['xmin'][k]) for k in D};sens.append((f'Fondo constante de {b} u.a. en los tres espectros',conc(I)))
I={}
for k,d in D.items():
    x,y=d[:,0],d[:,1];yl,yr=y[:3].mean(),y[-3:].mean();xl,xr=x[:3].mean(),x[-3:].mean();bl=yl+(yr-yl)*(x-xl)/(xr-xl);I[k]=simp(x,y-bl)
sens.append(('Fondo lineal entre extremos (media de 3 puntos)',conc(I)))
# ---- C1s > 286.5
x,y=D['C'][:,0],D['C'][:,1];msk=x>=286.5;Chi=trap(x[msk],y[msk])/R['T']['C']
# ---- estequiometria
xS=CS['O']/CS['Al'];xT=CT['O']/CT['Al']
sinC={'Al':CS['Al']/(CS['Al']+CS['O']),'O':CS['O']/(CS['Al']+CS['O'])}
Oexc=CS['O']-1.5*CS['Al'];
out=dict(R=R,CT=CT,CS=CS,sig=sig,mc_mean=mc_mean.tolist(),mc_std=mc_std.tolist(),mcT_std=mcT_std.tolist(),xS=xS,xT=xT,sinC=sinC,Chi=Chi,Oexc=Oexc,Oexc_perC=Oexc/CS['C'],
 sigI_T=sigI_T,sigI_S={k:sigI_S(k) for k in D},sigD={k:sigD(k) for k in D},sens=[(a,b,b['O']/b['Al']) for a,b in sens])
json.dump(out,open('resultados.json','w'),indent=1,default=float)
print(json.dumps(out,indent=1,default=float)[:3500])
np.save('mc_ratio.npy',res[:,3])
