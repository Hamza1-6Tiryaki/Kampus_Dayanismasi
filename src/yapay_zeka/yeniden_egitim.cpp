#include "yeniden_egitim.h"
#include "../simulator/davranis.h"
namespace kampus::yz {
namespace {
std::vector<Ornek> Sim(std::uint32_t tohum, std::size_t n) {
    std::vector<Ornek> v;
    while (v.size() < n) {
        simulator::SimAyar a;
        a.tohum = tohum++; a.rastgeleSira = true; a.secim = simulator::Secim::RASTGELE; a.ornekler = &v;
        simulator::Calistir(a);
    }
    v.resize(n);
    return v;
}
} // namespace
bool YenidenEgit(const UyumModeli& mevcut, const std::vector<Ornek>& sonuclar, UyumModeli& aday,
                 double& eskiHata, double& yeniHata, const YenidenEgitimAyari& ayar) {
    const std::uint32_t t = 40000u + 100u * mevcut.surum;
    std::vector<Ornek> egitim = Sim(t, 4000u), dogrulama = Sim(t + 20u, 1000u), ayrilmis = Sim(t + 40u, 1000u);
    for (std::size_t i = 0u; i < sonuclar.size(); ++i) {
        std::vector<Ornek>& h = i % 5u == 4u ? ayrilmis : i % 5u == 3u ? dogrulama : egitim;
        h.insert(h.end(), static_cast<std::size_t>(ayar.agirlik), sonuclar[i]);
    }
    aday = mevcut;
    aday.tohum = t;
    EgitimAyari e;
    e.gecis = ayar.gecis;
    e.ogrenme = ayar.ogrenme;
    AgEgit(aday, egitim, dogrulama, e, t);
    const bool donustu = Int8Donustur(aday, dogrulama);
    return ModelKabul(mevcut, aday, ayrilmis, eskiHata, yeniHata) && donustu;
}
} // namespace kampus::yz
