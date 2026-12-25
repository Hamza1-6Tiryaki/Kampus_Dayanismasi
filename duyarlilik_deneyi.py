"""Uyum Agi icin girdi cikarma, ogrenme egrisi ve varsayim duyarliligi. simulator_on_deneme.py kurallarini kullanir."""
import simulator_on_deneme as sd, numpy as np, os
from concurrent.futures import ProcessPoolExecutor
Asil=sd.Dunya
SEN={"Temel kurallar":{},"Mesafe daha önemsiz (tolerans 3 kat)":dict(tol=3),"Mesafe daha önemli (tolerans yarı)":dict(tol=.5),"Kişilik farkı yarı":dict(kis=.5),
 "Kişilik farkı 2 kat":dict(kis=2),"Aktif görev etkisi 2 kat":dict(yuk=.5),"Davranış daha rastgele (z yarı)":dict(gur=.5)}
def sinif(p):
    class Y(Asil):
        def __init__(s,*a,**k):
            super().__init__(*a,**k); s.tol=s.tol*p.get("tol",1); s.istek=s.istek*p.get("kis",1); s.guven=s.guven*p.get("kis",1)
        def _z(s,q): return sd.sig(np.log(q/(1-q))*p.get("gur",1))
        def p_kabul(s,t,c):
            q=super().p_kabul(t,c); return s._z(sd.sig(np.log(q/(1-q))-p.get("yuk",0)*s.aktif[c[0]]))
        def p_tamam(s,t,c): return s._z(super().p_tamam(t,c))
    return Y
def test(a):
    ad,w,M=a; sd.Dunya=sinif(SEN[ad]); te=[]; sd.kos(w,sd.rs,sd.rast,kayit=te); te=[k for k in te if len(k[1])>=2]
    F=dict(en_yakin=lambda k:np.argmin(k[3]),gecmis=lambda k:np.argmax(k[0][:,13]*k[0][:,14]),ust=lambda k:np.argmax(k[1]))
    F.update({n:(lambda k,m=m,z=z:np.argmax(m.z(k[0]*z))) for n,(m,z) in M.items()})
    return {n:sum(k[1][f(k)] for k in te) for n,f in F.items()},len(te)
GR={"Talep bilgileri":[0,1,3],"Kategori zorluğu ve deneyimi":[2,15],"Mesafe":[4],"Program uyumu (A, C, D, ortak saat)":[5,6,7,8],"Dönem ve lab yetkisi":[9,10,11],"Aktif görev":[12],"Kabul ve tamamlama oranı":[13,14]}
def egit(a):
    n,z,q,adet,X,y,Xv,yv=a; i=np.random.default_rng(q).permutation(len(X))[:adet]; m=sd.Ag(16,8,q); m.egit(X[i]*z,y[i],Xv*z,yv,dev=40 if adet>5000 else 120); return n,q,m,z
if __name__=="__main__":
    with ProcessPoolExecutor(max(1,(os.cpu_count() or 2)//2)) as ex:
        D=list(ex.map(sd.veri_isi,[*range(100,130),*range(200,208)])); X,y=(np.concatenate(k) for k in list(zip(*D[:30]))[:2]); Xv,yv=(np.concatenate(k) for k in list(zip(*D[30:]))[:2])
        J=[("tam",np.ones(16),q,10**9) for q in range(3)]
        for g,s in GR.items():
            z=np.ones(16); z[s]=0; J+=[("- "+g,z,q,10**9) for q in range(3)]
        J+=[(f"{n} örnek",np.ones(16),q,n) for n in (250,1000,4000,16000) for q in range(3)]
        E=list(ex.map(egit,[(*j,X,y,Xv,yv) for j in J])); M={f"{n}|{q}":(m,z) for n,q,m,z in E}
        R=list(ex.map(test,[("Temel kurallar",w,M) for w in range(5000,5020)])); N=sum(n for _,n in R)
        def yaz(ad): v=[sum(r[f"{ad}|{q}"] for r,_ in R)/N for q in range(3)]; print("  %-42s %.3f (%.3f-%.3f)"%(ad,np.mean(v),min(v),max(v)))
        print("== Girdi cikarma / ogrenme egrisi, test onerisi",N); [yaz(n) for n in dict.fromkeys(j[0] for j in J)]
        T={k:v for k,v in M.items() if k.startswith("tam|")}; A=[(s,w,T) for s in SEN for w in range(6000,6012)]
        R2=list(ex.map(test,A)); print("== Varsayim duyarliligi (model temel kurallarla egitildi)")
        for i,s in enumerate(SEN):
            r=R2[12*i:12*i+12]; n=sum(q for _,q in r); g=lambda k:sum(q[k] for q,_ in r)/n
            print("  %-40s en_yakin %.3f gecmis %.3f uyum %.3f ust %.3f"%(s,g("en_yakin"),g("gecmis"),np.mean([g(f"tam|{q}") for q in range(3)]),g("ust")))
