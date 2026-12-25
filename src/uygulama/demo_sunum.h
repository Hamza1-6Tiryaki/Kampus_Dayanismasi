#ifndef KAMPUS_UYGULAMA_DEMO_SUNUM_H
#define KAMPUS_UYGULAMA_DEMO_SUNUM_H

#include <ostream>

#include "kontrol_birimi.h"
#include "../log/sistem_gunlugu.h"

namespace kampus::uygulama {

// 12 ogrenci profili, Sekil 3.4 (9 binali kampus grafi) ve 6 talep yukler.
void HazirDemoVerisiYukle(KontrolBirimi& kontrol, std::ostream& os);

// 5 adimli canli sunum senaryosunu tek tikla calistirir.
void BesAdimliCanliSunum(KontrolBirimi& kontrol, std::ostream& os);

// Menu 10 etkilesimli alt menusu
void MenuDemoVeSunum(KontrolBirimi& kontrol, log::SistemGunlugu& gunluk);

// 16 maddelik oz-dogrulama (T-01..T-16) ve 100.000 tekrarli C++ vs __asm benchmark.
bool OzDogrulamaVeBenchmark(std::ostream& os);

// Menu 11 giris noktasi
void MenuOzDogrulamaVeBenchmark(log::SistemGunlugu& gunluk);

} // namespace kampus::uygulama

#endif // KAMPUS_UYGULAMA_DEMO_SUNUM_H
