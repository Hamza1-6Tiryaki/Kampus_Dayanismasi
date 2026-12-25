#include "uyum_agi.h"

#include <algorithm>
#include <cmath>
#include <cstring>

#include "../asm_cekirdek/noron_asm.h"

namespace kampus::yz {

namespace {
constexpr int G = OZNITELIK_SAYISI;
constexpr int H = GIZLI_SAYISI;
constexpr int C = CIKTI_SAYISI;
constexpr int PARAMETRE = G * H + H + H * C + C;
constexpr int GRUP = H / kda_s::BOYUT;                    // gizli katman KDA-S'de 8 noronluk islere bolunur
static_assert(H % kda_s::BOYUT == 0, "gizli noron sayisi 8'in kati olmali");

template <typename T>
struct Param {   // UyumModeli ile ayni sira: W1, b1, W2, b2
    T v[PARAMETRE] = {};
    T* W1(int i) { return v + i * H; }
    T* b1() { return v + G * H; }
    T* W2(int j) { return v + G * H + H + j * C; }
    T* b2() { return v + PARAMETRE - C; }
};

template <typename T>
Param<T> Al(const UyumModeli& m) {
    Param<T> p;
    for (int i = 0; i < G; ++i) for (int j = 0; j < H; ++j) p.W1(i)[j] = static_cast<T>(m.W1[i][j]);
    for (int j = 0; j < H; ++j) { p.b1()[j] = static_cast<T>(m.b1[j]); for (int c = 0; c < C; ++c) p.W2(j)[c] = static_cast<T>(m.W2[j][c]); }
    for (int c = 0; c < C; ++c) p.b2()[c] = static_cast<T>(m.b2[c]);
    return p;
}

void Koy(UyumModeli& m, Param<float>& p) {
    for (int i = 0; i < G; ++i) for (int j = 0; j < H; ++j) m.W1[i][j] = p.W1(i)[j];
    for (int j = 0; j < H; ++j) { m.b1[j] = p.b1()[j]; for (int c = 0; c < C; ++c) m.W2[j][c] = p.W2(j)[c]; }
    for (int c = 0; c < C; ++c) m.b2[c] = p.b2()[c];
}

template <typename T>
void Ileri(Param<T>& p, const std::int8_t* oz, T* x, T* h, T* z) {
    for (int j = 0; j < H; ++j) h[j] = p.b1()[j];
    for (int i = 0; i < G; ++i) {
        x[i] = static_cast<T>(oz[i]) / static_cast<T>(127);
        if (oz[i] == 0) continue;
        const T xi = x[i];
        const T* w = p.W1(i);
        for (int j = 0; j < H; ++j) h[j] += xi * w[j];
    }
    for (int c = 0; c < C; ++c) z[c] = p.b2()[c];
    for (int j = 0; j < H; ++j) {
        if (!(h[j] > T(0))) { h[j] = T(0); continue; }
        for (int c = 0; c < C; ++c) z[c] += h[j] * p.W2(j)[c];
    }
}

template <typename T>
T Sigmoid(T z) { return T(1) / (T(1) + std::exp(-z)); }

// g += dL/dp. Tamamlama ciktisi yalnizca kabul edilen islerden ogrenir.
template <typename T>
void Geri(Param<T>& p, const Ornek& o, Param<T>& g) {
    T x[G], h[H], z[C], d1[H];
    Ileri(p, o.oz, x, h, z);
    const T d2[C] = {Sigmoid(z[0]) - static_cast<T>(o.kabul), o.kabul != 0u ? Sigmoid(z[1]) - static_cast<T>(o.tamam) : T(0)};
    for (int j = 0; j < H; ++j) {
        d1[j] = T(0);
        for (int c = 0; c < C; ++c) g.W2(j)[c] += h[j] * d2[c];
        if (h[j] > T(0)) for (int c = 0; c < C; ++c) d1[j] += d2[c] * p.W2(j)[c];
        g.b1()[j] += d1[j];
    }
    for (int i = 0; i < G; ++i) {
        if (o.oz[i] == 0) continue;
        const T xi = x[i];
        T* w = g.W1(i);
        for (int j = 0; j < H; ++j) w[j] += xi * d1[j];
    }
    for (int c = 0; c < C; ++c) g.b2()[c] += d2[c];
}

double KayipZ(double z, int y) {   // sayisal olarak kararli ikili capraz entropi
    return (z > 0.0 ? z : 0.0) - z * y + std::log1p(std::exp(-std::fabs(z)));
}

double OrnekKaybi(Param<float>& p, const Ornek& o) {
    float x[G], h[H], z[C];
    Ileri(p, o.oz, x, h, z);
    return KayipZ(z[0], o.kabul) + (o.kabul != 0u ? KayipZ(z[1], o.tamam) : 0.0);
}

bool Olcekle(double M, std::int32_t& carpan, std::int32_t& kaydirma) {
    if (!(M > 0.0) || !std::isfinite(M)) return false;
    int k = 0;
    while (k < 31 && std::ldexp(M, k + 1) < 32767.0) ++k;
    const double c = std::floor(std::ldexp(M, k) + 0.5);
    if (c < 1.0 || c > 2147483647.0) return false;
    carpan = static_cast<std::int32_t>(c);
    kaydirma = k;
    return true;
}

std::int64_t Kaydir(std::int32_t a, std::int32_t carpan, std::int32_t k) {
    const std::int64_t p = static_cast<std::int64_t>(a) * carpan;
    return k > 0 ? (p + (std::int64_t{1} << (k - 1))) >> k : p;
}

std::int8_t GizliOlcek(const UyumModeli& m, std::int32_t a) {   // ReLU + yeniden olcekleme
    const std::int64_t v = Kaydir(a, m.carpan[0], m.kaydirma[0]);
    return static_cast<std::int8_t>(v < 0 ? 0 : (v > 127 ? 127 : v));
}

// Sigmoid tablosu: -8..8 araligi 1/64 adimla, 16 bit. z, tablo sirasina tam sayi carpma ve kaydirma ile cevrilir.
std::uint32_t SigmoidTablo(const UyumModeli& m, std::int32_t z) {
    static const auto tablo = [] {
        struct T { std::uint16_t v[1024]; } t{};
        for (int i = 0; i < 1024; ++i) t.v[i] = static_cast<std::uint16_t>(65535.0 / (1.0 + std::exp(-(i - 512) / 64.0)) + 0.5);
        return t;
    }();
    const std::int64_t i = Kaydir(z, m.carpan[1], m.kaydirma[1]) + 512;
    return tablo.v[i < 0 ? 0 : (i > 1023 ? 1023 : i)];
}

void SonPuan(const UyumModeli& m, const std::int32_t* z2, std::int32_t& z, std::uint8_t& puan) {
    const std::uint32_t p = SigmoidTablo(m, z2[0]) * SigmoidTablo(m, z2[1]);     // en cok 65535 x 65535 < 2^32
    z = static_cast<std::int32_t>(p >> 1);
    puan = static_cast<std::uint8_t>((static_cast<std::uint64_t>(p) * 255u + 2147418112u) / 4294836225u);
}
} // namespace

Rng::Rng(std::uint64_t tohum, std::uint64_t akis) : a_((akis << 1) | 1u) {
    u32();
    s_ += tohum;
    u32();
}
std::uint32_t Rng::u32() {
    const std::uint64_t e = s_;
    s_ = e * 6364136223846793005ull + a_;
    const std::uint32_t x = static_cast<std::uint32_t>(((e >> 18u) ^ e) >> 27u);
    const std::uint32_t r = static_cast<std::uint32_t>(e >> 59u);
    return (x >> r) | (x << ((32u - r) & 31u));
}
double Rng::birim() { return u32() / 4294967296.0; }
int Rng::tam(int ust) { return ust <= 1 ? 0 : static_cast<int>((static_cast<std::uint64_t>(u32()) * static_cast<std::uint64_t>(ust)) >> 32); }
double Rng::normal() {
    const double u = 1.0 - birim(), v = birim();
    return std::sqrt(-2.0 * std::log(u)) * std::cos(6.283185307179586 * v);
}
int Rng::poisson(double ortalama) {
    const double L = std::exp(-ortalama);
    int k = 0;
    for (double p = birim(); p > L; p *= birim()) ++k;
    return k;
}

void AgBaslat(UyumModeli& m, std::uint32_t tohum) {
    m = UyumModeli{};
    m.tohum = tohum;
    Rng r(tohum, 77u);
    const double s1 = std::sqrt(2.0 / G), s2 = std::sqrt(1.0 / H);
    for (auto& satir : m.W1) for (float& w : satir) w = static_cast<float>(r.normal() * s1);
    for (auto& satir : m.W2) for (float& w : satir) w = static_cast<float>(r.normal() * s2);
}

float AgIleri(const UyumModeli& m, const std::int8_t* oz) {
    Param<float> p = Al<float>(m);
    float x[G], h[H], z[C];
    Ileri(p, oz, x, h, z);
    return Sigmoid(z[0]) * Sigmoid(z[1]);
}

double AgKayip(const UyumModeli& m, const std::vector<Ornek>& v) {
    if (v.empty()) return 0.0;
    Param<float> p = Al<float>(m);
    double t = 0.0;
    for (const Ornek& o : v) t += OrnekKaybi(p, o);
    return t / static_cast<double>(v.size());
}

double AgEgit(UyumModeli& m, const std::vector<Ornek>& egitim, const std::vector<Ornek>& dogrulama,
              const EgitimAyari& ayar, std::uint32_t tohum) {
    Param<float> p = Al<float>(m), m1, m2;                  // Adam: birinci ve ikinci moment
    UyumModeli enIyi = m;
    double enHata = AgKayip(m, dogrulama);
    std::vector<std::uint32_t> sira(egitim.size());
    for (std::size_t i = 0u; i < sira.size(); ++i) sira[i] = static_cast<std::uint32_t>(i);
    Rng r(tohum, 99u);
    double c1 = 1.0, c2 = 1.0;
    for (int g = 0; g < ayar.gecis && !egitim.empty(); ++g) {
        for (std::size_t i = sira.size() - 1u; i > 0u; --i)
            std::swap(sira[i], sira[static_cast<std::size_t>(r.tam(static_cast<int>(i) + 1))]);
        const double adim = ayar.ogrenme * 0.5 * (1.0 + std::cos(3.141592653589793 * g / ayar.gecis));
        for (std::size_t bas = 0u; bas < sira.size(); bas += static_cast<std::size_t>(ayar.grup)) {
            const std::size_t son = (std::min)(sira.size(), bas + static_cast<std::size_t>(ayar.grup));
            Param<float> gr;
            for (std::size_t i = bas; i < son; ++i) Geri(p, egitim[sira[i]], gr);
            const float n = static_cast<float>(son - bas);
            c1 *= 0.9; c2 *= 0.999;
            const float a = static_cast<float>(adim * std::sqrt(1.0 - c2) / (1.0 - c1));
            for (int k = 0; k < PARAMETRE; ++k) {
                const float t = gr.v[k] / n;
                m1.v[k] = 0.9f * m1.v[k] + 0.1f * t;
                m2.v[k] = 0.999f * m2.v[k] + 0.001f * t * t;
                p.v[k] -= a * m1.v[k] / (std::sqrt(m2.v[k]) + 1e-8f);
            }
        }
        Koy(m, p);
        const double h = AgKayip(m, dogrulama);
        if (h < enHata) { enHata = h; enIyi = m; }
    }
    m = enIyi;
    return enHata;
}

double GradyanDenetimi(std::uint32_t tohum) {
    UyumModeli m;
    AgBaslat(m, tohum);
    Rng r(tohum, 5u);
    Param<double> p = Al<double>(m);
    double enBuyuk = 0.0;
    for (int deneme = 0; deneme < 20; ++deneme) {
        Ornek o;
        for (std::int8_t& x : o.oz) x = static_cast<std::int8_t>(r.tam(255) - 127);
        o.kabul = static_cast<std::uint8_t>(deneme % 4 != 0);
        o.tamam = static_cast<std::uint8_t>(r.tam(2));
        double x[G], h[H], z[C];
        const auto kayip = [&] { Ileri(p, o.oz, x, h, z); return KayipZ(z[0], o.kabul) + (o.kabul != 0u ? KayipZ(z[1], o.tamam) : 0.0); };
        bool sinirda = false;   // ReLU'nun 0 noktasina yakin ornek atlanir
        for (int j = 0; j < H; ++j) {
            double a = p.b1()[j];
            for (int i = 0; i < G; ++i) a += o.oz[i] / 127.0 * p.W1(i)[j];
            sinirda = sinirda || std::fabs(a) < 1e-4;
        }
        if (sinirda) continue;
        Param<double> g;
        Geri(p, o, g);
        for (int k = 0; k < PARAMETRE; ++k) {
            const double eps = 1e-5, eski = p.v[k];
            p.v[k] = eski + eps;
            const double ust = kayip();
            p.v[k] = eski - eps;
            const double alt = kayip();
            p.v[k] = eski;
            const double s = (ust - alt) / (2.0 * eps);
            const double fark = std::fabs(s - g.v[k]) / (std::max)(1e-3, std::fabs(s) + std::fabs(g.v[k]));
            enBuyuk = (std::max)(enBuyuk, fark);
        }
    }
    return enBuyuk;
}

bool Int8Donustur(UyumModeli& m, const std::vector<Ornek>& olcek) {
    if (olcek.empty()) return false;
    float e1 = 0.0f, e2 = 0.0f, eh = 0.0f;
    for (const auto& satir : m.W1) for (float w : satir) e1 = (std::max)(e1, std::fabs(w));
    for (const auto& satir : m.W2) for (float w : satir) e2 = (std::max)(e2, std::fabs(w));
    Param<float> p = Al<float>(m);
    float x[G], h[H], z[C];
    for (const Ornek& o : olcek) {
        Ileri(p, o.oz, x, h, z);
        for (float v : h) eh = (std::max)(eh, v);
    }
    if (!(e1 > 0.0f) || !(e2 > 0.0f) || !(eh > 0.0f) || !std::isfinite(e1 + e2 + eh)) return false;
    const double sx = 1.0 / 127.0, s1 = e1 / 127.0, s2 = e2 / 127.0, sh = eh / 127.0;
    const auto yuv = [](double v) { return std::floor(v + 0.5); };
    for (int i = 0; i < G; ++i) for (int j = 0; j < H; ++j) m.w1[i][j] = static_cast<std::int8_t>(yuv(m.W1[i][j] / s1));
    for (int j = 0; j < H; ++j) {
        for (int c = 0; c < C; ++c) m.w2[j][c] = static_cast<std::int8_t>(yuv(m.W2[j][c] / s2));
        const double q = yuv(m.b1[j] / (sx * s1));
        if (std::fabs(q) > 1e9) return false;
        m.q1[j] = static_cast<std::int32_t>(q);
    }
    for (int c = 0; c < C; ++c) {
        const double q2 = yuv(m.b2[c] / (sh * s2));
        if (std::fabs(q2) > 1e9) return false;
        m.q2[c] = static_cast<std::int32_t>(q2);
    }
    return Olcekle(sx * s1 / sh, m.carpan[0], m.kaydirma[0]) && Olcekle(sh * s2 * 64.0, m.carpan[1], m.kaydirma[1]);
}

bool ModelKabul(const UyumModeli& mevcut, const UyumModeli& aday, const std::vector<Ornek>& v, double& eski, double& yeni) {
    eski = AgKayip(mevcut, v);
    yeni = AgKayip(aday, v);
    return !v.empty() && std::isfinite(yeni) && yeni < eski && aday.carpan[0] > 0 && aday.carpan[1] > 0;
}

bool AgPuanla(const UyumModeli& m, const std::int8_t* oz, int n, std::int32_t* z, std::uint8_t* puan,
              kda_s::SistolikDizi& dizi, kda_s::Olcum* olcum) {
    if (n < 1 || n > MAKS_ADAY) return false;
    std::int32_t a[MAKS_ADAY * kda_s::BOYUT], z2[MAKS_ADAY * C];
    std::int8_t h[MAKS_ADAY * H], w[G * kda_s::BOYUT];
    kda_s::Olcum t;
    const auto ekle = [&] {
        const kda_s::Olcum& o = dizi.olcum();
        t.cevrim += o.cevrim; t.karo += o.karo;
        t.yuklemeCevrimi += o.yuklemeCevrimi; t.yararliCarpTopla += o.yararliCarpTopla;
    };
    kda_s::IsAlanlari is;
    is.yigin = n; is.giris = G; is.cikis = kda_s::BOYUT;
    for (int g = 0; g < GRUP; ++g) {                       // noron 8g .. 8g + 7
        const int ilk = g * kda_s::BOYUT;
        for (int i = 0; i < G; ++i) std::copy(m.w1[i] + ilk, m.w1[i] + ilk + kda_s::BOYUT, w + i * kda_s::BOYUT);
        if (dizi.calistir(kda_s::IsPaketle(is), oz, w, m.q1 + ilk, a) != kda_s::Hata::YOK) return false;
        ekle();
        for (int b = 0; b < n; ++b) for (int j = 0; j < kda_s::BOYUT; ++j) h[b * H + ilk + j] = GizliOlcek(m, a[b * kda_s::BOYUT + j]);
    }
    is.katman = 1; is.giris = H; is.cikis = C;
    if (dizi.calistir(kda_s::IsPaketle(is), h, &m.w2[0][0], m.q2, z2) != kda_s::Hata::YOK) return false;
    ekle();
    for (int i = 0; i < n; ++i) SonPuan(m, z2 + i * C, z[i], puan[i]);
    if (olcum != nullptr) *olcum = t;
    return true;
}

void AgPuanla_ASM(const UyumModeli& m, const std::int8_t* oz, int n, std::int32_t* z, std::uint8_t* puan) {
    std::int8_t w1[H][G], w2[C][H];                        // sutunlar ardisik olsun
    for (int j = 0; j < H; ++j) for (int i = 0; i < G; ++i) w1[j][i] = m.w1[i][j];
    for (int c = 0; c < C; ++c) for (int j = 0; j < H; ++j) w2[c][j] = m.w2[j][c];
    for (int b = 0; b < n; ++b) {
        std::int8_t h[H];
        std::int32_t z2[C];
        for (int j = 0; j < H; ++j) h[j] = GizliOlcek(m, asm_cekirdek::NoronTopla_ASM(oz + b * G, w1[j], G, m.q1[j]));
        for (int c = 0; c < C; ++c) z2[c] = asm_cekirdek::NoronTopla_ASM(h, w2[c], H, m.q2[c]);
        SonPuan(m, z2, z[b], puan[b]);
    }
}

} // namespace kampus::yz
