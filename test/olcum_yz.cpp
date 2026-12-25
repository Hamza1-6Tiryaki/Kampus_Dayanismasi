// Egitim ve YZ-2 / YZ-6 / YZ-10 olcumleri. Release derlemesiyle calistirin.
// olcum_yz [model-yaz <dosya>]
#include <atomic>
#include <cmath>
#include <cstdio>
#include <functional>
#include <set>
#include <string>
#include <thread>
#include <vector>
#include "../src/simulator/davranis.h"
using namespace kampus;
using simulator::Secim;
static void Paralel(int n, const std::function<void(int)>& f) {
    std::atomic<int> s{0};
    std::vector<std::thread> t;
    for (int k = 0; k < 4; ++k) t.emplace_back([&] { for (int i; (i = s++) < n;) f(i); });
    for (auto& x : t) x.join();
}
static std::vector<yz::Ornek> Veri(std::uint32_t bas, int n) {
    std::vector<std::vector<yz::Ornek>> p(static_cast<std::size_t>(n));
    Paralel(n, [&](int i) {
        simulator::SimAyar a; a.tohum = bas + static_cast<std::uint32_t>(i); a.rastgeleSira = true; a.secim = Secim::RASTGELE;
        a.ornekler = &p[static_cast<std::size_t>(i)]; simulator::Calistir(a);
    });
    std::vector<yz::Ornek> v;
    for (auto& x : p) v.insert(v.end(), x.begin(), x.end());
    return v;
}
static void Fark(const char* ad, const std::vector<double>& d) {
    double o = 0, v = 0; const double n = static_cast<double>(d.size());
    for (double x : d) o += x / n;
    for (double x : d) v += (x - o) * (x - o) / (n - 1);
    std::printf("  fark %-34s %+.4f  %%95 GA +-%.4f\n", ad, o, 1.96 * std::sqrt(v / n));
}
static void ModelYaz(const yz::UyumModeli& m, const char* yol) {
    std::FILE* f = nullptr;
    if (fopen_s(&f, yol, "wb") != 0 || f == nullptr) { std::printf("yazilamadi\n"); return; }
    std::fprintf(f, "// olcum_yz model-yaz tarafindan uretildi; elle degistirmeyin. Veri sentetiktir.\n#include \"uyum_agi.h\"\nnamespace kampus::yz {\nnamespace {\nUyumModeli Kur() {\n    UyumModeli m;\n    m.surum = 1u; m.tohum = %uu;\n    static const float W1[16][8] = {\n", m.tohum);
    for (auto& r : m.W1) { std::fprintf(f, "        {"); for (int j = 0; j < 8; ++j) std::fprintf(f, "%.9ef%s", r[j], j < 7 ? ", " : "},\n"); }
    std::fprintf(f, "    };\n    static const int w1[16][8] = {\n");
    for (auto& r : m.w1) { std::fprintf(f, "        {"); for (int j = 0; j < 8; ++j) std::fprintf(f, "%d%s", r[j], j < 7 ? ", " : "},\n"); }
    std::fprintf(f, "    };\n    for (int i = 0; i < 16; ++i) for (int j = 0; j < 8; ++j) { m.W1[i][j] = W1[i][j]; m.w1[i][j] = static_cast<std::int8_t>(w1[i][j]); }\n");
    for (int j = 0; j < 8; ++j) std::fprintf(f, "    m.b1[%d] = %.9ef; m.W2[%d] = %.9ef; m.w2[%d] = %d; m.q1[%d] = %d;\n", j, m.b1[j], j, m.W2[j], j, m.w2[j], j, m.q1[j]);
    std::fprintf(f, "    m.b2 = %.9ef; m.q2 = %d;\n    m.carpan[0] = %d; m.kaydirma[0] = %d; m.carpan[1] = %d; m.kaydirma[1] = %d;\n    return m;\n}\n}\nconst UyumModeli& BaslangicModeli() { static const UyumModeli m = Kur(); return m; }\n} // namespace kampus::yz\n", m.b2, m.q2, m.carpan[0], m.kaydirma[0], m.carpan[1], m.kaydirma[1]);
    std::fclose(f);
    std::printf("model yazildi: %s\n", yol);
}
int main(int argc, char** argv) {
    // YZ-3: tohum araliklari kesismez
    const std::uint32_t E0 = 100, V0 = 200, T2 = 15000, T6 = 17000, TD = 19000; const int EN = 30, VN = 8, TN = 30;
    std::set<std::uint32_t> hepsi; std::size_t say = 0;
    for (auto p : {std::pair<std::uint32_t, int>{E0, EN}, {V0, VN}, {T2, TN}, {T6, TN}, {TD, 12}}) for (int i = 0; i < p.second; ++i) { hepsi.insert(p.first + static_cast<std::uint32_t>(i)); ++say; }
    std::printf("YZ-3 tohum kesisimi: %s\n", hepsi.size() == say ? "yok" : "VAR");
    const auto eg = Veri(E0, EN), dg = Veri(V0, VN);
    double poz = 0; for (auto& o : eg) poz += o.etiket;
    std::printf("egitim ornegi %zu (basari %.3f), dogrulama %zu, gradyan denetimi en buyuk bagil fark %.2e\n", eg.size(), poz / static_cast<double>(eg.size()), dg.size(), yz::GradyanDenetimi(7u));
    yz::UyumModeli m[5]; double hata[5];
    Paralel(5, [&](int i) { yz::AgBaslat(m[i], static_cast<std::uint32_t>(i + 1)); hata[i] = yz::AgEgit(m[i], eg, dg, yz::EgitimAyari{}, static_cast<std::uint32_t>(i + 1)); if (!yz::Int8Donustur(m[i], dg)) std::printf("int8 HATASI\n"); m[i].surum = 1u; });
    int en = 0; for (int i = 0; i < 5; ++i) { std::printf("  model tohum %d dogrulama hatasi %.5f\n", i + 1, hata[i]); if (hata[i] < hata[en]) en = i; }
    std::printf("secilen model: tohum %d (yalnizca dogrulama hatasina gore)\n", en + 1);
    if (argc > 2 && std::string(argv[1]) == "model-yaz") { ModelYaz(m[en], argv[2]); return 0; }

    const auto ilk = [&](std::uint32_t bas, int n, const yz::UyumModeli& mo, const simulator::Varsayim& v) {
        std::vector<simulator::IlkOneriOlcumu> p(static_cast<std::size_t>(n));
        Paralel(n, [&](int i) { simulator::SimAyar a; a.tohum = bas + static_cast<std::uint32_t>(i); a.rastgeleSira = true; a.secim = Secim::RASTGELE; a.model = &mo; a.varsayim = v; a.ilk = &p[static_cast<std::size_t>(i)]; simulator::Calistir(a); });
        simulator::IlkOneriOlcumu t; for (auto& x : p) { t.kume += x.kume; t.esitlik += x.esitlik; for (int s = 0; s < 7; ++s) t.toplam[s] += x.toplam[s]; }
        for (double& x : t.toplam) x /= static_cast<double>(t.kume);
        return t;
    };
    std::printf("== YZ-2: ilk onerinin gercek basari olasiligi (30 yeni kampus)\n");
    double enaz[7], encok[7]; simulator::IlkOneriOlcumu sec;
    for (int i = 0; i < 5; ++i) { const auto t = ilk(T2, TN, m[i], {}); for (int s = 0; s < 7; ++s) { enaz[s] = i ? (std::min)(enaz[s], t.toplam[s]) : t.toplam[s]; encok[s] = i ? (std::max)(encok[s], t.toplam[s]) : t.toplam[s]; } if (i == en) sec = t; }
    for (int s = 0; s < 7; ++s) std::printf("  %-12s %.4f   (5 model: %.4f-%.4f)\n", simulator::SecimAdi(static_cast<Secim>(s)), sec.toplam[s], enaz[s], encok[s]);
    std::printf("  aday kumesi %llu, ilk iki adayin int8 puani ayni: %%%.2f\n", static_cast<unsigned long long>(sec.kume), 100.0 * static_cast<double>(sec.esitlik) / static_cast<double>(sec.kume));
    { yz::UyumModeli g = yz::BaslangicModeli(); const auto e = ilk(T2, TN, g, {}); std::printf("  programdaki gomulu model ayni kampuslerde: int8 %.4f, esitlik %%%.2f\n", e.toplam[5], 100.0 * static_cast<double>(e.esitlik) / static_cast<double>(e.kume)); }
    { simulator::Varsayim v; v.saatAlt = v.saatUst = 0.15; const auto e = ilk(T2, TN, m[en], v); std::printf("  eski saat varsayiminda (%%15 sabit): en_yakin %.4f gecmis %.4f int8 %.4f, esitlik %%%.2f\n", e.toplam[2], e.toplam[3], e.toplam[5], 100.0 * static_cast<double>(e.esitlik) / static_cast<double>(e.kume)); }

    std::printf("== YZ-6 / YZ-10: sistemin tamami (30 yeni kampus, sira: Assembly oncelik)\n");
    struct K { const char* ad; Secim s; int sinir; }; const K k[] = {{"en_yakin", Secim::EN_YAKIN, 99}, {"en_yakin, haftada 2", Secim::EN_YAKIN, 2}, {"uyum, sinirsiz", Secim::UYUM_INT8, 99}, {"uyum, haftada 2", Secim::UYUM_INT8, 2}, {"uyum, haftada 1", Secim::UYUM_INT8, 1}};
    std::vector<simulator::SimSonuc> r(5u * static_cast<std::size_t>(TN));
    Paralel(5 * TN, [&](int i) { simulator::SimAyar a; a.tohum = T6 + static_cast<std::uint32_t>(i % TN); a.secim = k[i / TN].s; a.haftalikSinir = k[i / TN].sinir; a.model = &m[en]; r[static_cast<std::size_t>(i)] = simulator::Calistir(a); });
    std::vector<double> o[5], f[5];
    for (int c = 0; c < 5; ++c) { double y = 0; int t = 0, kr = 0, rt = 0, rk = 0; for (int i = 0; i < TN; ++i) { const auto& x = r[static_cast<std::size_t>(c * TN + i)]; t += x.talep; kr += x.karsilanan; rt += x.refakat; rk += x.refakatKarsilanan; y += x.yukPayi / TN; o[c].push_back(static_cast<double>(x.karsilanan) / x.talep); f[c].push_back(static_cast<double>(x.refakatKarsilanan) / x.refakat); }
        std::printf("  %-22s karsilanan %.4f (%d/%d)  refakat %.4f (%d/%d)  yuk payi %.3f\n", k[c].ad, static_cast<double>(kr) / t, kr, t, static_cast<double>(rk) / rt, rk, rt, y); }
    const auto fark = [&](std::vector<double>* v, int a, int b) { std::vector<double> d; for (int i = 0; i < TN; ++i) d.push_back(v[a][static_cast<std::size_t>(i)] - v[b][static_cast<std::size_t>(i)]); return d; };
    Fark("uyum(2) - en_yakin", fark(o, 3, 0)); Fark("uyum(2) - en_yakin(2)", fark(o, 3, 1)); Fark("uyum(2) - uyum(sinirsiz)", fark(o, 3, 2)); Fark("refakat: uyum(2) - en_yakin", fark(f, 3, 0));

    std::printf("== Varsayim duyarliligi (12 yeni kampus)\n");
    const std::pair<const char*, simulator::Varsayim> V[] = {{"temel", {}}, {"tolerans 3 kat", {3, 1, 0, 1}}, {"tolerans yari", {.5, 1, 0, 1}}, {"kisilik yari", {1, .5, 0, 1}}, {"kisilik 2 kat", {1, 2, 0, 1}}, {"gorev etkisi 2 kat", {1, 1, .5, 1}}, {"daha rastgele", {1, 1, 0, .5}}, {"bos saat az", {1, 1, 0, 1, .05, .20}}, {"bos saat cok", {1, 1, 0, 1, .4, .8}}};
    for (auto& v : V) { const auto t = ilk(TD, 12, m[en], v.second); std::printf("  %-20s en_yakin %.3f gecmis %.3f uyum_int8 %.3f ust %.3f\n", v.first, t.toplam[2], t.toplam[3], t.toplam[5], t.toplam[6]); }
    return 0;
}
