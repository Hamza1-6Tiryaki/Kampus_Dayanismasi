// Gercek davranis simulatorden farkliysa geri bildirimle yeniden egitim ise yariyor mu? (Release ile calistirin)
#include <atomic>
#include <cmath>
#include <cstdio>
#include <functional>
#include <thread>
#include <vector>
#include "../src/simulator/davranis.h"
#include "../src/yapay_zeka/yeniden_egitim.h"
using namespace kampus; using simulator::Secim;
static void Paralel(int n, const std::function<void(int)>& f) { std::atomic<int> s{0}; std::vector<std::thread> t; for (int k = 0; k < 4; ++k) t.emplace_back([&] { for (int i; (i = s++) < n;) f(i); }); for (auto& x : t) x.join(); }
int main() {
    const std::pair<const char*, simulator::Varsayim> V[] = {{"temel (fark yok)", {}}, {"tolerans yari", {.5, 1, 0, 1}}, {"kisilik 2 kat", {1, 2, 0, 1}}, {"gorev etkisi 2 kat", {1, 1, .5, 1}}};
    const int N[] = {32, 128, 512, 2048}, W[] = {2, 8}; const int TEKRAR = 8, TEST = 8;
    std::printf("ilk onerinin gercek basari olasiligi; geri bildirim uyum aginin kendi secimlerinden toplanir\n");
    for (const auto& v : V) {
        const auto olc = [&](const yz::UyumModeli& m) { double t = 0; std::uint64_t k = 0; for (int i = 0; i < TEST; ++i) { simulator::IlkOneriOlcumu o; simulator::SimAyar a; a.tohum = 21000u + static_cast<std::uint32_t>(i); a.gun = 80; a.rastgeleSira = true; a.secim = Secim::RASTGELE; a.model = &m; a.varsayim = v.second; a.ilk = &o; simulator::Calistir(a); t += o.toplam[5]; k += o.kume; } return t / static_cast<double>(k); };
        const double taban = olc(yz::BaslangicModeli());
        std::printf("%-20s baslangic %.4f\n", v.first, taban);
        struct S { double puan = 0; bool kabul = false; }; std::vector<S> r(static_cast<std::size_t>(4 * 2 * TEKRAR));
        Paralel(4 * 2 * TEKRAR, [&](int i) {
            const int n = N[i / (2 * TEKRAR)], w = W[(i / TEKRAR) % 2], tk = i % TEKRAR;
            std::vector<yz::Ornek> o;
            for (std::uint32_t k = 0; o.size() < static_cast<std::size_t>(n); ++k) { simulator::SimAyar a; a.tohum = 20000u + 10u * static_cast<std::uint32_t>(tk) + k; a.secim = Secim::UYUM_INT8; a.haftalikSinir = 2; a.model = &yz::BaslangicModeli(); a.varsayim = v.second; a.ornekler = &o; simulator::Calistir(a); }
            o.resize(static_cast<std::size_t>(n));
            yz::UyumModeli aday; double e, y; yz::YenidenEgitimAyari ay; ay.agirlik = w;
            S& s = r[static_cast<std::size_t>(i)]; s.kabul = yz::YenidenEgit(yz::BaslangicModeli(), o, aday, e, y, ay); s.puan = s.kabul ? olc(aday) : taban;
        });
        for (int a = 0; a < 4; ++a) for (int b = 0; b < 2; ++b) { double o = 0, d = 0; int k = 0; for (int t = 0; t < TEKRAR; ++t) { const S& s = r[static_cast<std::size_t>((a * 2 + b) * TEKRAR + t)]; o += s.puan / TEKRAR; k += s.kabul; } for (int t = 0; t < TEKRAR; ++t) { const double x = r[static_cast<std::size_t>((a * 2 + b) * TEKRAR + t)].puan - o; d += x * x / (TEKRAR - 1); } std::printf("   %4d sonuc, agirlik %d: %.4f (%+.4f +-%.4f)  kabul %d/%d\n", N[a], W[b], o, o - taban, 1.96 * std::sqrt(d / TEKRAR), k, TEKRAR); }
    }
}
