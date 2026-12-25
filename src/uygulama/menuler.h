#ifndef KAMPUS_UYGULAMA_MENULER_H
#define KAMPUS_UYGULAMA_MENULER_H

#include "kontrol_birimi.h"

namespace kampus::uygulama {

// Konsolu UTF-8 kipine alir (Windows).
void KonsoluHazirla();

// Tablo 3.13 uyumlu ana etkilesimli menu dongusu (Menu 1-8 + 0 Cikis; Menu 9-11 bildirim).
void AnaMenuDongusu(KontrolBirimi& kontrol, log::SistemGunlugu& gunluk);

} // namespace kampus::uygulama

#endif // KAMPUS_UYGULAMA_MENULER_H
