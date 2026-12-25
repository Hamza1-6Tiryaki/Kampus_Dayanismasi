#ifndef KAMPUS_YZ_TURLER_H
#define KAMPUS_YZ_TURLER_H
// Yapay zeka, simulator, kalicilik ve arayuzun ortak veri turleri.
#include <cstdint>

namespace kampus::yz {

constexpr int OZNITELIK_SAYISI = 32;           // KDA-S'de 4 karo
constexpr int OZNITELIK_SAYISI_S2 = 16;        // .bin surum 2 kayitlarindaki oznitelik sayisi
constexpr int GIZLI_SAYISI = 32;               // KDA-S'de 8 noronluk 4 is
constexpr int CIKTI_SAYISI = 2;                // [0] kabul eder mi, [1] kabul ederse tamamlar mi
constexpr int KATEGORI_SAYISI = 6;
constexpr int DENEYIM_SAYISI = 16;
constexpr int MAKS_ADAY = 255;
constexpr int AKTIF_GOREV_SINIRI = 5;
constexpr int HAFTALIK_GOREV_SINIRI = 2;
constexpr std::uint16_t GUN_YOK = 0xFFFFu;

// Oznitelik sirasi. Artik (fark) degerleri -127..127, digerleri 0..127. Ilk 16'nin sirasi surum 2 dosyalariyla aynidir.
enum Oz { OZ_ACILIYET, OZ_BEKLEME, OZ_ZORLUK, OZ_REFAKAT, OZ_MESAFE, OZ_A, OZ_C, OZ_D, OZ_ORTAK_SAAT,
          OZ_DONEM_FARKI, OZ_UST_DONEM, OZ_LAB, OZ_AKTIF_GOREV, OZ_KABUL_ORANI, OZ_TAMAM_ORANI, OZ_DENEYIM,
          OZ_YETERLI_SAAT, OZ_USTALIK, OZ_KAT_LAB, OZ_KAT_MENTOR, OZ_YAKIN_MESAFE,
          OZ_KISI_KABUL,                         // 3 mesafe bandi: kisi, kampus ortalamasindan ne kadar cok kabul ediyor
          OZ_KISI_SAYI = OZ_KISI_KABUL + 3,      // 3 bant: kac kez onerildi (guven)
          OZ_KAMPUS_KABUL = OZ_KISI_SAYI + 3,    // 3 bant: kampusun kabul orani
          OZ_KISI_TAMAM = OZ_KAMPUS_KABUL + 3, OZ_KAMPUS_TAMAM };

// Oneri gecmisi. Bir kisi veya butun kampus icin tutulur; geri bildirim defterinden yeniden kurulabilir.
struct Gecmis {
    std::uint32_t oneri[3] = {}, kabul[3] = {}; // mesafe bandina gore: yakin, orta, uzak
    std::uint32_t sonuc = 0u, tamam = 0u;       // biten isler ve tamamlananlar
};

struct DestekciKaydi {
    std::uint32_t ogrNo = 0u;
    std::uint32_t saat[3] = {0u, 0u, 0u};       // 80 bit: 5 gun x 16 saat; son 16 bit bos
    std::uint16_t yetkinlik = 0u;               // bit k = kategori k
    std::uint8_t  sinavGun = 0u;                // bit g = haftanin gunu g (gun % 7)
    std::uint8_t  aktifGorev = 0u;
    std::uint16_t kabulGun[2] = {GUN_YOK, GUN_YOK}; // [0] onceki, [1] son
    std::uint32_t oneri = 0u, kabul = 0u, tamam = 0u;
    std::uint8_t  deneyim[DENEYIM_SAYISI] = {}; // 0..15, doyumlu
};

enum class TalepDurumu : std::uint8_t { ACIK = 0, ESLESTI = 1, TAMAM = 2, ONERILDI = 3 };
enum class Sonuc : std::uint8_t { RET = 0, YARIDA = 1, TAMAMLANDI = 2, BEKLIYOR = 3 };

struct GeriBildirim {
    std::uint32_t talepNo = 0u;
    std::uint32_t ogrNo = 0u;
    Sonuc sonuc = Sonuc::BEKLIYOR;
    std::uint8_t kategori = 0u;
    bool eksik = false;                         // surum 2 dosyasindan: yalnizca ilk 16 oznitelik var, egitimde kullanilmaz
    std::int8_t oz[OZNITELIK_SAYISI] = {};      // oneri anindaki degerler
};

// Kayan noktali egitim agirliklari + KDA-S icin tam sayi model.
struct UyumModeli {
    std::uint32_t surum = 0u;
    std::uint32_t tohum = 0u;
    float W1[OZNITELIK_SAYISI][GIZLI_SAYISI] = {};
    float b1[GIZLI_SAYISI] = {};
    float W2[GIZLI_SAYISI][CIKTI_SAYISI] = {};
    float b2[CIKTI_SAYISI] = {};
    // tam sayi cikarim
    std::int8_t  w1[OZNITELIK_SAYISI][GIZLI_SAYISI] = {};
    std::int8_t  w2[GIZLI_SAYISI][CIKTI_SAYISI] = {};
    std::int32_t q1[GIZLI_SAYISI] = {};
    std::int32_t q2[CIKTI_SAYISI] = {};
    std::int32_t carpan[2] = {0, 0};            // [0] gizli katman, [1] sigmoid tablo indeksi
    std::int32_t kaydirma[2] = {0, 0};
};

} // namespace kampus::yz
#endif
