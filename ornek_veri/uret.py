"""Sentetik ornek dosyalari uretir. Kullanim: python uret.py [ogrenci sayisi] [talep sayisi]
python uret.py gecmis : var olan ogrenciler.csv dosyasina yalniz gecmis sutunlarini ekler, diger sutunlara dokunmaz."""
import csv,pathlib,random,sys
def gecmis(no,yetkinlik):
    """Kisiye ozgu kabul ve tamamlama egilimiyle uydurma gecmis. Yardim edebilecegi konu olmayanin gecmisi bos kalir."""
    q=random.Random(f"gecmis-{no}"); k=[x.strip() for x in yetkinlik.split("|") if x.strip() not in("","-")]
    if not k: return [0,0,0,""]
    e,g,o=.3+.65*q.random(),.5+.5*q.random(),q.randint(1,16); kabul=sum(q.random()<e for _ in range(o)); tamam=sum(q.random()<g for _ in range(kabul)); d={}
    for _ in range(tamam): x=q.choice(k); d[x]=min(15,d.get(x,0)+1)
    return [o,kabul,tamam," | ".join(f"{a}:{b}" for a,b in d.items())]
GEC=["teklif","kabul","tamamlanan","deneyim"]
if sys.argv[1:]==["gecmis"]:
    y=pathlib.Path(__file__).parent/"ogrenciler.csv"; l=list(csv.reader(open(y,encoding="utf-8-sig",newline=""),delimiter=";")); n=l[0].index("teklif") if "teklif" in l[0] else len(l[0])
    with open(y,"w",encoding="utf-8-sig",newline="") as f: w=csv.writer(f,delimiter=";"); w.writerow(l[0][:n]+GEC); w.writerows(r[:n]+gecmis(r[0],r[l[0].index("yetkinlik")]) for r in l[1:] if r)
    print(len(l)-1,"ogrenciye gecmis yazildi"); sys.exit()
D,T=(int(sys.argv[1]) if len(sys.argv)>1 else 10000),(int(sys.argv[2]) if len(sys.argv)>2 else 4000)
K=pathlib.Path(__file__).parent; r=random.Random(2026); KAT=["kitap","lab","not","mentorluk","yemek","refakat"]; GUN=["Pzt","Sal","Çar","Per","Cum"]
def yaz(ad,b,s):
    with open(K/ad,"w",encoding="utf-8-sig",newline="") as f: w=csv.writer(f,delimiter=";"); w.writerow(b); w.writerows(s)
def saat():
    p=[]
    for g in GUN:
        if r.random()<.75:
            b=r.randrange(8,20); p.append(f"{g} {b:02}-{min(24,b+r.randrange(2,6)):02}")
    return " | ".join(p) or "Pzt 12-14"
no=[2026001+i for i in range(D)]
yaz("ogrenciler.csv",["ogrenci_no","bina","donem","yetkinlik","bos_saat","sinav_gunu","lab_yetkisi"]+GEC,
    [s+gecmis(s[0],s[3]) for s in [[n,r.randrange(9),r.randint(1,8)," | ".join(k for k in KAT if r.random()<.35) or "-",saat(),r.choice(GUN) if r.random()<.25 else "","evet" if r.random()<.4 else "hayır"] for n in no]])
yaz("talepler.csv",["ogrenci_no","kategori","aciliyet","bina","donem","bekleme_gunu"],
    [[r.choice(no),r.choices(KAT,[20,15,25,20,10,10])[0],r.randint(1,15),r.randrange(9),r.randint(1,8),min(9,int(r.expovariate(.5)))] for _ in range(T)])
print(D,"ogrenci,",T,"talep yazildi")
