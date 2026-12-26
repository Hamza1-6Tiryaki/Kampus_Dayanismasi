#include "ekran_ogrenci_akis.h"

#include <algorithm>
#include <cstdint>
#include <cwchar>
#include <string>
#include <vector>

#include "ekran_hesap.h"
#include "ekran_oneri.h"
#include "../asm_cekirdek/paket_asm.h"

namespace gui {
namespace {
enum : int {
    HIT_ARAMA_SIL    = HIT_OGR_AKIS_BASE + 13,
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

// Turkce harf ve buyuk/kucuk farki aranmaz: "kutuphane", "Kütüphane" ile eslesir.
wchar_t Sade(wchar_t c) {
    switch (c) {
        case L'ç': case L'Ç': return L'c';
        case L'ğ': case L'Ğ': return L'g';
        case L'ı': case L'I': case L'İ': return L'i';
        case L'ö': case L'Ö': return L'o';
        case L'ş': case L'Ş': return L's';
        case L'ü': case L'Ü': return L'u';
        default: return c >= L'A' && c <= L'Z' ? static_cast<wchar_t>(c + 32) : c;
    }
}
std::wstring Sade(std::wstring s) { for (wchar_t& c : s) c = Sade(c); return s; }

// Aranan bir kelime. Sayi: talep numarasi veya kisi numarasi. Yazi: yardim turu veya bina adinin bir parcasi.
struct Kelime {
    bool sayi = false, tam = false;      // tam: numaranin butunu yazilmis olmali
    bool kisiOnek = false;               // kisi numarasinin ilk hanelerine de bakilir
    std::uint64_t deger = 0u;
    std::uint32_t kategoriler = 0u, binalar = 0u;
};
std::vector<Kelime> Coz(const std::wstring& arama) {
    std::vector<Kelime> l;
    const std::wstring s = Sade(arama);
    for (std::size_t i = 0u; i < s.size();) {
        if (s[i] == L' ') { ++i; continue; }
        std::wstring w = s.substr(i, s.find(L' ', i) - i);
        i += w.size();
        Kelime k;
        k.tam = w[0] == L'#';
        if (k.tam) w.erase(0u, 1u);
        if (w.empty()) continue;         // yalniz "#": numara henuz yazilmadi
        k.sayi = w.find_first_not_of(L"0123456789") == std::wstring::npos;
        if (k.sayi) {
            k.deger = std::wcstoull(w.c_str(), nullptr, 10);
            k.kisiOnek = !k.tam && w.size() >= 4u;
        } else {
            for (std::uint32_t n = 0u; n < 6u; ++n) if (Sade(KategoriAdi(n)).find(w) != std::wstring::npos) k.kategoriler |= 1u << n;
            for (std::uint32_t n = 0u; n < 9u; ++n) if (Sade(BinaAdi(n)).find(w) != std::wstring::npos) k.binalar |= 1u << n;
        }
        l.push_back(k);
    }
    return l;
}
bool NumaraUyar(std::uint64_t no, std::uint64_t aranan, bool onek) {
    if (aranan == 0u) return false;
    if (onek) while (no > aranan) no /= 10u;
    return no == aranan;
}
bool KelimeUyar(const Kelime& k, const AktifTalepKart& t) {
    if (!k.sayi) return ((k.kategoriler >> t.kat) & 1u) != 0u || ((k.binalar >> t.bina) & 1u) != 0u;
    return NumaraUyar(t.kaynakId, k.deger, !k.tam) || NumaraUyar(t.ogrNo, k.deger, k.kisiOnek) ||
           NumaraUyar(t.teklifNo, k.deger, k.kisiOnek) || NumaraUyar(t.destekciNo, k.deger, k.kisiOnek);
}
int SayfaSayisi(std::size_t n) { return (std::max)(1, (static_cast<int>(n) + SAYFA_TALEP - 1) / SAYFA_TALEP); }
int GecerliSayfa(const GuiDurum& d, std::size_t n) { return (std::max)(0, (std::min)(d.talepSayfa, SayfaSayisi(n) - 1)); }
std::vector<const AktifTalepKart*> Sayfa(const GuiDurum& d, const std::vector<const AktifTalepKart*>& l) {
    const std::size_t bas = static_cast<std::size_t>(GecerliSayfa(d, l.size()) * SAYFA_TALEP), son = (std::min)(l.size(), bas + SAYFA_TALEP);
    return {l.begin() + static_cast<std::ptrdiff_t>(bas), l.begin() + static_cast<std::ptrdiff_t>(son)};
}
void Rozet(D2dCizici& c, D2D1_RECT_F r, const std::wstring& yazi, D2D1_COLOR_F renk) {
    c.Kutu(r, 8.0f, AlfaIle(renk, 0.16f), AlfaIle(renk, 0.55f), 1.0f);
    c.Yazi(yazi, r, c.govde12Kalin, renk, DWRITE_TEXT_ALIGNMENT_CENTER);
}
} // namespace

std::vector<const AktifTalepKart*> TalepListesi(const GuiDurum& d) {
    const std::vector<Kelime> kelimeler = Coz(d.talepArama);
    std::vector<const AktifTalepKart*> l;
    for (const AktifTalepKart& t : d.canliTalepler)
        if ((d.kategoriFiltre == -1 || t.kat == static_cast<std::uint32_t>(d.kategoriFiltre)) &&
            std::all_of(kelimeler.begin(), kelimeler.end(), [&t](const Kelime& k) { return KelimeUyar(k, t); })) l.push_back(&t);
    std::stable_partition(l.begin(), l.end(), [&kelimeler](const AktifTalepKart* t) {
        return std::any_of(kelimeler.begin(), kelimeler.end(), [t](const Kelime& k) { return k.sayi && k.deger == t->kaynakId; }); });
    return l;
}

// Talepler: herkes butun acik talepleri gorur ve kendisine teklif gelmemis olsa da ustlenebilir.
void EkranOgrenciAkisCiz(D2dCizici& c, const TemaPaleti& tema, const GuiDurum& d, D2D1_RECT_F alan, HitListesi& hitler) {
    const float sol = alan.left + 18.0f, sag = alan.right - 18.0f, ust = alan.top + 14.0f;
    const auto liste = TalepListesi(d);
    const bool araniyor = !d.talepArama.empty();
    const float kutuSol = (std::max)(sol + 130.0f, sag - 420.0f), silSol = sag - 76.0f;
    c.Yazi(L"Talepler", R(sol, ust, kutuSol - 8.0f, ust + 30.0f), c.baslik20, tema.yaziAna);
    c.MetinKutusuCiz(R(kutuSol, ust - 2.0f, araniyor ? silSol - 6.0f : sag, ust + 28.0f), L"", d.talepArama, L"Ara: talep no, öğrenci no, tür veya bina",
                     d.odakliGirdiId == HIT_INPUT_ARAMA, hitler.HoverMi(HIT_INPUT_ARAMA), hitler, HIT_INPUT_ARAMA);
    if (araniyor) c.TintButon(R(silSol, ust - 2.0f, sag, ust + 28.0f), L"Temizle", tema.kirmizi, false, hitler.HoverMi(HIT_ARAMA_SIL), hitler, HIT_ARAMA_SIL);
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
    const int sayfaSayisi = SayfaSayisi(liste.size());
    c.Yazi((araniyor ? L"Arama: " + std::to_wstring(liste.size()) + L" sonuç  •  " : std::wstring()) + (!d.sistem.Motor().yzAcik() ? L"Yapay zeka kapalı: otomatik eşleştirme durdu"
           : (kalan > 0u ? L"Yapay zeka eşleştiriyor, kalan: " + std::to_wstring(kalan) : std::wstring(L"Bütün talepler değerlendirildi"))),
           R(l.left + 16.0f, l.top + 6.0f, l.right - 200.0f, l.top + 32.0f), c.govde12Kalin, !d.sistem.Motor().yzAcik() ? tema.kirmizi : (kalan > 0u ? tema.mor : tema.yaziIkincil));
    if (sayfaSayisi > 1) {
        c.TintButon(R(l.right - 178.0f, l.top + 6.0f, l.right - 146.0f, l.top + 32.0f), L"◀", tema.mavi, false, hitler.HoverMi(HIT_TALEP_GERI), hitler, HIT_TALEP_GERI);
        c.Yazi(std::to_wstring(GecerliSayfa(d, liste.size()) + 1) + L" / " + std::to_wstring(sayfaSayisi), R(l.right - 144.0f, l.top + 6.0f, l.right - 44.0f, l.top + 32.0f), c.mono12, tema.yaziIkincil, DWRITE_TEXT_ALIGNMENT_CENTER);
        c.TintButon(R(l.right - 42.0f, l.top + 6.0f, l.right - 10.0f, l.top + 32.0f), L"▶", tema.mavi, false, hitler.HoverMi(HIT_TALEP_ILERI), hitler, HIT_TALEP_ILERI);
    }
    const auto s = Sayfa(d, liste);
    if (s.empty()) c.Yazi(!araniyor ? L"Bu filtrede açık talep yok." : (d.kategoriFiltre == -1 ? L"Aramana uyan açık talep yok." : L"Bu kategoride aramana uyan talep yok. Tümü'nü seçip yeniden bakabilirsin."), R(l.left + 16.0f, l.top + 44.0f, l.right - 16.0f, l.top + 74.0f), c.govde13, tema.yaziIkincil);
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
    if (hitId == HIT_INPUT_ARAMA) { d.odakliGirdiId = hitId; return true; }
    if (hitId == HIT_ARAMA_SIL) { d.talepArama.clear(); d.talepSayfa = 0; d.odakliGirdiId = HIT_INPUT_ARAMA; return true; }
    const auto liste = TalepListesi(d);
    if (hitId == HIT_TALEP_GERI || hitId == HIT_TALEP_ILERI) {
        const int eski = GecerliSayfa(d, liste.size());
        d.talepSayfa = eski + (hitId == HIT_TALEP_ILERI ? 1 : -1);
        d.talepSayfa = GecerliSayfa(d, liste.size());
        return d.talepSayfa != eski;
    }
    if (hitId >= HIT_TALEP_FILTRE && hitId < HIT_TALEP_FILTRE + 7) {
        d.talepSayfa = 0;
        d.kategoriFiltre = hitId - HIT_TALEP_FILTRE - 1;
        return true;
    }
    const auto s = Sayfa(d, liste);
    const auto satir = [&](int taban) { const int i = hitId - taban; return i >= 0 && i < static_cast<int>(s.size()) ? s[static_cast<std::size_t>(i)] : nullptr; };
    if (const auto* t = satir(HIT_TALEP_USTLEN)) {
        if (t->durum == kampus::yz::TalepDurumu::ESLESTI) return false;
        d.odakliGirdiId = -1;
        const std::uint32_t no = t->kaynakId;              // t, liste yenilenince gecersizlesir
        if (d.oturumNo != 0u && t->teklifNo == d.oturumNo) TeklifiCevapla(d, no, true);
        else TalebiUstlen(d, no);
        return true;
    }
    if (const auto* t = d.sunumModu ? satir(HIT_TALEP_AYRINTI) : nullptr) { d.odakliGirdiId = -1; OneriEkraniAc(d, t->kaynakId); return true; }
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
