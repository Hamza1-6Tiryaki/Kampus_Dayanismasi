#include "ekran_hesap.h"

#include <algorithm>
#include <cstdlib>
#include <string>
#include <vector>

#include "ekran_oneri.h"
#include "../asm_cekirdek/paket_asm.h"

namespace gui {
namespace {
enum : int {
    HIT_HESAP_CIKIS  = HIT_HESAP_BASE + 2,
    HIT_HESAP_KAYDOL = HIT_HESAP_BASE + 3,
    HIT_HESAP_KABUL  = HIT_HESAP_BASE + 4,
    HIT_HESAP_RED    = HIT_HESAP_BASE + 5,
    HIT_HESAP_ROTA   = HIT_HESAP_BASE + 6,
    HIT_HESAP_PROFIL = HIT_HESAP_BASE + 7,
    HIT_HESAP_ISLER  = HIT_HESAP_BASE + 8,
    HIT_HESAP_TAMAM  = HIT_HESAP_BASE + 20,   // +0..: kendi talebi tamamlandi
    HIT_HESAP_YARIDA = HIT_HESAP_BASE + 30,   // +0..: kendi talebi yarida kaldi
    HIT_HESAP_GOREV  = HIT_HESAP_BASE + 40,   // +0..: ustlendigi isin rotasi
    HIT_HESAP_BIRAK  = HIT_HESAP_BASE + 50,   // +0..: ustlendigi isi birakma
    HIT_HESAP_USTLEN = HIT_HESAP_BASE + 60,   // +0..: onerilen isi ustlenme
    HIT_HESAP_BITTI  = HIT_HESAP_BASE + 80    // +0..: ustlendigi isi bitirdigini bildirme
};
constexpr int SATIR = 3;                       // ustlenilenler ve talepler listesinde gorunen en cok kayit
constexpr float SATIR_H = 50.0f;

D2D1_RECT_F R(float l, float t, float r, float b) { return D2D1::RectF(l, t, r, b); }
std::uint32_t YazilanNo(const GuiDurum& d) { return static_cast<std::uint32_t>(std::strtoul(d.yardimOgrStr.c_str(), nullptr, 10)); }
bool Kayitli(const GuiDurum& d, std::uint32_t no) {
    kampus::yz::DestekciKaydi k;
    std::uint32_t p = 0u;
    return no != 0u && d.sistem.Motor().destekciGetir(no, k, p);
}
const AktifTalepKart* Teklif(const GuiDurum& d) {
    if (d.oturumNo != 0u) for (const auto& t : d.canliTalepler) if (t.teklifNo == d.oturumNo) return &t;
    return nullptr;
}
std::vector<const AktifTalepKart*> Liste(const GuiDurum& d, bool gorev) {
    std::vector<const AktifTalepKart*> l;
    for (const auto& t : d.canliTalepler) {
        const bool eslesti = t.durum == kampus::yz::TalepDurumu::ESLESTI;
        if (gorev ? (eslesti && t.destekciNo == d.oturumNo) : t.ogrNo == d.oturumNo) l.push_back(&t);
    }
    // Liste kisa: bu kisiden islem bekleyen satirlar once gelir (yardim edende bildirilmemis, isteyende onay bekleyen isler).
    std::stable_partition(l.begin(), l.end(), [gorev](const AktifTalepKart* t) { return t->bildirildi != gorev; });
    return l;
}
void RotaAc(GuiDurum& d, const AktifTalepKart& t) {
    kampus::yz::DestekciKaydi k;
    std::uint32_t p = 0u;
    d.baslangicBina = d.sistem.Motor().destekciGetir(d.oturumNo, k, p) ? kampus::asm_cekirdek::Coz_ASM(p).bina % 9 : 0;
    d.hedefBina = static_cast<int>(t.bina % 9u);
    d.sadeceEngelsiz = (t.bayrak & kampus::BAYRAK_REFAKAT) != 0u;
    d.bfsModu = false;
    d.aktifEkran = EKRAN_ROTA;
}
const AktifTalepKart* Kart(const GuiDurum& d, std::uint32_t no) {
    for (const auto& t : d.canliTalepler) if (t.kaynakId == no) return &t;
    return nullptr;
}
std::wstring No(std::uint32_t n) { return L"#" + std::to_wstring(n); }
void SatirCiz(D2dCizici& c, const TemaPaleti& tema, D2D1_RECT_F r, const AktifTalepKart& t, const std::wstring& alt, D2D1_COLOR_F renk, float dugmeler) {
    c.Kutu(r, 8.0f, tema.yuzey2, tema.kenarlik, 0.8f);
    c.Yazi(No(t.kaynakId) + L"  " + KategoriAdi(t.kat) + L" • " + BinaAdi(t.bina), R(r.left + 12.0f, r.top + 4.0f, r.right - dugmeler, r.top + 23.0f), c.govde12Kalin, tema.yaziAna);
    c.Yazi(alt, R(r.left + 12.0f, r.top + 22.0f, r.right - dugmeler, r.bottom - 3.0f), c.mono11, renk);
}
void ListeCiz(D2dCizici& c, const TemaPaleti& tema, const GuiDurum& d, HitListesi& hitler, D2D1_RECT_F k, bool gorev) {
    const auto l = Liste(d, gorev);
    const std::wstring fazla = static_cast<int>(l.size()) > SATIR ? L", ilk " + std::to_wstring(SATIR) : L"";
    c.Kutu(k, 12.0f, tema.yuzey1, tema.kenarlik, 1.0f);
    c.Yazi((gorev ? L"Üstlendiğin yardımlar (" : L"Taleplerin (") + std::to_wstring(l.size()) + fazla + L")", R(k.left + 16.0f, k.top + 8.0f, k.right - 16.0f, k.top + 32.0f), c.altBaslik15, tema.yaziAna);
    if (l.empty()) c.Yazi(gorev ? L"Kabul ettiğin veya üstlendiğin işler burada görünür. İş bitince Yardım Ettim'e basarsın, yardım isteyen onaylar." : L"Açık talebin yok. Yardım İste ekranından cümleyle açabilirsin.", R(k.left + 16.0f, k.top + 38.0f, k.right - 16.0f, k.top + 78.0f), c.govde13, tema.yaziSoluk, DWRITE_TEXT_ALIGNMENT_LEADING, DWRITE_PARAGRAPH_ALIGNMENT_NEAR, true);
    for (int i = 0; i < (std::min)(SATIR, static_cast<int>(l.size())); ++i) {
        const AktifTalepKart& t = *l[static_cast<std::size_t>(i)];
        const float y = k.top + 38.0f + static_cast<float>(i) * SATIR_H;
        const D2D1_RECT_F r = R(k.left + 12.0f, y, k.right - 12.0f, y + 44.0f);
        const bool eslesti = t.durum == kampus::yz::TalepDurumu::ESLESTI;
        std::wstring s = L"Yapay zeka uygun kişi arıyor";
        D2D1_COLOR_F renk = tema.yaziIkincil;
        if (gorev && t.bildirildi) { s = No(t.ogrNo) + L" onayı bekleniyor"; renk = tema.amber; }
        else if (gorev) { s = L"Yardım isteyen: " + No(t.ogrNo); renk = tema.yesil; }
        else if (t.bildirildi) { s = No(t.destekciNo) + L" yardım ettiğini bildirdi"; renk = tema.amber; }
        else if (eslesti) { s = No(t.destekciNo) + L" yardım ediyor"; renk = tema.yesil; }
        else if (t.teklifNo != 0u) { s = L"Teklif " + No(t.teklifNo) + L" numarada, cevap bekleniyor"; renk = tema.amber; }
        else if (!d.sistem.Motor().yzAcik()) s = L"Yapay zeka kapalı; biri üstlenebilir";
        const bool dugme = gorev || eslesti;
        SatirCiz(c, tema, r, t, s, renk, !dugme ? 12.0f : (gorev ? (t.bildirildi ? 132.0f : 234.0f) : 190.0f));
        if (!dugme) continue;
        const int a = (gorev ? HIT_HESAP_GOREV : HIT_HESAP_TAMAM) + i, b = (gorev ? HIT_HESAP_BIRAK : HIT_HESAP_YARIDA) + i;
        if (gorev) {
            const int e = HIT_HESAP_BITTI + i;
            const float x = t.bildirildi ? r.right - 126.0f : r.right - 228.0f;
            c.TintButon(R(x, r.top + 7.0f, x + 56.0f, r.bottom - 7.0f), L"Rota", tema.turkuaz, false, hitler.HoverMi(a), hitler, a);
            if (!t.bildirildi) c.TintButon(R(r.right - 166.0f, r.top + 7.0f, r.right - 70.0f, r.bottom - 7.0f), L"Yardım Ettim", tema.yesil, true, hitler.HoverMi(e), hitler, e);
            c.TintButon(R(r.right - 64.0f, r.top + 7.0f, r.right - 8.0f, r.bottom - 7.0f), L"Bırak", tema.kirmizi, false, hitler.HoverMi(b), hitler, b);
            continue;
        }
        c.TintButon(R(r.right - 184.0f, r.top + 7.0f, r.right - 92.0f, r.bottom - 7.0f), t.bildirildi ? L"Onayla" : L"Tamamlandı", tema.yesil, true, hitler.HoverMi(a), hitler, a);
        c.TintButon(R(r.right - 86.0f, r.top + 7.0f, r.right - 8.0f, r.bottom - 7.0f), L"Yarıda", tema.kirmizi, false, hitler.HoverMi(b), hitler, b);
    }
}
void UygunIslerCiz(D2dCizici& c, const TemaPaleti& tema, const GuiDurum& d, HitListesi& hitler, D2D1_RECT_F k, bool konuVar, bool saatVar) {
    c.Kutu(k, 12.0f, tema.yuzey1, AlfaIle(tema.mor, 0.45f), 1.0f);
    c.Yazi(L"Yapay zekanın sana uygun bulduğu işler", R(k.left + 16.0f, k.top + 8.0f, k.right - 16.0f, k.top + 32.0f), c.altBaslik15, tema.yaziAna);
    if (d.uygunIsSayisi == 0) {
        c.Yazi(!d.sistem.Motor().yzAcik() ? L"Yapay zeka kapalı. Talepler ekranından istediğin işi yine de üstlenebilirsin."
               : (!konuVar ? L"Profilim sekmesinde yardım edebileceğin konuları işaretle; sana uygun işler burada sıralansın."
                  : (!saatVar ? L"Boş saatin girilmemiş; kimseyle ortak saatin olmadığı için uygun iş bulunamadı. Profilim sekmesinden boş saatlerini işaretle."
                              : L"Şu anda sana orta veya yüksek uyumlu iş yok. Boş saatlerini ve konularını genişletebilir ya da Talepler ekranından istediğin işi üstlenebilirsin.")),
               R(k.left + 16.0f, k.top + 38.0f, k.right - 16.0f, k.top + 98.0f), c.govde13, tema.yaziSoluk, DWRITE_TEXT_ALIGNMENT_LEADING, DWRITE_PARAGRAPH_ALIGNMENT_NEAR, true);
        return;
    }
    const int sigan = (std::min)(d.uygunIsSayisi, static_cast<int>((k.bottom - k.top - 42.0f) / SATIR_H));
    for (int i = 0; i < sigan; ++i) {
        const auto& u = d.uygunIsler[i];
        const AktifTalepKart* t = Kart(d, u.talepNo);
        if (t == nullptr) continue;
        const float y = k.top + 38.0f + static_cast<float>(i) * SATIR_H;
        const D2D1_RECT_F r = R(k.left + 12.0f, y, k.right - 12.0f, y + 44.0f);
        const bool yuksek = u.puan >= UYUM_YUKSEK;
        const std::wstring uyum = yuksek ? L"uyum yüksek" : L"uyum orta";
        SatirCiz(c, tema, r, *t, uyum + (d.sunumModu ? L" (" + std::to_wstring(u.puan) + L")" : L"") + L" • " + std::to_wstring(u.mesafe) + L" m • " + std::to_wstring(u.ortakSaat) + L" ortak saat",
                 yuksek ? tema.yesil : tema.amber, 96.0f);
        const int id = HIT_HESAP_USTLEN + i;
        c.TintButon(R(r.right - 88.0f, r.top + 7.0f, r.right - 8.0f, r.bottom - 7.0f), L"Üstlen", tema.mor, false, hitler.HoverMi(id), hitler, id);
    }
}
void SonucYaz(GuiDurum& d, std::uint32_t no, bool tamam) {
    if (!d.sistem.Motor().sonuclandir(no, tamam)) { d.hesapMesaji = d.sistem.Motor().hata(); return; }
    OlayEkle(d, "Talep #" + std::to_string(no) + (tamam ? " tamamlandı." : " yarıda kaldı; yapay zeka yeni birini arıyor."));
    CanliOzetYenile(d);
    OneriEkraniGuncelle(d);
    d.hesapMesaji = d.sonBildirim;
}
void BittiBildir(GuiDurum& d, std::uint32_t no, std::uint32_t isteyen) {
    if (!d.sistem.Motor().bildir(no, d.oturumNo)) { d.hesapMesaji = d.sistem.Motor().hata(); return; }
    OlayEkle(d, "Talep #" + std::to_string(no) + ": #" + std::to_string(d.oturumNo) + " yardım ettiğini bildirdi, onay bekleniyor.");
    CanliOzetYenile(d);
    OneriEkraniGuncelle(d);
    d.hesapMesaji = "Bildirdin. #" + std::to_string(isteyen) + " onaylayınca iş tamamlanmış sayılacak.";
}
int OnayBekleyen(const GuiDurum& d) {
    int n = 0;
    if (d.oturumNo != 0u) for (const auto& t : d.canliTalepler) n += t.bildirildi && t.ogrNo == d.oturumNo;
    return n;
}
} // namespace

bool OturumAc(GuiDurum& d, std::uint32_t ogrNo) {
    if (!Kayitli(d, ogrNo)) return false;
    d.oturumNo = ogrNo;
    d.yardimOgrStr = d.formOgrNo = std::to_string(ogrNo);
    FormProfilYukle(d);
    d.hesapMesaji.clear();
    d.odakliGirdiId = -1;
    UygunIsleriYenile(d);
    OlayEkle(d, "Öğrenci #" + d.yardimOgrStr + " giriş yaptı." + (Teklif(d) != nullptr ? " Cevap bekleyen bir teklifi var." : "") + (OnayBekleyen(d) > 0 ? " Onayını bekleyen iş var." : ""));
    return true;
}
void OturumKapat(GuiDurum& d) {
    if (d.oturumNo != 0u) OlayEkle(d, "Öğrenci #" + std::to_string(d.oturumNo) + " çıkış yaptı.");
    d.oturumNo = 0u;
    d.uygunIsSayisi = 0;
    d.yardimOgrStr.clear();
    d.hesapMesaji.clear();
    d.odakliGirdiId = -1;
}
int GelenTeklifSayisi(const GuiDurum& d) { return Teklif(d) != nullptr ? 1 : 0; }
std::wstring HesapUyarisi(const GuiDurum& d) {
    const int onay = OnayBekleyen(d);
    std::wstring s = GelenTeklifSayisi(d) > 0 ? L"1 teklif" : L"";
    if (onay > 0) s += (s.empty() ? L"" : L", ") + std::to_wstring(onay) + L" onay";
    return s;
}

void KaydolBaslat(GuiDurum& d, const std::string& ogrNo, int donusEkrani) {
    d.formOgrNo = ogrNo;
    // Yeni kisi: formda kalan ornek yetkinlik ve saatler onun adina kaydedilmesin.
    d.formYetkinlik = 0u;
    d.formSaat[0] = d.formSaat[1] = d.formSaat[2] = 0u;
    d.formSinavGun = 0u;
    d.formLabYetki = false;
    d.formProfilKayitli = false;
    d.formHataMesaji.clear();
    d.odakliGirdiId = -1;
    d.kayitDonusu = donusEkrani;
    d.aktifEkran = EKRAN_FORM;
    GunlukEkle(d, "Binanı, dönemini ve boş saatlerini işaretle; ortak saatin olan kişiler bulunur. Yardım etmek istersen yetkinlik de seç.");
}

bool TalebiUstlen(GuiDurum& d, std::uint32_t talepNo) {
    if (d.oturumNo == 0u) {
        d.aktifEkran = EKRAN_HESAP;
        d.odakliGirdiId = HIT_INPUT_YARDIM_OGR;
        d.hesapMesaji = "İş üstlenmek için önce giriş yap.";
        return false;
    }
    if (!d.sistem.Motor().ustlen(talepNo, d.oturumNo)) {
        d.hesapMesaji = d.sistem.Motor().hata();
        GunlukEkle(d, d.hesapMesaji);
        return false;
    }
    OlayEkle(d, "Öğrenci #" + std::to_string(d.oturumNo) + " talep #" + std::to_string(talepNo) + " işini üstlendi.");
    CanliOzetYenile(d);
    OneriEkraniGuncelle(d);
    d.hesapMesaji = "Talep #" + std::to_string(talepNo) + " artık sende. Bitirince Üstlendiğin yardımlar listesinde Yardım Ettim'e bas.";
    return true;
}

void HesapSekmeleriCiz(D2dCizici& c, const TemaPaleti& tema, const GuiDurum& d, float sag, float ust, HitListesi& hitler) {
    const bool profil = d.aktifEkran == EKRAN_FORM, kayit = d.kayitDonusu >= 0;
    if (d.oturumNo == 0u && !kayit) return;
    c.TintButon(R(sag - 352.0f, ust, sag - 242.0f, ust + 32.0f), L"İşlerim", tema.mavi, !profil, hitler.HoverMi(HIT_HESAP_ISLER), hitler, HIT_HESAP_ISLER);
    c.TintButon(R(sag - 236.0f, ust, sag - 126.0f, ust + 32.0f), L"Profilim", tema.mavi, profil, hitler.HoverMi(HIT_HESAP_PROFIL), hitler, HIT_HESAP_PROFIL);
    if (!kayit) c.TintButon(R(sag - 110.0f, ust, sag, ust + 32.0f), L"Çıkış Yap", tema.kirmizi, false, hitler.HoverMi(HIT_HESAP_CIKIS), hitler, HIT_HESAP_CIKIS);
}

void EkranHesapCiz(D2dCizici& c, const TemaPaleti& tema, const GuiDurum& d, D2D1_RECT_F alan, HitListesi& hitler) {
    const float sol = alan.left + 18.0f, sag = alan.right - 18.0f, ust = alan.top + 14.0f;
    if (d.oturumNo == 0u) {
        c.Yazi(L"Hesabına gir", R(sol, ust, sag, ust + 30.0f), c.baslik20, tema.yaziAna);
        c.Yazi(L"Yapay zekanın sana gönderdiği işleri, taleplerini ve profilini burada görürsün.", R(sol, ust + 32.0f, sag, ust + 54.0f), c.govde13, tema.yaziIkincil);
        const D2D1_RECT_F k = R(sol, ust + 68.0f, (std::min)(sag, sol + 520.0f), ust + 218.0f);
        c.Kutu(k, 12.0f, tema.yuzey1, tema.kenarlik, 1.0f);
        c.MetinKutusuCiz(R(k.left + 16.0f, k.top + 14.0f, k.right - 16.0f, k.top + 64.0f), L"Öğrenci numaran", Utf8ToWide(d.yardimOgrStr), L"Örn: 1001",
                         d.odakliGirdiId == HIT_INPUT_YARDIM_OGR, hitler.HoverMi(HIT_INPUT_YARDIM_OGR), hitler, HIT_INPUT_YARDIM_OGR);
        const std::uint32_t no = YazilanNo(d);
        const bool yeni = no != 0u && !Kayitli(d, no);
        const int id = yeni ? HIT_HESAP_KAYDOL : HIT_HESAP_GIRIS;
        c.TintButon(R(k.left + 16.0f, k.top + 74.0f, k.right - 16.0f, k.top + 110.0f), yeni ? L"Kaydol" : L"Giriş Yap", yeni ? tema.mavi : tema.yesil, no != 0u, hitler.HoverMi(id), hitler, id);
        c.Yazi(!d.hesapMesaji.empty() ? Utf8ToWide(d.hesapMesaji) : (yeni ? std::wstring(L"Bu numara kayıtlı değil. Kaydol'a basıp profilini aç.") : std::wstring(L"Ders sürümünde şifre yoktur; numara yeterlidir.")),
               R(k.left + 16.0f, k.top + 118.0f, k.right - 16.0f, k.bottom - 8.0f), c.govde13, d.hesapMesaji.empty() ? tema.yaziSoluk : tema.amber);
        return;
    }

    kampus::yz::DestekciKaydi k;
    std::uint32_t paket = 0u;
    d.sistem.Motor().destekciGetir(d.oturumNo, k, paket);
    c.Yazi(L"Hesabım: Öğrenci #" + std::to_wstring(d.oturumNo), R(sol, ust, sag - 360.0f, ust + 30.0f), c.baslik20, tema.yaziAna);
    c.Yazi(BinaAdi(kampus::asm_cekirdek::Coz_ASM(paket).bina) + std::wstring(L"  •  ") + std::to_wstring(k.kabul) + L"/" + std::to_wstring(k.oneri) + L" teklif kabul  •  " + std::to_wstring(k.tamam) + L" yardım tamam",
           R(sol, ust + 32.0f, sag, ust + 54.0f), c.govde13, tema.yaziIkincil);
    HesapSekmeleriCiz(c, tema, d, sag, ust, hitler);

    // Gelen teklif: kural geregi bir kiside en cok bir tane bekler
    const AktifTalepKart* t = Teklif(d);
    const D2D1_RECT_F g = R(sol, ust + 66.0f, sag, ust + 200.0f);
    c.Kutu(g, 12.0f, tema.yuzey1, t != nullptr ? AlfaIle(tema.yesil, 0.70f) : tema.kenarlik, t != nullptr ? 1.5f : 1.0f);
    c.Yazi(t != nullptr ? L"Sana bir teklif geldi" : L"Gelen teklif", R(g.left + 16.0f, g.top + 10.0f, g.right - 16.0f, g.top + 34.0f), c.altBaslik15, tema.yaziAna);
    if (t != nullptr) {
        kampus::veri::YolSonucu yol{};
        const bool yolVar = d.sistem.Motor().rota(t->kaynakId, d.oturumNo, yol);
        c.Yazi(std::wstring(KategoriAdi(t->kat)) + L"  •  " + BinaAdi(t->bina), R(g.left + 16.0f, g.top + 38.0f, g.right - 16.0f, g.top + 62.0f), c.altBaslik15, tema.yesil);
        c.Yazi(L"Talep #" + std::to_wstring(t->kaynakId) + L"  •  İsteyen: Öğrenci #" + std::to_wstring(t->ogrNo) + L"  •  Aciliyet " + std::to_wstring(t->acil) + L"/15" + (yolVar ? L"  •  Sana " + std::to_wstring(yol.toplamMesafe) + L" m" : std::wstring()),
               R(g.left + 16.0f, g.top + 62.0f, g.right - 16.0f, g.top + 82.0f), c.govde13, tema.yaziIkincil);
        c.Yazi(!d.hesapMesaji.empty() ? Utf8ToWide(d.hesapMesaji) : std::wstring(L"Seni yapay zeka seçti. Reddedersen teklif sıradaki kişiye geçer."), R(g.left + 16.0f, g.top + 94.0f, g.right - 400.0f, g.top + 130.0f), c.govde13, d.hesapMesaji.empty() ? tema.yaziSoluk : tema.amber);
        c.TintButon(R(g.right - 382.0f, g.top + 92.0f, g.right - 272.0f, g.top + 128.0f), L"Rota", tema.turkuaz, false, hitler.HoverMi(HIT_HESAP_ROTA), hitler, HIT_HESAP_ROTA);
        c.TintButon(R(g.right - 262.0f, g.top + 92.0f, g.right - 142.0f, g.top + 128.0f), L"Kabul Et", tema.yesil, true, hitler.HoverMi(HIT_HESAP_KABUL), hitler, HIT_HESAP_KABUL);
        c.TintButon(R(g.right - 132.0f, g.top + 92.0f, g.right - 16.0f, g.top + 128.0f), L"Reddet", tema.kirmizi, false, hitler.HoverMi(HIT_HESAP_RED), hitler, HIT_HESAP_RED);
    } else {
        c.Yazi(!d.hesapMesaji.empty() ? Utf8ToWide(d.hesapMesaji) : std::wstring(k.yetkinlik == 0u ? L"Teklif alabilmek için profilinde yardım edebileceğin konuları işaretle." : L"Şu anda cevap bekleyen teklif yok. Yapay zeka seni seçerse burada görünür."),
               R(g.left + 16.0f, g.top + 44.0f, g.right - 16.0f, g.top + 74.0f), c.govde13, d.hesapMesaji.empty() ? tema.yaziSoluk : tema.yesil);
    }
    const float ly = g.bottom + 12.0f, orta = sol + (sag - sol) * 0.5f, alt = alan.bottom - 6.0f, yari = (alt - ly - 12.0f) * 0.5f;
    UygunIslerCiz(c, tema, d, hitler, R(sol, ly, orta - 6.0f, alt), k.yetkinlik != 0u, (k.saat[0] | k.saat[1] | k.saat[2]) != 0u);
    ListeCiz(c, tema, d, hitler, R(orta + 6.0f, ly, sag, ly + yari), true);
    ListeCiz(c, tema, d, hitler, R(orta + 6.0f, ly + yari + 12.0f, sag, alt), false);
}

bool EkranHesapTikla(GuiDurum& d, int hitId, bool sagTik) {
    if (sagTik) return false;
    if (d.oturumNo == 0u) {
        if (hitId == HIT_INPUT_YARDIM_OGR) { d.odakliGirdiId = hitId; return true; }
        if (hitId == HIT_HESAP_GIRIS) {
            if (!OturumAc(d, YazilanNo(d))) d.hesapMesaji = YazilanNo(d) == 0u ? "Öğrenci numaranı yaz." : "Bu numara kayıtlı değil.";
            return true;
        }
        if (hitId == HIT_HESAP_KAYDOL && YazilanNo(d) != 0u && !Kayitli(d, YazilanNo(d))) { KaydolBaslat(d, d.yardimOgrStr, EKRAN_HESAP); return true; }
        return false;
    }
    if (hitId == HIT_HESAP_CIKIS) { OturumKapat(d); d.odakliGirdiId = HIT_INPUT_YARDIM_OGR; return true; }
    if (hitId == HIT_HESAP_ISLER) { d.formHataMesaji.clear(); d.aktifEkran = EKRAN_HESAP; return true; }
    if (hitId == HIT_HESAP_PROFIL) { d.formOgrNo = std::to_string(d.oturumNo); d.formHataMesaji.clear(); FormProfilYukle(d); d.aktifEkran = EKRAN_FORM; return true; }
    const AktifTalepKart* t = Teklif(d);
    if (t != nullptr && hitId == HIT_HESAP_ROTA) { RotaAc(d, *t); return true; }
    if (t != nullptr && (hitId == HIT_HESAP_KABUL || hitId == HIT_HESAP_RED)) {
        const bool kabul = hitId == HIT_HESAP_KABUL;
        const std::uint32_t no = t->kaynakId;                  // t, liste yenilenince gecersizlesir
        if (TeklifiCevapla(d, no, kabul)) d.hesapMesaji = kabul ? "Kabul ettin. Talep #" + std::to_string(no) + " artık üstlendiğin yardımlarda." : "Reddettin. Teklif, varsa sıradaki uygun kişiye geçti.";
        else d.hesapMesaji = d.oneriDurumMesaji;
        return true;
    }
    if (hitId >= HIT_HESAP_USTLEN && hitId < HIT_HESAP_USTLEN + d.uygunIsSayisi) { TalebiUstlen(d, d.uygunIsler[hitId - HIT_HESAP_USTLEN].talepNo); return true; }
    const auto satir = [&](int taban, bool gorev, bool eslesmis) -> const AktifTalepKart* {
        const int i = hitId - taban;
        const auto l = Liste(d, gorev);
        if (i < 0 || i >= SATIR || i >= static_cast<int>(l.size())) return nullptr;
        const AktifTalepKart* k = l[static_cast<std::size_t>(i)];
        return !eslesmis || k->durum == kampus::yz::TalepDurumu::ESLESTI ? k : nullptr;
    };
    if (const auto* k = satir(HIT_HESAP_GOREV, true, true)) { RotaAc(d, *k); return true; }
    if (const auto* k = satir(HIT_HESAP_BITTI, true, true)) { if (k->bildirildi) return false; BittiBildir(d, k->kaynakId, k->ogrNo); return true; }
    if (const auto* k = satir(HIT_HESAP_BIRAK, true, true)) { SonucYaz(d, k->kaynakId, false); return true; }
    if (const auto* k = satir(HIT_HESAP_TAMAM, false, true)) { SonucYaz(d, k->kaynakId, true); return true; }      // sonucu yardim isteyen isaretler
    if (const auto* k = satir(HIT_HESAP_YARIDA, false, true)) { SonucYaz(d, k->kaynakId, false); return true; }
    return false;
}
} // namespace gui
