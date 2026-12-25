#ifndef KAMPUS_YENIDEN_EGITIM_H
#define KAMPUS_YENIDEN_EGITIM_H
#include <vector>
#include "uyum_agi.h"
namespace kampus::yz {
// simPayi: yansiz sanal kampuslerde ilk oneri basarisinda izin verilen dusus. anlamlilik: gercek sonuclarda gereken z degeri.
struct YenidenEgitimAyari { int agirlik = 2; int gecis = 5; float ogrenme = 0.0005f; double simPayi = 0.0; double anlamlilik = 1.96; std::uint32_t tohumEki = 0u; };
// Mevcut modelden baslar; simulator verisini gercek sonuclarla karistirir. Sonuclarin 3/5'i egitime,
// 1/5'i agirlik secimine, 1/5'i kabul kararina ayrilir. Geri bildirim yalnizca onerilen kisilerden geldigi icin yanlidir;
// bu nedenle kabul icin iki kosul aranir: (1) ayrilmis gercek sonuclarda anlamli iyilesme, (2) yansiz sanal
// kampuslerde ilk onerinin basarisinin dusmemesi. eskiHata/yeniHata ayrilmis gercek sonuclardadir.
bool YenidenEgit(const UyumModeli& mevcut, const std::vector<Ornek>& sonuclar, UyumModeli& aday,
                 double& eskiHata, double& yeniHata, const YenidenEgitimAyari& ayar = {});
} // namespace kampus::yz
#endif
