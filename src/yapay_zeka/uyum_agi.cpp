#include "uyum_agi.h"

#include <algorithm>
#include <cmath>
#include <cstring>

#include "../asm_cekirdek/noron_asm.h"

namespace kampus::yz {

namespace {
constexpr int G = OZNITELIK_SAYISI;
constexpr int H = GIZLI_SAYISI;
constexpr int PARAMETRE = G * H + H + H + 1;

template <typename T>
struct Param {   // UyumModeli ile ayni sira: W1, b1, W2, b2
    T v[PARAMETRE] = {};
    T& W1(int i, int j) { return v[i * H + j]; }
    T& b1(int j) { return v[G * H + j]; }
    T& W2(int j) { return v[G * H + H + j]; }
    T& b2() { return v[PARAMETRE - 1]; }
};

template <typename T>
Param<T> Al(const UyumModeli& m) {
    Param<T> p;
    for (int i = 0; i < G; ++i) for (int j = 0; j < H; ++j) p.W1(i, j) = static_cast<T>(m.W1[i][j]);
    for (int j = 0; j < H; ++j) { p.b1(j) = static_cast<T>(m.b1[j]); p.W2(j) = static_cast<T>(m.W2[j]); }
    p.b2() = static_cast<T>(m.b2);
    return p;
}

void Koy(UyumModeli& m, Param<float>& p) {
    for (int i = 0; i < G; ++i) for (int j = 0; j < H; ++j) m.W1[i][j] = p.W1(i, j);
    for (int j = 0; j < H; ++j) { m.b1[j] = p.b1(j); m.W2[j] = p.W2(j); }
    m.b2 = p.b2();
}

template <typename T>
T Ileri(Param<T>& p, const std::int8_t* oz, T* x, T* h) {
    for (int i = 0; i < G; ++i) x[i] = static_cast<T>(oz[i]) / static_cast<T>(127);
    T z = p.b2();
    for (int j = 0; j < H; ++j) {
        T a = p.b1(j);
        for (int i = 0; i < G; ++i) a += x[i] * p.W1(i, j);
        h[j] = a > T(0) ? a : T(0);
        z += h[j] * p.W2(j);
    }
    return z;
}

// g += dL/dp
template <typename T>
void Geri(Param<T>& p, const Ornek& o, Param<T>& g) {
    T x[G], h[H];
    const T z = Ileri(p, o.oz, x, h);
    const T d2 = T(1) / (T(1) + std::exp(-z)) - static_cast<T>(o.etiket);
    for (int j = 0; j < H; ++j) {
        g.W2(j) += h[j] * d2;
        if (h[j] > T(0)) {
            const T d1 = d2 * p.W2(j);
            for (int i = 0; i < G; ++i) g.W1(i, j) += x[i] * d1;
            g.b1(j) += d1;
        }
    }
    g.b2() += d2;
}

double KayipZ(double z, int y) {   // sayisal olarak kararli ikili capraz entropi
    return (z > 0.0 ? z : 0.0) - z * y + std::log1p(std::exp(-std::fabs(z)));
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

std::uint8_t SigmoidTablo(const UyumModeli& m, std::int32_t z) {
    static const auto tablo = [] {
        struct T { std::uint8_t v[256]; } t{};
        for (int i = 0; i < 256; ++i) t.v[i] = static_cast<std::uint8_t>(255.0 / (1.0 + std::exp(-(i - 128) / 16.0)) + 0.5);
        return t;
    }();
    const std::int64_t i = Kaydir(z, m.carpan[1], m.kaydirma[1]) + 128;
    return tablo.v[i < 0 ? 0 : (i > 255 ? 255 : i)];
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
    for (int j = 0; j < H; ++j) { m.b1[j] = 0.1f; m.W2[j] = static_cast<float>(r.normal() * s2); }
}

float AgIleri(const UyumModeli& m, const std::int8_t* oz) {
    Param<float> p = Al<float>(m);
    float x[G], h[H];
    return Ileri(p, oz, x, h);
}

double AgKayip(const UyumModeli& m, const std::vector<Ornek>& v) {
    if (v.empty()) return 0.0;
    Param<float> p = Al<float>(m);
    float x[G], h[H];
    double t = 0.0;
    for (const Ornek& o : v) t += KayipZ(Ileri(p, o.oz, x, h), o.etiket);
    return t / static_cast<double>(v.size());
}

double AgEgit(UyumModeli& m, const std::vector<Ornek>& egitim, const std::vector<Ornek>& dogrulama,
              const EgitimAyari& ayar, std::uint32_t tohum) {
    Param<float> p = Al<float>(m), hiz;
    UyumModeli enIyi = m;
    double enHata = AgKayip(m, dogrulama);
    std::vector<std::uint32_t> sira(egitim.size());
    for (std::size_t i = 0u; i < sira.size(); ++i) sira[i] = static_cast<std::uint32_t>(i);
    Rng r(tohum, 99u);
    for (int g = 0; g < ayar.gecis && !egitim.empty(); ++g) {
        for (std::size_t i = sira.size() - 1u; i > 0u; --i)
            std::swap(sira[i], sira[static_cast<std::size_t>(r.tam(static_cast<int>(i) + 1))]);
        for (std::size_t bas = 0u; bas < sira.size(); bas += static_cast<std::size_t>(ayar.grup)) {
            const std::size_t son = (std::min)(sira.size(), bas + static_cast<std::size_t>(ayar.grup));
            Param<float> gr;
            for (std::size_t i = bas; i < son; ++i) Geri(p, egitim[sira[i]], gr);
            const float n = static_cast<float>(son - bas);
            for (int k = 0; k < PARAMETRE; ++k) {
                hiz.v[k] = ayar.momentum * hiz.v[k] - ayar.ogrenme * (gr.v[k] / n + ayar.kucultme * p.v[k]);
                p.v[k] += hiz.v[k];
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
        for (std::int8_t& x : o.oz) x = static_cast<std::int8_t>(r.tam(128));
        o.etiket = static_cast<std::uint8_t>(r.tam(2));
        double x[G], h[H];
        Ileri(p, o.oz, x, h);
        bool sinirda = false;   // ReLU'nun 0 noktasina yakin ornek atlanir
        for (int j = 0; j < H; ++j) {
            double a = p.b1(j);
            for (int i = 0; i < G; ++i) a += x[i] * p.W1(i, j);
            sinirda = sinirda || std::fabs(a) < 1e-3;
        }
        if (sinirda) continue;
        Param<double> g;
        Geri(p, o, g);
        for (int k = 0; k < PARAMETRE; ++k) {
            const double eps = 1e-5, eski = p.v[k];
            p.v[k] = eski + eps;
            const double ust = KayipZ(Ileri(p, o.oz, x, h), o.etiket);
            p.v[k] = eski - eps;
            const double alt = KayipZ(Ileri(p, o.oz, x, h), o.etiket);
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
    for (float w : m.W2) e2 = (std::max)(e2, std::fabs(w));
    Param<float> p = Al<float>(m);
    float x[G], h[H];
    for (const Ornek& o : olcek) {
        Ileri(p, o.oz, x, h);
        for (float v : h) eh = (std::max)(eh, v);
    }
    if (!(e1 > 0.0f) || !(e2 > 0.0f) || !(eh > 0.0f) || !std::isfinite(e1 + e2 + eh)) return false;
    const double sx = 1.0 / 127.0, s1 = e1 / 127.0, s2 = e2 / 127.0, sh = eh / 127.0;
    const auto yuv = [](double v) { return std::floor(v + 0.5); };
    for (int i = 0; i < G; ++i) for (int j = 0; j < H; ++j) m.w1[i][j] = static_cast<std::int8_t>(yuv(m.W1[i][j] / s1));
    for (int j = 0; j < H; ++j) {
        m.w2[j] = static_cast<std::int8_t>(yuv(m.W2[j] / s2));
        const double q = yuv(m.b1[j] / (sx * s1));
        if (std::fabs(q) > 1e9) return false;
        m.q1[j] = static_cast<std::int32_t>(q);
    }
    const double q2 = yuv(m.b2 / (sh * s2));
    if (std::fabs(q2) > 1e9) return false;
    m.q2 = static_cast<std::int32_t>(q2);
    return Olcekle(sx * s1 / sh, m.carpan[0], m.kaydirma[0]) && Olcekle(sh * s2 * 16.0, m.carpan[1], m.kaydirma[1]);
}

bool ModelKabul(const UyumModeli& mevcut, const UyumModeli& aday, const std::vector<Ornek>& v, double& eski, double& yeni) {
    eski = AgKayip(mevcut, v);
    yeni = AgKayip(aday, v);
    return !v.empty() && std::isfinite(yeni) && yeni < eski && aday.carpan[0] > 0 && aday.carpan[1] > 0;
}

bool AgPuanla(const UyumModeli& m, const std::int8_t* oz, int n, std::int32_t* z, std::uint8_t* puan,
              kda_s::SistolikDizi& dizi, kda_s::Olcum* olcum) {
    if (n < 1 || n > MAKS_ADAY) return false;
    std::int32_t a[MAKS_ADAY * H];
    std::int8_t h[MAKS_ADAY * H];
    kda_s::IsAlanlari is;
    is.yigin = n; is.giris = G; is.cikis = H;
    if (dizi.calistir(kda_s::IsPaketle(is), oz, &m.w1[0][0], m.q1, a) != kda_s::Hata::YOK) return false;
    kda_s::Olcum t = dizi.olcum();
    for (int i = 0; i < n * H; ++i) h[i] = GizliOlcek(m, a[i]);
    is.katman = 1; is.giris = H; is.cikis = 1;
    if (dizi.calistir(kda_s::IsPaketle(is), h, m.w2, &m.q2, z) != kda_s::Hata::YOK) return false;
    for (int i = 0; i < n; ++i) puan[i] = SigmoidTablo(m, z[i]);
    if (olcum != nullptr) {
        const kda_s::Olcum& o = dizi.olcum();
        t.cevrim += o.cevrim; t.karo += o.karo;
        t.yuklemeCevrimi += o.yuklemeCevrimi; t.yararliCarpTopla += o.yararliCarpTopla;
        *olcum = t;
    }
    return true;
}

void AgPuanla_ASM(const UyumModeli& m, const std::int8_t* oz, int n, std::int32_t* z, std::uint8_t* puan) {
    for (int b = 0; b < n; ++b) {
        std::int8_t h[H];
        for (int j = 0; j < H; ++j) {
            std::int8_t w[G];
            for (int i = 0; i < G; ++i) w[i] = m.w1[i][j];
            h[j] = GizliOlcek(m, asm_cekirdek::NoronTopla_ASM(oz + b * G, w, G, m.q1[j]));
        }
        z[b] = asm_cekirdek::NoronTopla_ASM(h, m.w2, H, m.q2);
        puan[b] = SigmoidTablo(m, z[b]);
    }
}

} // namespace kampus::yz
