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
    HIT_HESAP_TALEP  = HIT_HESAP_BASE + 20,   // +0..: kendi talepleri
    HIT_HESAP_GOREV  = HIT_HESAP_BASE + 40    // +0..: ustlendigi yardimlar
};
constexpr int SATIR = 6;                       // bir listede gorunen en cok kayit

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
void ListeCiz(D2dCizici& c, const TemaPaleti& tema, const GuiDurum& d, HitListesi& hitler, D2D1_RECT_F k, bool gorev) {
    const auto l = Liste(d, gorev);
    c.Kutu(k, 12.0f, tema.yuzey1, tema.kenarlik, 1.0f);
    c.Yazi((gorev ? L"Üstlendiğin yardımlar (" : L"Taleplerin (") + std::to_wstring(l.size()) + L")", R(k.left + 16.0f, k.top + 10.0f, k.right - 16.0f, k.top + 34.0f), c.altBaslik15, tema.yaziAna);
    if (l.empty()) c.Yazi(gorev ? L"Kabul ettiğin yardımlar burada görünür." : L"Açık talebin yok. Yardım İste ekranından cümleyle açabilirsin.", R(k.left + 16.0f, k.top + 42.0f, k.right - 16.0f, k.top + 82.0f), c.govde13, tema.yaziSoluk, DWRITE_TEXT_ALIGNMENT_LEADING, DWRITE_PARAGRAPH_ALIGNMENT_NEAR, true);
    for (int i = 0; i < (std::min)(SATIR, static_cast<int>(l.size())); ++i) {
        const AktifTalepKart& t = *l[static_cast<std::size_t>(i)];
        const float y = k.top + 42.0f + static_cast<float>(i) * 50.0f;
        const D2D1_RECT_F r = R(k.left + 12.0f, y, k.right - 12.0f, y + 44.0f);
        c.Kutu(r, 8.0f, tema.yuzey2, tema.kenarlik, 0.8f);
        c.Yazi(L"#" + std::to_wstring(t.kaynakId) + L"  " + KategoriAdi(t.kat) + L" • " + BinaAdi(t.bina), R(r.left + 12.0f, r.top + 4.0f, r.right - 92.0f, r.top + 23.0f), c.govde12Kalin, tema.yaziAna);
        std::wstring s = L"Eşleştirilmeyi bekliyor";
        D2D1_COLOR_F renk = tema.yaziIkincil;
        if (gorev) { s = L"Yardım isteyen: #" + std::to_wstring(t.ogrNo); renk = tema.yesil; }
        else if (t.durum == kampus::yz::TalepDurumu::ESLESTI) { s = L"#" + std::to_wstring(t.destekciNo) + L" kabul etti"; renk = tema.yesil; }
        else if (t.teklifNo != 0u) { s = L"#" + std::to_wstring(t.teklifNo) + L" numaranın cevabı bekleniyor"; renk = tema.amber; }
        c.Yazi(s, R(r.left + 12.0f, r.top + 22.0f, r.right - 92.0f, r.bottom - 3.0f), c.mono11, renk);
        const int id = (gorev ? HIT_HESAP_GOREV : HIT_HESAP_TALEP) + i;
        c.TintButon(R(r.right - 84.0f, r.top + 7.0f, r.right - 8.0f, r.bottom - 7.0f), gorev ? L"Rota" : L"Gör", gorev ? tema.turkuaz : tema.mavi, false, hitler.HoverMi(id), hitler, id);
    }
    if (static_cast<int>(l.size()) > SATIR) c.Yazi(L"… ve " + std::to_wstring(l.size() - SATIR) + L" kayıt daha (Aktif Talepler)", R(k.left + 16.0f, k.top + 42.0f + 50.0f * SATIR, k.right - 16.0f, k.top + 62.0f + 50.0f * SATIR), c.mono11, tema.yaziSoluk);
}
} // namespace

bool OturumAc(GuiDurum& d, std::uint32_t ogrNo) {
    if (!Kayitli(d, ogrNo)) return false;
    d.oturumNo = ogrNo;
    d.yardimOgrStr = d.formOgrNo = std::to_string(ogrNo);
    FormProfilYukle(d);
    d.hesapMesaji.clear();
    d.odakliGirdiId = -1;
    OlayEkle(d, "Öğrenci #" + d.yardimOgrStr + " giriş yaptı." + (Teklif(d) != nullptr ? " Cevap bekleyen bir teklifi var." : ""));
    return true;
}
void OturumKapat(GuiDurum& d) {
    if (d.oturumNo != 0u) OlayEkle(d, "Öğrenci #" + std::to_string(d.oturumNo) + " çıkış yaptı.");
    d.oturumNo = 0u;
    d.yardimOgrStr.clear();
    d.hesapMesaji.clear();
    d.odakliGirdiId = -1;
}
int GelenTeklifSayisi(const GuiDurum& d) { return Teklif(d) != nullptr ? 1 : 0; }

void KaydolBaslat(GuiDurum& d, const std::string& ogrNo, int donusEkrani) {
    d.formOgrNo = ogrNo;
    // Yeni kisi: formda kalan ornek yetkinlik ve saatler onun adina kaydedilmesin.
    d.formYetkinlik = 0u;
    d.formSaat[0] = d.formSaat[1] = d.formSaat[2] = 0u;
    d.formSinavGun = 0u;
    d.formLabYetki = d.formRefakat = false;
    d.formProfilKayitli = false;
    d.formHataMesaji.clear();
    d.odakliGirdiId = -1;
    d.kayitDonusu = donusEkrani;
    d.aktifEkran = EKRAN_FORM;
    GunlukEkle(d, "Binanı, dönemini ve boş saatlerini işaretle; ortak saatin olan kişiler bulunur. Yardım etmek istersen yetkinlik de seç.");
}

void EkranHesapCiz(D2dCizici& c, const TemaPaleti& tema, const GuiDurum& d, D2D1_RECT_F alan, HitListesi& hitler) {
    const float sol = alan.left + 18.0f, sag = alan.right - 18.0f, ust = alan.top + 14.0f;
    if (d.oturumNo == 0u) {
        c.Yazi(L"Hesabına gir", R(sol, ust, sag, ust + 30.0f), c.baslik20, tema.yaziAna);
        c.Yazi(L"Sana gelen teklifleri yalnızca kendi numaranla girince görür ve cevaplarsın.", R(sol, ust + 32.0f, sag, ust + 54.0f), c.govde13, tema.yaziIkincil);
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
    c.Yazi(L"Hesabım: Öğrenci #" + std::to_wstring(d.oturumNo), R(sol, ust, sag - 320.0f, ust + 30.0f), c.baslik20, tema.yaziAna);
    c.Yazi(BinaAdi(kampus::asm_cekirdek::Coz_ASM(paket).bina) + std::wstring(L"  •  ") + std::to_wstring(k.kabul) + L"/" + std::to_wstring(k.oneri) + L" teklif kabul  •  " + std::to_wstring(k.tamam) + L" yardım tamam",
           R(sol, ust + 32.0f, sag, ust + 54.0f), c.govde13, tema.yaziIkincil);
    c.TintButon(R(sag - 296.0f, ust, sag - 132.0f, ust + 32.0f), L"Profilimi Düzenle", tema.mavi, false, hitler.HoverMi(HIT_HESAP_PROFIL), hitler, HIT_HESAP_PROFIL);
    c.TintButon(R(sag - 122.0f, ust, sag, ust + 32.0f), L"Çıkış Yap", tema.kirmizi, false, hitler.HoverMi(HIT_HESAP_CIKIS), hitler, HIT_HESAP_CIKIS);

    // Gelen teklif: kural geregi bir kiside en cok bir tane bekler
    const AktifTalepKart* t = Teklif(d);
    const D2D1_RECT_F g = R(sol, ust + 66.0f, sag, ust + 206.0f);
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
    const float ly = g.bottom + 14.0f, orta = (sol + sag) * 0.5f, alt = (std::min)(alan.bottom - 8.0f, ly + 66.0f + 50.0f * SATIR);
    ListeCiz(c, tema, d, hitler, R(sol, ly, orta - 7.0f, alt), true);
    ListeCiz(c, tema, d, hitler, R(orta + 7.0f, ly, sag, alt), false);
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
    if (hitId == HIT_HESAP_PROFIL) { d.formOgrNo = std::to_string(d.oturumNo); FormProfilYukle(d); d.aktifEkran = EKRAN_FORM; return true; }
    const AktifTalepKart* t = Teklif(d);
    if (t != nullptr && hitId == HIT_HESAP_ROTA) { RotaAc(d, *t); return true; }
    if (t != nullptr && (hitId == HIT_HESAP_KABUL || hitId == HIT_HESAP_RED)) {
        const bool kabul = hitId == HIT_HESAP_KABUL;
        const std::uint32_t no = t->kaynakId;                  // t, liste yenilenince gecersizlesir
        if (TeklifiCevapla(d, no, kabul)) d.hesapMesaji = kabul ? "Kabul ettin. Talep #" + std::to_string(no) + " artık üstlendiğin yardımlarda." : "Reddettin. Teklif, varsa sıradaki uygun kişiye geçti.";
        else d.hesapMesaji = d.oneriDurumMesaji;
        return true;
    }
    for (const bool gorev : {false, true}) {
        const int i = hitId - (gorev ? HIT_HESAP_GOREV : HIT_HESAP_TALEP);
        const auto l = Liste(d, gorev);
        if (i < 0 || i >= SATIR || i >= static_cast<int>(l.size())) continue;
        if (gorev) RotaAc(d, *l[static_cast<std::size_t>(i)]);
        else OneriEkraniAc(d, l[static_cast<std::size_t>(i)]->kaynakId);
        return true;
    }
    return false;
}
} // namespace gui
