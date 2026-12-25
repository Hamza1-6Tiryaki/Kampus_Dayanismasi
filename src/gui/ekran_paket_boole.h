#ifndef KAMPUS_GUI_EKRAN_PAKET_BOOLE_H
#define KAMPUS_GUI_EKRAN_PAKET_BOOLE_H

#include "gui_durum.h"

namespace gui {

// Ekran 2 (aktifEkran == 1): 32-Bit EAX Bit Cetveli & 4x4 Karnaugh Haritasi (Direct2D)
void EkranPaketBooleCiz(D2dCizici& c,
                        const TemaPaleti& tema,
                        const GuiDurum& d,
                        D2D1_RECT_F alan,
                        HitListesi& hitler);

bool EkranPaketBooleTikla(GuiDurum& d, int hitId, bool sagTik);

} // namespace gui

#endif // KAMPUS_GUI_EKRAN_PAKET_BOOLE_H
