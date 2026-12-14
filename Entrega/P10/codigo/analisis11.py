import numpy as np, json, glob
import matplotlib; matplotlib.use('Agg')
import matplotlib.pyplot as plt
from matplotlib import font_manager as fm
from matplotlib.ticker import FuncFormatter
for f in glob.glob('/usr/share/texmf/fonts/opentype/public/lm/lmroman10-*.otf'): fm.fontManager.addfont(f)
plt.rcParams.update({'font.family':'Latin Modern Roman','mathtext.fontset':'cm','axes.unicode_minus':False,'font.size':9.5,
 'axes.labelsize':10,'axes.titlesize':10,'legend.fontsize':8.5,'xtick.labelsize':8.5,'ytick.labelsize':8.5,
 'axes.spines.top':False,'axes.spines.right':False,'axes.grid':True,'grid.alpha':.25,'grid.linewidth':.6,
 'pdf.fonttype':42,'savefig.bbox':'tight','savefig.pad_inches':.03})
com=FuncFormatter(lambda v,p:('%g'%round(v,6)).replace('.',',').replace('-','−'))
OUT='informe/fig/'
CM=['#0072B2','#D55E00','#009E73','#CC79A7']
n=4;m=4000.;k=5000.
K=np.zeros((n,n))
for i in range(n):
    if i>0:K[i,i-1]=-k
    K[i,i]=2*k if i<n-1 else k
    if i<n-1:K[i,i+1]=-k
Kr=K/m
# --- Jacobi (réplica del código C++) con traza de convergencia
def jacobi(A,tol=1e-12):
    B=A.copy();V=np.eye(len(A));off=[];nr=0
    while True:
        o=np.abs(np.triu(B,1));off.append(np.sqrt((np.triu(B,1)**2).sum()))
        i,j=np.unravel_index(o.argmax(),o.shape);mx=o[i,j]
        if mx<tol:break
        th=np.pi/4 if abs(B[i,i]-B[j,j])<1e-14*(abs(B[i,i])+abs(B[j,j])) else .5*np.arctan(2*B[i,j]/(B[i,i]-B[j,j]))
        R=np.eye(len(A));c,s=np.cos(th),np.sin(th);R[i,i]=c;R[j,j]=c;R[i,j]=-s;R[j,i]=s
        B=R.T@B@R;V=V@R;nr+=1
    return np.diag(B).copy(),V,nr,np.array(off)
L,V,nr,off=jacobi(Kr);o=np.argsort(L);L=L[o];V=V[:,o]
for j in range(n):
    if V[-1,j]<0:V[:,j]*=-1      # convenio de signo: techo positivo
Lex=(k/m)*2*(1-np.cos((2*np.arange(1,n+1)-1)*np.pi/(2*n+1)))
Vex=np.array([[np.sin(i*(2*j-1)*np.pi/(2*n+1)) for j in range(1,n+1)] for i in range(1,n+1)]);Vex/=np.linalg.norm(Vex,axis=0)
Ln,Vn=np.linalg.eigh(Kr)
w=np.sqrt(L);f=w/2/np.pi;T=1/f
print('rot',nr,'L',L,'dif exacto',abs(L-Lex).max(),'dif numpy',abs(L-Ln).max(),'dif vec',abs(abs(V)-abs(Vex)).max())
# --- Fig 1: modos normales
fig,axs=plt.subplots(1,4,figsize=(6.5,2.9),sharey=True)
fl=np.arange(0,n+1)
for j,ax in enumerate(axs):
    x=np.r_[0,V[:,j]]
    ax.plot(x,fl,'-',color=CM[j],lw=1.6);ax.plot(x[1:],fl[1:],'o',color=CM[j],ms=6)
    ax.plot(0,0,'ks',ms=5);ax.axvline(0,color='k',lw=.7)
    ax.set_title(f'Modo {j+1}\n$\\omega$ = {w[j]:.3f} rad/s'.replace('.',','),pad=3,color=CM[j],fontweight='bold',fontsize=9)
    ax.set_xlim(-.85,.85);ax.xaxis.set_major_formatter(com);ax.set_yticks(fl)
axs[0].set_ylabel('Planta (0 = suelo)');fig.supxlabel('Desplazamiento horizontal normalizado',fontsize=9.5)
fig.tight_layout(w_pad=.6);fig.savefig(OUT+'modos.pdf');plt.close()
# --- Fig 2: frecuencias Jacobi vs teoría vs numpy
fig,ax=plt.subplots(figsize=(3.3,2.5));xx=np.arange(1,n+1);wd=.36
ax.bar(xx-wd/2,w,wd,color=CM[0],label='Jacobi (C++)',zorder=3);ax.bar(xx+wd/2,np.sqrt(Lex),wd,fc='none',ec=CM[1],hatch='////',lw=1,label='Fórmula analítica',zorder=3)
for a,b in zip(xx,w):ax.text(a-wd/2,b+.04,f'{b:.3f}'.replace('.',','),ha='center',fontsize=7)
ax.set_xticks(xx);ax.set_xlabel('Modo');ax.set_ylabel(r'$\omega$ (rad/s)');ax.set_ylim(0,2.5);ax.yaxis.set_major_formatter(com);ax.legend(frameon=False,loc='upper left')
fig.tight_layout();fig.savefig(OUT+'frecuencias.pdf');plt.close()
# --- Fig 3: convergencia de Jacobi
fig,ax=plt.subplots(figsize=(3.3,2.5));ax.semilogy(np.arange(len(off)),np.maximum(off,1e-17),'o-',color=CM[0],ms=3.5,lw=.9)
ax.axhline(1e-12,color=CM[1],ls='--',lw=1);ax.text(.5,2e-12,'tolerancia $10^{-12}$',color=CM[1],fontsize=8)
ax.set_xlabel('Rotaciones realizadas');ax.set_ylabel(r'$\left(\sum_{i<j}b_{ij}^2\right)^{1/2}$')
fig.tight_layout();fig.savefig(OUT+'convergencia.pdf');plt.close()
# --- Fig 4: respuesta temporal a desplazamiento inicial (superposición de modos)
x0=np.array([.01,.02,.03,.04]);tt=np.linspace(0,60,1500)
c=V.T@x0;X=np.array([sum(c[j]*V[i,j]*np.cos(w[j]*t) for j in range(n)) for t in tt for i in range(n)]).reshape(len(tt),n)
from scipy.integrate import solve_ivp
sol=solve_ivp(lambda t,y:np.r_[y[n:],-Kr@y[:n]],[0,60],np.r_[x0,np.zeros(n)],t_eval=tt,rtol=1e-10,atol=1e-13)
print('dif modal vs RK',abs(X-sol.y[:n].T).max())
fig,ax=plt.subplots(figsize=(6.5,2.6))
for i in range(n):ax.plot(tt,100*X[:,i],color=CM[i],lw=1.1,label=f'Planta {i+1}')
ax.plot(tt,100*sol.y[:n].T[:,3],'k:',lw=1.1,label='Integración numérica (planta 4)')
ax.set_xlabel('Tiempo (s)');ax.set_ylabel('Desplazamiento (cm)');ax.legend(frameon=False,ncol=3,loc='upper center',bbox_to_anchor=(.5,1.25));ax.yaxis.set_major_formatter(com)
fig.tight_layout();fig.savefig(OUT+'respuesta.pdf');plt.close()
# --- Fig 5: energía por modos
fig,ax=plt.subplots(figsize=(3.3,2.5));E=.5*(c**2)*L;ax.bar(xx,100*E/E.sum(),color=CM,zorder=3)
for a,b in zip(xx,100*E/E.sum()):ax.text(a,b+1,f'{b:.1f}'.replace('.',',')+' %',ha='center',fontsize=7.5)
ax.set_xticks(xx);ax.set_xlabel('Modo');ax.set_ylabel('Fracción de energía (%)');ax.set_ylim(0,100)
fig.tight_layout();fig.savefig(OUT+'participacion.pdf');plt.close()
json.dump(dict(L=L.tolist(),w=w.tolist(),f=f.tolist(),T=T.tolist(),V=V.tolist(),nr=nr,c=c.tolist(),Efrac=(E/E.sum()).tolist()),open('res11.json','w'),indent=1)
print('c',c,'E%',100*E/E.sum())
