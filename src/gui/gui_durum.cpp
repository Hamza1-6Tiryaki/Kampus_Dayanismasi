#include "gui_durum.h"

#include <algorithm>
#include <chrono>
#include <sstream>

#include "ekran_kdas.h"
#include "ekran_oneri.h"
#include "ekran_yardim.h"
#include "ekran_hesap.h"
#include "../asm_cekirdek/boole_asm.h"
#include "../asm_cekirdek/mux_sayac_asm.h"
#include "../asm_cekirdek/noron_asm.h"
#include "../asm_cekirdek/onbellek_l1.h"
#include "../asm_cekirdek/oncelik_asm.h"
#include "../asm_cekirdek/paket_asm.h"
#include "../kalicilik/kalicilik_bin.h"
#include "../kda32/cevirici.h"
#include "../kda32/isa.h"
#include "../kda32/islemci.h"
#include "../uygulama/demo_sunum.h"
#include "../veri_yapilari/agaclar.h"
#include "../yapay_zeka/uyum_agi.h"
#include "../veri_yapilari/bagli_listeler.h"
#include "../veri_yapilari/hash_tablosu.h"
#include "../veri_yapilari/max_heap.h"
#include "../veri_yapilari/yigin_kuyruk.h"

namespace gui {

namespace {

void Sekil34GrafiYukle(kampus::veri::KampusGrafi& g) {
    g.temizle();
    g.kenarEkle(0, 3, 90, false, true);
    g.kenarEkle(0, 4, 120, true, true);
    g.kenarEkle(4, 3, 140, true, true);
    g.kenarEkle(0, 1, 100, true, true);
    g.kenarEkle(1, 2, 110, true, true);
    g.kenarEkle(2, 3, 130, true, true);
    g.kenarEkle(4, 5, 150, true, true);
    g.kenarEkle(5, 6, 160, true, true);
    g.kenarEkle(6, 7, 170, true, true);
    g.kenarEkle(7, 8, 180, true, true);
    g.kenarEkle(3, 8, 220, true, true);
}

std::vector<std::uint32_t> DemoProgramUret(int seciliDemo, bool ozelKomutYok) {
    if (seciliDemo == 0) {
        return {
            kda32::KodlaI(kda32::Op::ADDI, 1u, 0u, 5),
            kda32::KodlaR(kda32::Op::ADD,  2u, 1u, 1u),
            kda32::KodlaI(kda32::Op::ADDI, 3u, 0u, 7),
            kda32::KodlaR(kda32::Op::ADD,  4u, 3u, 3u),
            kda32::KodlaI(kda32::Op::ADDI, 5u, 0u, 9),
            kda32::KodlaR(kda32::Op::ADD,  6u, 5u, 5u),
            kda32::KodlaR(kda32::Op::HALT, 0u, 0u, 0u)
        };
    }
    if (seciliDemo == 1) {
        return {
            kda32::KodlaI(kda32::Op::ADDI, 1u, 0u, 42),
            kda32::KodlaI(kda32::Op::SW,   1u, 0u, 0),
            kda32::KodlaI(kda32::Op::LW,   2u, 0u, 0),
            kda32::KodlaR(kda32::Op::ADD,  3u, 2u, 1u),
            kda32::KodlaI(kda32::Op::ADDI, 4u, 0u, 10),
            kda32::KodlaI(kda32::Op::ADDI, 5u, 0u, 20),
            kda32::KodlaR(kda32::Op::HALT, 0u, 0u, 0u)
        };
    }
    if (seciliDemo == 2) {
        const auto der = kda32::KkdDerle(kda32::OrnekKkdMetni(), ozelKomutYok);
        if (der.basarili) {
            return der.program;
        }
    }
    return {
        kda32::KodlaI(kda32::Op::ADDI, 1u, 0u, 1),
        kda32::KodlaI(kda32::Op::ADDI, 2u, 0u, 0),
        kda32::KodlaI(kda32::Op::ADDI, 3u, 0u, 6),
        kda32::KodlaI(kda32::Op::BEQ,  1u, 3u, 3),
        kda32::KodlaR(kda32::Op::ADD,  2u, 2u, 1u),
        kda32::KodlaI(kda32::Op::ADDI, 1u, 1u, 1),
        kda32::KodlaJ(kda32::Op::J,    3u),
        kda32::KodlaR(kda32::Op::HALT, 0u, 0u, 0u)
    };
}

std::string* OdakliMetinAl(GuiDurum& d, std::size_t& maksUzunluk) {
    maksUzunluk = 9u;
    switch (d.odakliGirdiId) {
        case HIT_INPUT_YARDIM_OGR: maksUzunluk = 9u; return &d.yardimOgrStr;
        default: return nullptr;
    }
}

std::string WideToUtf8(const wchar_t* ws) {
    if (ws == nullptr || *ws == L'\0') {
        return std::string();
    }
    const int gerekli = WideCharToMultiByte(CP_UTF8, 0, ws, -1, nullptr, 0, nullptr, nullptr);
    if (gerekli <= 1) {
        return std::string();
    }
    std::string out(static_cast<std::size_t>(gerekli - 1), '\0');
    WideCharToMultiByte(CP_UTF8, 0, ws, -1, &out[0], gerekli - 1, nullptr, nullptr);
    return out;
}

} // namespace

const wchar_t* KategoriAdi(std::uint32_t kat) {
    switch (kat % 6u) {
        case 0u: return L"Ders Kitabı";
        case 1u: return L"Lab Malzemesi";
        case 2u: return L"Ders Notu";
        case 3u: return L"Akran Mentorluk";
        case 4u: return L"Askıda Yemek";
        default: return L"Engelsiz Refakat";
    }
}

const wchar_t* BinaAdi(std::uint32_t bina) {
    switch (bina % 9u) {
        case 0u: return L"B0 Mühendislik";
        case 1u: return L"B1 Kütüphane";
        case 2u: return L"B2 Fen-Edebiyat";
        case 3u: return L"B3 Lab Merkezi";
        case 4u: return L"B4 Yemekhane";
        case 5u: return L"B5 Sağlık Bil.";
        case 6u: return L"B6 Öğrenci İşl.";
        case 7u: return L"B7 Yurtlar";
        default: return L"B8 Spor/Kültür";
    }
}

GuiDurum::GuiDurum()
    : gunluk(kampus::log::VARSAYILAN_LOG_YOLU),
      sistem(gunluk),
      kampusGrafi() {
    DemoBaslat(*this);
}

std::string GenistenUtf8(const std::wstring& w) { return WideToUtf8(w.c_str()); }

void GunlukEkle(GuiDurum& d, const std::string& mesaj) {
    d.sonBildirim = mesaj;
    d.islemGunlugu.push_back(mesaj);
    if (d.islemGunlugu.size() > 8u) {
        d.islemGunlugu.erase(d.islemGunlugu.begin());
    }
}

void OlayEkle(GuiDurum& d, const std::string& mesaj, const std::string& dosyaEki) {
    GunlukEkle(d, mesaj);
    d.gunluk.bilgi(dosyaEki.empty() ? mesaj : mesaj + " [" + dosyaEki + "]");
}

void CanliVeriMetrikleriniGuncelle(GuiDurum& d) {
    std::size_t profilSayisi = 0u;
    for (std::uint32_t ogr = 1001u; ogr <= 1020u; ++ogr) {
        std::uint32_t pkt = 0u;
        bool hit = false;
        if (d.sistem.ProfilBul(ogr, pkt, hit)) {
            ++profilSayisi;
        }
    }
    const std::size_t destekciSayi = static_cast<std::size_t>((std::max)(0, d.sistem.Motor().destekciSayisi()));
    d.canliProfilSayisi = (std::max)(profilSayisi, destekciSayi);

    d.canliHeapOgeleri.clear();
    for (std::size_t i = 0u; i < d.canliTalepler.size() && i < 6u; ++i) {
        d.canliHeapOgeleri.push_back({d.canliTalepler[i].oncelik, d.canliTalepler[i].kaynakId});
    }
    d.canliTalepSayisi = d.canliTalepler.size();
    d.canliHashKova = d.sistem.Motor().destekciKovaSayisi();
    d.canliHashYuk = static_cast<double>(d.canliProfilSayisi) /
                     static_cast<double>(d.canliHashKova);
}

void OgrenilenleriYenile(GuiDurum& d) {
    d.ogrenilenKisi = d.sistem.Motor().ogrenilenler(d.ogrenilen, 8);
}

void CanliOzetYenile(GuiDurum& d) {
    const auto& motor = d.sistem.Motor();
    const std::uint32_t bugun = motor.bugun();

    // Gercegin tek kaynagi: Motor().acikTalepler
    std::vector<kampus::uygulama::TalepBilgisi> aciklar(kampus::kalicilik::MAKS_TALEP2);
    const int acikAdet = motor.acikTalepler(aciklar.data(), static_cast<int>(aciklar.size()));
    d.canliTalepler.clear();
    for (int i = 0; i < acikAdet; ++i) {
        const auto& tb = aciklar[static_cast<std::size_t>(i)];
        const kampus::PaketVerisi pv = kampus::asm_cekirdek::Coz_ASM(tb.paket32);
        const int bekleme = (bugun >= tb.acilisGun) ? static_cast<int>(bugun - tb.acilisGun) : 0;
        const std::uint32_t kmt = kampus::asm_cekirdek::KomutPaketle_ASM(
            static_cast<std::uint8_t>(kampus::UygulamaOpcode::TALEP_EKLE),
            static_cast<std::uint16_t>(tb.ogrNo & 0x0FFFu),
            static_cast<std::uint16_t>(tb.no & 0x0FFFu),
            static_cast<std::uint8_t>(tb.durum));
        d.canliTalepler.push_back(AktifTalepKart{
            tb.ogrNo,
            tb.no,
            tb.paket32,
            kmt,
            tb.acilisGun,
            tb.destekciNo,
            tb.durum,
            bekleme,
            tb.oncelik,
            pv.kategori,
            pv.aciliyet,
            pv.bina,
            pv.donem,
            pv.bayrak,
            tb.teklifNo,
            tb.bildirildi
        });
    }

    // Gercegin tek kaynagi: Motor().gecmis
    d.canliGecmis.assign(static_cast<std::size_t>((std::max)(0, motor.tamamlananSayisi())), {});
    if (!d.canliGecmis.empty()) d.canliGecmis.resize(static_cast<std::size_t>(motor.gecmis(d.canliGecmis.data(), static_cast<int>(d.canliGecmis.size()))));
    OgrenilenleriYenile(d);
    kampus::yz::DestekciKaydi hesap;
    std::uint32_t hesapPaket = 0u;
    if (d.oturumNo != 0u && !d.sistem.Motor().destekciGetir(d.oturumNo, hesap, hesapPaket)) d.oturumNo = 0u;   // baska veri yuklendi
    UygunIsleriYenile(d);
    // Her degisiklikten sonra teklifi olmayan talepler yeniden denenir: bosa cikan veya yeni kaydolan biri uygun olabilir.
    d.otoKuyruk.clear();
    d.otoSira = 0u;
    for (std::size_t i = 0u; i < d.canliTalepler.size(); ++i) if (d.canliTalepler[i].durum == kampus::yz::TalepDurumu::ACIK) d.otoKuyruk.push_back(i);

    CanliVeriMetrikleriniGuncelle(d);
}

void UygunIsleriYenile(GuiDurum& d) {
    d.uygunIsSayisi = d.oturumNo == 0u ? 0 : d.sistem.Motor().uygunIsler(d.oturumNo, d.uygunIsler, 8);
    while (d.uygunIsSayisi > 0 && d.uygunIsler[d.uygunIsSayisi - 1].puan < UYUM_ORTA) --d.uygunIsSayisi;      // puana gore sirali
}

bool OtoEslestir(GuiDurum& d, double ms) {
    auto& motor = d.sistem.Motor();
    if (!motor.yzAcik() || d.otoSira >= d.otoKuyruk.size()) return false;
    const auto bas = std::chrono::steady_clock::now();
    do {
        AktifTalepKart& k = d.canliTalepler[d.otoKuyruk[d.otoSira++]];
        kampus::uygulama::OneriSonucu r;
        if (!motor.teklifGonder(r, k.kaynakId, true)) continue;       // uygun kisi yok: talep acik kalir
        k.teklifNo = r.kartlar[0].ogrNo;
        k.durum = kampus::yz::TalepDurumu::ONERILDI;
        ++d.otoGonderilen;
        if (k.teklifNo == d.oturumNo) d.hesapMesaji.clear();
    } while (d.otoSira < d.otoKuyruk.size() && std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - bas).count() < ms);
    if (d.otoSira >= d.otoKuyruk.size() && d.otoGonderilen > 0) {
        OlayEkle(d, "Yapay zeka " + std::to_string(d.otoGonderilen) + " talep için teklif gönderdi.");
        d.otoGonderilen = 0;
    }
    return true;
}

namespace {
// Serbest metin kutusu: harf, Backspace ve Ctrl+V. Metin degistiyse true.
bool MetneYaz(std::wstring& metin, std::size_t maks, wchar_t ch) {
    const auto ekle = [&metin, maks](wchar_t c) { if (metin.size() < maks) metin += (c == L'\n' || c == L'\t' || c == L'\r') ? L' ' : c; };
    if (ch == L'\b') { if (metin.empty()) return false; metin.pop_back(); return true; }
    if (ch == 22) {                                                                         // Ctrl+V
        if (OpenClipboard(nullptr) == 0) return false;
        if (const HANDLE h = GetClipboardData(CF_UNICODETEXT)) if (const auto* p = static_cast<const wchar_t*>(GlobalLock(h))) { for (; *p != L'\0'; ++p) if (*p != L'\r') ekle(*p); GlobalUnlock(h); }
        CloseClipboard();
        return true;
    }
    if (ch < 32 || ch == 127) return false;                                                 // 127: Ctrl+Backspace
    ekle(ch);
    return true;
}
} // namespace

bool KlavyeKarakterIsle(GuiDurum& d, wchar_t ch) {
    if (ch == 27) { // ESC
        if (d.odakliGirdiId != -1) {
            d.odakliGirdiId = -1;
            return true;
        }
        return false;
    }
    if (d.odakliGirdiId == HIT_INPUT_METIN) {
        if (ch == L'\r') return EkranYardimTikla(d, HIT_YARDIM_BASE + 10, false);          // Enter: anla
        if (!MetneYaz(d.yardimMetin, 220u, ch)) return false;
        d.yardimVar = false;                         // metin degisti: eski anlam gecersiz
        d.yardimMesaj.clear();
        return true;
    }
    if (d.odakliGirdiId == HIT_INPUT_ARAMA) {
        if (d.aktifEkran != EKRAN_TALEPLER || !MetneYaz(d.talepArama, 40u, ch)) return false;
        d.talepSayfa = 0;
        return true;
    }
    std::size_t maksUz = 9u;
    std::string* hedef = OdakliMetinAl(d, maksUz);
    if (hedef == nullptr) {
        return false;
    }
    if (ch == L'\b') {
        if (!hedef->empty()) {
            hedef->pop_back();
            return true;
        }
        return false;
    }
    if (ch == L'\r') {
        // Enter: ilgili ekranin birincil aksiyonunu tetikle
        if (d.odakliGirdiId == HIT_INPUT_YARDIM_OGR && d.aktifEkran == EKRAN_HESAP) {
            return EkranHesapTikla(d, HIT_HESAP_GIRIS, false);
        }
        return false;
    }
    if (ch >= L'0' && ch <= L'9') {
        if (hedef->size() < maksUz) {
            hedef->push_back(static_cast<char>(ch));
            return true;
        }
    }
    return false;
}

namespace {
// Birbirinden farkli yardim eden ogrenciler: yetkinlik, haftalik program, sinav gunu, gecmis ve yuk.
void EkDestekcileriOlustur(GuiDurum& d, int adet) {
    using namespace kampus;
    auto& motor = d.sistem.Motor();
    const int bugun = static_cast<int>(motor.bugun());
    yz::Rng r(2026u);
    for (int i = 0; i < adet; ++i) {
        yz::DestekciKaydi k;
        k.ogrNo = 1015u + static_cast<std::uint32_t>(i);
        while (k.yetkinlik == 0u)
            for (int c = 0; c < yz::KATEGORI_SAYISI; ++c) if (r.birim() < 0.35) k.yetkinlik = static_cast<std::uint16_t>(k.yetkinlik | (1u << c));
        for (int g = 0; g < 5; ++g) {                  // gunlerin cogunda 2-6 saatlik bir bos aralik
            if (r.birim() >= 0.75) continue;
            const int bas = r.tam(13), son = (std::min)(16, bas + 2 + r.tam(5));
            for (int s = bas; s < son; ++s) k.saat[(g * 16 + s) / 32] |= 1u << ((g * 16 + s) % 32);
        }
        if (r.birim() < 0.25) k.sinavGun = static_cast<std::uint8_t>(1u << r.tam(5));
        if (r.birim() >= 0.2) {                        // beste biri yeni gonullu: gecmisi yok
            const double kabulEgilimi = 0.3 + 0.65 * r.birim(), guven = 0.5 + 0.5 * r.birim();
            k.oneri = 1u + static_cast<std::uint32_t>(r.tam(16));
            for (std::uint32_t j = 0u; j < k.oneri; ++j) if (r.birim() < kabulEgilimi) {
                ++k.kabul;
                if (r.birim() >= guven) continue;
                ++k.tamam;
                int c = r.tam(yz::KATEGORI_SAYISI);
                while (((k.yetkinlik >> c) & 1u) == 0u) c = (c + 1) % yz::KATEGORI_SAYISI;
                if (k.deneyim[c] < 15u) ++k.deneyim[c];
            }
            k.aktifGorev = static_cast<std::uint8_t>((std::min)(k.kabul - k.tamam, static_cast<std::uint32_t>(r.tam(4))));
            if (k.kabul > 0u && bugun > 1) k.kabulGun[1] = static_cast<std::uint16_t>(1 + r.tam(bugun - 1));
            if (k.kabul > 1u && k.kabulGun[1] > 1u) k.kabulGun[0] = static_cast<std::uint16_t>(1 + r.tam(k.kabulGun[1]));
        }
        const int donem = 1 + r.tam(8);
        const std::uint32_t paket = asm_cekirdek::Paketle_ASM(0u, 1u, static_cast<std::uint8_t>(r.tam(9)), static_cast<std::uint8_t>(donem),
            static_cast<std::uint8_t>((donem >= 5 ? BAYRAK_UST_DONEM : 0u) | (r.birim() < 0.4 ? BAYRAK_LAB_YETKI : 0u)));
        motor.destekciKaydet(k, paket);
        d.sistem.ProfilEkleVeyaGuncelle(k.ogrNo, paket);
    }
}
} // namespace

void DemoBaslat(GuiDurum& d, int ekDestekci) {
    std::ostringstream sessiz;
    kampus::uygulama::HazirDemoVerisiYukle(d.sistem, sessiz);
    Sekil34GrafiYukle(d.kampusGrafi);

    auto& motor = d.sistem.Motor();
    motor.sifirla();
    motor.grafAta(d.kampusGrafi);

    // 3 kampus bolgesi: [0..2]=0, [3..5]=1, [6..8]=2
    motor.bolgeAta(0, 0);
    motor.bolgeAta(1, 0);
    motor.bolgeAta(2, 0);
    motor.bolgeAta(3, 1);
    motor.bolgeAta(4, 1);
    motor.bolgeAta(5, 1);
    motor.bolgeAta(6, 2);
    motor.bolgeAta(7, 2);
    motor.bolgeAta(8, 2);

    // 14 cesitli destekci (yetkinlik, saat, sinav gunu, gecmis; 1012 ve 1014 hic onerilmemis)
    struct DemoDestekci {
        std::uint32_t ogrNo;
        std::uint8_t  bina;
        std::uint8_t  donem;
        std::uint8_t  bayrak;
        std::uint16_t yetkinlik;
        std::uint32_t s0, s1, s2;
        std::uint8_t  sinavGun;
        std::uint8_t  aktifGorev;
        std::uint16_t kGun0, kGun1;
        std::uint32_t oneri, kabul, tamam;
        std::uint8_t  deneyim;
    };

    constexpr std::uint16_t GY = kampus::yz::GUN_YOK;
    constexpr std::uint8_t B_ABC = static_cast<std::uint8_t>(kampus::BAYRAK_A | kampus::BAYRAK_B | kampus::BAYRAK_C);
    constexpr std::uint8_t B_BC  = static_cast<std::uint8_t>(kampus::BAYRAK_B | kampus::BAYRAK_C);
    constexpr std::uint8_t B_ABCU = static_cast<std::uint8_t>(B_ABC | kampus::BAYRAK_UST_DONEM);
    constexpr std::uint8_t B_ABCUL = static_cast<std::uint8_t>(B_ABCU | kampus::BAYRAK_LAB_YETKI);
    constexpr std::uint8_t B_BCU = static_cast<std::uint8_t>(B_BC | kampus::BAYRAK_UST_DONEM);
    constexpr std::uint8_t B_BCUL = static_cast<std::uint8_t>(B_BCU | kampus::BAYRAK_LAB_YETKI);

    const DemoDestekci destekciler[14] = {
        { 1001u, 0u, 4u, B_ABC,   0x2Du, 0x0F0F0F0Fu, 0x00FF00FFu, 0x00FFu, 0x01u, 1u, GY, GY,  6u,  5u,  4u, 2u },
        { 1002u, 1u, 3u, B_ABC,   0x15u, 0x00FF0FF0u, 0x0F0F0F0Fu, 0x0F0Fu, 0x02u, 1u, GY, 2u,  8u,  6u,  5u, 3u },
        { 1003u, 3u, 5u, B_BCUL,  0x2Bu, 0x0F0F0F0Fu, 0x00F0F0F0u, 0x00F0u, 0x08u, 2u, GY, 4u, 10u,  3u,  2u, 1u },
        { 1004u, 2u, 6u, B_ABCU,  0x3Du, 0x33333333u, 0x0F0F0F0Fu, 0x00FFu, 0x04u, 0u, GY, 1u,  9u,  8u,  7u, 4u },
        { 1005u, 4u, 5u, B_ABCU,  0x3Fu, 0x0F0F0F0Fu, 0x33333333u, 0x0F0Fu, 0x10u, 1u, GY, 2u, 11u,  9u,  8u, 4u },
        { 1006u, 7u, 6u, B_BCU,   0x1Fu, 0x00FF00FFu, 0x00FF00FFu, 0x00FFu, 0x20u, 2u, GY, 3u,  7u,  5u,  4u, 2u },
        { 1007u, 4u, 7u, B_ABCUL, 0x3Fu, 0x0F0F0FFFu, 0x0F0F0FFFu, 0x0FFFu, 0x08u, 0u, GY, 1u, 14u, 13u, 12u, 6u },
        { 1008u, 1u, 6u, B_ABCUL, 0x37u, 0x0FF00FF0u, 0x0FF00FF0u, 0x0FF0u, 0x01u, 0u, GY, GY, 12u, 11u, 10u, 5u },
        { 1009u, 3u, 8u, B_BCUL,  0x3Fu, 0x0F0F0F0Fu, 0x0F0F0F0Fu, 0x0F0Fu, 0x00u, 2u, 8u, 9u, 15u, 14u, 13u, 7u }, // haftalik sinirda
        { 1010u, 5u, 2u, B_BC,    0x1Cu, 0x000F000Fu, 0x000F000Fu, 0x000Fu, 0x08u, 1u, GY, GY,  9u,  3u,  2u, 1u },
        { 1011u, 6u, 7u, B_BCU,   0x3Fu, 0x0F0F0F0Fu, 0x0F0F0F0Fu, 0x0F0Fu, 0x02u, 5u, GY, 5u, 16u, 12u, 10u, 5u }, // aktif gorev sinirinda (5)
        { 1012u, 4u, 5u, B_ABCUL, 0x3Fu, 0x0F0F0F0Fu, 0x0F0F0F0Fu, 0x0FFFu, 0x00u, 0u, GY, GY,  0u,  0u,  0u, 0u }, // hic onerilmemis (Yeni gonullu)
        { 1013u, 8u, 7u, B_BCUL,  0x3Fu, 0x0FF00FF0u, 0x0F0F0F0Fu, 0x0F0Fu, 0x04u, 1u, GY, 2u, 13u, 11u, 10u, 5u },
        { 1014u, 2u, 4u, B_ABC,   0x35u, 0x0F0F0FF0u, 0x00FF00FFu, 0x00FFu, 0x00u, 0u, GY, GY,  0u,  0u,  0u, 0u }  // hic onerilmemis (Yeni gonullu)
    };

    for (const auto& ds : destekciler) {
        kampus::yz::DestekciKaydi dk{};
        dk.ogrNo = ds.ogrNo;
        dk.saat[0] = ds.s0;
        dk.saat[1] = ds.s1;
        dk.saat[2] = ds.s2;
        dk.yetkinlik = ds.yetkinlik;
        dk.sinavGun = ds.sinavGun;
        dk.aktifGorev = ds.aktifGorev;
        dk.kabulGun[0] = ds.kGun0;
        dk.kabulGun[1] = ds.kGun1;
        dk.oneri = ds.oneri;
        dk.kabul = ds.kabul;
        dk.tamam = ds.tamam;
        for (int k = 0; k < kampus::yz::KATEGORI_SAYISI; ++k) {
            if ((ds.yetkinlik & (1u << static_cast<unsigned>(k))) != 0u) {
                dk.deneyim[k] = ds.deneyim;
            }
        }
        const std::uint32_t pkt = kampus::asm_cekirdek::Paketle_ASM(
            0u, 8u, ds.bina, ds.donem, ds.bayrak);
        motor.destekciKaydet(dk, pkt);
        d.sistem.ProfilEkleVeyaGuncelle(ds.ogrNo, pkt);
    }

    // 1 tamamlanmis gecmis kaydi (gun 6)
    motor.gunAyarla(6u);
    {
        kampus::PaketVerisi pvGecmis{ 0u, 9u, 1u, 4u, B_ABC };
        const std::uint32_t gecmisId = motor.talepAc(1006u, pvGecmis, 0u);
        if (gecmisId != 0u) {
            kampus::uygulama::OneriSonucu on{};
            if (motor.oner(on, gecmisId) && on.kartSayisi > 0) {
                if (motor.sec(gecmisId, on.kartlar[0].ogrNo)) {
                    motor.sonuclandir(gecmisId, true);
                }
            }
        }
    }

    // 6 aktif talep (gun 7..10 -> farkli bekleme gunleri, kategoriler ve binalar)
    struct OrnekTalep { std::uint32_t gun; std::uint32_t ogr; std::uint8_t kat, acil, bina, donem, bayrak; };
    const OrnekTalep ornekler[6] = {
        {  7u, 1001u, 5u, 14u, 0u, 4u, static_cast<std::uint8_t>(kampus::BAYRAK_A | kampus::BAYRAK_B | kampus::BAYRAK_C | kampus::BAYRAK_REFAKAT) },
        {  8u, 1002u, 0u, 12u, 1u, 3u, static_cast<std::uint8_t>(kampus::BAYRAK_A | kampus::BAYRAK_B | kampus::BAYRAK_C) },
        {  8u, 1003u, 1u, 11u, 3u, 5u, static_cast<std::uint8_t>(kampus::BAYRAK_B | kampus::BAYRAK_C | kampus::BAYRAK_LAB_YETKI) },
        {  9u, 1004u, 3u, 10u, 2u, 2u, static_cast<std::uint8_t>(kampus::BAYRAK_A | kampus::BAYRAK_B | kampus::BAYRAK_C) },
        {  9u, 1005u, 4u, 13u, 4u, 1u, static_cast<std::uint8_t>(kampus::BAYRAK_A | kampus::BAYRAK_B | kampus::BAYRAK_C) },
        { 10u, 1006u, 2u,  8u, 7u, 6u, static_cast<std::uint8_t>(kampus::BAYRAK_B | kampus::BAYRAK_C) }
    };
    for (const auto& o : ornekler) {
        motor.gunAyarla(o.gun);
        kampus::PaketVerisi pv{ o.kat, o.acil, o.bina, o.donem, o.bayrak };
        motor.talepAc(o.ogr, pv, 0u);
    }
    motor.gunAyarla(10u);
    EkDestekcileriOlustur(d, ekDestekci);

    // Yeni ekran durumlarini temizle
    d.seciliTalepNo = 0u;
    d.seciliTalepVar = false;
    d.sonOneriVar = false;
    d.oneriDurumMesaji.clear();
    d.formHataMesaji.clear();
    d.sonEgitimVar = false;
    d.modelGeriOnayBekliyor = false;
    d.modelDurumMesaji.clear();
    motor.yzAyarla(true);
    d.kayitDonusu = -1;
    d.oturumNo = 0u;
    d.yardimOgrStr.clear();
    d.hesapMesaji.clear();
    d.otoGonderilen = 0;
    d.talepSayfa = 0;
    d.talepArama.clear();
    d.yardimMetin.clear();
    d.yardimVar = false;
    d.yardimMesaj.clear();

    // B0 -> B3 normal (90m) vs engelsiz (260m) farki gorunur kalsin
    d.baslangicBina = 0;
    d.hedefBina = 3;
    d.sadeceEngelsiz = false;
    d.bfsModu = false;

    kampus::veri::BSTAgaci bst;
    kampus::veri::AVLAgaci avl;
    for (int i = 1; i <= 100; ++i) {
        bst.ekle(i, static_cast<std::uint32_t>(i));
        avl.ekle(i, static_cast<std::uint32_t>(i));
    }
    d.bstYukseklik = bst.yukseklik();
    d.avlYukseklik = avl.yukseklik();

    CanliOzetYenile(d);
    FormProfilYukle(d);
    KdasBasaDon(d);
    for (int step = 0; step < 10; ++step) {
        d.kdas.dizi.cevrimIlerle();
    }

    std::uint32_t pkt = 0u;
    bool hit = false;
    if (d.sistem.ProfilBul(d.sonArananOgr, pkt, hit)) {
        d.l1DurumMesaji = "Öğr. #" + std::to_string(d.sonArananOgr) +
                          (hit ? " -> L1 HIT" : " -> L1 MISS (Hash'ten yüklendi)");
    }

    Kda32YenidenHesapla(d);
    GunlukEkle(d, "Kampüs Dayanışma Ağı hazır: " + std::to_string(d.canliTalepler.size()) +
                  " aktif talep, " + std::to_string(motor.destekciSayisi()) + " destekçi.");
}

void Kda32YenidenHesapla(GuiDurum& d) {
    d.kdaOrijinalProg = DemoProgramUret(d.seciliDemo, d.ozelKomutYok);
    d.kdaOptProg = kda32::OptimizeEt(d.kdaOrijinalProg, false);

    kda32::BoruHattiSimulatoru sim;
    d.kdaCpiOnbellek[0] = sim.Calistir(d.kdaOrijinalProg, false);
    d.kdaCpiOnbellek[1] = sim.Calistir(d.kdaOptProg,      false);
    d.kdaCpiOnbellek[2] = sim.Calistir(d.kdaOrijinalProg, true);
    d.kdaCpiOnbellek[3] = sim.Calistir(d.kdaOptProg,      true);

    const int idx = (d.fwdAcik ? 2 : 0) + (d.optAcik ? 1 : 0);
    d.kdaSonuc = d.kdaCpiOnbellek[idx];
    const auto& aktifProg = d.optAcik ? d.kdaOptProg : d.kdaOrijinalProg;
    d.kdaHazard = kda32::HazardAnalizEt(aktifProg, d.fwdAcik);
    d.kdaCevrimKaydirma = 0;
    d.kdaGuncel = true;
}

void TestVeBenchmarkCalistir(GuiDurum& d) {
    d.testSonuclari.clear();
    auto ekle = [&](const char* kod, const char* ad, bool ok, bool harici = false) {
        d.testSonuclari.push_back(TestMaddeSonucu{kod, ad, ok, harici});
    };

    {
        const std::uint32_t p = kampus::asm_cekirdek::Paketle_ASM(3, 12, 45, 6, 5);
        const kampus::PaketVerisi c = kampus::asm_cekirdek::Coz_ASM(p);
        ekle("T-01", "32-bit Paketleme (0x3C2D0605)",
             p == 0x3C2D0605u && c.kategori == 3 && c.aciliyet == 12 &&
             c.bina == 45 && c.donem == 6 && c.bayrak == 5);
    }
    ekle("T-02", "Boole 16/16 ASM == C++",
         kampus::asm_cekirdek::Boole16DurumDogrula());
    ekle("T-03", "Öncelik 118/+30 & ADD/ADC",
         kampus::asm_cekirdek::OncelikPuani_ASM(12, 3, false, 45, 40) == 118 &&
         kampus::asm_cekirdek::OncelikPuani_ASM(12, 3, true, 45, 40) == 148 &&
         kampus::asm_cekirdek::OncelikPuani_ASM(1, 0, false, 0, 200) == 0 &&
         kampus::asm_cekirdek::ToplamBonus64_ASM(0x1FFFFFFFFULL, 0x200000005ULL) == 0x400000004ULL);
    {
        bool ok = (kampus::asm_cekirdek::OpcodeYonlendir_ASM(15u) == -1);
        for (std::uint8_t op = 0u; op <= 6u; ++op) {
            ok = ok && (kampus::asm_cekirdek::OpcodeYonlendir_ASM(op) == static_cast<std::int32_t>(op));
        }
        ekle("T-04", "Komut Opcode 0..6 & 15 red", ok);
    }
    {
        kampus::asm_cekirdek::L1OnBellek l1;
        std::uint32_t v = 0u;
        l1.Yaz(1001u, 111u);
        const bool h1 = l1.Oku(1001u, v) && v == 111u;
        l1.Yaz(1017u, 222u);
        const bool m1 = !l1.Oku(1001u, v);
        ekle("T-05", "L1 16 Satır & Mod-16 Çakışma", h1 && m1);
    }
    {
        kampus::veri::Yigin<int> y;
        int x = 0;
        const bool u0 = !y.cikar(x);
        y.it(1); y.it(2); y.it(3);
        y.cikar(x); y.cikar(x);
        ekle("T-06", "Stack Undo & Underflow", u0 && x == 2 && y.boyut() == 1u);
    }
    {
        kampus::veri::DaireselQueue<int> q(4u);
        q.ekle(1); q.ekle(2); q.ekle(3);
        int x = 0;
        q.cikar(x);
        q.ekle(4); q.ekle(5);
        ekle("T-07", "Dairesel Queue Wrap-Around", x == 1 && q.boyut() == 4u);
    }
    {
        kampus::veri::TekYonluListe sll; sll.sonaEkle({1u, 10u}); sll.sonaEkle({2u, 20u}); sll.sil(1u);
        kampus::veri::CiftYonluListe dll; dll.sonaEkle({1u, 10u}); dll.sonaEkle({2u, 20u});
        kampus::veri::DaireselListe cll; cll.sonaEkle({7u, 70u});
        ekle("T-08", "Tek/Çift/Dairesel Listeler",
             sll.boyut() == 1u && dll.boyut() == 2u && cll.boyut() == 1u);
    }
    ekle("T-09", "BST(100) vs AVL(7) 1..100",
         d.bstYukseklik == 100 && d.avlYukseklik <= 8);
    {
        kampus::veri::MaxHeap mh;
        for (int i = 1; i <= 20; ++i) mh.ekle((i * 17) % 100, static_cast<std::uint32_t>(i));
        bool ok = true; int onceki = 1000; kampus::veri::HeapOgesi o{};
        while (mh.cikarMax(o)) { if (o.oncelik > onceki) ok = false; onceki = o.oncelik; }
        ekle("T-10", "Max-Heap 20 Talep Azalan", ok);
    }
    {
        kampus::veri::HashTablosu<std::uint32_t, std::uint32_t> h(101u);
        h.ekle(1001u, 11u); h.ekle(1102u, 22u);
        ekle("T-11", "Hash N=101 Zincirleme",
             h.bul(1001u) != nullptr && h.bul(1102u) != nullptr && h.sil(1001u));
    }
    {
        kampus::veri::YolSonucu n{}, e{};
        d.kampusGrafi.bfs(0, 3, n, false);
        d.kampusGrafi.engelsizDijkstra(0, 3, e);
        ekle("T-12", "Graf B0->B3 90m vs 260m",
             n.bulundu && n.toplamMesafe == 90 && e.bulundu && e.toplamMesafe == 260);
    }
    {
        kampus::kalicilik::BellekAnlikGoruntu g1, g2;
        g1.profiller.push_back({1001u, 0x3C2D0605u});
        std::vector<std::uint8_t> ham;
        const bool ok1 = kampus::kalicilik::anlikGoruntuSerilestir(g1, ham).basarili();
        const bool ok2 = kampus::kalicilik::anlikGoruntuCoz(ham, g2).basarili();
        ham[0] ^= 0xFFu;
        const bool ok3 = !kampus::kalicilik::anlikGoruntuCoz(ham, g2).basarili();
        ekle("T-13", ".bin KDA1 & FNV-1a Red", ok1 && ok2 && ok3);
    }
    {
        const auto der = kda32::KkdDerle(kda32::OrnekKkdMetni(), false);
        kda32::TekCevrimIslemci p, pw;
        p.Calistir(der.program);
        const std::vector<std::uint32_t> sonsuz = { kda32::KodlaJ(kda32::Op::J, 0u) };
        const bool wd = !pw.Calistir(sonsuz) && pw.watchdogTetiklendi;
        const int* rs1 = der.degiskenTablosu.bul("s1");
        ekle("T-14", "KDA-32 Özel & Watchdog",
             der.basarili && rs1 != nullptr && p.R[*rs1] == 118u && wd);
    }
    {
        const auto z = DemoProgramUret(0, false);
        const auto opt = kda32::OptimizeEt(z, false);
        const auto r0 = kda32::HazardAnalizEt(z, false);
        const auto r1 = kda32::HazardAnalizEt(opt, false);
        ekle("T-15", "Optimizer 6-Komut 16->10",
             r0.tahminiCevrim == 16 && r1.tahminiCevrim == 10);
    }
    {
        const auto z = DemoProgramUret(0, false);
        const auto opt = kda32::OptimizeEt(z, false);
        kda32::BoruHattiSimulatoru sim;
        const auto b0 = sim.Calistir(z, false);
        const auto b1 = sim.Calistir(opt, true);
        ekle("T-16", "Boru Hattı 16/6 -> 10/0",
             b0.toplamCevrim == 16u && b0.beklemeSayisi == 6u &&
             b1.toplamCevrim == 10u && b1.beklemeSayisi == 0u);
    }
    {
        // T-17: Adaysiz talep kuyrukta kalir, gecmise gecmez
        kampus::uygulama::DayanismaMotoru m;
        kampus::veri::KampusGrafi g;
        g.kenarEkle(0, 1, 100, true, true);
        m.grafAta(g);
        m.bolgeAta(0, 0);
        m.bolgeAta(1, 0);
        m.gunAyarla(10u);
        kampus::yz::DestekciKaydi k1{};
        k1.ogrNo = 1u;
        k1.saat[0] = 0xFFu;
        kampus::yz::DestekciKaydi k2{};
        k2.ogrNo = 2u;
        k2.yetkinlik = static_cast<std::uint16_t>(1u << 3u);
        k2.saat[0] = 0xFFu;
        m.destekciKaydet(k1, kampus::asm_cekirdek::Paketle_ASM(0u, 1u, 0u, 4u, 0u));
        m.destekciKaydet(k2, kampus::asm_cekirdek::Paketle_ASM(0u, 1u, 1u, 4u, 0u));
        const std::uint32_t tno = m.talepAc(1u, kampus::PaketVerisi{2u, 10u, 0u, 4u, 0u});
        kampus::uygulama::OneriSonucu on{};
        kampus::uygulama::TalepBilgisi tb[4]{};
        const bool onerYok = !m.oner(on, tno) && on.kartSayisi == 0 && on.elenen.yetkinlik == 1;
        const bool kuyrukta = (m.acikTalepler(tb, 4) == 1) && (tb[0].no == tno) &&
                              (tb[0].durum == kampus::yz::TalepDurumu::ACIK) && (m.gecmis(tb, 4) == 0);
        ekle("T-17", "Adaysız talep kuyrukta", tno != 0u && onerYok && kuyrukta);
    }
    {
        // T-18: Dijkstra en kisa mesafe, BFS en az durak
        kampus::veri::KampusGrafi g;
        g.kenarEkle(0, 3, 500, true, true);
        g.kenarEkle(0, 1, 10, true, true);
        g.kenarEkle(1, 2, 10, true, true);
        g.kenarEkle(2, 3, 10, false, true);
        kampus::veri::YolSonucu yd{}, yb{}, ye{};
        const bool okD = g.dijkstra(0, 3, yd, false) && yd.toplamMesafe == 30 && yd.yolUzunlugu == 4;
        const bool okB = g.bfs(0, 3, yb, false) && yb.yolUzunlugu == 2 && yb.toplamMesafe == 500;
        const bool okE = g.dijkstra(0, 3, ye, true) && ye.toplamMesafe == 500;
        ekle("T-18", "Dijkstra / BFS farkı", okD && okB && okE);
    }
    {
        // T-19: NoronTopla ASM == CPP
        const std::int8_t g1[16] = { 12, -5, 127, -128, 0, 33, -71, 64, 15, -9, 100, -100, 7, 8, -1, 42 };
        const std::int8_t w1[16] = { -3, 11, 2, -4, 99, -12, 8, -7, 127, -128, 1, -1, 5, -6, 13, 21 };
        const bool ok16 = kampus::asm_cekirdek::NoronTopla_ASM(g1, w1, 16, 1234) ==
                          kampus::asm_cekirdek::NoronTopla_CPP(g1, w1, 16, 1234);
        const bool ok0  = kampus::asm_cekirdek::NoronTopla_ASM(g1, w1, 0, -77) == -77;
        const bool ok8  = kampus::asm_cekirdek::NoronTopla_ASM(g1, w1, 8, -500) ==
                          kampus::asm_cekirdek::NoronTopla_CPP(g1, w1, 8, -500);
        ekle("T-19", "NoronTopla ASM == C++", ok16 && ok0 && ok8);
    }
    {
        // T-20: OrtakSaat ASM == CPP
        const std::uint32_t aDizi[5] = { 0u, 0xFFFFFFFFu, 0x0F0F0F0Fu, 0xAAAAAAAAu, 0x13579BDFu };
        const std::uint32_t bDizi[5] = { 0xFFFFFFFFu, 0xFFFFFFFFu, 0x00FF00FFu, 0x55555555u, 0xFDB97531u };
        bool ok = true;
        for (int i = 0; i < 5; ++i) {
            ok = ok && (kampus::asm_cekirdek::OrtakSaat_ASM(aDizi[i], bDizi[i]) ==
                        kampus::asm_cekirdek::OrtakSaat_CPP(aDizi[i], bDizi[i]));
        }
        ekle("T-20", "OrtakSaat ASM == C++", ok);
    }
    // T-21 dosya testi ayri test programinda (test_motor) calistirilir
    ekle("T-21", "Sürüm 1 dosyası (test_motor)", false, true);
    {
        // T-22: Esit puanda once acilan talep one gecer
        kampus::uygulama::DayanismaMotoru m;
        kampus::veri::KampusGrafi g;
        g.kenarEkle(0, 1, 100, true, true);
        m.grafAta(g);
        m.gunAyarla(10u);
        kampus::yz::DestekciKaydi k1{};
        k1.ogrNo = 1u;
        k1.saat[0] = 0xFFu;
        m.destekciKaydet(k1, kampus::asm_cekirdek::Paketle_ASM(0u, 1u, 0u, 4u, 0u));
        const std::uint32_t t1 = m.talepAc(1u, kampus::PaketVerisi{0u, 8u, 0u, 4u, 0u});
        const std::uint32_t t2 = m.talepAc(1u, kampus::PaketVerisi{0u, 8u, 0u, 4u, 0u});
        const std::uint32_t t3 = m.talepAc(1u, kampus::PaketVerisi{0u, 12u, 0u, 4u, 0u});
        kampus::uygulama::TalepBilgisi tb[4]{};
        const int n = m.acikTalepler(tb, 4);
        const bool ok = (n == 3) && (tb[0].no == t3) && (tb[1].no == t1) &&
                        (tb[2].no == t2) && (tb[1].oncelik == tb[2].oncelik);
        ekle("T-22", "Eşit puanda önce açılan", ok);
    }
    {
        // YZ-1: KDA-S sistolik dizi ciktisi == MatrisCarp_CPP
        constexpr int YIGIN = 4;
        constexpr int GIRIS = kampus::yz::OZNITELIK_SAYISI;
        constexpr int CIKIS = KDAS_NORON;
        std::int8_t girdi[YIGIN * GIRIS]{};
        for (int i = 0; i < YIGIN * GIRIS; ++i) {
            girdi[i] = static_cast<std::int8_t>((i * 19 + 7) % 128);
        }
        const auto& mdl = d.sistem.Motor().model();
        std::int8_t agirlik[GIRIS * CIKIS]{};
        for (int r = 0; r < GIRIS; ++r) {
            for (int c = 0; c < CIKIS; ++c) {
                agirlik[r * CIKIS + c] = mdl.w1[r][c];
            }
        }
        std::int32_t ciktiKdas[YIGIN * CIKIS]{};
        std::int32_t ciktiCpp[YIGIN * CIKIS]{};
        kampus::kda_s::SistolikDizi dizi;
        kampus::kda_s::IsAlanlari isA{0, 0, YIGIN, GIRIS, CIKIS};
        const auto h = dizi.calistir(kampus::kda_s::IsPaketle(isA), girdi, agirlik, mdl.q1, ciktiKdas);
        kampus::kda_s::MatrisCarp_CPP(YIGIN, GIRIS, CIKIS, girdi, agirlik, mdl.q1, ciktiCpp);
        bool ok = (h == kampus::kda_s::Hata::YOK);
        for (int i = 0; i < YIGIN * CIKIS; ++i) {
            if (ciktiKdas[i] != ciktiCpp[i]) {
                ok = false;
            }
        }
        ekle("YZ-1", "KDA-S == MatrisCarp_CPP", ok);
    }

    constexpr int TEKRAR = 100000;
    volatile std::uint32_t sink = 0u;
    auto olc = [](auto fn) {
        const auto t0 = std::chrono::high_resolution_clock::now();
        fn();
        const auto t1 = std::chrono::high_resolution_clock::now();
        return std::chrono::duration<double, std::micro>(t1 - t0).count();
    };

    d.benchmark.paketCppUs = olc([&]() {
        std::uint32_t a = 0u;
        for (int i = 0; i < TEKRAR; ++i) a ^= kampus::asm_cekirdek::Paketle_CPP(3, 12, static_cast<std::uint8_t>(i), 6, 5);
        sink = a;
    });
    d.benchmark.paketAsmUs = olc([&]() {
        std::uint32_t a = 0u;
        for (int i = 0; i < TEKRAR; ++i) a ^= kampus::asm_cekirdek::Paketle_ASM(3, 12, static_cast<std::uint8_t>(i), 6, 5);
        sink = a;
    });
    d.benchmark.booleCppUs = olc([&]() {
        std::uint32_t a = 0u;
        for (int i = 0; i < TEKRAR; ++i) a += kampus::asm_cekirdek::EslesmeUygunMu_CPP(static_cast<std::uint8_t>(i & 0x0F)) ? 1u : 0u;
        sink = a;
    });
    d.benchmark.booleAsmUs = olc([&]() {
        std::uint32_t a = 0u;
        for (int i = 0; i < TEKRAR; ++i) a += kampus::asm_cekirdek::EslesmeUygunMu_ASM(static_cast<std::uint8_t>(i & 0x0F)) ? 1u : 0u;
        sink = a;
    });
    d.benchmark.oncCppUs = olc([&]() {
        std::int32_t a = 0;
        for (int i = 0; i < TEKRAR; ++i) a += kampus::asm_cekirdek::OncelikPuani_CPP(12, 3, (i & 1) != 0, 45, i & 0x3F);
        sink = static_cast<std::uint32_t>(a);
    });
    d.benchmark.oncAsmUs = olc([&]() {
        std::int32_t a = 0;
        for (int i = 0; i < TEKRAR; ++i) a += kampus::asm_cekirdek::OncelikPuani_ASM(12, 3, (i & 1) != 0, 45, i & 0x3F);
        sink = static_cast<std::uint32_t>(a);
    });
    d.benchmark.olculdu = true;
    int gecen = 0;
    int calisan = 0;
    for (const auto& t : d.testSonuclari) {
        if (!t.harici) {
            ++calisan;
            if (t.gecti) ++gecen;
        }
    }
    GunlukEkle(d, "T-01..T-22 + YZ-1 kabul testleri (" + std::to_string(gecen) + "/" +
                  std::to_string(calisan) + ", T-21 test_motor) ve 100.000x C++ vs __asm karşılaştırması tamamlandı.");
}

} // namespace gui
