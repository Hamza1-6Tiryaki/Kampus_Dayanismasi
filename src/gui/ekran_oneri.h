#ifndef KAMPUS_GUI_EKRAN_ONERI_H
#define KAMPUS_GUI_EKRAN_ONERI_H

#include "gui_durum.h"

namespace gui {

// Ogrenci Ekran 4 (EKRAN_ONERI): Destekci Onerileri ve Eslesme Sonuclandirma
void OneriEkraniAc(GuiDurum& d, std::uint32_t talepNo);
void OneriEkraniGuncelle(GuiDurum& d);
void SonIslemiGeriAl(GuiDurum& d);
bool TeklifiCevapla(GuiDurum& d, std::uint32_t talepNo, bool kabul);

void EkranOneriCiz(D2dCizici& c,
                   const TemaPaleti& tema,
                   const GuiDurum& d,
                   D2D1_RECT_F alan,
                   HitListesi& hitler);

bool EkranOneriTikla(GuiDurum& d, int hitId, bool sagTik);

} // namespace gui

#endif // KAMPUS_GUI_EKRAN_ONERI_H
