#ifndef KAMPUS_GUI_EKRAN_MODEL_H
#define KAMPUS_GUI_EKRAN_MODEL_H

#include "gui_durum.h"

namespace gui {

// Sunum Ekran 9 (EKRAN_MODEL): Uyum Agi Model Surumu, Yeniden Egitim ve Geri Alma
void EkranModelCiz(D2dCizici& c,
                   const TemaPaleti& tema,
                   const GuiDurum& d,
                   D2D1_RECT_F alan,
                   HitListesi& hitler);

bool EkranModelTikla(GuiDurum& d, int hitId, bool sagTik);

} // namespace gui

#endif // KAMPUS_GUI_EKRAN_MODEL_H
