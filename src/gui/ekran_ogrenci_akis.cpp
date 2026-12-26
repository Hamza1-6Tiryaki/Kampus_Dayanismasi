#include "ekran_ogrenci_akis.h"

#include <algorithm>
#include <cstdint>
#include <string>
#include <vector>

#include "ekran_hesap.h"
#include "ekran_oneri.h"
#include "../asm_cekirdek/paket_asm.h"

namespace gui {
namespace {
enum : int {
    HIT_TALEP_GERI   = HIT_OGR_AKIS_BASE + 14,
    HIT_TALEP_ILERI  = HIT_OGR_AKIS_BASE + 15,
    HIT_TALEP_FILTRE = HIT_OGR_AKIS_BASE + 20,   // +0: tumu, +1..+6: kategori
    HIT_TALEP_USTLEN = HIT_OGR_AKIS_BASE + 40,   // +0..: sayfadaki satir
    HIT_TALEP_AYRINTI = HIT_OGR_AKIS_BASE + 60,  // +0..: sunum modunda puanlama ayrintisi
    HIT_TAMAM_GIRIS  = HIT_OGR_TOPLULUK_BASE + 1
};
constexpr int SAYFA_TALEP = 8;

D2D1_RECT_F R(float l, float t, float r, float b) { return D2D1::RectF(l, t, r, b); }
std::wstring No(std::uint32_t n) { return L"#" + std::to_wstring(n); }

bool Uyar(const GuiDurum& d, const AktifTalepKart& t) { return d.kategoriFiltre == -1 || t.kat == static_cast<std::uint32_t>(d.kategoriFiltre); }
int SayfaSayisi(const GuiDurum& d) {
    const int n = static_cast<int>(std::count_if(d.canliTalepler.begin(), d.canliTalepler.end(), [&d](const AktifTalepKart& t) { return Uyar(d, t); }));
    return (std::max)(1, (n + SAYFA_TALEP - 1) / SAYFA_TALEP);
}
int GecerliSayfa(const GuiDurum& d) { return (std::max)(0, (std::min)(d.talepSayfa, SayfaSayisi(d) - 1)); }
std::vector<const AktifTalepKart*> Sayfa(const GuiDurum& d) {
    std::vector<const AktifTalepKart*> l;
    int atla = GecerliSayfa(d) * SAYFA_TALEP;
    for (const AktifTalepKart& t : d.canliTalepler) {
        if (!Uyar(d, t) || atla-- > 0) continue;
        l.push_back(&t);
        if (static_cast<int>(l.size()) == SAYFA_TALEP) break;
    }
    return l;
}
void Rozet(D2dCizici& c, D2D1_RECT_F r, const std::wstring& yazi, D2D1_COLOR_F renk) {
    c.Kutu(r, 8.0f, AlfaIle(renk, 0.16f), AlfaIle(renk, 0.55f), 1.0f);
    c.Yazi(yazi, r, c.govde12Kalin, renk, DWRITE_TEXT_ALIGNMENT_CENTER);
}
} // namespace

// Talepler: herkes butun acik talepleri gorur ve kendisine teklif gelmemis olsa da ustlenebilir.
void EkranOgrenciAkisCiz(D2dCizici& c, const TemaPaleti& tema, const GuiDurum& d, D2D1_RECT_F alan, HitListesi& hitler) {
    const float sol = alan.left + 18.0f, sag = alan.right - 18.0f, ust = alan.top + 14.0f;
    c.Yazi(L"Talepler", R(sol, ust, sag, ust + 30.0f), c.baslik20, tema.yaziAna);
    c.Yazi(L"Eşleştirmeyi yapay zeka kendisi yapar. Sana teklif gelmemiş olsa da istediğin işi üstlenebilirsin.", R(sol, ust + 32.0f, sag, ust + 54.0f), c.govde13, tema.yaziIkincil);

    std::size_t teklif = 0u, eslesen = 0u;
    for (const auto& t : d.canliTalepler) { teklif += t.teklifNo != 0u; eslesen += t.durum == kampus::yz::TalepDurumu::ESLESTI; }
    const float ry = ust + 64.0f, rw = (sag - sol - 24.0f) / 4.0f;
    const std::wstring rozet[4] = {L"Açık talep: " + std::to_wstring(d.canliTalepler.size() - eslesen), L"Cevap bekleyen teklif: " + std::to_wstring(teklif), L"Yardım süren: " + std::to_wstring(eslesen),
                                   L"Kayıtlı öğrenci: " + std::to_wstring(d.canliProfilSayisi)};
    const D2D1_COLOR_F renk[4] = {tema.mavi, tema.amber, tema.yesil, tema.turkuaz};
    for (int i = 0; i < 4; ++i) Rozet(c, R(sol + static_cast<float>(i) * (rw + 8.0f), ry, sol + static_cast<float>(i) * (rw + 8.0f) + rw, ry + 30.0f), rozet[i], renk[i]);

    static const wchar_t* const FILTRE[7] = {L"Tümü", L"Kitap", L"Lab", L"Not", L"Mentorluk", L"Askıda", L"Engelsiz"};
    const float fy = ry + 40.0f, fw = (sag - sol - 6.0f * 6.0f) / 7.0f;
    for (int i = 0; i < 7; ++i) {
        const float x = sol + static_cast<float>(i) * (fw + 6.0f);
        c.TintButon(R(x, fy, x + fw, fy + 30.0f), FILTRE[i], tema.turkuaz, d.kategoriFiltre == i - 1, hitler.HoverMi(HIT_TALEP_FILTRE + i), hitler, HIT_TALEP_FILTRE + i);
    }

    const D2D1_RECT_F l = R(sol, fy + 40.0f, sag, alan.bottom - 6.0f);
    c.Kutu(l, 12.0f, tema.yuzey1, tema.kenarlik, 1.0f);
    const std::size_t kalan = d.otoKuyruk.size() - d.otoSira;
    c.Yazi(!d.sistem.Motor().yzAcik() ? L"Yapay zeka kapalı: otomatik eşleştirme durdu"
           : (kalan > 0u ? L"Yapay zeka eşleştiriyor, kalan: " + std::to_wstring(kalan) : std::wstring(L"Bütün talepler değerlendirildi")),
           R(l.left + 16.0f, l.top + 6.0f, l.right - 200.0f, l.top + 32.0f), c.govde12Kalin, !d.sistem.Motor().yzAcik() ? tema.kirmizi : (kalan > 0u ? tema.mor : tema.yaziIkincil));
    if (SayfaSayisi(d) > 1) {
        c.TintButon(R(l.right - 178.0f, l.top + 6.0f, l.right - 146.0f, l.top + 32.0f), L"◀", tema.mavi, false, hitler.HoverMi(HIT_TALEP_GERI), hitler, HIT_TALEP_GERI);
        c.Yazi(std::to_wstring(GecerliSayfa(d) + 1) + L" / " + std::to_wstring(SayfaSayisi(d)), R(l.right - 144.0f, l.top + 6.0f, l.right - 44.0f, l.top + 32.0f), c.mono12, tema.yaziIkincil, DWRITE_TEXT_ALIGNMENT_CENTER);
        c.TintButon(R(l.right - 42.0f, l.top + 6.0f, l.right - 10.0f, l.top + 32.0f), L"▶", tema.mavi, false, hitler.HoverMi(HIT_TALEP_ILERI), hitler, HIT_TALEP_ILERI);
    }
    const auto s = Sayfa(d);
    if (s.empty()) c.Yazi(L"Bu filtrede açık talep yok.", R(l.left + 16.0f, l.top + 44.0f, l.right - 16.0f, l.top + 74.0f), c.govde13, tema.yaziIkincil);
    const float adim = (std::min)(60.0f, (l.bottom - l.top - 44.0f) / static_cast<float>(SAYFA_TALEP));
    for (std::size_t i = 0u; i < s.size(); ++i) {
        const AktifTalepKart& t = *s[i];
        const float y = l.top + 38.0f + static_cast<float>(i) * adim;
        const D2D1_RECT_F r = R(l.left + 10.0f, y, l.right - 10.0f, y + adim - 6.0f);
        const bool eslesti = t.durum == kampus::yz::TalepDurumu::ESLESTI, benim = d.oturumNo != 0u && t.ogrNo == d.oturumNo, bana = d.oturumNo != 0u && t.teklifNo == d.oturumNo;
        c.Kutu(r, 9.0f, tema.yuzey2, eslesti ? AlfaIle(tema.yesil, 0.55f) : (bana ? tema.mor : tema.kenarlik), bana ? 1.5f : 1.0f);
        const float orta = r.left + (r.right - r.left) * 0.52f;
        c.Yazi(No(t.kaynakId) + L"  " + KategoriAdi(t.kat) + L"  •  " + BinaAdi(t.bina), R(r.left + 12.0f, r.top + 3.0f, orta, r.top + (adim - 6.0f) * 0.5f), c.govde12Kalin, tema.yaziAna);
        c.Yazi(L"İsteyen " + No(t.ogrNo) + L" • aciliyet " + std::to_wstring(t.acil) + L"/15 • " + std::to_wstring(t.bekleme) + L" gündür bekliyor • öncelik " + std::to_wstring(t.oncelik),
               R(r.left + 12.0f, r.top + (adim - 6.0f) * 0.5f, orta, r.bottom - 3.0f), c.mono11, tema.yaziIkincil);
        std::wstring durum = L"Uygun kişi aranıyor";
        D2D1_COLOR_F dr = tema.yaziIkincil;
        if (eslesti) { durum = t.destekciNo == d.oturumNo && d.oturumNo != 0u ? std::wstring(L"Sen üstlendin") : No(t.destekciNo) + L" yardım ediyor"; dr = tema.yesil; if (t.bildirildi) { durum += L", onay bekleniyor"; dr = tema.amber; } }
        else if (bana) { durum = L"Yapay zeka bunu sana gönderdi"; dr = tema.mor; }
        else if (t.teklifNo != 0u) { durum = L"Teklif " + No(t.teklifNo) + L" numarada"; dr = tema.amber; }
        c.Yazi(durum, R(orta + 8.0f, r.top, r.right - (d.sunumModu ? 214.0f : 118.0f), r.bottom), c.govde13, dr);
        const D2D1_RECT_F b = R(r.right - 108.0f, r.top + 8.0f, r.right - 8.0f, r.bottom - 8.0f);
        const int id = HIT_TALEP_USTLEN + static_cast<int>(i), ay = HIT_TALEP_AYRINTI + static_cast<int>(i);
        if (d.sunumModu) c.TintButon(R(b.left - 96.0f, b.top, b.left - 8.0f, b.bottom), L"Ayrıntı", tema.mavi, false, hitler.HoverMi(ay), hitler, ay);
        if (benim) c.Yazi(L"Senin talebin", b, c.govde12Kalin, tema.mavi, DWRITE_TEXT_ALIGNMENT_CENTER);
        else if (!eslesti) c.TintButon(b, bana ? L"Kabul Et" : L"Üstlen", bana ? tema.yesil : tema.mor, bana, hitler.HoverMi(id), hitler, id);
    }
}

bool EkranOgrenciAkisTikla(GuiDurum& d, int hitId, bool sagTik) {
    if (sagTik) return false;
    if (hitId == HIT_TALEP_GERI || hitId == HIT_TALEP_ILERI) {
        const int eski = GecerliSayfa(d);
        d.talepSayfa = eski + (hitId == HIT_TALEP_ILERI ? 1 : -1);
        d.talepSayfa = GecerliSayfa(d);
        return d.talepSayfa != eski;
    }
    if (hitId >= HIT_TALEP_FILTRE && hitId < HIT_TALEP_FILTRE + 7) {
        d.talepSayfa = 0;
        d.kategoriFiltre = hitId - HIT_TALEP_FILTRE - 1;
        return true;
    }
    const auto s = Sayfa(d);
    const auto satir = [&](int taban) { const int i = hitId - taban; return i >= 0 && i < static_cast<int>(s.size()) ? s[static_cast<std::size_t>(i)] : nullptr; };
    if (const auto* t = satir(HIT_TALEP_USTLEN)) {
        if (t->durum == kampus::yz::TalepDurumu::ESLESTI) return false;
        const std::uint32_t no = t->kaynakId;              // t, liste yenilenince gecersizlesir
        if (d.oturumNo != 0u && t->teklifNo == d.oturumNo) TeklifiCevapla(d, no, true);
        else TalebiUstlen(d, no);
        return true;
    }
    if (const auto* t = d.sunumModu ? satir(HIT_TALEP_AYRINTI) : nullptr) { OneriEkraniAc(d, t->kaynakId); return true; }
    return false;
}

// Tamamlanan talepler: giris yapan ogrencinin yardim ettigi ve yardim aldigi bitmis isler.
void EkranOgrenciToplulukCiz(D2dCizici& c, const TemaPaleti& tema, const GuiDurum& d, D2D1_RECT_F alan, HitListesi& hitler) {
    const float sol = alan.left + 18.0f, sag = alan.right - 18.0f, ust = alan.top + 14.0f;
    c.Yazi(L"Tamamlanan Talepler", R(sol, ust, sag, ust + 30.0f), c.baslik20, tema.yaziAna);
    if (d.oturumNo == 0u) {
        c.Yazi(L"Kendi tamamlanan işlerini görmek için giriş yap.", R(sol, ust + 32.0f, sag, ust + 54.0f), c.govde13, tema.yaziIkincil);
        c.TintButon(R(sol, ust + 68.0f, sol + 180.0f, ust + 104.0f), L"Giriş Yap", tema.yesil, true, hitler.HoverMi(HIT_TAMAM_GIRIS), hitler, HIT_TAMAM_GIRIS);
        return;
    }
    kampus::yz::DestekciKaydi k;
    std::uint32_t paket = 0u;
    d.sistem.Motor().destekciGetir(d.oturumNo, k, paket);
    c.Yazi(L"Öğrenci " + No(d.oturumNo) + L"  •  bugüne kadar " + std::to_wstring(k.oneri) + L" teklifin " + std::to_wstring(k.kabul) + L" tanesini kabul etti, " + std::to_wstring(k.tamam) + L" yardımı tamamladı",
           R(sol, ust + 32.0f, sag, ust + 54.0f), c.govde13, tema.yaziIkincil);
    const float gw = (sag - sol - 40.0f) / 6.0f;
    for (int i = 0; i < kampus::yz::KATEGORI_SAYISI; ++i) {
        const float x = sol + static_cast<float>(i) * (gw + 8.0f);
        Rozet(c, R(x, ust + 64.0f, x + gw, ust + 94.0f), std::wstring(KategoriAdi(static_cast<std::uint32_t>(i))) + L": " + std::to_wstring(k.deneyim[i]), k.deneyim[i] > 0u ? tema.yesil : tema.yaziSoluk);
    }
    const float ly = ust + 108.0f, orta = (sol + sag) * 0.5f, alt = alan.bottom - 6.0f;
    for (const bool yardimEden : {true, false}) {
        const D2D1_RECT_F l = yardimEden ? R(sol, ly, orta - 6.0f, alt) : R(orta + 6.0f, ly, sag, alt);
        std::vector<const kampus::uygulama::TalepBilgisi*> v;
        for (const auto& t : d.canliGecmis) if ((yardimEden ? t.destekciNo : t.ogrNo) == d.oturumNo) v.push_back(&t);
        c.Kutu(l, 12.0f, tema.yuzey1, tema.kenarlik, 1.0f);
        c.Yazi((yardimEden ? L"Yardım ettiklerin (" : L"Aldığın yardımlar (") + std::to_wstring(v.size()) + L")", R(l.left + 16.0f, l.top + 8.0f, l.right - 16.0f, l.top + 32.0f), c.altBaslik15, tema.yaziAna);
        if (v.empty()) c.Yazi(yardimEden ? L"Bu programda tamamladığın iş henüz yok. Yukarıdaki sayılar önceki geçmişindir." : L"Tamamlanan talebin yok.", R(l.left + 16.0f, l.top + 38.0f, l.right - 16.0f, l.top + 78.0f), c.govde13, tema.yaziSoluk, DWRITE_TEXT_ALIGNMENT_LEADING, DWRITE_PARAGRAPH_ALIGNMENT_NEAR, true);
        const std::size_t sigan = static_cast<std::size_t>((std::max)(0.0f, (l.bottom - l.top - 44.0f) / 50.0f));
        for (std::size_t i = 0u; i < v.size() && i < sigan; ++i) {
            const auto& t = *v[i];
            const kampus::PaketVerisi p = kampus::asm_cekirdek::Coz_ASM(t.paket32);
            const float y = l.top + 38.0f + static_cast<float>(i) * 50.0f;
            const D2D1_RECT_F r = R(l.left + 12.0f, y, l.right - 12.0f, y + 44.0f);
            c.Kutu(r, 8.0f, tema.yuzey2, tema.kenarlik, 0.8f);
            c.Yazi(No(t.no) + L"  " + KategoriAdi(p.kategori) + L" • " + BinaAdi(p.bina), R(r.left + 12.0f, r.top + 4.0f, r.right - 12.0f, r.top + 23.0f), c.govde12Kalin, tema.yaziAna);
            c.Yazi(yardimEden ? L"Yardım alan: " + No(t.ogrNo) : L"Yardım eden: " + No(t.destekciNo), R(r.left + 12.0f, r.top + 22.0f, r.right - 12.0f, r.bottom - 3.0f), c.mono11, tema.yesil);
        }
    }
}

bool EkranOgrenciToplulukTikla(GuiDurum& d, int hitId, bool sagTik) {
    if (sagTik || hitId != HIT_TAMAM_GIRIS || d.oturumNo != 0u) return false;
    d.aktifEkran = EKRAN_HESAP;
    d.odakliGirdiId = HIT_INPUT_YARDIM_OGR;
    return true;
}
} // namespace gui
