#include "ekran_graf_veri.h"

#include <cstdio>
#include <limits>
#include <sstream>
#include <string>

namespace gui {

namespace {

enum Ekran3Hit : int {
    HIT_BAS_AZALT       = HIT_EKRAN3_BASE + 1,
    HIT_BAS_ARTIR       = HIT_EKRAN3_BASE + 2,
    HIT_HEDEF_AZALT     = HIT_EKRAN3_BASE + 3,
    HIT_HEDEF_ARTIR     = HIT_EKRAN3_BASE + 4,
    HIT_ENGELSIZ_TOGGLE = HIT_EKRAN3_BASE + 5,
    HIT_ALGO_TOGGLE     = HIT_EKRAN3_BASE + 6,
    HIT_DEMO_B0_B3      = HIT_EKRAN3_BASE + 7,
    HIT_DUGUM_BASE      = HIT_EKRAN3_BASE + 20 // +0..+8 -> B0..B8
};

enum Ekran4Hit : int {
    HIT_ARA_1001 = HIT_EKRAN4_BASE + 1,
    HIT_ARA_1017 = HIT_EKRAN4_BASE + 2,
    HIT_ARA_2005 = HIT_EKRAN4_BASE + 3
};

struct BinaBilgi {
    int id;
    const wchar_t* kisaAd;
    const wchar_t* tamAd;
    float nx;
    float ny;
    bool etiketUstte;
};

// Ferah, cakismasiz 9 bina yerlesimi (Sekil 3.4)
static const BinaBilgi BINALAR[9] = {
    {0, L"B0", L"Mühendislik",  0.09f, 0.36f, true},
    {1, L"B1", L"Kütüphane",    0.30f, 0.13f, true},
    {2, L"B2", L"Fen-Edebiyat", 0.56f, 0.13f, true},
    {3, L"B3", L"Lab Merkezi",  0.75f, 0.34f, true},
    {4, L"B4", L"Yemekhane",    0.39f, 0.56f, false},
    {5, L"B5", L"Sağlık Bil.",  0.20f, 0.82f, false},
    {6, L"B6", L"Öğr. İşleri",  0.50f, 0.84f, false},
    {7, L"B7", L"Yurtlar",      0.77f, 0.81f, false},
    {8, L"B8", L"Spor/Kültür",  0.90f, 0.54f, false}
};

struct HaritaKenar {
    int u;
    int v;
    int mesafe;
    bool engelsiz;
    float etiketKaydirX;
    float etiketKaydirY;
};

static const HaritaKenar KENARLAR[11] = {
    {0, 3,  90, false,  0.0f, -12.0f}, // Merdivenli kisa yol
    {0, 4, 120, true,  -16.0f, 10.0f},
    {4, 3, 140, true,   12.0f, 10.0f},
    {0, 1, 100, true,  -14.0f, -8.0f},
    {1, 2, 110, true,    0.0f, -14.0f},
    {2, 3, 130, true,   16.0f, -10.0f},
    {4, 5, 150, true,  -16.0f,  0.0f},
    {5, 6, 160, true,    0.0f,  14.0f},
    {6, 7, 170, true,    0.0f,  14.0f},
    {7, 8, 180, true,   20.0f,  6.0f},
    {3, 8, 220, true,   24.0f, -6.0f}
};

bool TumKenarDijkstra(int bas, int hedef, kampus::veri::YolSonucu& sonuc) {
    sonuc.bulundu = false;
    sonuc.yolUzunlugu = 0;
    sonuc.toplamMesafe = 0;
    if (bas < 0 || bas >= 9 || hedef < 0 || hedef >= 9) return false;

    int dist[9];
    int onceki[9];
    bool ziyaret[9];
    constexpr int INF = (std::numeric_limits<int>::max)() / 4;
    for (int i = 0; i < 9; ++i) {
        dist[i] = INF; onceki[i] = -1; ziyaret[i] = false;
    }
    dist[bas] = 0;

    for (int step = 0; step < 9; ++step) {
        int u = -1;
        int enKucuk = INF;
        for (int i = 0; i < 9; ++i) {
            if (!ziyaret[i] && dist[i] < enKucuk) { enKucuk = dist[i]; u = i; }
        }
        if (u == -1) break;
        ziyaret[u] = true;
        if (u == hedef) break;

        for (const HaritaKenar& k : KENARLAR) {
            int komsu = (k.u == u) ? k.v : ((k.v == u) ? k.u : -1);
            if (komsu != -1 && !ziyaret[komsu] && dist[u] + k.mesafe < dist[komsu]) {
                dist[komsu] = dist[u] + k.mesafe;
                onceki[komsu] = u;
            }
        }
    }
    if (dist[hedef] >= INF) return false;

    int ters[9];
    int len = 0;
    for (int cur = hedef; cur != -1 && len < 9; cur = onceki[cur]) ters[len++] = cur;
    for (int i = 0; i < len; ++i) sonuc.yol[i] = ters[len - 1 - i];
    sonuc.yolUzunlugu = len;
    sonuc.toplamMesafe = dist[hedef];
    sonuc.bulundu = true;
    return true;
}

bool KenarRotadaMi(const kampus::veri::YolSonucu& yol, int u, int v) {
    if (!yol.bulundu || yol.yolUzunlugu < 2) return false;
    for (int i = 0; i + 1 < yol.yolUzunlugu; ++i) {
        const int a = yol.yol[i];
        const int b = yol.yol[i + 1];
        if ((a == u && b == v) || (a == v && b == u)) return true;
    }
    return false;
}

std::wstring Hex32W(std::uint32_t v) {
    char buf[16]{};
    std::snprintf(buf, sizeof(buf), "0x%08X", v);
    return Utf8ToWide(buf);
}

std::wstring RotaOzetW(const kampus::veri::YolSonucu& y) {
    if (!y.bulundu) return L"Rota yok";
    std::wostringstream os;
    for (int i = 0; i < y.yolUzunlugu; ++i) {
        os << L"B" << y.yol[i];
        if (i + 1 < y.yolUzunlugu) os << L" → ";
    }
    return os.str();
}

void EkranHaritaCiz(D2dCizici& c,
                    const TemaPaleti& tema,
                    const GuiDurum& d,
                    D2D1_RECT_F alan,
                    HitListesi& hitler) {
    const float pad = 20.0f;
    const float x0 = alan.left + pad;
    const float y0 = alan.top + pad;
    const float w0 = (alan.right - alan.left) - 2.0f * pad;
    const float h0 = (alan.bottom - alan.top) - 2.0f * pad;

    c.Yazi(L"Kampüs Haritası (Şekil 3.4 — 9 Bina) & Engelsiz Rota Planlayıcı",
           D2D1::RectF(x0, y0, x0 + w0, y0 + 28.0f), c.baslik20, tema.yaziAna);

    // Ust kontrol cubugu
    const float barY = y0 + 36.0f;
    const float barH = 44.0f;
    c.Kutu(D2D1::RectF(x0, barY, x0 + w0, barY + barH), 8.0f, tema.yuzey1, tema.kenarlik, 1.0f);

    float cx = x0 + 12.0f;
    const float by = barY + 7.0f;
    const float bh = 30.0f;

    c.Yazi(L"Başlangıç:", D2D1::RectF(cx, by, cx + 70.0f, by + bh), c.govde12Kalin, tema.yaziIkincil);
    cx += 72.0f;
    c.TintButon(D2D1::RectF(cx, by, cx + 28.0f, by + bh), L"-", tema.mavi, false, hitler.HoverMi(HIT_BAS_AZALT), hitler, HIT_BAS_AZALT, true);
    cx += 32.0f;
    c.Kutu(D2D1::RectF(cx, by, cx + 42.0f, by + bh), 5.0f, AlfaIle(tema.yesil, 0.16f), AlfaIle(tema.yesil, 0.75f), 1.1f);
    c.Yazi(BINALAR[d.baslangicBina % 9].kisaAd, D2D1::RectF(cx, by, cx + 42.0f, by + bh),
           c.mono12, tema.yesil, DWRITE_TEXT_ALIGNMENT_CENTER);
    cx += 46.0f;
    c.TintButon(D2D1::RectF(cx, by, cx + 28.0f, by + bh), L"+", tema.mavi, false, hitler.HoverMi(HIT_BAS_ARTIR), hitler, HIT_BAS_ARTIR, true);
    cx += 42.0f;

    c.Yazi(L"Hedef:", D2D1::RectF(cx, by, cx + 46.0f, by + bh), c.govde12Kalin, tema.yaziIkincil);
    cx += 48.0f;
    c.TintButon(D2D1::RectF(cx, by, cx + 28.0f, by + bh), L"-", tema.mavi, false, hitler.HoverMi(HIT_HEDEF_AZALT), hitler, HIT_HEDEF_AZALT, true);
    cx += 32.0f;
    c.Kutu(D2D1::RectF(cx, by, cx + 42.0f, by + bh), 5.0f, AlfaIle(tema.amber, 0.16f), AlfaIle(tema.amber, 0.75f), 1.1f);
    c.Yazi(BINALAR[d.hedefBina % 9].kisaAd, D2D1::RectF(cx, by, cx + 42.0f, by + bh),
           c.mono12, tema.amber, DWRITE_TEXT_ALIGNMENT_CENTER);
    cx += 46.0f;
    c.TintButon(D2D1::RectF(cx, by, cx + 28.0f, by + bh), L"+", tema.mavi, false, hitler.HoverMi(HIT_HEDEF_ARTIR), hitler, HIT_HEDEF_ARTIR, true);
    cx += 42.0f;

    c.TintButon(D2D1::RectF(cx, by, cx + 186.0f, by + bh),
                d.sadeceEngelsiz ? L"Sadece Engelsiz: AÇIK" : L"Sadece Engelsiz: KAPALI",
                tema.yesil, d.sadeceEngelsiz, hitler.HoverMi(HIT_ENGELSIZ_TOGGLE), hitler, HIT_ENGELSIZ_TOGGLE);
    cx += 194.0f;

    c.TintButon(D2D1::RectF(cx, by, cx + 150.0f, by + bh),
                d.bfsModu ? L"Algoritma: BFS" : L"Algoritma: Dijkstra",
                tema.mavi, true, hitler.HoverMi(HIT_ALGO_TOGGLE), hitler, HIT_ALGO_TOGGLE);
    cx += 158.0f;

    c.TintButon(D2D1::RectF(cx, by, cx + 148.0f, by + bh),
                L"B0 → B3 Demo", tema.mor, false, hitler.HoverMi(HIT_DEMO_B0_B3), hitler, HIT_DEMO_B0_B3);

    // Aktif rota + kiyaslama rotalari
    kampus::veri::YolSonucu aktifYol{};
    kampus::veri::YolSonucu normalYol{};
    kampus::veri::YolSonucu engelsizYol{};
    TumKenarDijkstra(d.baslangicBina, d.hedefBina, normalYol);
    d.kampusGrafi.engelsizDijkstra(d.baslangicBina, d.hedefBina, engelsizYol);

    if (d.bfsModu) {
        d.kampusGrafi.bfs(d.baslangicBina, d.hedefBina, aktifYol, d.sadeceEngelsiz);
    } else if (d.sadeceEngelsiz) {
        aktifYol = engelsizYol;
    } else {
        aktifYol = normalYol;
    }

    const float icY = barY + barH + 16.0f;
    const float icH = (y0 + h0) - icY;
    const float sagW = 310.0f;
    const float haritaW = w0 - sagW - 16.0f;

    // Harita Tuvali + Mimari DotGrid
    const D2D1_RECT_F haritaKart = D2D1::RectF(x0, icY, x0 + haritaW, icY + icH);
    c.Kutu(haritaKart, 10.0f, tema.yuzey1, tema.kenarlik, 1.0f);
    c.DotGrid(D2D1::RectF(haritaKart.left + 8.0f, haritaKart.top + 8.0f,
                          haritaKart.right - 8.0f, haritaKart.bottom - 34.0f),
              22.0f, AlfaIle(tema.kenarlik, tema.koyuMu ? 0.55f : 0.65f));

    D2D1_POINT_2F pos[9];
    const float mapPadX = 62.0f;
    const float mapPadY = 58.0f;
    for (int i = 0; i < 9; ++i) {
        pos[i] = D2D1::Point2F(
            haritaKart.left + mapPadX + BINALAR[i].nx * ((haritaKart.right - haritaKart.left) - 2.0f * mapPadX),
            haritaKart.top  + mapPadY + BINALAR[i].ny * ((haritaKart.bottom - haritaKart.top - 28.0f) - 2.0f * mapPadY));
    }

    // Kenarlar + kontrollu glow
    for (const HaritaKenar& k : KENARLAR) {
        const bool rotada = KenarRotadaMi(aktifYol, k.u, k.v);
        const D2D1_COLOR_F anaRenk = rotada
            ? (d.sadeceEngelsiz ? tema.yesil : tema.amber)
            : (k.engelsiz ? tema.kenarlikVurgu : AlfaIle(tema.kirmizi, 0.70f));

        if (rotada) {
            // Kontrollu cift katmanli parlama (glow)
            c.Cizgi(pos[k.u].x, pos[k.u].y, pos[k.v].x, pos[k.v].y, AlfaIle(anaRenk, 0.24f), 9.5f);
            if (k.engelsiz) {
                c.Cizgi(pos[k.u].x, pos[k.u].y, pos[k.v].x, pos[k.v].y, anaRenk, 3.2f);
            } else {
                c.KesikliCizgi(pos[k.u].x, pos[k.u].y, pos[k.v].x, pos[k.v].y, anaRenk, 3.2f);
            }
        } else {
            if (k.engelsiz) {
                c.Cizgi(pos[k.u].x, pos[k.u].y, pos[k.v].x, pos[k.v].y, anaRenk, 1.8f);
            } else {
                c.KesikliCizgi(pos[k.u].x, pos[k.u].y, pos[k.v].x, pos[k.v].y, anaRenk, 2.0f);
            }
        }

        // Mesafe + [E]/[M] etiket hapi (kaydirma ile sifir cakisma)
        const float mx = (pos[k.u].x + pos[k.v].x) * 0.5f + k.etiketKaydirX;
        const float my = (pos[k.u].y + pos[k.v].y) * 0.5f + k.etiketKaydirY;
        const D2D1_RECT_F hap = D2D1::RectF(mx - 33.0f, my - 10.0f, mx + 33.0f, my + 10.0f);
        c.Kutu(hap, 5.0f, tema.yuzey2, rotada ? anaRenk : tema.kenarlik, rotada ? 1.2f : 0.8f);
        const std::wstring etiket = std::to_wstring(k.mesafe) + L"m " + (k.engelsiz ? L"[E]" : L"[M]");
        c.Yazi(etiket, hap, c.mono11, rotada ? anaRenk : (k.engelsiz ? tema.yaziIkincil : tema.kirmizi),
               DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
    }

    // 9 Bina Dugumu
    const float r = 23.0f;
    for (int i = 0; i < 9; ++i) {
        const bool basMi = (i == d.baslangicBina);
        const bool hedMi = (i == d.hedefBina);
        const int nid = HIT_DUGUM_BASE + i;
        const bool hover = hitler.HoverMi(nid);

        const D2D1_COLOR_F vurgu = basMi ? tema.yesil : (hedMi ? tema.amber : tema.mavi);
        if (basMi || hedMi || hover) {
            c.Daire(pos[i].x, pos[i].y, r + 5.0f, AlfaIle(vurgu, 0.16f), AlfaIle(vurgu, 0.0f), 0.0f);
        }
        // Opak zemin: rota cizgisinin dugum metninin arkasindan gecmesini engeller
        c.Daire(pos[i].x, pos[i].y, r, tema.yuzey1, AlfaIle(vurgu, 0.0f), 0.0f);
        const D2D1_COLOR_F dolgu = (basMi || hedMi) ? AlfaIle(vurgu, 0.24f) : tema.yuzey2;
        c.Daire(pos[i].x, pos[i].y, r, dolgu, vurgu, (basMi || hedMi || hover) ? 2.4f : 1.5f);

        c.Yazi(BINALAR[i].kisaAd,
               D2D1::RectF(pos[i].x - r, pos[i].y - r, pos[i].x + r, pos[i].y + r),
               c.mono12, (basMi || hedMi) ? vurgu : tema.yaziAna,
               DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER);

        const float ly = BINALAR[i].etiketUstte ? (pos[i].y - r - 20.0f) : (pos[i].y + r + 4.0f);
        c.Yazi(BINALAR[i].tamAd,
               D2D1::RectF(pos[i].x - 58.0f, ly, pos[i].x + 58.0f, ly + 18.0f),
               c.govde12Kalin, tema.yaziIkincil, DWRITE_TEXT_ALIGNMENT_CENTER);

        hitler.Ekle(D2D1::RectF(pos[i].x - r, pos[i].y - r, pos[i].x + r, pos[i].y + r), nid);
    }

    // Alt ipucu seridi
    c.Yazi(L"Düz: Engelsiz [E]  |  Kesikli kırmızı: Merdivenli [M]  |  Sol tık: Başlangıç  •  Sağ tık: Hedef",
           D2D1::RectF(haritaKart.left + 14.0f, haritaKart.bottom - 26.0f,
                       haritaKart.right - 14.0f, haritaKart.bottom - 6.0f),
           c.mono11, tema.yaziIkincil);

    // SAG PANEL: Kompakt Rota Kiyas Karti + Durak Listesi
    const float sagX = haritaKart.right + 16.0f;
    c.Kutu(D2D1::RectF(sagX, icY, sagX + sagW, icY + icH), 10.0f, tema.yuzey1, tema.kenarlik, 1.0f);

    c.Yazi(L"Rota Kıyaslama & Duraklar",
           D2D1::RectF(sagX + 16.0f, icY + 14.0f, sagX + sagW - 16.0f, icY + 36.0f),
           c.altBaslik15, tema.yaziAna);

    // Yan yana kiyas kutulari: Normal vs Engelsiz
    const float kiyasY = icY + 46.0f;
    const float kiyasH = 88.0f;
    const float kHalfW = (sagW - 42.0f) * 0.5f;

    const D2D1_RECT_F normKutu = D2D1::RectF(sagX + 16.0f, kiyasY, sagX + 16.0f + kHalfW, kiyasY + kiyasH);
    c.Kutu(normKutu, 8.0f, AlfaIle(tema.amber, d.sadeceEngelsiz ? 0.06f : 0.16f),
           d.sadeceEngelsiz ? tema.kenarlik : AlfaIle(tema.amber, 0.75f), 1.2f);
    c.Yazi(L"Normal (Merdivenli)", D2D1::RectF(normKutu.left + 6.0f, normKutu.top + 8.0f, normKutu.right - 6.0f, normKutu.top + 24.0f),
           c.mono11, tema.yaziIkincil, DWRITE_TEXT_ALIGNMENT_CENTER);
    c.Yazi(normalYol.bulundu ? (std::to_wstring(normalYol.toplamMesafe) + L" m") : L"—",
           D2D1::RectF(normKutu.left + 6.0f, normKutu.top + 28.0f, normKutu.right - 6.0f, normKutu.top + 56.0f),
           c.baslik20, tema.amber, DWRITE_TEXT_ALIGNMENT_CENTER);
    c.Yazi(RotaOzetW(normalYol), D2D1::RectF(normKutu.left + 6.0f, normKutu.bottom - 24.0f, normKutu.right - 6.0f, normKutu.bottom - 6.0f),
           c.mono11, tema.yaziIkincil, DWRITE_TEXT_ALIGNMENT_CENTER);

    const D2D1_RECT_F engKutu = D2D1::RectF(normKutu.right + 10.0f, kiyasY, sagX + sagW - 16.0f, kiyasY + kiyasH);
    c.Kutu(engKutu, 8.0f, AlfaIle(tema.yesil, d.sadeceEngelsiz ? 0.16f : 0.06f),
           d.sadeceEngelsiz ? AlfaIle(tema.yesil, 0.75f) : tema.kenarlik, 1.2f);
    c.Yazi(L"Engelsiz (Rampa)", D2D1::RectF(engKutu.left + 6.0f, engKutu.top + 8.0f, engKutu.right - 6.0f, engKutu.top + 24.0f),
           c.mono11, tema.yaziIkincil, DWRITE_TEXT_ALIGNMENT_CENTER);
    c.Yazi(engelsizYol.bulundu ? (std::to_wstring(engelsizYol.toplamMesafe) + L" m") : L"—",
           D2D1::RectF(engKutu.left + 6.0f, engKutu.top + 28.0f, engKutu.right - 6.0f, engKutu.top + 56.0f),
           c.baslik20, tema.yesil, DWRITE_TEXT_ALIGNMENT_CENTER);
    c.Yazi(RotaOzetW(engelsizYol), D2D1::RectF(engKutu.left + 6.0f, engKutu.bottom - 24.0f, engKutu.right - 6.0f, engKutu.bottom - 6.0f),
           c.mono11, tema.yaziIkincil, DWRITE_TEXT_ALIGNMENT_CENTER);

    // Aktif mod etiketi + durak listesi
    const std::wstring modBaslik = std::wstring(L"Aktif: ") +
        (d.bfsModu ? L"BFS" : L"Dijkstra") +
        (d.sadeceEngelsiz ? L" (Engelsiz)" : L" (Tüm Yollar)") +
        (aktifYol.bulundu ? (L" • " + std::to_wstring(aktifYol.toplamMesafe) + L" m") : L" • Yok");
    c.Yazi(modBaslik,
           D2D1::RectF(sagX + 16.0f, kiyasY + kiyasH + 16.0f, sagX + sagW - 16.0f, kiyasY + kiyasH + 38.0f),
           c.govde12Kalin, tema.mavi);

    float dy = kiyasY + kiyasH + 46.0f;
    if (aktifYol.bulundu) {
        for (int i = 0; i < aktifYol.yolUzunlugu && dy + 32.0f < icY + icH - 12.0f; ++i) {
            const int b = aktifYol.yol[i];
            const bool uc = (i == 0 || i == aktifYol.yolUzunlugu - 1);
            const D2D1_RECT_F dr = D2D1::RectF(sagX + 16.0f, dy, sagX + sagW - 16.0f, dy + 28.0f);
            c.Kutu(dr, 6.0f, tema.yuzey2, uc ? tema.mavi : tema.kenarlik, uc ? 1.1f : 0.8f);
            const std::wstring adimStr = std::to_wstring(i + 1) + L". " +
                                         BINALAR[b].kisaAd + L" — " + BINALAR[b].tamAd;
            c.Yazi(adimStr, D2D1::RectF(dr.left + 10.0f, dr.top, dr.right - 10.0f, dr.bottom),
                   c.govde13, uc ? tema.yaziAna : tema.yaziIkincil);
            dy += 34.0f;
        }
    } else {
        c.Yazi(L"Seçilen kriterlerle ulaşılabilir rota yok.",
               D2D1::RectF(sagX + 16.0f, dy, sagX + sagW - 16.0f, dy + 36.0f),
               c.govde13, tema.kirmizi, DWRITE_TEXT_ALIGNMENT_LEADING, DWRITE_PARAGRAPH_ALIGNMENT_CENTER, true);
    }
}

void EkranVeriL1Ciz(D2dCizici& c,
                    const TemaPaleti& tema,
                    const GuiDurum& d,
                    D2D1_RECT_F alan,
                    HitListesi& hitler) {
    const float pad = 20.0f;
    const float x0 = alan.left + pad;
    const float y0 = alan.top + pad;
    const float w0 = (alan.right - alan.left) - 2.0f * pad;
    const float h0 = (alan.bottom - alan.top) - 2.0f * pad;

    c.Yazi(L"L1 Ön Bellek (Direct-Mapped) & Canlı Bellek İçi Veri Yapıları",
           D2D1::RectF(x0, y0, x0 + w0, y0 + 28.0f), c.baslik20, tema.yaziAna);

    const float icY = y0 + 38.0f;
    const float icH = (y0 + h0) - icY;
    const float solW = w0 * 0.54f;
    const float sagX = x0 + solW + 16.0f;
    const float sagW = w0 - solW - 16.0f;

    // SOL KART: [Etiket | Indeks] Bit Ayristirma + Hizli Test + 16 Satir L1 Tablosu
    c.Kutu(D2D1::RectF(x0, icY, x0 + solW, icY + icH), 10.0f, tema.yuzey1, tema.kenarlik, 1.0f);

    // [Etiket | Indeks] canli bit ayristirma seridi
    const std::uint32_t etiketVal = d.sonArananOgr >> 4u;
    const std::uint32_t indeksVal = d.sonArananOgr & 0x0Fu;
    const float seritY = icY + 12.0f;
    const float seritH = 38.0f;
    const float solIcW = solW - 32.0f;
    const float idKutuW = solIcW * 0.28f;
    const float etKutuW = solIcW * 0.40f;
    const float inKutuW = solIcW - idKutuW - etKutuW - 12.0f;

    c.Kutu(D2D1::RectF(x0 + 16.0f, seritY, x0 + 16.0f + idKutuW, seritY + seritH),
           6.0f, tema.yuzey2, tema.kenarlik, 1.0f);
    c.Yazi(L"ID #" + std::to_wstring(d.sonArananOgr),
           D2D1::RectF(x0 + 16.0f, seritY, x0 + 16.0f + idKutuW, seritY + seritH),
           c.mono12, tema.yaziAna, DWRITE_TEXT_ALIGNMENT_CENTER);

    const float etX = x0 + 22.0f + idKutuW;
    c.Kutu(D2D1::RectF(etX, seritY, etX + etKutuW, seritY + seritH),
           6.0f, AlfaIle(tema.mavi, 0.14f), AlfaIle(tema.mavi, 0.65f), 1.0f);
    c.Yazi(L"Etiket (>> 4) = " + std::to_wstring(etiketVal),
           D2D1::RectF(etX, seritY, etX + etKutuW, seritY + seritH),
           c.mono12, tema.mavi, DWRITE_TEXT_ALIGNMENT_CENTER);

    const float inX = etX + etKutuW + 6.0f;
    c.Kutu(D2D1::RectF(inX, seritY, inX + inKutuW, seritY + seritH),
           6.0f, AlfaIle(tema.turkuaz, 0.14f), AlfaIle(tema.turkuaz, 0.65f), 1.0f);
    c.Yazi(L"İndeks (& 0xF) = " + std::to_wstring(indeksVal),
           D2D1::RectF(inX, seritY, inX + inKutuW, seritY + seritH),
           c.mono12, tema.turkuaz, DWRITE_TEXT_ALIGNMENT_CENTER);

    // 3 Hizli L1 test butonu
    const float btnY = seritY + seritH + 10.0f;
    const float btnW = (solIcW - 16.0f) / 3.0f;
    c.TintButon(D2D1::RectF(x0 + 16.0f, btnY, x0 + 16.0f + btnW, btnY + 30.0f),
                L"1001 Ara (Satır 9)", tema.mavi, d.sonArananOgr == 1001u,
                hitler.HoverMi(HIT_ARA_1001), hitler, HIT_ARA_1001);
    c.TintButon(D2D1::RectF(x0 + 24.0f + btnW, btnY, x0 + 24.0f + 2.0f * btnW, btnY + 30.0f),
                L"1017 Çakışma (Satır 9)", tema.amber, d.sonArananOgr == 1017u,
                hitler.HoverMi(HIT_ARA_1017), hitler, HIT_ARA_1017);
    c.TintButon(D2D1::RectF(x0 + 32.0f + 2.0f * btnW, btnY, x0 + 32.0f + 3.0f * btnW, btnY + 30.0f),
                L"2005 Ara (Satır 5)", tema.yesil, d.sonArananOgr == 2005u,
                hitler.HoverMi(HIT_ARA_2005), hitler, HIT_ARA_2005);

    // P0-2 KESIN COZUM: HitOrani() [0.0..1.0] doner -> * 100.0 yuzde, dogrudan bar orani!
    const auto& l1 = d.sistem.OnBellek();
    const double hitOran01 = (std::min)(1.0, (std::max)(0.0, l1.HitOrani()));
    const double hitYuzde = hitOran01 * 100.0;
    char oranBuf[96]{};
    std::snprintf(oranBuf, sizeof(oranBuf), "Hit: %u   |   Miss: %u   |   Hit Oranı: %%%.1f",
                  l1.HitSayisi(), l1.MissSayisi(), hitYuzde);
    c.Yazi(Utf8ToWide(oranBuf),
           D2D1::RectF(x0 + 16.0f, btnY + 38.0f, x0 + solW - 16.0f, btnY + 58.0f),
           c.mono12, tema.yesil);

    const D2D1_RECT_F barArka = D2D1::RectF(x0 + 16.0f, btnY + 62.0f, x0 + solW - 16.0f, btnY + 72.0f);
    c.Kutu(barArka, 5.0f, tema.yuzey2, tema.kenarlik, 0.8f);
    const float dolulukW = static_cast<float>(hitOran01) * (barArka.right - barArka.left);
    if (dolulukW > 2.0f) {
        c.Kutu(D2D1::RectF(barArka.left, barArka.top, barArka.left + dolulukW, barArka.bottom),
               5.0f, tema.yesil, AlfaIle(tema.yesil, 0.0f), 0.0f);
    }

    if (!d.l1DurumMesaji.empty()) {
        c.Yazi(Utf8ToWide(d.l1DurumMesaji),
               D2D1::RectF(x0 + 16.0f, btnY + 76.0f, x0 + solW - 16.0f, btnY + 96.0f),
               c.mono11, tema.yaziIkincil);
    }

    // 16 Satirlik L1 Tablosu
    const float tabloY = btnY + 100.0f;
    const float tabloH = (icY + icH - 12.0f) - tabloY;
    const float rowH = (std::min)(27.0f, tabloH / 17.0f);

    c.Yazi(L"Satır    Geçerli    Etiket      Veri (Paket32)",
           D2D1::RectF(x0 + 22.0f, tabloY, x0 + solW - 22.0f, tabloY + rowH),
           c.mono11, tema.yaziSoluk);

    for (std::uint32_t i = 0u; i < 16u; ++i) {
        const auto& s = l1.SatirAl(i);
        const float ry = tabloY + (static_cast<float>(i) + 1.0f) * rowH;
        const bool secili = (i == indeksVal);
        const D2D1_RECT_F rr = D2D1::RectF(x0 + 16.0f, ry, x0 + solW - 16.0f, ry + rowH - 2.0f);
        c.Kutu(rr, 4.0f,
               secili ? AlfaIle(tema.turkuaz, 0.16f) : (s.gecerli ? tema.yuzey2 : tema.tuval),
               secili ? AlfaIle(tema.turkuaz, 0.80f) : tema.kenarlik,
               secili ? 1.2f : 0.6f);

        char satirBuf[96]{};
        std::snprintf(satirBuf, sizeof(satirBuf), " %2u        %s      %4u        %s",
                      i, s.gecerli ? "EVET" : " -- ",
                      s.gecerli ? s.etiket : 0u,
                      s.gecerli ? "" : "-");
        std::wstring satirW = Utf8ToWide(satirBuf);
        if (s.gecerli) satirW += Hex32W(s.veri);
        c.Yazi(satirW, D2D1::RectF(rr.left + 8.0f, rr.top, rr.right - 8.0f, rr.bottom),
               c.mono11, secili ? tema.turkuaz : (s.gecerli ? tema.yaziAna : tema.yaziSoluk));
    }

    // SAG UST KART: BST vs AVL (Canli yukseklik + gercek oran + dengeli sema)
    const float bstH = icH * 0.47f;
    c.Kutu(D2D1::RectF(sagX, icY, sagX + sagW, icY + bstH), 10.0f, tema.yuzey1, tema.kenarlik, 1.0f);

    c.Yazi(L"BST vs AVL Dengesi (1..100 Sıralı Ekleme)",
           D2D1::RectF(sagX + 16.0f, icY + 12.0f, sagX + sagW - 16.0f, icY + 34.0f),
           c.altBaslik15, tema.yaziAna);

    const float barX = sagX + 16.0f;
    const float maxBarW = sagW - 120.0f;
    const int maksYuk = (std::max)(1, (std::max)(d.bstYukseklik, d.avlYukseklik));
    const float bstW = maxBarW * (static_cast<float>(d.bstYukseklik) / static_cast<float>(maksYuk));
    const float avlW = (std::max)(18.0f, maxBarW * (static_cast<float>(d.avlYukseklik) / static_cast<float>(maksYuk)));

    c.Yazi(L"BST: " + std::to_wstring(d.bstYukseklik),
           D2D1::RectF(barX, icY + 42.0f, barX + 80.0f, icY + 64.0f), c.mono12, tema.kirmizi);
    c.Kutu(D2D1::RectF(barX + 84.0f, icY + 44.0f, barX + 84.0f + bstW, icY + 62.0f),
           5.0f, AlfaIle(tema.kirmizi, 0.25f), AlfaIle(tema.kirmizi, 0.85f), 1.1f);

    c.Yazi(L"AVL: " + std::to_wstring(d.avlYukseklik),
           D2D1::RectF(barX, icY + 70.0f, barX + 80.0f, icY + 92.0f), c.mono12, tema.yesil);
    c.Kutu(D2D1::RectF(barX + 84.0f, icY + 72.0f, barX + 84.0f + avlW, icY + 90.0f),
           5.0f, AlfaIle(tema.yesil, 0.28f), AlfaIle(tema.yesil, 0.85f), 1.1f);

    const double oran = (d.avlYukseklik > 0)
        ? (static_cast<double>(d.bstYukseklik) / static_cast<double>(d.avlYukseklik)) : 0.0;
    char oranMetin[48]{};
    std::snprintf(oranMetin, sizeof(oranMetin), "%.1fx daha sığ (O(log N))", oran);
    c.Yazi(Utf8ToWide(oranMetin),
           D2D1::RectF(barX + 92.0f + avlW, icY + 70.0f, sagX + sagW - 16.0f, icY + 92.0f),
           c.mono11, tema.yaziIkincil);

    // Temiz dengeli AVL ornek semasi
    const float treeTop = icY + 118.0f;
    const float midX = sagX + sagW * 0.5f;
    const float dx1 = sagW * 0.22f;
    const float dx2 = sagW * 0.11f;
    const float dy = (std::min)(48.0f, (bstH - 144.0f) * 0.5f);
    const D2D1_POINT_2F pts[7] = {
        {midX, treeTop},
        {midX - dx1, treeTop + dy}, {midX + dx1, treeTop + dy},
        {midX - dx1 - dx2, treeTop + 2.0f * dy}, {midX - dx1 + dx2, treeTop + 2.0f * dy},
        {midX + dx1 - dx2, treeTop + 2.0f * dy}, {midX + dx1 + dx2, treeTop + 2.0f * dy}
    };
    static const wchar_t* const AVL_VALS[7] = {L"50", L"25", L"75", L"12", L"37", L"62", L"88"};
    c.Cizgi(pts[0].x, pts[0].y, pts[1].x, pts[1].y, tema.kenarlikVurgu, 1.5f);
    c.Cizgi(pts[0].x, pts[0].y, pts[2].x, pts[2].y, tema.kenarlikVurgu, 1.5f);
    c.Cizgi(pts[1].x, pts[1].y, pts[3].x, pts[3].y, tema.kenarlikVurgu, 1.5f);
    c.Cizgi(pts[1].x, pts[1].y, pts[4].x, pts[4].y, tema.kenarlikVurgu, 1.5f);
    c.Cizgi(pts[2].x, pts[2].y, pts[5].x, pts[5].y, tema.kenarlikVurgu, 1.5f);
    c.Cizgi(pts[2].x, pts[2].y, pts[6].x, pts[6].y, tema.kenarlikVurgu, 1.5f);

    for (int i = 0; i < 7; ++i) {
        c.Daire(pts[i].x, pts[i].y, 15.0f,
                i == 0 ? AlfaIle(tema.yesil, 0.25f) : tema.yuzey2,
                tema.yesil, i == 0 ? 1.8f : 1.2f);
        c.Yazi(AVL_VALS[i],
               D2D1::RectF(pts[i].x - 15.0f, pts[i].y - 15.0f, pts[i].x + 15.0f, pts[i].y + 15.0f),
               c.mono11, i == 0 ? tema.yesil : tema.yaziAna,
               DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
    }

    // SAG ALT KART: P0-8 KESIN COZUM — Canli Max-Heap & Hash Tablosu Metrikleri
    const float altY = icY + bstH + 14.0f;
    const float altH = icH - bstH - 14.0f;
    c.Kutu(D2D1::RectF(sagX, altY, sagX + sagW, altY + altH), 10.0f, tema.yuzey1, tema.kenarlik, 1.0f);

    c.Yazi(L"Canlı Max-Heap Kuyruğu & Hash Özeti",
           D2D1::RectF(sagX + 16.0f, altY + 12.0f, sagX + sagW - 16.0f, altY + 34.0f),
           c.altBaslik15, tema.yaziAna);

    const auto& say = d.sistem.Sayaclar();
    std::wostringstream ozet;
    ozet << L"Talep: " << d.canliTalepSayisi
         << L"  |  Eşleşen: " << say.toplamEslesme
         << L"  |  Undo: " << d.sistem.UndoDerinligi();
    c.Yazi(ozet.str(),
           D2D1::RectF(sagX + 16.0f, altY + 38.0f, sagX + sagW - 16.0f, altY + 58.0f),
           c.mono12, tema.mavi);

    float hy = altY + 64.0f;
    const std::size_t gosterAdet = (std::min)(d.canliHeapOgeleri.size(), static_cast<std::size_t>(4u));
    for (std::size_t i = 0u; i < gosterAdet; ++i) {
        const D2D1_RECT_F hr = D2D1::RectF(sagX + 16.0f, hy, sagX + sagW - 16.0f, hy + 26.0f);
        const bool ilk = (i == 0u);
        c.Kutu(hr, 5.0f, ilk ? AlfaIle(tema.amber, 0.14f) : tema.yuzey2,
               ilk ? AlfaIle(tema.amber, 0.70f) : tema.kenarlik, ilk ? 1.1f : 0.7f);
        std::wostringstream hs;
        hs << L"#" << (i + 1u) << L"  Talep ID=" << d.canliHeapOgeleri[i].second
           << L"   |   Öncelik: " << d.canliHeapOgeleri[i].first;
        c.Yazi(hs.str(), D2D1::RectF(hr.left + 10.0f, hr.top, hr.right - 10.0f, hr.bottom),
               c.mono11, ilk ? tema.amber : tema.yaziAna);
        hy += 30.0f;
    }
    if (gosterAdet == 0u) {
        c.Yazi(L"Kuyrukta bekleyen canlı talep yok.",
               D2D1::RectF(sagX + 16.0f, hy, sagX + sagW - 16.0f, hy + 24.0f),
               c.govde13, tema.yaziIkincil);
    }

    // Hash Tablosu kutusu (2 temiz satir, sifir tasma)
    const D2D1_RECT_F hashKutu = D2D1::RectF(sagX + 16.0f, altY + altH - 58.0f,
                                             sagX + sagW - 16.0f, altY + altH - 12.0f);
    c.Kutu(hashKutu, 6.0f, tema.yuzey2, tema.kenarlik, 0.9f);
    char hashSatir1[96]{};
    std::snprintf(hashSatir1, sizeof(hashSatir1), "Hash (N=%zu asal): %zu profil  |  Yük: %%%.1f",
                  d.canliHashKova, d.canliProfilSayisi, d.canliHashYuk * 100.0);
    c.Yazi(Utf8ToWide(hashSatir1),
           D2D1::RectF(hashKutu.left + 10.0f, hashKutu.top + 4.0f, hashKutu.right - 10.0f, hashKutu.top + 22.0f),
           c.mono11, tema.yaziAna);
    c.Yazi(L"Zincirleme örneği: 1001 % 101 == 1102 % 101 == 92  →  O(1)",
           D2D1::RectF(hashKutu.left + 10.0f, hashKutu.top + 24.0f, hashKutu.right - 10.0f, hashKutu.bottom - 4.0f),
           c.mono11, tema.yaziIkincil);
}

} // namespace

void EkranGrafVeriCiz(D2dCizici& c,
                      const TemaPaleti& tema,
                      const GuiDurum& d,
                      D2D1_RECT_F alan,
                      HitListesi& hitler) {
    if (d.aktifEkran == 2) {
        EkranHaritaCiz(c, tema, d, alan, hitler);
    } else {
        EkranVeriL1Ciz(c, tema, d, alan, hitler);
    }
}

bool EkranGrafVeriTikla(GuiDurum& d, int hitId, bool sagTik) {
    // Ekran 3: Sol tik = Baslangic Bina, Sag tik = Hedef Bina
    if (hitId >= HIT_DUGUM_BASE && hitId < HIT_DUGUM_BASE + 9) {
        const int secilen = hitId - HIT_DUGUM_BASE;
        if (sagTik) {
            if (secilen != d.baslangicBina) {
                d.hedefBina = secilen;
                GunlukEkle(d, "Hedef bina B" + std::to_string(secilen) + " secildi (sag tik).");
            }
        } else {
            if (secilen != d.hedefBina) {
                d.baslangicBina = secilen;
                GunlukEkle(d, "Baslangic bina B" + std::to_string(secilen) + " secildi (sol tik).");
            }
        }
        return true;
    }

    switch (hitId) {
        case HIT_BAS_AZALT:
            d.baslangicBina = (d.baslangicBina + 8) % 9;
            return true;
        case HIT_BAS_ARTIR:
            d.baslangicBina = (d.baslangicBina + 1) % 9;
            return true;
        case HIT_HEDEF_AZALT:
            d.hedefBina = (d.hedefBina + 8) % 9;
            return true;
        case HIT_HEDEF_ARTIR:
            d.hedefBina = (d.hedefBina + 1) % 9;
            return true;
        case HIT_ENGELSIZ_TOGGLE:
            d.sadeceEngelsiz = !d.sadeceEngelsiz;
            GunlukEkle(d, d.sadeceEngelsiz
                ? "Sadece engelsiz [E] rota modu acildi."
                : "Tum yollar (merdivenli dahil) acildi.");
            return true;
        case HIT_ALGO_TOGGLE:
            d.bfsModu = !d.bfsModu;
            GunlukEkle(d, d.bfsModu ? "Algoritma: BFS" : "Algoritma: Dijkstra");
            return true;
        case HIT_DEMO_B0_B3:
            d.baslangicBina = 0;
            d.hedefBina = 3;
            d.bfsModu = false;
            d.sadeceEngelsiz = !d.sadeceEngelsiz;
            GunlukEkle(d, d.sadeceEngelsiz
                ? "B0->B3 Engelsiz: B0->B4->B3 (260m)."
                : "B0->B3 Normal: B0->B3 (90m, merdivenli).");
            return true;

        case HIT_ARA_1001:
        case HIT_ARA_1017:
        case HIT_ARA_2005: {
            const std::uint32_t ogr =
                (hitId == HIT_ARA_1001) ? 1001u : ((hitId == HIT_ARA_1017) ? 1017u : 2005u);
            d.sonArananOgr = ogr;
            std::uint32_t paket = 0u;
            bool hit = false;
            if (!d.sistem.ProfilBul(ogr, paket, hit)) {
                d.sistem.ProfilEkleVeyaGuncelle(ogr, 0x3C2D0605u ^ ogr);
                d.sistem.ProfilBul(ogr, paket, hit);
                CanliVeriMetrikleriniGuncelle(d);
            }
            d.l1DurumMesaji = "Ogr #" + std::to_string(ogr) +
                              " (Satir " + std::to_string(ogr & 0x0Fu) +
                              ", Etiket " + std::to_string(ogr >> 4u) + ") -> " +
                              (hit ? "L1 HIT" : "L1 MISS (Hash'ten yuklendi)");
            GunlukEkle(d, d.l1DurumMesaji);
            return true;
        }
        default:
            return false;
    }
}

} // namespace gui
