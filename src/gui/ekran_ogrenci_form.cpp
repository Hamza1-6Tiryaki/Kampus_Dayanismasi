#include "ekran_ogrenci_form.h"

#include <algorithm>
#include <cstdlib>
#include <sstream>
#include <string>

#include "../asm_cekirdek/boole_asm.h"
#include "../asm_cekirdek/oncelik_asm.h"
#include "../asm_cekirdek/paket_asm.h"
#include "../ortak/turler.h"

namespace gui {

namespace {

enum EkranFormHit : int {
    HIT_FORM_KAT_BASE     = HIT_OGR_FORM_BASE + 10, // +0..+5 -> kategori 0..5
    HIT_FORM_BINA_BASE    = HIT_OGR_FORM_BASE + 20, // +0..+8 -> bina B0..B8
    HIT_FORM_ACIL_AZALT   = HIT_OGR_FORM_BASE + 40,
    HIT_FORM_ACIL_ARTIR   = HIT_OGR_FORM_BASE + 41,
    HIT_FORM_DONEM_AZALT  = HIT_OGR_FORM_BASE + 42,
    HIT_FORM_DONEM_ARTIR  = HIT_OGR_FORM_BASE + 43,
    HIT_FORM_BAYRAK_BASE  = HIT_OGR_FORM_BASE + 50, // +0..+6 -> bit 0..6
    HIT_FORM_PROFIL_KAYIT = HIT_OGR_FORM_BASE + 70,
    HIT_FORM_TALEP_YAYIN  = HIT_OGR_FORM_BASE + 71
};

std::uint32_t GuvenliSayiCevir(const std::string& s, std::uint32_t varsayilan,
                               std::uint32_t alt, std::uint32_t ust) {
    if (s.empty()) {
        return varsayilan;
    }
    char* bitis = nullptr;
    const unsigned long val = std::strtoul(s.c_str(), &bitis, 10);
    if (bitis == s.c_str()) {
        return varsayilan;
    }
    if (val < alt) return alt;
    if (val > ust) return ust;
    return static_cast<std::uint32_t>(val);
}

bool TamSayiOku(const std::string& s, std::uint32_t& cikti) {
    if (s.empty()) {
        return false;
    }
    char* bitis = nullptr;
    const unsigned long val = std::strtoul(s.c_str(), &bitis, 10);
    if (bitis == s.c_str() || *bitis != '\0') {
        return false;
    }
    cikti = static_cast<std::uint32_t>(val);
    return true;
}

D2D1_COLOR_F KategoriRengi(std::uint32_t kat, const TemaPaleti& tema) {
    switch (kat) {
        case 0u: return tema.mavi;
        case 1u: return tema.turkuaz;
        case 2u: return tema.mor;
        case 3u: return tema.amber;
        case 4u: return tema.kirmizi;
        case 5u: return tema.yesil;
        default: return tema.mavi;
    }
}

void MiniSayacCiz(D2dCizici& c, const TemaPaleti& tema,
                  float x, float y, float w,
                  const std::wstring& baslik, int deger, const std::wstring& ek,
                  int azaltId, int artirId, HitListesi& hitler) {
    c.Yazi(baslik, D2D1::RectF(x, y, x + w - 150.0f, y + 32.0f),
           c.govde13, tema.yaziAna);

    const D2D1_RECT_F bMinus = D2D1::RectF(x + w - 146.0f, y + 2.0f, x + w - 114.0f, y + 30.0f);
    const D2D1_RECT_F vKutu  = D2D1::RectF(x + w - 110.0f, y + 2.0f, x + w - 36.0f,  y + 30.0f);
    const D2D1_RECT_F bPlus  = D2D1::RectF(x + w - 32.0f,  y + 2.0f, x + w,          y + 30.0f);

    c.TintButon(bMinus, L"-", tema.mavi, false, hitler.HoverMi(azaltId), hitler, azaltId, true);
    c.Kutu(vKutu, 6.0f, tema.yuzey2, tema.kenarlik, 1.0f);
    c.Yazi(std::to_wstring(deger) + ek, vKutu, c.mono12, tema.yaziAna,
           DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
    c.TintButon(bPlus, L"+", tema.mavi, false, hitler.HoverMi(artirId), hitler, artirId, true);
}

} // namespace

void EkranOgrenciFormCiz(D2dCizici& c,
                         const TemaPaleti& tema,
                         const GuiDurum& d,
                         D2D1_RECT_F alan,
                         HitListesi& hitler) {
    const float pad = 20.0f;
    const float x0 = alan.left + pad;
    const float y0 = alan.top + pad;
    const float w0 = (alan.right - alan.left) - 2.0f * pad;
    const float h0 = (alan.bottom - alan.top) - 2.0f * pad;

    c.Yazi(L"Profilim & 10 Saniyede Yeni Dayanışma Talebi",
           D2D1::RectF(x0, y0, x0 + w0, y0 + 28.0f), c.baslik20, tema.yaziAna);
    c.Yazi(L"Bilgilerini gir, kategori ve binayı seç, tek tıkla profilini kaydet veya talebini yayınla.",
           D2D1::RectF(x0, y0 + 28.0f, x0 + w0, y0 + 48.0f), c.govde13, tema.yaziIkincil);

    const float icY = y0 + 58.0f;
    const float icH = (y0 + h0) - icY;
    const float colGap = 18.0f;
    const float solW = (w0 - colGap) * 0.50f;
    const float sagX = x0 + solW + colGap;
    const float sagW = w0 - solW - colGap;

    // SOL SUTUN: Kimlik, Kategori (2x3) ve Kampus Binasi (3x3)
    const D2D1_RECT_F solKart = D2D1::RectF(x0, icY, x0 + solW, icY + icH);
    c.Kutu(solKart, 12.0f, tema.yuzey1, tema.kenarlik, 1.0f);

    const float lx = x0 + 18.0f;
    const float lw = solW - 36.0f;
    float ly = icY + 16.0f;

    c.Yazi(L"1. Kimlik Bilgileri", D2D1::RectF(lx, ly, lx + lw, ly + 22.0f),
           c.altBaslik15, tema.yaziAna);
    ly += 30.0f;

    const float inputW = (lw - 14.0f) * 0.60f;
    c.MetinKutusuCiz(D2D1::RectF(lx, ly, lx + inputW, ly + 56.0f),
                     L"Öğrenci Numarası",
                     Utf8ToWide(d.formOgrNo),
                     L"Örn: 2026101",
                     d.odakliGirdiId == HIT_INPUT_FORM_OGR,
                     hitler.HoverMi(HIT_INPUT_FORM_OGR),
                     hitler, HIT_INPUT_FORM_OGR);

    c.MetinKutusuCiz(D2D1::RectF(lx + inputW + 14.0f, ly, lx + lw, ly + 56.0f),
                     L"Bekleme Günü (0–30)",
                     Utf8ToWide(d.formBeklemeStr),
                     L"0",
                     d.odakliGirdiId == HIT_INPUT_FORM_BEK,
                     hitler.HoverMi(HIT_INPUT_FORM_BEK),
                     hitler, HIT_INPUT_FORM_BEK);
    ly += 74.0f;

    // 2. Kategori Secimi (2x3 izgara)
    c.Yazi(L"2. Dayanışma Kategorisi", D2D1::RectF(lx, ly, lx + lw, ly + 22.0f),
           c.altBaslik15, tema.yaziAna);
    ly += 30.0f;

    static const wchar_t* const KAT_ACIKLAMA[6] = {
        L"Ders Kitabı",
        L"Lab Malzemesi",
        L"Ders Notu",
        L"Akran Mentorluk",
        L"Askıda Yemek",
        L"Engelsiz Refakat"
    };

    const float kGap = 10.0f;
    const float kW = (lw - kGap) * 0.5f;
    const float kH = 44.0f;
    for (int i = 0; i < 6; ++i) {
        const int col = i % 2;
        const int row = i / 2;
        const float kx = lx + static_cast<float>(col) * (kW + kGap);
        const float ky = ly + static_cast<float>(row) * (kH + kGap);
        const bool secili = (d.formKat == static_cast<std::uint32_t>(i));
        const int kid = HIT_FORM_KAT_BASE + i;
        const D2D1_COLOR_F kr = KategoriRengi(static_cast<std::uint32_t>(i), tema);
        c.TintButon(D2D1::RectF(kx, ky, kx + kW, ky + kH),
                    KAT_ACIKLAMA[i], kr, secili, hitler.HoverMi(kid), hitler, kid, false);
    }
    ly += 3.0f * (kH + kGap) + 14.0f;

    // 3. Kampus Binasi Secimi (3x3 izgara, B0..B8)
    c.Yazi(L"3. Buluşma / Kampüs Binası", D2D1::RectF(lx, ly, lx + lw, ly + 22.0f),
           c.altBaslik15, tema.yaziAna);
    ly += 30.0f;

    const float bGap = 8.0f;
    const float bW = (lw - 2.0f * bGap) / 3.0f;
    const float bH = (std::min)(42.0f, (icY + icH - ly - 18.0f - 2.0f * bGap) / 3.0f);
    for (int i = 0; i < 9; ++i) {
        const int col = i % 3;
        const int row = i / 3;
        const float bx = lx + static_cast<float>(col) * (bW + bGap);
        const float by = ly + static_cast<float>(row) * (bH + bGap);
        const bool secili = (d.formBina == static_cast<std::uint32_t>(i));
        const int bid = HIT_FORM_BINA_BASE + i;
        const std::wstring etiket = BinaAdi(static_cast<std::uint32_t>(i));
        c.TintButon(D2D1::RectF(bx, by, bx + bW, by + bH),
                    etiket, tema.mavi, secili, hitler.HoverMi(bid), hitler, bid, false);
    }

    // SAG SUTUN: Aciliyet, Donem, 7 Onay Kutusu, Canli Onizleme & 2 Buyuk Eylem Dugmesi
    const D2D1_RECT_F sagKart = D2D1::RectF(sagX, icY, sagX + sagW, icY + icH);
    c.Kutu(sagKart, 12.0f, tema.yuzey1, tema.kenarlik, 1.0f);

    const float rx = sagX + 18.0f;
    const float rw = sagW - 36.0f;
    float ry = icY + 16.0f;

    c.Yazi(L"4. Aciliyet ve Dönem", D2D1::RectF(rx, ry, rx + rw, ry + 22.0f),
           c.altBaslik15, tema.yaziAna);
    ry += 30.0f;

    MiniSayacCiz(c, tema, rx, ry, rw, L"Aciliyet Düzeyi (1–15)",
                 static_cast<int>(d.formAcil), L"/15",
                 HIT_FORM_ACIL_AZALT, HIT_FORM_ACIL_ARTIR, hitler);
    ry += 36.0f;

    // Aciliyet gorsel seviye cubugu
    const D2D1_RECT_F aBar = D2D1::RectF(rx, ry, rx + rw, ry + 8.0f);
    c.Kutu(aBar, 4.0f, tema.yuzey2, tema.kenarlik, 0.7f);
    const float oran = static_cast<float>((std::min)(15u, d.formAcil)) / 15.0f;
    const D2D1_COLOR_F acilRenk = (d.formAcil >= 12u) ? tema.kirmizi
                                  : ((d.formAcil >= 8u) ? tema.amber : tema.yesil);
    c.Kutu(D2D1::RectF(aBar.left, aBar.top, aBar.left + (aBar.right - aBar.left) * oran, aBar.bottom),
           4.0f, acilRenk, AlfaIle(acilRenk, 0.0f), 0.0f);
    ry += 18.0f;

    MiniSayacCiz(c, tema, rx, ry, rw, L"Sınıf / Dönem (1–8)",
                 static_cast<int>(d.formDonem), L". dönem",
                 HIT_FORM_DONEM_AZALT, HIT_FORM_DONEM_ARTIR, hitler);
    ry += 44.0f;

    // 5. Uygunluk ve Tercih Onay Kutulari (7 bit: 0..6)
    c.Yazi(L"5. Uygunluk ve Tercihler", D2D1::RectF(rx, ry, rx + rw, ry + 22.0f),
           c.altBaslik15, tema.yaziAna);
    ry += 28.0f;

    static const wchar_t* const TERCIH_ADLARI[7] = {
        L"Aynı Fakülte / Bölge",
        L"Ders Yetkinliğim Var",
        L"Ortak Boş Saatim Var",
        L"Bugün Kendi Sınavım Var",
        L"Üst Dönem Mentor",
        L"Lab Ekipman Yetkisi",
        L"Engelsiz Refakat Gerekli (+30 Öncelik)"
    };

    const float tGap = 7.0f;
    const float tW = (rw - tGap) * 0.5f;
    const float tH = 30.0f;
    for (int i = 0; i < 7; ++i) {
        const bool tamSatir = (i == 6);
        const float tx = tamSatir ? rx : (rx + static_cast<float>(i % 2) * (tW + tGap));
        const float ty = ry + static_cast<float>(i / 2) * (tH + 6.0f);
        const float tw = tamSatir ? rw : tW;
        const bool secili = ((d.formBayrak >> static_cast<unsigned>(i)) & 1u) != 0u;
        const int tid = HIT_FORM_BAYRAK_BASE + i;
        const D2D1_COLOR_F renk = (i == 6) ? tema.yesil : ((i == 3) ? tema.amber : tema.turkuaz);
        const std::wstring etiket = (secili ? L"☑ " : L"☐ ") + std::wstring(TERCIH_ADLARI[i]);
        c.TintButon(D2D1::RectF(tx, ty, tx + tw, ty + tH),
                    etiket, renk, secili, hitler.HoverMi(tid), hitler, tid, false);
    }

    // Canli Onizleme Karti
    const std::uint32_t beklemeGun = GuvenliSayiCevir(d.formBeklemeStr, 1u, 0u, 30u);
    const bool refakat = (d.formBayrak & kampus::BAYRAK_REFAKAT) != 0u;
    const std::int32_t oncelikPuan = kampus::asm_cekirdek::OncelikPuani_ASM(
        static_cast<std::int32_t>(d.formAcil),
        static_cast<std::int32_t>(beklemeGun),
        refakat,
        static_cast<std::int32_t>(d.formBina),
        0);
    const bool eslesmeUygun = kampus::asm_cekirdek::EslesmeUygunMu_ASM(
        static_cast<std::uint8_t>(d.formBayrak & 0xFFu));

    // Hata mesaji varsa (motor.hata()) gorunur kirmizi uyari kutusu
    const float onizY = icY + icH - 148.0f;
    if (!d.formHataMesaji.empty()) {
        const D2D1_RECT_F hataKutu = D2D1::RectF(rx, onizY - 40.0f, rx + rw, onizY - 8.0f);
        c.Kutu(hataKutu, 7.0f, AlfaIle(tema.kirmizi, 0.16f), AlfaIle(tema.kirmizi, 0.75f), 1.1f);
        c.Yazi(L"Hata: " + Utf8ToWide(d.formHataMesaji),
               D2D1::RectF(hataKutu.left + 10.0f, hataKutu.top, hataKutu.right - 10.0f, hataKutu.bottom),
               c.govde12Kalin, tema.kirmizi);
    }

    const D2D1_RECT_F onizKutu = D2D1::RectF(rx, onizY, rx + rw, onizY + 74.0f);
    c.Kutu(onizKutu, 9.0f, AlfaIle(tema.mavi, 0.10f), AlfaIle(tema.mavi, 0.45f), 1.1f);

    std::wostringstream oz1;
    oz1 << KategoriAdi(d.formKat) << L"  •  " << BinaAdi(d.formBina)
        << L"  •  Bekleme: " << beklemeGun << L" gün";
    c.Yazi(oz1.str(),
           D2D1::RectF(onizKutu.left + 12.0f, onizKutu.top + 8.0f, onizKutu.right - 12.0f, onizKutu.top + 30.0f),
           c.govde12Kalin, tema.yaziAna);

    std::wostringstream oz2;
    oz2 << L"Tahmini Öncelik: " << oncelikPuan << L" puan"
        << (refakat ? L" (+30 refakat)" : L"")
        << L"  •  Eşleşme: " << (eslesmeUygun ? L"Uygun" : L"Koşul eksik");
    c.Yazi(oz2.str(),
           D2D1::RectF(onizKutu.left + 12.0f, onizKutu.top + 34.0f, onizKutu.right - 12.0f, onizKutu.bottom - 10.0f),
           c.mono12, eslesmeUygun ? tema.yesil : tema.amber);

    // 2 Buyuk Eylem Dugmesi
    const float btnY = icY + icH - 60.0f;
    const float btnW = (rw - 12.0f) * 0.5f;
    c.TintButon(D2D1::RectF(rx, btnY, rx + btnW, btnY + 42.0f),
                L"Öğrenci Profilini Kaydet", tema.turkuaz, false,
                hitler.HoverMi(HIT_FORM_PROFIL_KAYIT), hitler, HIT_FORM_PROFIL_KAYIT, false);
    c.TintButon(D2D1::RectF(rx + btnW + 12.0f, btnY, rx + rw, btnY + 42.0f),
                L"Dayanışma Talebi Yayınla", tema.yesil, true,
                hitler.HoverMi(HIT_FORM_TALEP_YAYIN), hitler, HIT_FORM_TALEP_YAYIN, false);
}

bool EkranOgrenciFormTikla(GuiDurum& d, int hitId, bool /*sagTik*/) {
    if (hitId == HIT_INPUT_FORM_OGR || hitId == HIT_INPUT_FORM_BEK) {
        d.odakliGirdiId = hitId;
        return true;
    }

    if (hitId >= HIT_FORM_KAT_BASE && hitId < HIT_FORM_KAT_BASE + 6) {
        d.formKat = static_cast<std::uint32_t>(hitId - HIT_FORM_KAT_BASE);
        if (d.formKat == 5u) {
            d.formBayrak |= kampus::BAYRAK_REFAKAT; // Engelsiz Refakat -> Bit 6 otomatik acik
        }
        return true;
    }

    if (hitId >= HIT_FORM_BINA_BASE && hitId < HIT_FORM_BINA_BASE + 9) {
        d.formBina = static_cast<std::uint32_t>(hitId - HIT_FORM_BINA_BASE);
        return true;
    }

    if (hitId >= HIT_FORM_BAYRAK_BASE && hitId < HIT_FORM_BAYRAK_BASE + 7) {
        const unsigned bit = static_cast<unsigned>(hitId - HIT_FORM_BAYRAK_BASE);
        d.formBayrak ^= (1u << bit);
        return true;
    }

    switch (hitId) {
        case HIT_FORM_ACIL_AZALT:
            if (d.formAcil > 1u) --d.formAcil;
            return true;
        case HIT_FORM_ACIL_ARTIR:
            if (d.formAcil < 15u) ++d.formAcil;
            return true;
        case HIT_FORM_DONEM_AZALT:
            if (d.formDonem > 1u) --d.formDonem;
            return true;
        case HIT_FORM_DONEM_ARTIR:
            if (d.formDonem < 8u) ++d.formDonem;
            return true;

        case HIT_FORM_PROFIL_KAYIT: {
            std::uint32_t ogrNo = 0u;
            if (!TamSayiOku(d.formOgrNo, ogrNo) || ogrNo == 0u) {
                d.formHataMesaji = "Geçerli bir öğrenci numarası girin.";
                GunlukEkle(d, d.formHataMesaji);
                return true;
            }
            const std::uint32_t paket32 = kampus::asm_cekirdek::Paketle_ASM(
                static_cast<std::uint8_t>(d.formKat & 0x0Fu),
                static_cast<std::uint8_t>(d.formAcil & 0x0Fu),
                static_cast<std::uint8_t>(d.formBina & 0xFFu),
                static_cast<std::uint8_t>(d.formDonem & 0xFFu),
                static_cast<std::uint8_t>(d.formBayrak & 0xFFu));
            d.sistem.ProfilEkleVeyaGuncelle(ogrNo, paket32);

            kampus::yz::DestekciKaydi dk{};
            std::uint32_t eskiPkt = 0u;
            if (!d.sistem.Motor().destekciGetir(ogrNo, dk, eskiPkt)) {
                dk.ogrNo = ogrNo;
                dk.saat[0] = 0x0F0F0F0Fu;
                dk.saat[1] = 0x0F0F0F0Fu;
                dk.saat[2] = 0x00FFu;
            }
            if ((d.formBayrak & kampus::BAYRAK_B) != 0u && d.formKat < 6u) {
                dk.yetkinlik = static_cast<std::uint16_t>(dk.yetkinlik | (1u << d.formKat));
            }
            if ((d.formBayrak & kampus::BAYRAK_D) != 0u) {
                const unsigned gunBit = static_cast<unsigned>(d.sistem.Motor().bugun() % 7u);
                dk.sinavGun = static_cast<std::uint8_t>(dk.sinavGun | (1u << gunBit));
            }
            d.sistem.Motor().destekciKaydet(dk, paket32);

            d.formHataMesaji.clear();
            d.sonArananOgr = ogrNo;
            CanliOzetYenile(d);
            GunlukEkle(d, "Öğrenci profili #" + std::to_string(ogrNo) + " kaydedildi.");
            return true;
        }

        case HIT_FORM_TALEP_YAYIN: {
            std::uint32_t ogrNo = 0u;
            if (!TamSayiOku(d.formOgrNo, ogrNo)) {
                ogrNo = 0u;
            }
            kampus::PaketVerisi pv{};
            pv.kategori = static_cast<std::uint8_t>(d.formKat & 0x0Fu);
            pv.aciliyet = static_cast<std::uint8_t>(d.formAcil & 0x0Fu);
            pv.bina     = static_cast<std::uint8_t>(d.formBina & 0xFFu);
            pv.donem    = static_cast<std::uint8_t>(d.formDonem & 0xFFu);
            pv.bayrak   = static_cast<std::uint8_t>(d.formBayrak & 0xFFu);

            const std::uint32_t yeniId = d.sistem.Motor().talepAc(ogrNo, pv, 0u);
            if (yeniId != 0u) {
                d.formHataMesaji.clear();
                CanliOzetYenile(d);
                d.aktifEkran = EKRAN_TALEPLER;
                GunlukEkle(d, "Yeni talep #" + std::to_string(yeniId) +
                              " açıldı (Ögr #" + std::to_string(ogrNo) + ").");
            } else {
                const std::string& h = d.sistem.Motor().hata();
                d.formHataMesaji = h.empty() ? "Talep açılamadı." : h;
                GunlukEkle(d, "Talep açılamadı: " + d.formHataMesaji);
            }
            return true;
        }

        default:
            return false;
    }
}

} // namespace gui
