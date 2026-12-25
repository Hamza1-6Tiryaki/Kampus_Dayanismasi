#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <type_traits>
#include <utility>

namespace kampus::veri {

template <typename K, typename V>
class HashTablosu {
public:
    static constexpr std::size_t VARSAYILAN_KOVA_SAYISI = 101U;

private:
    struct Dugum {
        K anahtar;
        V deger;
        Dugum* sonraki;

        Dugum(const K& k, const V& v) : anahtar(k), deger(v), sonraki(nullptr) {}
    };

    Dugum** kovalar_;
    std::size_t kovaSayisi_;
    std::size_t boyut_;

    template <typename T>
    static typename std::enable_if<std::is_integral<T>::value, std::uint64_t>::type
    hashDegeri(const T& deger) {
        return static_cast<std::uint64_t>(deger);
    }

    static std::uint64_t hashDegeri(const std::string& deger) {
        std::uint64_t sonuc = 14695981039346656037ULL;
        for (std::size_t i = 0U; i < deger.size(); ++i) {
            sonuc ^= static_cast<unsigned char>(deger[i]);
            sonuc *= 1099511628211ULL;
        }
        return sonuc;
    }

    std::size_t kovaIndeksi(const K& anahtar) const {
        return static_cast<std::size_t>(hashDegeri(anahtar) % static_cast<std::uint64_t>(kovaSayisi_));
    }

    static bool asalMi(std::size_t sayi) {
        if (sayi < 2U) {
            return false;
        }
        if ((sayi % 2U) == 0U) {
            return sayi == 2U;
        }
        for (std::size_t bolen = 3U; bolen <= sayi / bolen; bolen += 2U) {
            if ((sayi % bolen) == 0U) {
                return false;
            }
        }
        return true;
    }

    static std::size_t sonrakiAsal(std::size_t sayi) {
        if (sayi <= 2U) {
            return 2U;
        }
        if ((sayi % 2U) == 0U) {
            ++sayi;
        }
        while (!asalMi(sayi)) {
            sayi += 2U;
        }
        return sayi;
    }

    void dugumleriSil() {
        if (kovalar_ == nullptr) {
            return;
        }
        for (std::size_t i = 0U; i < kovaSayisi_; ++i) {
            Dugum* dugum = kovalar_[i];
            while (dugum != nullptr) {
                Dugum* sonraki = dugum->sonraki;
                delete dugum;
                dugum = sonraki;
            }
            kovalar_[i] = nullptr;
        }
        boyut_ = 0U;
    }

public:
    explicit HashTablosu(std::size_t kovaSayisi = VARSAYILAN_KOVA_SAYISI)
        : kovalar_(nullptr),
          kovaSayisi_(sonrakiAsal((kovaSayisi == 0U) ? VARSAYILAN_KOVA_SAYISI : kovaSayisi)),
          boyut_(0U) {
        kovalar_ = new Dugum*[kovaSayisi_];
        for (std::size_t i = 0U; i < kovaSayisi_; ++i) {
            kovalar_[i] = nullptr;
        }
    }

    HashTablosu(const HashTablosu& diger)
        : HashTablosu(diger.kovaSayisi_) {
        for (std::size_t i = 0U; i < diger.kovaSayisi_; ++i) {
            const Dugum* dugum = diger.kovalar_[i];
            while (dugum != nullptr) {
                ekle(dugum->anahtar, dugum->deger);
                dugum = dugum->sonraki;
            }
        }
    }

    HashTablosu(HashTablosu&& diger) noexcept
        : kovalar_(diger.kovalar_), kovaSayisi_(diger.kovaSayisi_), boyut_(diger.boyut_) {
        diger.kovalar_ = nullptr;
        diger.kovaSayisi_ = 0U;
        diger.boyut_ = 0U;
    }

    ~HashTablosu() {
        dugumleriSil();
        delete[] kovalar_;
    }

    HashTablosu& operator=(const HashTablosu& diger) {
        if (this != &diger) {
            HashTablosu kopya(diger);
            *this = static_cast<HashTablosu&&>(kopya);
        }
        return *this;
    }

    HashTablosu& operator=(HashTablosu&& diger) noexcept {
        if (this != &diger) {
            dugumleriSil();
            delete[] kovalar_;
            kovalar_ = diger.kovalar_;
            kovaSayisi_ = diger.kovaSayisi_;
            boyut_ = diger.boyut_;
            diger.kovalar_ = nullptr;
            diger.kovaSayisi_ = 0U;
            diger.boyut_ = 0U;
        }
        return *this;
    }

    bool ekle(const K& anahtar, const V& deger) {
        if (kovaSayisi_ == 0U) {
            return false;
        }
        Dugum* dugum = kovalar_[kovaIndeksi(anahtar)];
        while (dugum != nullptr) {
            if (dugum->anahtar == anahtar) {
                return false;
            }
            dugum = dugum->sonraki;
        }
        const std::size_t indeks = kovaIndeksi(anahtar);
        Dugum* yeni = new Dugum(anahtar, deger);
        yeni->sonraki = kovalar_[indeks];
        kovalar_[indeks] = yeni;
        ++boyut_;
        if (yukFaktoru() > 1.0) {
            yenidenIndeksle();
        }
        return true;
    }

    bool guncelle(const K& anahtar, const V& deger) {
        V* bulunan = bul(anahtar);
        if (bulunan == nullptr) {
            return false;
        }
        *bulunan = deger;
        return true;
    }

    V* bul(const K& anahtar) {
        if (kovaSayisi_ == 0U) {
            return nullptr;
        }
        Dugum* dugum = kovalar_[kovaIndeksi(anahtar)];
        while (dugum != nullptr) {
            if (dugum->anahtar == anahtar) {
                return &dugum->deger;
            }
            dugum = dugum->sonraki;
        }
        return nullptr;
    }

    const V* bul(const K& anahtar) const {
        if (kovaSayisi_ == 0U) {
            return nullptr;
        }
        const Dugum* dugum = kovalar_[kovaIndeksi(anahtar)];
        while (dugum != nullptr) {
            if (dugum->anahtar == anahtar) {
                return &dugum->deger;
            }
            dugum = dugum->sonraki;
        }
        return nullptr;
    }

    bool sil(const K& anahtar) {
        if (kovaSayisi_ == 0U) {
            return false;
        }
        const std::size_t indeks = kovaIndeksi(anahtar);
        Dugum* onceki = nullptr;
        Dugum* dugum = kovalar_[indeks];
        while (dugum != nullptr) {
            if (dugum->anahtar == anahtar) {
                if (onceki == nullptr) {
                    kovalar_[indeks] = dugum->sonraki;
                } else {
                    onceki->sonraki = dugum->sonraki;
                }
                delete dugum;
                --boyut_;
                return true;
            }
            onceki = dugum;
            dugum = dugum->sonraki;
        }
        return false;
    }

    bool varMi(const K& anahtar) const {
        return bul(anahtar) != nullptr;
    }

    std::size_t boyut() const {
        return boyut_;
    }

    std::size_t kovaSayisi() const {
        return kovaSayisi_;
    }

    double yukFaktoru() const {
        return (kovaSayisi_ == 0U)
            ? 0.0
            : static_cast<double>(boyut_) / static_cast<double>(kovaSayisi_);
    }

    void temizle() {
        dugumleriSil();
    }

    bool yenidenIndeksle(std::size_t yeniKovaSayisi = 0U) {
        if (kovaSayisi_ == 0U) {
            return false;
        }
        std::size_t hedef = yeniKovaSayisi;
        if (hedef == 0U) {
            hedef = sonrakiAsal(kovaSayisi_ * 2U + 1U);
        } else {
            hedef = sonrakiAsal(hedef);
        }
        Dugum** yeniKovalar = new Dugum*[hedef];
        for (std::size_t i = 0U; i < hedef; ++i) {
            yeniKovalar[i] = nullptr;
        }
        for (std::size_t i = 0U; i < kovaSayisi_; ++i) {
            Dugum* dugum = kovalar_[i];
            while (dugum != nullptr) {
                Dugum* sonraki = dugum->sonraki;
                const std::size_t indeks = static_cast<std::size_t>(
                    hashDegeri(dugum->anahtar) % static_cast<std::uint64_t>(hedef));
                dugum->sonraki = yeniKovalar[indeks];
                yeniKovalar[indeks] = dugum;
                dugum = sonraki;
            }
        }
        delete[] kovalar_;
        kovalar_ = yeniKovalar;
        kovaSayisi_ = hedef;
        return true;
    }
};

}
