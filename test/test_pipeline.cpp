#include "kda32/isa.h"
#include "kda32/islemci.h"
#include "kda32/boru_hatti.h"

#include <cstdio>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <random>
#include <sstream>
#include <string>
#include <vector>

namespace {

using kda32::BoruHattiSonuc;
using kda32::BoruHattiSimulatoru;
using kda32::Kda32Komut;
using kda32::Op;
using kda32::TekCevrimIslemci;

std::vector<std::uint32_t> R(Op op, std::uint8_t rd, std::uint8_t rs1, std::uint8_t rs2) {
    return {kda32::KodlaR(op, rd, rs1, rs2)};
}

std::vector<std::uint32_t> I(Op op, std::uint8_t rd, std::uint8_t rs1, std::int32_t imm) {
    return {kda32::KodlaI(op, rd, rs1, imm)};
}

void Ekle(std::vector<std::uint32_t>& p, Op op, std::uint8_t rd,
          std::uint8_t rs1, std::uint8_t rs2) {
    p.push_back(kda32::KodlaR(op, rd, rs1, rs2));
}

void EkleI(std::vector<std::uint32_t>& p, Op op, std::uint8_t rd,
           std::uint8_t rs1, std::int32_t imm) {
    p.push_back(kda32::KodlaI(op, rd, rs1, imm));
}

void Halt(std::vector<std::uint32_t>& p) {
    p.push_back(kda32::KodlaR(Op::HALT, 0u, 0u, 0u));
}

bool Karsilastir(const std::vector<std::uint32_t>& p, bool forwarding,
                 BoruHattiSonuc* sonucOut = nullptr) {
    BoruHattiSimulatoru boru;
    const BoruHattiSonuc sonuc = boru.Calistir(p, forwarding);
    TekCevrimIslemci referans;
    const bool calisti = referans.Calistir(p);
    if (sonucOut != nullptr) {
        *sonucOut = sonuc;
    }
    return calisti && sonuc.durdu && BoruHattiSimulatoru::BoruHattiAyniMi(sonuc, referans);
}

bool TestToplamaDongusu() {
    std::vector<std::uint32_t> p;
    EkleI(p, Op::ADDI, 1u, 0u, 1);
    EkleI(p, Op::ADDI, 2u, 0u, 0);
    EkleI(p, Op::ADDI, 3u, 0u, 6);
    Ekle(p, Op::ADD, 2u, 2u, 1u);
    EkleI(p, Op::ADDI, 1u, 1u, 1);
    EkleI(p, Op::BNE, 1u, 3u, -3);
    Halt(p);

    for (bool forwarding : {false, true}) {
        BoruHattiSonuc sonuc;
        if (!Karsilastir(p, forwarding, &sonuc) || sonuc.R[2] != 15u ||
            sonuc.iptalSayisi == 0u) {
            return false;
        }
    }
    return true;
}

bool TestReferansZincir() {
    std::vector<std::uint32_t> p;
    EkleI(p, Op::ADDI, 1u, 0u, 5);
    Ekle(p, Op::ADD, 2u, 1u, 1u);
    EkleI(p, Op::ADDI, 3u, 0u, 7);
    Ekle(p, Op::ADD, 4u, 3u, 3u);
    EkleI(p, Op::ADDI, 5u, 0u, 9);
    Ekle(p, Op::ADD, 6u, 5u, 5u);
    Halt(p);

    BoruHattiSonuc kapali;
    BoruHattiSonuc acik;
    if (!Karsilastir(p, false, &kapali) || !Karsilastir(p, true, &acik)) {
        return false;
    }
    return kapali.tamamlananKomut == 6u && kapali.beklemeSayisi == 6u &&
           kapali.toplamCevrim == 16u && acik.tamamlananKomut == 6u &&
           acik.beklemeSayisi == 0u && acik.toplamCevrim == 10u &&
           acik.forwardingSayisi >= 3u && !acik.forwardingGunlugu.empty();
}

bool TestLoadUse() {
    std::vector<std::uint32_t> p1;
    EkleI(p1, Op::ADDI, 1u, 0u, 0);
    EkleI(p1, Op::ADDI, 2u, 0u, 42);
    EkleI(p1, Op::SW, 2u, 1u, 0);
    EkleI(p1, Op::LW, 3u, 1u, 0);
    Ekle(p1, Op::ADD, 4u, 3u, 2u);
    EkleI(p1, Op::ADDI, 5u, 0u, 9);
    Halt(p1);

    BoruHattiSonuc s1;
    if (!Karsilastir(p1, true, &s1) || s1.beklemeSayisi != 1u ||
        s1.toplamCevrim != 11u || s1.R[4] != 84u) {
        return false;
    }

    std::vector<std::uint32_t> p2;
    EkleI(p2, Op::ADDI, 1u, 0u, 0);
    EkleI(p2, Op::ADDI, 2u, 0u, 42);
    EkleI(p2, Op::SW, 2u, 1u, 0);
    EkleI(p2, Op::LW, 3u, 1u, 0);
    EkleI(p2, Op::ADDI, 5u, 0u, 9);
    Ekle(p2, Op::ADD, 4u, 3u, 2u);
    Halt(p2);

    BoruHattiSonuc s2;
    return Karsilastir(p2, true, &s2) && s2.beklemeSayisi == 0u &&
           s2.toplamCevrim == 10u && s2.R[4] == 84u;
}

bool TestOzelKomutlar() {
    std::vector<std::uint32_t> p;
    EkleI(p, Op::ADDI, 1u, 0u, 0x3C2D);
    EkleI(p, Op::ADDI, 2u, 0u, 0x0605);
    Ekle(p, Op::PAKETLE, 6u, 1u, 2u);    // R6 = 0x3C2D0605 (kat=3, acil=12, bina=45, donem=6, bayrak=5)
    EkleI(p, Op::COZ, 7u, 6u, 1);        // R7 = 12 (acil)
    EkleI(p, Op::ADDI, 11u, 0u, 0x0606); // bayrak=6 (B=1, C=1, D=0 -> ESLES=1)
    Ekle(p, Op::PAKETLE, 12u, 1u, 11u);  // R12 = 0x3C2D0606
    Ekle(p, Op::ESLES, 8u, 12u, 0u);     // R8 = 1
    EkleI(p, Op::ADDI, 9u, 0u, 43);
    EkleI(p, Op::SHLI, 9u, 9u, 16);      // destekci bina=43 -> |45-43|=2
    Ekle(p, Op::ONCELIK, 10u, 6u, 9u);   // R10 = 12*10 + 0 - 2 = 118
    Halt(p);

    for (bool forwarding : {false, true}) {
        BoruHattiSonuc sonuc;
        if (!Karsilastir(p, forwarding, &sonuc) ||
            sonuc.R[6] != 0x3C2D0605u || sonuc.R[7] != 12u ||
            sonuc.R[8] != 1u || sonuc.R[10] != 118u) {
            return false;
        }
    }
    return true;
}

bool TestStoreVeDallanma() {
    std::vector<std::uint32_t> p;
    EkleI(p, Op::ADDI, 1u, 0u, 17);
    EkleI(p, Op::SW, 1u, 0u, 0);
    EkleI(p, Op::LW, 2u, 0u, 0);
    EkleI(p, Op::BEQ, 1u, 2u, 2);
    EkleI(p, Op::ADDI, 3u, 0u, 99);
    EkleI(p, Op::BNE, 1u, 2u, 2);
    EkleI(p, Op::ADDI, 4u, 0u, 33);
    Halt(p);

    return Karsilastir(p, false) && Karsilastir(p, true);
}

std::vector<std::uint32_t> RastgeleProgram(std::mt19937& rng, int uzunluk) {
    std::vector<std::uint32_t> p;
    std::uniform_int_distribution<int> opSec(0, 9);
    std::uniform_int_distribution<int> yazmacSec(1, 6);
    std::uniform_int_distribution<int> degerSec(0, 31);
    std::uniform_int_distribution<int> bellekSec(0, 7);

    for (int i = 0; i < uzunluk; ++i) {
        const int secim = opSec(rng);
        const std::uint8_t rd = static_cast<std::uint8_t>(yazmacSec(rng));
        const std::uint8_t rs1 = static_cast<std::uint8_t>(yazmacSec(rng));
        const std::uint8_t rs2 = static_cast<std::uint8_t>(yazmacSec(rng));
        switch (secim) {
            case 0:
                EkleI(p, Op::ADDI, rd, rs1, degerSec(rng));
                break;
            case 1: Ekle(p, Op::ADD, rd, rs1, rs2); break;
            case 2: Ekle(p, Op::SUB, rd, rs1, rs2); break;
            case 3: Ekle(p, Op::AND, rd, rs1, rs2); break;
            case 4: Ekle(p, Op::OR, rd, rs1, rs2); break;
            case 5: Ekle(p, Op::XOR, rd, rs1, rs2); break;
            case 6:
                EkleI(p, Op::SHLI, rd, rs1, degerSec(rng) % 32);
                break;
            case 7:
                EkleI(p, Op::SHRI, rd, rs1, degerSec(rng) % 32);
                break;
            case 8:
                EkleI(p, Op::SW, rs1, 0u, bellekSec(rng));
                break;
            default:
                EkleI(p, Op::LW, rd, 0u, bellekSec(rng));
                break;
        }
    }
    Halt(p);
    return p;
}

bool TestRastgeleGolden() {
    std::mt19937 rng(20261222u);
    std::uniform_int_distribution<int> uzunlukSec(12, 20);
    for (int i = 0; i < 20; ++i) {
        const std::vector<std::uint32_t> p = RastgeleProgram(rng, uzunlukSec(rng));
        if (!Karsilastir(p, false) || !Karsilastir(p, true)) {
            return false;
        }
    }
    return true;
}

bool TestTabloAdimCsv() {
    std::vector<std::uint32_t> p;
    EkleI(p, Op::ADDI, 1u, 0u, 8);
    EkleI(p, Op::ADDI, 2u, 1u, 4);
    Ekle(p, Op::ADD, 3u, 1u, 2u);
    Halt(p);

    BoruHattiSimulatoru boru;
    const BoruHattiSonuc sonuc = boru.Calistir(p, true);
    const std::string zaman = BoruHattiSimulatoru::ZamanUzayTablosu(sonuc, 8u);
    const std::string cpi = BoruHattiSimulatoru::DortSenaryoCpiTablosu(p, p);
    if (zaman.empty() || cpi.empty()) {
        return false;
    }

    std::istringstream giris("\nc\n");
    std::ostringstream cikis;
    const BoruHattiSonuc adimli = boru.AdimAdimCalistir(p, true, giris, cikis);
    if (!adimli.durdu || !BoruHattiSimulatoru::BoruHattiAyniMi(adimli, *([]() {
            static TekCevrimIslemci ref;
            return &ref;
        })())) {
        TekCevrimIslemci ref;
        if (!ref.Calistir(p) || !BoruHattiSimulatoru::BoruHattiAyniMi(adimli, ref)) {
            return false;
        }
    }

    const std::string yol = "build/test_pipeline_trace.csv";
    if (!BoruHattiSimulatoru::CsvDisaAktar(sonuc, yol)) {
        return false;
    }
    std::ifstream dosya(yol.c_str());
    if (!dosya) {
        std::remove(yol.c_str());
        return false;
    }
    std::size_t satirSayisi = 0u;
    std::string satir;
    while (std::getline(dosya, satir)) {
        ++satirSayisi;
    }
    dosya.close();
    std::remove(yol.c_str());
    return satirSayisi >= sonuc.zamanUzay.size();
}

} // namespace

int main() {
    if (!TestToplamaDongusu()) {
        std::cerr << "Toplama dongusu testi basarisiz.\n";
        return 1;
    }
    if (!TestReferansZincir()) {
        std::cerr << "Referans zincir testi basarisiz.\n";
        return 1;
    }
    if (!TestLoadUse()) {
        std::cerr << "Load-use testi basarisiz.\n";
        return 1;
    }
    if (!TestOzelKomutlar()) {
        std::cerr << "Ozel komutlar testi basarisiz.\n";
        return 1;
    }
    if (!TestStoreVeDallanma()) {
        std::cerr << "Store ve dallanma testi basarisiz.\n";
        return 1;
    }
    if (!TestRastgeleGolden()) {
        std::cerr << "Rastgele golden testi basarisiz.\n";
        return 1;
    }
    if (!TestTabloAdimCsv()) {
        std::cerr << "Tablo, adim adim veya CSV testi basarisiz.\n";
        return 1;
    }
    return 0;
}
