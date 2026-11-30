#pragma once
// Amac: Tek yonlu, cift yonlu ve dairesel bagli liste yapilari

#include <cstdio>
#include <vector>
#include "paket.h"

// Tek yonlu bagli liste dugumu (Aktif destek ilanlari icin)
struct TekDugum {
    unsigned kimlik;
    unsigned paket;
    TekDugum* sonraki;

    TekDugum(unsigned k = 0, unsigned p = 0, TekDugum* s = nullptr)
        : kimlik(k), paket(p), sonraki(s) {}
};

// Aktif ilanlari tutan Tek Yonlu Bagli Liste (Singly Linked List) sinifi
class TekYonluListe {
public:
    TekDugum* bas = nullptr;

    TekYonluListe() = default;

    // Yuzeysel kopyalamayi (double-free riskini) engelle
    TekYonluListe(const TekYonluListe&) = delete;
    TekYonluListe& operator=(const TekYonluListe&) = delete;

    // Listenin bos olup olmadigini dondurur — O(1)
    bool BosMu() const {
        return bas == nullptr;
    }

    // Listedeki toplam dugum sayisini dondurur — O(N)
    int Boyut() const {
        int sayac = 0;
        const TekDugum* gecici = bas;
        while (gecici != nullptr) {
            ++sayac;
            gecici = gecici->sonraki;
        }
        return sayac;
    }

    // Yeni dugumu listenin en basina ekler — O(1)
    void EkleBasa(unsigned kimlik, unsigned paket) {
        bas = new TekDugum(kimlik, paket, bas);
    }

    // Liste bossa basa, degilse son dugumu bulup ucuna ekler — O(N)
    void EkleSona(unsigned kimlik, unsigned paket) {
        TekDugum* yeni = new TekDugum(kimlik, paket, nullptr);
        if (bas == nullptr) {
            bas = yeni;
            return;
        }

        TekDugum* gecici = bas;
        while (gecici->sonraki != nullptr) {
            gecici = gecici->sonraki;
        }
        gecici->sonraki = yeni;
    }

    // Verilen kimlige sahip dugumu listeden koparip bellekten siler — O(N)
    // Bos liste, bastaki dugum, ortadaki dugum, sondaki dugum ve olmayan kimlik durumlarini yonetir.
    bool Sil(unsigned kimlik) {
        TekDugum* simdiki = bas;
        TekDugum* onceki = nullptr;

        while (simdiki != nullptr) {
            if (simdiki->kimlik == kimlik) {
                if (onceki == nullptr) {
                    // Bastaki dugum siliniyor
                    bas = simdiki->sonraki;
                } else {
                    // Ortadaki veya sondaki dugum siliniyor
                    onceki->sonraki = simdiki->sonraki;
                }
                delete simdiki;
                return true;
            }
            onceki = simdiki;
            simdiki = simdiki->sonraki;
        }
        return false;
    }

    // Kimligi listede arar; bulursa paket referansina yazip true, bulamazsa false dondurur — O(N)
    bool Ara(unsigned kimlik, unsigned& paket) const {
        const TekDugum* gecici = bas;
        while (gecici != nullptr) {
            if (gecici->kimlik == kimlik) {
                paket = gecici->paket;
                return true;
            }
            gecici = gecici->sonraki;
        }
        return false;
    }

    // Listedeki aktif ilanlari bastan sona sirayla konsola yazdirir — O(N)
    void Yazdir() const {
        if (bas == nullptr) {
            printf("  [Aktif ilan listesi bos]\n");
            return;
        }

        const TekDugum* gecici = bas;
        while (gecici != nullptr) {
            unsigned p = gecici->paket;
            printf("  -> Ilan #%u | Paket: 0x%08X (Kat:%u, Acil:%u, Bina:%u, Donem:%u, Bayrak:0x%02X)\n",
                gecici->kimlik, p, Kategori(p), Aciliyet(p), Bina(p), Donem(p), Bayrak(p));
            gecici = gecici->sonraki;
        }
    }

    // Yikici (Destructor): Tum dugumleri dolasarak delete ile bellekten serbest birakir — O(N)
    ~TekYonluListe() {
        TekDugum* simdiki = bas;
        while (simdiki != nullptr) {
            TekDugum* silinecek = simdiki;
            simdiki = simdiki->sonraki;
            delete silinecek;
        }
        bas = nullptr;
    }
};

// Cift yonlu bagli liste dugumu (Gecmis eslesme / islem tarihcesi icin)
struct CiftDugum {
    unsigned kayitId;
    unsigned paket;
    CiftDugum* onceki;
    CiftDugum* sonraki;

    CiftDugum(unsigned id = 0, unsigned p = 0, CiftDugum* o = nullptr, CiftDugum* s = nullptr)
        : kayitId(id), paket(p), onceki(o), sonraki(s) {}
};

// Ileri ve geri gezinmeyi destekleyen Cift Yonlu Bagli Liste (Doubly Linked List) sinifi
class CiftYonluListe {
public:
    CiftDugum* bas = nullptr;
    CiftDugum* son = nullptr;

    CiftYonluListe() = default;

    // Yuzeysel kopyalamayi (double-free riskini) engelle
    CiftYonluListe(const CiftYonluListe&) = delete;
    CiftYonluListe& operator=(const CiftYonluListe&) = delete;

    // Listenin bos olup olmadigini dondurur — O(1)
    bool BosMu() const {
        return bas == nullptr;
    }

    // Listenin sonuna yeni dugum ekler; bos ve dolu durumlarda tum (bas, son, onceki, sonraki) baglantilarini kurar — O(1)
    void EkleSona(unsigned kayitId, unsigned paket) {
        CiftDugum* yeni = new CiftDugum(kayitId, paket, son, nullptr);
        if (bas == nullptr) {
            bas = yeni;
            son = yeni;
        } else {
            son->sonraki = yeni;
            son = yeni;
        }
    }

    // Verilen kayitId'ye sahip dugumu listeden koparip delete ile siler — O(N)
    // Bos liste, tek dugum, bas, orta, son dugum ve olmayan kayit durumlarinin tamamini yonetir.
    bool Sil(unsigned kayitId) {
        CiftDugum* simdiki = bas;
        while (simdiki != nullptr) {
            if (simdiki->kayitId == kayitId) {
                if (simdiki->onceki != nullptr) {
                    simdiki->onceki->sonraki = simdiki->sonraki;
                } else {
                    // Silinen dugum bastaydi
                    bas = simdiki->sonraki;
                }

                if (simdiki->sonraki != nullptr) {
                    simdiki->sonraki->onceki = simdiki->onceki;
                } else {
                    // Silinen dugum sondaydi
                    son = simdiki->onceki;
                }

                delete simdiki;
                return true;
            }
            simdiki = simdiki->sonraki;
        }
        return false;
    }

    // bas'tan baslayip sonraki isaretcileriyle son'a kadar giderek kayitId listesini dondurur — O(N)
    std::vector<unsigned> IleriGez() const {
        std::vector<unsigned> sonuc;
        const CiftDugum* gecici = bas;
        while (gecici != nullptr) {
            sonuc.push_back(gecici->kayitId);
            gecici = gecici->sonraki;
        }
        return sonuc;
    }

    // son'dan baslayip onceki isaretcileriyle bas'a kadar giderek kayitId listesini dondurur — O(N)
    std::vector<unsigned> GeriGez() const {
        std::vector<unsigned> sonuc;
        const CiftDugum* gecici = son;
        while (gecici != nullptr) {
            sonuc.push_back(gecici->kayitId);
            gecici = gecici->onceki;
        }
        return sonuc;
    }

    // Yikici (Destructor): Tum dugumleri delete ile bellekten serbest birakir — O(N)
    ~CiftYonluListe() {
        CiftDugum* simdiki = bas;
        while (simdiki != nullptr) {
            CiftDugum* silinecek = simdiki;
            simdiki = simdiki->sonraki;
            delete silinecek;
        }
        bas = nullptr;
        son = nullptr;
    }
};

