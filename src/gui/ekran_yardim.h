#ifndef GUI_EKRAN_YARDIM_H
#define GUI_EKRAN_YARDIM_H
#include "gui_durum.h"
namespace gui {
// Ogrenci Ekran 0: cumleyle yardim isteme (Anlam Agi) ve yapay zekanin eslestirmesini baslatma
void EkranYardimCiz(D2dCizici& c, const TemaPaleti& tema, const GuiDurum& d, D2D1_RECT_F alan, HitListesi& hitler);
bool EkranYardimTikla(GuiDurum& d, int hitId, bool sagTik);
} // namespace gui
#endif
