#ifndef KAMPUS_GUI_EKRAN_GRAF_VERI_H
#define KAMPUS_GUI_EKRAN_GRAF_VERI_H

#include "gui_durum.h"

namespace gui {

// Ekran 3 (aktifEkran == 2): Kampus Haritasi (Sekil 3.4 9 Bina B0..B8, DotGrid, Glow)
// Ekran 4 (aktifEkran == 3): L1 On Bellek & Canli Veri Yapilari (Direct2D)
void EkranGrafVeriCiz(D2dCizici& c,
                      const TemaPaleti& tema,
                      const GuiDurum& d,
                      D2D1_RECT_F alan,
                      HitListesi& hitler);

bool EkranGrafVeriTikla(GuiDurum& d, int hitId, bool sagTik);

} // namespace gui

#endif // KAMPUS_GUI_EKRAN_GRAF_VERI_H
