"""Kampus Dayanisma Agi - ogrenci davranisi simulatoru, on deneme.
Kurallar (DAVRANIS) egitimden ONCE sabitlendi; model kazansin diye degistirilmemelidir."""
import os
for _k in ('OMP_NUM_THREADS','OPENBLAS_NUM_THREADS','MKL_NUM_THREADS'): os.environ[_k]='1'
import numpy as np
from concurrent.futures import ProcessPoolExecutor
KAT=6; REFAKAT=5; LAB=1; MENTOR=3
def sig(z): return 1/(1+np.exp(-z))
class Dunya:
    def __init__(s,tohum,nd=200,nb=20):
        r=s.r=np.random.default_rng(tohum); s.nd=nd
        s.bolge=np.sort(r.integers(0,3,nb)); mrk=r.uniform(200,1300,(3,2))
        p=mrk[s.bolge]+r.normal(0,150,(nb,2)); s.kod=np.arange(nb)*5
        d=np.hypot(*(p[:,None]-p[None]).transpose(2,0,1)); INF=1e9
        g=np.full((nb,nb),INF); e=g.copy()
        for i in range(nb):
            for j in list(np.argsort(d[i])[1:4])+([i-1] if i else []):
                m=d[i,j]*1.2; g[i,j]=g[j,i]=m
                if r.random()<.8: e[i,j]=e[j,i]=m
        for a in (g,e):
            np.fill_diagonal(a,0)
            for k in range(nb): np.minimum(a,a[:,k:k+1]+a[k:k+1],out=a)
        s.g,s.e,s.nb=g,e,nb
        s.bina=r.integers(0,nb,nd); s.saat=r.random((nd,80))<.15; s.yet=r.random((nd,KAT))<.35
        s.donem=r.integers(1,9,nd); s.ust=s.donem>=5; s.lab=r.random(nd)<.4
        # gizli kisilik ozellikleri: ag bunlari GORMEZ
        s.istek=r.normal(0,.6,nd); s.guven=r.normal(0,.6,nd); s.tol=500*np.exp(r.normal(0,.4,nd))
        s.on=np.zeros(nd);s.ka=np.zeros(nd);s.ta=np.zeros(nd);s.den=np.zeros((nd,KAT))
        s.ko=np.zeros(KAT);s.kt=np.zeros(KAT); s.bitis=[[] for _ in range(nd)]; s.kg=[[] for _ in range(nd)]
    def sinav(s,g): return 35<=g%60<49
    def gun_basi(s,g):
        s.gun=g; s.D=s.r.random(s.nd)<(.30 if s.sinav(g) else .05)
        s.bitis=[[b for b in l if b>g] for l in s.bitis]; s.aktif=np.array([len(l) for l in s.bitis],float)
    def talep(s,g):
        r=s.r; k=r.choice(KAT,p=[.2,.15,.25,.2,.1,.1]); a=int(r.integers(1,16))
        son=g+1+(15-a)//2+int(r.integers(0,2))
        if r.random()<.2: a=min(15,a+3)   # aciliyeti abartan kullanici
        return dict(k=k,a=a,b=int(r.integers(0,s.nb)),don=int(r.integers(1,9)),saat=r.random(80)<.15,g0=g,son=son)
    def adaylar(s,t):
        ref=t['k']==REFAKAT; m=(s.e if ref else s.g)[t['b']][s.bina]
        A=s.bolge[s.bina]==s.bolge[t['b']]; o=(s.saat&t['saat']).sum(1); C=o>0
        F=s.yet[:,t['k']]&(A|(C&~s.D))&(s.aktif<5)&(m<1e8)
        i=np.flatnonzero(F); return i,m[i],A[i],o[i]
    def zorluk(s,k): return 1-(s.kt[k]+1)/(s.ko[k]+2)
    def x_uyum(s,t,c):
        i,m,A,o=c; n=len(i); f=np.ones(n); kr=lambda v,u:np.minimum(v,u)/u
        X=np.stack([f*t['a']/15,f*kr(s.gun-t['g0'],30),f*s.zorluk(t['k']),f*(t['k']==REFAKAT),kr(m,2000),A,o>0,s.D[i],kr(o,20),
          kr(abs(s.donem[i]-t['don']),8),s.ust[i],s.lab[i],kr(s.aktif[i],5),(s.ka[i]+1)/(s.on[i]+2),(s.ta[i]+1)/(s.ka[i]+2),kr(s.den[i,t['k']],15)],1)
        return np.round(X*127)/127
    # ---- DAVRANIS KURALLARI ----
    def p_kabul(s,t,c):
        i,m,A,o=c
        z=.4+s.istek[i]-1.5*np.clip((m-s.tol[i])/s.tol[i],0,2)-1.6*s.D[i]*(.3 if t['a']>=12 else 1)
        z=z-.5*s.aktif[i]+.8*np.minimum(o,6)/6+.5*(t['k']==REFAKAT)+.6*(s.den[i,t['k']]>=3)
        return sig(z)
    def p_tamam(s,t,c):
        i,m,A,o=c
        z=1.2+s.guven[i]-.6*np.maximum(0,s.aktif[i]-2)-1.0*(o<2)+.4*((t['k']==MENTOR)&s.ust[i])-.8*((t['k']==LAB)&~s.lab[i])
        return sig(z)
    def oner(s,t,c,j,pk,pt):
        d=c[0][j]; s.on[d]+=1; s.ko[t['k']]+=1
        if s.r.random()>=pk[j]: return False
        s.ka[d]+=1; s.bitis[d].append(s.gun+2); s.kg[d].append(s.gun); s.aktif[d]+=1
        if s.r.random()>=pt[j]: return False
        s.ta[d]+=1; s.den[d,t['k']]+=1; s.kt[t['k']]+=1; return True
def formul(s,t,c):
    kb=s.kod[t['b']]; f=np.abs(s.kod[s.bina[c[0]]]-kb); yakin=f[np.argmin(c[1])] if len(f) else 0
    return max(0,t['a']*10+(s.gun-t['g0'])+30*(t['k']==REFAKAT)-yakin)
def x_risk(s,t,c,acik):
    n=len(c[0]); return np.round(127*np.array([t['a']/15,min(s.gun-t['g0'],30)/30,t['k']==REFAKAT,min(n,32)/32,(min(c[1].min(),2000)/2000 if n else 1),
        min(sum(q['k']==t['k'] for q in acik),32)/32,s.sinav(s.gun),min(formul(s,t,c),210)/210]))/127
def kos(tohum,sira,secim,gun=120,kap=8,isin=30,kayit=None,rk=None):
    s=Dunya(tohum); acik=[]; ok=n=rok=rn=0
    for g in range(gun):
        s.gun_basi(g); acik+= [s.talep(g) for _ in range(s.r.poisson(14 if s.sinav(g) else 7))]
        for t in acik:
            if t['son']<=g:
                if t['g0']>=isin: n+=1; rn+=t['k']==REFAKAT
                for q in t.get('rx',[]): rk.append((q,1))
        acik=[t for t in acik if t['son']>g]; L=[]
        for t in acik:
            c=s.adaylar(t)
            if rk is not None and g>=isin: t.setdefault('rx',[]).append(x_risk(s,t,c,acik))
            if len(c[0]): L.append((sira(s,t,c,acik),-t['g0'],s.r.random(),t))
        L.sort(key=lambda q:q[:3],reverse=True); biten=[]
        for *_,t in L[:kap]:
            for _ in range(3):
                c=s.adaylar(t)
                c=tuple(v[[q not in t.get('denenen',()) for q in c[0]]] for v in c)
                if not len(c[0]): break
                pk,pt=s.p_kabul(t,c),s.p_tamam(t,c); X=s.x_uyum(t,c); j=secim(s,t,c,X,pk*pt)
                if kayit is not None and g>=isin: kayit.append((X,pk*pt,j,c[1],np.abs(s.kod[s.bina[c[0]]]-s.kod[t['b']])))
                t.setdefault('denenen',set()).add(c[0][j]); y=s.oner(t,c,j,pk,pt)
                if kayit is not None and g>=isin: kayit[-1]+=(y,)
                if y: biten.append(t); break
        for t in biten:
            if t['g0']>=isin: n+=1; ok+=1; rn+=t['k']==REFAKAT; rok+=t['k']==REFAKAT
            for q in t.get('rx',[]): rk.append((q,0))
        acik=[t for t in acik if not any(t is b for b in biten)]
    s.yuk=np.sort(s.ta)[::-1][:s.nd//10].sum()/max(1,s.ta.sum())  # en yogun %10 destekcinin payi
    return ok/n,rok/max(rn,1),s.yuk
rast=lambda s,t,c,X,p:int(s.r.integers(len(p)))
yakin=lambda s,t,c,X,p:int(np.argmin(c[1]))
class Ag:
    def __init__(s,n,h,tohum):
        r=np.random.default_rng(tohum); s.h=h; s.r=r
        s.P=[r.normal(0,(2/n)**.5,(n,h)),np.full(h,.1),r.normal(0,h**-.5,(h,1)),np.zeros(1)] if h else [np.zeros((n,1)),np.zeros(1)]
        s.V=[np.zeros_like(p) for p in s.P]
    def z(s,X):
        if not s.h: return (X@s.P[0]+s.P[1])[:,0]
        s.H=np.maximum(0,X@s.P[0]+s.P[1]); return (s.H@s.P[2]+s.P[3])[:,0]
    def egit(s,X,y,Xd,yd,dev=40,lr=.05):
        bce=lambda:-np.mean(yd*np.log(sig(s.z(Xd))+1e-9)+(1-yd)*np.log(1-sig(s.z(Xd))+1e-9)); en=(9,None)
        for e in range(dev):
            for b in np.array_split(s.r.permutation(len(X)),max(1,len(X)//64)):
                x=X[b]; d=((sig(s.z(x))-y[b])/len(b))[:,None]
                if s.h: q=(d@s.P[2].T)*(s.H>0); G=[x.T@q,q.sum(0),s.H.T@d,d.sum(0)]
                else: G=[x.T@d,d.sum(0)]
                for p,v,g in zip(s.P,s.V,G): v*=.9; v-=lr*(g+1e-4*p); p+=v
            k=bce(); en=min(en,(k,[p.copy() for p in s.P]),key=lambda q:q[0])
        s.P=en[1]; return en[0]
    def int8(s):
        a=Ag(len(s.P[0]),s.h,0); a.P=[p.copy() for p in s.P]
        for i in (0,2): o=np.abs(a.P[i]).max()/127; a.P[i]=np.round(a.P[i]/o)*o
        return a
def rs(s,t,c,a): return s.r.random()
def veri_isi(w):
    k,r=[],[]; kos(w,rs,rast,kayit=k,rk=r)
    return (np.array([q[0][q[2]] for q in k]),np.array([q[5] for q in k],float),np.array([q[0] for q in r]),np.array([q[1] for q in r],float))
def egit_isi(a): m=Ag(*a[0]); m.egit(*a[1]); return m
def uyum_isi(a):
    w,ag,lin=a; te=[]; kos(w,rs,rast,kayit=te); te=[k for k in te if len(k[1])>=2]; i8=ag.int8()
    F=dict(rastgele=lambda k:k[2],kod_farki=lambda k:np.argmin(k[4]),en_yakin=lambda k:np.argmin(k[3]),
        gecmis_oran=lambda k:np.argmax(k[0][:,13]*k[0][:,14]),dogrusal=lambda k:np.argmax(lin.z(k[0])),
        uyum_agi=lambda k:np.argmax(ag.z(k[0])),uyum_int8=lambda k:np.argmax(i8.z(k[0])),ust_sinir=lambda k:np.argmax(k[1]))
    return {ad:(sum(k[1][fn(k)] for k in te),len(te)) for ad,fn in F.items()}
def sinirli_isi(a):
    # haftalik sinir: son 7 gunde 'ust' gorev kabul eden destekci, baska aday varsa secilmez
    w,ag,ust=a
    def secim(s,t,c,X,p):
        z=ag.z(X); h=np.array([sum(g>s.gun-7 for g in s.kg[d]) for d in c[0]]); return int(np.argmax(z-1e3*np.maximum(0,h-ust+1)))
    return kos(w,lambda s,t,c,a:formul(s,t,c),secim)
def risk_isi(a):
    ad,w,ag,*uy=a
    secim=(lambda s,t,c,X,p:int(np.argmax(uy[0].z(X)))) if uy else yakin
    def model(s,t,c,ac):
        v=255*sig(ag.z(x_risk(s,t,c,ac)[None]))[0]
        return max(v,192*(t['k']==REFAKAT))+min(8*(s.gun-t['g0']),255) if ad=='risk_sinirli' else v
    return kos(w,dict(ilk_gelen=lambda s,t,c,a:0,rastgele=rs,formul=lambda s,t,c,a:formul(s,t,c)).get(ad,model),secim)
def modeller(ex):
    """Egitilmis aglari dondurur; kod degismediyse gecici klasordeki kopyayi kullanir."""
    import hashlib,pickle,tempfile
    yol=os.path.join(tempfile.gettempdir(),"kda_model_"+hashlib.sha256(open(__file__,encoding="utf-8").read().split("def uyum_isi")[0].encode()).hexdigest()[:16]+".pkl")
    if os.path.exists(yol): return pickle.load(open(yol,"rb"))
    D=list(ex.map(veri_isi,[*range(100,130),*range(200,208)]))
    X,y,RX,ry=(np.concatenate(k) for k in zip(*D[:30])); Xv,yv,RV,rvy=(np.concatenate(k) for k in zip(*D[30:]))
    print("uyum ornek",len(y),"basari %.3f"%y.mean(),"| risk ornek",len(ry),"karsilanamama %.3f"%ry.mean(),flush=True)
    M=list(ex.map(egit_isi,[((16,h,q),(X,y,Xv,yv)) for h in (8,0) for q in range(5)]+[((8,8,q),(RX,ry,RV,rvy)) for q in range(5)]))
    with open(yol,"wb") as d: pickle.dump(M,d)
    return M
def yaz(ad,v): print("  %-22s %.3f (%.3f-%.3f)  refakat %.3f  yuk %.3f"%(ad,v[:,0].mean(),v[:,0].min(),v[:,0].max(),v[:,1].mean(),v[:,2].mean()),flush=True)
if __name__=="__main__":
    import sys; B=sys.argv[1:] or ["uyum","risk","sistem","yuk"]
    with ProcessPoolExecutor(max(1,(os.cpu_count() or 2)//2)) as ex:
        M=modeller(ex)
        if "uyum" in B:
            U=list(ex.map(uyum_isi,[(1000+10*q+j,M[q],M[5+q]) for q in range(5) for j in range(6)]))
            print("== Uyum: ilk onerinin gercek basari olasiligi, 5 tohum grubu")
            for ad in U[0]:
                v=[sum(u[ad][0] for u in U[6*q:6*q+6])/sum(u[ad][1] for u in U[6*q:6*q+6]) for q in range(5)]
                print("  %-12s %.3f  (%.3f-%.3f)"%(ad,np.mean(v),min(v),max(v)))
        if "risk" in B:
            P=['ilk_gelen','rastgele','formul','risk_ham','risk_sinirli']
            R=np.array(list(ex.map(risk_isi,[(p,2000+10*q+j,M[10+q]) for p in P for q in range(5) for j in range(6)]))).reshape(5,5,6,3).mean(2)
            print("== Risk: zamaninda karsilanan talep orani (secim: en yakin)")
            for p,v in zip(P,R): yaz(p,v)
        if "sistem" in B:
            K=[(p,u) for p in ('formul','risk_sinirli') for u in (0,1)]
            H=np.array(list(ex.map(risk_isi,[(p,3000+10*q+j,M[10+q])+((M[q],) if u else ()) for p,u in K for q in range(5) for j in range(6)]))).reshape(4,30,3)
            print("== Sistem: sira x destekci secimi (yeni tohumlar)")
            for (p,u),v in zip(K,H): yaz(p+(" + uyum_agi" if u else " + en_yakin"),v.reshape(5,6,3).mean(1))
            for ad,a,b in (("uyum_agi - en_yakin (formul)",1,0),("risk - formul (en_yakin)",2,0),("risk - formul (uyum_agi)",3,1)):
                d=H[a]-H[b]; print("  fark %-30s oran %+.3f +-%.3f  refakat %+.3f +-%.3f"%(ad,d[:,0].mean(),1.96*d[:,0].std(ddof=1)/30**.5,d[:,1].mean(),1.96*d[:,1].std(ddof=1)/30**.5))
        if "yuk" in B:
            U=(99,3,2,1); H=np.array(list(ex.map(sinirli_isi,[(4000+10*q+j,M[q],u) for u in U for q in range(5) for j in range(6)]))).reshape(4,30,3)
            Y=np.array(list(ex.map(risk_isi,[('formul',4000+10*q+j,M[10+q]) for q in range(5) for j in range(6)])))
            print("== Haftalik gorev siniri (sira: formul)"); yaz("en_yakin",Y.reshape(5,6,3).mean(1))
            for u,v in zip(U,H):
                d=(v-Y)[:,0]; yaz("uyum_agi, sinir "+("yok" if u>9 else str(u)),v.reshape(5,6,3).mean(1)); print("      en_yakin'e gore %+.3f +-%.3f"%(d.mean(),1.96*d.std(ddof=1)/30**.5))
