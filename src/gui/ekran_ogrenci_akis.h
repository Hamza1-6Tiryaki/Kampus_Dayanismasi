#ifndef KAMPUS_GUI_EKRAN_OGRENCI_AKIS_H
#define KAMPUS_GUI_EKRAN_OGRENCI_AKIS_H

#include "gui_durum.h"
namespace gui {
// Kategori filtresine ve aramaya uyan talepler, oncelik sirasiyla. Numarasi tam yazilan talep basa gelir.
std::vector<const AktifTalepKart*> TalepListesi(const GuiDurum& d);
} // namespace gui

#endif // KAMPUS_GUI_EKRAN_OGRENCI_AKIS_H
