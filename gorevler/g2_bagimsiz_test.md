# Gorev 2: KDA-S ve noron icin bagimsiz testler
Once `gorevler/ortak_kurallar.md`, `src/kda_s/sistolik.h`, `src/asm_cekirdek/noron_asm.h`, `test/test_ortak.h` ve `sistem_analizi_v2.md` icindeki 3.5 bolumunu (3.5.1-3.5.5) oku. Gerceklemeyi baskasi yaziyor; testleri YALNIZCA bu sozlesmelerden turet.
Olustur: `test/test_kda_s.cpp` (kendi main'i, basarisizlikta cikis kodu 1, son satir "test_kda_s -> Gecen: X, Kalan: Y"). Baska dosyaya dokunma.
Beklenen degerleri test icinde kendi naif int64 dongunle hesapla; MatrisCarp_CPP'yi de ayrica bu donguyle dogrula.
Kapsam:
1. 1000 rastgele is: yigin {1,8,32,64,255 ve rastgele}, giris 1..64, cikis 1..8, int8 tam aralik, bias'li ve bias'siz; cikti birebir.
2. Uc degerler: hepsi -128, hepsi 127, karisik; giris 64.
3. 3.5.4'teki 3x3 ornek: X=[[5,2,1],[3,4,2]], W=[[1,2,0],[3,-1,2],[0,4,1]] -> [[11,12,5],[15,10,10]].
4. Cevrim: BeklenenCevrim ile olcum().cevrim esit; Uyum Agi 16-8-1 icin yigin 1/8/32/64 toplam (16x8 + 8x1) = 62/83/155/251.
5. baslat + cevrimIlerle dongusu ile calistir ayni cikti ve cevrim; durum sirasi AGIRLIK_YUKLE, AKIT, BOSALT, BITTI (cok karoda ilk uc tekrarlanabilir; AKIT hic atlanmaz).
6. Ayni nesneyle art arda buyuk is sonra kucuk is: eski agirliklar sizmamali.
7. Tanimlayici: 0x00201008 cozumu (ag 0, katman 0, yigin 32, giris 16, cikis 8), gidis-donus, gecersiz ag/katman/yigin 0/giris 0/giris 65/cikis 0/cikis 9 -> dogru Hata; nullptr -> BOS_ISARETCI; is surerken ikinci baslat -> MESGUL ve ilk is bozulmaz; hatada cikti dizisine yazilmaz.
8. Olcum: karo, yuklemeCevrimi (8 x karo), yararliCarpTopla, doluluk (0,1].
9. NoronTopla ve OrtakSaat: 100000 rastgele ASM == CPP == naif; adet 0 ve negatif; uc degerler; agirlik/girdi dizisinin sonundan tasma okumasi yapilmadigini tam boyutlu heap tamponuyla dene.
