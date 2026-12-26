#ifndef GUI_DOSYA_YUKLE_H
#define GUI_DOSYA_YUKLE_H
#include <windows.h>
#include <string>
#include <vector>
#include "gui_durum.h"

namespace gui {

struct YuklemeSonucu {
    bool basarili = false;
    std::string ozet;        // durum cubugu
    std::string ayrinti;     // sonuc penceresi: dosya basina sayilar ve ilk hatalar
};

// .bin dosyasi bellekteki verinin yerine gecer; .csv dosyalari ogrenci veya talep ekler.
// temizle: CSV'den once mevcut ogrenci ve talepler silinir. Hicbir kayit eklenemezse onceki veri geri konur.
YuklemeSonucu DosyadanYukle(GuiDurum& d, const std::vector<std::wstring>& yollar, bool temizle);

// ornek_veri klasorundeki ogrenciler.csv ve talepler.csv'yi mevcut verinin uzerine ekler.
// Klasor sirayla verilen yerlerde ve onlarin uc ust klasorunde aranir; bulunamazsa false doner ve veri degismez.
bool AcilisVerisiYukle(GuiDurum& d, const std::vector<std::wstring>& yerler);
bool AcilisVerisiYukle(GuiDurum& d);     // calisma klasoru ve programin klasoru

// Dosya secme penceresini acar, gerekirse sorar, yukler ve sonucu gosterir.
void DosyadanYukleSor(HWND pencere, GuiDurum& d);

} // namespace gui
#endif
