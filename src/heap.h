#pragma once
// Amac: Acil destek talepleri icin oncelikli kuyruk (Max-Heap / opsiyonel Min-Heap) veri yapisi

#include <vector>

// Heap icerisinde tutulan her bir destek talebi dugumu
struct HeapDugum {
    unsigned kimlik;
    unsigned paket;
    int puan;

    HeapDugum(unsigned k = 0, unsigned p = 0, int s = 0)
        : kimlik(k), paket(p), puan(s) {}
};

// Dinamik dizi (std::vector) tabanli ikili yigin (Binary Heap) sinifi
class MaxHeap {
private:
    std::vector<HeapDugum> veri;
    bool minModu;

    // Elemani ebeveyniyle karsilastirarak yukari tasir (Sift-Up) — O(log N)
    void YukariTasi(int indis) {
        while (indis > 0) {
            int ebeveyn = (indis - 1) / 2;
            if (OncelikliMi(veri[indis], veri[ebeveyn])) {
                HeapDugum gecici = veri[indis];
                veri[indis] = veri[ebeveyn];
                veri[ebeveyn] = gecici;
                indis = ebeveyn;
            } else {
                break;
            }
        }
    }

    // Kokten baslayarak elemani cocuklariyla karsilastirip asagi indirir (Sift-Down) — O(log N)
    void AsagiIndir(int indis) {
        int n = static_cast<int>(veri.size());
        while (true) {
            int sol = 2 * indis + 1;
            int sag = 2 * indis + 2;
            int secilen = indis;

            if (sol < n && OncelikliMi(veri[sol], veri[secilen])) {
                secilen = sol;
            }
            if (sag < n && OncelikliMi(veri[sag], veri[secilen])) {
                secilen = sag;
            }

            if (secilen != indis) {
                HeapDugum gecici = veri[indis];
                veri[indis] = veri[secilen];
                veri[secilen] = gecici;
                indis = secilen;
            } else {
                break;
            }
        }
    }

public:
    // Varsayilan kurucu Max-Heap (minModu = false), true verilirse Min-Heap olarak calisir
    MaxHeap(bool minModu = false) : minModu(minModu) {}

    // Tek noktadan oncelik karsilastirmasi: Max-Heap'te a.puan > b.puan, Min-Heap'te a.puan < b.puan
    bool OncelikliMi(const HeapDugum& a, const HeapDugum& b) const {
        return minModu ? (a.puan < b.puan) : (a.puan > b.puan);
    }

    // Yeni elemani dizinin sonuna ekleyip YukariTasi ile uygun konuma yerlestirir — O(log N)
    void Ekle(unsigned kimlik, unsigned paket, int puan) {
        veri.push_back(HeapDugum(kimlik, paket, puan));
        YukariTasi(static_cast<int>(veri.size()) - 1);
    }

    // En yuksek oncelikli kok elemani cikarir; bos ise cokmeden false dondurur — O(log N)
    bool Cek(HeapDugum& cikti) {
        if (veri.empty()) {
            return false;
        }

        cikti = veri[0];
        veri[0] = veri.back();
        veri.pop_back();

        if (!veri.empty()) {
            AsagiIndir(0);
        }
        return true;
    }

    // Kok elemani silmeden cikti referansina kopyalar — O(1)
    bool Tepe(HeapDugum& cikti) const {
        if (veri.empty()) {
            return false;
        }
        cikti = veri[0];
        return true;
    }

    // Yiginin bos olup olmadigini dondurur — O(1)
    bool BosMu() const {
        return veri.empty();
    }

    // Yigindaki mevcut eleman sayisini dondurur — O(1)
    int Boyut() const {
        return static_cast<int>(veri.size());
    }
};
