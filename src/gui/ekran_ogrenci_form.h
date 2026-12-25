#ifndef KAMPUS_GUI_EKRAN_OGRENCI_FORM_H
#define KAMPUS_GUI_EKRAN_OGRENCI_FORM_H

#include "gui_durum.h"

namespace gui {

// Ogrenci Ekran 1 (aktifEkran == 1): Profilim & 10 Saniyede Yeni Talep Ac
void EkranOgrenciFormCiz(D2dCizici& c,
                         const TemaPaleti& tema,
                         const GuiDurum& d,
                         D2D1_RECT_F alan,
                         HitListesi& hitler);

bool EkranOgrenciFormTikla(GuiDurum& d, int hitId, bool sagTik);

} // namespace gui

#endif // KAMPUS_GUI_EKRAN_OGRENCI_FORM_H
