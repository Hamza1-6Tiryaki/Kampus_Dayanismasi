// Egitim ve YZ-2 / YZ-6 / YZ-10 olcumleri. Release derlemesiyle calistirin.
// olcum_yz [model-yaz <dosya>]
#include <atomic>
#include <cmath>
#include <cstdio>
#include <functional>
#include <set>
#include <string>
#include <thread>
#include <type_traits>
#include <vector>
#include "../src/simulator/davranis.h"
using namespace kampus;
using simulator::Secim;
static void Paralel(int n, const std::function<void(int)>& f) {
    std::atomic<int> s{0};
    std::vector<std::thread> t;
    for (int k = 0; k < 6; ++k) t.emplace_back([&] { for (int i; (i = s++) < n;) f(i); });
    for (auto& x : t) x.join();
}
// Egitim verisi iki turda toplanir: once rastgele secimle, sonra agin kendi secimleriyle (dortte biri rastgele).
// Her kampus farkli davranir; dortte biri 240 gun surer; beste birinde gecmis bilinmez (eski kayitlar gibi).
constexpr int EGITIM_KAMPUSU = 216, DOGRULAMA_KAMPUSU = 40, MODEL_SAYISI = 5;
constexpr std::uint32_t E1 = 300000u, E2 = 310000u, V0 = 320000u;
static void Topla(std::vector<yz::Ornek>& v, std::uint32_t bas, int n, Secim s, const yz::UyumModeli* m, double kesif) {
    for (int i = 0; i < n; ++i) {
        simulator::SimAyar a; a.tohum = bas + static_cast<std::uint32_t>(i); a.varsayim = simulator::CesitliVarsayim(a.tohum);
        a.gun = i % 4 == 0 ? 240 : 120; a.haftalikSinir = 2; a.secim = s; a.model = m; a.kesif = kesif; a.ornekGunu = 5; a.gecmisYok = i % 5 == 2;
        a.ornekler = &v; simulator::Calistir(a);
    }
}
static void Egit(yz::UyumModeli& m, std::uint32_t tohum, const std::vector<yz::Ornek>& ilkTur, const std::vector<yz::Ornek>& dogrulama, double& hata, std::size_t& ornek) {
    yz::AgBaslat(m, tohum);
    std::vector<yz::Ornek> e = ilkTur;
    yz::EgitimAyari a; a.gecis = 8;
    yz::AgEgit(m, e, dogrulama, a, tohum);
    const yz::UyumModeli ilk = m;
    Topla(e, E2 + 1000u * tohum, EGITIM_KAMPUSU, Secim::UYUM_KAYAN, &ilk, 0.25);
    a.gecis = 14;
    hata = yz::AgEgit(m, e, dogrulama, a, tohum + 50u);
    ornek = e.size();
    if (!yz::Int8Donustur(m, dogrulama)) std::printf("int8 HATASI\n");
    m.surum = 1u;
}
static void Fark(const char* ad, const std::vector<double>& d) {
    double o = 0, v = 0; const double n = static_cast<double>(d.size());
    for (double x : d) o += x / n;
    for (double x : d) v += (x - o) * (x - o) / (n - 1);
    std::printf("  fark %-34s %+.4f  %%95 GA +-%.4f\n", ad, o, 2.045 * std::sqrt(v / n));
}
static void ModelYaz(const yz::UyumModeli& m, const char* yol) {
    std::FILE* f = nullptr;
    if (fopen_s(&f, yol, "wb") != 0 || f == nullptr) { std::printf("yazilamadi\n"); return; }
    std::fprintf(f, "// olcum_yz model-yaz tarafindan uretildi; elle degistirmeyin. Veri sentetiktir.\n#include <algorithm>\n#include \"uyum_agi.h\"\nnamespace kampus::yz {\nnamespace {\n");
    const auto dizi = [&](const char* tur, const char* ad, const auto* d, int n) {
        std::fprintf(f, "const %s %s[%d] = {", tur, ad, n);
        for (int i = 0; i < n; ++i) {
            if (i % 16 == 0) std::fprintf(f, "\n    ");
            if constexpr (std::is_same_v<std::remove_cv_t<std::remove_pointer_t<decltype(d)>>, float>) std::fprintf(f, "%.9ef, ", d[i]); else std::fprintf(f, "%d, ", static_cast<int>(d[i]));
        }
        std::fprintf(f, "\n};\n");
    };
    dizi("float", "W1", &m.W1[0][0], yz::OZNITELIK_SAYISI * yz::GIZLI_SAYISI); dizi("float", "B1", m.b1, yz::GIZLI_SAYISI);
    dizi("float", "W2", &m.W2[0][0], yz::GIZLI_SAYISI * yz::CIKTI_SAYISI); dizi("float", "B2", m.b2, yz::CIKTI_SAYISI);
    dizi("std::int8_t", "w1", &m.w1[0][0], yz::OZNITELIK_SAYISI * yz::GIZLI_SAYISI); dizi("std::int8_t", "w2", &m.w2[0][0], yz::GIZLI_SAYISI * yz::CIKTI_SAYISI);
    dizi("std::int32_t", "q1", m.q1, yz::GIZLI_SAYISI); dizi("std::int32_t", "q2", m.q2, yz::CIKTI_SAYISI);
    std::fprintf(f, "template <typename T, int N> void K(const T (&k)[N], T* h) { std::copy(k, k + N, h); }\nUyumModeli Kur() {\n    UyumModeli m;\n    m.surum = 1u; m.tohum = %uu;\n"
                    "    K(W1, &m.W1[0][0]); K(B1, m.b1); K(W2, &m.W2[0][0]); K(B2, m.b2);\n    K(w1, &m.w1[0][0]); K(w2, &m.w2[0][0]); K(q1, m.q1); K(q2, m.q2);\n"
                    "    m.carpan[0] = %d; m.kaydirma[0] = %d; m.carpan[1] = %d; m.kaydirma[1] = %d;\n    return m;\n}\n} // namespace\nconst UyumModeli& BaslangicModeli() { static const UyumModeli m = Kur(); return m; }\n} // namespace kampus::yz\n",
                 m.tohum, m.carpan[0], m.kaydirma[0], m.carpan[1], m.kaydirma[1]);
    std::fclose(f);
    std::printf("model yazildi: %s\n", yol);
}
int main(int argc, char** argv) {
    // YZ-3: tohum araliklari kesismez
    const std::uint32_t T2 = 25000, T6 = 27000, TD = 29000, TG = 33000; const int TN = 30;
    std::set<std::uint32_t> hepsi; std::size_t say = 0;
    std::vector<std::pair<std::uint32_t, int>> aralik = {{E1, EGITIM_KAMPUSU}, {V0, DOGRULAMA_KAMPUSU}, {T2, TN}, {T6, TN}, {TD, 12}, {TG, 24}};
    for (std::uint32_t k = 1; k <= MODEL_SAYISI; ++k) aralik.push_back({E2 + 1000u * k, EGITIM_KAMPUSU});
    for (auto p : aralik) for (int i = 0; i < p.second; ++i) { hepsi.insert(p.first + static_cast<std::uint32_t>(i)); ++say; }
    std::printf("YZ-3 tohum kesisimi: %s\ngradyan denetimi en buyuk bagil fark %.2e\n", hepsi.size() == say ? "yok" : "VAR", yz::GradyanDenetimi(7u));
    const auto ilk = [&](std::uint32_t bas, int n, const yz::UyumModeli& mo, const simulator::Varsayim& v) {
        std::vector<simulator::IlkOneriOlcumu> p(static_cast<std::size_t>(n));
        Paralel(n, [&](int i) { simulator::SimAyar a; a.tohum = bas + static_cast<std::uint32_t>(i); a.rastgeleSira = true; a.secim = Secim::RASTGELE; a.model = &mo; a.varsayim = v; a.ilk = &p[static_cast<std::size_t>(i)]; simulator::Calistir(a); });
        simulator::IlkOneriOlcumu t; for (auto& x : p) { t.kume += x.kume; t.esitlik += x.esitlik; for (int s = 0; s < 7; ++s) t.toplam[s] += x.toplam[s]; }
        for (double& x : t.toplam) x /= static_cast<double>(t.kume);
        return t;
    };
    if (argc > 2 && std::string(argv[1]) == "model-yaz") {
        std::vector<yz::Ornek> e, d;
        Topla(e, E1, EGITIM_KAMPUSU, Secim::RASTGELE, nullptr, 0.0);
        Topla(d, V0, DOGRULAMA_KAMPUSU / 2, Secim::RASTGELE, nullptr, 0.0);
        Topla(d, V0 + DOGRULAMA_KAMPUSU / 2, DOGRULAMA_KAMPUSU / 2, Secim::GECMIS_ORAN, nullptr, 0.25);
        std::vector<yz::UyumModeli> m(MODEL_SAYISI); double hata[MODEL_SAYISI]; std::size_t ornek[MODEL_SAYISI];
        std::vector<std::thread> is;
        for (int i = 0; i < MODEL_SAYISI; ++i) is.emplace_back([&, i] { Egit(m[static_cast<std::size_t>(i)], static_cast<std::uint32_t>(i + 1), e, d, hata[i], ornek[i]); });
        for (auto& x : is) x.join();
        int en = 0;
        std::printf("dogrulama ornegi %zu\n", d.size());
        for (int i = 0; i < MODEL_SAYISI; ++i) {
            const auto o = ilk(T2, TN, m[static_cast<std::size_t>(i)], {});
            std::printf("  model tohum %d: egitim ornegi %zu, dogrulama hatasi %.5f, YZ-2 kayan %.4f int8 %.4f\n", i + 1, ornek[i], hata[i], o.toplam[4], o.toplam[5]);
            if (hata[i] < hata[en]) en = i;
        }
        std::printf("secilen model: tohum %d (yalnizca dogrulama hatasina gore)\n", en + 1);
        ModelYaz(m[static_cast<std::size_t>(en)], argv[2]);
        return 0;
    }
    const yz::UyumModeli& model = yz::BaslangicModeli();
    std::printf("== YZ-2: ilk onerinin gercek basari olasiligi (30 yeni kampus, gomulu model)\n");
    const simulator::IlkOneriOlcumu sec = ilk(T2, TN, model, {});
    for (int s = 0; s < 7; ++s) std::printf("  %-12s %.4f\n", simulator::SecimAdi(static_cast<Secim>(s)), sec.toplam[s]);
    std::printf("  aday kumesi %llu, ilk iki adayin int8 puani ayni: %%%.2f\n", static_cast<unsigned long long>(sec.kume), 100.0 * static_cast<double>(sec.esitlik) / static_cast<double>(sec.kume));

    std::printf("== YZ-6 / YZ-10: sistemin tamami (30 yeni kampus, sira: Assembly oncelik)\n");
    struct K { const char* ad; Secim s; int sinir; }; const K k[] = {{"en_yakin", Secim::EN_YAKIN, 99}, {"en_yakin, haftada 2", Secim::EN_YAKIN, 2}, {"uyum, sinirsiz", Secim::UYUM_INT8, 99}, {"uyum, haftada 2", Secim::UYUM_INT8, 2}, {"uyum, haftada 1", Secim::UYUM_INT8, 1}};
    std::vector<simulator::SimSonuc> r(5u * static_cast<std::size_t>(TN));
    Paralel(5 * TN, [&](int i) { simulator::SimAyar a; a.tohum = T6 + static_cast<std::uint32_t>(i % TN); a.secim = k[i / TN].s; a.haftalikSinir = k[i / TN].sinir; a.model = &model; r[static_cast<std::size_t>(i)] = simulator::Calistir(a); });
    std::vector<double> o[5], f[5];
    for (int c = 0; c < 5; ++c) { double y = 0; int t = 0, kr = 0, rt = 0, rk = 0; for (int i = 0; i < TN; ++i) { const auto& x = r[static_cast<std::size_t>(c * TN + i)]; t += x.talep; kr += x.karsilanan; rt += x.refakat; rk += x.refakatKarsilanan; y += x.yukPayi / TN; o[c].push_back(static_cast<double>(x.karsilanan) / x.talep); f[c].push_back(static_cast<double>(x.refakatKarsilanan) / x.refakat); }
        std::printf("  %-22s karsilanan %.4f (%d/%d)  refakat %.4f (%d/%d)  yuk payi %.3f\n", k[c].ad, static_cast<double>(kr) / t, kr, t, static_cast<double>(rk) / rt, rk, rt, y); }
    const auto fark = [&](std::vector<double>* v, int a, int b) { std::vector<double> d; for (int i = 0; i < TN; ++i) d.push_back(v[a][static_cast<std::size_t>(i)] - v[b][static_cast<std::size_t>(i)]); return d; };
    Fark("uyum(2) - en_yakin", fark(o, 3, 0)); Fark("uyum(2) - en_yakin(2)", fark(o, 3, 1)); Fark("uyum(2) - uyum(sinirsiz)", fark(o, 3, 2)); Fark("refakat: uyum(2) - en_yakin", fark(f, 3, 0));

    std::printf("== Varsayim duyarliligi (12 yeni kampus)\n");
    const std::pair<const char*, simulator::Varsayim> V[] = {{"temel", {}}, {"tolerans 3 kat", {3, 1, 0, 1}}, {"tolerans yari", {.5, 1, 0, 1}}, {"kisilik yari", {1, .5, 0, 1}}, {"kisilik 2 kat", {1, 2, 0, 1}}, {"kabulde gorev x2", {1, 1, .5, 1}}, {"daha rastgele", {1, 1, 0, .5}}, {"bos saat az", {1, 1, 0, 1, .05, .20}}, {"bos saat cok", {1, 1, 0, 1, .4, .8}}, {"egitim disi", {.35, 1, .5, .6}}};
    for (auto& v : V) { const auto t = ilk(TD, 12, model, v.second); std::printf("  %-20s en_yakin %.3f gecmis %.3f uyum_int8 %.3f ust %.3f\n", v.first, t.toplam[2], t.toplam[3], t.toplam[5], t.toplam[6]); }

    std::printf("== Kullanirken ogrenme: ayni model, kisi ve kampus gecmisi gizli / acik (24 yeni kampus, haftada 2)\n");
    for (int gun : {120, 240}) for (int vi : {0, 2, 4, 7, 9}) {
        std::vector<double> ilkF(24), karF(24); double i0 = 0, i1 = 0, k0 = 0, k1 = 0;
        std::vector<double> d(96);
        Paralel(48, [&](int i) {
            simulator::SimAyar a; a.tohum = TG + static_cast<std::uint32_t>(i % 24); a.gun = gun; a.secim = Secim::UYUM_INT8; a.haftalikSinir = 2;
            a.model = &model; a.varsayim = V[vi].second; a.gecmisYok = i < 24;
            const auto s = simulator::Calistir(a);
            d[static_cast<std::size_t>(i)] = s.ilkBasari; d[static_cast<std::size_t>(48 + i)] = static_cast<double>(s.karsilanan) / s.talep;
        });
        for (std::size_t i = 0; i < 24u; ++i) { i0 += d[i] / 24; i1 += d[24 + i] / 24; k0 += d[48 + i] / 24; k1 += d[72 + i] / 24; ilkF[i] = d[24 + i] - d[i]; karF[i] = d[72 + i] - d[48 + i]; }
        std::printf("  %d gun, %-18s ilk oneri %.4f -> %.4f   karsilanan %.4f -> %.4f\n", gun, V[vi].first, i0, i1, k0, k1);
        Fark("ilk oneri", ilkF); Fark("karsilanan", karF);
    }
    return 0;
}
