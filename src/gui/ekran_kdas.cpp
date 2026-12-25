#include "ekran_kdas.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <sstream>
#include <string>

namespace gui {

namespace {

enum EkranKdasHit : int {
    HIT_KDAS_BASA_DON = HIT_KDAS_BASE + 1,
    HIT_KDAS_ILERLE   = HIT_KDAS_BASE + 2,
    HIT_KDAS_SONA_GIT = HIT_KDAS_BASE + 3,
    HIT_KDAS_PE_BASE  = HIT_KDAS_BASE + 20 // +0..+63 -> satir*8 + sutun
};

// Son OneriSonucu yoksa kullanilacak 4 sabit ornek girdi satiri (32 oznitelik)
constexpr std::int8_t ORNEK_GIRDILER[4][kampus::yz::OZNITELIK_SAYISI] = {
    { 96, 18, 64,   0, 11, 127, 127,   0, 25, 32, 127,   0, 25,  95, 102, 34, 127, 127,   0,   0,  21,  30, -12,   0,  85,  42,   0,  88,  70,  41,  14, 104 },
    { 96, 18, 64,   0,  0, 127, 127, 127,  6,  0,   0,   0,  0,  48,  64,  0, 127,   0, 127,   0,   0,   0,   0,   0,   0,   0,   0,  88,  70,  41,   0, 104 },
    { 96, 18, 64,   0, 57,   0, 127,   0, 38, 16, 127, 127,  0, 109, 107, 51, 127, 127,   0, 127, 113,   0,  25,  40,  30,  64,  76,  88,  70,  41,  20, 104 },
    { 96, 18, 64, 127, 17, 127, 127,   0, 32, 16,   0,   0,  0,  64,  64,  0, 127,   0,   0,   0,  34, -30,   0,   0,  42,   0,   0,  88,  70,  41, -18, 104 }
};

D2D1_RECT_F KdasRect(float l, float t, float r, float b) {
    return D2D1::RectF(l, t, r, b);
}

std::wstring Hex32W(std::uint32_t v) {
    char buf[16]{};
    std::snprintf(buf, sizeof(buf), "0x%08X", v);
    return Utf8ToWide(buf);
}

D2D1_COLOR_F DurumRengi(kampus::kda_s::Durum durum, const TemaPaleti& tema) {
    using kampus::kda_s::Durum;
    switch (durum) {
        case Durum::AGIRLIK_YUKLE: return tema.mavi;
        case Durum::AKIT:          return tema.yesil;
        case Durum::BOSALT:        return tema.amber;
        case Durum::BITTI:         return tema.turkuaz;
        case Durum::BOSTA:
        default:                   return tema.yaziSoluk;
    }
}

} // namespace

void KdasBasaDon(GuiDurum& d) {
    auto& k = d.kdas;
    constexpr int GIRIS = kampus::yz::OZNITELIK_SAYISI;
    constexpr int CIKIS = KDAS_NORON;                   // gizli katmanin ilk isi: noron 0-7

    for (int i = 0; i < 4 * GIRIS; ++i) k.girdi[i] = 0;
    for (int i = 0; i < 4 * CIKIS; ++i) {
        k.ciktiKdas[i] = 0;
        k.ciktiCpp[i] = 0;
    }
    for (int i = 0; i < 4; ++i) k.etiketOgrNo[i] = 0u;

    if (d.sonOneriVar && d.sonOneri.kartSayisi > 0) {
        k.yigin = (std::min)(d.sonOneri.kartSayisi, 3);
        k.oneridenGeldi = true;
        for (int r = 0; r < k.yigin; ++r) {
            k.etiketOgrNo[r] = d.sonOneri.kartlar[r].ogrNo;
            for (int c = 0; c < GIRIS; ++c) {
                k.girdi[r * GIRIS + c] = d.sonOneri.kartlar[r].oz[c];
            }
        }
    } else {
        k.yigin = 4;
        k.oneridenGeldi = false;
        for (int r = 0; r < 4; ++r) {
            for (int c = 0; c < GIRIS; ++c) {
                k.girdi[r * GIRIS + c] = ORNEK_GIRDILER[r][c];
            }
        }
    }

    const auto& model = d.sistem.Motor().model();
    for (int r = 0; r < GIRIS; ++r) {
        for (int c = 0; c < CIKIS; ++c) {
            k.agirlik[r * CIKIS + c] = model.w1[r][c];
        }
    }
    for (int c = 0; c < CIKIS; ++c) {
        k.bias[c] = model.q1[c];
    }

    kampus::kda_s::MatrisCarp_CPP(k.yigin, GIRIS, CIKIS, k.girdi, k.agirlik, k.bias, k.ciktiCpp);

    kampus::kda_s::IsAlanlari alanlar{};
    alanlar.ag = 0;
    alanlar.katman = 0;
    alanlar.yigin = k.yigin;
    alanlar.giris = GIRIS;
    alanlar.cikis = CIKIS;
    k.isTanimlayici = kampus::kda_s::IsPaketle(alanlar);

    k.dizi.sifirla();
    k.dizi.baslat(k.isTanimlayici, k.girdi, k.agirlik, k.bias, k.ciktiKdas);
    k.hazir = true;
}

void EkranKdasCiz(D2dCizici& c,
                  const TemaPaleti& tema,
                  const GuiDurum& d,
                  D2D1_RECT_F alan,
                  HitListesi& hitler) {
    const float sol = alan.left + 14.0f;
    const float sag = alan.right - 14.0f;
    const float ust = alan.top + 10.0f;
    const float gen = sag - sol;

    const auto& k = d.kdas;
    const auto durum = k.dizi.durum();
    const auto& olcum = k.dizi.olcum();
    const std::uint32_t beklenen = kampus::kda_s::BeklenenCevrim(
        k.yigin, kampus::yz::OZNITELIK_SAYISI, KDAS_NORON);

    // Ust baslik + is tanimlayicisi + kaynak bilgisi
    c.Yazi(L"KDA-S 8×8 Sistolik Dizi (Gizli katman, iş 1/4)",
           KdasRect(sol, ust, sol + 460.0f, ust + 28.0f), c.baslik20, tema.yaziAna);

    const std::wstring kaynakStr = k.oneridenGeldi
        ? (L"Girdi: Son Öneri (" + std::to_wstring(k.yigin) + L" aday)  •  İş: " + Hex32W(k.isTanimlayici))
        : (L"Girdi: 4 Örnek Satır  •  İş: " + Hex32W(k.isTanimlayici));
    c.Yazi(kaynakStr, KdasRect(sol + 468.0f, ust + 2.0f, sag, ust + 28.0f),
           c.mono12, tema.yaziIkincil, DWRITE_TEXT_ALIGNMENT_TRAILING);

    // Kontrol ve olcum cubugu
    const float barY = ust + 36.0f;
    const float barH = 42.0f;
    c.Kutu(KdasRect(sol, barY, sag, barY + barH), 8.0f, tema.yuzey1, tema.kenarlik, 1.0f);

    float cx = sol + 10.0f;
    const float by = barY + 6.0f;
    const float bh = 30.0f;
    c.TintButon(KdasRect(cx, by, cx + 100.0f, by + bh), L"Başa Dön", tema.amber, false,
                hitler.HoverMi(HIT_KDAS_BASA_DON), hitler, HIT_KDAS_BASA_DON);
    cx += 108.0f;
    c.TintButon(KdasRect(cx, by, cx + 138.0f, by + bh), L"Sonraki Çevrim", tema.yesil,
                durum != kampus::kda_s::Durum::BITTI, hitler.HoverMi(HIT_KDAS_ILERLE), hitler, HIT_KDAS_ILERLE);
    cx += 146.0f;
    c.TintButon(KdasRect(cx, by, cx + 96.0f, by + bh), L"Sona Git", tema.mavi, false,
                hitler.HoverMi(HIT_KDAS_SONA_GIT), hitler, HIT_KDAS_SONA_GIT);
    cx += 110.0f;

    // 4 olcum hapi: Durum, Cevrim, Karo, Doluluk
    const float kalanW = sag - 10.0f - cx;
    const float hapGap = 8.0f;
    const float hapW = (kalanW - 3.0f * hapGap) / 4.0f;
    const D2D1_COLOR_F drRenk = DurumRengi(durum, tema);

    auto hapCiz = [&](int idx, const std::wstring& metin, D2D1_COLOR_F rnk) {
        const float hx = cx + static_cast<float>(idx) * (hapW + hapGap);
        const D2D1_RECT_F hr = KdasRect(hx, by, hx + hapW, by + bh);
        c.Kutu(hr, 6.0f, AlfaIle(rnk, 0.14f), AlfaIle(rnk, 0.65f), 1.0f);
        c.Yazi(metin, hr, c.mono11, rnk, DWRITE_TEXT_ALIGNMENT_CENTER);
    };

    const int toplamKaro = (kampus::yz::OZNITELIK_SAYISI + 7) / 8;
    const int aktifKaroNo = (durum == kampus::kda_s::Durum::BOSTA)
        ? 0
        : (std::min)(k.dizi.aktifKaro() + 1, toplamKaro);
    std::wstring dolMetin = L"Doluluk: -";
    if (durum == kampus::kda_s::Durum::BITTI) {
        char dolBuf[32]{};
        std::snprintf(dolBuf, sizeof(dolBuf), "Doluluk: %%%.1f", olcum.doluluk() * 100.0);
        dolMetin = Utf8ToWide(dolBuf);
    }

    hapCiz(0, L"Durum: " + Utf8ToWide(kampus::kda_s::DurumMetni(durum)), drRenk);
    hapCiz(1, L"Çevrim: " + std::to_wstring(olcum.cevrim) + L"/" + std::to_wstring(beklenen), tema.mavi);
    hapCiz(2, L"Karo: " + std::to_wstring(aktifKaroNo) + L" / " + std::to_wstring(toplamKaro), tema.turkuaz);
    hapCiz(3, dolMetin, tema.mor);

    // Ana icerik: Sol 8x8 PE Izgarasi (%57), Sag PE Paneli + C++ Karsilastirma (%43)
    const float anaY = barY + barH + 12.0f;
    const float anaH = alan.bottom - 10.0f - anaY;
    const float solW = gen * 0.565f;
    const float sagX = sol + solW + 12.0f;
    const float sagW = sag - sagX;

    // SOL KART: 8x8 PE Izgarasi
    const D2D1_RECT_F gridKart = KdasRect(sol, anaY, sol + solW, anaY + anaH);
    c.Kutu(gridKart, 10.0f, tema.yuzey1, tema.kenarlik, 1.0f);
    c.Yazi(L"8×8 PE Dizisi (Etkin PE koyu; hücreye tıklayarak inceleyin)",
           KdasRect(gridKart.left + 14.0f, gridKart.top + 8.0f, gridKart.right - 14.0f, gridKart.top + 30.0f),
           c.altBaslik15, tema.yaziAna);

    const float basX = gridKart.left + 38.0f;
    const float basY = gridKart.top + 52.0f;
    const float gridIcW = gridKart.right - 14.0f - basX;
    const float gridIcH = gridKart.bottom - 34.0f - basY;
    const float cellGap = 4.0f;
    const float cellW = (gridIcW - 7.0f * cellGap) / 8.0f;
    const float cellH = (gridIcH - 7.0f * cellGap) / 8.0f;

    for (int col = 0; col < kampus::kda_s::BOYUT; ++col) {
        const float x = basX + static_cast<float>(col) * (cellW + cellGap);
        c.Yazi(L"C" + std::to_wstring(col),
               KdasRect(x, basY - 20.0f, x + cellW, basY - 2.0f),
               c.mono11, tema.yaziSoluk, DWRITE_TEXT_ALIGNMENT_CENTER);
    }

    const D2D1_COLOR_F etkinDolgu = tema.koyuMu ? Renk(0x0D3B55u) : Renk(0x163A59u);
    const D2D1_COLOR_F etkinYazi  = Renk(0xF4F8FCu);
    const D2D1_COLOR_F etkinAlt   = Renk(0x9EE7FFu);

    for (int r = 0; r < kampus::kda_s::BOYUT; ++r) {
        const float y = basY + static_cast<float>(r) * (cellH + cellGap);
        c.Yazi(L"R" + std::to_wstring(r),
               KdasRect(gridKart.left + 6.0f, y, basX - 4.0f, y + cellH),
               c.mono11, tema.yaziSoluk, DWRITE_TEXT_ALIGNMENT_CENTER);

        for (int col = 0; col < kampus::kda_s::BOYUT; ++col) {
            const float x = basX + static_cast<float>(col) * (cellW + cellGap);
            const auto& pe = k.dizi.pe(r, col);
            const bool secili = (r == k.seciliSatir && col == k.seciliSutun);
            const int pid = HIT_KDAS_PE_BASE + r * 8 + col;
            const bool hover = hitler.HoverMi(pid);

            const D2D1_RECT_F hr = KdasRect(x, y, x + cellW, y + cellH);
            const D2D1_COLOR_F dolgu = pe.etkin
                ? etkinDolgu
                : (hover ? tema.yukseltilmis : tema.yuzey2);
            const D2D1_COLOR_F kenar = secili
                ? tema.amber
                : (pe.etkin ? tema.turkuaz : (hover ? tema.mavi : tema.kenarlik));

            c.Kutu(hr, 5.0f, dolgu, kenar, secili ? 2.4f : (pe.etkin ? 1.4f : 0.8f));

            const float yari = (hr.bottom - hr.top) * 0.5f;
            c.Yazi(L"w:" + std::to_wstring(static_cast<int>(pe.agirlik)),
                   KdasRect(hr.left + 2.0f, hr.top + 2.0f, hr.right - 2.0f, hr.top + yari),
                   c.mono11, pe.etkin ? etkinYazi : tema.yaziAna, DWRITE_TEXT_ALIGNMENT_CENTER);
            c.Yazi(L"t:" + std::to_wstring(pe.toplam),
                   KdasRect(hr.left + 2.0f, hr.top + yari - 1.0f, hr.right - 2.0f, hr.bottom - 2.0f),
                   c.mono11, pe.etkin ? etkinAlt : tema.yaziIkincil, DWRITE_TEXT_ALIGNMENT_CENTER);

            hitler.Ekle(hr, pid);
        }
    }

    c.Yazi(L"Girdiler sağa →, kısmi toplamlar aşağı ↓ akar  •  Sarı çerçeve: seçili PE",
           KdasRect(gridKart.left + 14.0f, gridKart.bottom - 26.0f, gridKart.right - 14.0f, gridKart.bottom - 6.0f),
           c.mono11, tema.yaziIkincil);

    // SAG UST KART: Secili PE Yazmaclari & Durum Makinesi
    const float peKartH = 224.0f;
    const D2D1_RECT_F peKart = KdasRect(sagX, anaY, sagX + sagW, anaY + peKartH);
    c.Kutu(peKart, 10.0f, tema.yuzey1, tema.kenarlik, 1.0f);

    const auto& secPe = k.dizi.pe(k.seciliSatir, k.seciliSutun);
    c.Yazi(L"Seçili PE[" + std::to_wstring(k.seciliSatir) + L"][" + std::to_wstring(k.seciliSutun) + L"]",
           KdasRect(peKart.left + 14.0f, peKart.top + 10.0f, peKart.right - 120.0f, peKart.top + 34.0f),
           c.altBaslik15, tema.yaziAna);

    const D2D1_RECT_F etkRozet = KdasRect(peKart.right - 110.0f, peKart.top + 10.0f, peKart.right - 14.0f, peKart.top + 34.0f);
    const D2D1_COLOR_F etkRenk = secPe.etkin ? tema.yesil : tema.yaziSoluk;
    c.Kutu(etkRozet, 6.0f, AlfaIle(etkRenk, 0.16f), AlfaIle(etkRenk, 0.70f), 1.0f);
    c.Yazi(secPe.etkin ? L"ETKİN" : L"BEKLEMEDE", etkRozet, c.mono11, etkRenk, DWRITE_TEXT_ALIGNMENT_CENTER);

    // 3 buyuk yazmac kutusu: Agirlik, Girdi, Toplam
    const float regY = peKart.top + 44.0f;
    const float regGap = 8.0f;
    const float regW = (sagW - 28.0f - 2.0f * regGap) / 3.0f;
    auto regKutu = [&](int idx, const wchar_t* ad, const std::wstring& deger, D2D1_COLOR_F rnk) {
        const float rx = peKart.left + 14.0f + static_cast<float>(idx) * (regW + regGap);
        const D2D1_RECT_F rr = KdasRect(rx, regY, rx + regW, regY + 66.0f);
        c.Kutu(rr, 8.0f, tema.yuzey2, AlfaIle(rnk, 0.55f), 1.1f);
        c.Yazi(ad, KdasRect(rr.left + 6.0f, rr.top + 6.0f, rr.right - 6.0f, rr.top + 24.0f),
               c.mono11, tema.yaziIkincil, DWRITE_TEXT_ALIGNMENT_CENTER);
        c.Yazi(deger, KdasRect(rr.left + 6.0f, rr.top + 26.0f, rr.right - 6.0f, rr.bottom - 6.0f),
               c.baslik20, rnk, DWRITE_TEXT_ALIGNMENT_CENTER);
    };

    regKutu(0, L"Ağırlık (w)", std::to_wstring(static_cast<int>(secPe.agirlik)), tema.mavi);
    regKutu(1, L"Girdi (x)",   std::to_wstring(static_cast<int>(secPe.girdi)),   tema.turkuaz);
    regKutu(2, L"Toplam (acc)", std::to_wstring(secPe.toplam),                   tema.amber);

    const int carpim = static_cast<int>(secPe.girdi) * static_cast<int>(secPe.agirlik);
    const int girisIdx = k.dizi.aktifKaro() * 8 + k.seciliSatir;
    std::wostringstream peDetay;
    peDetay << L"MAC: " << static_cast<int>(secPe.girdi) << L" × " << static_cast<int>(secPe.agirlik)
            << L" = " << carpim << L"  •  Giriş[" << girisIdx << L"] → Nöron[" << k.seciliSutun << L"]";
    c.Yazi(peDetay.str(),
           KdasRect(peKart.left + 14.0f, regY + 74.0f, peKart.right - 14.0f, regY + 96.0f),
           c.mono11, tema.yaziIkincil);

    // 5 durumlu sonlu durum makinesi seridi
    const wchar_t* fsmAd[5] = { L"BOŞTA", L"YÜKLE", L"AKIT", L"BOŞALT", L"BİTTİ" };
    const kampus::kda_s::Durum fsmVal[5] = {
        kampus::kda_s::Durum::BOSTA,
        kampus::kda_s::Durum::AGIRLIK_YUKLE,
        kampus::kda_s::Durum::AKIT,
        kampus::kda_s::Durum::BOSALT,
        kampus::kda_s::Durum::BITTI
    };
    const float fsmY = peKart.bottom - 42.0f;
    const float fsmGap = 5.0f;
    const float fsmW = (sagW - 28.0f - 4.0f * fsmGap) / 5.0f;
    for (int i = 0; i < 5; ++i) {
        const float fx = peKart.left + 14.0f + static_cast<float>(i) * (fsmW + fsmGap);
        const bool aktif = (durum == fsmVal[i]);
        const D2D1_COLOR_F rnk = DurumRengi(fsmVal[i], tema);
        c.Kutu(KdasRect(fx, fsmY, fx + fsmW, fsmY + 28.0f), 5.0f,
               aktif ? AlfaIle(rnk, 0.24f) : tema.yuzey2,
               aktif ? rnk : tema.kenarlik, aktif ? 1.4f : 0.7f);
        c.Yazi(fsmAd[i], KdasRect(fx, fsmY, fx + fsmW, fsmY + 28.0f),
               c.mono11, aktif ? rnk : tema.yaziSoluk, DWRITE_TEXT_ALIGNMENT_CENTER);
    }

    // SAG ALT KART: KDA-S vs MatrisCarp_CPP Karsilastirma Paneli
    const float cmpY = peKart.bottom + 12.0f;
    const D2D1_RECT_F cmpKart = KdasRect(sagX, cmpY, sagX + sagW, anaY + anaH);
    c.Kutu(cmpKart, 10.0f, tema.yuzey1, tema.kenarlik, 1.0f);

    c.Yazi(L"KDA-S vs MatrisCarp_CPP Doğrulama",
           KdasRect(cmpKart.left + 14.0f, cmpKart.top + 10.0f, cmpKart.right - 14.0f, cmpKart.top + 32.0f),
           c.altBaslik15, tema.yaziAna);

    if (durum != kampus::kda_s::Durum::BITTI) {
        c.Yazi(L"İş tamamlandığında (Sona Git) KDA-S int32 çıktıları ile bağımsız MatrisCarp_CPP çıktıları birebir karşılaştırılacaktır.",
               KdasRect(cmpKart.left + 14.0f, cmpKart.top + 44.0f, cmpKart.right - 14.0f, cmpKart.top + 106.0f),
               c.govde13, tema.yaziIkincil, DWRITE_TEXT_ALIGNMENT_LEADING,
               DWRITE_PARAGRAPH_ALIGNMENT_NEAR, true);

        std::wostringstream sayaclar;
        sayaclar << L"Yükleme çevrimi: " << olcum.yuklemeCevrimi
                 << L"  |  Yararlı MAC: " << olcum.yararliCarpTopla;
        c.Yazi(sayaclar.str(),
               KdasRect(cmpKart.left + 14.0f, cmpKart.top + 116.0f, cmpKart.right - 14.0f, cmpKart.top + 140.0f),
               c.mono11, tema.mavi);
        return;
    }

    // Bitti: tum yigin x 8 ciktilari karsilastir
    constexpr int CIKIS = KDAS_NORON;
    int esitSayisi = 0;
    int toplamEleman = k.yigin * CIKIS;
    std::int64_t maksFark = 0;
    for (int i = 0; i < toplamEleman; ++i) {
        const std::int64_t diff = static_cast<std::int64_t>(k.ciktiKdas[i]) -
                                  static_cast<std::int64_t>(k.ciktiCpp[i]);
        const std::int64_t fark = (diff < 0) ? -diff : diff;
        if (fark == 0) ++esitSayisi;
        if (fark > maksFark) maksFark = fark;
    }

    const bool tamEsit = (esitSayisi == toplamEleman);
    const D2D1_COLOR_F dogRenk = tamEsit ? tema.yesil : tema.kirmizi;
    const D2D1_RECT_F dogKutu = KdasRect(cmpKart.left + 14.0f, cmpKart.top + 38.0f,
                                         cmpKart.right - 14.0f, cmpKart.top + 68.0f);
    c.Kutu(dogKutu, 7.0f, AlfaIle(dogRenk, 0.16f), AlfaIle(dogRenk, 0.75f), 1.2f);
    std::wostringstream dogYazi;
    dogYazi << (tamEsit ? L"BİREBİR EŞİT (YZ-1 PASS): " : L"UYUMSUZ: ")
            << esitSayisi << L"/" << toplamEleman << L"  •  Maks |fark| = " << maksFark;
    c.Yazi(dogYazi.str(), dogKutu, c.mono12, dogRenk, DWRITE_TEXT_ALIGNMENT_CENTER);

    // Satir bazli cikti ozeti (ilk 4 noron + durum)
    float ty = cmpKart.top + 78.0f;
    const float satirH = (std::min)(48.0f, (cmpKart.bottom - 12.0f - ty) / static_cast<float>((std::max)(1, k.yigin)));
    for (int r = 0; r < k.yigin; ++r) {
        const D2D1_RECT_F sr = KdasRect(cmpKart.left + 14.0f, ty, cmpKart.right - 14.0f, ty + satirH - 6.0f);
        c.Kutu(sr, 6.0f, tema.yuzey2, tema.kenarlik, 0.8f);

        std::wostringstream sKdas, sCpp;
        if (k.oneridenGeldi && k.etiketOgrNo[r] != 0u) {
            sKdas << L"#" << k.etiketOgrNo[r] << L" KDA-S: [";
        } else {
            sKdas << L"Satır " << r << L" KDA-S: [";
        }
        sCpp << L"         C++  : [";
        for (int j = 0; j < 4; ++j) {
            if (j > 0) { sKdas << L", "; sCpp << L", "; }
            sKdas << k.ciktiKdas[r * CIKIS + j];
            sCpp  << k.ciktiCpp[r * CIKIS + j];
        }
        sKdas << L", ...]";
        sCpp  << L", ...]";

        const float yari = (sr.bottom - sr.top) * 0.5f;
        c.Yazi(sKdas.str(), KdasRect(sr.left + 8.0f, sr.top + 2.0f, sr.right - 8.0f, sr.top + yari),
               c.mono11, tema.turkuaz);
        c.Yazi(sCpp.str(), KdasRect(sr.left + 8.0f, sr.top + yari, sr.right - 8.0f, sr.bottom - 2.0f),
               c.mono11, tema.yaziIkincil);
        ty += satirH;
    }
}

bool EkranKdasTikla(GuiDurum& d, int hitId, bool sagTik) {
    if (sagTik) {
        return false;
    }

    if (hitId >= HIT_KDAS_PE_BASE && hitId < HIT_KDAS_PE_BASE + 64) {
        const int idx = hitId - HIT_KDAS_PE_BASE;
        d.kdas.seciliSatir = idx / 8;
        d.kdas.seciliSutun = idx % 8;
        return true;
    }

    if (hitId == HIT_KDAS_BASA_DON) {
        KdasBasaDon(d);
        GunlukEkle(d, "KDA-S sistolik dizi başa alındı (Çevrim 0).");
        return true;
    }

    if (hitId == HIT_KDAS_ILERLE) {
        if (!d.kdas.hazir) {
            KdasBasaDon(d);
        }
        if (d.kdas.dizi.cevrimIlerle()) {
            GunlukEkle(d, "KDA-S çevrim " + std::to_string(d.kdas.dizi.olcum().cevrim) +
                          " (" + kampus::kda_s::DurumMetni(d.kdas.dizi.durum()) + ").");
        } else {
            GunlukEkle(d, "KDA-S işi tamamlandı.");
        }
        return true;
    }

    if (hitId == HIT_KDAS_SONA_GIT) {
        if (!d.kdas.hazir) {
            KdasBasaDon(d);
        }
        for (int adim = 0; adim < 4096 && d.kdas.dizi.cevrimIlerle(); ++adim) {
        }
        GunlukEkle(d, "KDA-S sona kadar yürütüldü (" +
                      std::to_string(d.kdas.dizi.olcum().cevrim) + " çevrim).");
        return true;
    }

    return false;
}

} // namespace gui
