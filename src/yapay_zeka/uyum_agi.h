#ifndef KAMPUS_UYUM_AGI_H
#define KAMPUS_UYUM_AGI_H
// 16-8-1 Uyum Agi: egitim (kayan nokta, x86) ve cikarim (tam sayi, KDA-S).
#include <cstdint>
#include <vector>
#include "yz_turler.h"
#include "../kda_s/sistolik.h"

namespace kampus::yz {

// Tekrarlanabilir rastgele sayi ureteci (PCG32).
class Rng {
public:
    explicit Rng(std::uint64_t tohum, std::uint64_t akis = 1u);
    std::uint32_t u32();
    double birim();                               // [0, 1)
    int tam(int ust);                             // [0, ust)
    double normal();                              // ortalama 0, sapma 1
    int poisson(double ortalama);
private:
    std::uint64_t s_ = 0u, a_ = 1u;
};

struct Ornek {
    std::int8_t oz[OZNITELIK_SAYISI] = {};
    std::uint8_t etiket = 0u;                     // 1: tamamlandi
    std::uint8_t bolme = 0xFFu;                   // 0-2 egitim, 3 dogrulama, 4 kabul; 0xFF: sirasina gore
};

struct EgitimAyari {
    int gecis = 40;
    int grup = 64;
    float ogrenme = 0.05f;
    float momentum = 0.9f;
    float kucultme = 1e-4f;
};

void AgBaslat(UyumModeli& m, std::uint32_t tohum);
float AgIleri(const UyumModeli& m, const std::int8_t* oz);                 // z (sigmoid oncesi)
double AgKayip(const UyumModeli& m, const std::vector<Ornek>& v);          // ikili capraz entropi
// En dusuk dogrulama hatali agirliklari m'de birakir ve bu hatayi doner. Baslangic agirliklari m'dir.
double AgEgit(UyumModeli& m, const std::vector<Ornek>& egitim, const std::vector<Ornek>& dogrulama,
              const EgitimAyari& ayar, std::uint32_t tohum);
// Sayisal turev ile geri yayilimi karsilastirir; en buyuk bagil farki doner.
double GradyanDenetimi(std::uint32_t tohum);
// Tam sayi agirliklari ve olcekleri hesaplar. Gizli katman olcegi 'olcek' orneklerinden bulunur.
bool Int8Donustur(UyumModeli& m, const std::vector<Ornek>& olcek);

// Aday model ayrilmis veride mevcuttan DAHA IYIYSE ve tam sayi donusumu gecerliyse true.
bool ModelKabul(const UyumModeli& mevcut, const UyumModeli& aday, const std::vector<Ornek>& ayrilmis, double& eski, double& yeni);

// n adayi KDA-S'de puanlar. oz: n x 16. z: siralama degeri (int32), puan: 0..255. n 1..255.
bool AgPuanla(const UyumModeli& m, const std::int8_t* oz, int n, std::int32_t* z, std::uint8_t* puan,
              kda_s::SistolikDizi& dizi, kda_s::Olcum* olcum = nullptr);
// Ayni hesap x86 Assembly noron yordamiyla (dogrulama).
void AgPuanla_ASM(const UyumModeli& m, const std::int8_t* oz, int n, std::int32_t* z, std::uint8_t* puan);

const UyumModeli& BaslangicModeli();             // programla gelen egitilmis agirliklar

} // namespace kampus::yz
#endif
