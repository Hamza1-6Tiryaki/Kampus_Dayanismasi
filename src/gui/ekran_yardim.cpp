#include "ekran_yardim.h"

#include <cstdlib>
#include <string>

#include "ekran_oneri.h"
#include "ekran_hesap.h"
#include "../asm_cekirdek/paket_asm.h"

namespace gui {
namespace {
enum : int {
    HIT_YARDIM_ANLA  = HIT_YARDIM_BASE + 10,
    HIT_YARDIM_AC    = HIT_YARDIM_BASE + 11,
    HIT_YARDIM_SIL   = HIT_YARDIM_BASE + 12,
    HIT_YARDIM_KAYDOL = HIT_YARDIM_BASE + 13,
    HIT_YARDIM_ORNEK = HIT_YARDIM_BASE + 20,   // +0..+3
    HIT_YARDIM_ALAN  = HIT_YARDIM_BASE + 30    // alan x 2: azalt, artir
};
const wchar_t* const ORNEK[4] = {
    L"Yarın sınavım var, kütüphanedeyim, veri yapıları notu lazım",
    L"Tekerlekli sandalyedeyim, mühendislikte derse çıkmama yardım edecek biri, hemen",
    L"Haftaya lab için breadboard ve multimetre arıyorum, yurttayım",
    L"Yemek kartımda para kalmadı, yemekhanenin önündeyim"
};
const wchar_t* const ACILIYET[4] = {L"Acelesi yok", L"Normal", L"Acil", L"Çok acil"};
constexpr int EMIN = 60;                       // bunun altinda kullanicidan denetlemesi istenir

D2D1_RECT_F R(float l, float t, float r, float b) { return D2D1::RectF(l, t, r, b); }

bool Profil(const GuiDurum& d, std::uint32_t& no, kampus::PaketVerisi& p) {
    no = d.oturumNo != 0u ? d.oturumNo : static_cast<std::uint32_t>(std::strtoul(d.yardimOgrStr.c_str(), nullptr, 10));
    kampus::yz::DestekciKaydi k;
    std::uint32_t paket = 0u;
    if (no == 0u || !d.sistem.Motor().destekciGetir(no, k, paket)) return false;
    p = kampus::asm_cekirdek::Coz_ASM(paket);
    return true;
}
bool KayitGerekli(const GuiDurum& d) {               // numara yazilmis ama profili yok
    std::uint32_t no = 0u;
    kampus::PaketVerisi p{};
    return !Profil(d, no, p) && no != 0u;
}
bool Hazir(const GuiDurum& d) {
    std::uint32_t no = 0u;
    kampus::PaketVerisi p{};
    return d.yardimVar && d.yardimAnlam.kategori < kampus::yz::KATEGORI_SAYISI && d.sistem.Motor().yzAcik() && Profil(d, no, p);
}
void Anla(GuiDurum& d) {
    d.odakliGirdiId = -1;
    d.yardimVar = d.sistem.MetinAnla(GenistenUtf8(d.yardimMetin), d.yardimAnlam);
    for (bool& x : d.yardimElle) x = false;
    d.yardimMesaj = d.yardimVar ? "" : (d.sistem.Motor().yzAcik() ? "Biraz daha uzun yaz: ne lazım, neredesin, ne zamana?" : "Yapay zeka kapalı: cümle anlaşılamıyor.");
}
} // namespace

void EkranYardimCiz(D2dCizici& c, const TemaPaleti& tema, const GuiDurum& d, D2D1_RECT_F alan, HitListesi& hitler) {
    const float sol = alan.left + 18.0f, sag = alan.right - 18.0f, ust = alan.top + 14.0f;
    const bool acik = d.sistem.Motor().yzAcik();
    c.Yazi(L"Ne lazım? Yaz, yapay zeka doğru kişiyi bulsun", R(sol, ust, sag, ust + 30.0f), c.baslik20, tema.yaziAna);
    c.Yazi(L"Cümleni anlar, kategoriyi, aciliyeti ve binayı çıkarır; sonra işi en uygun kişiye kendisi gönderir.",
           R(sol, ust + 32.0f, sag, ust + 54.0f), c.govde13, tema.yaziIkincil);
    float y = ust + 64.0f;
    if (!acik) {
        const D2D1_RECT_F k = R(sol, y, sag, y + 40.0f);
        c.Kutu(k, 8.0f, AlfaIle(tema.kirmizi, 0.14f), AlfaIle(tema.kirmizi, 0.70f), 1.2f);
        c.Yazi(L"Yapay zeka kapalı: cümle anlaşılamaz, destekçi seçilemez. Uyum Modeli ekranından açabilirsin.", R(k.left + 14.0f, k.top, k.right - 14.0f, k.bottom), c.govde12Kalin, tema.kirmizi);
        y += 50.0f;
    }

    // Metin kutusu ve ogrenci numarasi
    const D2D1_RECT_F giris = R(sol, y, sag, y + 176.0f);
    c.Kutu(giris, 12.0f, tema.yuzey1, tema.kenarlik, 1.0f);
    const bool odak = d.odakliGirdiId == HIT_INPUT_METIN;
    const D2D1_RECT_F kutu = R(giris.left + 14.0f, giris.top + 14.0f, giris.right - 214.0f, giris.top + 92.0f);
    c.Kutu(kutu, 8.0f, odak ? tema.yukseltilmis : tema.yuzey2, odak ? tema.mavi : tema.kenarlik, odak ? 1.6f : 1.0f);
    const bool bos = d.yardimMetin.empty() && !odak;
    c.Yazi(bos ? L"Örnek: Yarın sınavım var, kütüphanedeyim, veri yapıları notu lazım" : d.yardimMetin + (odak ? L"|" : L""),
           R(kutu.left + 12.0f, kutu.top + 8.0f, kutu.right - 12.0f, kutu.bottom - 6.0f), c.altBaslik15, bos ? tema.yaziSoluk : tema.yaziAna,
           DWRITE_TEXT_ALIGNMENT_LEADING, DWRITE_PARAGRAPH_ALIGNMENT_NEAR, true);
    hitler.Ekle(kutu, HIT_INPUT_METIN);
    if (d.oturumNo != 0u) {
        const int hesapId = HIT_YARDIM_BASE + 14;
        c.Yazi(L"Giriş yapan öğrenci", R(giris.right - 200.0f, giris.top + 8.0f, giris.right - 14.0f, giris.top + 26.0f), c.govde12Kalin, tema.yaziIkincil);
        c.TintButon(R(giris.right - 200.0f, giris.top + 28.0f, giris.right - 14.0f, giris.top + 58.0f), L"#" + std::to_wstring(d.oturumNo), tema.mavi, false, hitler.HoverMi(hesapId), hitler, hesapId);
    } else
    c.MetinKutusuCiz(R(giris.right - 200.0f, giris.top + 10.0f, giris.right - 14.0f, giris.top + 58.0f), L"Öğrenci numaran", Utf8ToWide(d.yardimOgrStr), L"Örn: 1001",
                     d.odakliGirdiId == HIT_INPUT_YARDIM_OGR, hitler.HoverMi(HIT_INPUT_YARDIM_OGR), hitler, HIT_INPUT_YARDIM_OGR);
    c.TintButon(R(giris.right - 200.0f, giris.top + 62.0f, giris.right - 82.0f, giris.top + 94.0f), L"Anla", tema.mor, acik, hitler.HoverMi(HIT_YARDIM_ANLA), hitler, HIT_YARDIM_ANLA);
    c.TintButon(R(giris.right - 76.0f, giris.top + 62.0f, giris.right - 14.0f, giris.top + 94.0f), L"Sil", tema.kirmizi, false, hitler.HoverMi(HIT_YARDIM_SIL), hitler, HIT_YARDIM_SIL);
    c.Yazi(L"Hazır örnekler:", R(giris.left + 14.0f, giris.top + 100.0f, giris.left + 130.0f, giris.top + 118.0f), c.mono11, tema.yaziSoluk);
    const float ow = (giris.right - giris.left - 28.0f - 3.0f * 8.0f) / 4.0f;
    static const wchar_t* const KISA[4] = {L"Ders notu", L"Engelsiz refakat", L"Lab malzemesi", L"Askıda yemek"};
    for (int i = 0; i < 4; ++i) {
        const float x = giris.left + 14.0f + static_cast<float>(i) * (ow + 8.0f);
        c.TintButon(R(x, giris.top + 124.0f, x + ow, giris.top + 156.0f), KISA[i], tema.turkuaz, false, hitler.HoverMi(HIT_YARDIM_ORNEK + i), hitler, HIT_YARDIM_ORNEK + i);
    }
    y = giris.bottom + 14.0f;

    if (!d.yardimVar) {
        if (!d.yardimMesaj.empty()) c.Yazi(Utf8ToWide(d.yardimMesaj), R(sol, y, sag, y + 30.0f), c.govde13, tema.amber);
        return;
    }

    // Yapay zekanin anladigi: uc alan, guven yuzdesi ve duzeltme oklari
    const auto& a = d.yardimAnlam;
    const D2D1_RECT_F an = R(sol, y, sag, y + 218.0f);
    c.Kutu(an, 12.0f, tema.yuzey1, AlfaIle(tema.mor, 0.55f), 1.3f);
    c.Yazi(L"Yapay zekanın anladığı", R(an.left + 16.0f, an.top + 10.0f, an.right - 16.0f, an.top + 34.0f), c.altBaslik15, tema.yaziAna);
    if (d.sunumModu)
        c.Yazi(L"Anlam Ağı " + std::to_wstring(kampus::yz::ANLAM_GIRIS) + L"-32-21  •  KDA-S: " + std::to_wstring(a.olcum.cevrim) + L" çevrim, " + std::to_wstring(a.olcum.karo) + L" karo",
               R(an.left + 230.0f, an.top + 10.0f, an.right - 16.0f, an.top + 34.0f), c.mono11, tema.mor, DWRITE_TEXT_ALIGNMENT_TRAILING);
    std::uint32_t no = 0u;
    kampus::PaketVerisi p{};
    const bool profil = Profil(d, no, p);
    const std::wstring deger[3] = {
        a.kategori < kampus::yz::KATEGORI_SAYISI ? std::wstring(KategoriAdi(static_cast<std::uint32_t>(a.kategori))) : std::wstring(L"Yardım isteği bulunamadı"),
        std::wstring(ACILIYET[a.aciliyet]) + L" (" + std::to_wstring(kampus::yz::AciliyetPuani(a.aciliyet)) + L"/15)",
        a.bina < 9 ? std::wstring(BinaAdi(static_cast<std::uint32_t>(a.bina))) : (profil ? std::wstring(L"Belirtilmemiş, profilinden: ") + BinaAdi(p.bina) : std::wstring(L"Belirtilmemiş"))
    };
    static const wchar_t* const AD[3] = {L"Ne lazım", L"Aciliyet", L"Bina"};
    for (int i = 0; i < 3; ++i) {
        const float ry = an.top + 42.0f + static_cast<float>(i) * 40.0f;
        const D2D1_RECT_F r = R(an.left + 16.0f, ry, an.right - 16.0f, ry + 34.0f);
        const bool elle = d.yardimElle[i], dusuk = !elle && a.guven[i] < EMIN;
        c.Kutu(r, 7.0f, tema.yuzey2, dusuk ? tema.amber : tema.kenarlik, dusuk ? 1.3f : 0.8f);
        c.Yazi(AD[i], R(r.left + 12.0f, r.top, r.left + 110.0f, r.bottom), c.govde12Kalin, tema.yaziIkincil);
        c.Yazi(deger[i], R(r.left + 112.0f, r.top, r.right - 300.0f, r.bottom), c.govde13, tema.yaziAna);
        c.Yazi(elle ? std::wstring(L"sen düzelttin") : (dusuk ? L"emin değil, denetle (%" : L"güven %") + std::to_wstring(a.guven[i]) + (dusuk ? L")" : L""),
               R(r.right - 296.0f, r.top, r.right - 84.0f, r.bottom), c.mono11, elle ? tema.mavi : (dusuk ? tema.amber : tema.yesil), DWRITE_TEXT_ALIGNMENT_TRAILING);
        const int id = HIT_YARDIM_ALAN + i * 2;
        c.TintButon(R(r.right - 74.0f, r.top + 4.0f, r.right - 42.0f, r.bottom - 4.0f), L"◀", tema.mavi, false, hitler.HoverMi(id), hitler, id);
        c.TintButon(R(r.right - 38.0f, r.top + 4.0f, r.right - 6.0f, r.bottom - 4.0f), L"▶", tema.mavi, false, hitler.HoverMi(id + 1), hitler, id + 1);
    }
    const float by = an.top + 170.0f;
    const D2D1_RECT_F ana = R(an.right - 316.0f, by, an.right - 16.0f, by + 36.0f);
    if (KayitGerekli(d)) c.TintButon(ana, L"Kaydol", tema.mavi, true, hitler.HoverMi(HIT_YARDIM_KAYDOL), hitler, HIT_YARDIM_KAYDOL);
    else c.TintButon(ana, L"Talebi Aç, Kişiyi Bul", tema.yesil, Hazir(d), hitler.HoverMi(HIT_YARDIM_AC), hitler, HIT_YARDIM_AC);
    std::wstring not_ = L"Yanlış anladıysa oklarla düzelt. Kararı Anlam Ağı ve kelime kuralları birlikte verir.";
    if (!d.yardimMesaj.empty()) not_ = Utf8ToWide(d.yardimMesaj);
    else if (!profil) not_ = no == 0u ? L"Öğrenci numaranı yaz." : L"Bu numara kayıtlı değil. Kaydol'a bas; kaydedince cümlene geri dönersin.";
    else if (a.kategori >= kampus::yz::KATEGORI_SAYISI) not_ = L"Bunu yardım isteği olarak anlayamadım. Daha açık yaz veya ne lazım olduğunu oklarla seç.";
    c.Yazi(not_, R(an.left + 16.0f, by, an.right - 330.0f, by + 36.0f), c.govde13, tema.yaziIkincil, DWRITE_TEXT_ALIGNMENT_LEADING, DWRITE_PARAGRAPH_ALIGNMENT_CENTER, true);
}

bool EkranYardimTikla(GuiDurum& d, int hitId, bool sagTik) {
    if (sagTik) return false;
    if (hitId == HIT_YARDIM_BASE + 14 && d.oturumNo != 0u) { d.aktifEkran = EKRAN_HESAP; return true; }
    if (hitId == HIT_INPUT_METIN || (hitId == HIT_INPUT_YARDIM_OGR && d.oturumNo == 0u)) { d.odakliGirdiId = hitId; return true; }
    if (hitId == HIT_YARDIM_ANLA) { Anla(d); return true; }
    if (hitId == HIT_YARDIM_SIL) { d.yardimMetin.clear(); d.yardimVar = false; d.yardimMesaj.clear(); d.odakliGirdiId = HIT_INPUT_METIN; return true; }
    if (hitId >= HIT_YARDIM_ORNEK && hitId < HIT_YARDIM_ORNEK + 4) { d.yardimMetin = ORNEK[hitId - HIT_YARDIM_ORNEK]; Anla(d); return true; }
    if (hitId >= HIT_YARDIM_ALAN && hitId < HIT_YARDIM_ALAN + 6 && d.yardimVar) {
        const int alan = (hitId - HIT_YARDIM_ALAN) / 2, yon = (hitId - HIT_YARDIM_ALAN) % 2 ? 1 : -1;
        int* v[3] = {&d.yardimAnlam.kategori, &d.yardimAnlam.aciliyet, &d.yardimAnlam.bina};
        const int n[3] = {kampus::yz::KATEGORI_SAYISI, kampus::yz::ANLAM_ACILIYET, kampus::yz::ANLAM_BINA};
        *v[alan] = *v[alan] >= n[alan] ? (yon > 0 ? 0 : n[alan] - 1) : (*v[alan] + yon + n[alan]) % n[alan];
        d.yardimElle[alan] = true;
        return true;
    }
    if (hitId == HIT_YARDIM_KAYDOL) {
        if (!KayitGerekli(d)) return false;
        KaydolBaslat(d, d.yardimOgrStr, EKRAN_YARDIM);
        if (d.yardimVar && d.yardimAnlam.bina < 9) d.formBina = static_cast<std::uint32_t>(d.yardimAnlam.bina);
        return true;
    }
    if (hitId == HIT_YARDIM_AC) {
        std::uint32_t no = 0u;
        kampus::PaketVerisi profil{};
        if (!Hazir(d) || !Profil(d, no, profil)) return false;
        if (d.oturumNo == 0u) OturumAc(d, no);       // talebi acan kisi, cevabi kendi hesabinda izler
        const auto& a = d.yardimAnlam;
        kampus::PaketVerisi p{};
        p.kategori = static_cast<std::uint8_t>(a.kategori);
        p.aciliyet = static_cast<std::uint8_t>(kampus::yz::AciliyetPuani(a.aciliyet));
        p.bina = static_cast<std::uint8_t>(a.bina < 9 ? a.bina : profil.bina % 9);
        p.donem = profil.donem;
        p.bayrak = static_cast<std::uint8_t>(profil.bayrak & (kampus::BAYRAK_UST_DONEM | kampus::BAYRAK_LAB_YETKI));
        const std::uint32_t talep = d.sistem.Motor().talepAc(no, p);
        if (talep == 0u) { d.yardimMesaj = d.sistem.Motor().hata(); return true; }
        OlayEkle(d, "Yeni talep #" + std::to_string(talep) + " cümleden açıldı (Ögr #" + std::to_string(no) + ").");
        d.yardimMetin.clear();
        d.yardimVar = false;
        d.yardimMesaj.clear();
        OneriEkraniAc(d, talep);                     // puanlama KDA-S'de yapilir; ayrinti sunum modunda gorulur
        d.aktifEkran = EKRAN_HESAP;
        d.hesapMesaji = "Talep #" + std::to_string(talep) + " açıldı. " + (d.seciliTalep.teklifNo != 0u ? "Yapay zeka işi #" + std::to_string(d.seciliTalep.teklifNo) + " numaraya gönderdi." : d.oneriDurumMesaji);
        return true;
    }
    return false;
}
} // namespace gui
