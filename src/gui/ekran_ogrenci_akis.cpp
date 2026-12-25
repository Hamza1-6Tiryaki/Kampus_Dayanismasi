#include "ekran_ogrenci_akis.h"

#include <algorithm>
#include <cstdint>
#include <exception>
#include <sstream>
#include <string>
#include <vector>

#include "ekran_oneri.h"
#include "../asm_cekirdek/paket_asm.h"

namespace gui {
namespace {

D2D1_RECT_F Rect(float sol, float ust, float sag, float alt) {
    return D2D1::RectF(sol, ust, sag, alt);
}

std::wstring GecmisMetni(const std::string& metin) {
    return Utf8ToWide(metin);
}

std::wstring OgrenciMetni(std::uint32_t ogrNo) {
    return L"Öğrenci #" + std::to_wstring(ogrNo);
}

bool GecerliSayi(const std::string& metin, std::uint32_t& sonuc) {
    if (metin.empty()) {
        return false;
    }
    try {
        std::size_t kullanilan = 0u;
        const unsigned long deger = std::stoul(metin, &kullanilan);
        if (kullanilan != metin.size() ||
            deger > static_cast<unsigned long>(UINT32_MAX)) {
            return false;
        }
        sonuc = static_cast<std::uint32_t>(deger);
        return true;
    } catch (const std::exception&) {
        return false;
    }
}

void KartCiz(D2dCizici& c, const TemaPaleti& tema, D2D1_RECT_F r,
             const std::wstring& baslik) {
    c.Kutu(r, 12.0f, tema.yuzey1, tema.kenarlik, 1.0f);
    c.Yazi(baslik, Rect(r.left + 14.0f, r.top + 8.0f, r.right - 14.0f, r.top + 32.0f),
           c.altBaslik15, tema.yaziAna);
}

void RozetCiz(D2dCizici& c, const TemaPaleti& tema, D2D1_RECT_F r,
              const std::wstring& yazi, D2D1_COLOR_F vurgu) {
    (void)tema;
    c.Kutu(r, 8.0f, AlfaIle(vurgu, 0.16f), AlfaIle(vurgu, 0.55f), 1.0f);
    c.Yazi(yazi, r, c.govde12Kalin, vurgu, DWRITE_TEXT_ALIGNMENT_CENTER);
}

std::string WideToUtf8(const wchar_t* ws) {
    if (ws == nullptr || *ws == L'\0') {
        return std::string();
    }
    const int gerekli = WideCharToMultiByte(CP_UTF8, 0, ws, -1, nullptr, 0, nullptr, nullptr);
    if (gerekli <= 1) {
        return std::string();
    }
    std::string out(static_cast<std::size_t>(gerekli - 1), '\0');
    WideCharToMultiByte(CP_UTF8, 0, ws, -1, &out[0], gerekli - 1, nullptr, nullptr);
    return out;
}

} // namespace

namespace {
constexpr int SAYFA_TALEP = 6;
int FiltreliTalep(const GuiDurum& d) {
    if (d.kategoriFiltre == -1) return static_cast<int>(d.canliTalepler.size());
    return static_cast<int>(std::count_if(d.canliTalepler.begin(), d.canliTalepler.end(), [&d](const AktifTalepKart& t) { return t.kat == static_cast<std::uint32_t>(d.kategoriFiltre); }));
}
int SayfaSayisi(const GuiDurum& d) { return (std::max)(1, (FiltreliTalep(d) + SAYFA_TALEP - 1) / SAYFA_TALEP); }
int GecerliSayfa(const GuiDurum& d) { return (std::max)(0, (std::min)(d.talepSayfa, SayfaSayisi(d) - 1)); }
} // namespace

void EkranOgrenciAkisCiz(D2dCizici& c, const TemaPaleti& tema, const GuiDurum& d,
                         D2D1_RECT_F alan, HitListesi& hitler) {
    const float genislik = alan.right - alan.left;
    const float sol = alan.left + 18.0f;
    const float sag = alan.right - 18.0f;
    const float ust = alan.top + 16.0f;

    c.Yazi(L"Aktif Talepler", Rect(sol, ust, sag, ust + 30.0f),
           c.baslik20, tema.yaziAna);

    const float rozetY = ust + 40.0f;
    const float rozetW = (genislik - 52.0f) / 3.0f;
    const std::wstring aktif = L"Aktif Talep: " + std::to_wstring(d.canliTalepler.size());
    const std::wstring profil = L"Kayıtlı Öğrenci: " + std::to_wstring(d.canliProfilSayisi);
    const std::wstring tamam = L"Tamamlanan: " + std::to_wstring(d.sistem.Motor().tamamlananSayisi());
    RozetCiz(c, tema, Rect(sol, rozetY, sol + rozetW, rozetY + 32.0f), aktif, tema.mavi);
    RozetCiz(c, tema, Rect(sol + rozetW + 8.0f, rozetY,
                           sol + rozetW * 2.0f + 8.0f, rozetY + 32.0f), profil, tema.turkuaz);
    RozetCiz(c, tema, Rect(sol + rozetW * 2.0f + 16.0f, rozetY,
                           sag, rozetY + 32.0f), tamam, tema.yesil);

    const float eylemY = rozetY + 42.0f;
    c.TintButon(Rect(sol, eylemY, sol + 190.0f, eylemY + 34.0f),
                L"En Acil Talebi Eşleştir", tema.yesil, true,
                hitler.HoverMi(HIT_OGR_AKIS_BASE + 10), hitler, HIT_OGR_AKIS_BASE + 10);
    c.TintButon(Rect(sol + 198.0f, eylemY, sol + 326.0f, eylemY + 34.0f),
                L"Yeni Talep +", tema.mavi, false,
                hitler.HoverMi(HIT_OGR_AKIS_BASE + 11), hitler, HIT_OGR_AKIS_BASE + 11);
    c.TintButon(Rect(sol + 334.0f, eylemY, sol + 500.0f, eylemY + 34.0f),
                L"Son İşlemi Geri Al", tema.kirmizi, false,
                hitler.HoverMi(HIT_OGR_AKIS_BASE + 12), hitler, HIT_OGR_AKIS_BASE + 12);
    c.TintButon(Rect(sol + 508.0f, eylemY, sol + 740.0f, eylemY + 34.0f),
                L"Hepsini Yapay Zeka Eşleştirsin", tema.mor, false,
                hitler.HoverMi(HIT_OGR_AKIS_BASE + 16), hitler, HIT_OGR_AKIS_BASE + 16);

    const wchar_t* filtreAdlari[7] = {
        L"Tümü", L"Kitap", L"Lab", L"Not", L"Mentorluk", L"Askıda", L"Engelsiz"
    };
    const float filtreY = eylemY + 44.0f;
    const float filtreW = (genislik - 44.0f) / 7.0f;
    for (int i = 0; i < 7; ++i) {
        const int id = HIT_OGR_AKIS_BASE + 20 + i;
        const bool secili = d.kategoriFiltre == i - 1;
        c.TintButon(Rect(sol + static_cast<float>(i) * (filtreW + 2.0f), filtreY,
                         sol + static_cast<float>(i) * (filtreW + 2.0f) + filtreW,
                         filtreY + 30.0f),
                    filtreAdlari[i], tema.turkuaz, secili, hitler.HoverMi(id), hitler, id);
    }

    const float anaUst = filtreY + 42.0f;
    const float anaSag = sol + (sag - sol) * 0.66f;
    const D2D1_RECT_F liste = Rect(sol, anaUst, anaSag - 10.0f, alan.bottom - 18.0f);
    const D2D1_RECT_F panel = Rect(anaSag, anaUst, sag, alan.bottom - 18.0f);
    KartCiz(c, tema, liste, L"Aktif Talepler");
    KartCiz(c, tema, panel, L"Öğrenci Profili Ara");

    const int sayfa = GecerliSayfa(d), sayfaSayisi = SayfaSayisi(d);
    if (sayfaSayisi > 1) {
        const float sy = liste.top + 6.0f;
        c.TintButon(Rect(liste.right - 178.0f, sy, liste.right - 146.0f, sy + 26.0f), L"◀", tema.mavi, false,
                    hitler.HoverMi(HIT_OGR_AKIS_BASE + 14), hitler, HIT_OGR_AKIS_BASE + 14);
        c.Yazi(std::to_wstring(sayfa + 1) + L" / " + std::to_wstring(sayfaSayisi), Rect(liste.right - 144.0f, sy, liste.right - 44.0f, sy + 26.0f),
               c.mono12, tema.yaziIkincil, DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
        c.TintButon(Rect(liste.right - 42.0f, sy, liste.right - 10.0f, sy + 26.0f), L"▶", tema.mavi, false,
                    hitler.HoverMi(HIT_OGR_AKIS_BASE + 15), hitler, HIT_OGR_AKIS_BASE + 15);
    }
    int atlanacak = sayfa * SAYFA_TALEP;
    std::size_t gosterilen = 0u;
    float kartY = liste.top + 38.0f;
    const float kartAlanH = (liste.bottom - 10.0f) - kartY;
    const float kartAdim = (std::min)(74.0f, kartAlanH / 6.0f);
    const float kartYuk = (std::max)(58.0f, kartAdim - 6.0f);
    for (const AktifTalepKart& t : d.canliTalepler) {
        if (d.kategoriFiltre != -1 &&
            t.kat != static_cast<std::uint32_t>(d.kategoriFiltre)) {
            continue;
        }
        if (atlanacak > 0) {
            --atlanacak;
            continue;
        }
        if (gosterilen >= static_cast<std::size_t>(SAYFA_TALEP)) {
            break;
        }
        const D2D1_RECT_F kart = Rect(liste.left + 10.0f, kartY, liste.right - 10.0f, kartY + kartYuk);
        const bool eslesti = (t.durum == kampus::yz::TalepDurumu::ESLESTI);
        c.Kutu(kart, 9.0f, tema.yuzey2, eslesti ? AlfaIle(tema.yesil, 0.55f) : tema.kenarlik, 1.0f);

        const std::wstring satir1 = L"#" + std::to_wstring(t.kaynakId) + L"  " +
            std::wstring(KategoriAdi(t.kat)) + L"  •  " +
            BinaAdi(t.bina) + L"  •  " + OgrenciMetni(t.ogrNo);
        const wchar_t* durumEtiket = (t.durum == kampus::yz::TalepDurumu::ESLESTI) ? L"EŞLEŞTİ"
            : ((t.durum == kampus::yz::TalepDurumu::ONERILDI) ? L"TEKLİF" : L"AÇIK");
        std::wstring satir2 = L"Aciliyet " + std::to_wstring(t.acil) +
            L"/15  •  Bekleme " + std::to_wstring(t.bekleme) +
            L" gün  •  Öncelik " + std::to_wstring(t.oncelik) +
            L"  •  " + durumEtiket;
        if (!eslesti && t.teklifNo != 0u) satir2 += L" (#" + std::to_wstring(t.teklifNo) + L")";
        if (eslesti && t.destekciNo != 0u) {
            satir2 += L" (#" + std::to_wstring(t.destekciNo) + L")";
        }

        const float sagButonW = 122.0f;
        c.Yazi(satir1, Rect(kart.left + 10.0f, kart.top + 6.0f, kart.right - sagButonW - 16.0f, kart.top + 28.0f),
               c.govde12Kalin, tema.yaziAna);
        c.Yazi(satir2, Rect(kart.left + 10.0f, kart.top + 32.0f, kart.right - sagButonW - 16.0f, kart.bottom - 4.0f),
               c.mono11, tema.yaziIkincil);

        const int kartBtnId = HIT_OGR_AKIS_BASE + 40 + static_cast<int>(gosterilen);
        if ((t.bayrak & kampus::BAYRAK_REFAKAT) != 0u) {
            RozetCiz(c, tema, Rect(kart.right - sagButonW - 10.0f, kart.top + 5.0f,
                                   kart.right - 8.0f, kart.top + 24.0f),
                     L"Engelsiz", tema.yesil);
            c.TintButon(Rect(kart.right - sagButonW - 10.0f, kart.top + 28.0f,
                             kart.right - 8.0f, kart.bottom - 5.0f),
                        eslesti ? L"Eşleşmeyi Gör" : (t.teklifNo != 0u ? L"Teklifi Gör" : L"Eşleştir"),
                        eslesti ? tema.turkuaz : tema.mavi, false,
                        hitler.HoverMi(kartBtnId), hitler, kartBtnId);
        } else {
            c.TintButon(Rect(kart.right - sagButonW - 10.0f, kart.top + 14.0f,
                             kart.right - 8.0f, kart.bottom - 14.0f),
                        eslesti ? L"Eşleşmeyi Gör" : (t.teklifNo != 0u ? L"Teklifi Gör" : L"Eşleştir"),
                        eslesti ? tema.turkuaz : tema.mavi, false,
                        hitler.HoverMi(kartBtnId), hitler, kartBtnId);
        }

        kartY += kartAdim;
        ++gosterilen;
    }
    if (gosterilen == 0u) {
        c.Yazi(L"Bu filtrede aktif talep bulunmuyor.",
               Rect(liste.left + 12.0f, liste.top + 42.0f, liste.right - 12.0f, liste.top + 82.0f),
               c.govde13, tema.yaziIkincil, DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER, true);
    }

    const float panelSol = panel.left + 12.0f;
    const float panelSag = panel.right - 12.0f;
    const D2D1_RECT_F arama = Rect(panelSol, panel.top + 42.0f, panelSag, panel.top + 94.0f);
    c.MetinKutusuCiz(arama, L"Öğrenci numarası", Utf8ToWide(d.aramaOgrNoStr),
                     L"Örn: 1001", d.odakliGirdiId == HIT_INPUT_ARAMA_OGR,
                     hitler.HoverMi(HIT_INPUT_ARAMA_OGR), hitler, HIT_INPUT_ARAMA_OGR);
    c.TintButon(Rect(panelSol, panel.top + 102.0f, panelSol + 74.0f, panel.top + 136.0f),
                L"Ara", tema.mavi, false, hitler.HoverMi(HIT_OGR_AKIS_BASE + 2),
                hitler, HIT_OGR_AKIS_BASE + 2);
    c.Yazi(GecmisMetni(d.aramaSonucMetni),
           Rect(panelSol, panel.top + 142.0f, panelSag, panel.top + 205.0f),
           c.govde13, tema.yaziIkincil, DWRITE_TEXT_ALIGNMENT_LEADING,
           DWRITE_PARAGRAPH_ALIGNMENT_NEAR, true);

    const float esY = panel.top + 220.0f;
    c.Yazi(L"Son Eşleştirme", Rect(panelSol, esY, panelSag, esY + 25.0f),
           c.altBaslik15, tema.yaziAna);
    const std::wstring eslesme = d.sonEslesmeOzeti.empty()
        ? L"Henüz eşleştirme yapılmadı."
        : GecmisMetni(d.sonEslesmeOzeti);
    c.Yazi(eslesme, Rect(panelSol, esY + 28.0f, panelSag, esY + 90.0f),
           c.govde13, tema.yaziIkincil, DWRITE_TEXT_ALIGNMENT_LEADING,
           DWRITE_PARAGRAPH_ALIGNMENT_NEAR, true);
    c.TintButon(Rect(panelSol, esY + 98.0f, panelSag, esY + 132.0f),
                L"Haritada Rotayı Gör →", tema.turkuaz, false,
                hitler.HoverMi(HIT_OGR_AKIS_BASE + 13), hitler, HIT_OGR_AKIS_BASE + 13);
}

bool EkranOgrenciAkisTikla(GuiDurum& d, int hitId, bool sagTik) {
    if (sagTik) {
        return false;
    }
    if (hitId == HIT_INPUT_ARAMA_OGR) {
        d.odakliGirdiId = HIT_INPUT_ARAMA_OGR;
        return true;
    }
    if (hitId == HIT_OGR_AKIS_BASE + 2) {
        std::uint32_t ogrNo = 0u;
        if (!GecerliSayi(d.aramaOgrNoStr, ogrNo)) {
            d.aramaSonucMetni = "Geçerli bir öğrenci numarası yazın.";
            return true;
        }
        std::uint32_t pkt = 0u;
        bool l1Hit = false;
        if (!d.sistem.ProfilBul(ogrNo, pkt, l1Hit)) {
            d.aramaSonucMetni = "Öğrenci #" + std::to_string(ogrNo) + " kaydı bulunamadı.";
            return true;
        }
        const kampus::PaketVerisi veri = kampus::asm_cekirdek::Coz_ASM(pkt);
        std::ostringstream sonuc;
        sonuc << "Öğrenci #" << ogrNo << " kaydı bulundu. "
              << "Bina: " << WideToUtf8(BinaAdi(veri.bina))
              << ", dönem: " << static_cast<unsigned int>(veri.donem)
              << ", aciliyet: " << static_cast<unsigned int>(veri.aciliyet)
              << "/15. "
              << (((veri.bayrak & kampus::BAYRAK_REFAKAT) != 0u)
                    ? "Engelsiz refakat gerekiyor."
                    : "Engelsiz refakat gerekmiyor.");
        d.aramaSonucMetni = sonuc.str();
        return true;
    }
    if (hitId == HIT_OGR_AKIS_BASE + 14 || hitId == HIT_OGR_AKIS_BASE + 15) {
        const int eski = GecerliSayfa(d);
        d.talepSayfa = eski + (hitId == HIT_OGR_AKIS_BASE + 15 ? 1 : -1);
        d.talepSayfa = GecerliSayfa(d);
        return d.talepSayfa != eski;
    }
    if (hitId == HIT_OGR_AKIS_BASE + 16) {
        constexpr int TEK_SEFERDE = 50;              // binlerce talepte arayuz beklemesin
        if (!d.sistem.Motor().yzAcik()) { GunlukEkle(d, "Yapay zeka kapalı: eşleştirme yapılamıyor."); return true; }
        const int n = d.sistem.Motor().topluTeklif(TEK_SEFERDE);
        CanliOzetYenile(d);
        OneriEkraniGuncelle(d);
        OlayEkle(d, n > 0 ? "Yapay zeka " + std::to_string(n) + " talep için teklif gönderdi." : "Teklif gönderilebilecek yeni talep yok.");
        return true;
    }
    if (hitId == HIT_OGR_AKIS_BASE + 10) {
        OneriEkraniAc(d, 0u);
        return true;
    }
    if (hitId >= HIT_OGR_AKIS_BASE + 40 && hitId < HIT_OGR_AKIS_BASE + 46) {
        const std::size_t hedefSira = static_cast<std::size_t>(hitId - (HIT_OGR_AKIS_BASE + 40) + GecerliSayfa(d) * SAYFA_TALEP);
        std::size_t gorulen = 0u;
        for (const AktifTalepKart& t : d.canliTalepler) {
            if (d.kategoriFiltre != -1 &&
                t.kat != static_cast<std::uint32_t>(d.kategoriFiltre)) {
                continue;
            }
            if (gorulen == hedefSira) {
                OneriEkraniAc(d, t.kaynakId);
                return true;
            }
            ++gorulen;
        }
        return false;
    }
    if (hitId == HIT_OGR_AKIS_BASE + 11) {
        d.aktifEkran = EKRAN_FORM;
        d.odakliGirdiId = -1;
        return true;
    }
    if (hitId == HIT_OGR_AKIS_BASE + 12) {
        std::string ozet;
        if (d.sistem.Motor().geriAl(ozet)) {
            CanliOzetYenile(d);
            OneriEkraniGuncelle(d);
            OlayEkle(d, "Geri alındı: " + ozet);
        } else {
            const std::string& h = d.sistem.Motor().hata();
            GunlukEkle(d, h.empty() ? "Geri alınacak işlem yok." : ("Geri alma: " + h));
        }
        return true;
    }
    if (hitId == HIT_OGR_AKIS_BASE + 13) {
        d.aktifEkran = EKRAN_ROTA;
        d.odakliGirdiId = -1;
        return true;
    }
    if (hitId >= HIT_OGR_AKIS_BASE + 20 && hitId <= HIT_OGR_AKIS_BASE + 26) {
        d.talepSayfa = 0;
        d.kategoriFiltre = hitId - (HIT_OGR_AKIS_BASE + 21);
        if (hitId == HIT_OGR_AKIS_BASE + 20) {
            d.kategoriFiltre = -1;
        }
        return true;
    }
    return false;
}

void EkranOgrenciToplulukCiz(D2dCizici& c, const TemaPaleti& tema, const GuiDurum& d,
                             D2D1_RECT_F alan, HitListesi& hitler) {
    const float sol = alan.left + 14.0f;
    const float ust = alan.top + 14.0f;
    const float gen = (alan.right - alan.left - 56.0f) / 3.0f;
    const float alt = alan.bottom - 14.0f;
    const D2D1_RECT_F kartlar[3] = {
        Rect(sol, ust, sol + gen, alt),
        Rect(sol + gen + 14.0f, ust, sol + gen * 2.0f + 14.0f, alt),
        Rect(sol + gen * 2.0f + 28.0f, ust, alan.right - 14.0f, alt)
    };
    KartCiz(c, tema, kartlar[0], L"Bekleme Sırası");
    KartCiz(c, tema, kartlar[1], L"Gönüllü Refakatçi Nöbeti");
    KartCiz(c, tema, kartlar[2], L"Tamamlanan Paylaşımlar Geçmişi");

    c.MetinKutusuCiz(Rect(kartlar[0].left + 10.0f, ust + 42.0f, kartlar[0].right - 10.0f, ust + 92.0f),
                     L"Öğrenci numarası", Utf8ToWide(d.kuyrukOgrNoStr), L"Örn: 2026105",
                     d.odakliGirdiId == HIT_INPUT_KUYRUK_OGR,
                     hitler.HoverMi(HIT_INPUT_KUYRUK_OGR), hitler, HIT_INPUT_KUYRUK_OGR);
    c.TintButon(Rect(kartlar[0].left + 10.0f, ust + 100.0f, kartlar[0].left + gen * 0.52f, ust + 134.0f),
                L"Sıraya Ekle", tema.mavi, false, hitler.HoverMi(HIT_OGR_TOPLULUK_BASE + 10),
                hitler, HIT_OGR_TOPLULUK_BASE + 10);
    c.TintButon(Rect(kartlar[0].left + gen * 0.55f, ust + 100.0f, kartlar[0].right - 10.0f, ust + 134.0f),
                L"Sıradakini Çağır", tema.turkuaz, false, hitler.HoverMi(HIT_OGR_TOPLULUK_BASE + 11),
                hitler, HIT_OGR_TOPLULUK_BASE + 11);
    for (std::size_t i = 0u; i < d.canliKuyruk.size() && i < 9u; ++i) {
        const float y = ust + 144.0f + static_cast<float>(i) * 30.0f;
        c.Yazi(OgrenciMetni(d.canliKuyruk[i]), Rect(kartlar[0].left + 12.0f, y, kartlar[0].right - 88.0f, y + 26.0f),
               c.govde13, tema.yaziAna);
        if (i == 0u) {
            RozetCiz(c, tema, Rect(kartlar[0].right - 82.0f, y, kartlar[0].right - 10.0f, y + 24.0f),
                     L"Sıradaki", tema.mavi);
        }
    }

    const std::wstring nobetci = d.aktifNobetci > 0u
        ? OgrenciMetni(d.aktifNobetci) : L"Nöbetçi yok";
    c.Kutu(Rect(kartlar[1].left + 10.0f, ust + 42.0f, kartlar[1].right - 10.0f, ust + 94.0f),
           9.0f, AlfaIle(tema.turkuaz, 0.14f), tema.turkuaz, 1.0f);
    c.Yazi(L"Aktif Nöbetçi", Rect(kartlar[1].left + 18.0f, ust + 45.0f, kartlar[1].right - 18.0f, ust + 65.0f),
           c.govde12Kalin, tema.turkuaz);
    c.Yazi(nobetci, Rect(kartlar[1].left + 18.0f, ust + 66.0f, kartlar[1].right - 18.0f, ust + 91.0f),
           c.altBaslik15, tema.yaziAna);
    c.MetinKutusuCiz(Rect(kartlar[1].left + 10.0f, ust + 102.0f, kartlar[1].right - 10.0f, ust + 152.0f),
                     L"Öğrenci numarası", Utf8ToWide(d.nobetOgrNoStr), L"Örn: 2026110",
                     d.odakliGirdiId == HIT_INPUT_NOBET_OGR,
                     hitler.HoverMi(HIT_INPUT_NOBET_OGR), hitler, HIT_INPUT_NOBET_OGR);
    c.TintButon(Rect(kartlar[1].left + 10.0f, ust + 160.0f, kartlar[1].left + gen * 0.52f, ust + 194.0f),
                L"Gönüllü Ekle", tema.yesil, false, hitler.HoverMi(HIT_OGR_TOPLULUK_BASE + 20),
                hitler, HIT_OGR_TOPLULUK_BASE + 20);
    c.TintButon(Rect(kartlar[1].left + gen * 0.55f, ust + 160.0f, kartlar[1].right - 10.0f, ust + 194.0f),
                L"Nöbeti Devret", tema.amber, false, hitler.HoverMi(HIT_OGR_TOPLULUK_BASE + 21),
                hitler, HIT_OGR_TOPLULUK_BASE + 21);
    for (std::size_t i = 0u; i < d.canliNobetListesi.size() && i < 9u; ++i) {
        const float y = ust + 204.0f + static_cast<float>(i) * 30.0f;
        const bool aktif = d.canliNobetListesi[i] == d.aktifNobetci;
        if (aktif) {
            c.Kutu(Rect(kartlar[1].left + 8.0f, y, kartlar[1].right - 8.0f, y + 28.0f),
                   6.0f, AlfaIle(tema.yesil, 0.14f), AlfaIle(tema.yesil, 0.55f), 1.0f);
        }
        c.Yazi(OgrenciMetni(d.canliNobetListesi[i]),
               Rect(kartlar[1].left + 14.0f, y, kartlar[1].right - 14.0f, y + 28.0f),
               c.govde13, aktif ? tema.yesil : tema.yaziAna);
    }

    c.TintButon(Rect(kartlar[2].left + 10.0f, ust + 42.0f, kartlar[2].left + 112.0f, ust + 74.0f),
                L"◀ Önceki", tema.mavi, false, hitler.HoverMi(HIT_OGR_TOPLULUK_BASE + 30),
                hitler, HIT_OGR_TOPLULUK_BASE + 30);
    c.TintButon(Rect(kartlar[2].right - 112.0f, ust + 42.0f, kartlar[2].right - 10.0f, ust + 74.0f),
                L"Sonraki ▶", tema.mavi, false, hitler.HoverMi(HIT_OGR_TOPLULUK_BASE + 31),
                hitler, HIT_OGR_TOPLULUK_BASE + 31);
    if (!d.canliGecmis.empty()) {
        const std::size_t secili = std::min(static_cast<std::size_t>(std::max(d.gecmisSeciliIndeks, 0)),
                                            d.canliGecmis.size() - 1u);
        c.Kutu(Rect(kartlar[2].left + 10.0f, ust + 82.0f, kartlar[2].right - 10.0f, ust + 158.0f),
               8.0f, tema.yuzey2, tema.kenarlik, 1.0f);
        c.Yazi(GecmisMetni(d.canliGecmis[secili]),
               Rect(kartlar[2].left + 18.0f, ust + 88.0f, kartlar[2].right - 18.0f, ust + 152.0f),
               c.govde13, tema.yaziAna, DWRITE_TEXT_ALIGNMENT_LEADING, DWRITE_PARAGRAPH_ALIGNMENT_NEAR, true);
    } else {
        c.Yazi(L"Henüz tamamlanan paylaşım kaydı yok.",
               Rect(kartlar[2].left + 16.0f, ust + 92.0f, kartlar[2].right - 16.0f, ust + 136.0f),
               c.govde13, tema.yaziIkincil, DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER, true);
    }
    for (std::size_t i = 0u; i < d.canliGecmis.size() && i < 12u; ++i) {
        const float y = ust + 168.0f + static_cast<float>(i) * 31.0f;
        const bool secili = static_cast<int>(i) == d.gecmisSeciliIndeks;
        if (secili) {
            c.Kutu(Rect(kartlar[2].left + 8.0f, y, kartlar[2].right - 8.0f, y + 29.0f),
                   6.0f, AlfaIle(tema.mavi, 0.12f), AlfaIle(tema.mavi, 0.45f), 1.0f);
        }
        c.Yazi(GecmisMetni(d.canliGecmis[i]),
               Rect(kartlar[2].left + 14.0f, y, kartlar[2].right - 14.0f, y + 28.0f),
               c.govde13, tema.yaziAna);
    }
}

bool EkranOgrenciToplulukTikla(GuiDurum& d, int hitId, bool sagTik) {
    if (sagTik) {
        return false;
    }
    if (hitId == HIT_INPUT_KUYRUK_OGR || hitId == HIT_INPUT_NOBET_OGR) {
        d.odakliGirdiId = hitId;
        return true;
    }
    if (hitId == HIT_OGR_TOPLULUK_BASE + 10) {
        std::uint32_t ogrNo = 0u;
        if (!GecerliSayi(d.kuyrukOgrNoStr, ogrNo)) {
            d.sonBildirim = "Geçerli bir öğrenci numarası yazın.";
            return true;
        }
        d.canliKuyruk.push_back(ogrNo);
        GunlukEkle(d, "Öğrenci #" + std::to_string(ogrNo) + " sıraya eklendi.");
        CanliOzetYenile(d);
        return true;
    }
    if (hitId == HIT_OGR_TOPLULUK_BASE + 11) {
        if (!d.canliKuyruk.empty()) {
            const std::uint32_t ogrNo = d.canliKuyruk.front();
            d.canliKuyruk.erase(d.canliKuyruk.begin());
            d.sonBildirim = "Sıradaki çağrıldı: Öğrenci #" + std::to_string(ogrNo);
            GunlukEkle(d, d.sonBildirim);
        }
        return true;
    }
    if (hitId == HIT_OGR_TOPLULUK_BASE + 20) {
        std::uint32_t ogrNo = 0u;
        if (!GecerliSayi(d.nobetOgrNoStr, ogrNo)) {
            d.sonBildirim = "Geçerli bir öğrenci numarası yazın.";
            return true;
        }
        d.canliNobetListesi.push_back(ogrNo);
        if (d.aktifNobetci == 0u) {
            d.aktifNobetci = ogrNo;
        }
        GunlukEkle(d, "Öğrenci #" + std::to_string(ogrNo) + " gönüllü nöbetine eklendi.");
        return true;
    }
    if (hitId == HIT_OGR_TOPLULUK_BASE + 21) {
        if (!d.canliNobetListesi.empty()) {
            const auto it = std::find(d.canliNobetListesi.begin(), d.canliNobetListesi.end(), d.aktifNobetci);
            if (it == d.canliNobetListesi.end() || ++std::vector<std::uint32_t>::const_iterator(it) == d.canliNobetListesi.end()) {
                d.aktifNobetci = d.canliNobetListesi.front();
            } else {
                d.aktifNobetci = *(it + 1);
            }
        }
        return true;
    }
    if (hitId == HIT_OGR_TOPLULUK_BASE + 30) {
        if (d.gecmisSeciliIndeks > 0) {
            --d.gecmisSeciliIndeks;
        }
        return true;
    }
    if (hitId == HIT_OGR_TOPLULUK_BASE + 31) {
        if (!d.canliGecmis.empty() &&
            static_cast<std::size_t>(d.gecmisSeciliIndeks + 1) < d.canliGecmis.size()) {
            ++d.gecmisSeciliIndeks;
        }
        return true;
    }
    return false;
}

} // namespace gui
