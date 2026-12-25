#include "kalicilik_v2.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <limits>
#include <unordered_set>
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

constexpr std::size_t SOZCUK_BAYT = 4u;
constexpr std::size_t BASLIK2_BOYUTU = BASLIK2_SOZCUK * SOZCUK_BAYT;

constexpr std::uint32_t KOMUT_OGR_ID_KAYDIRMA = 16u;
constexpr std::uint32_t KOMUT_KAYNAK_ID_KAYDIRMA = 4u;
constexpr std::uint32_t KOMUT_12BIT_MASKE = 0xFFFu;
constexpr std::uint32_t KOMUT_DURUM_MASKE = 0xFu;

constexpr std::uint64_t MAKS_DOSYA_BOYUTU_2 =
    static_cast<std::uint64_t>(BASLIK2_SOZCUK) * SOZCUK_BAYT +
    static_cast<std::uint64_t>(MAKS_KAYIT_SAYISI) * PROFIL_SOZCUK * SOZCUK_BAYT +
    static_cast<std::uint64_t>(MAKS_TALEP2) * TALEP2_SOZCUK * SOZCUK_BAYT +
    static_cast<std::uint64_t>(MAKS_KAYIT_SAYISI) * DESTEKCI_SOZCUK * SOZCUK_BAYT +
    static_cast<std::uint64_t>(MAKS_GERIBILDIRIM) * GERIBILDIRIM_SOZCUK * SOZCUK_BAYT +
    static_cast<std::uint64_t>(MAKS_MODEL) * MODEL_SOZCUK * SOZCUK_BAYT +
    static_cast<std::uint64_t>(SAGLAMA_BOYUTU);

static_assert(sizeof(float) == sizeof(std::uint32_t),
              "IEEE-754 32-bit float gereklidir.");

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

inline std::uint32_t floatBitlerine(float deger) noexcept {
    std::uint32_t bitler = 0u;
    std::memcpy(&bitler, &deger, sizeof(bitler));
    return bitler;
}

inline float bitlerdenFloat(std::uint32_t bitler) noexcept {
    float deger = 0.0f;
    std::memcpy(&deger, &bitler, sizeof(deger));
    return deger;
}

inline std::int32_t u32denI32(std::uint32_t deger) noexcept {
    std::int32_t sonuc = 0;
    std::memcpy(&sonuc, &deger, sizeof(sonuc));
    return sonuc;
}

inline std::uint32_t i32denU32(std::int32_t deger) noexcept {
    std::uint32_t sonuc = 0u;
    std::memcpy(&sonuc, &deger, sizeof(sonuc));
    return sonuc;
}

inline std::int8_t u8denI8(std::uint8_t deger) noexcept {
    std::int8_t sonuc = 0;
    std::memcpy(&sonuc, &deger, sizeof(sonuc));
    return sonuc;
}

inline std::uint8_t i8denU8(std::int8_t deger) noexcept {
    std::uint8_t sonuc = 0u;
    std::memcpy(&sonuc, &deger, sizeof(sonuc));
    return sonuc;
}

inline std::uint32_t dortI8Paketle(std::int8_t b0, std::int8_t b1,
                                   std::int8_t b2, std::int8_t b3) noexcept {
    return static_cast<std::uint32_t>(i8denU8(b0)) |
           (static_cast<std::uint32_t>(i8denU8(b1)) << 8u) |
           (static_cast<std::uint32_t>(i8denU8(b2)) << 16u) |
           (static_cast<std::uint32_t>(i8denU8(b3)) << 24u);
}

inline void dortI8Coz(std::uint32_t sozcuk, std::int8_t& b0, std::int8_t& b1,
                      std::int8_t& b2, std::int8_t& b3) noexcept {
    b0 = u8denI8(static_cast<std::uint8_t>(sozcuk & 0xFFu));
    b1 = u8denI8(static_cast<std::uint8_t>((sozcuk >> 8u) & 0xFFu));
    b2 = u8denI8(static_cast<std::uint8_t>((sozcuk >> 16u) & 0xFFu));
    b3 = u8denI8(static_cast<std::uint8_t>((sozcuk >> 24u) & 0xFFu));
}

inline std::uint32_t komutOgrId(std::uint32_t komut32) noexcept {
    return (komut32 >> KOMUT_OGR_ID_KAYDIRMA) & KOMUT_12BIT_MASKE;
}

inline std::uint32_t komutTalepNo(std::uint32_t komut32) noexcept {
    return (komut32 >> KOMUT_KAYNAK_ID_KAYDIRMA) & KOMUT_12BIT_MASKE;
}

inline std::uint32_t komutDurum(std::uint32_t komut32) noexcept {
    return komut32 & KOMUT_DURUM_MASKE;
}

KalicilikSonuc sonucYap(KalicilikDurum durum, std::string mesaj) {
    return KalicilikSonuc{durum, std::move(mesaj)};
}

std::uint64_t beklenenBoyutHesapla(std::uint32_t p, std::uint32_t t,
                                   std::uint32_t k, std::uint32_t g,
                                   std::uint32_t m) noexcept {
    return static_cast<std::uint64_t>(BASLIK2_SOZCUK) * SOZCUK_BAYT +
           static_cast<std::uint64_t>(p) * PROFIL_SOZCUK * SOZCUK_BAYT +
           static_cast<std::uint64_t>(t) * TALEP2_SOZCUK * SOZCUK_BAYT +
           static_cast<std::uint64_t>(k) * DESTEKCI_SOZCUK * SOZCUK_BAYT +
           static_cast<std::uint64_t>(g) * GERIBILDIRIM_SOZCUK * SOZCUK_BAYT +
           static_cast<std::uint64_t>(m) * MODEL_SOZCUK * SOZCUK_BAYT +
           static_cast<std::uint64_t>(SAGLAMA_BOYUTU);
}

bool modelFloatlariSonluMu(const yz::UyumModeli& model) noexcept {
    for (int r = 0; r < yz::OZNITELIK_SAYISI; ++r) {
        for (int c = 0; c < yz::GIZLI_SAYISI; ++c) {
            if (!std::isfinite(model.W1[r][c])) {
                return false;
            }
        }
    }
    for (int j = 0; j < yz::GIZLI_SAYISI; ++j) {
        if (!std::isfinite(model.b1[j]) || !std::isfinite(model.W2[j])) {
            return false;
        }
    }
    return std::isfinite(model.b2);
}

KalicilikSonuc anlik2AlanlariniDogrula(const Anlik2& veri) {
    if (veri.profiller.size() > MAKS_KAYIT_SAYISI ||
        veri.destekciler.size() > MAKS_KAYIT_SAYISI ||
        veri.talepler.size() > MAKS_TALEP2 ||
        veri.geriBildirimler.size() > MAKS_GERIBILDIRIM ||
        veri.modeller.size() > MAKS_MODEL) {
        return sonucYap(KalicilikDurum::SinirAsildi,
                        "Kayit sayisi izin verilen ust sinirlari asiyor.");
    }

    std::unordered_set<std::uint32_t> destekciNolari;
    destekciNolari.reserve(veri.destekciler.size());
    for (const yz::DestekciKaydi& d : veri.destekciler) {
        if ((d.saat[2] & 0xFFFF0000u) != 0u) {
            return sonucYap(KalicilikDurum::AlanHatasi,
                            "Destekci saat[2] alaninin ust 16 biti 0 olmalidir.");
        }
        if (d.tamam > d.kabul || d.kabul > d.oneri) {
            return sonucYap(KalicilikDurum::AlanHatasi,
                            "Destekci sayaclari tamam <= kabul <= oneri kuralini bozuyor.");
        }
        for (int i = 0; i < yz::DENEYIM_SAYISI; ++i) {
            if (static_cast<std::uint32_t>(d.deneyim[i]) > 15u) {
                return sonucYap(KalicilikDurum::AlanHatasi,
                                "Destekci deneyim degeri 0..15 araliginda olmalidir.");
            }
        }
        if (!destekciNolari.insert(d.ogrNo).second) {
            return sonucYap(KalicilikDurum::AlanHatasi,
                            "Destekci listesinde tekrarli ogrNo bulundu.");
        }
    }

    std::unordered_set<std::uint32_t> talepNolari;
    talepNolari.reserve(veri.talepler.size());
    for (const Talep2Kaydi& t : veri.talepler) {
        const std::uint32_t durum = komutDurum(t.komut32);
        if (durum > 3u) {
            return sonucYap(KalicilikDurum::AlanHatasi,
                            "Talep durum bitleri 0..3 araliginda olmalidir.");
        }
        const std::uint32_t talepNo = komutTalepNo(t.komut32);
        if (talepNo == 0u || talepNo > MAKS_TALEP2) {
            return sonucYap(KalicilikDurum::AlanHatasi,
                            "Talep no (KAYNAK_ID) 1..4095 araliginda olmalidir.");
        }
        if (!talepNolari.insert(talepNo).second) {
            return sonucYap(KalicilikDurum::AlanHatasi,
                            "Tekrarli talep no (KAYNAK_ID) bulundu.");
        }
        if (durum == static_cast<std::uint32_t>(yz::TalepDurumu::ESLESTI)) {
            if (destekciNolari.find(t.destekciNo) == destekciNolari.end()) {
                return sonucYap(KalicilikDurum::AlanHatasi,
                                "ESLESTI durumundaki talebin destekcisi destekci listesinde yok.");
            }
        }
    }

    for (const yz::GeriBildirim& g : veri.geriBildirimler) {
        if (static_cast<std::uint32_t>(g.sonuc) > 3u) {
            return sonucYap(KalicilikDurum::AlanHatasi,
                            "Geri bildirim sonuc alani 0..3 araliginda olmalidir.");
        }
        if (static_cast<std::uint32_t>(g.kategori) > 15u) {
            return sonucYap(KalicilikDurum::AlanHatasi,
                            "Geri bildirim kategori alani 0..15 araliginda olmalidir.");
        }
    }

    for (const yz::UyumModeli& m : veri.modeller) {
        if (m.kaydirma[0] < 0 || m.kaydirma[0] > 31 ||
            m.kaydirma[1] < 0 || m.kaydirma[1] > 31) {
            return sonucYap(KalicilikDurum::AlanHatasi,
                            "Model kaydirma degerleri 0..31 araliginda olmalidir.");
        }
        if (!modelFloatlariSonluMu(m)) {
            return sonucYap(KalicilikDurum::AlanHatasi,
                            "Model kayan nokta agirliklarinda NaN veya Inf bulundu.");
        }
    }

    return sonucYap(KalicilikDurum::Basarili, "Alan dogrulamasi basarili.");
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
    // Ayni saniyedeki yedeklerde ek, var olan EN BUYUK ekten devam eder: ad sirasi her zaman yazilma sirasidir.
    int ek = -1;
    const std::string on = "kampus_dayanisma_" + damga;
    for (const fs::directory_entry& giris : fs::directory_iterator(yedekKlasor, ec)) {
        const std::string ad = giris.path().stem().string();
        if (ad == on) ek = ek < 0 ? 0 : ek;
        else if (ad.size() == on.size() + 5u && ad.compare(0u, on.size() + 1u, on + "_") == 0) ek = (std::max)(ek, std::atoi(ad.c_str() + on.size() + 1u));
    }
    ec.clear();
    if (ek >= 0) {
        char ekBuf[16]{};
        std::snprintf(ekBuf, sizeof(ekBuf), "_%04d", ek + 1);
        hedef = yedekKlasor / (on + ekBuf + ".bin");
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

KalicilikSonuc serilestir2(const Anlik2& veri, std::vector<std::uint8_t>& cikti) {
    const KalicilikSonuc dogrulama = anlik2AlanlariniDogrula(veri);
    if (!dogrulama.basarili()) {
        return dogrulama;
    }

    const std::uint32_t p = static_cast<std::uint32_t>(veri.profiller.size());
    const std::uint32_t t = static_cast<std::uint32_t>(veri.talepler.size());
    const std::uint32_t k = static_cast<std::uint32_t>(veri.destekciler.size());
    const std::uint32_t g = static_cast<std::uint32_t>(veri.geriBildirimler.size());
    const std::uint32_t m = static_cast<std::uint32_t>(veri.modeller.size());

    const std::uint64_t toplamBoyut64 = beklenenBoyutHesapla(p, t, k, g, m);
    if (toplamBoyut64 > MAKS_DOSYA_BOYUTU_2 ||
        toplamBoyut64 > static_cast<std::uint64_t>(std::numeric_limits<std::size_t>::max())) {
        return sonucYap(KalicilikDurum::SinirAsildi,
                        "Hesaplanan surum 2 dosya boyutu siniri asiyor.");
    }

    std::vector<std::uint8_t> tampon;
    tampon.reserve(static_cast<std::size_t>(toplamBoyut64));

    // Baslik: 7 sozcuk
    le32Yaz(tampon, SIHIRLI_IMZA);
    le32Yaz(tampon, FORMAT_SURUMU_2);
    le32Yaz(tampon, p);
    le32Yaz(tampon, t);
    le32Yaz(tampon, k);
    le32Yaz(tampon, g);
    le32Yaz(tampon, m);

    // P x profil (2 sozcuk)
    for (const ProfilKaydi& profil : veri.profiller) {
        le32Yaz(tampon, profil.ogrNo);
        le32Yaz(tampon, profil.paket32);
    }

    // T x talep (6 sozcuk)
    for (const Talep2Kaydi& talep : veri.talepler) {
        le32Yaz(tampon, talep.komut32);
        le32Yaz(tampon, talep.paket32);
        le32Yaz(tampon, talep.acilisGun);
        le32Yaz(tampon, talep.ogrNo);
        le32Yaz(tampon, talep.destekciNo);
        le32Yaz(tampon, talep.geriBildirimSirasi);
    }

    // K x destekci (11 sozcuk)
    for (const yz::DestekciKaydi& d : veri.destekciler) {
        le32Yaz(tampon, d.ogrNo);
        le32Yaz(tampon, d.saat[0]);
        le32Yaz(tampon, d.saat[1]);
        le32Yaz(tampon, d.saat[2]);

        const std::uint32_t w4 =
            (static_cast<std::uint32_t>(d.yetkinlik) << 16u) |
            ((static_cast<std::uint32_t>(d.sinavGun) & 0x7Fu) << 9u) |
            static_cast<std::uint32_t>(d.aktifGorev);
        le32Yaz(tampon, w4);

        const std::uint32_t w5 =
            (static_cast<std::uint32_t>(d.kabulGun[0]) << 16u) |
            static_cast<std::uint32_t>(d.kabulGun[1]);
        le32Yaz(tampon, w5);

        le32Yaz(tampon, d.oneri);
        le32Yaz(tampon, d.kabul);
        le32Yaz(tampon, d.tamam);

        std::uint32_t w9 = 0u;
        std::uint32_t w10 = 0u;
        for (int i = 0; i < 8; ++i) {
            const std::uint32_t kaydir = static_cast<std::uint32_t>(i) * 4u;
            w9 |= ((static_cast<std::uint32_t>(d.deneyim[i]) & 0x0Fu) << kaydir);
            w10 |= ((static_cast<std::uint32_t>(d.deneyim[8 + i]) & 0x0Fu) << kaydir);
        }
        le32Yaz(tampon, w9);
        le32Yaz(tampon, w10);
    }

    // G x geri bildirim (7 sozcuk)
    for (const yz::GeriBildirim& gb : veri.geriBildirimler) {
        le32Yaz(tampon, gb.talepNo);
        le32Yaz(tampon, gb.ogrNo);
        const std::uint32_t w2 =
            static_cast<std::uint32_t>(gb.sonuc) |
            (static_cast<std::uint32_t>(gb.kategori) << 8u);
        le32Yaz(tampon, w2);
        for (int w = 0; w < 4; ++w) {
            const int b = w * 4;
            le32Yaz(tampon, dortI8Paketle(gb.oz[b + 0], gb.oz[b + 1],
                                          gb.oz[b + 2], gb.oz[b + 3]));
        }
    }

    // M x model (194 sozcuk: 49 tam sayi + 145 kayan nokta)
    for (const yz::UyumModeli& mdl : veri.modeller) {
        le32Yaz(tampon, mdl.surum);
        le32Yaz(tampon, mdl.tohum);

        // w1 satir oncelikli 32 sozcuk (16 satir x 8 sutun)
        for (int r = 0; r < yz::OZNITELIK_SAYISI; ++r) {
            le32Yaz(tampon, dortI8Paketle(mdl.w1[r][0], mdl.w1[r][1],
                                          mdl.w1[r][2], mdl.w1[r][3]));
            le32Yaz(tampon, dortI8Paketle(mdl.w1[r][4], mdl.w1[r][5],
                                          mdl.w1[r][6], mdl.w1[r][7]));
        }

        // w2 2 sozcuk
        le32Yaz(tampon, dortI8Paketle(mdl.w2[0], mdl.w2[1], mdl.w2[2], mdl.w2[3]));
        le32Yaz(tampon, dortI8Paketle(mdl.w2[4], mdl.w2[5], mdl.w2[6], mdl.w2[7]));

        // q1 8 sozcuk, q2 1 sozcuk
        for (int j = 0; j < yz::GIZLI_SAYISI; ++j) {
            le32Yaz(tampon, i32denU32(mdl.q1[j]));
        }
        le32Yaz(tampon, i32denU32(mdl.q2));

        // carpan[0], kaydirma[0], carpan[1], kaydirma[1]
        le32Yaz(tampon, i32denU32(mdl.carpan[0]));
        le32Yaz(tampon, i32denU32(mdl.kaydirma[0]));
        le32Yaz(tampon, i32denU32(mdl.carpan[1]));
        le32Yaz(tampon, i32denU32(mdl.kaydirma[1]));

        // Float bit desenleri: W1 satir oncelikli 128, b1 8, W2 8, b2 1
        for (int r = 0; r < yz::OZNITELIK_SAYISI; ++r) {
            for (int c = 0; c < yz::GIZLI_SAYISI; ++c) {
                le32Yaz(tampon, floatBitlerine(mdl.W1[r][c]));
            }
        }
        for (int j = 0; j < yz::GIZLI_SAYISI; ++j) {
            le32Yaz(tampon, floatBitlerine(mdl.b1[j]));
        }
        for (int j = 0; j < yz::GIZLI_SAYISI; ++j) {
            le32Yaz(tampon, floatBitlerine(mdl.W2[j]));
        }
        le32Yaz(tampon, floatBitlerine(mdl.b2));
    }

    // Son sozcuk: onceki butun baytlarin fnv1a32 degeri
    const std::uint32_t ozet = fnv1a32(tampon.data(), tampon.size());
    le32Yaz(tampon, ozet);

    cikti = std::move(tampon);
    return sonucYap(KalicilikDurum::Basarili, "Surum 2 serilestirme basarili.");
}

KalicilikSonuc coz2(const std::vector<std::uint8_t>& tampon, Anlik2& hedef) {
    if (tampon.size() < BASLIK_BOYUTU + SAGLAMA_BOYUTU) {
        return sonucYap(KalicilikDurum::BoyutHatasi,
                        "Dosya minimum baslik + saglama boyutundan (20 bayt) kucuk.");
    }

    const std::uint32_t imza = le32Oku(tampon.data() + 0u);
    if (imza != SIHIRLI_IMZA) {
        return sonucYap(KalicilikDurum::ImzaHatasi,
                        "Dosya sihirli imzasi 'KDA1' (0x4B444131) degil.");
    }

    const std::uint32_t surum = le32Oku(tampon.data() + 4u);
    if (surum == FORMAT_SURUMU) {
        BellekAnlikGoruntu v1;
        const KalicilikSonuc v1Sonuc = anlikGoruntuCoz(tampon, v1);
        if (!v1Sonuc.basarili()) {
            return v1Sonuc;
        }

        Anlik2 gecici;
        gecici.profiller = std::move(v1.profiller);
        gecici.talepler.reserve(v1.talepler.size());
        for (const TalepKaydi& eski : v1.talepler) {
            Talep2Kaydi yeni;
            yeni.komut32 = eski.komut32;
            yeni.paket32 = eski.paket32;
            yeni.acilisGun = eski.beklemeGunu;   // surum 1'de acilis gunu yok: motor bugun - bekleme olarak cevirir
            yeni.ogrNo = komutOgrId(eski.komut32);
            yeni.destekciNo = 0u;
            yeni.geriBildirimSirasi = 0xFFFFFFFFu;
            gecici.talepler.push_back(yeni);
        }
        gecici.surum1denGeldi = true;

        hedef = std::move(gecici);
        return sonucYap(KalicilikDurum::Basarili,
                        "Surum 1 dosyasi surum 2 yapisina basariyla aktarildi.");
    }

    if (surum != FORMAT_SURUMU_2) {
        return sonucYap(KalicilikDurum::SurumHatasi,
                        "Desteklenmeyen dosya format surumu (yalnizca 1 veya 2).");
    }

    if (tampon.size() < BASLIK2_BOYUTU + SAGLAMA_BOYUTU) {
        return sonucYap(KalicilikDurum::BoyutHatasi,
                        "Surum 2 dosyasi minimum baslik + saglama boyutundan (32 bayt) kucuk.");
    }

    const std::uint32_t p = le32Oku(tampon.data() + 8u);
    const std::uint32_t t = le32Oku(tampon.data() + 12u);
    const std::uint32_t k = le32Oku(tampon.data() + 16u);
    const std::uint32_t g = le32Oku(tampon.data() + 20u);
    const std::uint32_t m = le32Oku(tampon.data() + 24u);

    // Bellek ayrilmadan once sayi sinirlari ve 64-bit boyut denetimi
    if (p > MAKS_KAYIT_SAYISI ||
        k > MAKS_KAYIT_SAYISI ||
        t > MAKS_TALEP2 ||
        g > MAKS_GERIBILDIRIM ||
        m > MAKS_MODEL) {
        return sonucYap(KalicilikDurum::SinirAsildi,
                        "Basliktaki kayit sayisi izin verilen ust sinirlari asiyor.");
    }

    const std::uint64_t beklenenBoyut = beklenenBoyutHesapla(p, t, k, g, m);
    if (static_cast<std::uint64_t>(tampon.size()) != beklenenBoyut) {
        return sonucYap(KalicilikDurum::BoyutHatasi,
                        "Dosya boyutu basliktaki kayit sayilariyla tam eslesmiyor.");
    }

    const std::size_t veriBoyutu = tampon.size() - SAGLAMA_BOYUTU;
    const std::uint32_t okunanOzet = le32Oku(tampon.data() + veriBoyutu);
    const std::uint32_t hesaplananOzet = fnv1a32(tampon.data(), veriBoyutu);
    if (okunanOzet != hesaplananOzet) {
        return sonucYap(KalicilikDurum::ChecksumHatasi,
                        "FNV-1a 32-bit saglama toplami uyusmuyor.");
    }

    Anlik2 gecici;
    gecici.surum1denGeldi = false;
    gecici.profiller.reserve(p);
    gecici.talepler.reserve(t);
    gecici.destekciler.reserve(k);
    gecici.geriBildirimler.reserve(g);
    gecici.modeller.reserve(m);

    const std::uint8_t* veriPtr = tampon.data();
    std::size_t konum = BASLIK2_BOYUTU;

    // P x profil
    for (std::uint32_t i = 0u; i < p; ++i) {
        ProfilKaydi kayit;
        kayit.ogrNo = le32Oku(veriPtr + konum);
        konum += SOZCUK_BAYT;
        kayit.paket32 = le32Oku(veriPtr + konum);
        konum += SOZCUK_BAYT;
        gecici.profiller.push_back(kayit);
    }

    // T x talep
    for (std::uint32_t i = 0u; i < t; ++i) {
        Talep2Kaydi kayit;
        kayit.komut32 = le32Oku(veriPtr + konum);
        konum += SOZCUK_BAYT;
        kayit.paket32 = le32Oku(veriPtr + konum);
        konum += SOZCUK_BAYT;
        kayit.acilisGun = le32Oku(veriPtr + konum);
        konum += SOZCUK_BAYT;
        kayit.ogrNo = le32Oku(veriPtr + konum);
        konum += SOZCUK_BAYT;
        kayit.destekciNo = le32Oku(veriPtr + konum);
        konum += SOZCUK_BAYT;
        kayit.geriBildirimSirasi = le32Oku(veriPtr + konum);
        konum += SOZCUK_BAYT;
        gecici.talepler.push_back(kayit);
    }

    // K x destekci
    for (std::uint32_t i = 0u; i < k; ++i) {
        yz::DestekciKaydi d;
        d.ogrNo = le32Oku(veriPtr + konum);
        konum += SOZCUK_BAYT;
        d.saat[0] = le32Oku(veriPtr + konum);
        konum += SOZCUK_BAYT;
        d.saat[1] = le32Oku(veriPtr + konum);
        konum += SOZCUK_BAYT;
        d.saat[2] = le32Oku(veriPtr + konum);
        konum += SOZCUK_BAYT;

        const std::uint32_t w4 = le32Oku(veriPtr + konum);
        konum += SOZCUK_BAYT;
        const std::uint32_t aktifGorevHam = w4 & 0x1FFu;
        if (aktifGorevHam > 255u) {
            return sonucYap(KalicilikDurum::AlanHatasi,
                            "Destekci aktifGorev alani 255 sinirini asiyor.");
        }
        d.yetkinlik = static_cast<std::uint16_t>((w4 >> 16u) & 0xFFFFu);
        d.sinavGun = static_cast<std::uint8_t>((w4 >> 9u) & 0x7Fu);
        d.aktifGorev = static_cast<std::uint8_t>(aktifGorevHam);

        const std::uint32_t w5 = le32Oku(veriPtr + konum);
        konum += SOZCUK_BAYT;
        d.kabulGun[0] = static_cast<std::uint16_t>((w5 >> 16u) & 0xFFFFu);
        d.kabulGun[1] = static_cast<std::uint16_t>(w5 & 0xFFFFu);

        d.oneri = le32Oku(veriPtr + konum);
        konum += SOZCUK_BAYT;
        d.kabul = le32Oku(veriPtr + konum);
        konum += SOZCUK_BAYT;
        d.tamam = le32Oku(veriPtr + konum);
        konum += SOZCUK_BAYT;

        const std::uint32_t w9 = le32Oku(veriPtr + konum);
        konum += SOZCUK_BAYT;
        const std::uint32_t w10 = le32Oku(veriPtr + konum);
        konum += SOZCUK_BAYT;
        for (int n = 0; n < 8; ++n) {
            const std::uint32_t kaydir = static_cast<std::uint32_t>(n) * 4u;
            d.deneyim[n] = static_cast<std::uint8_t>((w9 >> kaydir) & 0x0Fu);
            d.deneyim[8 + n] = static_cast<std::uint8_t>((w10 >> kaydir) & 0x0Fu);
        }
        gecici.destekciler.push_back(d);
    }

    // G x geri bildirim
    for (std::uint32_t i = 0u; i < g; ++i) {
        yz::GeriBildirim gb;
        gb.talepNo = le32Oku(veriPtr + konum);
        konum += SOZCUK_BAYT;
        gb.ogrNo = le32Oku(veriPtr + konum);
        konum += SOZCUK_BAYT;

        const std::uint32_t w2 = le32Oku(veriPtr + konum);
        konum += SOZCUK_BAYT;
        const std::uint32_t sonucHam = w2 & 0xFFu;
        const std::uint32_t katHam = (w2 >> 8u) & 0xFFu;
        if (sonucHam > 3u || katHam > 15u || (w2 >> 16u) != 0u) {
            return sonucYap(KalicilikDurum::AlanHatasi,
                            "Geri bildirim sonuc/kategori alani gecersiz.");
        }
        gb.sonuc = static_cast<yz::Sonuc>(sonucHam);
        gb.kategori = static_cast<std::uint8_t>(katHam);

        for (int w = 0; w < 4; ++w) {
            const std::uint32_t sozcuk = le32Oku(veriPtr + konum);
            konum += SOZCUK_BAYT;
            const int b = w * 4;
            dortI8Coz(sozcuk, gb.oz[b + 0], gb.oz[b + 1], gb.oz[b + 2], gb.oz[b + 3]);
        }
        gecici.geriBildirimler.push_back(gb);
    }

    // M x model
    for (std::uint32_t i = 0u; i < m; ++i) {
        yz::UyumModeli mdl;
        mdl.surum = le32Oku(veriPtr + konum);
        konum += SOZCUK_BAYT;
        mdl.tohum = le32Oku(veriPtr + konum);
        konum += SOZCUK_BAYT;

        for (int r = 0; r < yz::OZNITELIK_SAYISI; ++r) {
            const std::uint32_t s0 = le32Oku(veriPtr + konum);
            konum += SOZCUK_BAYT;
            const std::uint32_t s1 = le32Oku(veriPtr + konum);
            konum += SOZCUK_BAYT;
            dortI8Coz(s0, mdl.w1[r][0], mdl.w1[r][1], mdl.w1[r][2], mdl.w1[r][3]);
            dortI8Coz(s1, mdl.w1[r][4], mdl.w1[r][5], mdl.w1[r][6], mdl.w1[r][7]);
        }

        const std::uint32_t w2s0 = le32Oku(veriPtr + konum);
        konum += SOZCUK_BAYT;
        const std::uint32_t w2s1 = le32Oku(veriPtr + konum);
        konum += SOZCUK_BAYT;
        dortI8Coz(w2s0, mdl.w2[0], mdl.w2[1], mdl.w2[2], mdl.w2[3]);
        dortI8Coz(w2s1, mdl.w2[4], mdl.w2[5], mdl.w2[6], mdl.w2[7]);

        for (int j = 0; j < yz::GIZLI_SAYISI; ++j) {
            mdl.q1[j] = u32denI32(le32Oku(veriPtr + konum));
            konum += SOZCUK_BAYT;
        }
        mdl.q2 = u32denI32(le32Oku(veriPtr + konum));
        konum += SOZCUK_BAYT;

        mdl.carpan[0] = u32denI32(le32Oku(veriPtr + konum));
        konum += SOZCUK_BAYT;
        mdl.kaydirma[0] = u32denI32(le32Oku(veriPtr + konum));
        konum += SOZCUK_BAYT;
        mdl.carpan[1] = u32denI32(le32Oku(veriPtr + konum));
        konum += SOZCUK_BAYT;
        mdl.kaydirma[1] = u32denI32(le32Oku(veriPtr + konum));
        konum += SOZCUK_BAYT;

        for (int r = 0; r < yz::OZNITELIK_SAYISI; ++r) {
            for (int c = 0; c < yz::GIZLI_SAYISI; ++c) {
                mdl.W1[r][c] = bitlerdenFloat(le32Oku(veriPtr + konum));
                konum += SOZCUK_BAYT;
            }
        }
        for (int j = 0; j < yz::GIZLI_SAYISI; ++j) {
            mdl.b1[j] = bitlerdenFloat(le32Oku(veriPtr + konum));
            konum += SOZCUK_BAYT;
        }
        for (int j = 0; j < yz::GIZLI_SAYISI; ++j) {
            mdl.W2[j] = bitlerdenFloat(le32Oku(veriPtr + konum));
            konum += SOZCUK_BAYT;
        }
        mdl.b2 = bitlerdenFloat(le32Oku(veriPtr + konum));
        konum += SOZCUK_BAYT;

        gecici.modeller.push_back(mdl);
    }

    const KalicilikSonuc dogrulama = anlik2AlanlariniDogrula(gecici);
    if (!dogrulama.basarili()) {
        return dogrulama;
    }

    hedef = std::move(gecici);
    return sonucYap(KalicilikDurum::Basarili,
                    "Surum 2 dosyasi basariyla dogrulandi ve cozuldu.");
}

KalicilikSonuc kaydet2(const Anlik2& veri, const std::string& yol,
                       const std::string& yedekDizini, std::size_t maksYedek) {
    std::vector<std::uint8_t> tampon;
    const KalicilikSonuc serSonuc = serilestir2(veri, tampon);
    if (!serSonuc.basarili()) {
        return serSonuc;
    }

    namespace fs = std::filesystem;
    const fs::path hedef(yol);
    std::error_code ec;

    if (hedef.has_parent_path()) {
        fs::create_directories(hedef.parent_path(), ec);
        if (ec) {
            return sonucYap(KalicilikDurum::GCHatasi,
                            "Hedef dizin olusturulamadi: " + ec.message());
        }
    }

    const std::string tmpYol = yol + ".tmp";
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

    if (!atomikDegistir(tmpYol, yol)) {
        std::error_code silEc;
        fs::remove(tmpYol, silEc);
        return sonucYap(KalicilikDurum::GCHatasi,
                        "Gecici (.tmp) dosyasi hedefe atomik olarak tasinamadi.");
    }

    return sonucYap(KalicilikDurum::Basarili, "Surum 2 atomik kayit tamamlandi.");
}

KalicilikSonuc yukle2(Anlik2& hedef, const std::string& yol) {
    namespace fs = std::filesystem;
    const fs::path kaynak(yol);
    std::error_code ec;

    if (!fs::exists(kaynak, ec)) {
        if (ec) {
            return sonucYap(KalicilikDurum::GCHatasi,
                            "Kaynak dosya kontrol edilemedi: " + ec.message());
        }
        return sonucYap(KalicilikDurum::DosyaYok,
                        "Kalicilik dosyasi henuz mevcut degil.");
    }

    const std::uintmax_t boyut = fs::file_size(kaynak, ec);
    if (ec) {
        return sonucYap(KalicilikDurum::GCHatasi,
                        "Dosya boyutu okunamadi: " + ec.message());
    }

    if (boyut < BASLIK_BOYUTU + SAGLAMA_BOYUTU) {
        return sonucYap(KalicilikDurum::BoyutHatasi,
                        "Dosya minimum boyuttan (20 bayt) kucuk.");
    }

    if (boyut > MAKS_DOSYA_BOYUTU_2 ||
        boyut > static_cast<std::uintmax_t>(std::numeric_limits<std::size_t>::max())) {
        return sonucYap(KalicilikDurum::SinirAsildi,
                        "Dosya boyutu izin verilen ust siniri asiyor.");
    }

    std::ifstream is(yol, std::ios::binary);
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

    return coz2(tampon, hedef);
}

} // namespace kampus::kalicilik
