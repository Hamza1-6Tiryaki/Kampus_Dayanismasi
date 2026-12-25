#ifndef KAMPUS_YENIDEN_EGITIM_H
#define KAMPUS_YENIDEN_EGITIM_H
#include <vector>
#include "uyum_agi.h"
namespace kampus::yz {
struct YenidenEgitimAyari { int agirlik = 8; int gecis = 5; float ogrenme = 0.005f; };
// Mevcut modelden baslar; simulator verisini gercek sonuclarla karistirir. Sonuclarin 3/5'i egitime,
// 1/5'i agirlik secimine, 1/5'i kabul kararina ayrilir. Kabul edilirse true doner ve aday kullanilabilir.
bool YenidenEgit(const UyumModeli& mevcut, const std::vector<Ornek>& sonuclar, UyumModeli& aday,
                 double& eskiHata, double& yeniHata, const YenidenEgitimAyari& ayar = {});
} // namespace kampus::yz
#endif
