#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace kampus::kalicilik {

constexpr std::uint32_t SIHIRLI_IMZA = 0x4B444131u; // 'KDA1'
constexpr std::uint32_t FORMAT_SURUMU = 1u;

constexpr std::size_t BASLIK_BOYUTU = 16u;       // imza + surum + P + T
constexpr std::size_t PROFIL_KAYIT_BOYUTU = 8u;  // ogrNo + paket32
constexpr std::size_t TALEP_KAYIT_BOYUTU = 12u;  // komut32 + paket32 + beklemeGunu
constexpr std::size_t SAGLAMA_BOYUTU = 4u;       // fnv1a_checksum32

constexpr std::uint32_t MAKS_KAYIT_SAYISI = 100000u;
constexpr std::size_t VARSAYILAN_YEDEK_SAYISI = 5u;

constexpr const char* VARSAYILAN_BELLEK_YOLU = "veri/kampus_dayanisma_bellek.bin";
constexpr const char* VARSAYILAN_YEDEK_DIZINI = "veri/yedek";

struct ProfilKaydi {
    std::uint32_t ogrNo = 0u;
    std::uint32_t paket32 = 0u;
};

struct TalepKaydi {
    std::uint32_t komut32 = 0u;
    std::uint32_t paket32 = 0u;
    std::uint32_t beklemeGunu = 0u;
};

struct BellekAnlikGoruntu {
    std::vector<ProfilKaydi> profiller;
    std::vector<TalepKaydi> talepler;
};

struct AlanDogrulamaSinirlari {
    std::uint32_t maksOgrNo = 0xFFFFFFFFu;
    std::uint32_t maksBeklemeGunu = 0xFFFFFFFFu;
    std::uint32_t yasakPaketMaskesi = 0x00000000u;
    std::uint32_t yasakKomutMaskesi = 0x00000000u;
};

enum class KalicilikDurum {
    Basarili = 0,
    DosyaYok,
    ImzaHatasi,
    SurumHatasi,
    BoyutHatasi,
    SinirAsildi,
    ChecksumHatasi,
    AlanHatasi,
    GCHatasi,
    YedekHatasi
};

struct KalicilikSonuc {
    KalicilikDurum durum = KalicilikDurum::Basarili;
    std::string mesaj;

    bool basarili() const noexcept {
        return durum == KalicilikDurum::Basarili;
    }
};

const char* kalicilikDurumMetni(KalicilikDurum durum) noexcept;

// Verilen bayt dizisi uzerinde FNV-1a 32-bit ozet degeri hesaplar.
std::uint32_t fnv1a32(const std::uint8_t* veri, std::size_t uzunluk) noexcept;

// Bellek anlik goruntusunu sabit genislikli Little-Endian uint32_t alanlarina serilestirir.
// Ham struct bellek dokumu (fwrite(&struct)) kesinlikle yapilmaz.
KalicilikSonuc anlikGoruntuSerilestir(const BellekAnlikGoruntu& veri,
                                      std::vector<std::uint8_t>& cikti);

// Ham dosya baytlarini dogrulayarak cozer. Tum dogrulamalar gecerse hedef guncellenir.
KalicilikSonuc anlikGoruntuCoz(const std::vector<std::uint8_t>& tampon,
                              BellekAnlikGoruntu& hedef,
                              const AlanDogrulamaSinirlari& sinirlar = {});

// Acilista yarim kalmis (sahipsiz) "<hedefYol>.tmp" dosyasini tespit edip siler.
// temizlendi != nullptr ise dosya bulunup silindiginde true, aksi halde false atanir.
KalicilikSonuc sahipsizTmpTemizle(const std::string& hedefYol = VARSAYILAN_BELLEK_YOLU,
                                  bool* temizlendi = nullptr);

// Atomik yazma (.tmp -> flush/close -> eski dosyayi donen yedekle arsivle -> atomik degistir).
KalicilikSonuc kalicilikKaydet(const BellekAnlikGoruntu& veri,
                               const std::string& hedefYol = VARSAYILAN_BELLEK_YOLU,
                               const std::string& yedekDizini = VARSAYILAN_YEDEK_DIZINI,
                               std::size_t maksYedek = VARSAYILAN_YEDEK_SAYISI);

// Dosyayi once gecici bellek tamponuna okuyup tum dogrulamalardan gecirdikten sonra hedefe aktarir.
KalicilikSonuc kalicilikYukle(BellekAnlikGoruntu& hedef,
                              const std::string& kaynakYol = VARSAYILAN_BELLEK_YOLU,
                              const AlanDogrulamaSinirlari& sinirlar = {});

} // namespace kampus::kalicilik
