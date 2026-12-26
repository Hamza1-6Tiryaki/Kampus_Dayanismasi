#include "ekran_ogrenci_form.h"
#include "ekran_hesap.h"

#include <algorithm>
#include <cstdlib>
#include <sstream>
#include <string>

#include "../asm_cekirdek/oncelik_asm.h"
#include "../asm_cekirdek/paket_asm.h"
#include "../ortak/turler.h"

namespace gui {

namespace {

enum EkranFormHit : int {
    HIT_FORM_KAT_BASE     = HIT_OGR_FORM_BASE + 10,  // +0..+5  -> talep kategorisi 0..5
    HIT_FORM_BINA_BASE    = HIT_OGR_FORM_BASE + 20,  // +0..+8  -> bina B0..B8
    HIT_FORM_ACIL_AZALT   = HIT_OGR_FORM_BASE + 40,
    HIT_FORM_ACIL_ARTIR   = HIT_OGR_FORM_BASE + 41,
    HIT_FORM_DONEM_AZALT  = HIT_OGR_FORM_BASE + 42,
    HIT_FORM_DONEM_ARTIR  = HIT_OGR_FORM_BASE + 43,
    HIT_FORM_YETKIN_BASE  = HIT_OGR_FORM_BASE + 50,  // +0..+5  -> profil yetkinlik 0..5
    HIT_FORM_SAAT_BASE    = HIT_OGR_FORM_BASE + 60,  // +0..+19 -> gun*4 + dilim (5x4)
    HIT_FORM_SINAV_BASE   = HIT_OGR_FORM_BASE + 80,  // +0..+4  -> Pzt..Cum (bit 0..4)
    HIT_FORM_LAB_YETKI    = HIT_OGR_FORM_BASE + 90,
    HIT_FORM_REFAKAT      = HIT_OGR_FORM_BASE + 91,
    HIT_FORM_PROFIL_KAYIT = HIT_OGR_FORM_BASE + 100,
    HIT_FORM_TALEP_YAYIN  = HIT_OGR_FORM_BASE + 101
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

void DilimMaskesi(int gun, int dilim, int& sozcukIdx, std::uint32_t& maske) {
    // Gun g (0..4), saat s (0..15, s=0 08:00) -> bit g*16 + s; her dilim 4 saatlik 4 bit.
    const int bit = gun * 16 + dilim * 4;
    sozcukIdx = bit / 32;
    maske = 0xFu << static_cast<unsigned>(bit % 32);
}

int BosSaatSayisi(const std::uint32_t saat[3]) {
    int toplam = 0;
    for (int w = 0; w < 3; ++w) {
        std::uint32_t v = (w == 2) ? (saat[w] & 0xFFFFu) : saat[w];
        while (v != 0u) {
            toplam += static_cast<int>(v & 1u);
            v >>= 1u;
        }
    }
    return toplam;
}

int YetkinlikSayisi(std::uint16_t yetkinlik) {
    int toplam = 0;
    for (int k = 0; k < kampus::yz::KATEGORI_SAYISI; ++k) {
        if ((yetkinlik & (1u << static_cast<unsigned>(k))) != 0u) {
            ++toplam;
        }
    }
    return toplam;
}

std::uint8_t FormBayrakUret(const GuiDurum& d, bool talepIcin) {
    std::uint8_t bayrak = 0u;
    if (d.formDonem >= 5u) {
        bayrak = static_cast<std::uint8_t>(bayrak | kampus::BAYRAK_UST_DONEM);
    }
    if (d.formLabYetki) {
        bayrak = static_cast<std::uint8_t>(bayrak | kampus::BAYRAK_LAB_YETKI);
    }
    if (d.formRefakat || (talepIcin && d.formKat == 5u)) {
        bayrak = static_cast<std::uint8_t>(bayrak | kampus::BAYRAK_REFAKAT);
    }
    return bayrak;
}

bool ProfiliKaydetIc(GuiDurum& d, std::uint32_t ogrNo) {
    // Mevcut sayaclari (oneri, kabul, tamam, deneyim, kabulGun, aktifGorev) oku ve koru
    kampus::yz::DestekciKaydi dk{};
    std::uint32_t eskiPkt = 0u;
    if (!d.sistem.Motor().destekciGetir(ogrNo, dk, eskiPkt)) {
        dk = kampus::yz::DestekciKaydi{};
    }
    dk.ogrNo = ogrNo;
    dk.yetkinlik = static_cast<std::uint16_t>(d.formYetkinlik & 0x3Fu);
    dk.saat[0] = d.formSaat[0];
    dk.saat[1] = d.formSaat[1];
    dk.saat[2] = d.formSaat[2] & 0xFFFFu;
    dk.sinavGun = static_cast<std::uint8_t>(d.formSinavGun & 0x1Fu);

    const std::uint8_t bayrak = FormBayrakUret(d, false);
    d.formBayrak = bayrak;
    const std::uint32_t paket32 = kampus::asm_cekirdek::Paketle_ASM(
        static_cast<std::uint8_t>(d.formKat & 0x0Fu),
        static_cast<std::uint8_t>(d.formAcil & 0x0Fu),
        static_cast<std::uint8_t>(d.formBina & 0xFFu),
        static_cast<std::uint8_t>(d.formDonem & 0xFFu),
        bayrak);

    // Once Hash + L1 kaydini guncelle, sonra eksiksiz DestekciKaydi ile motoru guncelle
    d.sistem.ProfilEkleVeyaGuncelle(ogrNo, paket32);
    const bool ok = d.sistem.Motor().destekciKaydet(dk, paket32);
    d.formProfilKayitli = ok;
    return ok;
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
    c.Yazi(baslik, D2D1::RectF(x, y, x + w - 144.0f, y + 28.0f),
           c.govde13, tema.yaziAna);

    const D2D1_RECT_F bMinus = D2D1::RectF(x + w - 140.0f, y + 1.0f, x + w - 110.0f, y + 27.0f);
    const D2D1_RECT_F vKutu  = D2D1::RectF(x + w - 106.0f, y + 1.0f, x + w - 34.0f,  y + 27.0f);
    const D2D1_RECT_F bPlus  = D2D1::RectF(x + w - 30.0f,  y + 1.0f, x + w,          y + 27.0f);

    c.TintButon(bMinus, L"-", tema.mavi, false, hitler.HoverMi(azaltId), hitler, azaltId, true);
    c.Kutu(vKutu, 6.0f, tema.yuzey2, tema.kenarlik, 1.0f);
    c.Yazi(std::to_wstring(deger) + ek, vKutu, c.mono12, tema.yaziAna,
           DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
    c.TintButon(bPlus, L"+", tema.mavi, false, hitler.HoverMi(artirId), hitler, artirId, true);
}

} // namespace

void FormProfilYukle(GuiDurum& d) {
    std::uint32_t ogrNo = 0u;
    if (!TamSayiOku(d.formOgrNo, ogrNo) || ogrNo == 0u) {
        d.formProfilKayitli = false;
        return;
    }
    kampus::yz::DestekciKaydi dk{};
    std::uint32_t pkt = 0u;
    if (d.sistem.Motor().destekciGetir(ogrNo, dk, pkt)) {
        const kampus::PaketVerisi pv = kampus::asm_cekirdek::Coz_ASM(pkt);
        d.formBina = pv.bina % 9u;
        d.formDonem = (pv.donem >= 1u && pv.donem <= 8u) ? pv.donem : 4u;
        d.formYetkinlik = static_cast<std::uint16_t>(dk.yetkinlik & 0x3Fu);
        d.formSaat[0] = dk.saat[0];
        d.formSaat[1] = dk.saat[1];
        d.formSaat[2] = dk.saat[2] & 0xFFFFu;
        d.formSinavGun = static_cast<std::uint8_t>(dk.sinavGun & 0x1Fu);
        d.formLabYetki = (pv.bayrak & kampus::BAYRAK_LAB_YETKI) != 0u;
        d.formBayrak = FormBayrakUret(d, false);
        d.formProfilKayitli = true;
    } else {
        d.formProfilKayitli = false;
    }
}

void EkranOgrenciFormCiz(D2dCizici& c,
                         const TemaPaleti& tema,
                         const GuiDurum& d,
                         D2D1_RECT_F alan,
                         HitListesi& hitler) {
    const float pad = 12.0f;
    const float x0 = alan.left + pad;
    const float y0 = alan.top + pad;
    const float w0 = (alan.right - alan.left) - 2.0f * pad;
    const float h0 = (alan.bottom - alan.top) - 2.0f * pad;

    c.Yazi(L"Profilim & Yeni Dayanışma Talebi",
           D2D1::RectF(x0, y0, x0 + w0, y0 + 26.0f), c.baslik20, tema.yaziAna);
    c.Yazi(d.kayitDonusu >= 0 ? L"Kayıt: binanı, dönemini ve boş saatlerini işaretle. Yardım etmek de istersen yetkinlik seç, sonra kaydet." : L"Öğrenci numaranı yaz, destekçi profilini (yetkinlik, boş saatler, sınav günleri) düzenle veya yeni talep yayınla.",
           D2D1::RectF(x0, y0 + 26.0f, x0 + w0, y0 + 44.0f), c.govde13, tema.yaziIkincil);

    const float icY = y0 + 48.0f;
    const float icH = (y0 + h0) - icY;
    const float colGap = 14.0f;
    const float solW = (w0 - colGap) * 0.485f;
    const float sagX = x0 + solW + colGap;
    const float sagW = w0 - solW - colGap;

    // =========================================================================
    // SOL SUTUN: Kimlik, Talep Kategorisi, Bina, Aciliyet, Donem & Refakat
    // =========================================================================
    const D2D1_RECT_F solKart = D2D1::RectF(x0, icY, x0 + solW, icY + icH);
    c.Kutu(solKart, 12.0f, tema.yuzey1, tema.kenarlik, 1.0f);

    const float lx = x0 + 14.0f;
    const float lw = solW - 28.0f;
    float ly = icY + 12.0f;

    c.Yazi(L"1. Kimlik Bilgileri", D2D1::RectF(lx, ly, lx + lw, ly + 20.0f),
           c.altBaslik15, tema.yaziAna);
    ly += 24.0f;

    const float inputW = (lw - 12.0f) * 0.58f;
    c.MetinKutusuCiz(D2D1::RectF(lx, ly, lx + inputW, ly + 50.0f),
                     L"Öğrenci Numarası",
                     Utf8ToWide(d.formOgrNo),
                     L"Örn: 1001",
                     d.odakliGirdiId == HIT_INPUT_FORM_OGR,
                     hitler.HoverMi(HIT_INPUT_FORM_OGR),
                     hitler, HIT_INPUT_FORM_OGR);

    c.MetinKutusuCiz(D2D1::RectF(lx + inputW + 12.0f, ly, lx + lw, ly + 50.0f),
                     L"Bekleme Günü (0–30)",
                     Utf8ToWide(d.formBeklemeStr),
                     L"0",
                     d.odakliGirdiId == HIT_INPUT_FORM_BEK,
                     hitler.HoverMi(HIT_INPUT_FORM_BEK),
                     hitler, HIT_INPUT_FORM_BEK);
    ly += 54.0f;

    const std::wstring profilDurum = d.formProfilKayitli
        ? (L"Kayıtlı profil (#" + Utf8ToWide(d.formOgrNo) + L") forma yüklendi.")
        : L"Yeni öğrenci numarası — kaydettiğinde profil oluşturulur.";
    c.Yazi(profilDurum, D2D1::RectF(lx, ly, lx + lw, ly + 18.0f),
           c.mono11, d.formProfilKayitli ? tema.yesil : tema.yaziSoluk);
    ly += 22.0f;

    // 2. Talep Kategorisi (2x3)
    c.Yazi(L"2. Talep Kategorisi", D2D1::RectF(lx, ly, lx + lw, ly + 20.0f),
           c.altBaslik15, tema.yaziAna);
    ly += 24.0f;

    static const wchar_t* const KAT_ACIKLAMA[6] = {
        L"Ders Kitabı",
        L"Lab Malzemesi",
        L"Ders Notu",
        L"Akran Mentorluk",
        L"Askıda Yemek",
        L"Engelsiz Refakat"
    };

    const float kGap = 6.0f;
    const float kW = (lw - kGap) * 0.5f;
    const float kH = 34.0f;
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
    ly += 3.0f * (kH + kGap) + 8.0f;

    // 3. Bulusma / Kampus Binasi (3x3, B0..B8)
    c.Yazi(L"3. Buluşma / Kampüs Binası", D2D1::RectF(lx, ly, lx + lw, ly + 20.0f),
           c.altBaslik15, tema.yaziAna);
    ly += 24.0f;

    const float bGap = 6.0f;
    const float bW = (lw - 2.0f * bGap) / 3.0f;
    const float bH = 32.0f;
    for (int i = 0; i < 9; ++i) {
        const int col = i % 3;
        const int row = i / 3;
        const float bx = lx + static_cast<float>(col) * (bW + bGap);
        const float by = ly + static_cast<float>(row) * (bH + bGap);
        const bool secili = (d.formBina == static_cast<std::uint32_t>(i));
        const int bid = HIT_FORM_BINA_BASE + i;
        c.TintButon(D2D1::RectF(bx, by, bx + bW, by + bH),
                    BinaAdi(static_cast<std::uint32_t>(i)), tema.mavi, secili,
                    hitler.HoverMi(bid), hitler, bid, false);
    }
    ly += 3.0f * (bH + bGap) + 8.0f;

    // 4. Aciliyet, Donem ve Refakat
    c.Yazi(L"4. Aciliyet, Dönem & Refakat", D2D1::RectF(lx, ly, lx + lw, ly + 20.0f),
           c.altBaslik15, tema.yaziAna);
    ly += 24.0f;

    MiniSayacCiz(c, tema, lx, ly, lw, L"Aciliyet Düzeyi (1–15)",
                 static_cast<int>(d.formAcil), L"/15",
                 HIT_FORM_ACIL_AZALT, HIT_FORM_ACIL_ARTIR, hitler);
    ly += 31.0f;

    const D2D1_RECT_F aBar = D2D1::RectF(lx, ly, lx + lw, ly + 6.0f);
    c.Kutu(aBar, 3.0f, tema.yuzey2, tema.kenarlik, 0.7f);
    const float oran = static_cast<float>((std::min)(15u, d.formAcil)) / 15.0f;
    const D2D1_COLOR_F acilRenk = (d.formAcil >= 12u) ? tema.kirmizi
                                  : ((d.formAcil >= 8u) ? tema.amber : tema.yesil);
    c.Kutu(D2D1::RectF(aBar.left, aBar.top, aBar.left + (aBar.right - aBar.left) * oran, aBar.bottom),
           3.0f, acilRenk, AlfaIle(acilRenk, 0.0f), 0.0f);
    ly += 12.0f;

    MiniSayacCiz(c, tema, lx, ly, lw, L"Sınıf / Dönem (1–8)",
                 static_cast<int>(d.formDonem), L". dönem",
                 HIT_FORM_DONEM_AZALT, HIT_FORM_DONEM_ARTIR, hitler);
    ly += 34.0f;

    const bool refakatSecili = d.formRefakat || (d.formKat == 5u);
    const std::wstring refEtiket = (refakatSecili ? L"☑ " : L"☐ ") +
                                   std::wstring(L"Engelsiz Refakat Gerekli (+30 Öncelik)");
    c.TintButon(D2D1::RectF(lx, ly, lx + lw, ly + 32.0f),
                refEtiket, tema.yesil, refakatSecili,
                hitler.HoverMi(HIT_FORM_REFAKAT), hitler, HIT_FORM_REFAKAT, false);

    // =========================================================================
    // SAG SUTUN: Destekci Profili (Yetkinlik, 5x4 Bos Saat, Sinav, Lab) + Onizleme
    // =========================================================================
    const D2D1_RECT_F sagKart = D2D1::RectF(sagX, icY, sagX + sagW, icY + icH);
    c.Kutu(sagKart, 12.0f, tema.yuzey1, tema.kenarlik, 1.0f);

    const float rx = sagX + 14.0f;
    const float rw = sagW - 28.0f;
    float ry = icY + 12.0f;

    // 5a. Yetkinlik: 6 kategori ac/kapat
    const int yetSayi = YetkinlikSayisi(d.formYetkinlik);
    c.Yazi(L"5. Destekçi Profili — Yetkinlik (" + std::to_wstring(yetSayi) + L"/6)",
           D2D1::RectF(rx, ry, rx + rw, ry + 20.0f), c.altBaslik15, tema.yaziAna);
    ry += 24.0f;

    static const wchar_t* const YETKIN_AD[6] = {
        L"Ders Kitabı",
        L"Lab Malz.",
        L"Ders Notu",
        L"Mentorluk",
        L"Askıda Yemek",
        L"Refakat"
    };

    const float yGap = 6.0f;
    const float yW = (rw - 2.0f * yGap) / 3.0f;
    const float yH = 28.0f;
    for (int i = 0; i < 6; ++i) {
        const int col = i % 3;
        const int row = i / 3;
        const float yx = rx + static_cast<float>(col) * (yW + yGap);
        const float yy = ry + static_cast<float>(row) * (yH + yGap);
        const bool acik = ((d.formYetkinlik >> static_cast<unsigned>(i)) & 1u) != 0u;
        const int yid = HIT_FORM_YETKIN_BASE + i;
        const std::wstring etiket = (acik ? L"☑ " : L"☐ ") + std::wstring(YETKIN_AD[i]);
        c.TintButon(D2D1::RectF(yx, yy, yx + yW, yy + yH),
                    etiket, KategoriRengi(static_cast<std::uint32_t>(i), tema),
                    acik, hitler.HoverMi(yid), hitler, yid, false);
    }
    ry += 2.0f * (yH + yGap) + 6.0f;

    // 5b. Bos Saatler: 5 gun x 4 dilim (08-12, 12-16, 16-20, 20-24)
    const int bosSaat = BosSaatSayisi(d.formSaat);
    c.Yazi(L"Boş Saatler (5 Gün × 4 Dilim)  •  Toplam " + std::to_wstring(bosSaat) + L" saat",
           D2D1::RectF(rx, ry, rx + rw, ry + 20.0f), c.govde12Kalin, tema.yaziAna);
    ry += 22.0f;

    static const wchar_t* const GUN_AD[5]   = { L"Pzt", L"Sal", L"Çar", L"Per", L"Cum" };
    static const wchar_t* const DILIM_AD[4] = { L"08–12", L"12–16", L"16–20", L"20–24" };

    const float gunColW = 42.0f;
    const float dGap = 5.0f;
    const float dW = (rw - gunColW - 3.0f * dGap) / 4.0f;

    for (int dil = 0; dil < 4; ++dil) {
        const float dx = rx + gunColW + static_cast<float>(dil) * (dW + dGap);
        c.Yazi(DILIM_AD[dil], D2D1::RectF(dx, ry, dx + dW, ry + 16.0f),
               c.mono11, tema.yaziSoluk, DWRITE_TEXT_ALIGNMENT_CENTER);
    }
    ry += 18.0f;

    const float sH = 24.0f;
    const float sGap = 4.0f;
    for (int g = 0; g < 5; ++g) {
        const float sy = ry + static_cast<float>(g) * (sH + sGap);
        c.Yazi(GUN_AD[g], D2D1::RectF(rx, sy, rx + gunColW - 4.0f, sy + sH),
               c.mono11, tema.yaziIkincil, DWRITE_TEXT_ALIGNMENT_LEADING);
        for (int dil = 0; dil < 4; ++dil) {
            int wIdx = 0;
            std::uint32_t maske = 0u;
            DilimMaskesi(g, dil, wIdx, maske);
            const bool acik = (d.formSaat[wIdx] & maske) != 0u;
            const int sid = HIT_FORM_SAAT_BASE + g * 4 + dil;
            const float dx = rx + gunColW + static_cast<float>(dil) * (dW + dGap);
            c.TintButon(D2D1::RectF(dx, sy, dx + dW, sy + sH),
                        acik ? L"Boş" : L"—", tema.turkuaz, acik,
                        hitler.HoverMi(sid), hitler, sid, true);
        }
    }
    ry += 5.0f * (sH + sGap) + 6.0f;

    // 5c. Sinav Gunleri: Pzt..Cum (sinavGun bit 0..4; gun%7==0 Pazartesi)
    c.Yazi(L"Sınav Günleri (Pzt–Cum)",
           D2D1::RectF(rx, ry, rx + rw, ry + 18.0f), c.govde12Kalin, tema.yaziAna);
    ry += 20.0f;

    const float sgGap = 6.0f;
    const float sgW = (rw - 4.0f * sgGap) / 5.0f;
    const float sgH = 27.0f;
    for (int g = 0; g < 5; ++g) {
        const bool sinavVar = ((d.formSinavGun >> static_cast<unsigned>(g)) & 1u) != 0u;
        const int sgId = HIT_FORM_SINAV_BASE + g;
        const float gx = rx + static_cast<float>(g) * (sgW + sgGap);
        const std::wstring etiket = (sinavVar ? L"☑ " : L"☐ ") + std::wstring(GUN_AD[g]);
        c.TintButon(D2D1::RectF(gx, ry, gx + sgW, ry + sgH),
                    etiket, tema.amber, sinavVar, hitler.HoverMi(sgId), hitler, sgId, false);
    }
    ry += sgH + 8.0f;

    // 5d. Lab Yetkisi + Otomatik Ust Donem gostergesi (donem >= 5)
    const float labW = (rw - 8.0f) * 0.54f;
    const std::wstring labEtiket = (d.formLabYetki ? L"☑ " : L"☐ ") + std::wstring(L"Lab Ekipman Yetkisi");
    c.TintButon(D2D1::RectF(rx, ry, rx + labW, ry + 29.0f),
                labEtiket, tema.turkuaz, d.formLabYetki,
                hitler.HoverMi(HIT_FORM_LAB_YETKI), hitler, HIT_FORM_LAB_YETKI, false);

    const bool ustDonem = (d.formDonem >= 5u);
    const D2D1_RECT_F ustKutu = D2D1::RectF(rx + labW + 8.0f, ry, rx + rw, ry + 29.0f);
    const D2D1_COLOR_F ustRenk = ustDonem ? tema.mor : tema.yaziSoluk;
    c.Kutu(ustKutu, 7.0f, AlfaIle(ustRenk, ustDonem ? 0.14f : 0.06f),
           ustDonem ? AlfaIle(ustRenk, 0.65f) : tema.kenarlik, 1.0f);
    c.Yazi(ustDonem ? L"Üst Dönem: Evet (≥5)" : L"Üst Dönem: Hayır (<5)",
           ustKutu, c.mono11, ustRenk, DWRITE_TEXT_ALIGNMENT_CENTER);

    // Canli Onizleme + Hata + 2 Buyuk Eylem Dugmesi
    const std::uint32_t beklemeGun = GuvenliSayiCevir(d.formBeklemeStr, 1u, 0u, 30u);
    const std::int32_t oncelikPuan = kampus::asm_cekirdek::OncelikPuani_ASM(
        static_cast<std::int32_t>(d.formAcil),
        static_cast<std::int32_t>(beklemeGun),
        refakatSecili,
        static_cast<std::int32_t>(d.formBina),
        0);

    const float btnY = icY + icH - 52.0f;
    const float onizY = btnY - 72.0f;

    if (!d.formHataMesaji.empty()) {
        const D2D1_RECT_F hataKutu = D2D1::RectF(rx, onizY - 34.0f, rx + rw, onizY - 6.0f);
        c.Kutu(hataKutu, 7.0f, AlfaIle(tema.kirmizi, 0.16f), AlfaIle(tema.kirmizi, 0.75f), 1.1f);
        c.Yazi(L"Hata: " + Utf8ToWide(d.formHataMesaji),
               D2D1::RectF(hataKutu.left + 10.0f, hataKutu.top, hataKutu.right - 10.0f, hataKutu.bottom),
               c.govde12Kalin, tema.kirmizi);
    }

    const D2D1_RECT_F onizKutu = D2D1::RectF(rx, onizY, rx + rw, onizY + 62.0f);
    c.Kutu(onizKutu, 9.0f, AlfaIle(tema.mavi, 0.10f), AlfaIle(tema.mavi, 0.45f), 1.1f);

    std::wostringstream oz1;
    oz1 << KategoriAdi(d.formKat) << L"  •  " << BinaAdi(d.formBina)
        << L"  •  Bekleme: " << beklemeGun << L" gün";
    c.Yazi(oz1.str(),
           D2D1::RectF(onizKutu.left + 12.0f, onizKutu.top + 8.0f, onizKutu.right - 12.0f, onizKutu.top + 28.0f),
           c.govde12Kalin, tema.yaziAna);

    std::wostringstream oz2;
    oz2 << L"Tahmini Öncelik: " << oncelikPuan << L" puan"
        << (refakatSecili ? L" (+30 refakat)" : L"");
    c.Yazi(oz2.str(),
           D2D1::RectF(onizKutu.left + 12.0f, onizKutu.top + 32.0f, onizKutu.right - 12.0f, onizKutu.bottom - 8.0f),
           c.mono12, tema.mavi);

    const bool kayit = d.kayitDonusu >= 0;             // Kaydol akisi
    const float btnW = (rw - 10.0f) * 0.5f;
    c.TintButon(D2D1::RectF(rx, btnY, rx + btnW, btnY + 40.0f),
                kayit ? (d.kayitDonusu == EKRAN_YARDIM ? L"Kaydet ve Cümleme Dön" : L"Kaydet ve Giriş Yap") : L"Öğrenci Profilini Kaydet", kayit ? tema.yesil : tema.turkuaz, kayit,
                hitler.HoverMi(HIT_FORM_PROFIL_KAYIT), hitler, HIT_FORM_PROFIL_KAYIT, false);
    c.TintButon(D2D1::RectF(rx + btnW + 10.0f, btnY, rx + rw, btnY + 40.0f),
                kayit ? L"Vazgeç" : L"Dayanışma Talebi Yayınla", kayit ? tema.kirmizi : tema.yesil, !kayit,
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
            d.formRefakat = true;
        }
        return true;
    }

    if (hitId >= HIT_FORM_BINA_BASE && hitId < HIT_FORM_BINA_BASE + 9) {
        d.formBina = static_cast<std::uint32_t>(hitId - HIT_FORM_BINA_BASE);
        return true;
    }

    if (hitId >= HIT_FORM_YETKIN_BASE && hitId < HIT_FORM_YETKIN_BASE + 6) {
        const unsigned k = static_cast<unsigned>(hitId - HIT_FORM_YETKIN_BASE);
        d.formYetkinlik ^= static_cast<std::uint16_t>(1u << k);
        return true;
    }

    if (hitId >= HIT_FORM_SAAT_BASE && hitId < HIT_FORM_SAAT_BASE + 20) {
        const int idx = hitId - HIT_FORM_SAAT_BASE;
        const int gun = idx / 4;
        const int dilim = idx % 4;
        int wIdx = 0;
        std::uint32_t maske = 0u;
        DilimMaskesi(gun, dilim, wIdx, maske);
        if ((d.formSaat[wIdx] & maske) != 0u) {
            d.formSaat[wIdx] &= ~maske;
        } else {
            d.formSaat[wIdx] |= maske;
        }
        return true;
    }

    if (hitId >= HIT_FORM_SINAV_BASE && hitId < HIT_FORM_SINAV_BASE + 5) {
        const unsigned g = static_cast<unsigned>(hitId - HIT_FORM_SINAV_BASE);
        d.formSinavGun ^= static_cast<std::uint8_t>(1u << g);
        return true;
    }

    if (hitId == HIT_FORM_LAB_YETKI) {
        d.formLabYetki = !d.formLabYetki;
        return true;
    }

    if (hitId == HIT_FORM_REFAKAT) {
        d.formRefakat = !d.formRefakat;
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
            if (ProfiliKaydetIc(d, ogrNo)) {
                d.formHataMesaji.clear();
                d.sonArananOgr = ogrNo;
                CanliOzetYenile(d);
                OlayEkle(d, "Öğrenci profili #" + std::to_string(ogrNo) + " kaydedildi.");
                if (d.kayitDonusu >= 0) {            // geldigi ekrana doner; yazdigi cumle duruyor
                    const int donus = d.kayitDonusu;
                    d.kayitDonusu = -1;
                    OturumAc(d, ogrNo);
                    d.aktifEkran = donus;
                }
            } else {
                const std::string& h = d.sistem.Motor().hata();
                d.formHataMesaji = h.empty() ? "Profil kaydedilemedi." : h;
                GunlukEkle(d, d.formHataMesaji);
            }
            return true;
        }

        case HIT_FORM_TALEP_YAYIN: {
            if (d.kayitDonusu >= 0) {                // bu akista dugme "Vazgeç"tir
                d.odakliGirdiId = -1;
                d.aktifEkran = d.kayitDonusu;
                d.kayitDonusu = -1;
                return true;
            }
            std::uint32_t ogrNo = 0u;
            if (!TamSayiOku(d.formOgrNo, ogrNo) || ogrNo == 0u) {
                d.formHataMesaji = "Geçerli bir öğrenci numarası girin.";
                GunlukEkle(d, d.formHataMesaji);
                return true;
            }

            // Profil yoksa once formdaki profil bilgileriyle kaydet
            kampus::yz::DestekciKaydi mevcutDk{};
            std::uint32_t mevcutPkt = 0u;
            if (!d.sistem.Motor().destekciGetir(ogrNo, mevcutDk, mevcutPkt)) {
                if (!ProfiliKaydetIc(d, ogrNo)) {
                    const std::string& h = d.sistem.Motor().hata();
                    d.formHataMesaji = h.empty() ? "Profil kaydedilemedi." : h;
                    GunlukEkle(d, d.formHataMesaji);
                    return true;
                }
            }

            kampus::PaketVerisi pv{};
            pv.kategori = static_cast<std::uint8_t>(d.formKat & 0x0Fu);
            pv.aciliyet = static_cast<std::uint8_t>(d.formAcil & 0x0Fu);
            pv.bina     = static_cast<std::uint8_t>(d.formBina & 0xFFu);
            pv.donem    = static_cast<std::uint8_t>(d.formDonem & 0xFFu);
            pv.bayrak   = FormBayrakUret(d, true);

            const int beklemeGun = static_cast<int>(GuvenliSayiCevir(d.formBeklemeStr, 0u, 0u, 30u));
            const std::uint32_t yeniId = d.sistem.Motor().talepAc(ogrNo, pv, 0u, beklemeGun);
            if (yeniId != 0u) {
                d.formHataMesaji.clear();
                CanliOzetYenile(d);
                d.aktifEkran = EKRAN_TALEPLER;
                OlayEkle(d, "Yeni talep #" + std::to_string(yeniId) +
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
