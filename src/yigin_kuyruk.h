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
