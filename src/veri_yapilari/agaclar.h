#pragma once

#include <cstddef>
#include <cstdint>
#include <string>

namespace kampus::veri {

class HiyerarsikAgac {
private:
    struct Dugum {
        int id;
        std::string ad;
        int seviye;
        Dugum* ilkCocuk;
        Dugum* sonrakiKardes;

        Dugum(int dugumId, const std::string& dugumAd, int dugumSeviye);
    };

    Dugum* kok_;

    static Dugum* kopyala(const Dugum* kaynak);
    static Dugum* bulDugum(Dugum* dugum, int id);
    static const Dugum* bulDugum(const Dugum* dugum, int id);
    static void silDugumler(Dugum* dugum);
    static void sayVeListele(const Dugum* dugum, int seviye, int* cikis,
                             std::size_t maks, std::size_t& sayac);
    static int yukseklikHesapla(const Dugum* dugum);
    static std::size_t dugumSayisiHesapla(const Dugum* dugum);

public:
    HiyerarsikAgac() noexcept;
    ~HiyerarsikAgac();

    HiyerarsikAgac(const HiyerarsikAgac& diger);
    HiyerarsikAgac& operator=(const HiyerarsikAgac& diger);

    HiyerarsikAgac(HiyerarsikAgac&& diger) noexcept;
    HiyerarsikAgac& operator=(HiyerarsikAgac&& diger) noexcept;

    void kokAyarla(int id, const std::string& ad);
    bool ekle(int ebeveynId, int id, const std::string& ad);

    int* bul(int id);
    const int* bul(int id) const;

    int yukseklik() const;
    std::size_t dugumSayisi() const;
    void temizle() noexcept;
    std::size_t seviyeListele(int seviye, int* cikis, std::size_t maks) const;
};

class BSTAgaci {
private:
    struct Dugum {
        int anahtar;
        std::uint32_t veri;
        Dugum* sol;
        Dugum* sag;

        Dugum(int dugumAnahtar, std::uint32_t dugumVeri);
    };

    Dugum* kok_;

    static Dugum* kopyala(const Dugum* kaynak);
    static void silDugumler(Dugum* dugum);
    static Dugum* bulDugum(Dugum* dugum, int anahtar);
    static const Dugum* bulDugum(const Dugum* dugum, int anahtar);
    static int yukseklikHesapla(const Dugum* dugum);
    static std::size_t dugumSayisiHesapla(const Dugum* dugum);
    static void preorderYaz(const Dugum* dugum, int* cikis, std::size_t maks,
                            std::size_t& sayac);
    static void inorderYaz(const Dugum* dugum, int* cikis, std::size_t maks,
                           std::size_t& sayac);
    static void postorderYaz(const Dugum* dugum, int* cikis, std::size_t maks,
                             std::size_t& sayac);
    static bool silDugum(Dugum*& dugum, int anahtar);

public:
    BSTAgaci() noexcept;
    ~BSTAgaci();

    BSTAgaci(const BSTAgaci& diger);
    BSTAgaci& operator=(const BSTAgaci& diger);

    BSTAgaci(BSTAgaci&& diger) noexcept;
    BSTAgaci& operator=(BSTAgaci&& diger) noexcept;

    bool ekle(int anahtar, std::uint32_t veri);
    std::uint32_t* bul(int anahtar);
    const std::uint32_t* bul(int anahtar) const;
    bool varMi(int anahtar) const;
    bool sil(int anahtar);

    int yukseklik() const;
    std::size_t dugumSayisi() const;
    void temizle() noexcept;

    std::size_t preorder(int* cikis, std::size_t maks) const;
    std::size_t inorder(int* cikis, std::size_t maks) const;
    std::size_t postorder(int* cikis, std::size_t maks) const;
};

class AVLAgaci {
private:
    struct Dugum {
        int anahtar;
        std::uint32_t veri;
        int yukseklik;
        Dugum* sol;
        Dugum* sag;

        Dugum(int dugumAnahtar, std::uint32_t dugumVeri);
    };

    Dugum* kok_;

    static Dugum* kopyala(const Dugum* kaynak);
    static void silDugumler(Dugum* dugum);
    static Dugum* bulDugum(Dugum* dugum, int anahtar);
    static const Dugum* bulDugum(const Dugum* dugum, int anahtar);
    static int dugumYuksekligi(const Dugum* dugum);
    static int dengeFaktoru(const Dugum* dugum);
    static void yukseklikGuncelle(Dugum* dugum);
    static Dugum* sagaDondur(Dugum* dugum);
    static Dugum* solaDondur(Dugum* dugum);
    static Dugum* dengele(Dugum* dugum);
    static Dugum* ekleDugum(Dugum* dugum, int anahtar, std::uint32_t veri,
                            bool& eklendi);
    static Dugum* silDugum(Dugum* dugum, int anahtar, bool& silindi);
    static Dugum* enKucukDugum(Dugum* dugum);
    static std::size_t dugumSayisiHesapla(const Dugum* dugum);
    static bool dengeliMiHesapla(const Dugum* dugum);
    static void preorderYaz(const Dugum* dugum, int* cikis, std::size_t maks,
                            std::size_t& sayac);
    static void inorderYaz(const Dugum* dugum, int* cikis, std::size_t maks,
                           std::size_t& sayac);
    static void postorderYaz(const Dugum* dugum, int* cikis, std::size_t maks,
                             std::size_t& sayac);

public:
    AVLAgaci() noexcept;
    ~AVLAgaci();

    AVLAgaci(const AVLAgaci& diger);
    AVLAgaci& operator=(const AVLAgaci& diger);

    AVLAgaci(AVLAgaci&& diger) noexcept;
    AVLAgaci& operator=(AVLAgaci&& diger) noexcept;

    bool ekle(int anahtar, std::uint32_t veri);
    std::uint32_t* bul(int anahtar);
    const std::uint32_t* bul(int anahtar) const;
    bool varMi(int anahtar) const;
    bool sil(int anahtar);

    int yukseklik() const;
    std::size_t dugumSayisi() const;
    bool dengeliMi() const;
    void temizle() noexcept;

    std::size_t preorder(int* cikis, std::size_t maks) const;
    std::size_t inorder(int* cikis, std::size_t maks) const;
    std::size_t postorder(int* cikis, std::size_t maks) const;
};

}
