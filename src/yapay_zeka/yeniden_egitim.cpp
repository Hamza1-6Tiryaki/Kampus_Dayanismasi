#include "yeniden_egitim.h"
#include <cmath>
#include "../simulator/davranis.h"
namespace kampus::yz {
namespace {
// Davranislari farkli sanal kampusler; modelin secimleri dortte bir olasilikla rastgele secimle degistirilir.
std::vector<Ornek> Sim(const UyumModeli& m, std::uint32_t tohum, std::size_t n) {
    std::vector<Ornek> v;
    while (v.size() < n) {
        simulator::SimAyar a;
        a.tohum = tohum++; a.varsayim = simulator::CesitliVarsayim(a.tohum); a.haftalikSinir = HAFTALIK_GOREV_SINIRI;
        a.secim = simulator::Secim::UYUM_INT8; a.model = &m; a.kesif = 0.25; a.ornekler = &v;
        simulator::Calistir(a);
    }
    v.resize(n);
    return v;
}
// Alti sanal kampuste ilk onerinin gercek basari olasiligi; her model ayni aday kumelerini gorur.
double SimIlkOneri(const UyumModeli& m, std::uint32_t tohum) {
    simulator::IlkOneriOlcumu o;
    for (std::uint32_t i = 0u; i < 6u; ++i) {
        simulator::SimAyar a;
        a.tohum = tohum + i; a.gun = 60; a.varsayim = simulator::CesitliVarsayim(a.tohum); a.rastgeleSira = true; a.secim = simulator::Secim::RASTGELE; a.model = &m; a.ilk = &o;
        simulator::Calistir(a);
    }
    return o.toplam[static_cast<int>(simulator::Secim::UYUM_INT8)] / static_cast<double>(o.kume);
}
} // namespace
bool YenidenEgit(const UyumModeli& mevcut, const std::vector<Ornek>& sonuclar, UyumModeli& aday,
                 double& eskiHata, double& yeniHata, const YenidenEgitimAyari& ayar) {
    const std::uint32_t t = 40000u + 100u * (mevcut.surum + ayar.tohumEki);   // her denemede yeni sanal kampusler
    std::vector<Ornek> egitim = Sim(mevcut, t, 4000u), dogrulama = Sim(mevcut, t + 20u, 1000u);
    std::vector<Ornek> gercek;
    for (std::size_t i = 0u; i < sonuclar.size(); ++i) {
        const std::size_t b = sonuclar[i].bolme == 0xFFu ? i % 5u : sonuclar[i].bolme;   // bir sonuc hep ayni kumede kalir
        if (b == 4u) { gercek.push_back(sonuclar[i]); continue; }
        std::vector<Ornek>& h = b == 3u ? dogrulama : egitim;
        h.insert(h.end(), static_cast<std::size_t>(ayar.agirlik), sonuclar[i]);
    }
    aday = mevcut;
    aday.tohum = t;
    EgitimAyari e;
    e.gecis = ayar.gecis;
    e.ogrenme = ayar.ogrenme;
    AgEgit(aday, egitim, dogrulama, e, t);
    const bool donustu = Int8Donustur(aday, dogrulama);
    if (!ModelKabul(mevcut, aday, gercek, eskiHata, yeniHata) || !donustu) return false;
    double top = 0.0, kare = 0.0;                    // ornek basina hata farkinin z degeri
    for (const Ornek& o : gercek) {
        const std::vector<Ornek> tek(1u, o);
        const double d = AgKayip(mevcut, tek) - AgKayip(aday, tek);
        top += d;
        kare += d * d;
    }
    const double n = static_cast<double>(gercek.size()), ort = top / n, var = kare / n - ort * ort;
    if (n < 5.0 || !(var > 0.0) || ort / std::sqrt(var / n) < ayar.anlamlilik) return false;
    return SimIlkOneri(aday, t + 40u) >= SimIlkOneri(mevcut, t + 40u) - ayar.simPayi;
}
} // namespace kampus::yz
