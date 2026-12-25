#include "ekran_model.h"

#include <algorithm>
#include <cstdio>
#include <sstream>
#include <string>

namespace gui {

namespace {

enum EkranModelHit : int {
    HIT_MODEL_YENIDEN_EGIT = HIT_MODEL_BASE + 1,
    HIT_MODEL_GERI_DON     = HIT_MODEL_BASE + 2,
    HIT_MODEL_GERI_IPTAL   = HIT_MODEL_BASE + 3
};

D2D1_RECT_F ModelRect(float l, float t, float r, float b) {
    return D2D1::RectF(l, t, r, b);
}

void KpiKartiCiz(D2dCizici& c, const TemaPaleti& tema, D2D1_RECT_F r,
                 const std::wstring& baslik, const std::wstring& deger,
                 const std::wstring& altBilgi, D2D1_COLOR_F vurgu) {
    c.Kutu(r, 10.0f, tema.yuzey1, tema.kenarlik, 1.0f);
    c.Kutu(ModelRect(r.left, r.top + 10.0f, r.left + 4.0f, r.bottom - 10.0f),
           2.0f, vurgu, AlfaIle(vurgu, 0.0f), 0.0f);
    c.Yazi(baslik, ModelRect(r.left + 14.0f, r.top + 8.0f, r.right - 10.0f, r.top + 26.0f),
           c.govde12Kalin, tema.yaziIkincil);
    c.Yazi(deger, ModelRect(r.left + 14.0f, r.top + 28.0f, r.right - 10.0f, r.top + 58.0f),
           c.baslik20, vurgu);
    c.Yazi(altBilgi, ModelRect(r.left + 14.0f, r.bottom - 24.0f, r.right - 10.0f, r.bottom - 6.0f),
           c.mono11, tema.yaziSoluk);
}

} // namespace

void EkranModelCiz(D2dCizici& c,
                   const TemaPaleti& tema,
                   const GuiDurum& d,
                   D2D1_RECT_F alan,
                   HitListesi& hitler) {
    const float sol = alan.left + 16.0f;
    const float sag = alan.right - 16.0f;
    const float ust = alan.top + 12.0f;
    const float gen = sag - sol;

    const kampus::uygulama::ModelBilgisi bilgi = d.sistem.Motor().modelBilgisi();
    const kampus::yz::UyumModeli& model = d.sistem.Motor().model();

    c.Yazi(L"Uyum Ağı Model Yönetimi (32-32-2)",
           ModelRect(sol, ust, sag, ust + 28.0f), c.baslik20, tema.yaziAna);

    // Zorunlu uyari bandi: "Sentetik veriyle egitildi"
    const float uyariY = ust + 36.0f;
    const D2D1_RECT_F uyariKutu = ModelRect(sol, uyariY, sag, uyariY + 38.0f);
    c.Kutu(uyariKutu, 8.0f, AlfaIle(tema.amber, 0.14f), AlfaIle(tema.amber, 0.70f), 1.2f);
    c.Yazi(L"Uyarı: Sentetik veriyle eğitildi — Başarım ölçümleri sanal kampüs simülatörüne aittir; gerçek kampüs başarımı değildir.",
           ModelRect(uyariKutu.left + 14.0f, uyariKutu.top, uyariKutu.right - 14.0f, uyariKutu.bottom),
           c.govde12Kalin, tema.amber);

    // 5 KPI karti
    const float kpiY = uyariY + 50.0f;
    const float kpiH = 88.0f;
    const float kpiGap = 10.0f;
    const float kpiW = (gen - 4.0f * kpiGap) / 5.0f;

    const std::wstring oncekiStr = bilgi.oncekiVar
        ? (L"v" + std::to_wstring(bilgi.oncekiSurum)) : L"Yok";
    std::wstring son32Str = std::to_wstring(bilgi.son32Tamam) + L" / " + std::to_wstring(bilgi.son32Toplam);
    std::wstring son32Alt = L"Son 32 sonuç";
    if (bilgi.son32Toplam > 0) {
        char pctBuf[32]{};
        const double pct = (static_cast<double>(bilgi.son32Tamam) * 100.0) /
                           static_cast<double>(bilgi.son32Toplam);
        std::snprintf(pctBuf, sizeof(pctBuf), "Tamamlama: %%%.1f", pct);
        son32Alt = Utf8ToWide(pctBuf);
    }

    KpiKartiCiz(c, tema, ModelRect(sol, kpiY, sol + kpiW, kpiY + kpiH),
                L"Etkin Sürüm", L"v" + std::to_wstring(bilgi.surum),
                L"Tohum: " + std::to_wstring(bilgi.tohum), tema.mavi);
    KpiKartiCiz(c, tema, ModelRect(sol + (kpiW + kpiGap), kpiY, sol + 2.0f * kpiW + kpiGap, kpiY + kpiH),
                L"Önceki Sürüm", oncekiStr,
                bilgi.oncekiVar ? L"Geri dönülebilir" : L"Yedek sürüm yok", tema.mor);
    KpiKartiCiz(c, tema, ModelRect(sol + 2.0f * (kpiW + kpiGap), kpiY, sol + 3.0f * kpiW + 2.0f * kpiGap, kpiY + kpiH),
                L"Etiketli Sonuç", std::to_wstring(bilgi.etiketliSonuc),
                L"Eğitimde kullanılabilir", tema.turkuaz);
    KpiKartiCiz(c, tema, ModelRect(sol + 3.0f * (kpiW + kpiGap), kpiY, sol + 4.0f * kpiW + 3.0f * kpiGap, kpiY + kpiH),
                L"Yeni Sonuç", std::to_wstring(bilgi.yeniSonuc) + L" / 32",
                L"Son eğitimden beri", bilgi.yeniSonuc >= 32 ? tema.yesil : tema.amber);
    KpiKartiCiz(c, tema, ModelRect(sol + 4.0f * (kpiW + kpiGap), kpiY, sag, kpiY + kpiH),
                L"Son 32'de Tamamlanan", son32Str, son32Alt, tema.yesil);

    // Alt iki sutun: Sol (Egitim & Geri Alma + EgitimSonucu), Sag (Agirlik / Nicemleme Ozeti)
    const float anaY = kpiY + kpiH + 14.0f;
    const float anaH = alan.bottom - 14.0f - anaY;
    const float solW = gen * 0.56f;
    const float sagX = sol + solW + 14.0f;
    const float sagW = sag - sagX;

    // SOL KART
    const D2D1_RECT_F solKart = ModelRect(sol, anaY, sol + solW, anaY + anaH);
    c.Kutu(solKart, 10.0f, tema.yuzey1, tema.kenarlik, 1.0f);

    c.Yazi(L"Yeniden Eğitim ve Sürüm Kontrolü",
           ModelRect(solKart.left + 16.0f, solKart.top + 12.0f, solKart.right - 16.0f, solKart.top + 36.0f),
           c.altBaslik15, tema.yaziAna);

    // Yeni sonuc ilerleme cubugu (0..32) + deneme esigi bilgi satiri
    const float barY = solKart.top + 44.0f;
    c.Yazi(L"Otomatik / Manuel Eğitim Eşiği (32 yeni etiketli sonuç):",
           ModelRect(solKart.left + 16.0f, barY, solKart.right - 16.0f, barY + 20.0f),
           c.govde12Kalin, tema.yaziIkincil);
    const D2D1_RECT_F ilerKutu = ModelRect(solKart.left + 16.0f, barY + 24.0f, solKart.right - 16.0f, barY + 38.0f);
    c.Kutu(ilerKutu, 6.0f, tema.yuzey2, tema.kenarlik, 0.8f);
    const float oran = (std::min)(1.0f, static_cast<float>((std::max)(0, bilgi.yeniSonuc)) / 32.0f);
    if (oran > 0.01f) {
        const D2D1_COLOR_F bRenk = (bilgi.yeniSonuc >= 32) ? tema.yesil : tema.mavi;
        c.Kutu(ModelRect(ilerKutu.left, ilerKutu.top,
                         ilerKutu.left + (ilerKutu.right - ilerKutu.left) * oran, ilerKutu.bottom),
               6.0f, bRenk, AlfaIle(bRenk, 0.0f), 0.0f);
    }

    c.Yazi(L"Ağ, kişi ve kampüs geçmişini her öneride okur; yeniden eğitim olmadan da son sonuçlara göre puan değişir (rapor 4.0.4).",
           ModelRect(solKart.left + 16.0f, barY + 42.0f, solKart.right - 16.0f, barY + 74.0f),
           c.mono11, tema.yaziIkincil, DWRITE_TEXT_ALIGNMENT_LEADING,
           DWRITE_PARAGRAPH_ALIGNMENT_CENTER, true);

    // Dugmeler: "Yeniden Egit" ve "Onceki Surume Don" (ikinci tiklamada onay)
    const float btnY = barY + 80.0f;
    c.TintButon(ModelRect(solKart.left + 16.0f, btnY, solKart.left + 190.0f, btnY + 40.0f),
                L"Yeniden Eğit", tema.yesil, true,
                hitler.HoverMi(HIT_MODEL_YENIDEN_EGIT), hitler, HIT_MODEL_YENIDEN_EGIT);

    if (d.modelGeriOnayBekliyor && bilgi.oncekiVar) {
        c.TintButon(ModelRect(solKart.left + 202.0f, btnY, solKart.right - 104.0f, btnY + 40.0f),
                    L"Onayla: v" + std::to_wstring(bilgi.oncekiSurum) + L" Sürümüne Dön",
                    tema.kirmizi, true,
                    hitler.HoverMi(HIT_MODEL_GERI_DON), hitler, HIT_MODEL_GERI_DON);
        c.TintButon(ModelRect(solKart.right - 96.0f, btnY, solKart.right - 16.0f, btnY + 40.0f),
                    L"İptal", tema.kenarlikVurgu, false,
                    hitler.HoverMi(HIT_MODEL_GERI_IPTAL), hitler, HIT_MODEL_GERI_IPTAL);
    } else {
        c.TintButon(ModelRect(solKart.left + 202.0f, btnY, solKart.left + 402.0f, btnY + 40.0f),
                    L"Önceki Sürüme Dön", tema.amber, false,
                    hitler.HoverMi(HIT_MODEL_GERI_DON), hitler, HIT_MODEL_GERI_DON);
    }

    if (d.modelGeriOnayBekliyor && bilgi.oncekiVar) {
        c.Yazi(L"Onay gerekiyor: Önceki sürüme dönmek için düğmeye ikinci kez tıklayın.",
               ModelRect(solKart.left + 16.0f, btnY + 46.0f, solKart.right - 16.0f, btnY + 68.0f),
               c.govde12Kalin, tema.kirmizi);
    }

    // Son EgitimSonucu kutusu
    const float resY = btnY + 76.0f;
    const D2D1_RECT_F resKutu = ModelRect(solKart.left + 16.0f, resY, solKart.right - 16.0f, solKart.bottom - 16.0f);
    c.Kutu(resKutu, 8.0f, tema.yuzey2, tema.kenarlik, 1.0f);

    c.Yazi(L"Son Eğitim Sonucu",
           ModelRect(resKutu.left + 14.0f, resKutu.top + 10.0f, resKutu.right - 150.0f, resKutu.top + 32.0f),
           c.govde12Kalin, tema.yaziAna);

    if (!d.sonEgitimVar) {
        c.Yazi(L"Henüz yeniden eğitim çalıştırılmadı. 32 yeni sonuç biriktiğinde 'Yeniden Eğit' düğmesi aday modeli ayrı doğrulama verisinde sınar.",
               ModelRect(resKutu.left + 14.0f, resKutu.top + 40.0f, resKutu.right - 14.0f, resKutu.bottom - 38.0f),
               c.govde13, tema.yaziIkincil, DWRITE_TEXT_ALIGNMENT_LEADING,
               DWRITE_PARAGRAPH_ALIGNMENT_NEAR, true);
    } else {
        const wchar_t* durumStr = !d.sonEgitim.calisti
            ? L"ÇALIŞTIRILMADI"
            : (d.sonEgitim.kabulEdildi ? L"KABUL EDİLDİ" : L"REDDEDİLDİ");
        const D2D1_COLOR_F durumRnk = !d.sonEgitim.calisti
            ? tema.amber
            : (d.sonEgitim.kabulEdildi ? tema.yesil : tema.kirmizi);

        const D2D1_RECT_F rz = ModelRect(resKutu.right - 144.0f, resKutu.top + 8.0f, resKutu.right - 12.0f, resKutu.top + 32.0f);
        c.Kutu(rz, 6.0f, AlfaIle(durumRnk, 0.16f), AlfaIle(durumRnk, 0.70f), 1.0f);
        c.Yazi(durumStr, rz, c.mono11, durumRnk, DWRITE_TEXT_ALIGNMENT_CENTER);

        if (d.sonEgitim.calisti) {
            char hataBuf[96]{};
            std::snprintf(hataBuf, sizeof(hataBuf), "Eski Hata: %.4f   |   Yeni Hata: %.4f",
                          d.sonEgitim.eskiHata, d.sonEgitim.yeniHata);
            c.Yazi(Utf8ToWide(hataBuf),
                   ModelRect(resKutu.left + 14.0f, resKutu.top + 38.0f, resKutu.right - 14.0f, resKutu.top + 60.0f),
                   c.mono12, tema.mavi);
        }

        const std::wstring msg = d.sonEgitim.mesaj.empty()
            ? L"Eğitim mesajı yok."
            : Utf8ToWide(d.sonEgitim.mesaj);
        c.Yazi(msg,
               ModelRect(resKutu.left + 14.0f, resKutu.top + 64.0f, resKutu.right - 14.0f, resKutu.bottom - 34.0f),
               c.govde13, tema.yaziAna, DWRITE_TEXT_ALIGNMENT_LEADING,
               DWRITE_PARAGRAPH_ALIGNMENT_NEAR, true);
    }

    if (!d.modelDurumMesaji.empty()) {
        c.Yazi(Utf8ToWide(d.modelDurumMesaji),
               ModelRect(resKutu.left + 14.0f, resKutu.bottom - 28.0f, resKutu.right - 14.0f, resKutu.bottom - 6.0f),
               c.mono11, tema.turkuaz);
    }

    // SAG KART: Model Mimarisi & Tam Sayi Nicemleme Ozeti
    const D2D1_RECT_F sagKart = ModelRect(sagX, anaY, sagX + sagW, anaY + anaH);
    c.Kutu(sagKart, 10.0f, tema.yuzey1, tema.kenarlik, 1.0f);

    c.Yazi(L"Model Mimarisi & Tam Sayı (int8) Parametreleri",
           ModelRect(sagKart.left + 16.0f, sagKart.top + 12.0f, sagKart.right - 16.0f, sagKart.top + 36.0f),
           c.altBaslik15, tema.yaziAna);

    float sy = sagKart.top + 46.0f;
    auto ozetSatir = [&](const std::wstring& etiket, const std::wstring& deger, D2D1_COLOR_F rnk) {
        const D2D1_RECT_F r = ModelRect(sagKart.left + 16.0f, sy, sagKart.right - 16.0f, sy + 30.0f);
        c.Kutu(r, 6.0f, tema.yuzey2, tema.kenarlik, 0.7f);
        c.Yazi(etiket, ModelRect(r.left + 10.0f, r.top, r.left + 160.0f, r.bottom),
               c.govde12Kalin, tema.yaziIkincil);
        c.Yazi(deger, ModelRect(r.left + 162.0f, r.top, r.right - 10.0f, r.bottom),
               c.mono11, rnk, DWRITE_TEXT_ALIGNMENT_TRAILING);
        sy += 36.0f;
    };

    ozetSatir(L"Katman Yapısı", L"32 → 32 (ReLU) → 2 (Sigmoid)", tema.mavi);
    ozetSatir(L"Toplam Parametre", L"1.122 (1.088 ağırlık + 34 bias)", tema.yaziAna);
    ozetSatir(L"Ölçek Çarpanı",
              L"[" + std::to_wstring(model.carpan[0]) + L", " + std::to_wstring(model.carpan[1]) + L"]",
              tema.turkuaz);
    ozetSatir(L"Bit Kaydırma",
              L"[" + std::to_wstring(model.kaydirma[0]) + L", " + std::to_wstring(model.kaydirma[1]) + L"]",
              tema.turkuaz);
    ozetSatir(L"Çıkış Biası (q2)", L"[" + std::to_wstring(model.q2[0]) + L", " + std::to_wstring(model.q2[1]) + L"]", tema.amber);

    // Gizli katman w2 agirliklari ve q1 biaslari
    c.Yazi(L"Çıkış int8 ağırlıkları, 32 nöron (üst: kabul, alt: tamamlama):",
           ModelRect(sagKart.left + 16.0f, sy + 2.0f, sagKart.right - 16.0f, sy + 22.0f),
           c.govde12Kalin, tema.yaziIkincil);
    sy += 26.0f;

    const float wGap = 4.0f;
    const float wW = (sagW - 32.0f - 7.0f * wGap) / 8.0f;
    const float wH = (std::min)(38.0f, (sagKart.bottom - 48.0f - sy) / 4.0f - wGap);
    for (int i = 0; i < kampus::yz::GIZLI_SAYISI; ++i) {
        const float wx = sagKart.left + 16.0f + static_cast<float>(i % 8) * (wW + wGap);
        const float wy = sy + static_cast<float>(i / 8) * (wH + wGap);
        c.Kutu(ModelRect(wx, wy, wx + wW, wy + wH), 4.0f, tema.yuzey2, tema.kenarlik, 0.8f);
        for (int k = 0; k < kampus::yz::CIKTI_SAYISI; ++k) {
            const int val = static_cast<int>(model.w2[i][k]);
            const float ky = wy + static_cast<float>(k) * wH * 0.5f;
            c.Yazi(std::to_wstring(val), ModelRect(wx, ky, wx + wW, ky + wH * 0.5f),
                   c.mono11, val >= 0 ? tema.yesil : tema.kirmizi, DWRITE_TEXT_ALIGNMENT_CENTER);
        }
    }

    c.Yazi(L"Güvenlik: Aday model yalnızca ayrılmış veride daha iyiyse etkinleştirilir.",
           ModelRect(sagKart.left + 16.0f, sagKart.bottom - 44.0f, sagKart.right - 16.0f, sagKart.bottom - 10.0f),
           c.mono11, tema.yaziSoluk, DWRITE_TEXT_ALIGNMENT_LEADING, DWRITE_PARAGRAPH_ALIGNMENT_CENTER, true);
}

bool EkranModelTikla(GuiDurum& d, int hitId, bool sagTik) {
    if (sagTik) {
        return false;
    }

    if (hitId == HIT_MODEL_YENIDEN_EGIT) {
        d.modelGeriOnayBekliyor = false;
        d.modelDurumMesaji.clear();
        d.sonEgitim = d.sistem.Motor().yenidenEgit();
        d.sonEgitimVar = true;
        if (d.sonEgitim.kabulEdildi) {
            KdasBasaDon(d);
        }
        GunlukEkle(d, d.sonEgitim.mesaj.empty() ? "Yeniden eğitim tamamlandı." : d.sonEgitim.mesaj);
        return true;
    }

    if (hitId == HIT_MODEL_GERI_IPTAL) {
        d.modelGeriOnayBekliyor = false;
        d.modelDurumMesaji = "Önceki sürüme dönüş iptal edildi.";
        return true;
    }

    if (hitId == HIT_MODEL_GERI_DON) {
        const auto bilgi = d.sistem.Motor().modelBilgisi();
        if (!bilgi.oncekiVar) {
            d.modelGeriOnayBekliyor = false;
            d.modelDurumMesaji = "Geri dönülecek önceki model sürümü bulunmuyor.";
            GunlukEkle(d, d.modelDurumMesaji);
            return true;
        }
        if (!d.modelGeriOnayBekliyor) {
            d.modelGeriOnayBekliyor = true;
            d.modelDurumMesaji = "Onay için 'Önceki Sürüme Dön' düğmesine ikinci kez tıklayın.";
            return true;
        }
        d.modelGeriOnayBekliyor = false;
        if (d.sistem.Motor().modelGeri()) {
            KdasBasaDon(d);
            const auto yeniBilgi = d.sistem.Motor().modelBilgisi();
            d.modelDurumMesaji = "Önceki model sürümüne dönüldü (v" + std::to_string(yeniBilgi.surum) + ").";
            GunlukEkle(d, d.modelDurumMesaji);
        } else {
            const std::string& h = d.sistem.Motor().hata();
            d.modelDurumMesaji = h.empty() ? "Önceki sürüme dönülemedi." : h;
            GunlukEkle(d, d.modelDurumMesaji);
        }
        return true;
    }

    return false;
}

} // namespace gui
