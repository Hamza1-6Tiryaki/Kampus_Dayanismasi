"""sistem_analizi_v2.md -> HTML + PDF (eski raporun Word sablonu bicimi). Kullanim: python rapor_olustur.py"""
import base64,html,pathlib,re,subprocess,tempfile
D=pathlib.Path(__file__).resolve().parent; AD="Kampus_Dayanisma_Agi_Sistem_Analizi_v2"
F="font-family=\"Calibri, 'Segoe UI', Arial, sans-serif\""
def yz(x,y,s,b=11,k=0,a="middle",r="#111"): return f'<text x="{x}" y="{y}" font-size="{b}" text-anchor="{a}" fill="{r}"{" font-weight=\"bold\"" if k else ""}>{html.escape(s)}</text>'
def kt(x,y,w,h,L,g=0,b=11):
    y0=y+h/2-(len(L)-1)*7+4
    return f'<rect x="{x}" y="{y}" width="{w}" height="{h}" fill="{"#e6e6e6" if g else "#fff"}" stroke="#333"/>'+"".join(yz(x+w/2,y0+14*i,s,b,i==0) for i,s in enumerate(L))
def ok(*p,kes=0): return f'<polyline points="{" ".join(f"{a},{b}" for a,b in p)}" fill="none" stroke="#333" stroke-width="1.2" marker-end="url(#u)"{" stroke-dasharray=\"4,3\"" if kes else ""}/>'
def svg(w,h,s): return f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 {w} {h}" width="{w}" {F}><defs><marker id="u" viewBox="0 0 8 8" refX="7" refY="4" markerWidth="7" markerHeight="7" orient="auto"><path d="M0 0L8 4L0 8z" fill="#333"/></marker></defs>{s}</svg>'
def takvim():
    import datetime as T
    b=T.date(2026,12,24); X=lambda g:130+g*15.5; s=""
    I=[("Y0 Analiz, çekirdek",0,4,8),("Y1 Simülatör, model",4,11,11),("Y2 KDA-S",11,18,11),("Y3 Bütünleştirme",18,25,11),("Y4 Arayüz, test",25,29,8),("Y5 Tampon, teslim",29,32,3)]
    for i,(a,p,q,h) in enumerate(I):
        y=30+i*26; s+=yz(6,y+15,a,11,0,"start")+f'<line x1="{X(p)}" y1="22" x2="{X(p)}" y2="190" stroke="#ccc"/><rect x="{X(p)}" y="{y+3}" width="{X(q)-X(p)}" height="17" fill="#d9d9d9" stroke="#333"/>'+yz((X(p)+X(q))/2,y+15,f"{h} saat",10)
        d=b+T.timedelta(p); s+=yz(X(p)+2,16,f"{d.day} {'Ara' if d.month==12 else 'Oca'}",10,0,"start")
    x=X(11); return svg(640,214,s+f'<path d="M{x} 61l7 7l-7 7l-7 -7z" fill="#111"/><path d="M137 202l6 6l-6 6l-6 -6z" fill="#111" transform="translate(0,-6)"/>'+yz(150,206,"Karar kapısı: ağ, C++ sürümünde sabit yöntemleri geçiyor mu?",10.5,0,"start"))
def is_sira():
    A=["D-1 – D-3","Simülatör","Eğitim","int8 dönüşümü","KDA-S'ye yükleme","Bütünleştirme"]; s=""
    for i,a in enumerate(A):
        s+=kt(4+i*108,8,92,34,[a],0,10.5)+(ok((96+i*108,25),(111+i*108,25)) if i<5 else "")
    return svg(642,106,s+kt(436,66,92,34,["KDA-S dizisi"],1,10.5)+ok((482,66),(482,43)))
def mimari():
    s=yz(90,16,"x86 (C++ ve Assembly)",11.5,1,"start")+yz(500,16,"KDA-S",11.5,1)
    L=[["Paketleme, Hash ve L1","32 bitlik talep ve profil"],["OncelikPuani_ASM → Max-Heap","en acil talep tepede"],["Boole kapısı: F = B·(A + C·D')","uygun olmayan aday elenir"],["Dijkstra ve öznitelik çıkarma","32 girdi, int8"]]
    for i,l in enumerate(L): s+=kt(90,26+i*58,240,42,l)+(ok((210,68+i*58),(210,83+i*58)) if i<3 else "")
    s+=kt(410,200,180,42,["Uyum Ağı 32-32-2","8×8 sistolik dizi"],1)+ok((330,221),(409,221))+ok((500,242),(500,274),(331,274))
    s+=kt(90,258,240,42,["Seçilen kişiye teklif ve rota","kabul veya ret destekçide"])+ok((210,300),(210,315))
    s+=kt(90,316,240,42,["Geri bildirim","kabul, ret, tamamlanma"])+ok((330,337),(620,337),(620,221),(591,221),kes=1)+yz(475,331,"yeniden eğitim (x86) ve yeni ağırlıklar",10)
    return svg(660,364,s)
def durum():
    A=[("AÇIK","00"),("ÖNERİLDİ","11"),("EŞLEŞTİ","01"),("TAMAM","10")]; s=""
    for i,(a,k) in enumerate(A): s+=kt(6+i*175,30,100,40,[a,k],i==3)
    for i,e in enumerate(["ONER","kabul","tamamlandı"]): s+=ok((106+i*175,50),(180+i*175,50))+yz(143+i*175,43,e,10.5)
    return svg(640,136,s+ok((231,70),(231,98),(70,98),(70,71))+yz(150,93,"ret",10.5)+ok((406,70),(406,124),(42,124),(42,71))+yz(300,119,"yarıda kaldı",10.5))
def dizi():
    s=yz(250,14,"0 (kısmi toplam başlangıcı)",10.5); c=["1","2","…","8"]
    for r in range(4):
        y=42+r*52; s+=yz(52,y+21,f"girdi {c[r]}",10.5)+ok((80,y+17),(108,y+17))
        for k in range(4):
            x=110+k*78; n=r==2 or k==2
            s+=(yz(x+24,y+22,"…",15) if n else kt(x,y,48,34,["PE",f"w{c[r]},{c[k]}"],1,10))
            if k<3: s+=ok((x+49,y+17),(x+76,y+17))
            s+=ok((x+24,y+35),(x+24,y+50)) if r<3 else ok((x+24,y+35),(x+24,y+54))
            if r==0: s+=ok((x+24,22),(x+24,40))
    for k in range(4): s+=yz(134+k*78,264,f"toplam {c[k]}" if k!=2 else "…",10.5)
    s+=kt(110,274,282,26,["Bias, ReLU ve ölçekleme"],0,10.5)
    s+=f'<rect x="440" y="60" width="190" height="142" fill="#fff" stroke="#333"/>'+yz(535,80,"Bir işlem elemanı (PE)",11,1)
    for i,l in enumerate(["ağırlığı sabit tutar","girdi × ağırlık hesaplar","üstten gelen toplama ekler","girdiyi sağa iletir","toplamı alta iletir"]): s+=yz(452,102+i*20,"• "+l,10.5,0,"start")
    return svg(640,306,s)
def basari():
    V=[("Rastgele",31.2),("Bina kodu farkı",40.0),("En kısa mesafe",40.1),("Geçmiş oranı",50.0),("Doğrusal model",60.6),("Uyum Ağı",61.6),("Üst sınır",72.5)]; s=""
    for i,(a,v) in enumerate(V):
        y=6+i*25; s+=yz(118,y+14,a,11,a=="Uyum Ağı","end")+f'<rect x="126" y="{y}" width="{v*5.6:.1f}" height="18" fill="{"#444" if a=="Uyum Ağı" else "#fff" if a=="Üst sınır" else "#cfcfcf"}" stroke="#333"{" stroke-dasharray=\"4,3\"" if a=="Üst sınır" else ""}/>'+yz(132+v*5.6,y+14,"%"+f"{v:.1f}".replace(".",","),11,a=="Uyum Ağı","start")
    return svg(600,182,s+'<line x1="126" y1="0" x2="126" y2="180" stroke="#333"/>')
def ln(a,b,c,d,k=0,r="#333"): return f'<line x1="{a}" y1="{b}" x2="{c}" y2="{d}" stroke="{r}"{" stroke-dasharray=\"4,3\"" if k else ""}/>'
def dk(x,y,w,h,f="#fff",r="#333",q=0): return f'<rect x="{x}" y="{y}" width="{w}" height="{h}" rx="{q}" fill="{f}" stroke="{r}"/>'
def surec():
    s=yz(4,34,"Mevcut",11,1,"start")+yz(4,104,"Yeni",11,1,"start")
    A=[["Serbest","mesaj"],["Mesajı gören","kişi"],["Yazışarak","uygunluk"],["Yardım veya","yanıtsızlık"]]; B=[["Cümleden","talep"],["Öncelik","sırası"],["Uygun","adaylar"],["Seçim ve","teklif"],["Sonuç ve","öğrenme"]]
    for i,a in enumerate(A): s+=kt(62+i*118,12,98,38,a)+(ok((160+i*118,31),(179+i*118,31)) if i<3 else "")
    for i,a in enumerate(B): s+=kt(62+i*118,82,98,38,a,i==3)+(ok((160+i*118,101),(179+i*118,101)) if i<4 else "")
    return svg(640,154,s+ok((583,120),(583,146),(347,146),(347,121),kes=1)+yz(465,139,"sonuçlar sonraki önerileri iyileştirir",9.5))
def kullanim():
    K=["KS-1 Profil kaydetme","KS-2 Talep açma","KS-3 Otomatik eşleştirme","KS-4 Teklife cevap","KS-5 Sonuçlandırma","KS-6 Geri alma","KS-7 Yeniden eğitme","KS-8 Kaydetme, yükleme","KS-9 KDA-S'yi izleme","KS-10 İş üstlenme"]
    def kisi(x,y,a): return f'<circle cx="{x}" cy="{y}" r="8" fill="#fff" stroke="#333"/>'+ln(x,y+8,x,y+30)+ln(x-12,y+16,x+12,y+16)+ln(x,y+30,x-9,y+44)+ln(x,y+30,x+9,y+44)+"".join(yz(x,y+58+13*i,q,10.5) for i,q in enumerate(a))
    s=dk(170,6,300,339)+yz(320,22,"Kampüs Dayanışma Ağı",11,1)
    for i,k in enumerate(K): s+=f'<ellipse cx="320" cy="{44+i*31}" rx="112" ry="13" fill="#f3f3f3" stroke="#333"/>'+yz(320,48+i*31,k,10.5)
    for i in (1,4,5,7): s+=ln(70,110,208,44+i*31,0,"#888")
    for i in (0,3,9): s+=ln(70,238,208,44+i*31,1,"#888")
    for i in (6,7,8): s+=ln(572,190,432,44+i*31,0,"#888")
    return svg(640,352,s+kisi(56,90,["Talep açan","öğrenci"])+kisi(56,218,["Destekçi","öğrenci"])+kisi(586,170,["Yönetici,","inceleyen"]))
def modul():
    s=""; L=[("Arayüz",["Konsol menüsü","Grafik arayüz"]),("Uygulama",["Kontrol birimi","Aday listesi ve teklif","Geri bildirim"]),("Karar",["Öznitelik çıkarma","Uyum Ağı ve Anlam Ağı","Eğitim ve model seçimi"]),("Donanım",["x86 Assembly","KDA-S benzetimi","L1 ön bellek"]),("Veri",["Heap, hash, ağaç, graf","Yığın, kuyruk, listeler",".bin kalıcılığı"])]
    for i,(a,b) in enumerate(L):
        y=6+i*56; s+=dk(4,y,560,42,"#f7f7f7")+yz(12,y+25,a,11,1,"start"); w=(470-10*(len(b)-1))/len(b)
        for k,q in enumerate(b): s+=dk(86+k*(w+10),y+7,w,28,"#e6e6e6" if q in("Uyum Ağı ve Anlam Ağı","KDA-S benzetimi") else "#fff")+yz(86+k*(w+10)+w/2,y+25,q,10.5)
        if i<4: s+=ok((320,y+42),(320,y+55))
    s+=dk(586,6,52,266)+"".join(yz(612,y,q,10.5,1) for y,q in ((132,"Testler"),(148,"ve"),(164,"ölçüm")))
    for i in range(5): s+=ok((586,27+i*56),(566,27+i*56),kes=1)
    return svg(642,280,s)
def sira():
    A=["Arayüz","Kontrol","Aday listesi","Graf","Uyum Ağı","KDA-S"]; X=[45+i*110 for i in range(6)]; s=""
    for x,a in zip(X,A): s+=dk(x-42,4,84,24,"#eee")+yz(x,20,a,11,1)+ln(x,28,x,416,1,"#999")
    M=[(0,1,"eşleştir"),(1,2,"tepedeki talep"),(2,3,"kaynak bina"),(3,2,"256 uzaklık",1),(2,2,"Boole, sınırlar, girdiler"),(2,1,"uygun adaylar",1),(1,4,"adaylar"),(4,5,"tanımlayıcı, girdi, ağırlık"),(5,4,"int32 sonuçlar",1),(4,1,"puanlar",1),(1,0,"teklif, gerekçe, rota",1)]
    y=48
    for m in M:
        a,b,t=m[:3]; k=len(m)>3
        if a==b: s+=ok((X[a],y-6),(X[a]+26,y-6),(X[a]+26,y+8),(X[a]+2,y+8))+yz(X[a]+31,y+4,t,10,0,"start"); y+=44
        else:
            cx=(X[a]+X[b])/2; s+=ok((X[a],y),(X[b]+(-2 if b>a else 2),y),kes=k)
            if t.startswith("tanım"): s+=yz(cx,y-15,"tanımlayıcı,",10)+yz(cx,y-4,"girdi, ağırlık",10)
            else: s+=yz(cx,y-4,t,10)
            y+=30 if t!="öznitelik çıkar" else 34
    return svg(640,422,s)
def graf():
    P=dict(B0=(70,110),B1=(230,30),B2=(230,110),B4=(230,190),B3=(390,110)); E=[("B0","B1","40 m",0,(140,60)),("B1","B3","50 m",0,(322,60)),("B0","B2","120 m",1,(150,104)),("B2","B3","170 m",1,(310,104)),("B0","B4","160 m",1,(140,168)),("B4","B3","100 m",1,(322,168))]; s=""
    for a,b,t,e,(x,y) in E: s+=f'<line x1="{P[a][0]}" y1="{P[a][1]}" x2="{P[b][0]}" y2="{P[b][1]}" stroke="#333" stroke-width="{2.4 if e else 1.2}"{"" if e else " stroke-dasharray=\"5,4\""}/>'+f'<rect x="{x-20}" y="{y-11}" width="40" height="14" fill="#fff"/>'+yz(x,y,t,10.5)
    for k,(x,y) in P.items(): s+=f'<circle cx="{x}" cy="{y}" r="18" fill="{"#d9d9d9" if k in("B0","B3") else "#fff"}" stroke="#333"/>'+yz(x,y+4,k,11,1)
    s+=f'<line x1="450" y1="80" x2="490" y2="80" stroke="#333" stroke-width="2.4"/>'+yz(498,84,"Engelsiz yol",11,0,"start")+ln(450,106,490,106,1)+yz(498,110,"Merdivenli yol",11,0,"start")+yz(450,140,"Kaynak B0, hedef B3",11,0,"start")
    return svg(620,222,s)
def ag():
    s=yz(110,14,"32 girdi",11,1)+yz(330,14,"32 gizli nöron (ReLU)",11,1)+yz(530,14,"Çıkış",11,1); G=["Mesafe","Ortak saat","Sınav (D)","Kabul oranı","⋮","Kişi geçmişi"]
    I=[36+i*34 for i in range(6)]; H=[30+i*25 for i in range(8)]
    for a in I:
        if a!=I[4]:
            for b in [h for h in H if h!=H[6]]: s+=ln(119,a,322,b,0,"#c4c4c4")
    for b in H:
        if b!=H[6]: s+=ln(338,b,519,84,0,"#a5a5a5")+ln(338,b,519,152,0,"#a5a5a5")
    for g,a in zip(G,I): s+=(yz(110,a+5,"⋮",15) if g=="⋮" else f'<circle cx="110" cy="{a}" r="8" fill="#fff" stroke="#333"/>'+yz(94,a+4,g,10.5,0,"end"))
    for b in H: s+=yz(330,b+5,"⋮",15) if b==H[6] else f'<circle cx="330" cy="{b}" r="8" fill="#d9d9d9" stroke="#333"/>'
    for y,q in ((84,"P(kabul)"),(152,"P(tamam | kabul)")): s+=f'<circle cx="530" cy="{y}" r="12" fill="#444" stroke="#333"/>'+yz(548,y+4,q,10.5,0,"start")
    s+=yz(548,122,"uyum = çarpım",10.5,1,"start")
    return svg(650,250,s+yz(220,240,"1.024 ağırlık + 32 bias",10.5)+yz(430,240,"64 ağırlık + 2 bias",10.5))
def pencere(w,h,t,s): return dk(2,2,w-4,h-4)+dk(2,2,w-4,24,"#e6e6e6")+yz(12,18,t,11,1,"start")+s
def dg(x,y,w,t,g=0): return dk(x,y,w,20,"#444" if g else "#fff",q=3)+yz(x+w/2,y+14,t,10.5,0,"middle","#fff" if g else "#111")
def ekran0():
    s=dk(16,38,470,54,"#fafafa",q=4)+yz(28,60,"Yarın sınavım var, kütüphanedeyim, veri yapıları notu lazım",11.5,0,"start")+dg(500,54,124,"Anla",1)
    s+=dk(16,104,608,112,"#fafafa",q=4)+yz(28,122,"Yapay zekanın anladığı",11,1,"start")
    for i,(a,b,c) in enumerate([("Ne lazım","Ders notu","güven yüzdesi"),("Aciliyet","Acil","güven yüzdesi"),("Bina","Kütüphane","emin değilse sarı")]):
        y=140+i*26; s+=yz(28,y+14,a,10.5,1,"start")+yz(120,y+14,b,10.5,0,"start")+yz(540,y+14,c,10,0,"end")+dg(552,y,28,"◀")+dg(586,y,28,"▶")
    return svg(640,258,pencere(640,258,"Yardım İste",s+dg(450,226,174,"Talebi Aç, Kişiyi Bul",1)))
def ekran1():
    s=yz(16,46,"Talep #17  •  Mentörlük  •  Aciliyet 12  •  Bina 45  •  3 gündür bekliyor",11,0,"start")
    C=[("Teklif gönderildi","Uyum: yüksek",["900 m uzakta","6 ortak saat","Geçmiş kabulü yüksek"]),("2. sıra","Uyum: yüksek",["180 m uzakta","4 ortak saat","1 aktif görevi var"]),("3. sıra","Uyum: orta",["260 m uzakta","5 ortak saat","Yeni gönüllü"])]
    for i,(a,b,l) in enumerate(C):
        x=16+i*204; s+=dk(x,58,192,136,"#fafafa",q=4)+yz(x+10,76,a,11.5,1,"start")+yz(x+182,76,b,10.5,0,"end")
        for k,q in enumerate(l): s+=yz(x+12,98+k*18,"• "+q,10.5,0,"start")
        s+=dg(x+8,164,46,"Rota")+(yz(x+182,178,"cevabı bekleniyor",10,0,"end") if i==0 else "")
    return svg(640,248,pencere(640,248,"Eşleştirme Ayrıntısı",s+yz(16,218,"Elenenler: 1 yetkinlik, 1 sınav ve farklı bölge",10.5,0,"start")))
def ekran4():
    s=yz(16,48,"Öğrenci #1298",12,1,"start")+dg(330,34,80,"İşlerim",1)+dg(416,34,80,"Profilim")+dg(520,34,104,"Çıkış Yap")
    s+=dk(16,62,608,76,"#fafafa",q=4)+yz(28,80,"Sana bir teklif geldi",11,1,"start")+yz(28,100,"Ders Notu  •  Kütüphane  •  İsteyen: #1001  •  190 m",10.5,0,"start")+yz(28,124,"Seni yapay zeka seçti.",10,0,"start")
    s+=dg(388,110,60,"Rota")+dg(456,110,80,"Kabul Et",1)+dg(544,110,70,"Reddet")
    for x,a,b in ((16,"Yapay zekanın sana uygun bulduğu işler","#12  Mentörlük  •  uyum yüksek  •  0 m  [Üstlen]"),(324,"Üstlendiğin yardımlar","#11  Ders Kitabı")): s+=dk(x,150,300,66,"#fafafa",q=4)+yz(x+12,168,a,11,1,"start")+yz(x+12,194,b,10.5,0,"start")
    s+=dg(424,180,46,"Rota")+dg(476,180,88,"Yardım Ettim",1)+dg(570,180,46,"Bırak")+dk(16,226,608,48,"#fafafa",q=4)+yz(28,243,"Taleplerin",11,1,"start")+yz(28,264,"#9  Mentörlük  •  #1007 yardım ettiğini bildirdi",10.5,0,"start")+dg(456,240,80,"Onayla",1)+dg(544,240,70,"Yarıda")
    return svg(640,290,pencere(640,290,"Hesabım",s))
def ekran5():
    s=dk(16,34,300,22,"#fff",q=3)+yz(26,49,"Ara: talep no, öğrenci no, tür veya bina",10,0,"start")+yz(330,49,"Arama: … sonuç",10.5,0,"start")+yz(624,49,"◀  1 / …  ▶",10.5,0,"end")
    for i,(a,b,c) in enumerate((("#12  Mentörlük  •  Kütüphane","Teklif #1424 numarada","Üstlen"),("#15  Ders Kitabı  •  Yurtlar","Yapay zeka bunu sana gönderdi","Kabul Et"),("#18  Lab Malzemesi  •  Mühendislik","Uygun kişi aranıyor","Üstlen"),("#21  Askıda Yemek  •  Yemekhane","#1305 yardım ediyor",""))):
        y=64+i*36; s+=dk(16,y,608,30,"#fafafa",q=4)+yz(28,y+19,a,10.5,1,"start")+yz(300,y+19,b,10.5,0,"start")+(dg(530,y+5,84,c,c=="Kabul Et") if c else "")
    return svg(640,220,pencere(640,220,"Talepler",s))
def ekran2():
    s=yz(16,46,"Gizli katman, iş 1/4   Aday: 4   Karo: 1/4   Çevrim: 6",11,0,"start")
    for r in range(8):
        for c in range(8): s+=dk(60+c*30,60+r*22,26,18,"#8c8c8c" if 2<=r+c<=5 else "#fff")
        s+=ok((36,69+r*22),(58,69+r*22))
    s+=dk(330,60,290,92,"#fafafa")+yz(342,78,"Seçilen PE: 2. satır, 3. sütun",11,1,"start")
    for i,q in enumerate(["Ağırlık (sabit)","Soldan gelen girdi","Üstten gelen toplam","Alta verilen toplam"]): s+=yz(342,96+i*15,q,10.5,0,"start")+yz(606,96+i*15,"…",11,0,"end")
    s+=dk(330,160,290,42,"#fafafa")+yz(342,177,"KDA-S ve C++ karşılaştırması",11,1,"start")+yz(342,194,"Son çevrimde yapılacak",10.5,0,"start")
    return svg(640,268,pencere(640,268,"KDA-S ekranı",s+dg(330,212,90,"Başa dön")+dg(428,212,100,"Sonraki çevrim",1)+dg(536,212,84,"Sona git")+yz(180,254,"Koyu hücreler bu çevrimde çalışan PE'lerdir",10)))
def ekran3():
    s=dk(16,38,372,150,"#fafafa")+yz(28,56,"Kişilerin puanı nasıl değişti?",11,1,"start"); R=[("Kişi","Sonuçları","Önceki → şimdiki"),("A","3 iş tamamladı","puan yükselir"),("B","1 öneriyi reddetti","puan düşer"),("C","1 kabul, 1 yarıda","puan az değişir")]
    for i,q in enumerate(R):
        if i: s+=ln(28,64+i*28,376,64+i*28,0,"#ccc")
        for x,v in zip((28,90,250),q): s+=yz(x,82+i*28,v,10.5,i==0,"start")
    s+=dk(400,38,224,150,"#fafafa")+yz(412,56,"Model",11,1,"start")
    for i,(a,b) in enumerate([("Uyum Ağı","32 → 32 → 2"),("Anlam Ağı","2048 → 32 → 21"),("Sürüm","…"),("Kayıtlı sonuç","…"),("int8 ağırlıklar","…")]): s+=yz(412,80+i*21,a,10.5,0,"start")+yz(612,80+i*21,b,10.5,0,"end")
    return svg(640,236,pencere(640,236,"Öğrenme ve model",s+yz(16,214,"Yeniden eğitim (isteğe bağlı)",10.5,0,"start")+dg(370,200,110,"Yeniden eğit")+dg(490,200,134,"Önceki sürüme dön")))
def ogrenme():
    import math
    V=[(250,48.3,51.9,55.1),(1000,53.5,57.2,59.4),(4000,60.2,61.2,61.8),(16000,61.9,62.2,62.6),(46254,62.5,62.8,63.0)]; X=lambda n:70+(math.log10(n)-math.log10(250))*225; Y=lambda v:190-(v-45)*8.5; s=""
    for g in (45,50,55,60,65): s+=ln(56,Y(g),600,Y(g),0,"#ddd")+yz(50,Y(g)+4,f"%{g}",10.5,0,"end")
    s+=f'<polyline points="{" ".join(f"{X(n):.1f},{Y(m):.1f}" for n,a,m,b in V)}" fill="none" stroke="#333" stroke-width="2"/>'
    for n,a,m,b in V: s+=ln(X(n),Y(a),X(n),Y(b))+ln(X(n)-4,Y(a),X(n)+4,Y(a))+ln(X(n)-4,Y(b),X(n)+4,Y(b))+f'<circle cx="{X(n)}" cy="{Y(m)}" r="4" fill="#333"/>'+yz(X(n),206,f"{n:,}".replace(",","."),10.5)+yz(X(n)+8,Y(m)+15,"%"+f"{m:.1f}".replace(".",","),10.5,1,"start")
    return svg(640,230,s+yz(330,224,"Eğitim örneği sayısı (logaritmik ölçek)",10.5))
def duyarlilik():
    V=[("Temel kurallar",41.1,52.5,61.7,72.1),("Tolerans 3 kat",40.7,57.1,63.1,75.1),("Tolerans yarı",40.3,40.6,55.5,68.0),("Kişilik farkı yarı",41.0,44.4,57.6,65.1),("Kişilik farkı 2 kat",39.1,67.3,70.9,83.5),("Görev etkisi 2 kat",40.4,48.4,60.2,71.7),("Daha rastgele",33.1,35.1,42.2,49.8)]; X=lambda v:130+(v-30)*8.6; s=""
    for g in range(30,81,10): s+=ln(X(g),24,X(g),212,0,"#ddd")+yz(X(g),226,f"%{g}",10.5)
    m=[lambda x,y:f'<circle cx="{x}" cy="{y}" r="5" fill="#fff" stroke="#333"/>',lambda x,y:f'<rect x="{x-4.5}" y="{y-4.5}" width="9" height="9" fill="#bbb" stroke="#333"/>',lambda x,y:f'<circle cx="{x}" cy="{y}" r="5.5" fill="#222"/>',lambda x,y:ln(x,y-8,x,y+8)]
    for i,(a,*v) in enumerate(V):
        y=38+i*27; s+=yz(122,y+4,a,10.5,0,"end")+ln(X(v[0]),y,X(v[3]),y,0,"#aaa")+"".join(m[k](X(q),y) for k,q in enumerate(v))
    for k,(x,a) in enumerate([(140,"En yakın"),(240,"Geçmiş oranı"),(360,"Uyum Ağı"),(460,"Üst sınır")]): s+=m[k](x,10)+yz(x+10,14,a,10.5,0,"start")
    return svg(640,232,s)
CIZ=dict(surec=(surec,"Mevcut süreç ile yeni sistemin karşılaştırılması"),kullanim=(kullanim,"Kullanım senaryoları"),modul=(modul,"Yazılım katmanları ve modüller"),sira=(sira,"Eşleştirme işleminin sırası"),graf=(graf,"Örnek kampüs grafı"),ag=(ag,"Uyum Ağı'nın yapısı (girdilerin bir bölümü gösterilmiştir)"),ekran0=(ekran0,"Yardım İste ekranı taslağı"),ekran1=(ekran1,"Eşleştirme Ayrıntısı ekranı taslağı"),ekran4=(ekran4,"Hesabım ekranı taslağı, İşlerim sekmesi"),ekran5=(ekran5,"Talepler ekranı taslağı"),ekran2=(ekran2,"KDA-S ekranı taslağı"),ekran3=(ekran3,"Model ekranı taslağı"),ogrenme=(ogrenme,"Eğitim örneği sayısının ilk öneri başarısına etkisi"),duyarlilik=(duyarlilik,"Varsayımlar değiştiğinde yöntemlerin ilk öneri başarısı"))
SEK={"Aralık/Ocak":(takvim,"Proje takvimi ve karar kapısı"),"D-1..D-3":(is_sira,"İşlerin bağımlılık sırası")," Talep ──►":(mimari,"Sistem mimarisi ve karar akışı"),"         ONER":(durum,"Talebin durum geçişleri")}
TAB={("1.1.1.1.",1):"İncelenen Belgeler",("1.1.1.3.",1):"Paydaşlar ve Görüşme Konuları",("1.1.4.",1):"Sistemin Girdi ve Çıktıları",("1.2.",1):"Problemler ve İyileştirmeler",("1.4.1.",1):"Rollere Göre Emek Dağılımı",("1.4.2.",1):"Malzeme ve Ekipman Listesi",("1.5.1.1.",1):"İşlevsel Kalite Ölçütleri",("1.6.1.1.",1):"Risk Listesi",("1.6.1.2.",1):"Risk Matrisi",("1.6.3.",1):"Güvenlik Tehditleri ve Önlemler",("1.7.1.1.",1):"İlgili Düzenlemeler",("1.7.1.3.",1):"Saklanacak Kanıtlar",("2.1.",1):"Proje Hedefleri",("2.1.1.4.",1):"Gereksinim İzlenebilirlik Tablosu",("2.2.1.1.",1):"Mevcut Süreç ile Yeni Sistemin İşlevleri",("2.2.2.",1):"Onay İstenecek Konular",("2.4.1.",1):"Problemlerin Doğrulanması",("2.4.4.",1):"Mimari Seçeneklerin Ağırlıklı Puanları",("2.4.5.",1):"Geliştirme Yöntemlerinin Ağırlıklı Puanları",("2.4.7.",1):"Seçimi Etkileyen Riskler",("2.5.1.1.",1):"Yineleme Planı",("2.5.1.2.",1):"Fizibilite Özeti",("3.1.1.",1):"Önceki Tasarımdan Farklı Ele Alınacak Noktalar",("3.1.1.3.",1):"Kaynak Kod Dizinleri",("3.1.1.4.",1):"Test Listesi",("3.2.",1):"x86 ile KDA-S Arasındaki Görev Paylaşımı",("3.3.",1):"Assembly Yordamları",("3.3.2.",1):"F Fonksiyonunun Karnaugh Haritası",("3.4.",1):"Veri Yapıları ve İşlem Maliyetleri",("3.4.4.",1):"Uyum Ağı Özniteliklerinin Ölçekleri",("3.5.1.",1):"KDA-S Temel Özellikleri",("3.5.2.",1):"İş Tanımlayıcısının Alanları",("3.5.3.",1):"KDA-S Çevrim Sayıları",("3.6.1.",1):"Uyum Ağı Özellikleri",("3.6.5.",1):"Tasarımın Derslerle İlişkisi",("3.6.6.1.",1):"Sanal Kampüs Varsayımları",("3.7.1.",1):"Arayüz Ekranları",("4.0.",1):"Gerçekleştirme Adımları",("4.1.1.",1):"Geçiş Aşamaları",("4.1.2.",1):"Uygunluk Test Grupları",("5.1.",1):"İzlenecek Göstergeler",("5.2.",1):"Hedeflerin Değerlendirilmesi",("6.1.5.",1):"Olası Darboğazlar",("6.4.7.",1):"Teknik Borçlar",("6.7.1.",1):"Kullanılan Araçlar ve Lisansları",("6.8.1.",1):"Değişiklik ve Belge Eşlemesi",("6.8.5.",1):"Sorun Giderme",("7.1.3.",1):"Yükseltme Durumları",("7.2.2.",1):"Kalite Kapıları",("7.2.4.",1):"Kalite Ölçütleri",("7.2.5.",1):"Hata Önem Dereceleri",("3.2.1.",1):"32 Bitlik Paketin Alanları",("3.2.1.",2):"Eşleştirme Bayraklarının Hesaplanması",("3.2.2.",1):"Eklenen Komutlar",("3.2.2.",2):"`.bin` Sürüm 2 Dosya Yapısı",("3.6.6.3.",1):"Kabul Olasılığını Etkileyen Kurallar",("3.6.6.3.",2):"Tamamlama Olasılığını Etkileyen Kurallar"}
KIS={"kda-s","kda-32","risc","cisc","cisc'ten","mym203","mym205","l1","boole","karnaugh","int8","eax","avl","bst","mux/demux","x86","dijkstra","bfs","assembly","agile"}
def baslik(s):
    s=re.sub(r"\s*\(.*?\)","",s).replace("I","ı").replace("İ","i").lower(); w=[]
    for i,k in enumerate(s.split()):
        c=k.strip(",:"); w.append(k.upper() if c in {"kda-s","kda-32","risc","cisc","l1","avl","bst","mux/demux","mym203","mym205","bfs"} else k.replace("cisc'ten","CISC'ten") if "cisc'" in k else k if c in {"ve","veya","ile","için","x","x86"} and i else {"i":"İ"}.get(k[0],k[0].upper())+k[1:])
    return " ".join(w)
def ic(s):
    P=s.split("`"); o=""
    for i,p in enumerate(P):
        p=html.escape(p,quote=False); o+=f"<code>{p}</code>" if i%2 else re.sub(r"\*\*(.+?)\*\*",r"<strong>\1</strong>",p)
    return o
def cevir(md):
    L=md.splitlines(); o=[]; i=0; no=""; ad=""; bol="1"; nt={}; ns={}; ic_say={}; T=[]; S=[]
    def sekil(fn,a):
        ns[bol]=ns.get(bol,0)+1; k=f"Şekil {bol}.{ns[bol]}: {a}"; S.append(k); o.append(f"<figure>{fn()}<figcaption>{k}</figcaption></figure>")
    while i<len(L):
        l=L[i]
        if m:=re.match(r"(#+) (\d[\d.]*) (.*)",l):
            no,ad=m[2],m[3]; bol=no[0]; d=len([x for x in no.strip(".").split(".") if x!="0"]); h=min(d,4)
            o.append(f'<h{h} class="tpl-h tpl-step-{h-1}"><span class="h-num">{no}</span><span class="h-title">{ic(ad)}</span></h{h}>')
        elif l.startswith("```"):
            j=i+1
            while not L[j].startswith("```"): j+=1
            g=L[i+1:j]; k=next((k for k in SEK if g[0].startswith(k)),None)
            sekil(*SEK[k]) if k else o.append("<pre>"+html.escape("\n".join(g))+"</pre>"); i=j
        elif l.startswith("@@RESIM "):
            dosya,ad2=l[8:].split("|"); v=base64.b64encode((D/"rapor_gorsel"/(dosya+".png")).read_bytes()).decode()
            sekil(lambda:f'<img src="data:image/png;base64,{v}">',ad2)
        elif l.startswith("@@SEKIL "): sekil(*CIZ[l.split()[1]])
        elif l.startswith("|"):
            j=i
            while j<len(L) and L[j].startswith("|"): j+=1
            R=[[c.strip().replace("\0","|") for c in r.replace("\\|","\0").strip()[1:-1].split("|")] for r in L[i:j]]
            ic_say[no]=ic_say.get(no,0)+1; c=TAB.get((no,ic_say[no]))
            if not c: c=re.sub(r"</?p>|</?strong>","",o.pop()) if o[-1].startswith("<p><strong>") and o[-1].endswith("</strong></p>") else baslik(ad)
            else: c=ic(c)
            nt[bol]=nt.get(bol,0)+1; k=f"Tablo {bol}.{nt[bol]}: {c}"; T.append(k)
            sag=[all(re.fullmatch(r"[*%\d.,×+−–∞-]+",r[q]) for r in R[2:]) for q in range(len(R[0]))]
            orta=no in ("1.6.1.2.","3.3.2.")
            tr=lambda r,e:"<tr>"+"".join(f"<{e}{' class=\"m\"' if orta and (sag[q] or no=='1.6.1.2.') else ' class=\"o\"' if sag[q] else ' class=\"n\"' if re.fullmatch(r'[A-Z]{1,2}-\d+( – [A-Z]{1,2}-\d+)?',c) else ''}>{re.sub(r'(?<=[.]) (?=[2-9][.] )','<br>',ic(c))}</{e}>" for q,c in enumerate(r))+"</tr>"
            kisa=" class=\"kisa\"" if j-i<=12 else ""
            o.append(f"<div{kisa}><p class=\"table-caption\">{k}</p><table><thead>{tr(R[0],'th')}</thead><tbody>{''.join(tr(r,'td') for r in R[2:])}</tbody></table></div>"); i=j-1
            if k.endswith("ortalama başarı olasılığı"): sekil(basari,"Destekçi seçme yöntemlerinin ilk öneri başarısı (sentetik veri)")
        elif re.match(r"(- |\d+\. )",l):
            e="ul" if l[0]=="-" else "ol"; q=[]
            while i<len(L) and (m:=re.match(r"(- |\d+\. )(.*)",L[i])): q.append(f"<li>{ic(m[2])}</li>"); i+=1
            o.append(f"<{e}>{''.join(q)}</{e}>"); i-=1
        elif l.strip() and not l.startswith(("# ",">")):
            o.append(f"<p>{ic(l)}</p>")
            if l.startswith("Girdi satırları birer çevrim"): sekil(dizi,"KDA-S sistolik dizisinde veri akışı")
        i+=1
    return "\n".join(o),T,S
CSS=(D/"rapor_stil.css").read_text(encoding="utf-8")
def uret(kaynak,ad,baslik_,duzenle=lambda m:m):
    b,T,S=cevir(duzenle((D/kaynak).read_text(encoding="utf-8"))); H=D/(ad+".html"); P=D/(ad+".pdf")
    H.write_text(f'<!DOCTYPE html><html lang="tr"><head><meta charset="utf-8"><title>{baslik_}</title><style>{CSS}</style></head><body><div class="doc-main-title">{baslik_.replace('i','İ').replace('ı','I').upper()}</div>{b}</body></html>',encoding="utf-8")
    tar=next(p for p in (r"C:\Program Files\Google\Chrome\Application\chrome.exe",r"C:\Program Files (x86)\Microsoft\Edge\Application\msedge.exe") if pathlib.Path(p).exists())
    P.unlink(missing_ok=True)
    with tempfile.TemporaryDirectory(ignore_cleanup_errors=True) as g: subprocess.run([tar,"--headless=new","--disable-gpu","--no-pdf-header-footer",f"--user-data-dir={g}",f"--print-to-pdf={P}",H.as_uri()],capture_output=True,timeout=90)
    print(ad,P.stat().st_size,"bayt",len(T),"tablo",len(S),"şekil"); return T,S
def analiz(md):
    md=md[md.index("## 1. PLANLAMA"):]
    return md.replace("## 1. PLANLAMA\n","## 1. PLANLAMA\n\nBu rapor, Hamza Tiryaki tarafından MYM203 Veri Yapıları ve MYM205 Bilgisayar Organizasyonu derslerinin ortak projesi için hazırlanmıştır. Proje, yapay zekalı, sistolik dizi hızlandırmalı ve veri tabansız bir kampüs dayanışma ve öğrenci yardımlaşma ağıdır.\n",1)
if __name__=="__main__":
    T,S=uret("sistem_analizi_v2.md",AD,"Sistem Analizi ve Tasarımı",analiz)
    uret("gerceklestirme_raporu.md","Kampus_Dayanisma_Agi_Gerceklestirme_ve_Test_Raporu","Gerçekleştirme ve Test Raporu")
    print("\n".join(T+S))
