import numpy as np, json
exec(open('analisis.py').read().split('# ---- ruido')[0].replace("print(","(lambda *a:None)("))
from matplotlib.ticker import FuncFormatter
from matplotlib.patches import Polygon
J=json.load(open('resultados.json'));sig=J['sig']
com=FuncFormatter(lambda v,p:('%g'%round(v,6)).replace('.',',').replace('-','−'))
def fmt(ax,x=True,y=True):
    if x: ax.xaxis.set_major_formatter(com)
    if y: ax.yaxis.set_major_formatter(com)
def c(v,n=2): return (f'{v:.{n}f}').replace('.',',').replace('-','−')
OUT='informe/fig/'
# ---------- Fig 1: espectros
fig,axs=plt.subplots(1,3,figsize=(6.5,2.35))
for ax,k in zip(axs,['O','Al','C']):
    x,y=D[k][:,0],D[k][:,1]
    ax.fill_between(x,0,y,color=COL[k],alpha=.18,lw=0)
    ax.plot(x,y,'-',color=COL[k],lw=.8,alpha=.9);ax.plot(x,y,'o',ms=2.2,color=COL[k],mec='none')
    ax.axhline(0,color='k',lw=.6)
    ax.invert_xaxis();ax.set_title(NAME[k],color=COL[k],fontweight='bold',pad=3)
    ax.set_xlabel('Energía de enlace (eV)');fmt(ax,x=False)
    ax.annotate(f"máx. en\n{c(x[y.argmax()])} eV",xy=(x[y.argmax()],y.max()),xytext=(0.97,0.97),textcoords='axes fraction',ha='right',va='top',fontsize=7.5,
                arrowprops=dict(arrowstyle='-',lw=.5,color='.35'),bbox=dict(boxstyle='round,pad=.2',fc='w',ec='.7',lw=.5))
    ax.set_ylim(min(-0.04*y.max(),y.min()*1.2),y.max()*1.12)
    ax.yaxis.set_major_formatter(FuncFormatter(lambda v,p:('%d'%v).replace('-','−')))
axs[0].set_ylabel('Intensidad (u. a.)')
fig.tight_layout(w_pad=1.0);fig.savefig(OUT+'espectros.pdf');plt.close()
# ---------- Fig 2: ilustración de las reglas
x,y=D['Al'][:,0],D['Al'][:,1];i0=33;idx=np.arange(i0,i0+5);xs,ys=x[idx],y[idx]
fig,axs=plt.subplots(1,2,figsize=(6.5,2.5),sharey=True)
for ax in axs:
    ax.plot(xs,ys,'o',color='k',ms=4,zorder=5);ax.set_xlabel('Energía de enlace (eV)');ax.set_xlim(xs[0]-.1,xs[-1]+.1);ax.set_ylim(0,ys.max()*1.12);fmt(ax,y=False)
    for xi in xs:ax.axvline(xi,color='.7',lw=.5,ls=':')
ax=axs[0];ax.set_title('Trapecio compuesto')
for j in range(4):
    ax.add_patch(Polygon([[xs[j],0],[xs[j],ys[j]],[xs[j+1],ys[j+1]],[xs[j+1],0]],fc=COL['Al'],alpha=.25 if j%2==0 else .4,ec=COL['Al'],lw=.9))
ax.set_ylabel('Intensidad (u. a.)')
ax=axs[1];ax.set_title('Simpson 1/3 compuesto')
for j in (0,2):
    p=np.polyfit(xs[j:j+3],ys[j:j+3],2);xx=np.linspace(xs[j],xs[j+2],80)
    ax.fill_between(xx,0,np.polyval(p,xx),color=COL['O'],alpha=.25 if j==0 else .4,lw=0);ax.plot(xx,np.polyval(p,xx),color=COL['O'],lw=1.1)
for ax in axs: ax.yaxis.set_major_formatter(FuncFormatter(lambda v,p_:('%d'%v)))
axs[0].text(.03,.06,r'$I\approx h\left[\frac{y_0+y_4}{2}+y_1+y_2+y_3\right]$',transform=axs[0].transAxes,fontsize=8.5,bbox=dict(fc='w',ec='.7',lw=.5,boxstyle='round,pad=.25'))
axs[1].text(.03,.06,r'$I\approx\frac{h}{3}\left[y_0+4y_1+2y_2+4y_3+y_4\right]$',transform=axs[1].transAxes,fontsize=8.5,bbox=dict(fc='w',ec='.7',lw=.5,boxstyle='round,pad=.25'))
fig.tight_layout(w_pad=1.0);fig.savefig(OUT+'reglas.pdf');plt.close()
# ---------- Fig 3: diferencia entre reglas vs ruido
fig,ax=plt.subplots(figsize=(3.3,2.5));ks=['Al','O','C'];obs=[100*(J['R']['S'][k]-J['R']['T'][k])/J['R']['T'][k] for k in ks];err=[100*J['sigD'][k]/J['R']['T'][k] for k in ks]
ax.axhline(0,color='k',lw=.7)
for i,k in enumerate(ks):
    ax.bar(i,obs[i],width=.55,color=COL[k],alpha=.85,zorder=3);ax.errorbar(i,0,yerr=err[i],fmt='none',ecolor='k',capsize=5,lw=1.1,zorder=4)
    ax.text(i,(obs[i]+.03 if obs[i]>.01 else (-.14 if abs(obs[i])<.01 else obs[i]-.03)) if False else (obs[i]+.03 if obs[i]>.01 else (.12 if abs(obs[i])<.01 else -.30)),c(obs[i],3)+' %',ha='center',va='bottom' if obs[i]>.01 or abs(obs[i])<.01 else 'top',fontsize=8)
ax.set_xticks(range(3));ax.set_xticklabels([NAME[k] for k in ks]);ax.set_xlim(-.6,2.95);ax.set_ylabel(r'$(I_{\mathrm{Simpson}}-I_{\mathrm{trapecio}})/I_{\mathrm{trapecio}}$ (\%)'.replace(r'\%','%'));fmt(ax,x=False)
ax.plot([],[],'k|',ms=9,label=r'$\pm1\sigma$ esperada por el ruido');ax.set_ylim(-.45,.75);ax.legend(loc='upper left',frameon=False,fontsize=8)
fig.tight_layout();fig.savefig(OUT+'reglas_diferencia.pdf');plt.close()
# ---------- Fig 4: submuestreo
fig,axs=plt.subplots(1,3,figsize=(6.5,2.3),sharex=True)
steps=[1,2,3,4,5];SS={}
for ax,k in zip(axs,['O','Al','C']):
    x,y=D[k][:,0],D[k][:,1];I1={'T':trap(x,y),'S':simp(x,y)}
    for key,fn,mk,fc,dx,ls in (('T',trap,'o','none',-.07,'--'),('S',simp,'s',COL[k],.07,'-')):
        mean=[];lo=[];hi=[]
        for s in steps:
            v=[100*(fn(x[o::s],y[o::s])/I1[key]-1) for o in range(s)];mean.append(np.mean(v));lo.append(np.min(v));hi.append(np.max(v))
        mean,lo,hi=map(np.array,(mean,lo,hi));SS[(k,key)]=(mean,lo,hi)
        ax.errorbar(np.array(steps)+dx,mean,yerr=[mean-lo,hi-mean],fmt=mk,ms=4.5,mfc=fc,mec=COL[k],color=COL[k],ls=ls,lw=.8,capsize=2.5,elinewidth=.8,label='Trapecio' if key=='T' else 'Simpson')
    ax.axhline(0,color='k',lw=.6);ax.set_title(NAME[k],color=COL[k],fontweight='bold',pad=3);ax.set_xlabel('Salto entre puntos $s$');ax.set_xticks(steps);fmt(ax,x=False)
axs[0].set_ylabel('Variación respecto a $s=1$ (%)');axs[0].legend(frameon=False,loc='lower left',fontsize=7.5)
fig.tight_layout(w_pad=.8);fig.savefig(OUT+'submuestreo.pdf');plt.close()
json.dump({f'{k}_{kk}':[list(map(float,a)) for a in v] for (k,kk),v in SS.items()},open('submuestreo.json','w'))
# ---------- Fig 5: concentraciones y razon O/Al
fig,axs=plt.subplots(1,2,figsize=(6.5,2.6),gridspec_kw=dict(width_ratios=[1.15,1]))
ax=axs[0];ks=['Al','O','C'];xx=np.arange(3);w=.36
for i,k in enumerate(ks):
    ax.bar(i-w/2,100*J['CT'][k],w,fc='none',ec=COL[k],hatch='////',lw=1.1,zorder=3,label='Trapecio' if i==0 else None)
    ax.bar(i+w/2,100*J['CS'][k],w,fc=COL[k],ec=COL[k],alpha=.9,zorder=3,label='Simpson' if i==0 else None)
    ax.errorbar(i-w/2,100*J['CT'][k],yerr=100*J['mcT_std']['Al O C'.split().index(k)],fmt='none',ecolor='k',capsize=3,lw=.9,zorder=4)
    ax.errorbar(i+w/2,100*J['CS'][k],yerr=100*J['mc_std']['Al O C'.split().index(k)],fmt='none',ecolor='k',capsize=3,lw=.9,zorder=4)
    ax.text(i-w/2,100*J['CT'][k]+2.2,c(100*J['CT'][k],1),ha='center',fontsize=7.5);ax.text(i+w/2,100*J['CS'][k]+2.2,c(100*J['CS'][k],1),ha='center',fontsize=7.5)
ax.set_xticks(xx);ax.set_xticklabels(['Al','O','C']);ax.set_ylabel('Concentración $C_i$ (%)');ax.set_ylim(0,62);fmt(ax,x=False);ax.legend(frameon=False,loc='upper right',fontsize=8)
ax.set_title('Concentraciones relativas',pad=3)
ax=axs[1];r=np.load('mc_ratio.npy');ax.hist(r,bins=45,color='.55',alpha=.75,ec='w',lw=.3,density=True,zorder=2)
ax.axvline(1.5,color=COL['O'],lw=1.6,ls='--',zorder=3,label='Al$_2$O$_3$ (1,5)');ax.axvline(J['xS'],color='k',lw=1.4,zorder=3,label='Medido (Simpson): '+c(J['xS'],3))
ax.set_xlabel('Cociente O/Al');ax.set_ylabel('Densidad de probabilidad');fmt(ax);ax.legend(frameon=False,fontsize=7.8,loc='upper left');ax.set_xlim(1.45,1.65);ax.set_title('Efecto del ruido sobre O/Al',pad=3)
fig.tight_layout(w_pad=1.2);fig.savefig(OUT+'concentraciones.pdf');plt.close()
print('ok')
