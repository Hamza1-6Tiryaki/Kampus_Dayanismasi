#ifndef KAMPUS_GUI_EKRAN_OGRENCI_FORM_H
#define KAMPUS_GUI_EKRAN_OGRENCI_FORM_H

#include "gui_durum.h"

namespace gui {
// Hesabim ekraninin Profilim sekmesi; Kaydol akisinda yeni ogrencinin profilini acar.
// Talep burada acilmaz: talepler Yardim Iste ekraninda cumleyle girilir.
void EkranOgrenciFormCiz(D2dCizici& c, const TemaPaleti& tema, const GuiDurum& d, D2D1_RECT_F alan, HitListesi& hitler);
bool EkranOgrenciFormTikla(GuiDurum& d, int hitId, bool sagTik);
} // namespace gui

#endif // KAMPUS_GUI_EKRAN_OGRENCI_FORM_H
