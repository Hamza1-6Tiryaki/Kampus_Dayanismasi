#pragma once
// Amac: Ders materyalleri ve bolum indeksleme icin Ikili Arama Agaci (BST) ve kendini dengeleyen AVL agaci

#include <vector>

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
