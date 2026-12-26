#include "ekran_oneri.h"
#include "ekran_hesap.h"

#include <algorithm>
#include <cstdio>
#include <sstream>
#include <string>

#include "../asm_cekirdek/paket_asm.h"

namespace gui {

namespace {

enum EkranOneriHit : int {
    HIT_ONERI_GERI         = HIT_ONERI_BASE + 1,
    HIT_ONERI_YENILE       = HIT_ONERI_BASE + 2,
    HIT_ONERI_EN_ACIL      = HIT_ONERI_BASE + 3,
    HIT_ONERI_TAMAMLANDI   = HIT_ONERI_BASE + 4,
    HIT_ONERI_YARIDA       = HIT_ONERI_BASE + 5,
    HIT_ONERI_ESLESEN_ROTA = HIT_ONERI_BASE + 6,
    HIT_ONERI_ROTA_BASE    = HIT_ONERI_BASE + 20, // +0..+2
    HIT_ONERI_SEC_BASE     = HIT_ONERI_BASE + 30, // +0..+2
    HIT_ONERI_RED_BASE     = HIT_ONERI_BASE + 40, // +0..+2
    HIT_ONERI_HESABA_GEC   = HIT_ONERI_BASE + 50  // sunum: teklif alan kisinin hesabina gecis
};

D2D1_RECT_F OneriRect(float l, float t, float r, float b) {
    return D2D1::RectF(l, t, r, b);
}

const wchar_t* TalepDurumMetni(kampus::yz::TalepDurumu durum) {
    switch (durum) {
        case kampus::yz::TalepDurumu::ACIK:     return L"AÇIK";
        case kampus::yz::TalepDurumu::ONERILDI: return L"TEKLİFTE";
        case kampus::yz::TalepDurumu::ESLESTI:  return L"EŞLEŞTİ";
        case kampus::yz::TalepDurumu::TAMAM:    return L"TAMAMLANDI";
        default:                                return L"BİLİNMİYOR";
    }
}

D2D1_COLOR_F TalepDurumRengi(kampus::yz::TalepDurumu durum, const TemaPaleti& tema) {
    switch (durum) {
        case kampus::yz::TalepDurumu::ACIK:     return tema.mavi;
        case kampus::yz::TalepDurumu::ONERILDI: return tema.amber;
        case kampus::yz::TalepDurumu::ESLESTI:  return tema.yesil;
        case kampus::yz::TalepDurumu::TAMAM:    return tema.turkuaz;
        default:                                return tema.yaziIkincil;
    }
}

const wchar_t* UyumEtiketi(int puan) {
    if (puan >= UYUM_YUKSEK) return L"Uyum: Yüksek";
    if (puan >= UYUM_ORTA) return L"Uyum: Orta";
    return L"Uyum: Düşük";
}

D2D1_COLOR_F UyumRengi(int puan, const TemaPaleti& tema) {
    if (puan >= UYUM_YUKSEK) return tema.yesil;
    if (puan >= UYUM_ORTA) return tema.amber;
    return tema.kirmizi;
}

void RozetCiz(D2dCizici& c, D2D1_RECT_F r, const std::wstring& metin, D2D1_COLOR_F renk) {
    c.Kutu(r, 7.0f, AlfaIle(renk, 0.16f), AlfaIle(renk, 0.65f), 1.0f);
    c.Yazi(metin, r, c.govde12Kalin, renk, DWRITE_TEXT_ALIGNMENT_CENTER);
}

std::wstring RotaOzetMetni(const kampus::veri::YolSonucu& yol) {
    if (!yol.bulundu || yol.yolUzunlugu <= 0) {
        return L"Rota hesaplanamadı";
    }
    std::wostringstream oss;
    for (int i = 0; i < yol.yolUzunlugu; ++i) {
        oss << L"B" << yol.yol[i];
        if (i + 1 < yol.yolUzunlugu) oss << L" → ";
    }
    oss << L" (" << yol.toplamMesafe << L" m)";
    return oss.str();
}

} // namespace

void OneriEkraniGuncelle(GuiDurum& d) {
    if (d.seciliTalepNo == 0u) {
        d.seciliTalepVar = false;
        return;
    }
    kampus::uygulama::TalepBilgisi bilgi{};
    if (d.sistem.Motor().talepGetir(d.seciliTalepNo, bilgi)) {
        d.seciliTalep = bilgi;
        d.seciliTalepVar = true;
        // Geri alma sonrasinda ekrandaki kartlar eski olabilir: teklif edilen kisiyle uyusmuyorsa gosterilmez.
        if (bilgi.teklifNo != 0u && (d.sonOneri.kartSayisi == 0 || d.sonOneri.kartlar[0].ogrNo != bilgi.teklifNo)) {
            d.sonOneriVar = false;
            d.oneriDurumMesaji = "Teklif #" + std::to_string(bilgi.teklifNo) + " numaralı destekçide bekliyor. Ayrıntı için Yeniden Puanla'ya bas.";
        } else if (bilgi.teklifNo == 0u && bilgi.durum == kampus::yz::TalepDurumu::ACIK && d.sonOneri.kartSayisi > 0) {
            d.sonOneriVar = false;                   // geri alinan islem: bekleyen teklif yok
            d.oneriDurumMesaji = "Bu talep için bekleyen teklif yok. Yeniden Puanla'ya basınca yapay zeka yeni teklif gönderir.";
        }
    } else {
        d.seciliTalepVar = false;
        d.seciliTalepNo = 0u;
        d.sonOneriVar = false;
    }
}

void OneriEkraniAc(GuiDurum& d, std::uint32_t talepNo) {
    d.oneriDurumMesaji.clear();
    d.odakliGirdiId = -1;

    kampus::uygulama::TalepBilgisi mevcut{};
    if (talepNo != 0u && d.sistem.Motor().talepGetir(talepNo, mevcut)) {
        d.seciliTalepNo = mevcut.no;
        d.seciliTalep = mevcut;
        d.seciliTalepVar = true;
        if (mevcut.durum == kampus::yz::TalepDurumu::ESLESTI ||
            mevcut.durum == kampus::yz::TalepDurumu::TAMAM) {
            d.aktifEkran = EKRAN_ONERI;
            CanliOzetYenile(d);
            return;
        }
    }

    kampus::uygulama::OneriSonucu sonuc{};
    const bool ok = d.sistem.Motor().teklifGonder(sonuc, talepNo);
    if (ok) {
        d.sonOneri = sonuc;
        d.sonOneriVar = true;
        d.seciliTalepNo = sonuc.talepNo;
        OneriEkraniGuncelle(d);
        KdasBasaDon(d);
        if (sonuc.kartSayisi == 0) {
            d.oneriDurumMesaji = sonuc.mesaj.empty()
                ? "Şu anda uygun destekçi yok. Talebin sırada bekliyor."
                : sonuc.mesaj;
        } else {
            OlayEkle(d, "Talep #" + std::to_string(sonuc.talepNo) +
                        ": yapay zeka teklifi destekçi #" + std::to_string(sonuc.kartlar[0].ogrNo) + " numaraya gönderdi.",
                     "aday " + std::to_string(sonuc.uygunAday) + ", model v" + std::to_string(d.sistem.Motor().modelBilgisi().surum));
        }
    } else {
        d.sonOneri = sonuc;
        d.sonOneriVar = (sonuc.talepNo != 0u || !sonuc.mesaj.empty());
        const std::string& h = d.sistem.Motor().hata();
        d.oneriDurumMesaji = !h.empty() ? h : (!sonuc.mesaj.empty() ? sonuc.mesaj : "Öneri üretilecek açık talep yok.");
        if (talepNo != 0u) {
            d.seciliTalepNo = talepNo;
            OneriEkraniGuncelle(d);
        } else {
            d.seciliTalepVar = false;
            d.seciliTalepNo = 0u;
        }
        const auto& e = sonuc.elenen;
        OlayEkle(d, d.oneriDurumMesaji, sonuc.talepNo == 0u ? std::string() : "talep #" + std::to_string(sonuc.talepNo) +
                 ", elenen: reddeden " + std::to_string(e.reddetti) + ", yol yok " + std::to_string(e.yolYok) + ", görev sınırı " + std::to_string(e.gorevSiniri) +
                 ", yetkinlik " + std::to_string(e.yetkinlik) + ", uygunluk " + std::to_string(e.uygunluk));
    }

    CanliOzetYenile(d);
    d.aktifEkran = EKRAN_ONERI;
}

void EkranOneriCiz(D2dCizici& c,
                   const TemaPaleti& tema,
                   const GuiDurum& d,
                   D2D1_RECT_F alan,
                   HitListesi& hitler) {
    const float sol = alan.left + 16.0f;
    const float sag = alan.right - 16.0f;
    const float ust = alan.top + 12.0f;
    const float gen = sag - sol;

    // Baslik + "Yapay zeka onerisi" etiketi + sag dugmeler
    c.Yazi(L"Eşleştirme Ayrıntısı", OneriRect(sol, ust, sol + 270.0f, ust + 30.0f),
           c.baslik20, tema.yaziAna);
    RozetCiz(c, OneriRect(sol + 276.0f, ust + 2.0f, sol + 416.0f, ust + 28.0f),
             d.sistem.Motor().yzAcik() ? L"Yapay zeka açık" : L"Yapay zeka kapalı", d.sistem.Motor().yzAcik() ? tema.mor : tema.kirmizi);

    c.TintButon(OneriRect(sag - 296.0f, ust, sag - 154.0f, ust + 32.0f),
                L"Yeniden Puanla", tema.mavi, false,
                hitler.HoverMi(HIT_ONERI_YENILE), hitler, HIT_ONERI_YENILE);
    c.TintButon(OneriRect(sag - 144.0f, ust, sag, ust + 32.0f),
                L"← Taleplere Dön", tema.kenarlikVurgu, false,
                hitler.HoverMi(HIT_ONERI_GERI), hitler, HIT_ONERI_GERI);

    // Secili talep ozet karti
    const float ozetY = ust + 42.0f;
    const float ozetH = d.sunumModu ? 98.0f : 84.0f;
    const D2D1_RECT_F ozetKutu = OneriRect(sol, ozetY, sag, ozetY + ozetH);
    c.Kutu(ozetKutu, 10.0f, tema.yuzey1, tema.kenarlik, 1.0f);

    if (!d.seciliTalepVar) {
        c.Yazi(L"Seçili talep yok. Aktif Talepler ekranından bir talep için 'Eşleştir' düğmesini kullanın.",
               OneriRect(sol + 16.0f, ozetY + 12.0f, sag - 210.0f, ozetY + ozetH - 12.0f),
               c.govde13, tema.yaziIkincil, DWRITE_TEXT_ALIGNMENT_LEADING,
               DWRITE_PARAGRAPH_ALIGNMENT_CENTER, true);
        c.TintButon(OneriRect(sag - 196.0f, ozetY + 22.0f, sag - 16.0f, ozetY + 58.0f),
                    L"En Acil Talebi Eşleştir", tema.yesil, true,
                    hitler.HoverMi(HIT_ONERI_EN_ACIL), hitler, HIT_ONERI_EN_ACIL);
        if (!d.oneriDurumMesaji.empty()) {
            c.Yazi(Utf8ToWide(d.oneriDurumMesaji),
                   OneriRect(sol, ozetY + ozetH + 16.0f, sag, ozetY + ozetH + 56.0f),
                   c.govde13, tema.amber, DWRITE_TEXT_ALIGNMENT_LEADING,
                   DWRITE_PARAGRAPH_ALIGNMENT_NEAR, true);
        }
        return;
    }

    const kampus::PaketVerisi pv = kampus::asm_cekirdek::Coz_ASM(d.seciliTalep.paket32);
    const std::uint32_t bugun = d.sistem.Motor().bugun();
    const std::uint32_t bekleme = (bugun >= d.seciliTalep.acilisGun)
        ? (bugun - d.seciliTalep.acilisGun) : 0u;
    const bool refakat = (pv.bayrak & kampus::BAYRAK_REFAKAT) != 0u;

    std::wostringstream s1;
    s1 << L"Talep #" << d.seciliTalep.no
       << L"  •  " << KategoriAdi(pv.kategori)
       << L"  •  " << BinaAdi(pv.bina)
       << L"  •  Öğrenci #" << d.seciliTalep.ogrNo;
    c.Yazi(s1.str(),
           OneriRect(sol + 16.0f, ozetY + 10.0f, sag - 270.0f, ozetY + 34.0f),
           c.altBaslik15, tema.yaziAna);

    std::wostringstream s2;
    s2 << L"Aciliyet " << static_cast<unsigned>(pv.aciliyet) << L"/15"
       << L"  •  Bekleme: " << bekleme << L" gün"
       << L"  •  Dönem: " << static_cast<unsigned>(pv.donem)
       << L"  •  Öncelik: " << d.seciliTalep.oncelik;
    c.Yazi(s2.str(),
           OneriRect(sol + 16.0f, ozetY + 38.0f, sag - 270.0f, ozetY + 60.0f),
           c.mono12, tema.yaziIkincil);

    if (d.sunumModu && d.sonOneriVar && d.sonOneri.talepNo == d.seciliTalep.no) {
        char kdasBuf[128]{};
        std::snprintf(kdasBuf, sizeof(kdasBuf),
                      "Sunum — Puanlanan aday: %d | KDA-S: %u çevrim, %u karo, doluluk %%%.1f",
                      d.sonOneri.uygunAday,
                      d.sonOneri.olcum.cevrim,
                      d.sonOneri.olcum.karo,
                      d.sonOneri.olcum.doluluk() * 100.0);
        c.Yazi(Utf8ToWide(kdasBuf),
               OneriRect(sol + 16.0f, ozetY + 64.0f, sag - 16.0f, ozetY + ozetH - 8.0f),
               c.mono11, tema.mor);
    }

    RozetCiz(c, OneriRect(sag - 126.0f, ozetY + 12.0f, sag - 14.0f, ozetY + 38.0f),
             TalepDurumMetni(d.seciliTalep.durum), TalepDurumRengi(d.seciliTalep.durum, tema));
    if (refakat) {
        RozetCiz(c, OneriRect(sag - 260.0f, ozetY + 12.0f, sag - 134.0f, ozetY + 38.0f),
                 L"Engelsiz Refakat", tema.yesil);
    }

    const float anaY = ozetY + ozetH + 14.0f;
    const float altY = alan.bottom - 14.0f;

    // Durum 1: Talep ESLESTI -> Tamamlandi ve Yarida kaldi dugmeleri
    if (d.seciliTalep.durum == kampus::yz::TalepDurumu::ESLESTI) {
        const D2D1_RECT_F esKart = OneriRect(sol, anaY, sag, anaY + 240.0f);
        c.Kutu(esKart, 12.0f, tema.yuzey1, AlfaIle(tema.yesil, 0.70f), 1.4f);

        c.Yazi(L"Eşleşme Onaylandı — Destekçi #" + std::to_wstring(d.seciliTalep.destekciNo),
               OneriRect(esKart.left + 20.0f, esKart.top + 18.0f, esKart.right - 20.0f, esKart.top + 46.0f),
               c.baslik20, tema.yesil);

        kampus::yz::DestekciKaydi dk{};
        std::uint32_t dkPaket = 0u;
        std::wstring destekciDetay = L"Destekçi #" + std::to_wstring(d.seciliTalep.destekciNo);
        if (d.sistem.Motor().destekciGetir(d.seciliTalep.destekciNo, dk, dkPaket)) {
            const kampus::PaketVerisi dpv = kampus::asm_cekirdek::Coz_ASM(dkPaket);
            destekciDetay += L"  •  Konum: " + std::wstring(BinaAdi(dpv.bina)) +
                             L"  •  Aktif görev: " + std::to_wstring(static_cast<unsigned>(dk.aktifGorev));
        }
        c.Yazi(destekciDetay,
               OneriRect(esKart.left + 20.0f, esKart.top + 54.0f, esKart.right - 20.0f, esKart.top + 78.0f),
               c.govde13, tema.yaziAna);

        kampus::veri::YolSonucu yol{};
        d.sistem.Motor().rota(d.seciliTalep.no, d.seciliTalep.destekciNo, yol);
        c.Yazi(L"Buluşma Rotası: " + RotaOzetMetni(yol) +
               (refakat ? L" (Engelsiz)" : L" (En kısa Dijkstra)"),
               OneriRect(esKart.left + 20.0f, esKart.top + 84.0f, esKart.right - 20.0f, esKart.top + 110.0f),
               c.mono12, tema.turkuaz);

        c.Yazi(d.seciliTalep.bildirildi ? L"Yardım eden işi bitirdiğini bildirdi; yardım isteyenin onayı bekleniyor." : L"Yardım süreci bittiğinde sonucu aşağıdan kaydedin. Kaydedilen sonuç geri bildirim olarak saklanır.",
               OneriRect(esKart.left + 20.0f, esKart.top + 120.0f, esKart.right - 20.0f, esKart.top + 150.0f),
               c.govde13, tema.yaziIkincil, DWRITE_TEXT_ALIGNMENT_LEADING,
               DWRITE_PARAGRAPH_ALIGNMENT_CENTER, true);

        const float by = esKart.top + 172.0f;
        c.TintButon(OneriRect(esKart.left + 20.0f, by, esKart.left + 220.0f, by + 42.0f),
                    L"Tamamlandı", tema.yesil, true,
                    hitler.HoverMi(HIT_ONERI_TAMAMLANDI), hitler, HIT_ONERI_TAMAMLANDI);
        c.TintButon(OneriRect(esKart.left + 234.0f, by, esKart.left + 434.0f, by + 42.0f),
                    L"Yarıda Kaldı", tema.kirmizi, false,
                    hitler.HoverMi(HIT_ONERI_YARIDA), hitler, HIT_ONERI_YARIDA);
        c.TintButon(OneriRect(esKart.left + 448.0f, by, esKart.left + 668.0f, by + 42.0f),
                    L"Haritada Rotayı Gör →", tema.turkuaz, false,
                    hitler.HoverMi(HIT_ONERI_ESLESEN_ROTA), hitler, HIT_ONERI_ESLESEN_ROTA);

        if (!d.oneriDurumMesaji.empty()) {
            c.Yazi(Utf8ToWide(d.oneriDurumMesaji),
                   OneriRect(sol, esKart.bottom + 14.0f, sag, altY),
                   c.govde13, tema.yaziIkincil, DWRITE_TEXT_ALIGNMENT_LEADING,
                   DWRITE_PARAGRAPH_ALIGNMENT_NEAR, true);
        }
        return;
    }

    // Durum 2: Talep TAMAM
    if (d.seciliTalep.durum == kampus::yz::TalepDurumu::TAMAM) {
        const D2D1_RECT_F tmKart = OneriRect(sol, anaY, sag, anaY + 150.0f);
        c.Kutu(tmKart, 12.0f, tema.yuzey1, AlfaIle(tema.turkuaz, 0.70f), 1.3f);
        c.Yazi(L"Bu talep tamamlandı ve geçmişe eklendi.",
               OneriRect(tmKart.left + 20.0f, tmKart.top + 22.0f, tmKart.right - 20.0f, tmKart.top + 52.0f),
               c.baslik20, tema.turkuaz);
        c.TintButon(OneriRect(tmKart.left + 20.0f, tmKart.top + 82.0f, tmKart.left + 240.0f, tmKart.top + 122.0f),
                    L"Sıradaki Talebi Eşleştir", tema.mavi, true,
                    hitler.HoverMi(HIT_ONERI_EN_ACIL), hitler, HIT_ONERI_EN_ACIL);
        return;
    }

    // Durum 3: Aday kartlari (en fazla 3) veya bos/elenme gorunumu
    const bool adayVar = d.sonOneriVar && d.sonOneri.talepNo == d.seciliTalep.no && d.sonOneri.kartSayisi > 0;
    const auto& el = d.sonOneri.elenen;

    if (!adayVar) {
        const D2D1_RECT_F bosKart = OneriRect(sol, anaY, sag, altY - 10.0f);
        c.Kutu(bosKart, 12.0f, tema.yuzey1, tema.kenarlik, 1.0f);

        const std::wstring anaMesaj = !d.oneriDurumMesaji.empty()
            ? Utf8ToWide(d.oneriDurumMesaji)
            : (!d.sonOneri.mesaj.empty()
                ? Utf8ToWide(d.sonOneri.mesaj)
                : L"Şu anda uygun destekçi yok. Talebin sırada bekliyor.");
        c.Yazi(anaMesaj,
               OneriRect(bosKart.left + 22.0f, bosKart.top + 24.0f, bosKart.right - 22.0f, bosKart.top + 68.0f),
               c.altBaslik15, tema.amber, DWRITE_TEXT_ALIGNMENT_LEADING,
               DWRITE_PARAGRAPH_ALIGNMENT_CENTER, true);

        c.Yazi(L"Elenme Nedenleri ve Sayıları",
               OneriRect(bosKart.left + 22.0f, bosKart.top + 80.0f, bosKart.right - 22.0f, bosKart.top + 104.0f),
               c.govde12Kalin, tema.yaziAna);

        struct ElenOge { const wchar_t* ad; int sayi; };
        const ElenOge elenenler[8] = {
            { L"Kendisi",           el.kendisi },
            { L"Reddetti",          el.reddetti },
            { L"Yol yok",           el.yolYok },
            { L"Görev sınırı",      el.gorevSiniri },
            { L"Yetkinlik yok",     el.yetkinlik },
            { L"Uygunluk (Boole)",  el.uygunluk },
            { L"Haftalık sınır",    el.haftalikSinir },
            { L"Başka teklifte",    el.teklifBekliyor }
        };

        const float pillGap = 10.0f;
        const float pillW = (bosKart.right - bosKart.left - 44.0f - 3.0f * pillGap) / 4.0f;
        for (int i = 0; i < 8; ++i) {
            const int col = i % 4;
            const int row = i / 4;
            const float px = bosKart.left + 22.0f + static_cast<float>(col) * (pillW + pillGap);
            const float py = bosKart.top + 114.0f + static_cast<float>(row) * 74.0f;
            const D2D1_RECT_F pr = OneriRect(px, py, px + pillW, py + 62.0f);
            const D2D1_COLOR_F rnk = (elenenler[i].sayi > 0) ? tema.kirmizi : tema.kenarlik;
            c.Kutu(pr, 8.0f, tema.yuzey2, rnk, elenenler[i].sayi > 0 ? 1.2f : 0.8f);
            c.Yazi(elenenler[i].ad, OneriRect(pr.left + 10.0f, pr.top + 8.0f, pr.right - 10.0f, pr.top + 28.0f),
                   c.govde12Kalin, tema.yaziIkincil, DWRITE_TEXT_ALIGNMENT_CENTER);
            c.Yazi(std::to_wstring(elenenler[i].sayi),
                   OneriRect(pr.left + 10.0f, pr.top + 28.0f, pr.right - 10.0f, pr.bottom - 6.0f),
                   c.baslik20, elenenler[i].sayi > 0 ? tema.kirmizi : tema.yaziSoluk,
                   DWRITE_TEXT_ALIGNMENT_CENTER);
        }
        return;
    }

    // En fazla 3 aday karti (kompakt yukseklik: gereksiz dikey bosluk olmadan)
    const int adet = (std::min)(d.sonOneri.kartSayisi, 3);
    const float kartGap = 14.0f;
    const float kartW = (gen - 2.0f * kartGap) / 3.0f;
    const float altSeritH = 68.0f;
    const float maksKartH = (altY - altSeritH - 12.0f) - anaY;
    const float kartH = (std::max)(336.0f, (std::min)(maksKartH, 352.0f));
    const float kartAlt = anaY + kartH;

    for (int i = 0; i < adet; ++i) {
        const auto& k = d.sonOneri.kartlar[i];
        const float kx = sol + static_cast<float>(i) * (kartW + kartGap);
        const D2D1_RECT_F kr = OneriRect(kx, anaY, kx + kartW, kartAlt);
        const D2D1_COLOR_F uyumRenk = UyumRengi(k.puan, tema);

        c.Kutu(kr, 12.0f, tema.yuzey1, i == 0 ? AlfaIle(uyumRenk, 0.70f) : tema.kenarlik,
               i == 0 ? 1.4f : 1.0f);

        // Ust sira: sira rozeti + ogrenci no
        RozetCiz(c, OneriRect(kr.left + 14.0f, kr.top + 12.0f, kr.left + 72.0f, kr.top + 36.0f),
                 i == 0 ? std::wstring(L"SEÇİLEN") : std::to_wstring(i + 1) + L". sıra", i == 0 ? tema.mor : tema.yaziIkincil);
        c.Yazi(L"Öğrenci #" + std::to_wstring(k.ogrNo),
               OneriRect(kr.left + 80.0f, kr.top + 12.0f, kr.right - 14.0f, kr.top + 36.0f),
               c.altBaslik15, tema.yaziAna);

        // Uyum rozeti (+ yalnizca sunumModu acikken sayisal puan)
        const float uyumY = kr.top + 44.0f;
        if (d.sunumModu) {
            const float halfW = (kartW - 36.0f) * 0.56f;
            RozetCiz(c, OneriRect(kr.left + 14.0f, uyumY, kr.left + 14.0f + halfW, uyumY + 28.0f),
                     UyumEtiketi(k.puan), uyumRenk);
            RozetCiz(c, OneriRect(kr.left + 22.0f + halfW, uyumY, kr.right - 14.0f, uyumY + 28.0f),
                     L"Puan: " + std::to_wstring(k.puan) + L"/255", tema.mor);
        } else {
            RozetCiz(c, OneriRect(kr.left + 14.0f, uyumY, kr.right - 14.0f, uyumY + 28.0f),
                     UyumEtiketi(k.puan), uyumRenk);
        }

        // Gerekce satirlari
        float sy = uyumY + 36.0f;
        auto bilgiSatiri = [&](const std::wstring& baslik, const std::wstring& deger, D2D1_COLOR_F degerRenk) {
            const D2D1_RECT_F sr = OneriRect(kr.left + 14.0f, sy, kr.right - 14.0f, sy + 29.0f);
            c.Kutu(sr, 6.0f, tema.yuzey2, tema.kenarlik, 0.7f);
            c.Yazi(baslik, OneriRect(sr.left + 10.0f, sr.top, sr.left + 110.0f, sr.bottom),
                   c.govde12Kalin, tema.yaziIkincil);
            c.Yazi(deger, OneriRect(sr.left + 112.0f, sr.top, sr.right - 10.0f, sr.bottom),
                   c.mono12, degerRenk, DWRITE_TEXT_ALIGNMENT_TRAILING);
            sy += 34.0f;
        };

        bilgiSatiri(L"Mesafe",
                    std::wstring(BinaAdi(static_cast<std::uint32_t>((std::max)(0, k.bina)))) + L" • " +
                    std::to_wstring(k.mesafe) + L" m",
                    tema.yaziAna);
        bilgiSatiri(L"Ortak Saat", std::to_wstring(k.ortakSaat) + L" saat", tema.turkuaz);
        bilgiSatiri(L"Aktif Görev", std::to_wstring(k.aktifGorev) + L" görev",
                    k.aktifGorev >= 3 ? tema.amber : tema.yaziAna);
        if (k.yeniGonullu) {
            bilgiSatiri(L"Geçmiş", L"Yeni gönüllü", tema.mavi);
        } else {
            bilgiSatiri(L"Kabul Geçmişi", L"%" + std::to_wstring(k.kabulYuzde),
                        k.kabulYuzde >= 70 ? tema.yesil : tema.yaziAna);
        }

        // Kisa gerekce cumlesi
        std::wostringstream gerekce;
        const auto& gc = k.gecmis;                  // Uyum Agi'nin okudugu kisi gecmisi: kabul / oneri
        const bool gecmisVar = gc.oneri[0] + gc.oneri[1] + gc.oneri[2] > 0u;
        if (gecmisVar) {
            gerekce << L"Son önerilerde kabul: yakın " << gc.kabul[0] << L"/" << gc.oneri[0] << L", orta " << gc.kabul[1] << L"/" << gc.oneri[1]
                    << L", uzak " << gc.kabul[2] << L"/" << gc.oneri[2] << L".";
        } else {
            gerekce << k.mesafe << L" m uzakta, " << k.ortakSaat << L" ortak saat, ";
            if (k.yeniGonullu) gerekce << L"yeni gönüllü.";
            else gerekce << L"geçmiş kabul oranı %" << k.kabulYuzde << L".";
        }
        const D2D1_RECT_F gerKutu = OneriRect(kr.left + 14.0f, sy + 2.0f, kr.right - 14.0f, kr.bottom - 74.0f);
        c.Kutu(gerKutu, 7.0f, AlfaIle(uyumRenk, 0.08f), AlfaIle(uyumRenk, 0.35f), 0.9f);
        c.Yazi(gerekce.str(),
               OneriRect(gerKutu.left + 10.0f, gerKutu.top + 4.0f, gerKutu.right - 10.0f, gerKutu.bottom - 4.0f),
               c.govde12Kalin, tema.yaziAna, DWRITE_TEXT_ALIGNMENT_LEADING,
               DWRITE_PARAGRAPH_ALIGNMENT_CENTER, true);

        const bool benim = d.oturumNo != 0u && d.oturumNo == k.ogrNo && d.seciliTalep.teklifNo == k.ogrNo;
        c.Yazi(i == 0 ? (benim ? std::wstring(L"Bu teklif sana geldi:") : L"Cevabı #" + std::to_wstring(k.ogrNo) + L" verecek") : std::wstring( L"Ret gelirse yeniden puanlanır"),
               OneriRect(kr.left + 14.0f, kr.bottom - 70.0f, kr.right - 14.0f, kr.bottom - 52.0f),
               c.mono11, tema.yaziSoluk, DWRITE_TEXT_ALIGNMENT_CENTER);

        // 3 eylem dugmesi: Rota, Sec, Reddet
        const float btnY = kr.bottom - 48.0f;
        const float btnGap = 8.0f;
        const float btnW = (kartW - 28.0f - 2.0f * btnGap) / 3.0f;
        const int rotaId = HIT_ONERI_ROTA_BASE + i;
        const int secId  = HIT_ONERI_SEC_BASE + i;
        const int redId  = HIT_ONERI_RED_BASE + i;

        c.TintButon(OneriRect(kr.left + 14.0f, btnY, kr.left + 14.0f + btnW, btnY + 36.0f),
                    L"Rota", tema.turkuaz, false, hitler.HoverMi(rotaId), hitler, rotaId);
        if (i > 0) continue;                         // kisiyi insan degil ag secer; yalnizca teklif edilen kisi cevap verir
        if (!benim) {
            if (d.sunumModu)
                c.TintButon(OneriRect(kr.left + 14.0f + btnW + btnGap, btnY, kr.right - 14.0f, btnY + 36.0f), L"#" + std::to_wstring(k.ogrNo) + L" hesabına geç",
                            tema.mor, true, hitler.HoverMi(HIT_ONERI_HESABA_GEC), hitler, HIT_ONERI_HESABA_GEC);
            continue;
        }
        c.TintButon(OneriRect(kr.left + 14.0f + btnW + btnGap, btnY,
                              kr.left + 14.0f + 2.0f * btnW + btnGap, btnY + 36.0f),
                    L"Kabul Et", tema.yesil, true, hitler.HoverMi(secId), hitler, secId);
        c.TintButon(OneriRect(kr.left + 14.0f + 2.0f * (btnW + btnGap), btnY, kr.right - 14.0f, btnY + 36.0f),
                    L"Reddet", tema.kirmizi, false, hitler.HoverMi(redId), hitler, redId);
    }

    // Alt ozet ve elenme seridi (kartlarin hemen altinda)
    const D2D1_RECT_F altSerit = OneriRect(sol, kartAlt + 12.0f, sag, (std::min)(altY, kartAlt + 12.0f + altSeritH));
    c.Kutu(altSerit, 10.0f, tema.yuzey1, tema.kenarlik, 1.0f);

    std::wostringstream elOzet;
    elOzet << L"Elenen adaylar — Kendisi: " << el.kendisi
           << L" | Reddetti: " << el.reddetti
           << L" | Yol yok: " << el.yolYok
           << L" | Görev sınırı: " << el.gorevSiniri
           << L" | Yetkinlik: " << el.yetkinlik
           << L" | Uygunluk: " << el.uygunluk
           << L" | Haftalık: " << el.haftalikSinir
           << L" | Başka teklifte: " << el.teklifBekliyor;
    c.Yazi(elOzet.str(),
           OneriRect(altSerit.left + 14.0f, altSerit.top + 8.0f, altSerit.right - 14.0f, altSerit.top + 32.0f),
           c.mono11, tema.yaziIkincil);

    const std::wstring altNot = !d.oneriDurumMesaji.empty()
        ? Utf8ToWide(d.oneriDurumMesaji)
        : L"Kişiyi Uyum Ağı seçti. Kabul kararı destekçinindir; teklif onun Hesabım ekranında görünür. Model sentetik veriyle eğitildi.";
    c.Yazi(altNot,
           OneriRect(altSerit.left + 14.0f, altSerit.top + 36.0f, altSerit.right - 14.0f, altSerit.bottom - 8.0f),
           c.govde13, !d.oneriDurumMesaji.empty() ? tema.amber : tema.yaziSoluk);
}

bool EkranOneriTikla(GuiDurum& d, int hitId, bool sagTik) {
    if (sagTik) {
        return false;
    }

    if (hitId == HIT_ONERI_GERI) {
        d.aktifEkran = EKRAN_TALEPLER;
        d.odakliGirdiId = -1;
        return true;
    }
    if (hitId == HIT_ONERI_EN_ACIL) {
        OneriEkraniAc(d, 0u);
        return true;
    }
    if (hitId == HIT_ONERI_YENILE) {
        OneriEkraniAc(d, d.seciliTalepVar ? d.seciliTalep.no : 0u);
        return true;
    }

    if (hitId == HIT_ONERI_ESLESEN_ROTA && d.seciliTalepVar &&
        d.seciliTalep.durum == kampus::yz::TalepDurumu::ESLESTI) {
        const kampus::PaketVerisi pv = kampus::asm_cekirdek::Coz_ASM(d.seciliTalep.paket32);
        kampus::yz::DestekciKaydi dk{};
        std::uint32_t dkPkt = 0u;
        int basBina = 0;
        if (d.sistem.Motor().destekciGetir(d.seciliTalep.destekciNo, dk, dkPkt)) {
            basBina = static_cast<int>(kampus::asm_cekirdek::Coz_ASM(dkPkt).bina % 9u);
        }
        d.baslangicBina = basBina;
        d.hedefBina = static_cast<int>(pv.bina % 9u);
        d.sadeceEngelsiz = (pv.bayrak & kampus::BAYRAK_REFAKAT) != 0u;
        d.bfsModu = false;
        d.aktifEkran = EKRAN_ROTA;
        return true;
    }

    if (hitId == HIT_ONERI_TAMAMLANDI && d.seciliTalepVar) {
        const std::uint32_t no = d.seciliTalep.no;
        if (d.sistem.Motor().sonuclandir(no, true)) {
            OneriEkraniGuncelle(d);
            CanliOzetYenile(d);
            d.sonEslesmeOzeti = "Talep #" + std::to_string(no) + " tamamlandı olarak kaydedildi.";
            d.oneriDurumMesaji = d.sonEslesmeOzeti;
            OlayEkle(d, d.sonEslesmeOzeti);
        } else {
            d.oneriDurumMesaji = d.sistem.Motor().hata();
            GunlukEkle(d, d.oneriDurumMesaji);
        }
        return true;
    }

    if (hitId == HIT_ONERI_YARIDA && d.seciliTalepVar) {
        const std::uint32_t no = d.seciliTalep.no;
        if (d.sistem.Motor().sonuclandir(no, false)) {
            OneriEkraniGuncelle(d);
            d.sonOneriVar = false;
            CanliOzetYenile(d);
            d.oneriDurumMesaji = "Yardım yarıda kaldı olarak kaydedildi; talep yeniden AÇIK durumunda.";
            OlayEkle(d, "Talep #" + std::to_string(no) + " yarıda kaldı -> tekrar AÇIK.");
        } else {
            d.oneriDurumMesaji = d.sistem.Motor().hata();
            GunlukEkle(d, d.oneriDurumMesaji);
        }
        return true;
    }

    if (hitId >= HIT_ONERI_ROTA_BASE && hitId < HIT_ONERI_ROTA_BASE + 3) {
        const int idx = hitId - HIT_ONERI_ROTA_BASE;
        if (d.sonOneriVar && idx < d.sonOneri.kartSayisi && d.seciliTalepVar) {
            const auto& k = d.sonOneri.kartlar[idx];
            const kampus::PaketVerisi pv = kampus::asm_cekirdek::Coz_ASM(d.seciliTalep.paket32);
            kampus::veri::YolSonucu yol{};
            d.sistem.Motor().rota(d.sonOneri.talepNo, k.ogrNo, yol);
            d.baslangicBina = (k.bina >= 0) ? (k.bina % 9) : 0;
            d.hedefBina = static_cast<int>(pv.bina % 9u);
            d.sadeceEngelsiz = (pv.bayrak & kampus::BAYRAK_REFAKAT) != 0u;
            d.bfsModu = false;
            d.aktifEkran = EKRAN_ROTA;
            GunlukEkle(d, "Destekçi #" + std::to_string(k.ogrNo) + " -> B" +
                          std::to_string(d.hedefBina) + " rotası açıldı (" +
                          std::to_string(k.mesafe) + " m).");
            return true;
        }
    }

    // Cevabi yalnizca teklifi alan kisi, kendi hesabinda verebilir.
    if ((hitId == HIT_ONERI_SEC_BASE || hitId == HIT_ONERI_RED_BASE) && d.seciliTalepVar && d.seciliTalep.teklifNo != 0u &&
        d.seciliTalep.teklifNo == d.oturumNo) {
        TeklifiCevapla(d, d.seciliTalep.no, hitId == HIT_ONERI_SEC_BASE);
        return true;
    }
    if (hitId == HIT_ONERI_HESABA_GEC && d.sunumModu && d.seciliTalepVar && d.seciliTalep.teklifNo != 0u) {
        const std::uint32_t kisi = d.seciliTalep.teklifNo;
        if (OturumAc(d, kisi)) d.aktifEkran = EKRAN_HESAP;
        return true;
    }

    return false;
}

void SonIslemiGeriAl(GuiDurum& d) {
    std::string ozet;
    if (d.sistem.Motor().geriAl(ozet)) {
        CanliOzetYenile(d);
        OneriEkraniGuncelle(d);
        d.hesapMesaji.clear();
        OlayEkle(d, "Geri alındı: " + ozet);
    } else {
        const std::string& h = d.sistem.Motor().hata();
        GunlukEkle(d, h.empty() ? "Geri alınacak işlem yok." : ("Geri alma: " + h));
    }
}

// Teklifin cevabi. Ret gelirse ag kalan adaylari yeniden puanlar ve teklifi kendisi gonderir.
bool TeklifiCevapla(GuiDurum& d, std::uint32_t talepNo, bool kabul) {
    kampus::uygulama::TalepBilgisi b{};
    kampus::uygulama::OneriSonucu yeni{};
    const bool var = d.sistem.Motor().talepGetir(talepNo, b);
    const bool secili = d.seciliTalepVar && d.seciliTalep.no == talepNo;
    if (!var || !d.sistem.Motor().teklifCevap(talepNo, kabul, yeni)) {
        const std::string hata = d.sistem.Motor().hata();
        OneriEkraniGuncelle(d);                      // teklif dusmus olabilir
        CanliOzetYenile(d);
        d.oneriDurumMesaji = hata;
        GunlukEkle(d, hata);
        return false;
    }
    const std::string kisiMetni = "Destekçi #" + std::to_string(b.teklifNo);
    if (kabul) {
        d.sonEslesmeOzeti = "Talep #" + std::to_string(talepNo) + " -> " + kisiMetni + " ile eşleşti.";
        OlayEkle(d, d.sonEslesmeOzeti);
    } else {
        if (secili) { d.sonOneri = yeni; d.sonOneriVar = true; }
        OlayEkle(d, kisiMetni + " teklifi reddetti" + (yeni.kartSayisi > 0 ? "; yapay zeka teklifi #" + std::to_string(yeni.kartlar[0].ogrNo) + " numaraya gönderdi." : "; başka uygun aday kalmadı."),
                 "talep #" + std::to_string(talepNo));
    }
    OneriEkraniGuncelle(d);
    CanliOzetYenile(d);
    KdasBasaDon(d);
    if (secili) d.oneriDurumMesaji = kabul ? d.sonEslesmeOzeti : (yeni.kartSayisi > 0 ? d.sonBildirim : kisiMetni + " reddetti. " + yeni.mesaj);
    return true;
}

} // namespace gui
