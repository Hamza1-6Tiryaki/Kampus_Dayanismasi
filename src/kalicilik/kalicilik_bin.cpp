#include "kalicilik_bin.h"

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <limits>
#include <utility>

#if defined(_WIN32)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

namespace kampus::kalicilik {

namespace {

constexpr std::uint32_t FNV1A_OFFSET_BASIS = 2166136261u;
constexpr std::uint32_t FNV1A_PRIME = 16777619u;

constexpr std::uint64_t MAKS_DOSYA_BOYUTU =
    static_cast<std::uint64_t>(BASLIK_BOYUTU) +
    static_cast<std::uint64_t>(MAKS_KAYIT_SAYISI) * PROFIL_KAYIT_BOYUTU +
    static_cast<std::uint64_t>(MAKS_KAYIT_SAYISI) * TALEP_KAYIT_BOYUTU +
    static_cast<std::uint64_t>(SAGLAMA_BOYUTU);

inline void le32Yaz(std::vector<std::uint8_t>& buf, std::uint32_t deger) {
    buf.push_back(static_cast<std::uint8_t>(deger & 0xFFu));
    buf.push_back(static_cast<std::uint8_t>((deger >> 8u) & 0xFFu));
    buf.push_back(static_cast<std::uint8_t>((deger >> 16u) & 0xFFu));
    buf.push_back(static_cast<std::uint8_t>((deger >> 24u) & 0xFFu));
}

inline std::uint32_t le32Oku(const std::uint8_t* p) noexcept {
    return (static_cast<std::uint32_t>(p[0])) |
           (static_cast<std::uint32_t>(p[1]) << 8u) |
           (static_cast<std::uint32_t>(p[2]) << 16u) |
           (static_cast<std::uint32_t>(p[3]) << 24u);
}

KalicilikSonuc sonucYap(KalicilikDurum durum, std::string mesaj) {
    return KalicilikSonuc{durum, std::move(mesaj)};
}

std::string zamanDamgasiUret() {
    const auto simdi = std::chrono::system_clock::now();
    const std::time_t tt = std::chrono::system_clock::to_time_t(simdi);
    std::tm yerel{};
#if defined(_WIN32)
    localtime_s(&yerel, &tt);
#else
    localtime_r(&tt, &yerel);
#endif
    char tampon[32]{};
    std::snprintf(tampon, sizeof(tampon), "%04d%02d%02d_%02d%02d%02d",
                  yerel.tm_year + 1900,
                  yerel.tm_mon + 1,
                  yerel.tm_mday,
                  yerel.tm_hour,
                  yerel.tm_min,
                  yerel.tm_sec);
    return std::string(tampon);
}

bool tamponuDosyayaYazVeFlush(const std::string& yol, const std::vector<std::uint8_t>& tampon) {
#if defined(_WIN32)
    HANDLE dosya = CreateFileA(
        yol.c_str(),
        GENERIC_WRITE,
        0,
        nullptr,
        CREATE_ALWAYS,
        FILE_ATTRIBUTE_NORMAL,
        nullptr);
    if (dosya == INVALID_HANDLE_VALUE) {
        return false;
    }

    std::size_t yazilanToplam = 0u;
    const std::size_t toplam = tampon.size();
    while (yazilanToplam < toplam) {
        const std::size_t kalan = toplam - yazilanToplam;
        const DWORD parca = static_cast<DWORD>(
            (kalan > static_cast<std::size_t>(std::numeric_limits<DWORD>::max()))
                ? static_cast<std::size_t>(std::numeric_limits<DWORD>::max())
                : kalan);
        DWORD yazilan = 0u;
        if (!WriteFile(dosya, tampon.data() + yazilanToplam, parca, &yazilan, nullptr) ||
            yazilan != parca) {
            CloseHandle(dosya);
            return false;
        }
        yazilanToplam += static_cast<std::size_t>(yazilan);
    }

    const BOOL flushOk = FlushFileBuffers(dosya);
    const BOOL closeOk = CloseHandle(dosya);
    return (flushOk != 0) && (closeOk != 0);
#else
    std::ofstream os(yol, std::ios::binary | std::ios::trunc);
    if (!os.is_open()) {
        return false;
    }
    if (!tampon.empty()) {
        os.write(reinterpret_cast<const char*>(tampon.data()),
                 static_cast<std::streamsize>(tampon.size()));
    }
    os.flush();
    const bool ok = os.good();
    os.close();
    return ok && !os.fail();
#endif
}

bool yedekDosyasiMi(const std::filesystem::path& p) {
    const std::string ad = p.filename().string();
    const std::string onek = "kampus_dayanisma_";
    const std::string sonek = ".bin";
    if (ad.size() <= onek.size() + sonek.size()) {
        return false;
    }
    return ad.compare(0u, onek.size(), onek) == 0 &&
           ad.compare(ad.size() - sonek.size(), sonek.size(), sonek) == 0;
}

KalicilikSonuc eskiDosyayiYedekle(const std::filesystem::path& kaynak,
                                  const std::filesystem::path& yedekKlasor,
                                  std::size_t maksYedek) {
    namespace fs = std::filesystem;
    std::error_code ec;

    fs::create_directories(yedekKlasor, ec);
    if (ec) {
        return sonucYap(KalicilikDurum::YedekHatasi,
                        "Yedek dizini olusturulamadi: " + ec.message());
    }

    const std::string damga = zamanDamgasiUret();
    fs::path hedef = yedekKlasor / ("kampus_dayanisma_" + damga + ".bin");
    int ek = 1;
    while (fs::exists(hedef, ec) && !ec) {
        char ekBuf[8]{};
        std::snprintf(ekBuf, sizeof(ekBuf), "_%02d", ek++);
        hedef = yedekKlasor / ("kampus_dayanisma_" + damga + ekBuf + ".bin");
    }

    fs::copy_file(kaynak, hedef, fs::copy_options::overwrite_existing, ec);
    if (ec) {
        return sonucYap(KalicilikDurum::YedekHatasi,
                        "Eski dosya yedeklenemedi: " + ec.message());
    }

    if (maksYedek == 0u) {
        return sonucYap(KalicilikDurum::Basarili, "Yedek olusturuldu.");
    }

    std::vector<fs::path> yedekler;
    for (const fs::directory_entry& giris : fs::directory_iterator(yedekKlasor, ec)) {
        if (ec) {
            break;
        }
        if (giris.is_regular_file(ec) && !ec && yedekDosyasiMi(giris.path())) {
            yedekler.push_back(giris.path());
        }
        ec.clear();
    }

    std::sort(yedekler.begin(), yedekler.end(),
              [](const fs::path& a, const fs::path& b) {
                  return a.filename().string() < b.filename().string();
              });

    while (yedekler.size() > maksYedek) {
        std::error_code silEc;
        fs::remove(yedekler.front(), silEc);
        yedekler.erase(yedekler.begin());
    }

    return sonucYap(KalicilikDurum::Basarili, "Yedekleme ve rotasyon tamamlandi.");
}

bool atomikDegistir(const std::string& tmpYol, const std::string& hedefYol) {
#if defined(_WIN32)
    return MoveFileExA(
               tmpYol.c_str(),
               hedefYol.c_str(),
               MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH) != 0;
#else
    std::error_code ec;
    std::filesystem::rename(tmpYol, hedefYol, ec);
    return !ec;
#endif
}

} // namespace

const char* kalicilikDurumMetni(KalicilikDurum durum) noexcept {
    switch (durum) {
    case KalicilikDurum::Basarili:       return "Basarili";
    case KalicilikDurum::DosyaYok:       return "Dosya bulunamadi";
    case KalicilikDurum::ImzaHatasi:     return "Gecersiz sihirli imza";
    case KalicilikDurum::SurumHatasi:    return "Desteklenmeyen format surumu";
    case KalicilikDurum::BoyutHatasi:    return "Dosya boyutu uyumsuz";
    case KalicilikDurum::SinirAsildi:    return "Kayit sayisi ust siniri asildi";
    case KalicilikDurum::ChecksumHatasi: return "FNV-1a checksum dogrulamasi basarisiz";
    case KalicilikDurum::AlanHatasi:     return "32-bit alan sinir dogrulamasi basarisiz";
    case KalicilikDurum::GCHatasi:       return "Dosya G/C hatasi";
    case KalicilikDurum::YedekHatasi:    return "Yedekleme hatasi";
    default:                             return "Bilinmeyen kalicilik hatasi";
    }
}

std::uint32_t fnv1a32(const std::uint8_t* veri, std::size_t uzunluk) noexcept {
    std::uint32_t ozet = FNV1A_OFFSET_BASIS;
    if (veri == nullptr || uzunluk == 0u) {
        return ozet;
    }
    for (std::size_t i = 0u; i < uzunluk; ++i) {
        ozet ^= static_cast<std::uint32_t>(veri[i]);
        ozet *= FNV1A_PRIME;
    }
    return ozet;
}

KalicilikSonuc anlikGoruntuSerilestir(const BellekAnlikGoruntu& veri,
                                      std::vector<std::uint8_t>& cikti) {
    if (veri.profiller.size() > MAKS_KAYIT_SAYISI ||
        veri.talepler.size() > MAKS_KAYIT_SAYISI) {
        return sonucYap(KalicilikDurum::SinirAsildi,
                        "Profil veya talep sayisi ust siniri (100000) asiyor.");
    }

    const std::uint32_t profilSayisi = static_cast<std::uint32_t>(veri.profiller.size());
    const std::uint32_t talepSayisi = static_cast<std::uint32_t>(veri.talepler.size());

    const std::uint64_t toplamBoyut64 =
        static_cast<std::uint64_t>(BASLIK_BOYUTU) +
        static_cast<std::uint64_t>(profilSayisi) * PROFIL_KAYIT_BOYUTU +
        static_cast<std::uint64_t>(talepSayisi) * TALEP_KAYIT_BOYUTU +
        static_cast<std::uint64_t>(SAGLAMA_BOYUTU);

    if (toplamBoyut64 > MAKS_DOSYA_BOYUTU ||
        toplamBoyut64 > static_cast<std::uint64_t>(std::numeric_limits<std::size_t>::max())) {
        return sonucYap(KalicilikDurum::SinirAsildi,
                        "Hesaplanan dosya boyutu izin verilen siniri asiyor.");
    }

    std::vector<std::uint8_t> tampon;
    tampon.reserve(static_cast<std::size_t>(toplamBoyut64));

    // Baslik (16 bayt, Little-Endian)
    le32Yaz(tampon, SIHIRLI_IMZA);
    le32Yaz(tampon, FORMAT_SURUMU);
    le32Yaz(tampon, profilSayisi);
    le32Yaz(tampon, talepSayisi);

    // P x [ogrNo, paket32]
    for (const ProfilKaydi& p : veri.profiller) {
        le32Yaz(tampon, p.ogrNo);
        le32Yaz(tampon, p.paket32);
    }

    // T x [komut32, paket32, beklemeGunu]
    for (const TalepKaydi& t : veri.talepler) {
        le32Yaz(tampon, t.komut32);
        le32Yaz(tampon, t.paket32);
        le32Yaz(tampon, t.beklemeGunu);
    }

    // Son 4 bayt haric tum baytlar uzerinden FNV-1a 32-bit checksum
    const std::uint32_t checksum = fnv1a32(tampon.data(), tampon.size());
    le32Yaz(tampon, checksum);

    cikti = std::move(tampon);
    return sonucYap(KalicilikDurum::Basarili, "Serilestirme basarili.");
}

KalicilikSonuc anlikGoruntuCoz(const std::vector<std::uint8_t>& tampon,
                              BellekAnlikGoruntu& hedef,
                              const AlanDogrulamaSinirlari& sinirlar) {
    if (tampon.size() < BASLIK_BOYUTU + SAGLAMA_BOYUTU) {
        return sonucYap(KalicilikDurum::BoyutHatasi,
                        "Dosya minimum baslik + checksum boyutundan (20 bayt) kucuk.");
    }

    const std::uint32_t imza = le32Oku(tampon.data() + 0x00u);
    if (imza != SIHIRLI_IMZA) {
        return sonucYap(KalicilikDurum::ImzaHatasi,
                        "Dosya sihirli imzasi 'KDA1' (0x4B444131) degil.");
    }

    const std::uint32_t surum = le32Oku(tampon.data() + 0x04u);
    if (surum != FORMAT_SURUMU) {
        return sonucYap(KalicilikDurum::SurumHatasi,
                        "Dosya format surumu desteklenmiyor.");
    }

    const std::uint32_t profilSayisi = le32Oku(tampon.data() + 0x08u);
    const std::uint32_t talepSayisi = le32Oku(tampon.data() + 0x0Cu);

    if (profilSayisi > MAKS_KAYIT_SAYISI || talepSayisi > MAKS_KAYIT_SAYISI) {
        return sonucYap(KalicilikDurum::SinirAsildi,
                        "Profil veya talep sayisi ust siniri (100000) asiyor.");
    }

    const std::uint64_t beklenenBoyut =
        static_cast<std::uint64_t>(BASLIK_BOYUTU) +
        static_cast<std::uint64_t>(profilSayisi) * PROFIL_KAYIT_BOYUTU +
        static_cast<std::uint64_t>(talepSayisi) * TALEP_KAYIT_BOYUTU +
        static_cast<std::uint64_t>(SAGLAMA_BOYUTU);

    if (static_cast<std::uint64_t>(tampon.size()) != beklenenBoyut) {
        return sonucYap(KalicilikDurum::BoyutHatasi,
                        "Dosya boyutu basliktaki kayit sayilariyla eslesmiyor (eksik veya fazladan bayt).");
    }

    const std::size_t veriBoyutu = tampon.size() - SAGLAMA_BOYUTU;
    const std::uint32_t okunanChecksum = le32Oku(tampon.data() + veriBoyutu);
    const std::uint32_t hesaplananChecksum = fnv1a32(tampon.data(), veriBoyutu);
    if (okunanChecksum != hesaplananChecksum) {
        return sonucYap(KalicilikDurum::ChecksumHatasi,
                        "FNV-1a 32-bit checksum uyusmuyor; dosya bozulmus olabilir.");
    }

    BellekAnlikGoruntu gecici;
    gecici.profiller.reserve(profilSayisi);
    gecici.talepler.reserve(talepSayisi);

    std::size_t konum = BASLIK_BOYUTU;

    for (std::uint32_t i = 0u; i < profilSayisi; ++i) {
        ProfilKaydi kayit;
        kayit.ogrNo = le32Oku(tampon.data() + konum);
        konum += 4u;
        kayit.paket32 = le32Oku(tampon.data() + konum);
        konum += 4u;

        if (kayit.ogrNo > sinirlar.maksOgrNo ||
            (kayit.paket32 & sinirlar.yasakPaketMaskesi) != 0u) {
            return sonucYap(KalicilikDurum::AlanHatasi,
                            "Profil kaydi 32-bit alan sinir dogrulamasini gecemedi.");
        }
        gecici.profiller.push_back(kayit);
    }

    for (std::uint32_t i = 0u; i < talepSayisi; ++i) {
        TalepKaydi kayit;
        kayit.komut32 = le32Oku(tampon.data() + konum);
        konum += 4u;
        kayit.paket32 = le32Oku(tampon.data() + konum);
        konum += 4u;
        kayit.beklemeGunu = le32Oku(tampon.data() + konum);
        konum += 4u;

        if ((kayit.komut32 & sinirlar.yasakKomutMaskesi) != 0u ||
            (kayit.paket32 & sinirlar.yasakPaketMaskesi) != 0u ||
            kayit.beklemeGunu > sinirlar.maksBeklemeGunu) {
            return sonucYap(KalicilikDurum::AlanHatasi,
                            "Talep kaydi 32-bit alan sinir dogrulamasini gecemedi.");
        }
        gecici.talepler.push_back(kayit);
    }

    hedef = std::move(gecici);
    return sonucYap(KalicilikDurum::Basarili, "Dosya basariyla dogrulandi ve yuklendi.");
}

KalicilikSonuc sahipsizTmpTemizle(const std::string& hedefYol, bool* temizlendi) {
    if (temizlendi != nullptr) {
        *temizlendi = false;
    }

    namespace fs = std::filesystem;
    const fs::path tmpYol = fs::path(hedefYol + ".tmp");
    std::error_code ec;

    if (!fs::exists(tmpYol, ec)) {
        if (ec) {
            return sonucYap(KalicilikDurum::GCHatasi,
                            "Gecici dosya kontrol edilemedi: " + ec.message());
        }
        return sonucYap(KalicilikDurum::Basarili, "Sahipsiz .tmp dosyasi yok.");
    }

    const bool silindi = fs::remove(tmpYol, ec);
    if (ec || !silindi) {
        return sonucYap(KalicilikDurum::GCHatasi,
                        "Sahipsiz .tmp dosyasi silinemedi: " + ec.message());
    }

    if (temizlendi != nullptr) {
        *temizlendi = true;
    }
    return sonucYap(KalicilikDurum::Basarili, "Sahipsiz .tmp dosyasi temizlendi.");
}

KalicilikSonuc kalicilikKaydet(const BellekAnlikGoruntu& veri,
                               const std::string& hedefYol,
                               const std::string& yedekDizini,
                               std::size_t maksYedek) {
    std::vector<std::uint8_t> tampon;
    const KalicilikSonuc serSonuc = anlikGoruntuSerilestir(veri, tampon);
    if (!serSonuc.basarili()) {
        return serSonuc;
    }

    namespace fs = std::filesystem;
    const fs::path hedef(hedefYol);
    std::error_code ec;

    if (hedef.has_parent_path()) {
        fs::create_directories(hedef.parent_path(), ec);
        if (ec) {
            return sonucYap(KalicilikDurum::GCHatasi,
                            "Hedef dizin olusturulamadi: " + ec.message());
        }
    }

    const std::string tmpYol = hedefYol + ".tmp";
    if (!tamponuDosyayaYazVeFlush(tmpYol, tampon)) {
        std::error_code silEc;
        fs::remove(tmpYol, silEc);
        return sonucYap(KalicilikDurum::GCHatasi,
                        "Gecici (.tmp) dosyasina yazma veya flush basarisiz.");
    }

    if (fs::exists(hedef, ec) && !ec) {
        const KalicilikSonuc yedekSonuc =
            eskiDosyayiYedekle(hedef, fs::path(yedekDizini), maksYedek);
        if (!yedekSonuc.basarili()) {
            std::error_code silEc;
            fs::remove(tmpYol, silEc);
            return yedekSonuc;
        }
    }

    if (!atomikDegistir(tmpYol, hedefYol)) {
        std::error_code silEc;
        fs::remove(tmpYol, silEc);
        return sonucYap(KalicilikDurum::GCHatasi,
                        "Gecici (.tmp) dosyasi hedefe atomik olarak tasinamadi.");
    }

    return sonucYap(KalicilikDurum::Basarili, "Atomik kayit tamamlandi.");
}

KalicilikSonuc kalicilikYukle(BellekAnlikGoruntu& hedef,
                              const std::string& kaynakYol,
                              const AlanDogrulamaSinirlari& sinirlar) {
    namespace fs = std::filesystem;
    const fs::path yol(kaynakYol);
    std::error_code ec;

    if (!fs::exists(yol, ec)) {
        if (ec) {
            return sonucYap(KalicilikDurum::GCHatasi,
                            "Kaynak dosya kontrol edilemedi: " + ec.message());
        }
        return sonucYap(KalicilikDurum::DosyaYok, "Kalicilik dosyasi henuz mevcut degil.");
    }

    const std::uintmax_t boyut = fs::file_size(yol, ec);
    if (ec) {
        return sonucYap(KalicilikDurum::GCHatasi,
                        "Dosya boyutu okunamadi: " + ec.message());
    }

    if (boyut < BASLIK_BOYUTU + SAGLAMA_BOYUTU) {
        return sonucYap(KalicilikDurum::BoyutHatasi,
                        "Dosya minimum boyuttan (20 bayt) kucuk.");
    }

    if (boyut > MAKS_DOSYA_BOYUTU) {
        return sonucYap(KalicilikDurum::SinirAsildi,
                        "Dosya boyutu izin verilen ust siniri asiyor (OOM korumasi).");
    }

    std::ifstream is(kaynakYol, std::ios::binary);
    if (!is.is_open()) {
        return sonucYap(KalicilikDurum::GCHatasi, "Kalicilik dosyasi acilamadi.");
    }

    std::vector<std::uint8_t> tampon(static_cast<std::size_t>(boyut));
    is.read(reinterpret_cast<char*>(tampon.data()), static_cast<std::streamsize>(boyut));
    if (is.gcount() != static_cast<std::streamsize>(boyut)) {
        return sonucYap(KalicilikDurum::GCHatasi,
                        "Kalicilik dosyasinin tamami okunamadi.");
    }
    is.close();

    return anlikGoruntuCoz(tampon, hedef, sinirlar);
}

} // namespace kampus::kalicilik
