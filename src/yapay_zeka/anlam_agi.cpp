#include "anlam_agi.h"

#include <algorithm>
#include <cmath>
#include <cstring>

#include "../asm_cekirdek/noron_asm.h"

namespace kampus::yz {
namespace {
constexpr int PARCA = kda_s::MAKS_GIRIS;                   // bir iste en cok 64 girdi
static_assert(ANLAM_GIRIS % PARCA == 0 && ANLAM_GIZLI % kda_s::BOYUT == 0, "KDA-S is bolumu");

std::uint32_t Karma(const char* p, std::size_t n, std::uint32_t tur) {   // FNV-1a
    std::uint32_t h = 2166136261u ^ (tur * 16777619u);
    for (std::size_t i = 0u; i < n; ++i) h = (h ^ static_cast<unsigned char>(p[i])) * 16777619u;
    return (h ^ (h >> 15)) % static_cast<std::uint32_t>(ANLAM_GIRIS);
}
// Kural oyu (dogal logaritma olceginde): kelime bulunduysa / bulunmadiysa. olcum_anlam capraz ile, agin gormedigi cumlelerde secildi.
constexpr double KURAL_OYU[3][2] = {{1.75, 0.5}, {2.25, 2.75}, {0.5, 3.0}};

std::int8_t GizliDeger(const AnlamModeli& m, std::int32_t a) {
    const std::int64_t v = (static_cast<std::int64_t>(a) * m.carpan + (std::int64_t{1} << (m.kaydirma - 1))) >> m.kaydirma;
    return static_cast<std::int8_t>(v < 0 ? 0 : (v > 127 ? 127 : v));
}
} // namespace

std::string MetinSade(const std::string& s) {
    static const std::pair<const char*, char> H[] = {{"ç", 'c'}, {"Ç", 'c'}, {"ğ", 'g'}, {"Ğ", 'g'}, {"ı", 'i'}, {"İ", 'i'}, {"ö", 'o'}, {"Ö", 'o'}, {"ş", 's'}, {"Ş", 's'}, {"ü", 'u'}, {"Ü", 'u'}, {"â", 'a'}, {"î", 'i'}, {"û", 'u'}};
    std::string r;
    for (std::size_t i = 0u; i < s.size();) {
        char c = s[i];
        std::size_t uz = 1u;
        for (const auto& h : H) if (s.compare(i, 2u, h.first) == 0) { c = h.second; uz = 2u; }
        i += uz;
        if (c == '\'') continue;                           // yemekhane'de -> yemekhanede
        if (c >= 'A' && c <= 'Z') c = static_cast<char>(c + 32);
        if (!((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9'))) c = ' ';
        if (c == ' ' && (r.empty() || r.back() == ' ')) continue;
        r += c;
    }
    while (!r.empty() && r.back() == ' ') r.pop_back();
    return r;
}

int MetinOznitelik(const std::string& utf8, std::int8_t (&x)[ANLAM_GIRIS]) {
    std::memset(x, 0, sizeof(x));
    const std::string s = MetinSade(utf8);
    std::vector<std::string> k;
    for (std::size_t i = 0u; i < s.size();) {
        const std::size_t j = (std::min)(s.find(' ', i), s.size());
        k.push_back(s.substr(i, j - i));
        i = j + 1u;
    }
    const auto koy = [&x](const std::string& p, std::uint32_t tur) { x[Karma(p.data(), p.size(), tur)] = 1; };
    for (std::size_t i = 0u; i < k.size(); ++i) {
        koy(k[i], 1u);
        if (i + 1u < k.size()) koy(k[i] + ' ' + k[i + 1u], 2u);
        const std::string d = '<' + k[i] + '>';
        for (std::size_t j = 0u; j + 3u <= d.size(); ++j) koy(d.substr(j, 3u), 3u);
        for (std::size_t j = 0u; j + 5u <= d.size(); ++j) koy(d.substr(j, 5u), 5u);
    }
    const int n = static_cast<int>(std::count(x, x + ANLAM_GIRIS, std::int8_t{1}));
    if (n == 0) return 0;
    const auto deger = static_cast<std::int8_t>((std::min)(127.0, std::floor(400.0 / std::sqrt(static_cast<double>(n)) + 0.5)));
    for (std::int8_t& v : x) v = static_cast<std::int8_t>(v * deger);      // uzun ve kisa cumle benzer buyuklukte olsun
    return n;
}

void AnlamPuanla(const AnlamModeli& m, const std::int8_t* x, std::int32_t (&z)[ANLAM_CIKTI], kda_s::SistolikDizi& dizi, kda_s::Olcum* olcum) {
    constexpr int B = kda_s::BOYUT;
    std::int8_t w[PARCA * B], h[ANLAM_GIZLI];
    std::int32_t a[ANLAM_GIZLI] = {}, y[B];
    kda_s::Olcum t;
    kda_s::IsAlanlari is;
    is.ag = 1; is.yigin = 1;
    const auto ekle = [&] { const kda_s::Olcum& o = dizi.olcum(); t.cevrim += o.cevrim; t.karo += o.karo; t.yuklemeCevrimi += o.yuklemeCevrimi; t.yararliCarpTopla += o.yararliCarpTopla; };
    // Gizli katman: 64 girdi x 8 noronluk isler; ayni noronun parca toplamlari x86'da birlestirilir.
    is.giris = PARCA; is.cikis = B;
    for (int p = 0; p < ANLAM_GIRIS; p += PARCA) for (int g = 0; g < ANLAM_GIZLI; g += B) {
        for (int i = 0; i < PARCA; ++i) std::copy(m.w1[p + i] + g, m.w1[p + i] + g + B, w + i * B);
        dizi.calistir(kda_s::IsPaketle(is), x + p, w, p == 0 ? m.q1 + g : nullptr, y);
        ekle();
        for (int j = 0; j < B; ++j) a[g + j] += y[j];
    }
    for (int j = 0; j < ANLAM_GIZLI; ++j) h[j] = GizliDeger(m, a[j]);
    is.katman = 1; is.giris = ANLAM_GIZLI;
    for (int g = 0; g < ANLAM_CIKTI; g += B) {
        is.cikis = (std::min)(B, ANLAM_CIKTI - g);
        for (int i = 0; i < ANLAM_GIZLI; ++i) std::copy(m.w2[i] + g, m.w2[i] + g + is.cikis, w + i * is.cikis);
        dizi.calistir(kda_s::IsPaketle(is), h, w, m.q2 + g, z + g);
        ekle();
    }
    if (olcum != nullptr) *olcum = t;
}

void AnlamPuanla_ASM(const AnlamModeli& m, const std::int8_t* x, std::int32_t (&z)[ANLAM_CIKTI]) {
    std::int8_t w[ANLAM_GIRIS], h[ANLAM_GIZLI];
    for (int j = 0; j < ANLAM_GIZLI; ++j) {
        for (int i = 0; i < ANLAM_GIRIS; ++i) w[i] = m.w1[i][j];
        h[j] = GizliDeger(m, asm_cekirdek::NoronTopla_ASM(x, w, ANLAM_GIRIS, m.q1[j]));
    }
    for (int c = 0; c < ANLAM_CIKTI; ++c) {
        for (int j = 0; j < ANLAM_GIZLI; ++j) w[j] = m.w2[j][c];
        z[c] = asm_cekirdek::NoronTopla_ASM(h, w, ANLAM_GIZLI, m.q2[c]);
    }
}

bool AnlamCikar(const AnlamModeli& m, const std::string& utf8, Anlam& r, kda_s::SistolikDizi& dizi, bool kuralli) {
    std::int8_t x[ANLAM_GIRIS];
    r = Anlam{};
    if (MetinSade(utf8).size() < 3u || MetinOznitelik(utf8, x) == 0) return false;
    std::int32_t z[ANLAM_CIKTI];
    AnlamPuanla(m, x, z, dizi, &r.olcum);
    const AnlamKural k = AnlamKuralBul(utf8);
    int* hedef[3] = {&r.kategori, &r.aciliyet, &r.bina};
    for (int b = 0; b < 3; ++b) {
        const std::int32_t* bas = z + ANLAM_BAS[b];
        const int n = ANLAM_BAS[b + 1] - ANLAM_BAS[b];
        double v[ANLAM_BINA], t = 0.0;
        for (int i = 0; i < n; ++i) v[i] = static_cast<double>(bas[i]) * m.zOlcek + (kuralli && k.tahmin[b] == i ? KURAL_OYU[b][k.bulundu[b] ? 0 : 1] : 0.0);
        const int en = static_cast<int>(std::max_element(v, v + n) - v);
        for (int i = 0; i < n; ++i) t += std::exp(v[i] - v[en]);
        *hedef[b] = en;
        r.guven[b] = static_cast<int>(100.0 / t);
    }
    return true;
}

int AciliyetPuani(int s) { static const int P[ANLAM_ACILIYET] = {3, 7, 11, 14}; return P[(std::max)(0, (std::min)(s, ANLAM_ACILIYET - 1))]; }

} // namespace kampus::yz
