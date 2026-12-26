#ifndef GUI_EKRAN_HESAP_H
#define GUI_EKRAN_HESAP_H
#include "gui_durum.h"
namespace gui {
// Hesabim: giris, yapay zekadan gelen teklif, kisiye uygun isler, ustlendikleri, kendi talepleri ve (ikinci sekmede) profili.
// Sifre yoktur; giris yalnizca kimin adina islem yapildigini belirler.
bool OturumAc(GuiDurum& d, std::uint32_t ogrNo);     // kayitli degilse false
void OturumKapat(GuiDurum& d);
int GelenTeklifSayisi(const GuiDurum& d);            // giren kisi icin 0 veya 1
std::wstring HesapUyarisi(const GuiDurum& d);        // "1 teklif", "2 onay" veya bos: giren kisiden cevap bekleyenler
void KaydolBaslat(GuiDurum& d, const std::string& ogrNo, int donusEkrani);
bool TalebiUstlen(GuiDurum& d, std::uint32_t talepNo);   // giris yoksa giris ekranina goturur
void HesapSekmeleriCiz(D2dCizici& c, const TemaPaleti& tema, const GuiDurum& d, float sag, float ust, HitListesi& hitler);
void EkranHesapCiz(D2dCizici& c, const TemaPaleti& tema, const GuiDurum& d, D2D1_RECT_F alan, HitListesi& hitler);
bool EkranHesapTikla(GuiDurum& d, int hitId, bool sagTik);
} // namespace gui
#endif
