#ifndef KAMPUS_KALICILIK_V2_H
#define KAMPUS_KALICILIK_V2_H
// .bin surum 3 (yazma) ve surum 1-3 (okuma). Butun alanlar little-endian uint32 sozcuktur; ham struct yazilmaz.
#include <cstdint>
#include <string>
#include <vector>
#include "kalicilik_bin.h"
#include "../yapay_zeka/yz_turler.h"

namespace kampus::kalicilik {

constexpr std::uint32_t FORMAT_SURUMU_2 = 2u;      // yalnizca okunur: 16-8-1 modeli atlanir
constexpr std::uint32_t FORMAT_SURUMU_3 = 3u;
constexpr std::size_t BASLIK2_SOZCUK = 7u;        // imza, surum, P, T, K, G, M
constexpr std::size_t PROFIL_SOZCUK = 2u;
constexpr std::size_t TALEP2_SOZCUK = 6u;
constexpr std::size_t DESTEKCI_SOZCUK = 11u;
constexpr std::size_t GERIBILDIRIM_SOZCUK = 11u;
constexpr std::size_t MODEL_SOZCUK = 1434u;       // 312 sozcuk tam sayi + 1122 kayan nokta
constexpr std::size_t GERIBILDIRIM_SOZCUK_S2 = 7u;
constexpr std::size_t MODEL_SOZCUK_S2 = 194u;
constexpr std::uint32_t MAKS_TALEP2 = 4095u;
constexpr std::uint32_t MAKS_GERIBILDIRIM = 4096u;
constexpr std::uint32_t MAKS_MODEL = 2u;          // [0] kullanilan, [1] onceki

struct Talep2Kaydi {
    std::uint32_t komut32 = 0u;     // KAYNAK_ID = talep no, DURUM = TalepDurumu
    std::uint32_t paket32 = 0u;
    std::uint32_t acilisGun = 0u;
    std::uint32_t ogrNo = 0u;       // talebi acan (tam numara)
    std::uint32_t destekciNo = 0u;  // eslesme yoksa 0
    std::uint32_t geriBildirimSirasi = 0xFFFFFFFFu; // bekleyen kayit; yoksa 0xFFFFFFFF
};

struct Anlik2 {
    std::vector<ProfilKaydi> profiller;
    std::vector<Talep2Kaydi> talepler;
    std::vector<yz::DestekciKaydi> destekciler;
    std::vector<yz::GeriBildirim> geriBildirimler;
    std::vector<yz::UyumModeli> modeller;   // 0..2 adet
    bool surum1denGeldi = false;            // dosya surum 1 ise true; yeni bolumler bostur
    bool surum2denGeldi = false;            // dosya surum 2 ise true; modeller bostur, geri bildirimler eksiktir
};

// Saf bellek islemleri
KalicilikSonuc serilestir2(const Anlik2& veri, std::vector<std::uint8_t>& cikti);
// Surum 1, 2 ve 3 dosyalarini cozer. Hata durumunda hedef DEGISMEZ.
KalicilikSonuc coz2(const std::vector<std::uint8_t>& tampon, Anlik2& hedef);

// Dosya islemleri: atomik .tmp + donen yedek (kalicilikKaydet ile ayni guvenceler)
KalicilikSonuc kaydet2(const Anlik2& veri, const std::string& yol = VARSAYILAN_BELLEK_YOLU,
                       const std::string& yedekDizini = VARSAYILAN_YEDEK_DIZINI,
                       std::size_t maksYedek = VARSAYILAN_YEDEK_SAYISI);
KalicilikSonuc yukle2(Anlik2& hedef, const std::string& yol = VARSAYILAN_BELLEK_YOLU);

} // namespace kampus::kalicilik
#endif
