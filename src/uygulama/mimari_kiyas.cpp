#include "mimari_kiyas.h"

#include <iomanip>
#include <map>
#include <string>
#include <vector>

#include "../kda32/boru_hatti.h"
#include "../kda32/isa.h"
#include "../kda_s/sistolik.h"
#include "../yapay_zeka/uyum_agi.h"

namespace kampus::uygulama {
namespace {
using kda32::Op;
constexpr int XB = 0, WB = 512, YB = 900;

// Etiketli kucuk cevirici: dallanma uzakliklari ikinci geciste doldurulur.
struct Prog {
    std::vector<std::uint32_t> k;
    std::map<std::string, int> etiket;
    struct Yama { int yer; Op op; std::uint8_t rd, rs; std::string hedef; };
    std::vector<Yama> yama;
    void i(Op op, int rd, int rs, int imm) { k.push_back(kda32::KodlaI(op, static_cast<std::uint8_t>(rd), static_cast<std::uint8_t>(rs), imm)); }
    void r(Op op, int rd, int a, int b) { k.push_back(kda32::KodlaR(op, static_cast<std::uint8_t>(rd), static_cast<std::uint8_t>(a), static_cast<std::uint8_t>(b))); }
    void yer(const char* ad) { etiket[ad] = static_cast<int>(k.size()); }
    void dal(Op op, int rd, int rs, const char* h) { yama.push_back({static_cast<int>(k.size()), op, static_cast<std::uint8_t>(rd), static_cast<std::uint8_t>(rs), h}); k.push_back(0u); }
    void bitir(int fark) { for (const Yama& y : yama) k[static_cast<std::size_t>(y.yer)] = kda32::KodlaI(y.op, y.rd, y.rs, etiket[y.hedef] - y.yer - fark); }
};

// Dallanma hedefinin PC'ye mi PC+1'e mi gore oldugunu islemcinin kendisinden ogrenir.
int DallanmaTabani() {
    std::vector<std::uint32_t> p = {kda32::KodlaI(Op::BEQ, 0u, 0u, 2), kda32::KodlaI(Op::ADDI, 1u, 1u, 1), kda32::KodlaI(Op::ADDI, 1u, 1u, 2),
                                    kda32::KodlaI(Op::ADDI, 1u, 1u, 4), kda32::KodlaJ(Op::HALT, 0u)};
    kda32::TekCevrimIslemci c;
    c.Calistir(p);
    return c.R[1] == 4u ? 1 : 0;
}
} // namespace

KiyasSonucu MimariKiyasla(int B, int G, int C, std::uint32_t tohum) {
    KiyasSonucu s;
    s.yigin = B; s.giris = G; s.cikis = C;
    s.carpTopla = static_cast<std::uint64_t>(B) * static_cast<std::uint64_t>(G) * static_cast<std::uint64_t>(C);
    if (B < 1 || G < 1 || C < 1 || C > 8 || B * G > 512 || G * C > 256 || B * C > 100 || s.carpTopla > 512u) return s;
    yz::Rng r(tohum);
    std::vector<std::int8_t> x(static_cast<std::size_t>(B * G)), w(static_cast<std::size_t>(G * C));
    for (auto& v : x) v = static_cast<std::int8_t>(r.tam(128));          // Uyum Agi girdileri gibi 0..127
    for (auto& v : w) v = static_cast<std::int8_t>(r.tam(255) - 127);
    std::vector<std::int32_t> ref(static_cast<std::size_t>(B * C)), y(ref);
    kda_s::MatrisCarp_CPP(B, G, C, x.data(), w.data(), nullptr, ref.data());
    kda_s::SistolikDizi dizi;
    kda_s::IsAlanlari is;
    is.yigin = B; is.giris = G; is.cikis = C;
    dizi.calistir(kda_s::IsPaketle(is), x.data(), w.data(), nullptr, y.data());
    s.kdasCevrim = dizi.olcum().cevrim;

    // Veriler program tarafindan degil, dogrudan veri bellegine ADDI+SW ile yazilir; bu komutlar sayimdan dusulur.
    Prog p;
    for (int i = 0; i < B * G; ++i) { p.i(Op::ADDI, 1, 0, x[static_cast<std::size_t>(i)]); p.i(Op::SW, 1, 0, XB + i); }
    for (int i = 0; i < G * C; ++i) { p.i(Op::ADDI, 1, 0, w[static_cast<std::size_t>(i)]); p.i(Op::SW, 1, 0, WB + i); }
    std::vector<std::uint32_t> yalnizVeri = p.k;
    yalnizVeri.push_back(kda32::KodlaJ(Op::HALT, 0u));
    p.i(Op::ADDI, 1, 0, XB);            // R1: aday satirinin basi
    p.i(Op::ADDI, 2, 0, B);
    p.i(Op::ADDI, 11, 0, YB);
    p.yer("aday");
    p.i(Op::ADDI, 3, 0, 0);             // R3: cikti
    p.i(Op::ADDI, 12, 0, C);
    p.yer("cikti");
    p.i(Op::ADDI, 7, 0, 0);             // R7: toplam
    p.i(Op::ADDI, 5, 1, 0);
    p.i(Op::ADDI, 6, 3, WB);
    p.i(Op::ADDI, 4, 0, G);
    p.yer("girdi");
    p.i(Op::LW, 8, 5, 0);
    p.i(Op::LW, 9, 6, 0);
    p.dal(Op::BEQ, 8, 0, "carpildi");
    p.yer("bit");
    p.i(Op::ANDI, 10, 8, 1);
    p.i(Op::SHRI, 8, 8, 1);
    p.dal(Op::BEQ, 10, 0, "atla");
    p.r(Op::ADD, 7, 7, 9);
    p.yer("atla");
    p.i(Op::SHLI, 9, 9, 1);
    p.dal(Op::BNE, 8, 0, "bit");
    p.yer("carpildi");
    p.i(Op::ADDI, 5, 5, 1);
    p.i(Op::ADDI, 6, 6, C);
    p.i(Op::ADDI, 4, 4, -1);
    p.dal(Op::BNE, 4, 0, "girdi");
    p.i(Op::SW, 7, 11, 0);
    p.i(Op::ADDI, 11, 11, 1);
    p.i(Op::ADDI, 3, 3, 1);
    p.dal(Op::BNE, 3, 12, "cikti");
    p.i(Op::ADDI, 1, 1, G);
    p.i(Op::ADDI, 2, 2, -1);
    p.dal(Op::BNE, 2, 0, "aday");
    p.k.push_back(kda32::KodlaJ(Op::HALT, 0u));
    p.bitir(DallanmaTabani());

    kda32::BoruHattiSimulatoru sim;
    const auto veri = sim.Calistir(yalnizVeri, true);
    const auto tam = sim.Calistir(p.k, true);
    s.kda32Komut = tam.tamamlananKomut - veri.tamamlananKomut;
    s.kda32Cevrim = tam.toplamCevrim - veri.toplamCevrim;
    s.kda32Bekleme = tam.beklemeSayisi - veri.beklemeSayisi;
    s.kda32Iptal = tam.iptalSayisi - veri.iptalSayisi;
    s.dogru = y == ref && !tam.watchdogTetiklendi;
    for (int i = 0; i < B * C; ++i) s.dogru = s.dogru && static_cast<std::int32_t>(tam.bellek[YB + i]) == ref[static_cast<std::size_t>(i)];
    return s;
}

void MimariKiyasYazdir(std::ostream& os) {
    os << "\n=== Ayni matris isi: KDA-32 (RISC, carpma komutu yok) ve KDA-S (sistolik dizi) ===\n"
       << "Is (aday x girdi x cikti)  carp-topla  KDA-32 komut  KDA-32 cevrim  KDA-S cevrim  Oran   Sonuc\n";
    const int isler[][3] = {{1, 8, 1}, {1, 16, 8}, {4, 8, 8}, {4, 16, 8}};
    for (const auto& i : isler) {
        const KiyasSonucu s = MimariKiyasla(i[0], i[1], i[2], 5u);
        os << std::setw(6) << s.yigin << " x " << std::setw(2) << s.giris << " x " << s.cikis << std::setw(22) << s.carpTopla
           << std::setw(14) << s.kda32Komut << std::setw(15) << s.kda32Cevrim << std::setw(14) << s.kdasCevrim << std::setw(8)
           << std::fixed << std::setprecision(1) << static_cast<double>(s.kda32Cevrim) / static_cast<double>(s.kdasCevrim) << "   "
           << (s.dogru ? "dogru" : "HATALI") << '\n';
    }
    os << "Fark iki nedenden gelir: KDA-32'de donanim carpicisi yoktur ve KDA-S'de 64 PE ayni anda calisir.\n"
          "Degerler benzetim cevrimidir; bilgisayardaki sureyi gostermez.\n";
}

} // namespace kampus::uygulama
