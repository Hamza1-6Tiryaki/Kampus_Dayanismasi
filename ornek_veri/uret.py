"""Sentetik ornek dosyalari uretir. Kullanim: python uret.py [ogrenci sayisi] [talep sayisi]"""
import csv,pathlib,random,sys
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
yaz("ogrenciler.csv",["ogrenci_no","bina","donem","yetkinlik","bos_saat","sinav_gunu","lab_yetkisi"],
    [[n,r.randrange(9),r.randint(1,8)," | ".join(k for k in KAT if r.random()<.35) or "-",saat(),r.choice(GUN) if r.random()<.25 else "","evet" if r.random()<.4 else "hayır"] for n in no])
yaz("talepler.csv",["ogrenci_no","kategori","aciliyet","bina","donem","bekleme_gunu"],
    [[r.choice(no),r.choices(KAT,[20,15,25,20,10,10])[0],r.randint(1,15),r.randrange(9),r.randint(1,8),min(9,int(r.expovariate(.5)))] for _ in range(T)])
print(D,"ogrenci,",T,"talep yazildi")
