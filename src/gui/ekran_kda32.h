#ifndef KAMPUS_GUI_EKRAN_KDA32_H
#define KAMPUS_GUI_EKRAN_KDA32_H

#include "gui_durum.h"

namespace gui {

void EkranKda32Ciz(D2dCizici& c, const TemaPaleti& tema, const GuiDurum& d,
                   D2D1_RECT_F alan, HitListesi& hitler);
bool EkranKda32Tikla(GuiDurum& d, int hitId, bool sagTik);

} // namespace gui

#endif // KAMPUS_GUI_EKRAN_KDA32_H
