#include "ekran_paket_boole.h"

#include <cstdio>
#include <sstream>
#include <string>

#include "../asm_cekirdek/boole_asm.h"
#include "../asm_cekirdek/oncelik_asm.h"
#include "../asm_cekirdek/paket_asm.h"

namespace gui {

namespace {

enum Ekran2Hit : int {
    HIT_KAT_AZALT     = HIT_EKRAN2_BASE + 1,
    HIT_KAT_ARTIR     = HIT_EKRAN2_BASE + 2,
    HIT_ACIL_AZALT    = HIT_EKRAN2_BASE + 3,
    HIT_ACIL_ARTIR    = HIT_EKRAN2_BASE + 4,
    HIT_BINA_AZALT    = HIT_EKRAN2_BASE + 5,
    HIT_BINA_ARTIR    = HIT_EKRAN2_BASE + 6,
    HIT_DONEM_AZALT   = HIT_EKRAN2_BASE + 7,
    HIT_DONEM_ARTIR   = HIT_EKRAN2_BASE + 8,
    HIT_DBINA_AZALT   = HIT_EKRAN2_BASE + 9,
    HIT_DBINA_ARTIR   = HIT_EKRAN2_BASE + 10,
    HIT_BEKLEME_AZALT = HIT_EKRAN2_BASE + 11,
    HIT_BEKLEME_ARTIR = HIT_EKRAN2_BASE + 12,
    HIT_ORNEK_SIFIRLA = HIT_EKRAN2_BASE + 13,
    HIT_BAYRAK_BASE   = HIT_EKRAN2_BASE + 20, // +0..+7   -> Bit 0..7
    HIT_BIT_BASE      = HIT_EKRAN2_BASE + 40, // +0..+31  -> EAX Bit 0..31
    HIT_KMAP_BASE     = HIT_EKRAN2_BASE + 80  // +0..+15  -> r*4 + c
};

std::wstring Hex32W(std::uint32_t deger) {
    char buf[16]{};
    std::snprintf(buf, sizeof(buf), "0x%08X", deger);
    return Utf8ToWide(buf);
}

D2D1_COLOR_F BitAlaniRengi(int bitIndeks, const TemaPaleti& tema) {
    if (bitIndeks >= 28) return tema.mavi;    // Kategori [31:28]
    if (bitIndeks >= 24) return tema.kirmizi; // Aciliyet [27:24]
    if (bitIndeks >= 16) return tema.yesil;   // Bina     [23:16]
    if (bitIndeks >= 8)  return tema.amber;   // Donem    [15:8]
    return tema.mor;                          // Bayrak   [7:0]
}

void DegerSatiriCiz(D2dCizici& c,
                    const TemaPaleti& tema,
                    float x, float y, float w, float h,
                    const std::wstring& etiket,
                    int deger,
                    int azaltId, int artirId,
                    HitListesi& hitler) {
    c.Yazi(etiket, D2D1::RectF(x, y, x + w - 124.0f, y + h),
           c.govde13, tema.yaziAna,
           DWRITE_TEXT_ALIGNMENT_LEADING, DWRITE_PARAGRAPH_ALIGNMENT_CENTER);

    const D2D1_RECT_F btnMinus = D2D1::RectF(x + w - 120.0f, y + 2.0f, x + w - 90.0f, y + h - 2.0f);
    const D2D1_RECT_F valBox   = D2D1::RectF(x + w - 86.0f,  y + 2.0f, x + w - 36.0f, y + h - 2.0f);
    const D2D1_RECT_F btnPlus  = D2D1::RectF(x + w - 32.0f,  y + 2.0f, x + w - 2.0f,  y + h - 2.0f);

    c.TintButon(btnMinus, L"-", tema.mavi, false, hitler.HoverMi(azaltId), hitler, azaltId, true);
    c.Kutu(valBox, 5.0f, tema.yuzey2, tema.kenarlik, 1.0f);
    c.Yazi(std::to_wstring(deger), valBox, c.mono12, tema.yaziAna,
           DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
    c.TintButon(btnPlus, L"+", tema.mavi, false, hitler.HoverMi(artirId), hitler, artirId, true);
}

void ParantezliAlanEtiketiCiz(D2dCizici& c,
                              float x1, float x2, float y,
                              const std::wstring& metin,
                              D2D1_COLOR_F renk) {
    const float tickH = 5.0f;
    c.Cizgi(x1 + 2.0f, y, x1 + 2.0f, y + tickH, AlfaIle(renk, 0.75f), 1.2f);
    c.Cizgi(x2 - 2.0f, y, x2 - 2.0f, y + tickH, AlfaIle(renk, 0.75f), 1.2f);
    c.Cizgi(x1 + 2.0f, y + tickH, x2 - 2.0f, y + tickH, AlfaIle(renk, 0.75f), 1.2f);
    c.Yazi(metin, D2D1::RectF(x1 - 4.0f, y + tickH + 2.0f, x2 + 4.0f, y + tickH + 20.0f),
           c.mono11, renk,
           DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
}

} // namespace

void EkranPaketBooleCiz(D2dCizici& c,
                        const TemaPaleti& tema,
                        const GuiDurum& d,
                        D2D1_RECT_F alan,
                        HitListesi& hitler) {
    const float pad = 20.0f;
    const float x0 = alan.left + pad;
    const float y0 = alan.top + pad;
    const float w0 = (alan.right - alan.left) - 2.0f * pad;
    const float h0 = (alan.bottom - alan.top) - 2.0f * pad;

    // Baslik + Sifirla butonu
    c.Yazi(L"32-Bit EAX Paketleyici & 4x4 Karnaugh Laboratuvarı",
           D2D1::RectF(x0, y0, x0 + w0 - 200.0f, y0 + 28.0f),
           c.baslik20, tema.yaziAna);

    const D2D1_RECT_F btnOrnek = D2D1::RectF(x0 + w0 - 188.0f, y0, x0 + w0, y0 + 30.0f);
    c.TintButon(btnOrnek, L"0x3C2D0605 Örnek", tema.mavi, true,
                hitler.HoverMi(HIT_ORNEK_SIFIRLA), hitler, HIT_ORNEK_SIFIRLA, true);

    // Gercek x86 __asm + C++ hesaplamalari
    const std::uint8_t kat8    = static_cast<std::uint8_t>(d.kat & 0x0Fu);
    const std::uint8_t acil8   = static_cast<std::uint8_t>(d.acil & 0x0Fu);
    const std::uint8_t bina8   = static_cast<std::uint8_t>(d.bina & 0xFFu);
    const std::uint8_t donem8  = static_cast<std::uint8_t>(d.donem & 0xFFu);
    const std::uint8_t bayrak8 = static_cast<std::uint8_t>(d.bayrak & 0xFFu);

    const std::uint32_t paketAsm = kampus::asm_cekirdek::Paketle_ASM(kat8, acil8, bina8, donem8, bayrak8);
    const std::uint32_t paketCpp = kampus::asm_cekirdek::Paketle_CPP(kat8, acil8, bina8, donem8, bayrak8);
    const bool paketEsit = (paketAsm == paketCpp);

    const bool uygunAsm = kampus::asm_cekirdek::EslesmeUygunMu_ASM(bayrak8);
    const bool uygunCpp = kampus::asm_cekirdek::EslesmeUygunMu_CPP(bayrak8);
    const bool refakat  = (bayrak8 & 0x40u) != 0u;
    const std::int32_t puanAsm = kampus::asm_cekirdek::OncelikPuani_ASM(
        static_cast<std::int32_t>(acil8), d.beklemeGunu, refakat,
        static_cast<std::int32_t>(bina8), d.destekciBina);
    const std::int32_t puanCpp = kampus::asm_cekirdek::OncelikPuani_CPP(
        static_cast<std::int32_t>(acil8), d.beklemeGunu, refakat,
        static_cast<std::int32_t>(bina8), d.destekciBina);

    // UST KART: 32-Bit EAX Bit Cetveli (31..0)
    const float eaxY = y0 + 38.0f;
    const float eaxH = 148.0f;
    c.Kutu(D2D1::RectF(x0, eaxY, x0 + w0, eaxY + eaxH), 10.0f, tema.yuzey1, tema.kenarlik, 1.0f);

    c.Yazi(L"EAX = " + Hex32W(paketAsm),
           D2D1::RectF(x0 + 16.0f, eaxY + 10.0f, x0 + 230.0f, eaxY + 36.0f),
           c.baslik20, tema.mavi);

    const D2D1_RECT_F rozet = D2D1::RectF(x0 + 236.0f, eaxY + 12.0f, x0 + 462.0f, eaxY + 36.0f);
    const D2D1_COLOR_F rozetRenk = paketEsit ? tema.yesil : tema.kirmizi;
    c.Kutu(rozet, 6.0f, AlfaIle(rozetRenk, 0.16f), AlfaIle(rozetRenk, 0.70f), 1.0f);
    c.Yazi(paketEsit ? L"Paketle_ASM == Paketle_CPP" : L"ASM != C++ UYUMSUZ",
           rozet, c.mono12, rozetRenk,
           DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER);

    c.Yazi(L"Her bit hücresine tıklayarak ilgili biti anlık değiştirebilirsiniz",
           D2D1::RectF(x0 + 474.0f, eaxY + 12.0f, x0 + w0 - 16.0f, eaxY + 36.0f),
           c.govde12Kalin, tema.yaziIkincil,
           DWRITE_TEXT_ALIGNMENT_TRAILING, DWRITE_PARAGRAPH_ALIGNMENT_CENTER);

    // 32 ayri tiklanabilir bit kutucugu
    const float bitAlanX = x0 + 16.0f;
    const float bitAlanW = w0 - 32.0f;
    const float gap = 2.0f;
    const float grupBosluk = 10.0f;
    const float bitW = (bitAlanW - 31.0f * gap - 4.0f * grupBosluk) / 32.0f;
    const float bitY = eaxY + 62.0f;
    const float bitH = 34.0f;

    float grupBas[5]{};
    float grupSon[5]{};
    float curX = bitAlanX;

    for (int bit = 31; bit >= 0; --bit) {
        if (bit == 31) grupBas[0] = curX;
        if (bit == 27) grupBas[1] = curX;
        if (bit == 23) grupBas[2] = curX;
        if (bit == 15) grupBas[3] = curX;
        if (bit == 7)  grupBas[4] = curX;

        const bool birMi = ((paketAsm >> static_cast<unsigned>(bit)) & 1u) != 0u;
        const int hitId = HIT_BIT_BASE + bit;
        const bool hover = hitler.HoverMi(hitId);
        const D2D1_COLOR_F alanRenk = BitAlaniRengi(bit, tema);

        // Ust bit numarasi (mono11, min 11px)
        const bool numGoster = (bitW >= 22.0f) || (bit % 2 == 0) || bit == 31 || bit == 27 || bit == 23 || bit == 15 || bit == 7;
        if (numGoster) {
            c.Yazi(std::to_wstring(bit),
                   D2D1::RectF(curX - 3.0f, bitY - 18.0f, curX + bitW + 3.0f, bitY - 2.0f),
                   c.mono11, tema.yaziSoluk,
                   DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
        }

        const D2D1_RECT_F kutu = D2D1::RectF(curX, bitY, curX + bitW, bitY + bitH);
        const float alfa = birMi ? (hover ? 0.34f : 0.22f) : (hover ? 0.14f : 0.05f);
        const D2D1_COLOR_F kenar = (birMi || hover) ? AlfaIle(alanRenk, hover ? 0.95f : 0.75f) : tema.kenarlik;
        c.Kutu(kutu, 4.0f, AlfaIle(alanRenk, alfa), kenar, hover ? 1.6f : (birMi ? 1.2f : 0.9f));
        c.Yazi(birMi ? L"1" : L"0", kutu, c.mono12, birMi ? alanRenk : tema.yaziIkincil,
               DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
        hitler.Ekle(kutu, hitId);

        if (bit == 28) grupSon[0] = curX + bitW;
        if (bit == 24) grupSon[1] = curX + bitW;
        if (bit == 16) grupSon[2] = curX + bitW;
        if (bit == 8)  grupSon[3] = curX + bitW;
        if (bit == 0)  grupSon[4] = curX + bitW;

        curX += bitW + gap;
        if (bit == 28 || bit == 24 || bit == 16 || bit == 8) {
            curX += grupBosluk;
        }
    }

    // Alt parantezli alan basliklari (sifir tasma)
    const float brY = bitY + bitH + 6.0f;
    ParantezliAlanEtiketiCiz(c, grupBas[0], grupSon[0], brY, L"[31:28] Kat", tema.mavi);
    ParantezliAlanEtiketiCiz(c, grupBas[1], grupSon[1], brY, L"[27:24] Acil", tema.kirmizi);
    ParantezliAlanEtiketiCiz(c, grupBas[2], grupSon[2], brY, L"[23:16] Bina", tema.yesil);
    ParantezliAlanEtiketiCiz(c, grupBas[3], grupSon[3], brY, L"[15:8] Dönem", tema.amber);
    ParantezliAlanEtiketiCiz(c, grupBas[4], grupSon[4], brY, L"[7:0] Bayrak", tema.mor);

    // ALT BOLUM: Sol (Parametreler + 8 Bayrak), Sag (4x4 Karnaugh + Sonuc Kartlari)
    const float altY = eaxY + eaxH + 16.0f;
    const float altH = (y0 + h0) - altY;
    const float solW = w0 * 0.46f;
    const float sagX = x0 + solW + 16.0f;
    const float sagW = w0 - solW - 16.0f;

    // SOL KART
    c.Kutu(D2D1::RectF(x0, altY, x0 + solW, altY + altH), 10.0f, tema.yuzey1, tema.kenarlik, 1.0f);
    c.Yazi(L"Paket Alanları & Öncelik Parametreleri",
           D2D1::RectF(x0 + 16.0f, altY + 12.0f, x0 + solW - 16.0f, altY + 34.0f),
           c.altBaslik15, tema.yaziAna);

    const float satirY0 = altY + 42.0f;
    const float satirH = 32.0f;
    DegerSatiriCiz(c, tema, x0 + 16.0f, satirY0 + 0.0f * satirH, solW - 32.0f, 28.0f,
                   L"Kategori [31:28] (0–15)", static_cast<int>(d.kat), HIT_KAT_AZALT, HIT_KAT_ARTIR, hitler);
    DegerSatiriCiz(c, tema, x0 + 16.0f, satirY0 + 1.0f * satirH, solW - 32.0f, 28.0f,
                   L"Aciliyet [27:24] (1–15)", static_cast<int>(d.acil), HIT_ACIL_AZALT, HIT_ACIL_ARTIR, hitler);
    DegerSatiriCiz(c, tema, x0 + 16.0f, satirY0 + 2.0f * satirH, solW - 32.0f, 28.0f,
                   L"Talep Binası [23:16]", static_cast<int>(d.bina), HIT_BINA_AZALT, HIT_BINA_ARTIR, hitler);
    DegerSatiriCiz(c, tema, x0 + 16.0f, satirY0 + 3.0f * satirH, solW - 32.0f, 28.0f,
                   L"Dönem / Miktar [15:8]", static_cast<int>(d.donem), HIT_DONEM_AZALT, HIT_DONEM_ARTIR, hitler);
    DegerSatiriCiz(c, tema, x0 + 16.0f, satirY0 + 4.0f * satirH, solW - 32.0f, 28.0f,
                   L"Destekçi Binası (0–255)", d.destekciBina, HIT_DBINA_AZALT, HIT_DBINA_ARTIR, hitler);
    DegerSatiriCiz(c, tema, x0 + 16.0f, satirY0 + 5.0f * satirH, solW - 32.0f, 28.0f,
                   L"Bekleme Günü (0–30)", d.beklemeGunu, HIT_BEKLEME_AZALT, HIT_BEKLEME_ARTIR, hitler);

    const float bayrakBasY = satirY0 + 6.0f * satirH + 12.0f;
    c.Yazi(L"8-Bit Bayrak Anahtarları",
           D2D1::RectF(x0 + 16.0f, bayrakBasY, x0 + solW - 16.0f, bayrakBasY + 22.0f),
           c.altBaslik15, tema.yaziAna);

    static const wchar_t* const BAYRAK_ADLARI[8] = {
        L"Bit 0: A (Aynı Fak.)",
        L"Bit 1: B (Yetkin)",
        L"Bit 2: C (Boş Saat)",
        L"Bit 3: D (Sınavı Var)",
        L"Bit 4: Üst Dönem",
        L"Bit 5: Lab Yetki",
        L"Bit 6: Refakat (+30)",
        L"Bit 7: Rezerve"
    };

    const float bColW = (solW - 40.0f) * 0.5f;
    const float bRowH = (std::min)(34.0f, ((altY + altH - 14.0f) - (bayrakBasY + 28.0f) - 18.0f) / 4.0f);
    for (int i = 0; i < 8; ++i) {
        const int col = i / 4;
        const int row = i % 4;
        const float bx = x0 + 16.0f + col * (bColW + 8.0f);
        const float by = bayrakBasY + 28.0f + row * (bRowH + 6.0f);
        const bool acik = ((bayrak8 >> static_cast<unsigned>(i)) & 1u) != 0u;
        const D2D1_COLOR_F renk = (i == 6) ? tema.amber : (i < 4 ? tema.yesil : tema.mor);
        const int bid = HIT_BAYRAK_BASE + i;
        c.TintButon(D2D1::RectF(bx, by, bx + bColW, by + bRowH),
                    BAYRAK_ADLARI[i], renk, acik, hitler.HoverMi(bid), hitler, bid, false);
    }

    // SAG UST KART: 4x4 Karnaugh Haritasi + Asal Ortucu (Implicant) Halkalari
    const float kKartH = altH * 0.68f;
    c.Kutu(D2D1::RectF(sagX, altY, sagX + sagW, altY + kKartH), 10.0f, tema.yuzey1, tema.kenarlik, 1.0f);

    c.Yazi(L"4x4 Karnaugh Haritası: F(A,B,C,D) = B·A + B·C·D'",
           D2D1::RectF(sagX + 16.0f, altY + 12.0f, sagX + sagW - 16.0f, altY + 34.0f),
           c.altBaslik15, tema.yaziAna);

    // Implicant lejantlari
    c.Kutu(D2D1::RectF(sagX + 16.0f, altY + 38.0f, sagX + 184.0f, altY + 58.0f),
           5.0f, AlfaIle(tema.yesil, 0.16f), AlfaIle(tema.yesil, 0.70f), 1.0f);
    c.Yazi(L"B·A (m12,m13,m14,m15)",
           D2D1::RectF(sagX + 16.0f, altY + 38.0f, sagX + 184.0f, altY + 58.0f),
           c.mono11, tema.yesil, DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER);

    c.Kutu(D2D1::RectF(sagX + 194.0f, altY + 38.0f, sagX + 348.0f, altY + 58.0f),
           5.0f, AlfaIle(tema.turkuaz, 0.16f), AlfaIle(tema.turkuaz, 0.70f), 1.0f);
    c.Yazi(L"B·C·D' (m6, m14)",
           D2D1::RectF(sagX + 194.0f, altY + 38.0f, sagX + 348.0f, altY + 58.0f),
           c.mono11, tema.turkuaz, DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER);

    c.Yazi(L"Hücreye tıkla: (A,B,C,D)",
           D2D1::RectF(sagX + 356.0f, altY + 38.0f, sagX + sagW - 16.0f, altY + 58.0f),
           c.mono11, tema.yaziIkincil, DWRITE_TEXT_ALIGNMENT_TRAILING, DWRITE_PARAGRAPH_ALIGNMENT_CENTER);

    static const int GRAY[4] = {0, 1, 3, 2};
    static const wchar_t* const GRAY_STR[4] = {L"00", L"01", L"11", L"10"};

    const int aktifA  = (bayrak8 & 1u) ? 1 : 0;
    const int aktifB  = (bayrak8 & 2u) ? 1 : 0;
    const int aktifC  = (bayrak8 & 4u) ? 1 : 0;
    const int aktifD  = (bayrak8 & 8u) ? 1 : 0;
    const int aktifAB = (aktifA << 1) | aktifB;
    const int aktifCD = (aktifC << 1) | aktifD;

    const float gridX = sagX + 76.0f;
    const float gridY = altY + 90.0f;
    const float cellW = (std::min)(106.0f, (sagW - 100.0f) / 4.0f);
    const float cellH = (std::min)(54.0f, (kKartH - 108.0f) / 4.0f);

    c.Yazi(L"AB \\ CD", D2D1::RectF(sagX + 14.0f, gridY - 24.0f, gridX - 4.0f, gridY - 2.0f),
           c.mono12, tema.yaziIkincil, DWRITE_TEXT_ALIGNMENT_CENTER);
    for (int col = 0; col < 4; ++col) {
        c.Yazi(GRAY_STR[col],
               D2D1::RectF(gridX + col * cellW, gridY - 24.0f, gridX + (col + 1) * cellW, gridY - 2.0f),
               c.mono12, tema.yaziIkincil, DWRITE_TEXT_ALIGNMENT_CENTER);
    }

    for (int r = 0; r < 4; ++r) {
        const int ab = GRAY[r];
        const int a = (ab >> 1) & 1;
        const int b = ab & 1;
        c.Yazi(GRAY_STR[r],
               D2D1::RectF(sagX + 18.0f, gridY + r * cellH, gridX - 6.0f, gridY + (r + 1) * cellH),
               c.mono12, tema.yaziIkincil, DWRITE_TEXT_ALIGNMENT_CENTER);

        for (int col = 0; col < 4; ++col) {
            const int cd = GRAY[col];
            const int cv = (cd >> 1) & 1;
            const int dv = cd & 1;
            const std::uint8_t mask = static_cast<std::uint8_t>(
                (a << 0) | (b << 1) | (cv << 2) | (dv << 3));
            const bool fVal = kampus::asm_cekirdek::EslesmeUygunMu_ASM(mask);
            const bool aktifHucre = (ab == aktifAB && cd == aktifCD);
            const int kid = HIT_KMAP_BASE + r * 4 + col;
            const bool hover = hitler.HoverMi(kid);

            const D2D1_RECT_F hucre = D2D1::RectF(
                gridX + col * cellW + 4.0f, gridY + r * cellH + 4.0f,
                gridX + (col + 1) * cellW - 4.0f, gridY + (r + 1) * cellH - 4.0f);

            const D2D1_COLOR_F dolgu = fVal
                ? AlfaIle(tema.yesil, hover ? 0.24f : 0.14f)
                : (hover ? tema.yuzey2 : tema.tuval);
            const D2D1_COLOR_F kenar = aktifHucre
                ? tema.amber
                : (hover ? tema.mavi : tema.kenarlik);

            c.Kutu(hucre, 6.0f, dolgu, kenar, aktifHucre ? 2.6f : 1.0f);
            c.Yazi(fVal ? L"1" : L"0", hucre, c.altBaslik15,
                   fVal ? tema.yesil : tema.yaziSoluk,
                   DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER);

            // Minterm indeksi sag alt kosede (mono11)
            const int mIdx = (a << 3) | (b << 2) | (cv << 1) | dv;
            c.Yazi(L"m" + std::to_wstring(mIdx),
                   D2D1::RectF(hucre.left + 4.0f, hucre.bottom - 16.0f, hucre.right - 5.0f, hucre.bottom - 2.0f),
                   c.mono11, tema.yaziSoluk, DWRITE_TEXT_ALIGNMENT_TRAILING, DWRITE_PARAGRAPH_ALIGNMENT_CENTER);

            hitler.Ekle(hucre, kid);
        }
    }

    // Asal ortucu (Implicant) yari-saydam halkalari:
    // 1) B*A: r == 2 (AB = 11), tum 4 sutun (m12, m13, m14, m15)
    const D2D1_RECT_F loopBA = D2D1::RectF(
        gridX + 1.0f, gridY + 2.0f * cellH + 1.0f,
        gridX + 4.0f * cellW - 1.0f, gridY + 3.0f * cellH - 1.0f);
    c.Kutu(loopBA, 12.0f, AlfaIle(tema.yesil, 0.08f), AlfaIle(tema.yesil, 0.85f), 2.0f);

    // 2) B*C*D': col == 3 (CD = 10), r == 1 ve r == 2 (m6, m14)
    const D2D1_RECT_F loopBCD = D2D1::RectF(
        gridX + 3.0f * cellW + 7.0f, gridY + 1.0f * cellH + 1.0f,
        gridX + 4.0f * cellW - 7.0f, gridY + 3.0f * cellH - 1.0f);
    c.Kutu(loopBCD, 12.0f, AlfaIle(tema.turkuaz, 0.10f), AlfaIle(tema.turkuaz, 0.90f), 2.0f);

    // SAG ALT KART: EslesmeUygunMu_ASM & OncelikPuani_ASM Sonuc Kartlari
    const float sKartY = altY + kKartH + 14.0f;
    const float sKartH = altH - kKartH - 14.0f;
    const float halfW = (sagW - 12.0f) * 0.5f;

    const D2D1_RECT_F eslesKutu = D2D1::RectF(sagX, sKartY, sagX + halfW, sKartY + sKartH);
    const D2D1_COLOR_F eslesRenk = uygunAsm ? tema.yesil : tema.kirmizi;
    c.Kutu(eslesKutu, 10.0f, AlfaIle(eslesRenk, 0.12f), AlfaIle(eslesRenk, 0.65f), 1.3f);
    c.Yazi(L"EslesmeUygunMu_ASM",
           D2D1::RectF(eslesKutu.left + 12.0f, eslesKutu.top + 10.0f, eslesKutu.right - 12.0f, eslesKutu.top + 28.0f),
           c.govde12Kalin, tema.yaziIkincil, DWRITE_TEXT_ALIGNMENT_CENTER);
    c.Yazi(uygunAsm ? L"UYGUN (1)" : L"REDDEDİLDİ (0)",
           D2D1::RectF(eslesKutu.left + 12.0f, eslesKutu.top + 32.0f, eslesKutu.right - 12.0f, eslesKutu.top + 64.0f),
           c.baslik20, eslesRenk, DWRITE_TEXT_ALIGNMENT_CENTER);
    c.Yazi((uygunAsm == uygunCpp) ? L"C++ İkizi: EŞİT" : L"C++ İkizi: FARKLI",
           D2D1::RectF(eslesKutu.left + 12.0f, eslesKutu.bottom - 26.0f, eslesKutu.right - 12.0f, eslesKutu.bottom - 8.0f),
           c.mono11, tema.yaziIkincil, DWRITE_TEXT_ALIGNMENT_CENTER);

    const D2D1_RECT_F puanKutu = D2D1::RectF(sagX + halfW + 12.0f, sKartY, sagX + sagW, sKartY + sKartH);
    c.Kutu(puanKutu, 10.0f, AlfaIle(tema.amber, 0.12f), AlfaIle(tema.amber, 0.65f), 1.3f);
    c.Yazi(L"OncelikPuani_ASM",
           D2D1::RectF(puanKutu.left + 12.0f, puanKutu.top + 10.0f, puanKutu.right - 12.0f, puanKutu.top + 28.0f),
           c.govde12Kalin, tema.yaziIkincil, DWRITE_TEXT_ALIGNMENT_CENTER);
    c.Yazi(std::to_wstring(puanAsm) + L" puan",
           D2D1::RectF(puanKutu.left + 12.0f, puanKutu.top + 32.0f, puanKutu.right - 12.0f, puanKutu.top + 64.0f),
           c.baslik20, tema.amber, DWRITE_TEXT_ALIGNMENT_CENTER);
    std::wostringstream detay;
    detay << L"Refakat: " << (refakat ? L"+30" : L"0") << L"  |  C++: " << puanCpp;
    c.Yazi(detay.str(),
           D2D1::RectF(puanKutu.left + 12.0f, puanKutu.bottom - 26.0f, puanKutu.right - 12.0f, puanKutu.bottom - 8.0f),
           c.mono11, tema.yaziIkincil, DWRITE_TEXT_ALIGNMENT_CENTER);
}

bool EkranPaketBooleTikla(GuiDurum& d, int hitId, bool /*sagTik*/) {
    // 32-Bit EAX hucre tiklamasi -> ilgili biti toggle et
    if (hitId >= HIT_BIT_BASE && hitId < HIT_BIT_BASE + 32) {
        const int bit = hitId - HIT_BIT_BASE;
        if (bit >= 28) {
            d.kat ^= (1u << static_cast<unsigned>(bit - 28));
        } else if (bit >= 24) {
            d.acil ^= (1u << static_cast<unsigned>(bit - 24));
            if (d.acil == 0u) d.acil = 1u;
        } else if (bit >= 16) {
            d.bina ^= (1u << static_cast<unsigned>(bit - 16));
        } else if (bit >= 8) {
            d.donem ^= (1u << static_cast<unsigned>(bit - 8));
        } else {
            d.bayrak ^= (1u << static_cast<unsigned>(bit));
        }
        GunlukEkle(d, "EAX Bit " + std::to_string(bit) + " degistirildi.");
        return true;
    }

    // Karnaugh hucresi tiklamasi -> A, B, C, D bayraklarini ayarla
    if (hitId >= HIT_KMAP_BASE && hitId < HIT_KMAP_BASE + 16) {
        static const int GRAY[4] = {0, 1, 3, 2};
        const int idx = hitId - HIT_KMAP_BASE;
        const int ab = GRAY[idx / 4];
        const int cd = GRAY[idx % 4];
        const std::uint32_t a = static_cast<std::uint32_t>((ab >> 1) & 1);
        const std::uint32_t b = static_cast<std::uint32_t>(ab & 1);
        const std::uint32_t cv = static_cast<std::uint32_t>((cd >> 1) & 1);
        const std::uint32_t dv = static_cast<std::uint32_t>(cd & 1);
        d.bayrak = (d.bayrak & ~0x0Fu) | (a << 0) | (b << 1) | (cv << 2) | (dv << 3);
        GunlukEkle(d, "Karnaugh hucresi secildi (A=" + std::to_string(a) +
                      ",B=" + std::to_string(b) + ",C=" + std::to_string(cv) +
                      ",D=" + std::to_string(dv) + ").");
        return true;
    }

    // 8 bayrak dugmesi
    if (hitId >= HIT_BAYRAK_BASE && hitId < HIT_BAYRAK_BASE + 8) {
        const unsigned bit = static_cast<unsigned>(hitId - HIT_BAYRAK_BASE);
        d.bayrak ^= (1u << bit);
        GunlukEkle(d, "Bayrak Bit " + std::to_string(bit) + " degistirildi.");
        return true;
    }

    switch (hitId) {
        case HIT_KAT_AZALT:     if (d.kat > 0u) --d.kat; return true;
        case HIT_KAT_ARTIR:     if (d.kat < 15u) ++d.kat; return true;
        case HIT_ACIL_AZALT:    if (d.acil > 1u) --d.acil; return true;
        case HIT_ACIL_ARTIR:    if (d.acil < 15u) ++d.acil; return true;
        case HIT_BINA_AZALT:    if (d.bina > 0u) --d.bina; return true;
        case HIT_BINA_ARTIR:    if (d.bina < 255u) ++d.bina; return true;
        case HIT_DONEM_AZALT:   if (d.donem > 0u) --d.donem; return true;
        case HIT_DONEM_ARTIR:   if (d.donem < 255u) ++d.donem; return true;
        case HIT_DBINA_AZALT:   if (d.destekciBina > 0) --d.destekciBina; return true;
        case HIT_DBINA_ARTIR:   if (d.destekciBina < 255) ++d.destekciBina; return true;
        case HIT_BEKLEME_AZALT: if (d.beklemeGunu > 0) --d.beklemeGunu; return true;
        case HIT_BEKLEME_ARTIR: if (d.beklemeGunu < 30) ++d.beklemeGunu; return true;
        case HIT_ORNEK_SIFIRLA:
            d.kat = 3u; d.acil = 12u; d.bina = 45u; d.donem = 6u; d.bayrak = 5u;
            d.destekciBina = 40; d.beklemeGunu = 3;
            GunlukEkle(d, "Referans ornek (0x3C2D0605, puan=118) yuklendi.");
            return true;
        default:
            return false;
    }
}

} // namespace gui
