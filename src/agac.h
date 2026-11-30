#pragma once
// Amac: Ders materyalleri ve bolum indeksleme icin Ikili Arama Agaci (BST) ve kendini dengeleyen AVL agaci

#include <vector>
#include <algorithm>

// Ikili Arama Agaci (BST) dugum yapisi
struct BSTDugum {
    unsigned anahtar;
    unsigned paket;
    BSTDugum* sol;
    BSTDugum* sag;

    BSTDugum(unsigned a = 0, unsigned p = 0, BSTDugum* l = nullptr, BSTDugum* r = nullptr)
        : anahtar(a), paket(p), sol(l), sag(r) {}
};

// Ozyinelemeli Ikili Arama Agaci (Binary Search Tree - BST) sinifi
class IkiliAramaAgaci {
private:
    // Ozyinelemeli ekleme / guncelleme yardimcisi — Ortalama O(log N), En kotu O(N)
    BSTDugum* EkleRec(BSTDugum* dugum, unsigned anahtar, unsigned paket) {
        if (dugum == nullptr) {
            return new BSTDugum(anahtar, paket);
        }

        if (anahtar < dugum->anahtar) {
            dugum->sol = EkleRec(dugum->sol, anahtar, paket);
        } else if (anahtar > dugum->anahtar) {
            dugum->sag = EkleRec(dugum->sag, anahtar, paket);
        } else {
            // Ayni anahtar gelirse mevcut dugumun paket bilgisini guncelle
            dugum->paket = paket;
        }
        return dugum;
    }

    // Ozyinelemeli arama yardimcisi — Ortalama O(log N), En kotu O(N)
    bool AraRec(const BSTDugum* dugum, unsigned anahtar, unsigned& paket) const {
        if (dugum == nullptr) {
            return false;
        }
        if (anahtar == dugum->anahtar) {
            paket = dugum->paket;
            return true;
        }
        if (anahtar < dugum->anahtar) {
            return AraRec(dugum->sol, anahtar, paket);
        }
        return AraRec(dugum->sag, anahtar, paket);
    }

    // Ozyinelemeli yukseklik yardimcisi: Bos agac = 0, Dolu agac = 1 + max(sol, sag) — O(N)
    int YukseklikRec(const BSTDugum* dugum) const {
        if (dugum == nullptr) {
            return 0;
        }
        int solYukseklik = YukseklikRec(dugum->sol);
        int sagYukseklik = YukseklikRec(dugum->sag);
        return 1 + (solYukseklik > sagYukseklik ? solYukseklik : sagYukseklik);
    }

    // BST siralama ozelligiyle dal budayarak [altSinir, ustSinir] araligindaki dugumleri sayar — O(H + K)
    int AralikSayRec(const BSTDugum* dugum, unsigned altSinir, unsigned ustSinir) const {
        if (dugum == nullptr) {
            return 0;
        }
        if (dugum->anahtar < altSinir) {
            // Sol alt agacin tamami altSinir'dan kucuktur; sadece sag alt agaca bak
            return AralikSayRec(dugum->sag, altSinir, ustSinir);
        }
        if (dugum->anahtar > ustSinir) {
            // Sag alt agacin tamami ustSinir'dan buyuktur; sadece sol alt agaca bak
            return AralikSayRec(dugum->sol, altSinir, ustSinir);
        }
        return 1 + AralikSayRec(dugum->sol, altSinir, ustSinir)
                 + AralikSayRec(dugum->sag, altSinir, ustSinir);
    }

    // Inorder (Sol - Kok - Sag): Anahtarlari kucukten buyuge sirali uretir — O(N)
    void InorderRec(const BSTDugum* dugum, std::vector<unsigned>& sonuc) const {
        if (dugum == nullptr) {
            return;
        }
        InorderRec(dugum->sol, sonuc);
        sonuc.push_back(dugum->anahtar);
        InorderRec(dugum->sag, sonuc);
    }

    // Preorder (Kok - Sol - Sag) — O(N)
    void PreorderRec(const BSTDugum* dugum, std::vector<unsigned>& sonuc) const {
        if (dugum == nullptr) {
            return;
        }
        sonuc.push_back(dugum->anahtar);
        PreorderRec(dugum->sol, sonuc);
        PreorderRec(dugum->sag, sonuc);
    }

    // Postorder (Sol - Sag - Kok) — O(N)
    void PostorderRec(const BSTDugum* dugum, std::vector<unsigned>& sonuc) const {
        if (dugum == nullptr) {
            return;
        }
        PostorderRec(dugum->sol, sonuc);
        PostorderRec(dugum->sag, sonuc);
        sonuc.push_back(dugum->anahtar);
    }

    // Yikici icin Postorder (once cocuklar, en son kok) bellek temizligi — O(N)
    void TemizlePostorder(BSTDugum* dugum) {
        if (dugum == nullptr) {
            return;
        }
        TemizlePostorder(dugum->sol);
        TemizlePostorder(dugum->sag);
        delete dugum;
    }

public:
    BSTDugum* kok = nullptr;

    IkiliAramaAgaci() = default;

    // Yuzeysel kopyalamayi (double-free riskini) engelle
    IkiliAramaAgaci(const IkiliAramaAgaci&) = delete;
    IkiliAramaAgaci& operator=(const IkiliAramaAgaci&) = delete;

    bool BosMu() const {
        return kok == nullptr;
    }

    void Ekle(unsigned anahtar, unsigned paket) {
        kok = EkleRec(kok, anahtar, paket);
    }

    bool Ara(unsigned anahtar, unsigned& paket) const {
        return AraRec(kok, anahtar, paket);
    }

    int Yukseklik() const {
        return YukseklikRec(kok);
    }

    int AralikSay(unsigned altSinir, unsigned ustSinir) const {
        if (altSinir > ustSinir) {
            return 0;
        }
        return AralikSayRec(kok, altSinir, ustSinir);
    }

    std::vector<unsigned> Inorder() const {
        std::vector<unsigned> sonuc;
        InorderRec(kok, sonuc);
        return sonuc;
    }

    std::vector<unsigned> Preorder() const {
        std::vector<unsigned> sonuc;
        PreorderRec(kok, sonuc);
        return sonuc;
    }

    std::vector<unsigned> Postorder() const {
        std::vector<unsigned> sonuc;
        PostorderRec(kok, sonuc);
        return sonuc;
    }

    ~IkiliAramaAgaci() {
        TemizlePostorder(kok);
        kok = nullptr;
    }
};

// Kendini dengeleyen AVL Agaci dugum yapisi
struct AVLDugum {
    unsigned anahtar;
    unsigned paket;
    int yukseklik;
    AVLDugum* sol;
    AVLDugum* sag;

    AVLDugum(unsigned a = 0, unsigned p = 0)
        : anahtar(a), paket(p), yukseklik(1), sol(nullptr), sag(nullptr) {}
};

// LL, RR, LR ve RL rotasyonlariyla her zaman O(log N) yukseklik garantileyen AVL Agaci sinifi
class AVLAgaci {
private:
    // Saga Dondurme (Right Rotation - LL dengesizligi icin) — O(1)
    AVLDugum* SagaDondur(AVLDugum* y) {
        AVLDugum* x = y->sol;
        AVLDugum* T2 = x->sag;

        // Baglantilari yeniden kur
        x->sag = y;
        y->sol = T2;

        // Once altta kalan y dugumunun, ardindan yeni kok x'in yuksekligini guncelle
        GuncelleYukseklik(y);
        GuncelleYukseklik(x);
        return x;
    }

    // Sola Dondurme (Left Rotation - RR dengesizligi icin) — O(1)
    AVLDugum* SolaDondur(AVLDugum* x) {
        AVLDugum* y = x->sag;
        AVLDugum* T2 = y->sol;

        // Baglantilari yeniden kur
        y->sol = x;
        x->sag = T2;

        // Once altta kalan x dugumunun, ardindan yeni kok y'nin yuksekligini guncelle
        GuncelleYukseklik(x);
        GuncelleYukseklik(y);
        return y;
    }

    // Ozyinelemeli AVL ekleme ve donus yolunda yeniden dengeleme — O(log N)
    AVLDugum* EkleRec(AVLDugum* dugum, unsigned anahtar, unsigned paket) {
        if (dugum == nullptr) {
            return new AVLDugum(anahtar, paket);
        }

        if (anahtar < dugum->anahtar) {
            dugum->sol = EkleRec(dugum->sol, anahtar, paket);
        } else if (anahtar > dugum->anahtar) {
            dugum->sag = EkleRec(dugum->sag, anahtar, paket);
        } else {
            // Ayni anahtar gelirse sadece paket bilgisini guncelle (agac yapisi degismez)
            dugum->paket = paket;
            return dugum;
        }

        // 1. Donus yolunda mevcut dugumun yuksekligini guncelle
        GuncelleYukseklik(dugum);

        // 2. Denge faktorunu hesapla (sol yukseklik - sag yukseklik)
        int denge = DengeFaktoru(dugum);

        // 3. Dort temel dengesizlik durumuna gore uygun rotasyonu uygula:

        // Durum 1: Sol-Sol (LL) -> Tek saga dondurme
        if (denge > 1 && anahtar < dugum->sol->anahtar) {
            return SagaDondur(dugum);
        }

        // Durum 2: Sag-Sag (RR) -> Tek sola dondurme
        if (denge < -1 && anahtar > dugum->sag->anahtar) {
            return SolaDondur(dugum);
        }

        // Durum 3: Sol-Sag (LR) -> Once sol cocugu sola, sonra dugumu saga dondurme
        if (denge > 1 && anahtar > dugum->sol->anahtar) {
            dugum->sol = SolaDondur(dugum->sol);
            return SagaDondur(dugum);
        }

        // Durum 4: Sag-Sol (RL) -> Once sag cocugu saga, sonra dugumu sola dondurme
        if (denge < -1 && anahtar < dugum->sag->anahtar) {
            dugum->sag = SagaDondur(dugum->sag);
            return SolaDondur(dugum);
        }

        return dugum;
    }

    // Ozyinelemeli arama yardimcisi — O(log N)
    bool AraRec(const AVLDugum* dugum, unsigned anahtar, unsigned& paket) const {
        if (dugum == nullptr) {
            return false;
        }
        if (anahtar == dugum->anahtar) {
            paket = dugum->paket;
            return true;
        }
        if (anahtar < dugum->anahtar) {
            return AraRec(dugum->sol, anahtar, paket);
        }
        return AraRec(dugum->sag, anahtar, paket);
    }

    // Inorder (Sol - Kok - Sag) yardimcisi — O(N)
    void InorderRec(const AVLDugum* dugum, std::vector<unsigned>& sonuc) const {
        if (dugum == nullptr) {
            return;
        }
        InorderRec(dugum->sol, sonuc);
        sonuc.push_back(dugum->anahtar);
        InorderRec(dugum->sag, sonuc);
    }

    // Postorder bellek temizligi yardimcisi — O(N)
    void TemizlePostorder(AVLDugum* dugum) {
        if (dugum == nullptr) {
            return;
        }
        TemizlePostorder(dugum->sol);
        TemizlePostorder(dugum->sag);
        delete dugum;
    }

public:
    AVLDugum* kok = nullptr;

    AVLAgaci() = default;

    // Yuzeysel kopyalamayi (double-free riskini) engelle
    AVLAgaci(const AVLAgaci&) = delete;
    AVLAgaci& operator=(const AVLAgaci&) = delete;

    // Dugum yuksekligi yardimcisi (nullptr icin 0 dondurur) — O(1)
    int DugumYuksekligi(AVLDugum* d) const {
        return (d == nullptr) ? 0 : d->yukseklik;
    }

    // Dugumun yuksekligini cocuklarindan yeniden hesaplar — O(1)
    void GuncelleYukseklik(AVLDugum* d) {
        if (d != nullptr) {
            d->yukseklik = 1 + (std::max)(DugumYuksekligi(d->sol), DugumYuksekligi(d->sag));
        }
    }

    // Denge faktoru (sol alt agac yuksekligi - sag alt agac yuksekligi) — O(1)
    int DengeFaktoru(AVLDugum* d) const {
        return (d == nullptr) ? 0 : (DugumYuksekligi(d->sol) - DugumYuksekligi(d->sag));
    }

    bool BosMu() const {
        return kok == nullptr;
    }

    void Ekle(unsigned anahtar, unsigned paket) {
        kok = EkleRec(kok, anahtar, paket);
    }

    bool Ara(unsigned anahtar, unsigned& paket) const {
        return AraRec(kok, anahtar, paket);
    }

    int Yukseklik() const {
        return DugumYuksekligi(kok);
    }

    std::vector<unsigned> Inorder() const {
        std::vector<unsigned> sonuc;
        InorderRec(kok, sonuc);
        return sonuc;
    }

    ~AVLAgaci() {
        TemizlePostorder(kok);
        kok = nullptr;
    }
};

