#include <cmath>
#include <cstdint>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <limits>
#include <string>
#include <vector>

#include "../src/kalicilik/kalicilik_v2.h"

namespace fs = std::filesystem;

namespace {

int g_gecen = 0;
int g_kalan = 0;

void kontrol(bool kosul, const char* aciklama, int satir) {
    if (kosul) {
        ++g_gecen;
    } else {
        ++g_kalan;
        std::cerr << "[HATA] satir " << satir << ": " << aciklama << '\n';
    }
}

#define KONTROL(kosul, aciklama) kontrol((kosul), (aciklama), __LINE__)

void geciciDizinSil(const fs::path& yol) {
    std::error_code ec;
    fs::remove_all(yol, ec);
}

std::uint32_t komutKur(std::uint8_t opcode, std::uint16_t ogrId,
                       std::uint16_t talepNo, std::uint8_t durum) noexcept {
    return ((static_cast<std::uint32_t>(opcode) & 0x0Fu) << 28u) |
           ((static_cast<std::uint32_t>(ogrId) & 0x0FFFu) << 16u) |
           ((static_cast<std::uint32_t>(talepNo) & 0x0FFFu) << 4u) |
           (static_cast<std::uint32_t>(durum) & 0x0Fu);
}

void le32YazKonuma(std::vector<std::uint8_t>& buf, std::size_t konum, std::uint32_t deger) {
    buf[konum + 0u] = static_cast<std::uint8_t>(deger & 0xFFu);
    buf[konum + 1u] = static_cast<std::uint8_t>((deger >> 8u) & 0xFFu);
    buf[konum + 2u] = static_cast<std::uint8_t>((deger >> 16u) & 0xFFu);
    buf[konum + 3u] = static_cast<std::uint8_t>((deger >> 24u) & 0xFFu);
}

std::uint32_t le32OkuKonumdan(const std::vector<std::uint8_t>& buf, std::size_t konum) noexcept {
    return static_cast<std::uint32_t>(buf[konum + 0u]) |
           (static_cast<std::uint32_t>(buf[konum + 1u]) << 8u) |
           (static_cast<std::uint32_t>(buf[konum + 2u]) << 16u) |
           (static_cast<std::uint32_t>(buf[konum + 3u]) << 24u);
}

void saglamayiYenile(std::vector<std::uint8_t>& buf) {
    const std::size_t veriBoyutu = buf.size() - kampus::kalicilik::SAGLAMA_BOYUTU;
    const std::uint32_t ozet = kampus::kalicilik::fnv1a32(buf.data(), veriBoyutu);
    le32YazKonuma(buf, veriBoyutu, ozet);
}

bool floatBitEsit(float a, float b) noexcept {
    std::uint32_t ba = 0u;
    std::uint32_t bb = 0u;
    std::memcpy(&ba, &a, sizeof(ba));
    std::memcpy(&bb, &b, sizeof(bb));
    return ba == bb;
}

kampus::kalicilik::Anlik2 ornekDoluAnlikOlustur() {
    using namespace kampus::kalicilik;
    using namespace kampus::yz;

    Anlik2 veri;
    veri.surum1denGeldi = false;

    // 3 profil
    veri.profiller.push_back({100001u, 0x3C2D0605u});
    veri.profiller.push_back({100002u, 0x1A0B0421u});
    veri.profiller.push_back({200555u, 0xF0FF007Fu});

    // 3 destekci
    DestekciKaydi d0;
    d0.ogrNo = 100001u;
    d0.saat[0] = 0x12345678u;
    d0.saat[1] = 0x9ABCDEF0u;
    d0.saat[2] = 0x0000ABCDu;
    d0.yetkinlik = 0x003Fu;
    d0.sinavGun = 0x55u;
    d0.aktifGorev = 3u;
    d0.kabulGun[0] = 10u;
    d0.kabulGun[1] = 14u;
    d0.oneri = 20u;
    d0.kabul = 15u;
    d0.tamam = 12u;
    for (int i = 0; i < DENEYIM_SAYISI; ++i) {
        d0.deneyim[i] = static_cast<std::uint8_t>(i);
    }
    veri.destekciler.push_back(d0);

    DestekciKaydi d1;
    d1.ogrNo = 100002u;
    d1.saat[0] = 0xFFFFFFFFu;
    d1.saat[1] = 0x00000001u;
    d1.saat[2] = 0x0000FFFFu;
    d1.yetkinlik = 0xA55Au;
    d1.sinavGun = 0x7Fu;
    d1.aktifGorev = 255u;
    d1.kabulGun[0] = GUN_YOK;
    d1.kabulGun[1] = 0u;
    d1.oneri = 5u;
    d1.kabul = 5u;
    d1.tamam = 5u;
    for (int i = 0; i < DENEYIM_SAYISI; ++i) {
        d1.deneyim[i] = static_cast<std::uint8_t>(15 - i);
    }
    veri.destekciler.push_back(d1);

    DestekciKaydi d2;
    d2.ogrNo = 200555u;
    d2.oneri = 0u;
    d2.kabul = 0u;
    d2.tamam = 0u;
    veri.destekciler.push_back(d2);

    // 4 talep (tum 4 TalepDurumu degeri)
    veri.talepler.push_back({
        komutKur(0u, 101u, 1u, static_cast<std::uint8_t>(TalepDurumu::ACIK)),
        0x11223344u, 10u, 100001u, 0u, 0xFFFFFFFFu
    });
    veri.talepler.push_back({
        komutKur(1u, 202u, 42u, static_cast<std::uint8_t>(TalepDurumu::ESLESTI)),
        0x55667788u, 12u, 100002u, 100001u, 0u
    });
    veri.talepler.push_back({
        komutKur(2u, 303u, 2048u, static_cast<std::uint8_t>(TalepDurumu::TAMAM)),
        0x99AABBCCu, 25u, 200555u, 100002u, 1u
    });
    veri.talepler.push_back({
        komutKur(3u, 404u, 4095u, static_cast<std::uint8_t>(TalepDurumu::ONERILDI)),
        0xDDEEFF00u, 30u, 300000u, 0u, 2u
    });

    // 3 geri bildirim
    GeriBildirim g0;
    g0.talepNo = 42u;
    g0.ogrNo = 100001u;
    g0.sonuc = Sonuc::TAMAMLANDI;
    g0.kategori = 5u;
    for (int i = 0; i < OZNITELIK_SAYISI; ++i) {
        g0.oz[i] = static_cast<std::int8_t>(i * 7 - 50);
    }
    veri.geriBildirimler.push_back(g0);

    GeriBildirim g1;
    g1.talepNo = 2048u;
    g1.ogrNo = 100002u;
    g1.sonuc = Sonuc::YARIDA;
    g1.kategori = 15u;
    g1.oz[0] = -128;
    g1.oz[1] = -1;
    g1.oz[2] = 0;
    g1.oz[3] = 127;
    veri.geriBildirimler.push_back(g1);

    GeriBildirim g2;
    g2.talepNo = 4095u;
    g2.ogrNo = 200555u;
    g2.sonuc = Sonuc::RET;
    g2.kategori = 0u;
    g2.eksik = true;
    veri.geriBildirimler.push_back(g2);

    // 2 model
    for (int mIdx = 0; mIdx < 2; ++mIdx) {
        UyumModeli mdl;
        mdl.surum = static_cast<std::uint32_t>(10 + mIdx);
        mdl.tohum = static_cast<std::uint32_t>(0xCAFE0000u + static_cast<std::uint32_t>(mIdx));
        for (int r = 0; r < OZNITELIK_SAYISI; ++r) {
            for (int c = 0; c < GIZLI_SAYISI; ++c) {
                const int duz = r * GIZLI_SAYISI + c;
                mdl.W1[r][c] = static_cast<float>(duz - 64 + mIdx * 3) * 0.125f;
                mdl.w1[r][c] = static_cast<std::int8_t>((duz + mIdx * 17) - 64);
            }
        }
        for (int j = 0; j < GIZLI_SAYISI; ++j) {
            mdl.b1[j] = static_cast<float>(j - 3) * 0.5f + static_cast<float>(mIdx) * 0.25f;
            for (int c = 0; c < CIKTI_SAYISI; ++c) {
                mdl.W2[j][c] = static_cast<float>(7 - j + 40 * c) * -0.25f;
                mdl.w2[j][c] = static_cast<std::int8_t>(j * 3 - 60 + mIdx + c * 50);
            }
            mdl.q1[j] = (j - 4) * 100000 + mIdx;
        }
        mdl.b2[0] = (mIdx == 0) ? -0.375f : 1.625f;
        mdl.b2[1] = 7.5f;
        mdl.q2[0] = (mIdx == 0) ? -987654 : 123456;
        mdl.q2[1] = 424242 + mIdx;
        mdl.carpan[0] = 32768 + mIdx;
        mdl.carpan[1] = -16384 - mIdx;
        mdl.kaydirma[0] = (mIdx == 0) ? 0 : 15;
        mdl.kaydirma[1] = (mIdx == 0) ? 31 : 7;
        veri.modeller.push_back(mdl);
    }

    return veri;
}

bool anlik2EsitMi(const kampus::kalicilik::Anlik2& a,
                  const kampus::kalicilik::Anlik2& b) {
    using namespace kampus::yz;
    if (a.surum1denGeldi != b.surum1denGeldi || a.surum2denGeldi != b.surum2denGeldi) return false;
    if (a.profiller.size() != b.profiller.size()) return false;
    if (a.talepler.size() != b.talepler.size()) return false;
    if (a.destekciler.size() != b.destekciler.size()) return false;
    if (a.geriBildirimler.size() != b.geriBildirimler.size()) return false;
    if (a.modeller.size() != b.modeller.size()) return false;

    for (std::size_t i = 0u; i < a.profiller.size(); ++i) {
        if (a.profiller[i].ogrNo != b.profiller[i].ogrNo ||
            a.profiller[i].paket32 != b.profiller[i].paket32) {
            return false;
        }
    }
    for (std::size_t i = 0u; i < a.talepler.size(); ++i) {
        if (a.talepler[i].komut32 != b.talepler[i].komut32 ||
            a.talepler[i].paket32 != b.talepler[i].paket32 ||
            a.talepler[i].acilisGun != b.talepler[i].acilisGun ||
            a.talepler[i].ogrNo != b.talepler[i].ogrNo ||
            a.talepler[i].destekciNo != b.talepler[i].destekciNo ||
            a.talepler[i].geriBildirimSirasi != b.talepler[i].geriBildirimSirasi) {
            return false;
        }
    }
    for (std::size_t i = 0u; i < a.destekciler.size(); ++i) {
        const DestekciKaydi& x = a.destekciler[i];
        const DestekciKaydi& y = b.destekciler[i];
        if (x.ogrNo != y.ogrNo ||
            x.saat[0] != y.saat[0] || x.saat[1] != y.saat[1] || x.saat[2] != y.saat[2] ||
            x.yetkinlik != y.yetkinlik || x.sinavGun != y.sinavGun ||
            x.aktifGorev != y.aktifGorev ||
            x.kabulGun[0] != y.kabulGun[0] || x.kabulGun[1] != y.kabulGun[1] ||
            x.oneri != y.oneri || x.kabul != y.kabul || x.tamam != y.tamam) {
            return false;
        }
        for (int j = 0; j < DENEYIM_SAYISI; ++j) {
            if (x.deneyim[j] != y.deneyim[j]) return false;
        }
    }
    for (std::size_t i = 0u; i < a.geriBildirimler.size(); ++i) {
        const GeriBildirim& x = a.geriBildirimler[i];
        const GeriBildirim& y = b.geriBildirimler[i];
        if (x.talepNo != y.talepNo || x.ogrNo != y.ogrNo ||
            x.sonuc != y.sonuc || x.kategori != y.kategori || x.eksik != y.eksik) {
            return false;
        }
        for (int j = 0; j < OZNITELIK_SAYISI; ++j) {
            if (x.oz[j] != y.oz[j]) return false;
        }
    }
    for (std::size_t i = 0u; i < a.modeller.size(); ++i) {
        const UyumModeli& x = a.modeller[i];
        const UyumModeli& y = b.modeller[i];
        if (x.surum != y.surum || x.tohum != y.tohum ||
            !floatBitEsit(x.b2[0], y.b2[0]) || !floatBitEsit(x.b2[1], y.b2[1]) || x.q2[0] != y.q2[0] || x.q2[1] != y.q2[1] ||
            x.carpan[0] != y.carpan[0] || x.carpan[1] != y.carpan[1] ||
            x.kaydirma[0] != y.kaydirma[0] || x.kaydirma[1] != y.kaydirma[1]) {
            return false;
        }
        for (int r = 0; r < OZNITELIK_SAYISI; ++r) {
            for (int c = 0; c < GIZLI_SAYISI; ++c) {
                if (!floatBitEsit(x.W1[r][c], y.W1[r][c]) || x.w1[r][c] != y.w1[r][c]) {
                    return false;
                }
            }
        }
        for (int j = 0; j < GIZLI_SAYISI; ++j) {
            if (!floatBitEsit(x.b1[j], y.b1[j]) ||
                !floatBitEsit(x.W2[j][0], y.W2[j][0]) || !floatBitEsit(x.W2[j][1], y.W2[j][1]) ||
                x.w2[j][0] != y.w2[j][0] || x.w2[j][1] != y.w2[j][1] ||
                x.q1[j] != y.q1[j]) {
                return false;
            }
        }
    }
    return true;
}

void testDoluGidisDonusVeDuzen() {
    using namespace kampus::kalicilik;

    const Anlik2 kaynak = ornekDoluAnlikOlustur();
    std::vector<std::uint8_t> ham;
    const KalicilikSonuc ser = serilestir2(kaynak, ham);
    KONTROL(ser.basarili(), "Dolu Anlik2 serilestirme basarili olmali");

    const std::size_t beklenenBoyut =
        BASLIK2_SOZCUK * 4u +
        kaynak.profiller.size() * PROFIL_SOZCUK * 4u +
        kaynak.talepler.size() * TALEP2_SOZCUK * 4u +
        kaynak.destekciler.size() * DESTEKCI_SOZCUK * 4u +
        kaynak.geriBildirimler.size() * GERIBILDIRIM_SOZCUK * 4u +
        kaynak.modeller.size() * MODEL_SOZCUK * 4u +
        SAGLAMA_BOYUTU;
    KONTROL(ham.size() == beklenenBoyut, "Serilestirilmis boyut tam esit olmali");

    // Baslik Little-Endian kontrolu
    KONTROL(le32OkuKonumdan(ham, 0u) == SIHIRLI_IMZA, "Baslik[0] SIHIRLI_IMZA olmali");
    KONTROL(le32OkuKonumdan(ham, 4u) == FORMAT_SURUMU_3, "Baslik[1] surum 3 olmali");
    KONTROL(le32OkuKonumdan(ham, 8u) == 3u, "Baslik[2] P=3 olmali");
    KONTROL(le32OkuKonumdan(ham, 12u) == 4u, "Baslik[3] T=4 olmali");
    KONTROL(le32OkuKonumdan(ham, 16u) == 3u, "Baslik[4] K=3 olmali");
    KONTROL(le32OkuKonumdan(ham, 20u) == 3u, "Baslik[5] G=3 olmali");
    KONTROL(le32OkuKonumdan(ham, 24u) == 2u, "Baslik[6] M=2 olmali");

    // Destekci[0] bayt duzeni kontrolu (sozcuk 4, 5, 9, 10)
    const std::size_t kOfset = BASLIK2_SOZCUK * 4u + 3u * PROFIL_SOZCUK * 4u + 4u * TALEP2_SOZCUK * 4u;
    const std::uint32_t d0w4 = le32OkuKonumdan(ham, kOfset + 4u * 4u);
    KONTROL(d0w4 == ((0x003Fu << 16u) | (0x55u << 9u) | 3u),
            "Destekci[0] sozcuk 4 bit duzeni dogru olmali");
    const std::uint32_t d0w5 = le32OkuKonumdan(ham, kOfset + 5u * 4u);
    KONTROL(d0w5 == ((10u << 16u) | 14u), "Destekci[0] sozcuk 5 kabulGun duzeni dogru olmali");
    const std::uint32_t d0w9 = le32OkuKonumdan(ham, kOfset + 9u * 4u);
    const std::uint32_t d0w10 = le32OkuKonumdan(ham, kOfset + 10u * 4u);
    KONTROL(d0w9 == 0x76543210u && d0w10 == 0xFEDCBA98u,
            "Destekci[0] deneyim[0..15] 4-bit paketleme sirasi dogru olmali");

    // Model[0] carpan[0], kaydirma[0], carpan[1], kaydirma[1] sirasi
    const std::size_t mOfset = kOfset + 3u * DESTEKCI_SOZCUK * 4u + 3u * GERIBILDIRIM_SOZCUK * 4u;
    KONTROL(le32OkuKonumdan(ham, mOfset + 308u * 4u) == 32768u, "Model[0] sozcuk 308 carpan[0] olmali");
    KONTROL(le32OkuKonumdan(ham, mOfset + 309u * 4u) == 0u, "Model[0] sozcuk 309 kaydirma[0] olmali");
    KONTROL(le32OkuKonumdan(ham, mOfset + 310u * 4u) == static_cast<std::uint32_t>(-16384),
            "Model[0] sozcuk 310 carpan[1] olmali");
    KONTROL(le32OkuKonumdan(ham, mOfset + 311u * 4u) == 31u, "Model[0] sozcuk 311 kaydirma[1] olmali");

    Anlik2 hedef;
    hedef.surum1denGeldi = true;
    const KalicilikSonuc coz = coz2(ham, hedef);
    KONTROL(coz.basarili(), "Dolu Anlik2 cozme basarili olmali");
    KONTROL(!hedef.surum1denGeldi, "Surum 3 cozumunde surum1denGeldi false olmali");
    KONTROL(anlik2EsitMi(kaynak, hedef), "Dolu gidis-donus alan alan birebir esit olmali");
}

void testBosVeri() {
    using namespace kampus::kalicilik;

    Anlik2 bos;
    std::vector<std::uint8_t> ham;
    KONTROL(serilestir2(bos, ham).basarili(), "Bos Anlik2 serilestirilebilmeli");
    KONTROL(ham.size() == BASLIK2_SOZCUK * 4u + SAGLAMA_BOYUTU,
            "Bos Surum 2 dosyasi tam 32 bayt olmali");

    Anlik2 hedef = ornekDoluAnlikOlustur();
    hedef.surum1denGeldi = true;
    KONTROL(coz2(ham, hedef).basarili(), "Bos Surum 2 dosyasi cozulmeli");
    KONTROL(hedef.profiller.empty() && hedef.talepler.empty() &&
                hedef.destekciler.empty() && hedef.geriBildirimler.empty() &&
                hedef.modeller.empty() && !hedef.surum1denGeldi,
            "Bos dosya cozulunce tum vektorler bos ve surum1denGeldi false olmali");
}

void testTekBaytBozmaHerBolumde() {
    using namespace kampus::kalicilik;

    const Anlik2 kaynak = ornekDoluAnlikOlustur();
    std::vector<std::uint8_t> ham;
    KONTROL(serilestir2(kaynak, ham).basarili(), "Referans tampon olusmali");

    const std::size_t pOfset = BASLIK2_SOZCUK * 4u;
    const std::size_t tOfset = pOfset + kaynak.profiller.size() * PROFIL_SOZCUK * 4u;
    const std::size_t kOfset = tOfset + kaynak.talepler.size() * TALEP2_SOZCUK * 4u;
    const std::size_t gOfset = kOfset + kaynak.destekciler.size() * DESTEKCI_SOZCUK * 4u;
    const std::size_t mOfset = gOfset + kaynak.geriBildirimler.size() * GERIBILDIRIM_SOZCUK * 4u;
    const std::size_t mFloatOfset = mOfset + 49u * 4u;
    const std::size_t sOfset = ham.size() - SAGLAMA_BOYUTU;

    const std::size_t konumlar[] = {
        8u,          // Baslik (P sayaci)
        pOfset + 3u, // Profil bolumu
        tOfset + 5u, // Talep bolumu
        kOfset + 17u,// Destekci bolumu
        gOfset + 9u, // Geri bildirim bolumu
        mOfset + 10u,// Model tam sayi bolumu
        mFloatOfset + 12u, // Model kayan nokta bolumu
        sOfset + 2u  // Saglama toplami
    };

    Anlik2 hedef;
    for (std::size_t idx = 0u; idx < sizeof(konumlar) / sizeof(konumlar[0]); ++idx) {
        std::vector<std::uint8_t> bozuk = ham;
        bozuk[konumlar[idx]] ^= 0x01u;
        const KalicilikSonuc s = coz2(bozuk, hedef);
        KONTROL(!s.basarili(), "Her bolumde tek bayt bozma reddedilmeli");
        if (idx >= 1u) {
            KONTROL(s.durum == KalicilikDurum::ChecksumHatasi,
                    "Veri veya saglama bolumunde tek bayt bozma ChecksumHatasi vermeli");
        }
    }
}

void testYariKesikVeImzaSurumSayac() {
    using namespace kampus::kalicilik;

    const Anlik2 kaynak = ornekDoluAnlikOlustur();
    std::vector<std::uint8_t> ham;
    KONTROL(serilestir2(kaynak, ham).basarili(), "Referans tampon olusmali");

    Anlik2 hedef;

    // Yari kesik, bos, eksik ve fazla baytli tamponlar
    std::vector<std::uint8_t> bosTampon;
    KONTROL(coz2(bosTampon, hedef).durum == KalicilikDurum::BoyutHatasi,
            "Bos tampon BoyutHatasi vermeli");

    std::vector<std::uint8_t> yari(ham.begin(), ham.begin() + static_cast<std::ptrdiff_t>(ham.size() / 2u));
    KONTROL(coz2(yari, hedef).durum == KalicilikDurum::BoyutHatasi,
            "Yari kesik dosya BoyutHatasi vermeli");

    std::vector<std::uint8_t> eksik = ham;
    eksik.pop_back();
    KONTROL(coz2(eksik, hedef).durum == KalicilikDurum::BoyutHatasi,
            "1 bayt eksik dosya BoyutHatasi vermeli");

    std::vector<std::uint8_t> fazla = ham;
    fazla.push_back(0u);
    KONTROL(coz2(fazla, hedef).durum == KalicilikDurum::BoyutHatasi,
            "Fazla baytli dosya BoyutHatasi vermeli");

    std::vector<std::uint8_t> kisaV2(28u, 0u);
    le32YazKonuma(kisaV2, 0u, SIHIRLI_IMZA);
    le32YazKonuma(kisaV2, 4u, FORMAT_SURUMU_2);
    KONTROL(coz2(kisaV2, hedef).durum == KalicilikDurum::BoyutHatasi,
            "32 bayttan kisa Surum 2 dosyasi BoyutHatasi vermeli");

    // Imza bozma
    std::vector<std::uint8_t> bozukImza = ham;
    bozukImza[0] ^= 0xFFu;
    KONTROL(coz2(bozukImza, hedef).durum == KalicilikDurum::ImzaHatasi,
            "Bozuk imza ImzaHatasi vermeli");

    // Surum bozma (0, 4, 0xFFFFFFFF)
    const std::uint32_t gecersizSurumler[] = {0u, 4u, 0xFFFFFFFFu};
    for (std::uint32_t sr : gecersizSurumler) {
        std::vector<std::uint8_t> bozukSurum = ham;
        le32YazKonuma(bozukSurum, 4u, sr);
        KONTROL(coz2(bozukSurum, hedef).durum == KalicilikDurum::SurumHatasi,
                "Desteklenmeyen surum SurumHatasi vermeli");
    }

    // Asiri buyuk sayaclar (OOM ve 64-bit aritmetik korumasi)
    auto sayacTesti = [&](std::size_t ofset, std::uint32_t deger, const char* msg) {
        std::vector<std::uint8_t> sahte(32u, 0u);
        le32YazKonuma(sahte, 0u, SIHIRLI_IMZA);
        le32YazKonuma(sahte, 4u, FORMAT_SURUMU_2);
        le32YazKonuma(sahte, ofset, deger);
        KONTROL(coz2(sahte, hedef).durum == KalicilikDurum::SinirAsildi, msg);
    };

    sayacTesti(8u, MAKS_KAYIT_SAYISI + 1u, "Asiri P sayaci SinirAsildi vermeli");
    sayacTesti(8u, 0xFFFFFFFFu, "0xFFFFFFFF P sayaci SinirAsildi vermeli");
    sayacTesti(12u, MAKS_TALEP2 + 1u, "Asiri T sayaci SinirAsildi vermeli");
    sayacTesti(12u, 0xFFFFFFFFu, "0xFFFFFFFF T sayaci SinirAsildi vermeli");
    sayacTesti(16u, MAKS_KAYIT_SAYISI + 1u, "Asiri K sayaci SinirAsildi vermeli");
    sayacTesti(20u, MAKS_GERIBILDIRIM + 1u, "Asiri G sayaci SinirAsildi vermeli");
    sayacTesti(24u, MAKS_MODEL + 1u, "Asiri M sayaci SinirAsildi vermeli");

    // serilestir2 de M > MAKS_MODEL sinirini reddetmeli
    Anlik2 fazlaModel;
    fazlaModel.modeller.resize(MAKS_MODEL + 1u);
    std::vector<std::uint8_t> cikti;
    KONTROL(serilestir2(fazlaModel, cikti).durum == KalicilikDurum::SinirAsildi,
            "serilestir2 M > MAKS_MODEL icin SinirAsildi vermeli");
}

void testSurum1AcmaT21() {
    using namespace kampus::kalicilik;

    BellekAnlikGoruntu v1;
    v1.profiller.push_back({1001u, 0x3C2D0605u});
    v1.profiller.push_back({2002u, 0x00000041u});
    const std::uint32_t k0 = komutKur(0u, 0x123u, 7u, 0u);
    const std::uint32_t k1 = komutKur(1u, 0x456u, 8u, 1u);
    v1.talepler.push_back({k0, 0x0000000Fu, 3u});
    v1.talepler.push_back({k1, 0x11223344u, 9u});

    std::vector<std::uint8_t> v1Tampon;
    KONTROL(anlikGoruntuSerilestir(v1, v1Tampon).basarili(), "Surum 1 serilestirme basarili olmali");

    Anlik2 hedef = ornekDoluAnlikOlustur();
    const KalicilikSonuc s = coz2(v1Tampon, hedef);
    KONTROL(s.basarili(), "T-21: Surum 1 dosyasi coz2 ile acilabilmeli");
    KONTROL(hedef.surum1denGeldi, "T-21: surum1denGeldi true olmali");
    KONTROL(hedef.profiller.size() == 2u && hedef.profiller[0].ogrNo == 1001u &&
                hedef.profiller[1].paket32 == 0x00000041u,
            "T-21: Surum 1 profilleri eksiksiz tasinmali");
    KONTROL(hedef.talepler.size() == 2u, "T-21: Surum 1 talepleri eksiksiz tasinmali");
    KONTROL(hedef.talepler[0].komut32 == k0 &&
                hedef.talepler[0].paket32 == 0x0000000Fu &&
                hedef.talepler[0].acilisGun == 3u &&
                hedef.talepler[0].ogrNo == 0x123u &&
                hedef.talepler[0].destekciNo == 0u &&
                hedef.talepler[0].geriBildirimSirasi == 0xFFFFFFFFu,
            "T-21: Ilk talep Talep2Kaydi alanlari dogru olmali");
    KONTROL(hedef.talepler[1].komut32 == k1 &&
                hedef.talepler[1].acilisGun == 9u &&
                hedef.talepler[1].ogrNo == 0x456u &&
                hedef.talepler[1].destekciNo == 0u &&
                hedef.talepler[1].geriBildirimSirasi == 0xFFFFFFFFu,
            "T-21: Ikinci talep (ODUNC_VERILDI) surum 1 gecisinde kabul edilmeli");
    KONTROL(hedef.destekciler.empty() && hedef.geriBildirimler.empty() && hedef.modeller.empty(),
            "T-21: Surum 1 dosyasindan yeni bolumler bos gelmeli");
}

void testAlanDogrulamaVeHedefKoruma() {
    using namespace kampus::kalicilik;
    using namespace kampus::yz;

    const Anlik2 temel = ornekDoluAnlikOlustur();
    std::vector<std::uint8_t> temelHam;
    KONTROL(serilestir2(temel, temelHam).basarili(), "Temel tampon hazir olmali");

    Anlik2 korunan = temel;
    std::vector<std::uint8_t> geciciCikti;

    // 1. Tekrarli talep no (serilestir2 ve coz2)
    {
        Anlik2 bozuk = temel;
        bozuk.talepler[1].komut32 = komutKur(0u, 202u, 1u, 0u);
        KONTROL(serilestir2(bozuk, geciciCikti).durum == KalicilikDurum::AlanHatasi,
                "serilestir2 tekrarli talep no reddetmeli");

        std::vector<std::uint8_t> ham = temelHam;
        const std::size_t t1Ofset = BASLIK2_SOZCUK * 4u + 3u * PROFIL_SOZCUK * 4u + TALEP2_SOZCUK * 4u;
        le32YazKonuma(ham, t1Ofset, komutKur(0u, 202u, 1u, 0u));
        saglamayiYenile(ham);
        KONTROL(coz2(ham, korunan).durum == KalicilikDurum::AlanHatasi,
                "coz2 tekrarli talep no reddetmeli");
        KONTROL(anlik2EsitMi(korunan, temel), "Tekrarli talep no hatasinda hedef degismemeli");
    }

    // 2. Talep no == 0
    {
        Anlik2 bozuk = temel;
        bozuk.talepler[0].komut32 = komutKur(0u, 101u, 0u, 0u);
        KONTROL(serilestir2(bozuk, geciciCikti).durum == KalicilikDurum::AlanHatasi,
                "serilestir2 talep no 0 reddetmeli");
    }

    // 3. Durum bitleri > 3
    {
        Anlik2 bozuk = temel;
        bozuk.talepler[0].komut32 = komutKur(0u, 101u, 1u, 4u);
        KONTROL(serilestir2(bozuk, geciciCikti).durum == KalicilikDurum::AlanHatasi,
                "serilestir2 durum > 3 reddetmeli");
    }

    // 4. ESLESTI talebin destekcisi K icinde yok
    {
        Anlik2 bozuk = temel;
        bozuk.talepler[1].destekciNo = 999999u;
        KONTROL(serilestir2(bozuk, geciciCikti).durum == KalicilikDurum::AlanHatasi,
                "serilestir2 K disindaki ESLESTI destekcisini reddetmeli");

        std::vector<std::uint8_t> ham = temelHam;
        const std::size_t t1DestekciOfset =
            BASLIK2_SOZCUK * 4u + 3u * PROFIL_SOZCUK * 4u + TALEP2_SOZCUK * 4u + 4u * 4u;
        le32YazKonuma(ham, t1DestekciOfset, 999999u);
        saglamayiYenile(ham);
        KONTROL(coz2(ham, korunan).durum == KalicilikDurum::AlanHatasi,
                "coz2 K disindaki ESLESTI destekcisini reddetmeli");
        KONTROL(anlik2EsitMi(korunan, temel), "ESLESTI destekci hatasinda hedef degismemeli");
    }

    // 5. Tekrarli destekci ogrNo
    {
        Anlik2 bozuk = temel;
        bozuk.destekciler[2].ogrNo = bozuk.destekciler[0].ogrNo;
        KONTROL(serilestir2(bozuk, geciciCikti).durum == KalicilikDurum::AlanHatasi,
                "serilestir2 tekrarli destekci ogrNo reddetmeli");
    }

    // 6. tamam > kabul ve kabul > oneri
    {
        Anlik2 bozuk1 = temel;
        bozuk1.destekciler[0].tamam = bozuk1.destekciler[0].kabul + 1u;
        KONTROL(serilestir2(bozuk1, geciciCikti).durum == KalicilikDurum::AlanHatasi,
                "serilestir2 tamam > kabul reddetmeli");

        Anlik2 bozuk2 = temel;
        bozuk2.destekciler[0].kabul = bozuk2.destekciler[0].oneri + 1u;
        KONTROL(serilestir2(bozuk2, geciciCikti).durum == KalicilikDurum::AlanHatasi,
                "serilestir2 kabul > oneri reddetmeli");
    }

    // 7. saat[2] ust 16 biti 0 degil
    {
        Anlik2 bozuk = temel;
        bozuk.destekciler[0].saat[2] = 0x00010000u;
        KONTROL(serilestir2(bozuk, geciciCikti).durum == KalicilikDurum::AlanHatasi,
                "serilestir2 saat[2] ust 16 bit doluysa reddetmeli");
    }

    // 8. aktifGorev > 255 (sozcuk 4'un 8. biti 1 yapilarak coz2 testi)
    {
        std::vector<std::uint8_t> ham = temelHam;
        const std::size_t d0w4Ofset =
            BASLIK2_SOZCUK * 4u + 3u * PROFIL_SOZCUK * 4u + 4u * TALEP2_SOZCUK * 4u + 4u * 4u;
        const std::uint32_t eskiW4 = le32OkuKonumdan(ham, d0w4Ofset);
        le32YazKonuma(ham, d0w4Ofset, eskiW4 | 0x100u);
        saglamayiYenile(ham);
        KONTROL(coz2(ham, korunan).durum == KalicilikDurum::AlanHatasi,
                "coz2 aktifGorev > 255 (bit 8=1) reddetmeli");
        KONTROL(anlik2EsitMi(korunan, temel), "aktifGorev hatasinda hedef degismemeli");
    }

    // 9. sonuc > 3 ve kategori > 15
    {
        Anlik2 bozukSonuc = temel;
        bozukSonuc.geriBildirimler[0].sonuc = static_cast<Sonuc>(4u);
        KONTROL(serilestir2(bozukSonuc, geciciCikti).durum == KalicilikDurum::AlanHatasi,
                "serilestir2 sonuc > 3 reddetmeli");

        Anlik2 bozukKat = temel;
        bozukKat.geriBildirimler[0].kategori = 16u;
        KONTROL(serilestir2(bozukKat, geciciCikti).durum == KalicilikDurum::AlanHatasi,
                "serilestir2 kategori > 15 reddetmeli");
    }

    // 10. kaydirma < 0 ve kaydirma > 31
    {
        Anlik2 bozukNeg = temel;
        bozukNeg.modeller[0].kaydirma[0] = -1;
        KONTROL(serilestir2(bozukNeg, geciciCikti).durum == KalicilikDurum::AlanHatasi,
                "serilestir2 kaydirma < 0 reddetmeli");

        Anlik2 bozukBuyuk = temel;
        bozukBuyuk.modeller[0].kaydirma[1] = 32;
        KONTROL(serilestir2(bozukBuyuk, geciciCikti).durum == KalicilikDurum::AlanHatasi,
                "serilestir2 kaydirma > 31 reddetmeli");
    }

    // 11. NaN ve Inf agirliklar (serilestir2 ve coz2)
    {
        Anlik2 nanModel = temel;
        nanModel.modeller[0].W1[3][5] = std::numeric_limits<float>::quiet_NaN();
        KONTROL(serilestir2(nanModel, geciciCikti).durum == KalicilikDurum::AlanHatasi,
                "serilestir2 NaN W1 agirligini reddetmeli");

        Anlik2 infModel = temel;
        infModel.modeller[1].b2[1] = std::numeric_limits<float>::infinity();
        KONTROL(serilestir2(infModel, geciciCikti).durum == KalicilikDurum::AlanHatasi,
                "serilestir2 Inf b2 sapmasini reddetmeli");

        std::vector<std::uint8_t> ham = temelHam;
        const std::size_t m0FloatOfset =
            BASLIK2_SOZCUK * 4u +
            3u * PROFIL_SOZCUK * 4u +
            4u * TALEP2_SOZCUK * 4u +
            3u * DESTEKCI_SOZCUK * 4u +
            3u * GERIBILDIRIM_SOZCUK * 4u +
            312u * 4u;
        le32YazKonuma(ham, m0FloatOfset, 0x7FC00000u); // IEEE-754 quiet NaN
        saglamayiYenile(ham);
        KONTROL(coz2(ham, korunan).durum == KalicilikDurum::AlanHatasi,
                "coz2 NaN agirlik iceren dosyayi reddetmeli");
        KONTROL(anlik2EsitMi(korunan, temel), "NaN hatasinda hedef degismemeli");
    }

    // 12. Bozuk checksum ve bozuk imza durumunda hedef korunmali
    {
        std::vector<std::uint8_t> bozuk = temelHam;
        bozuk[30u] ^= 0x55u;
        KONTROL(coz2(bozuk, korunan).durum == KalicilikDurum::ChecksumHatasi,
                "Bozuk checksum reddedilmeli");
        KONTROL(anlik2EsitMi(korunan, temel), "Checksum hatasinda hedef degismemeli");
    }
}

// Dosya, ag degismeden ONCEKI programla (surum 2, 16-8-1) uretilmistir.
void testSurum2Acma() {
    using namespace kampus;
    using namespace kampus::kalicilik;
    const std::string yol = (fs::u8path(__FILE__).parent_path() / "veri" / "surum2_ornek.bin").string();
    Anlik2 a;
    KONTROL(yukle2(a, yol).basarili(), "gercek surum 2 dosyasi acilmali");
    KONTROL(a.surum2denGeldi && !a.surum1denGeldi && a.modeller.empty(), "surum 2 modeli atlanir");
    KONTROL(a.profiller.size() == 6u && a.destekciler.size() == 6u && a.talepler.size() == 12u && a.geriBildirimler.size() == 12u, "surum 2 kayitlari eksiksiz");
    bool eksik = true, sifir = true;
    for (const yz::GeriBildirim& g : a.geriBildirimler) {
        eksik = eksik && g.eksik;
        for (int i = yz::OZNITELIK_SAYISI_S2; i < yz::OZNITELIK_SAYISI; ++i) sifir = sifir && g.oz[i] == 0;
    }
    KONTROL(eksik && sifir, "surum 2 geri bildirimleri eksik isaretlenir");
    if (a.geriBildirimler.size() == 12u) {
        const yz::GeriBildirim& g = a.geriBildirimler[8];
        KONTROL(g.talepNo == 9u && g.ogrNo == 103u && g.sonuc == yz::Sonuc::BEKLIYOR && g.oz[yz::OZ_MESAFE] == 72, "surum 2 kayit alanlari dogru");
    }
    a.surum2denGeldi = false;                       // yeniden kaydedilince surum 3 olur, eksik isareti korunur
    std::vector<std::uint8_t> ham;
    Anlik2 b;
    KONTROL(serilestir2(a, ham).basarili() && coz2(ham, b).basarili() && anlik2EsitMi(a, b), "surum 2'den gelen veri surum 3 olarak saklanir");
}

void testDosyaKaydetYukleVeYedek() {
    using namespace kampus::kalicilik;

    // Test dosyalari yalnizca calisma klasorundeki "veri/" altina yazilir
    const fs::path temel = fs::path("veri") / "test_kalicilik_v2_gecici";
    geciciDizinSil(temel);

    const std::string binYol = (temel / "kampus_dayanisma_bellek.bin").string();
    const std::string yedekYol = (temel / "yedek").string();

    Anlik2 bosHedef = ornekDoluAnlikOlustur();
    const Anlik2 beklenenKorunan = bosHedef;
    KONTROL(yukle2(bosHedef, binYol).durum == KalicilikDurum::DosyaYok,
            "Var olmayan dosya icin yukle2 DosyaYok donmeli");
    KONTROL(anlik2EsitMi(bosHedef, beklenenKorunan),
            "DosyaYok durumunda hedef degismemeli");

    Anlik2 kaynak = ornekDoluAnlikOlustur();
    for (std::uint32_t i = 0u; i < 7u; ++i) {
        kaynak.talepler[0].acilisGun = 100u + i;
        KONTROL(kaydet2(kaynak, binYol, yedekYol, VARSAYILAN_YEDEK_SAYISI).basarili(),
                "kaydet2 atomik kayit basarili olmali");
    }

    KONTROL(!fs::exists(binYol + ".tmp"), "Basarili kaydet2 sonrasi .tmp kalmamali");

    std::size_t yedekSayisi = 0u;
    for (const fs::directory_entry& giris : fs::directory_iterator(yedekYol)) {
        if (giris.is_regular_file()) {
            ++yedekSayisi;
        }
    }
    KONTROL(yedekSayisi == VARSAYILAN_YEDEK_SAYISI,
            "Donen yedek dizininde tam 5 yedek korunmali");

    Anlik2 yuklenen;
    KONTROL(yukle2(yuklenen, binYol).basarili(), "yukle2 diskten basariyla yuklemeli");
    KONTROL(anlik2EsitMi(kaynak, yuklenen),
            "Diskten yuklenen Surum 2 verisi son kayitla birebir eslesmeli");

    // Ayni saniyede cok sayida kayit: en yeni yedek hicbir zaman silinmemeli (B-07)
    {
        const std::string hizliYol = (temel / "hizli.bin").string(), hizliYedek = (temel / "hizli_yedek").string();
        bool hepsi = true;
        for (std::uint32_t i = 0u; i < 14u; ++i) {
            Anlik2 h = kaynak;
            h.talepler[0].acilisGun = 500u + i;
            hepsi = hepsi && kaydet2(h, hizliYol, hizliYedek, 3u).basarili();
            if (i == 0u) continue;
            bool onceki = false;
            for (const auto& g : std::filesystem::directory_iterator(hizliYedek)) {
                Anlik2 y;
                onceki = onceki || (yukle2(y, g.path().string()).basarili() && y.talepler[0].acilisGun == 499u + i);
            }
            hepsi = hepsi && onceki;
        }
        KONTROL(hepsi, "B-07: ayni saniyedeki kayitlarda bir onceki surum hep yedekte olmali");
    }

    // Gecersiz veri kaydet2 ile mevcut dosyayi bozmamali
    Anlik2 gecersiz = kaynak;
    gecersiz.modeller[0].b2[0] = std::numeric_limits<float>::quiet_NaN();
    KONTROL(kaydet2(gecersiz, binYol, yedekYol, VARSAYILAN_YEDEK_SAYISI).durum ==
                KalicilikDurum::AlanHatasi,
            "kaydet2 NaN iceren veriyi reddetmeli");

    Anlik2 yenidenYuklenen;
    KONTROL(yukle2(yenidenYuklenen, binYol).basarili() &&
                anlik2EsitMi(kaynak, yenidenYuklenen),
            "Basarisiz kaydet2 mevcut disk dosyasini bozmamali");

    // Surum 1 dosyasini diskten yukle2 ile acma
    const std::string v1Yol = (temel / "eski_surum1.bin").string();
    BellekAnlikGoruntu v1;
    v1.profiller.push_back({5555u, 0x01020304u});
    v1.talepler.push_back({komutKur(0u, 77u, 9u, 0u), 0x0A0B0C0Du, 4u});
    KONTROL(kalicilikKaydet(v1, v1Yol, yedekYol, VARSAYILAN_YEDEK_SAYISI).basarili(),
            "Surum 1 dosyasi diske yazilabilmeli");

    Anlik2 v1Yuklenen;
    KONTROL(yukle2(v1Yuklenen, v1Yol).basarili() && v1Yuklenen.surum1denGeldi &&
                v1Yuklenen.talepler.size() == 1u && v1Yuklenen.talepler[0].ogrNo == 77u &&
                v1Yuklenen.talepler[0].acilisGun == 4u,
            "yukle2 diskteki Surum 1 dosyasini dogru acmali");

    geciciDizinSil(temel);
}

} // namespace

int main() {
    testDoluGidisDonusVeDuzen();
    testBosVeri();
    testTekBaytBozmaHerBolumde();
    testYariKesikVeImzaSurumSayac();
    testSurum1AcmaT21();
    testSurum2Acma();
    testAlanDogrulamaVeHedefKoruma();
    testDosyaKaydetYukleVeYedek();

    std::cout << "test_kalicilik_v2 -> Gecen: " << g_gecen
              << ", Kalan: " << g_kalan << '\n';
    return (g_kalan == 0) ? 0 : 1;
}
