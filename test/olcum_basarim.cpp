// Release: Assembly/C++ suresi, 200 destekcide oneri suresi (NG-04) ve mimari kiyas (FG-16)
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <iostream>
#include <vector>
#include "../src/asm_cekirdek/boole_asm.h"
#include "../src/asm_cekirdek/noron_asm.h"
#include "../src/asm_cekirdek/oncelik_asm.h"
#include "../src/asm_cekirdek/paket_asm.h"
#include "../src/uygulama/dayanisma_motoru.h"
#include "../src/uygulama/mimari_kiyas.h"
#include "../src/yapay_zeka/uyum_agi.h"
using namespace kampus;
template <typename F> static double Ortanca(int tekrar, F f) {
    std::vector<double> t;
    for (int i = 0; i < tekrar; ++i) { const auto a = std::chrono::steady_clock::now(); f(); t.push_back(std::chrono::duration<double, std::micro>(std::chrono::steady_clock::now() - a).count()); }
    std::nth_element(t.begin(), t.begin() + tekrar / 2, t.end()); return t[static_cast<std::size_t>(tekrar / 2)];
}
int main() {
    volatile std::uint32_t cop = 0; constexpr int N = 1000000;
    std::int8_t x[16], w[16]; for (int i = 0; i < 16; ++i) { x[i] = static_cast<std::int8_t>(i * 7); w[i] = static_cast<std::int8_t>(50 - i * 6); }
    const auto cift = [&](const char* ad, auto a, auto c) {
        const auto kos = [&](auto f) { return Ortanca(9, [&] { std::uint32_t s = 0; for (int i = 0; i < N; ++i) s += static_cast<std::uint32_t>(f(i)); cop = s; }) * 1000.0 / N; };
        const double ta = kos(a), tc = kos(c); std::printf("  %-14s Assembly %6.2f ns   C++ %6.2f ns   C++/Assembly %.2f\n", ad, ta, tc, tc / ta);
    };
    using namespace asm_cekirdek;
    std::printf("== Cagri basina sure (1.000.000 cagri, 9 tekrarin ortancasi)\n");
    cift("Paketle", [](int i) { return Paketle_ASM(3, 12, static_cast<std::uint8_t>(i), 6, 5); }, [](int i) { return Paketle_CPP(3, 12, static_cast<std::uint8_t>(i), 6, 5); });
    cift("Boole", [](int i) { return EslesmeUygunMu_ASM(static_cast<std::uint8_t>(i & 15)) ? 1 : 0; }, [](int i) { return EslesmeUygunMu_CPP(static_cast<std::uint8_t>(i & 15)) ? 1 : 0; });
    cift("Oncelik", [](int i) { return OncelikPuani_ASM(12, i & 31, false, i & 255, 40); }, [](int i) { return OncelikPuani_CPP(12, i & 31, false, i & 255, 40); });
    cift("NoronTopla(16)", [&](int i) { x[0] = static_cast<std::int8_t>(i); return NoronTopla_ASM(x, w, 16, i); }, [&](int i) { x[0] = static_cast<std::int8_t>(i); return NoronTopla_CPP(x, w, 16, i); });
    cift("OrtakSaat", [](int i) { return OrtakSaat_ASM(static_cast<std::uint32_t>(i) * 2654435761u, 0xF0F0FFFFu); }, [](int i) { return OrtakSaat_CPP(static_cast<std::uint32_t>(i) * 2654435761u, 0xF0F0FFFFu); });

    uygulama::DayanismaMotoru m; veri::KampusGrafi g; yz::Rng r(1u);
    for (int i = 1; i < 256; ++i) { g.kenarEkle(i, r.tam(i), 50 + r.tam(300), true); g.kenarEkle(i, r.tam(256) == i ? 0 : r.tam(i), 50 + r.tam(300), false); }
    m.grafAta(g); m.gunAyarla(700u); for (int b = 0; b < 256; ++b) m.bolgeAta(b, b / 64);
    for (std::uint32_t i = 1; i <= 200; ++i) { yz::DestekciKaydi k; k.ogrNo = i; k.yetkinlik = static_cast<std::uint16_t>(r.tam(64)); k.saat[0] = r.u32(); k.saat[1] = r.u32(); PaketVerisi p{}; p.bina = static_cast<std::uint8_t>(r.tam(256)); p.donem = 3; m.destekciKaydet(k, Paketle_ASM(p)); }
    for (int i = 0; i < 50; ++i) { PaketVerisi p{}; p.kategori = static_cast<std::uint8_t>(r.tam(6)); p.aciliyet = static_cast<std::uint8_t>(1 + r.tam(15)); p.bina = static_cast<std::uint8_t>(r.tam(256)); p.donem = 4; m.talepAc(1u + static_cast<std::uint32_t>(r.tam(200)), p); }
    uygulama::OneriSonucu o; m.oner(o);
    std::printf("== NG-04: 256 bina, 200 destekci, 50 acik talep; aday %d\n  en oncelikli talebi secip onerme: ortanca %.2f ms\n", o.uygunAday, Ortanca(9, [&] { uygulama::OneriSonucu q; m.oner(q); }) / 1000.0);
    std::vector<std::int8_t> oz(32 * 16, 60); std::int32_t z[32]; std::uint8_t pu[32]; kda_s::SistolikDizi d;
    std::printf("  32 aday puanlama: KDA-S benzetimi %.1f us, x86 Assembly noron %.1f us\n", Ortanca(99, [&] { yz::AgPuanla(yz::BaslangicModeli(), oz.data(), 32, z, pu, d); }), Ortanca(99, [&] { yz::AgPuanla_ASM(yz::BaslangicModeli(), oz.data(), 32, z, pu); }));
    uygulama::MimariKiyasYazdir(std::cout);
    return 0;
}
