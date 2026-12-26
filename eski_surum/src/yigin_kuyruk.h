#pragma once
// Amac: Geri alma islemleri icin Stack (LIFO) ve bekleme sirasi icin Dairesel Queue (FIFO)

#include <cstdio>

// Geri alinabilecek her bir islemin ozet kaydi
struct IslemKaydi {
    int islemTuru;
    unsigned talepPaketi;
    unsigned ogrNo;

    IslemKaydi(int tur = 0, unsigned paket = 0, unsigned no = 0)
        : islemTuru(tur), talepPaketi(paket), ogrNo(no) {}
};

// Sabit kapasiteli dizi tabanli Geri Alma Yigini (Stack - LIFO)
class IslemYigini {
public:
    static const int KAPASITE = 64;

private:
    IslemKaydi veri[KAPASITE];
    int ust;

public:
    IslemYigini() : ust(-1) {}

    // Yiginin bos olup olmadigini kontrol eder — O(1)
    bool BosMu() const {
        return ust == -1;
    }

    // Yiginin kapasitesinin dolup dolmadigini kontrol eder — O(1)
    bool DoluMu() const {
        return ust == KAPASITE - 1;
    }

    // Mevcut eleman sayisini dondurur — O(1)
    int Boyut() const {
        return ust + 1;
    }

    // Yiginin en ustune yeni islem kaydi ekler — O(1)
    bool Push(const IslemKaydi& kayit) {
        if (DoluMu()) {
            printf("Uyari: Geri alma yigini (Stack) dolu!\n");
            return false;
        }
        veri[++ust] = kayit;
        return true;
    }

    // En ustteki islem kaydini cikarip cikti referansina yazar — O(1)
    bool Pop(IslemKaydi& cikti) {
        if (BosMu()) {
            return false;
        }
        cikti = veri[ust--];
        return true;
    }

    // En ustteki islem kaydini silmeden cikti referansina kopyalar — O(1)
    bool Tepe(IslemKaydi& cikti) const {
        if (BosMu()) {
            return false;
        }
        cikti = veri[ust];
        return true;
    }
};

// Sabit/Sablon kapasiteli Dairesel Kuyruk (Circular Queue - FIFO)
// Varsayilan KAPASITE = 32; birim testlerde DaireselKuyruk<4> ile wrap-around kolayca sinanabilir.
template <int KAPASITE = 32>
class DaireselKuyruk {
private:
    unsigned veri[KAPASITE] = {};
    int bas = 0;
    int son = 0;
    int adet = 0;

public:
    DaireselKuyruk() = default;

    // Kuyrugun bos olup olmadigini dondurur — O(1)
    bool BosMu() const {
        return adet == 0;
    }

    // Kuyrugun tamamen dolup dolmadigini dondurur — O(1)
    bool DoluMu() const {
        return adet == KAPASITE;
    }

    // Kuyruktaki mevcut eleman sayisini dondurur — O(1)
    int Boyut() const {
        return adet;
    }

    // Kuyrugun sonuna eleman ekler (moduler aritmetik ile dairesel ilerler) — O(1)
    bool Ekle(unsigned x) {
        if (DoluMu()) {
            return false;
        }
        veri[son] = x;
        son = (son + 1) % KAPASITE;
        ++adet;
        return true;
    }

    // Kuyrugun basindan eleman cikarir (moduler aritmetik ile dairesel ilerler) — O(1)
    bool Cikar(unsigned& x) {
        if (BosMu()) {
            return false;
        }
        x = veri[bas];
        bas = (bas + 1) % KAPASITE;
        --adet;
        return true;
    }

    // Kuyrugun basindaki elemani silmeden kopyalar — O(1)
    bool On(unsigned& x) const {
        if (BosMu()) {
            return false;
        }
        x = veri[bas];
        return true;
    }
};

