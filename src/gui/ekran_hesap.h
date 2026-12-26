#ifndef GUI_EKRAN_HESAP_H
#define GUI_EKRAN_HESAP_H
#include "gui_durum.h"
namespace gui {
// Hesabim: numarayla giris, giren kisiye gelen teklif, ustlendigi yardimlar ve kendi talepleri.
// Sifre yoktur; giris yalnizca kimin adina islem yapildigini belirler.
bool OturumAc(GuiDurum& d, std::uint32_t ogrNo);     // kayitli degilse false
void OturumKapat(GuiDurum& d);
int GelenTeklifSayisi(const GuiDurum& d);            // giren kisi icin 0 veya 1
void KaydolBaslat(GuiDurum& d, const std::string& ogrNo, int donusEkrani);
void EkranHesapCiz(D2dCizici& c, const TemaPaleti& tema, const GuiDurum& d, D2D1_RECT_F alan, HitListesi& hitler);
bool EkranHesapTikla(GuiDurum& d, int hitId, bool sagTik);
} // namespace gui
#endif
