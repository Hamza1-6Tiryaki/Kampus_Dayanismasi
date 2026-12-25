#include "ekran_kda32.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>

namespace gui {
namespace {

D2D1_RECT_F KdaRect(float left, float top, float right, float bottom) {
    return D2D1::RectF(left, top, right, bottom);
}

std::wstring KdaWide(const std::string& text) {
    return Utf8ToWide(text);
}

std::wstring KdaAsamaTemizle(const std::string& text) {
    std::string temiz;
    temiz.reserve(text.size());
    for (std::size_t i = 0u; i < text.size(); ++i) {
        if (text[i] == ' ' && i + 2u < text.size() && text[i + 1u] == '(' &&
            (text[i + 2u] == '*' || text[i + 2u] == 'S' || text[i + 2u] == 'X')) {
            break;
        }
        temiz.push_back(text[i]);
    }
    while (!temiz.empty() && (temiz.back() == ' ' || temiz.back() == '\t')) {
        temiz.pop_back();
    }
    return KdaWide(temiz);
}

bool KdaIcerir(const std::string& text, const char* needle) {
    return text.find(needle) != std::string::npos;
}

bool KdaAsamaAyni(const std::string& text, const std::string& komut) {
    return !text.empty() && KdaAsamaTemizle(text) == KdaWide(komut);
}

D2D1_COLOR_F KdaAsamaRengi(const TemaPaleti& tema, const std::wstring& asama) {
    if (asama == L"IF") return tema.mavi;
    if (asama == L"ID") return tema.mor;
    if (asama == L"EX" || asama == L"EX*") return tema.amber;
    if (asama == L"MEM") return tema.turkuaz;
    if (asama == L"WB") return tema.yesil;
    if (asama == L"S" || asama == L"X") return tema.kirmizi;
    return tema.kenarlikVurgu;
}

std::wstring KdaSenaryoEtiketi(int index) {
    switch (index) {
        case 0: return L"FWD 0  OPT 0";
        case 1: return L"FWD 0  OPT 1";
        case 2: return L"FWD 1  OPT 0";
        default: return L"FWD 1  OPT 1";
    }
}

} // namespace

void EkranKda32Ciz(D2dCizici& c, const TemaPaleti& tema, const GuiDurum& d,
                   D2D1_RECT_F alan, HitListesi& hitler) {
    const float genislik = alan.right - alan.left;
    const float yukseklik = alan.bottom - alan.top;
    if (genislik <= 0.0f || yukseklik <= 0.0f) return;

    const float sol = alan.left + 12.0f;
    const float sag = alan.right - 12.0f;
    const float icerikGenislik = sag - sol;
    const float ust = alan.top + 8.0f;

    c.Yazi(L"KDA-32 5 Aşamalı Boru Hattı ve Veri Akımı",
           KdaRect(sol, ust, sol + 610.0f, ust + 28.0f), c.baslik20, tema.yaziAna);

    char kpiBuf[96]{};
    std::snprintf(kpiBuf, sizeof(kpiBuf), "Çevrim %llu  Komut %llu  Bek %llu  CPI %.2f",
                  static_cast<unsigned long long>(d.kdaSonuc.toplamCevrim),
                  static_cast<unsigned long long>(d.kdaSonuc.tamamlananKomut),
                  static_cast<unsigned long long>(d.kdaSonuc.beklemeSayisi),
                  d.kdaSonuc.cpi);
    const std::wstring kpi = KdaWide(kpiBuf);
    c.Kutu(KdaRect(sag - 310.0f, ust, sag, ust + 30.0f), 6.0f,
           tema.yuzey1, tema.kenarlik, 1.0f);
    c.Yazi(kpi, KdaRect(sag - 302.0f, ust, sag - 7.0f, ust + 30.0f),
           c.mono12, tema.yaziAna, DWRITE_TEXT_ALIGNMENT_CENTER);

    const float demoY = ust + 36.0f;
    const float demoBosluk = 6.0f;
    const float demoW = (icerikGenislik - 3.0f * demoBosluk) / 4.0f;
    const std::array<std::wstring, 4> demoAdlari = {
        L"0: 6-Komut (16→10)", L"1: Load-Use (11→10)",
        L"2: örnek.kkd", L"3: 1..5 Döngü"
    };
    const D2D1_COLOR_F demoRenk = tema.mavi;
    for (int i = 0; i < 4; ++i) {
        const float x = sol + static_cast<float>(i) * (demoW + demoBosluk);
        c.TintButon(KdaRect(x, demoY, x + demoW, demoY + 28.0f),
                    demoAdlari[static_cast<std::size_t>(i)], demoRenk,
                    d.seciliDemo == i, hitler.HoverMi(HIT_EKRAN5_BASE + 1 + i),
                    hitler, HIT_EKRAN5_BASE + 1 + i, true);
    }

    const float kontrolY = demoY + 34.0f;
    const float kontrolBosluk = 5.0f;
    const float kontrolW = (icerikGenislik - 7.0f * kontrolBosluk) / 8.0f;
    const std::array<std::wstring, 8> kontrolAdlari = {
        d.fwdAcik ? L"Forwarding: AÇIK" : L"Forwarding: KAPALI",
        d.optAcik ? L"Optimizer: AÇIK" : L"Optimizer: KAPALI",
        d.ozelKomutYok ? L"-özel_komut_yok: AÇIK" : L"-özel_komut_yok",
        L"Sıfırla (C1)",
        d.otomatikOynat ? L"Duraklat" : L"Oynat",
        L"+1 Çevrim", L"Sona Koş", L"◀     ▶"
    };
    for (int i = 0; i < 7; ++i) {
        const float x = sol + static_cast<float>(i) * (kontrolW + kontrolBosluk);
        const int id = HIT_EKRAN5_BASE + 10 + i;
        c.TintButon(KdaRect(x, kontrolY, x + kontrolW, kontrolY + 28.0f),
                    kontrolAdlari[static_cast<std::size_t>(i)],
                    i < 2 ? tema.turkuaz : tema.kenarlikVurgu,
                    (i == 0 && d.fwdAcik) || (i == 1 && d.optAcik) ||
                    (i == 2 && d.ozelKomutYok) || (i == 4 && d.otomatikOynat),
                    hitler.HoverMi(id), hitler, id, true);
    }
    // 8. slot: sol/sag kaydirma icin iki ayri buton (17 = ◀, 18 = ▶)
    {
        const float x = sol + 7.0f * (kontrolW + kontrolBosluk);
        const float yariW = (kontrolW - 4.0f) * 0.5f;
        const int idSol = HIT_EKRAN5_BASE + 17;
        const int idSag = HIT_EKRAN5_BASE + 18;
        c.TintButon(KdaRect(x, kontrolY, x + yariW, kontrolY + 28.0f),
                    L"◀", tema.kenarlikVurgu, false, hitler.HoverMi(idSol), hitler, idSol, true);
        c.TintButon(KdaRect(x + yariW + 4.0f, kontrolY, x + kontrolW, kontrolY + 28.0f),
                    L"▶", tema.kenarlikVurgu, false, hitler.HoverMi(idSag), hitler, idSag, true);
    }

    const float vitrinY = kontrolY + 36.0f;
    const float vitrinH = 138.0f;
    c.Kutu(KdaRect(sol, vitrinY, sag, vitrinY + vitrinH), 8.0f,
           tema.yuzey1, tema.kenarlik, 1.0f);

    const auto& zaman = d.kdaSonuc.zamanUzay;
    int aktifIdx = 0;
    if (!zaman.empty()) {
        if (d.gosterilenCevrim >= 0) {
            const int son = static_cast<int>(zaman.size()) - 1;
            aktifIdx = std::max(0, std::min(d.gosterilenCevrim, son));
        } else {
            bool bulundu = false;
            for (std::size_t i = 0u; i < zaman.size(); ++i) {
                if (zaman[i].forwardingOldu) {
                    aktifIdx = static_cast<int>(i);
                    bulundu = true;
                    break;
                }
            }
            if (!bulundu) {
                aktifIdx = std::min(4, static_cast<int>(zaman.size()) - 1);
            }
        }
    }

    c.Yazi(L"Canlı Veri Yolu Şeması — Çevrim C" + std::to_wstring(aktifIdx + 1),
           KdaRect(sol + 12.0f, vitrinY + 5.0f, sag - 12.0f, vitrinY + 24.0f),
           c.altBaslik15, tema.yaziAna);

    const float kutuY = vitrinY + 31.0f;
    const float kutuH = 52.0f;
    const float kutuBosluk = 17.0f;
    const float kutuW = (icerikGenislik - 24.0f - 4.0f * kutuBosluk) / 5.0f;
    const std::array<std::wstring, 5> asamaAdlari = {L"IF", L"ID", L"EX", L"MEM", L"WB"};
    std::array<std::string, 5> asamaMetinleri{};
    if (aktifIdx >= 0 && static_cast<std::size_t>(aktifIdx) < zaman.size()) {
        const auto& kayit = zaman[static_cast<std::size_t>(aktifIdx)];
        asamaMetinleri = {kayit.ifMetin, kayit.idMetin, kayit.exMetin,
                          kayit.memMetin, kayit.wbMetin};
    }
    for (int i = 0; i < 5; ++i) {
        const float x = sol + 12.0f + static_cast<float>(i) * (kutuW + kutuBosluk);
        const std::string& metin = asamaMetinleri[static_cast<std::size_t>(i)];
        const bool stall = KdaIcerir(metin, "(S)");
        const bool flush = KdaIcerir(metin, "(X)");
        const bool iletildi = KdaIcerir(metin, "(*)");
        D2D1_COLOR_F renk = KdaAsamaRengi(tema, asamaAdlari[static_cast<std::size_t>(i)]);
        if (stall || flush) renk = tema.kirmizi;
        if (iletildi) renk = i == 4 ? tema.yesil : tema.turkuaz;
        c.Kutu(KdaRect(x, kutuY, x + kutuW, kutuY + kutuH), 6.0f,
               tema.yuzey2, renk, 1.2f);
        c.Yazi(asamaAdlari[static_cast<std::size_t>(i)],
               KdaRect(x + 4.0f, kutuY + 2.0f, x + kutuW - 4.0f, kutuY + 18.0f),
               c.govde12Kalin, renk, DWRITE_TEXT_ALIGNMENT_CENTER);
        std::wstring icerik = metin.empty() ? L"BALONCUK" : KdaAsamaTemizle(metin);
        c.Yazi(icerik, KdaRect(x + 4.0f, kutuY + 19.0f, x + kutuW - 4.0f, kutuY + 46.0f),
               c.mono11, metin.empty() ? tema.yaziSoluk : tema.yaziAna,
               DWRITE_TEXT_ALIGNMENT_CENTER);
        if (stall || flush) {
            c.Yazi(stall ? L"STALL" : L"FLUSH",
                   KdaRect(x + 4.0f, kutuY + 35.0f, x + kutuW - 4.0f, kutuY + 50.0f),
                   c.mono11, tema.kirmizi, DWRITE_TEXT_ALIGNMENT_CENTER);
        }
        if (i < 4) {
            const float okX = x + kutuW + 2.0f;
            const float okY = kutuY + kutuH * 0.5f;
            c.Cizgi(okX, okY, okX + kutuBosluk - 5.0f, okY,
                    tema.yaziIkincil, 1.5f);
            c.Cizgi(okX + kutuBosluk - 9.0f, okY - 3.0f,
                    okX + kutuBosluk - 5.0f, okY, tema.yaziIkincil, 1.5f);
            c.Cizgi(okX + kutuBosluk - 9.0f, okY + 3.0f,
                    okX + kutuBosluk - 5.0f, okY, tema.yaziIkincil, 1.5f);
        }
    }

    const float yolY = vitrinY + 103.0f;
    const std::string cevrimOnek = "cevrim " + std::to_string(aktifIdx + 1) + ":";
    bool exMemAktif = false;
    bool memWbAktif = false;
    std::wstring exMemRozet;
    std::wstring memWbRozet;
    for (const std::string& olay : d.kdaSonuc.forwardingGunlugu) {
        if (olay.find(cevrimOnek) == 0u) {
            const std::wstring metin = KdaWide(olay);
            if (olay.find("EX/MEM") != std::string::npos) {
                exMemAktif = true;
                exMemRozet = metin;
            } else if (olay.find("MEM/WB") != std::string::npos) {
                memWbAktif = true;
                memWbRozet = metin;
            }
        }
    }
    const float exX = sol + 12.0f + 2.0f * (kutuW + kutuBosluk) + kutuW * 0.5f;
    const float memX = sol + 12.0f + 3.0f * (kutuW + kutuBosluk);
    const float wbX = sol + 12.0f + 4.0f * (kutuW + kutuBosluk);
    if (exMemAktif) {
        c.Cizgi(memX, yolY, exX, yolY, AlfaIle(tema.turkuaz, 0.30f), 6.0f);
        c.Cizgi(memX, yolY, exX, yolY, tema.turkuaz, 2.0f);
        c.Yazi(exMemRozet, KdaRect(exX + 4.0f, yolY - 10.0f, sag - 8.0f, yolY + 7.0f),
               c.mono11, tema.turkuaz);
    } else {
        c.KesikliCizgi(memX, yolY, exX, yolY,
                       AlfaIle(tema.kenarlikVurgu, 0.45f), 1.0f);
    }
    if (memWbAktif) {
        c.Cizgi(wbX, yolY + 9.0f, exX, yolY + 9.0f, AlfaIle(tema.yesil, 0.30f), 6.0f);
        c.Cizgi(wbX, yolY + 9.0f, exX, yolY + 9.0f, tema.yesil, 2.0f);
        c.Yazi(memWbRozet, KdaRect(exX + 4.0f, yolY + 1.0f, sag - 8.0f, yolY + 17.0f),
               c.mono11, tema.yesil);
    } else {
        c.KesikliCizgi(wbX, yolY + 9.0f, exX, yolY + 9.0f,
                       AlfaIle(tema.kenarlikVurgu, 0.45f), 1.0f);
    }

    const float altY = vitrinY + vitrinH + 8.0f;
    const float altH = std::max(180.0f, yukseklik - (altY - alan.top) - 148.0f);
    const float solW = icerikGenislik * 0.66f;
    const float bolumBosluk = 8.0f;
    const float sagX = sol + solW + bolumBosluk;
    const float sagW = sag - sagX;

    c.Kutu(KdaRect(sol, altY, sol + solW, altY + altH), 8.0f,
           tema.yuzey1, tema.kenarlik, 1.0f);
    c.Yazi(L"Komut × Çevrim Zaman-Uzay Matrisi",
           KdaRect(sol + 10.0f, altY + 5.0f, sol + solW - 10.0f, altY + 25.0f),
           c.altBaslik15, tema.yaziAna);

    const auto& prog = d.optAcik ? d.kdaOptProg : d.kdaOrijinalProg;
    std::vector<std::size_t> satirlar;
    for (std::size_t i = 0u; i < prog.size() && satirlar.size() < 10u; ++i) {
        if (kda32::KomutCoz(prog[i]).op != kda32::Op::HALT) satirlar.push_back(i);
    }
    const float baslikH = 24.0f;
    const float tabloX = sol + 8.0f;
    const float tabloY = altY + 31.0f;
    const float sabitW = 150.0f;
    const int kPencere = 12;
    const float sutunW = std::max(27.0f, (solW - sabitW - 16.0f) / static_cast<float>(kPencere));
    const int bas = std::max(0, d.kdaCevrimKaydirma);
    c.Yazi(L"Komut", KdaRect(tabloX, tabloY, tabloX + sabitW - 2.0f, tabloY + baslikH),
           c.mono11, tema.yaziIkincil);
    for (int j = 0; j < kPencere; ++j) {
        const float x = tabloX + sabitW + static_cast<float>(j) * sutunW;
        c.Yazi(L"C" + std::to_wstring(bas + j + 1),
               KdaRect(x, tabloY, x + sutunW, tabloY + baslikH),
               c.mono11, tema.yaziIkincil, DWRITE_TEXT_ALIGNMENT_CENTER);
    }
    const float satirH = std::max(17.0f,
        std::min(24.0f, (altH - 61.0f) / static_cast<float>(std::max<std::size_t>(1u, satirlar.size()))));
    for (std::size_t row = 0u; row < satirlar.size(); ++row) {
        const std::size_t komutIndex = satirlar[row];
        const std::string komut = kda32::KomutMetne(prog[komutIndex]);
        const float y = tabloY + baslikH + static_cast<float>(row) * satirH;
        c.Yazi(KdaWide(std::to_string(komutIndex) + ": " + komut),
               KdaRect(tabloX, y, tabloX + sabitW - 3.0f, y + satirH),
               c.mono11, tema.yaziAna);

        for (int j = 0; j < kPencere; ++j) {
            const int cevrim = bas + j;
            const float x = tabloX + sabitW + static_cast<float>(j) * sutunW;
            const float hucreAlt = y + satirH - 1.0f;
            if (cevrim >= 0 && static_cast<std::size_t>(cevrim) < zaman.size() &&
                (d.gosterilenCevrim < 0 || cevrim <= d.gosterilenCevrim)) {
                const auto& kayit = zaman[static_cast<std::size_t>(cevrim)];
                const std::array<std::string, 5> asamaMetin = {
                    kayit.ifMetin, kayit.idMetin, kayit.exMetin, kayit.memMetin, kayit.wbMetin
                };
                const std::array<std::wstring, 5> asamaAd = {L"IF", L"ID", L"EX", L"MEM", L"WB"};
                std::wstring etiket;
                D2D1_COLOR_F renk = tema.kenarlikVurgu;
                bool eslesti = false;
                for (std::size_t stage = 0u; stage < asamaMetin.size(); ++stage) {
                    if (KdaAsamaAyni(asamaMetin[stage], komut)) {
                        etiket = asamaAd[stage];
                        renk = KdaAsamaRengi(tema, etiket);
                        if (KdaIcerir(asamaMetin[stage], "(*)")) {
                            etiket = L"EX*";
                            renk = tema.turkuaz;
                        }
                        eslesti = true;
                        break;
                    }
                }
                if (eslesti) {
                    c.Kutu(KdaRect(x + 1.0f, y + 2.0f, x + sutunW - 1.0f, hucreAlt),
                           3.0f, AlfaIle(renk, 0.18f), renk, 1.0f);
                    c.Yazi(etiket, KdaRect(x + 1.0f, y + 2.0f, x + sutunW - 1.0f, hucreAlt),
                           c.mono11, renk, DWRITE_TEXT_ALIGNMENT_CENTER);
                } else if (kayit.beklemeOldu &&
                           (KdaIcerir(kayit.idMetin, "(S)") ||
                            KdaIcerir(kayit.exMetin, "(S)"))) {
                    c.Kutu(KdaRect(x + 1.0f, y + 2.0f, x + sutunW - 1.0f, hucreAlt),
                           3.0f, AlfaIle(tema.kirmizi, 0.18f), tema.kirmizi, 1.0f);
                    c.Yazi(L"S", KdaRect(x + 1.0f, y + 2.0f, x + sutunW - 1.0f, hucreAlt),
                           c.mono11, tema.kirmizi, DWRITE_TEXT_ALIGNMENT_CENTER);
                }
            }
            c.Kutu(KdaRect(x, y + 1.0f, x + sutunW, hucreAlt),
                   2.0f, AlfaIle(tema.yuzey2, 0.10f), tema.kenarlik, 0.5f);
        }
    }
    if (d.gosterilenCevrim >= bas && d.gosterilenCevrim < bas + kPencere) {
        const float x = tabloX + sabitW +
            static_cast<float>(d.gosterilenCevrim - bas) * sutunW;
        c.Kutu(KdaRect(x, tabloY, x + sutunW, tabloY + baslikH +
                       static_cast<float>(satirlar.size()) * satirH),
               2.0f, D2D1::ColorF(0.0f, 0.0f, 0.0f, 0.0f), tema.amber, 2.0f);
    }

    c.Kutu(KdaRect(sagX, altY, sagX + sagW, altY + altH), 8.0f,
           tema.yuzey1, tema.kenarlik, 1.0f);
    c.Yazi(L"R0–R15 Yazmaçları",
           KdaRect(sagX + 9.0f, altY + 5.0f, sagX + sagW - 9.0f, altY + 25.0f),
           c.altBaslik15, tema.yaziAna);
    const float gridX = sagX + 9.0f;
    const float gridY = altY + 31.0f;
    const float hucreBosluk = 4.0f;
    const float hucreW = (sagW - 18.0f - 3.0f * hucreBosluk) / 4.0f;
    const float hucreH = std::max(24.0f, std::min(34.0f, (altH - 105.0f) / 4.0f));
    for (int i = 0; i < kda32::YAZMAC_SAYISI; ++i) {
        const int row = i / 4;
        const int col = i % 4;
        const float x = gridX + static_cast<float>(col) * (hucreW + hucreBosluk);
        const float y = gridY + static_cast<float>(row) * (hucreH + hucreBosluk);
        const bool dolu = d.kdaSonuc.R[i] != 0u;
        const std::wstring metin = L"R" + std::to_wstring(i) + L"  " +
                                   std::to_wstring(d.kdaSonuc.R[i]);
        c.Kutu(KdaRect(x, y, x + hucreW, y + hucreH), 4.0f,
               dolu ? AlfaIle(tema.turkuaz, 0.14f) : tema.yuzey2,
               dolu ? tema.turkuaz : tema.kenarlik, 1.0f);
        c.Yazi(metin, KdaRect(x + 3.0f, y, x + hucreW - 3.0f, y + hucreH),
               c.mono11, tema.yaziAna, DWRITE_TEXT_ALIGNMENT_CENTER);
    }
    const float gunlukY = gridY + 4.0f * (hucreH + hucreBosluk) + 2.0f;
    const std::size_t olayAdet = d.kdaSonuc.forwardingGunlugu.size();
    const std::size_t ilkOlay = olayAdet > 4u ? olayAdet - 4u : 0u;
    for (std::size_t i = ilkOlay; i < olayAdet; ++i) {
        const float y = gunlukY + static_cast<float>(i - ilkOlay) * 15.0f;
        c.Yazi(KdaWide(d.kdaSonuc.forwardingGunlugu[i]),
               KdaRect(sagX + 9.0f, y, sagX + sagW - 8.0f, y + 15.0f),
               c.mono11, tema.yaziIkincil);
    }
    const std::wstring hazard =
        L"RAW " + std::to_wstring(d.kdaHazard.rawSayisi) +
        L"   WAR " + std::to_wstring(d.kdaHazard.warSayisi) +
        L"   WAW " + std::to_wstring(d.kdaHazard.wawSayisi);
    c.Yazi(hazard, KdaRect(sagX + 9.0f, altY + altH - 21.0f,
                           sagX + sagW - 8.0f, altY + altH - 4.0f),
           c.mono11, tema.yaziAna);

    const float grafikH = 136.0f;
    const float grafikY = alan.bottom - grafikH - 8.0f;
    c.Kutu(KdaRect(sol, grafikY, sag, alan.bottom - 8.0f), 8.0f,
           tema.yuzey1, tema.kenarlik, 1.0f);
    c.Yazi(L"4 Senaryolu CPI Karşılaştırması",
           KdaRect(sol + 10.0f, grafikY + 4.0f, sag - 10.0f, grafikY + 23.0f),
           c.altBaslik15, tema.yaziAna);

    double enBuyukCpi = 0.0;
    for (int i = 0; i < 4; ++i) {
        enBuyukCpi = std::max(enBuyukCpi, d.kdaCpiOnbellek[i].cpi);
    }
    if (enBuyukCpi < 0.01) enBuyukCpi = 1.0;
    const double bazCpi = d.kdaCpiOnbellek[0].cpi;
    const float satirBas = grafikY + 27.0f;
    const float satirH2 = 25.0f;
    const float etiketW = 130.0f;
    const float sonucW = 330.0f;
    const float barX = sol + etiketW;
    const float barW = std::max(20.0f, icerikGenislik - etiketW - sonucW - 14.0f);
    for (int i = 0; i < 4; ++i) {
        const auto& sonuc = d.kdaCpiOnbellek[i];
        const float y = satirBas + static_cast<float>(i) * satirH2;
        c.Yazi(KdaSenaryoEtiketi(i), KdaRect(sol + 8.0f, y, sol + etiketW - 2.0f, y + 21.0f),
               c.mono12, tema.yaziAna);
        c.Kutu(KdaRect(barX, y + 3.0f, barX + barW, y + 18.0f), 4.0f,
               tema.yuzey2, tema.kenarlik, 0.5f);
        const double oran = std::max(0.0, std::min(1.0, sonuc.cpi / enBuyukCpi));
        const D2D1_COLOR_F barRenk = i == 0 ? tema.amber :
            (i == 3 ? tema.yesil : (i == 1 ? tema.mavi : tema.turkuaz));
        c.Kutu(KdaRect(barX, y + 3.0f,
                       barX + std::max(2.0f, barW * static_cast<float>(oran)), y + 18.0f),
               4.0f, AlfaIle(barRenk, 0.80f), barRenk, 0.0f);
        const double kazanc = (bazCpi > 0.001) ? ((bazCpi - sonuc.cpi) * 100.0 / bazCpi) : 0.0;
        char cpiBuf[96]{};
        if (i == 0) {
            std::snprintf(cpiBuf, sizeof(cpiBuf), "Çev:%llu | Bek:%llu | CPI:%.2f (baz)",
                          static_cast<unsigned long long>(sonuc.toplamCevrim),
                          static_cast<unsigned long long>(sonuc.beklemeSayisi),
                          sonuc.cpi);
        } else {
            std::snprintf(cpiBuf, sizeof(cpiBuf), "Çev:%llu | Bek:%llu | CPI:%.2f (-%.1f%%)",
                          static_cast<unsigned long long>(sonuc.toplamCevrim),
                          static_cast<unsigned long long>(sonuc.beklemeSayisi),
                          sonuc.cpi, kazanc);
        }
        c.Yazi(KdaWide(cpiBuf), KdaRect(sag - sonucW, y, sag - 6.0f, y + 21.0f),
               c.mono12, tema.yaziAna);
    }
}

bool EkranKda32Tikla(GuiDurum& d, int hitId, bool sagTik) {
    (void)sagTik;
    const int ofset = hitId - HIT_EKRAN5_BASE;
    if (ofset >= 1 && ofset <= 4) {
        d.seciliDemo = ofset - 1;
        d.gosterilenCevrim = -1;
        d.kdaCevrimKaydirma = 0;
        d.otomatikOynat = false;
        Kda32YenidenHesapla(d);
        return true;
    }
    switch (ofset) {
        case 10:
            d.fwdAcik = !d.fwdAcik;
            Kda32YenidenHesapla(d);
            return true;
        case 11:
            d.optAcik = !d.optAcik;
            Kda32YenidenHesapla(d);
            return true;
        case 12:
            d.ozelKomutYok = !d.ozelKomutYok;
            Kda32YenidenHesapla(d);
            return true;
        case 13:
            d.gosterilenCevrim = 0;
            d.otomatikOynat = false;
            d.kdaCevrimKaydirma = 0;
            return true;
        case 14:
            d.otomatikOynat = !d.otomatikOynat;
            return true;
        case 15: {
            const int son = d.kdaSonuc.zamanUzay.empty()
                ? 0 : static_cast<int>(d.kdaSonuc.zamanUzay.size()) - 1;
            if (d.gosterilenCevrim < 0) d.gosterilenCevrim = 0;
            else if (d.gosterilenCevrim < son) ++d.gosterilenCevrim;
            if (d.gosterilenCevrim >= d.kdaCevrimKaydirma + 12) {
                d.kdaCevrimKaydirma = d.gosterilenCevrim - 11;
            }
            return true;
        }
        case 16:
            d.gosterilenCevrim = -1;
            d.otomatikOynat = false;
            return true;
        case 17:
            d.kdaCevrimKaydirma = std::max(0, d.kdaCevrimKaydirma - 4);
            return true;
        case 18:
            d.kdaCevrimKaydirma += 4;
            return true;
        default:
            return false;
    }
}

} // namespace gui
