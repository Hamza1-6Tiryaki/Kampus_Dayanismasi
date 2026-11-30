#pragma once
// Amac: Tek yonlu, cift yonlu ve dairesel bagli liste yapilari

#include <cstdio>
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
