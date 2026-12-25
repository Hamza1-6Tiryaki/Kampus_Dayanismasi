#ifndef KAMPUS_KDA_S_SISTOLIK_H
#define KAMPUS_KDA_S_SISTOLIK_H
// KDA-S: 8x8 agirlik-sabit (weight-stationary) sistolik dizi benzetimi.
// Girdiler saga, kismi toplamlar asagi akar. Program sayaci, genel yazmac ve komut cozme yoktur.
#include <cstdint>

namespace kampus::kda_s {

constexpr int BOYUT = 8;             // 8x8 PE
constexpr int MAKS_YIGIN = 255;      // tanimlayicidaki YIGIN alani
constexpr int MAKS_GIRIS = 64;       // karolama ile desteklenen en fazla girdi
constexpr int MAKS_CIKIS = BOYUT;    // bir katmanda en fazla 8 cikti

enum class Durum : std::uint8_t { BOSTA, AGIRLIK_YUKLE, AKIT, BOSALT, BITTI };
enum class Hata : std::uint8_t { YOK, GECERSIZ_AG, GECERSIZ_KATMAN, GECERSIZ_YIGIN, GECERSIZ_BOYUT, BOS_ISARETCI, MESGUL };

// Is tanimlayicisi: AG[31:28] KATMAN[27:24] YIGIN[23:16] GIRIS[15:8] CIKIS[7:0]
struct IsAlanlari { int ag = 0, katman = 0, yigin = 0, giris = 0, cikis = 0; };
std::uint32_t IsPaketle(const IsAlanlari& a);
IsAlanlari IsCoz(std::uint32_t tanimlayici);
// AG yalnizca 0 (Uyum Agi), KATMAN 0 veya 1; YIGIN 1..255, GIRIS 1..64, CIKIS 1..8 olmalidir.
Hata IsDenetle(std::uint32_t tanimlayici);
const char* HataMetni(Hata h);
const char* DurumMetni(Durum d);

// Tek bir PE'nin o andaki yazmaclari (gorsellestirme icin).
struct PeDurumu { std::int8_t agirlik = 0; std::int8_t girdi = 0; std::int32_t toplam = 0; bool etkin = false; };

struct Olcum {
    std::uint32_t cevrim = 0;          // agirlik yukleme dahil toplam cevrim
    std::uint32_t yuklemeCevrimi = 0;  // karo basina 8
    std::uint32_t karo = 0;            // karo sayisi = ceil(giris / 8)
    std::uint64_t yararliCarpTopla = 0;// yigin * giris * cikis
    double doluluk() const { return cevrim ? static_cast<double>(yararliCarpTopla) / (64.0 * cevrim) : 0.0; }
};

class SistolikDizi {
public:
    SistolikDizi() = default;

    // Isi baslatir. girdi: yigin x giris (satir oncelikli), agirlik: giris x cikis (satir oncelikli),
    // bias: cikis adet (nullptr = 0). cikti: yigin x cikis int32. Isaretciler is bitene kadar gecerli kalmalidir.
    Hata baslat(std::uint32_t tanimlayici, const std::int8_t* girdi, const std::int8_t* agirlik,
                const std::int32_t* bias, std::int32_t* cikti);
    // Tek saat cevrimi ilerletir. Is surerken true, BITTI veya BOSTA ise false doner.
    bool cevrimIlerle();
    // Isi sonuna kadar yurutur (baslat + cevrimIlerle dongusu ile ayni sonuc ve ayni cevrim sayisi).
    Hata calistir(std::uint32_t tanimlayici, const std::int8_t* girdi, const std::int8_t* agirlik,
                  const std::int32_t* bias, std::int32_t* cikti);
    void sifirla();                       // BOSTA durumuna doner, PE'leri temizler

    Durum durum() const { return durum_; }
    const Olcum& olcum() const { return olcum_; }
    const PeDurumu& pe(int satir, int sutun) const { return pe_[satir][sutun]; }
    int aktifKaro() const { return karo_; }   // 0 tabanli

private:
    void karoHazirla();
    void akisCevrimi();
    PeDurumu pe_[BOYUT][BOYUT]{};
    Durum durum_ = Durum::BOSTA;
    Olcum olcum_{};
    IsAlanlari is_{};
    const std::int8_t* girdi_ = nullptr;
    const std::int8_t* agirlik_ = nullptr;
    std::int32_t* cikti_ = nullptr;
    int karo_ = 0, sayac_ = 0;
};

// Karo basina: 8 yukleme + (yigin + 8 + cikis - 2). Karo sayisi = ceil(giris/8).
std::uint32_t BeklenenCevrim(int yigin, int giris, int cikis);

// Dogrulama icin dogrudan C++ matris carpimi (KDA-S'den bagimsiz).
void MatrisCarp_CPP(int yigin, int giris, int cikis, const std::int8_t* girdi, const std::int8_t* agirlik,
                    const std::int32_t* bias, std::int32_t* cikti);

} // namespace kampus::kda_s
#endif
