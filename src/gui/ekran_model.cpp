#include "ekran_model.h"

#include "../yapay_zeka/anlam_agi.h"

#include <algorithm>
#include <cstdio>
#include <sstream>
#include <string>

namespace gui {

namespace {

enum EkranModelHit : int {
    HIT_MODEL_YENIDEN_EGIT = HIT_MODEL_BASE + 1,
    HIT_MODEL_GERI_DON     = HIT_MODEL_BASE + 2,
    HIT_MODEL_GERI_IPTAL   = HIT_MODEL_BASE + 3,
    HIT_MODEL_YZ           = HIT_MODEL_BASE + 4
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

    c.Yazi(L"Uyum Ağı: Öğrenme ve Model (32-32-2)",
           ModelRect(sol, ust, sag, ust + 28.0f), c.baslik20, tema.yaziAna);

    const bool yzAcik = d.sistem.Motor().yzAcik();
    c.TintButon(ModelRect(sag - 230.0f, ust - 2.0f, sag, ust + 30.0f), yzAcik ? L"Yapay Zekayı Kapat" : L"Yapay Zekayı Aç", yzAcik ? tema.kirmizi : tema.yesil, !yzAcik,
                hitler.HoverMi(HIT_MODEL_YZ), hitler, HIT_MODEL_YZ);

    // Zorunlu uyari bandi: "Sentetik veriyle egitildi"
    const float uyariY = ust + 36.0f;
    const D2D1_RECT_F uyariKutu = ModelRect(sol, uyariY, sag, uyariY + 38.0f);
    c.Kutu(uyariKutu, 8.0f, AlfaIle(tema.amber, 0.14f), AlfaIle(tema.amber, 0.70f), 1.2f);
    c.Yazi(L"Uyarı: Sentetik veriyle eğitildi — Başarım ölçümleri sanal kampüs simülatörüne aittir; gerçek kampüs başarımı değildir.",
           ModelRect(uyariKutu.left + 14.0f, uyariKutu.top, uyariKutu.right - 14.0f, uyariKutu.bottom),
           c.govde12Kalin, tema.amber);

    // 4 KPI karti
    const float kpiY = uyariY + 50.0f;
    const float kpiH = 88.0f;
    const float kpiGap = 10.0f;
    const float kpiW = (gen - 3.0f * kpiGap) / 4.0f;
    const auto kpi = [&](int i, const std::wstring& baslik, const std::wstring& deger, const std::wstring& alt, D2D1_COLOR_F renk) {
        const float x = sol + static_cast<float>(i) * (kpiW + kpiGap);
        KpiKartiCiz(c, tema, ModelRect(x, kpiY, x + kpiW, kpiY + kpiH), baslik, deger, alt, renk);
    };
    std::wstring son32Alt = L"Henüz sonuç yok";
    if (bilgi.son32Toplam > 0) son32Alt = L"Tamamlama: %" + std::to_wstring((bilgi.son32Tamam * 100 + bilgi.son32Toplam / 2) / bilgi.son32Toplam);
    kpi(0, L"Etkin Model", L"v" + std::to_wstring(bilgi.surum), bilgi.oncekiVar ? L"Önceki: v" + std::to_wstring(bilgi.oncekiSurum) : L"Başlangıç modeli", tema.mavi);
    kpi(1, L"Geçmişinden Öğrenilen Kişi", std::to_wstring(d.ogrenilenKisi), L"Her sonuçta güncellenir", tema.mor);
    kpi(2, L"Kayıtlı Sonuç", std::to_wstring(bilgi.etiketliSonuc), L"Kabul, ret ve tamamlama", tema.turkuaz);
    kpi(3, L"Son 32'de Tamamlanan", std::to_wstring(bilgi.son32Tamam) + L" / " + std::to_wstring(bilgi.son32Toplam), son32Alt, tema.yesil);

    const float anaY = kpiY + kpiH + 14.0f;
    const float anaH = alan.bottom - 14.0f - anaY;
    const float solW = gen * 0.56f;
    const float sagX = sol + solW + 14.0f;
    const float sagW = sag - sagX;

    // SOL KART: sonuclarin kisilerin puanina etkisi
    const float egitimH = 96.0f;
    const D2D1_RECT_F solKart = ModelRect(sol, anaY, sol + solW, anaY + anaH - egitimH - 12.0f);
    c.Kutu(solKart, 10.0f, tema.yuzey1, tema.kenarlik, 1.0f);
    const float ks = solKart.left + 16.0f, kg = solKart.right - 16.0f;
    c.Yazi(L"Geçmişten Öğrenme: Kişilerin Puanı Nasıl Değişti?",
           ModelRect(ks, solKart.top + 12.0f, kg, solKart.top + 36.0f), c.altBaslik15, tema.yaziAna);
    c.Yazi(L"Aynı koşullarda puan: kayıtlı sonuçlar olmasaydı → şimdi",
           ModelRect(ks, solKart.top + 38.0f, kg, solKart.top + 58.0f), c.govde12Kalin, tema.yaziIkincil);

    if (d.ogrenilenKisi == 0) {
        c.Yazi(L"Henüz sonuç yok. Bir öneriyi seçip tamamladığında veya reddettiğinde o kişinin puan değişimi burada görünür.",
               ModelRect(ks, solKart.top + 76.0f, kg, solKart.top + 126.0f),
               c.govde13, tema.yaziIkincil, DWRITE_TEXT_ALIGNMENT_LEADING, DWRITE_PARAGRAPH_ALIGNMENT_NEAR, true);
    }
    const float satirAdim = 38.0f;
    const float listeUst = solKart.top + 66.0f;
    const int sigan = (std::max)(0, static_cast<int>((solKart.bottom - 28.0f - listeUst) / satirAdim));
    const int satirSayisi = (std::min)({d.ogrenilenKisi, 8, sigan});
    for (int i = 0; i < satirSayisi; ++i) {
        const auto& o = d.ogrenilen[i];
        const int fark = o.simdiki - o.onceki;
        const D2D1_COLOR_F renk = fark > 0 ? tema.yesil : (fark < 0 ? tema.kirmizi : tema.yaziIkincil);
        const float y = listeUst + static_cast<float>(i) * satirAdim;
        const D2D1_RECT_F r = ModelRect(ks, y, kg, y + satirAdim - 5.0f);
        c.Kutu(r, 6.0f, tema.yuzey2, tema.kenarlik, 0.7f);
        const float puanSol = r.right - 178.0f;
        c.Yazi(L"#" + std::to_wstring(o.ogrNo), ModelRect(r.left + 10.0f, r.top, r.left + 96.0f, r.bottom), c.govde12Kalin, tema.yaziAna);
        std::wstring neden = std::to_wstring(o.oneri) + L" öneri: " + std::to_wstring(o.kabul) + L" kabul, " + std::to_wstring(o.oneri - o.kabul) + L" ret, " + std::to_wstring(o.tamam) + L" biten";
        c.Yazi(neden, ModelRect(r.left + 98.0f, r.top + 1.0f, puanSol - 6.0f, r.top + 17.0f), c.mono11, tema.yaziAna);
        c.Yazi(std::wstring(KategoriAdi(static_cast<std::uint32_t>(o.kategori))) + L", ~" + std::to_wstring(o.mesafe) + L" m",
               ModelRect(r.left + 98.0f, r.top + 16.0f, puanSol - 6.0f, r.bottom - 1.0f), c.mono11, tema.yaziIkincil);
        c.Yazi(std::to_wstring(o.onceki) + L" → " + std::to_wstring(o.simdiki), ModelRect(puanSol, r.top, r.right - 66.0f, r.bottom),
               c.mono12, tema.yaziAna, DWRITE_TEXT_ALIGNMENT_TRAILING);
        const D2D1_RECT_F rz = ModelRect(r.right - 58.0f, r.top + 5.0f, r.right - 6.0f, r.bottom - 5.0f);
        c.Kutu(rz, 5.0f, AlfaIle(renk, 0.16f), AlfaIle(renk, 0.60f), 0.9f);
        c.Yazi((fark > 0 ? L"+" : L"") + std::to_wstring(fark), rz, c.mono12, renk, DWRITE_TEXT_ALIGNMENT_CENTER);
    }
    if (d.ogrenilenKisi > 0) {
        std::wstring alt = L"Puan 0–255; iki puan da aynı modelle hesaplanır.";
        if (d.ogrenilenKisi > satirSayisi) alt += L" En çok değişen " + std::to_wstring(satirSayisi) + L" kişi gösteriliyor.";
        c.Yazi(alt, ModelRect(ks, solKart.bottom - 24.0f, kg, solKart.bottom - 6.0f), c.mono11, tema.yaziSoluk);
    }

    // SOL ALT: yeniden egitim (istege bagli)
    const D2D1_RECT_F egKart = ModelRect(sol, solKart.bottom + 12.0f, sol + solW, anaY + anaH);
    c.Kutu(egKart, 10.0f, tema.yuzey1, tema.kenarlik, 1.0f);
    const bool onay = d.modelGeriOnayBekliyor && bilgi.oncekiVar;
    const float btnUst = egKart.top + 12.0f, btnAlt = btnUst + 32.0f;
    c.Yazi(L"Yeniden Eğitim (isteğe bağlı)", ModelRect(ks, btnUst - 2.0f, ks + 220.0f, btnUst + 16.0f), c.govde12Kalin, tema.yaziAna);
    c.Yazi(L"Yeni sonuç: " + std::to_wstring(bilgi.yeniSonuc) + L" / 32", ModelRect(ks, btnUst + 16.0f, ks + 220.0f, btnAlt + 2.0f),
           c.mono11, bilgi.yeniSonuc >= 32 ? tema.yesil : tema.yaziIkincil);
    c.TintButon(ModelRect(kg - 316.0f, btnUst, kg - 196.0f, btnAlt), L"Yeniden Eğit", tema.yesil, false,
                hitler.HoverMi(HIT_MODEL_YENIDEN_EGIT), hitler, HIT_MODEL_YENIDEN_EGIT);
    if (onay) {
        c.TintButon(ModelRect(kg - 188.0f, btnUst, kg - 66.0f, btnAlt), L"Onayla: v" + std::to_wstring(bilgi.oncekiSurum), tema.kirmizi, true,
                    hitler.HoverMi(HIT_MODEL_GERI_DON), hitler, HIT_MODEL_GERI_DON);
        c.TintButon(ModelRect(kg - 58.0f, btnUst, kg, btnAlt), L"İptal", tema.kenarlikVurgu, false,
                    hitler.HoverMi(HIT_MODEL_GERI_IPTAL), hitler, HIT_MODEL_GERI_IPTAL);
    } else {
        c.TintButon(ModelRect(kg - 188.0f, btnUst, kg, btnAlt), L"Önceki Sürüme Dön", tema.amber, false,
                    hitler.HoverMi(HIT_MODEL_GERI_DON), hitler, HIT_MODEL_GERI_DON);
    }
    // Tek satir durum: onay > son islem > son egitim > aciklama
    std::wstring durum = L"Ağırlıkları değiştirir. Aday model ancak daha iyiyse kullanılır.";
    D2D1_COLOR_F durumRenk = tema.yaziIkincil;
    if (onay) { durum = L"Önceki sürüme dönmek için Onayla düğmesine bas."; durumRenk = tema.kirmizi; }
    else if (!d.modelDurumMesaji.empty()) durum = Utf8ToWide(d.modelDurumMesaji);
    else if (d.sonEgitimVar) {
        if (!d.sonEgitim.calisti) durum = L"Yeniden eğitim için en az 32 yeni sonuç gerekiyor; şu an " + std::to_wstring(bilgi.yeniSonuc) + L" var.";
        else {
            durum = Utf8ToWide(d.sonEgitim.mesaj);
            char h[64]{};
            std::snprintf(h, sizeof(h), " (hata %.4f → %.4f)", d.sonEgitim.eskiHata, d.sonEgitim.yeniHata);
            durum += Utf8ToWide(h);
            durumRenk = d.sonEgitim.kabulEdildi ? tema.yesil : tema.amber;
        }
    }
    c.Yazi(durum, ModelRect(ks, btnAlt + 8.0f, kg, egKart.bottom - 6.0f), c.mono11, durumRenk,
           DWRITE_TEXT_ALIGNMENT_LEADING, DWRITE_PARAGRAPH_ALIGNMENT_CENTER, true);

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
    ozetSatir(L"Çarpan / Kaydırma",
              L"[" + std::to_wstring(model.carpan[0]) + L", " + std::to_wstring(model.carpan[1]) + L"] / [" + std::to_wstring(model.kaydirma[0]) + L", " + std::to_wstring(model.kaydirma[1]) + L"]",
              tema.turkuaz);
    ozetSatir(L"Çıkış Biası (q2)", L"[" + std::to_wstring(model.q2[0]) + L", " + std::to_wstring(model.q2[1]) + L"]", tema.amber);

    // Ikinci ag: agirliklari programla gelir, bu ekrandaki yeniden egitim onu degistirmez
    constexpr int anlamParametre = (kampus::yz::ANLAM_GIRIS + 1) * kampus::yz::ANLAM_GIZLI + (kampus::yz::ANLAM_GIZLI + 1) * kampus::yz::ANLAM_CIKTI;
    const D2D1_RECT_F anlam = ModelRect(sagKart.left + 16.0f, sy, sagKart.right - 16.0f, sy + 42.0f);
    c.Kutu(anlam, 6.0f, AlfaIle(tema.mor, 0.10f), AlfaIle(tema.mor, 0.55f), 1.0f);
    c.Yazi(L"Anlam Ağı: cümleden tür, aciliyet, bina", ModelRect(anlam.left + 10.0f, anlam.top + 3.0f, anlam.right - 10.0f, anlam.top + 22.0f), c.govde12Kalin, tema.mor);
    c.Yazi(std::to_wstring(kampus::yz::ANLAM_GIRIS) + L" → " + std::to_wstring(kampus::yz::ANLAM_GIZLI) + L" → " + std::to_wstring(kampus::yz::ANLAM_CIKTI) + L"  •  " +
               std::to_wstring(anlamParametre / 1000) + L"." + std::to_wstring(anlamParametre % 1000) + L" parametre  •  int8",
           ModelRect(anlam.left + 10.0f, anlam.top + 21.0f, anlam.right - 10.0f, anlam.bottom - 3.0f), c.mono11, tema.yaziAna);
    sy += 48.0f;

    // Gizli katman w2 agirliklari ve q1 biaslari
    c.Yazi(L"Uyum Ağı çıkış ağırlıkları (üst: kabul, alt: tamamlama):",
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
            OgrenilenleriYenile(d);
        }
        OlayEkle(d, d.sonEgitim.mesaj.empty() ? "Yeniden eğitim tamamlandı." : d.sonEgitim.mesaj,
                 !d.sonEgitim.calisti ? std::string() : "sonuç sayısı " + std::to_string(d.sistem.Motor().modelBilgisi().etiketliSonuc) +
                 ", eski hata " + std::to_string(d.sonEgitim.eskiHata) + ", yeni hata " + std::to_string(d.sonEgitim.yeniHata));
        return true;
    }

    if (hitId == HIT_MODEL_YZ) {
        const bool acik = !d.sistem.Motor().yzAcik();
        d.sistem.Motor().yzAyarla(acik);
        d.yardimVar = false;
        d.yardimMesaj.clear();
        d.modelDurumMesaji = acik ? "Yapay zeka açıldı." : "Yapay zeka kapatıldı: cümle anlaşılmaz, hiçbir talep eşleştirilemez.";
        OlayEkle(d, d.modelDurumMesaji);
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
            OgrenilenleriYenile(d);
            const auto yeniBilgi = d.sistem.Motor().modelBilgisi();
            d.modelDurumMesaji = "Önceki model sürümüne dönüldü (v" + std::to_string(yeniBilgi.surum) + ").";
            OlayEkle(d, d.modelDurumMesaji);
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
