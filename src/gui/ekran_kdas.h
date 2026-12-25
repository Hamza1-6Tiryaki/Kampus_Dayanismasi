#ifndef KAMPUS_GUI_EKRAN_KDAS_H
#define KAMPUS_GUI_EKRAN_KDAS_H

#include "gui_durum.h"

namespace gui {

// Sunum Ekran 8 (EKRAN_KDAS): KDA-S 8x8 Agirlik-Sabit Sistolik Dizi Gorsellestirici
void KdasBasaDon(GuiDurum& d);

void EkranKdasCiz(D2dCizici& c,
                  const TemaPaleti& tema,
                  const GuiDurum& d,
                  D2D1_RECT_F alan,
                  HitListesi& hitler);

bool EkranKdasTikla(GuiDurum& d, int hitId, bool sagTik);

} // namespace gui

#endif // KAMPUS_GUI_EKRAN_KDAS_H
