#pragma once
// Amac: Ogrenci profilleri icin ayrik zincirlemeli (separate chaining) Hash tablosu

// Zincirdeki her bir ogrenci kaydini temsil eden bagli liste dugumu
struct HashDugum {
    unsigned ogrNo;
    unsigned paket;
    HashDugum* sonraki;

    HashDugum(unsigned no = 0, unsigned p = 0, HashDugum* s = nullptr)
        : ogrNo(no), paket(p), sonraki(s) {}
};

// Asal boyutlu (N = 101) zincirlemeli Hash Tablosu sinifi
class HashTablosu {
public:
    static const int N = 101;
    HashDugum* kova[N] = {};

    HashTablosu() = default;

    // Yuzeysel kopyalamayi (double-free riskini) engelle
    HashTablosu(const HashTablosu&) = delete;
    HashTablosu& operator=(const HashTablosu&) = delete;

    // Hash fonksiyonu: Ogrenci numarasinin asal tablo boyutuna gore modunu alir — O(1)
    int HashIndis(unsigned no) const {
        return static_cast<int>(no % static_cast<unsigned>(N));
    }

    // Ekle / Guncelle: Numara zaten varsa paketi gunceller, yoksa kovanin basina ekler — Ortalama O(1)
    void Ekle(unsigned no, unsigned paket) {
        int indis = HashIndis(no);
        HashDugum* gecici = kova[indis];

        while (gecici != nullptr) {
            if (gecici->ogrNo == no) {
                gecici->paket = paket; // Mevcut ogrencinin paketini guncelle
                return;
            }
            gecici = gecici->sonraki;
        }

        // Bulunamadiysa zincirin basina yeni dugum ekle
        kova[indis] = new HashDugum(no, paket, kova[indis]);
    }

    // Bul: Ogrenci numarasini kovadaki zincirde arar, bulursa paketi referansa yazar — Ortalama O(1)
    bool Bul(unsigned no, unsigned& paket) const {
        int indis = HashIndis(no);
        const HashDugum* gecici = kova[indis];

        while (gecici != nullptr) {
            if (gecici->ogrNo == no) {
                paket = gecici->paket;
                return true;
            }
            gecici = gecici->sonraki;
        }
        return false;
    }

    // Sil: Dugumu zincirden koparip bellekten siler (bas, orta ve son dugum durumlarini yonetir) — Ortalama O(1)
    bool Sil(unsigned no) {
        int indis = HashIndis(no);
        HashDugum* simdiki = kova[indis];
        HashDugum* onceki = nullptr;

        while (simdiki != nullptr) {
            if (simdiki->ogrNo == no) {
                if (onceki == nullptr) {
                    // Silinecek dugum zincirin en basindadir
                    kova[indis] = simdiki->sonraki;
                } else {
                    // Silinecek dugum ortada veya sondadir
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

    // Yikici (Destructor): Tum kovalardaki kalan dugumleri dolasarak bellekten serbest birakir
    ~HashTablosu() {
        for (int i = 0; i < N; ++i) {
            HashDugum* simdiki = kova[i];
            while (simdiki != nullptr) {
                HashDugum* silinecek = simdiki;
                simdiki = simdiki->sonraki;
                delete silinecek;
            }
            kova[i] = nullptr;
        }
    }
};
