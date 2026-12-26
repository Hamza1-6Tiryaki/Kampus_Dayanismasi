#include "ekran_ogrenci_form.h"

#include <cstdlib>
#include <string>

#include "ekran_hesap.h"
#include "../asm_cekirdek/paket_asm.h"
#include "../ortak/turler.h"

namespace gui {
namespace {
enum : int {
    HIT_FORM_BINA    = HIT_OGR_FORM_BASE + 20,   // +0..+8
    HIT_FORM_DONEM   = HIT_OGR_FORM_BASE + 30,   // +0..+7: 1.-8. donem
    HIT_FORM_YETKIN  = HIT_OGR_FORM_BASE + 50,   // +0..+5
    HIT_FORM_SAAT    = HIT_OGR_FORM_BASE + 60,   // +0..+19: gun * 4 + dilim
    HIT_FORM_SINAV   = HIT_OGR_FORM_BASE + 80,   // +0..+4: Pzt..Cum
    HIT_FORM_LAB     = HIT_OGR_FORM_BASE + 90,
    HIT_FORM_KAYDET  = HIT_OGR_FORM_BASE + 100,
    HIT_FORM_VAZGEC  = HIT_OGR_FORM_BASE + 101
};
D2D1_RECT_F R(float l, float t, float r, float b) { return D2D1::RectF(l, t, r, b); }
std::uint32_t FormNo(const GuiDurum& d) { return static_cast<std::uint32_t>(std::strtoul(d.formOgrNo.c_str(), nullptr, 10)); }
// Yalnizca giris yapan kisi kendi profilini degistirir; Kaydol akisinda yeni numara kaydedilir.
bool Duzenlenebilir(const GuiDurum& d) { return FormNo(d) != 0u && (d.kayitDonusu >= 0 || d.oturumNo == FormNo(d)); }

// Gun g (0..4), saat s (0..15, 0: 08:00) -> bit g * 16 + s; her dilim 4 saattir.
std::uint32_t& Dilim(std::uint32_t (&saat)[3], int i, std::uint32_t& maske) {
    const int bit = (i / 4) * 16 + (i % 4) * 4;
    maske = 0xFu << static_cast<unsigned>(bit % 32);
    return saat[bit / 32];
}
int BitSay(std::uint32_t v) { int n = 0; for (; v != 0u; v &= v - 1u) ++n; return n; }
std::uint8_t Bayrak(const GuiDurum& d) {
    return static_cast<std::uint8_t>((d.formDonem >= 5u ? kampus::BAYRAK_UST_DONEM : 0u) | (d.formLabYetki ? kampus::BAYRAK_LAB_YETKI : 0u));
}
bool ProfiliKaydet(GuiDurum& d, std::uint32_t ogrNo) {
    kampus::yz::DestekciKaydi k;                   // sayaclar, deneyim ve son kabul gunleri korunur
    std::uint32_t eski = 0u;
    if (!d.sistem.Motor().destekciGetir(ogrNo, k, eski)) k = kampus::yz::DestekciKaydi{};
    k.ogrNo = ogrNo;
    k.yetkinlik = static_cast<std::uint16_t>(d.formYetkinlik & 0x3Fu);
    k.saat[0] = d.formSaat[0];
    k.saat[1] = d.formSaat[1];
    k.saat[2] = d.formSaat[2] & 0xFFFFu;
    k.sinavGun = static_cast<std::uint8_t>(d.formSinavGun & 0x1Fu);
    const std::uint32_t paket = kampus::asm_cekirdek::Paketle_ASM(0u, 1u, static_cast<std::uint8_t>(d.formBina), static_cast<std::uint8_t>(d.formDonem), Bayrak(d));
    d.sistem.ProfilEkleVeyaGuncelle(ogrNo, paket);
    return d.formProfilKayitli = d.sistem.Motor().destekciKaydet(k, paket);
}
std::wstring Kutucuk(bool acik, const wchar_t* ad) { return (acik ? L"☑ " : L"☐ ") + std::wstring(ad); }
} // namespace

void FormProfilYukle(GuiDurum& d) {
    kampus::yz::DestekciKaydi k;
    std::uint32_t paket = 0u;
    d.formProfilKayitli = FormNo(d) != 0u && d.sistem.Motor().destekciGetir(FormNo(d), k, paket);
    if (!d.formProfilKayitli) return;
    const kampus::PaketVerisi p = kampus::asm_cekirdek::Coz_ASM(paket);
    d.formBina = p.bina % 9u;
    d.formDonem = p.donem >= 1u && p.donem <= 8u ? p.donem : 4u;
    d.formYetkinlik = static_cast<std::uint16_t>(k.yetkinlik & 0x3Fu);
    d.formSaat[0] = k.saat[0];
    d.formSaat[1] = k.saat[1];
    d.formSaat[2] = k.saat[2] & 0xFFFFu;
    d.formSinavGun = static_cast<std::uint8_t>(k.sinavGun & 0x1Fu);
    d.formLabYetki = (p.bayrak & kampus::BAYRAK_LAB_YETKI) != 0u;
}

void EkranOgrenciFormCiz(D2dCizici& c, const TemaPaleti& tema, const GuiDurum& d, D2D1_RECT_F alan, HitListesi& hitler) {
    const float sol = alan.left + 18.0f, sag = alan.right - 18.0f, ust = alan.top + 14.0f;
    const bool kayit = d.kayitDonusu >= 0;
    c.Yazi(L"Hesabım: Öğrenci #" + Utf8ToWide(d.formOgrNo), R(sol, ust, sag - 360.0f, ust + 30.0f), c.baslik20, tema.yaziAna);
    c.Yazi(kayit ? L"Yeni kayıt: binanı, dönemini ve boş saatlerini işaretle, sonra kaydet. Yardım etmek istersen konu da seç."
                 : L"Boş saatlerin, sana yardım edecek kişiyi bulmakta da kullanılır. Yardım etmek istersen konu da seç.", R(sol, ust + 32.0f, sag, ust + 54.0f), c.govde13, tema.yaziIkincil);
    HesapSekmeleriCiz(c, tema, d, sag, ust, hitler);

    const float ky = ust + 66.0f, kAlt = ky + 440.0f, orta = sol + (sag - sol) * 0.46f;
    const D2D1_RECT_F a = R(sol, ky, orta - 6.0f, kAlt), b = R(orta + 6.0f, ky, sag, kAlt);
    c.Kutu(a, 12.0f, tema.yuzey1, tema.kenarlik, 1.0f);
    c.Kutu(b, 12.0f, tema.yuzey1, tema.kenarlik, 1.0f);
    const auto secenek = [&](D2D1_RECT_F r, const std::wstring& ad, D2D1_COLOR_F renk, bool secili, int id) { c.TintButon(r, ad, renk, secili, hitler.HoverMi(id), hitler, id); };

    // Sol: bina, donem, yetkinlik
    const float ax = a.left + 16.0f, aw = a.right - a.left - 32.0f;
    float y = a.top + 12.0f;
    c.Yazi(L"Genelde bulunduğun bina", R(ax, y, ax + aw, y + 22.0f), c.altBaslik15, tema.yaziAna);
    y += 28.0f;
    const float w3 = (aw - 12.0f) / 3.0f;
    for (int i = 0; i < 9; ++i) {
        const float x = ax + static_cast<float>(i % 3) * (w3 + 6.0f), yy = y + static_cast<float>(i / 3) * 38.0f;
        secenek(R(x, yy, x + w3, yy + 32.0f), BinaAdi(static_cast<std::uint32_t>(i)), tema.mavi, d.formBina == static_cast<std::uint32_t>(i), HIT_FORM_BINA + i);
    }
    y += 126.0f;
    c.Yazi(L"Dönemin", R(ax, y, ax + aw, y + 22.0f), c.altBaslik15, tema.yaziAna);
    y += 28.0f;
    const float w8 = (aw - 7.0f * 5.0f) / 8.0f;
    for (int i = 0; i < 8; ++i) {
        const float x = ax + static_cast<float>(i) * (w8 + 5.0f);
        secenek(R(x, y, x + w8, y + 32.0f), std::to_wstring(i + 1), tema.mor, d.formDonem == static_cast<std::uint32_t>(i + 1), HIT_FORM_DONEM + i);
    }
    y += 48.0f;
    c.Yazi(L"Yardım edebileceğin konular", R(ax, y, ax + aw, y + 22.0f), c.altBaslik15, tema.yaziAna);
    y += 28.0f;
    const float w2 = (aw - 6.0f) / 2.0f;
    for (int i = 0; i < 6; ++i) {
        const float x = ax + static_cast<float>(i % 2) * (w2 + 6.0f), yy = y + static_cast<float>(i / 2) * 38.0f;
        const bool acik = ((d.formYetkinlik >> i) & 1u) != 0u;
        secenek(R(x, yy, x + w2, yy + 32.0f), Kutucuk(acik, KategoriAdi(static_cast<std::uint32_t>(i))), tema.yesil, acik, HIT_FORM_YETKIN + i);
    }

    // Sag: bos saatler, sinav gunleri, laboratuvar yetkisi
    static const wchar_t* const GUN[5] = {L"Pzt", L"Sal", L"Çar", L"Per", L"Cum"};
    static const wchar_t* const SAAT[4] = {L"08–12", L"12–16", L"16–20", L"20–24"};
    const float bx = b.left + 16.0f, bw = b.right - b.left - 32.0f, gw = 44.0f, dw = (bw - gw - 15.0f) / 4.0f;
    y = b.top + 12.0f;
    c.Yazi(L"Boş saatlerin  •  " + std::to_wstring(BitSay(d.formSaat[0]) + BitSay(d.formSaat[1]) + BitSay(d.formSaat[2] & 0xFFFFu)) + L" saat", R(bx, y, bx + bw, y + 22.0f), c.altBaslik15, tema.yaziAna);
    y += 28.0f;
    for (int i = 0; i < 4; ++i) c.Yazi(SAAT[i], R(bx + gw + static_cast<float>(i) * (dw + 5.0f), y, bx + gw + static_cast<float>(i) * (dw + 5.0f) + dw, y + 16.0f), c.mono11, tema.yaziSoluk, DWRITE_TEXT_ALIGNMENT_CENTER);
    y += 20.0f;
    std::uint32_t saat[3] = {d.formSaat[0], d.formSaat[1], d.formSaat[2]};
    for (int i = 0; i < 20; ++i) {
        std::uint32_t m = 0u;
        const std::uint32_t dolu = Dilim(saat, i, m) & m;
        const float x = bx + gw + static_cast<float>(i % 4) * (dw + 5.0f), yy = y + static_cast<float>(i / 4) * 35.0f;
        if (i % 4 == 0) c.Yazi(GUN[i / 4], R(bx, yy, bx + gw, yy + 30.0f), c.govde12Kalin, tema.yaziIkincil);
        secenek(R(x, yy, x + dw, yy + 30.0f), dolu == 0u ? std::wstring(L"—") : (dolu == m ? std::wstring(L"Boş") : std::to_wstring(BitSay(dolu)) + L" saat"), tema.turkuaz, dolu != 0u, HIT_FORM_SAAT + i);
    }
    y += 187.0f;
    c.Yazi(L"Sınavın olan günler", R(bx, y, bx + bw, y + 22.0f), c.altBaslik15, tema.yaziAna);
    y += 28.0f;
    const float w5 = (bw - 24.0f) / 5.0f;
    for (int i = 0; i < 5; ++i) {
        const float x = bx + static_cast<float>(i) * (w5 + 6.0f);
        const bool acik = ((d.formSinavGun >> i) & 1u) != 0u;
        secenek(R(x, y, x + w5, y + 32.0f), Kutucuk(acik, GUN[i]), tema.amber, acik, HIT_FORM_SINAV + i);
    }
    y += 48.0f;
    secenek(R(bx, y, bx + bw, y + 32.0f), Kutucuk(d.formLabYetki, L"Laboratuvar ekipmanı kullanma yetkim var"), tema.turkuaz, d.formLabYetki, HIT_FORM_LAB);

    const float by = kAlt + 12.0f;
    if (kayit) secenek(R(sag - 424.0f, by, sag - 292.0f, by + 40.0f), L"Vazgeç", tema.kirmizi, false, HIT_FORM_VAZGEC);
    secenek(R(sag - 284.0f, by, sag, by + 40.0f), !kayit ? L"Profilimi Kaydet" : (d.kayitDonusu == EKRAN_YARDIM ? L"Kaydet ve Cümleme Dön" : L"Kaydet ve Giriş Yap"), tema.yesil, true, HIT_FORM_KAYDET);
    if (!d.formHataMesaji.empty()) c.Yazi(Utf8ToWide(d.formHataMesaji), R(sol, by, sag - 440.0f, by + 40.0f), c.govde12Kalin, tema.amber);
}

bool EkranOgrenciFormTikla(GuiDurum& d, int hitId, bool sagTik) {
    if (sagTik) return false;
    if (d.kayitDonusu < 0 && EkranHesapTikla(d, hitId, false)) return true;            // sekmeler ve cikis
    if (hitId == HIT_HESAP_BASE + 8 && d.kayitDonusu >= 0) {      // Islerim: kayit bitmeden acilmaz
        d.formHataMesaji = "İşlerini görmek için önce profilini kaydet.";
        return true;
    }
    if (hitId == HIT_FORM_VAZGEC && d.kayitDonusu >= 0) {
        d.aktifEkran = d.kayitDonusu;
        d.kayitDonusu = -1;
        d.odakliGirdiId = -1;
        return true;
    }
    if (!Duzenlenebilir(d)) return false;
    const auto sira = [hitId](int taban, int n, int& i) { i = hitId - taban; return i >= 0 && i < n; };
    int i = 0;
    if (sira(HIT_FORM_BINA, 9, i)) { d.formBina = static_cast<std::uint32_t>(i); return true; }
    if (sira(HIT_FORM_DONEM, 8, i)) { d.formDonem = static_cast<std::uint32_t>(i + 1); return true; }
    if (sira(HIT_FORM_YETKIN, 6, i)) { d.formYetkinlik = static_cast<std::uint16_t>(d.formYetkinlik ^ (1u << i)); return true; }
    if (sira(HIT_FORM_SINAV, 5, i)) { d.formSinavGun = static_cast<std::uint8_t>(d.formSinavGun ^ (1u << i)); return true; }
    if (hitId == HIT_FORM_LAB) { d.formLabYetki = !d.formLabYetki; return true; }
    if (sira(HIT_FORM_SAAT, 20, i)) {
        std::uint32_t m = 0u;
        std::uint32_t& s = Dilim(d.formSaat, i, m);
        if ((s & m) != 0u) s &= ~m; else s |= m;
        return true;
    }
    if (hitId != HIT_FORM_KAYDET) return false;
    const std::uint32_t no = FormNo(d);
    if (!ProfiliKaydet(d, no)) {
        d.formHataMesaji = d.sistem.Motor().hata();
        GunlukEkle(d, d.formHataMesaji);
        return true;
    }
    d.sonArananOgr = no;
    CanliOzetYenile(d);
    OlayEkle(d, "Öğrenci profili #" + std::to_string(no) + " kaydedildi.");
    d.formHataMesaji = "Profilin kaydedildi.";
    if (d.kayitDonusu >= 0) {                      // geldigi ekrana doner; yazdigi cumle duruyor
        const int donus = d.kayitDonusu;
        d.kayitDonusu = -1;
        d.formHataMesaji.clear();
        OturumAc(d, no);
        d.aktifEkran = donus;
    }
    return true;
}
} // namespace gui
