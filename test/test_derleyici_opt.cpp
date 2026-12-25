#include <cstdint>
#include <iostream>
#include <random>
#include <string>
#include <vector>

#include "../src/kda32/cevirici.h"
#include "../src/kda32/hazard_opt.h"
#include "../src/kda32/isa.h"
#include "../src/kda32/islemci.h"

namespace {

int g_gecen = 0;
int g_kalan = 0;

void kontrol(bool kosul, const char* aciklama, int satir) {
    if (kosul) {
        ++g_gecen;
    } else {
        ++g_kalan;
        std::cerr << "[HATA] satir " << satir << ": " << aciklama << '\n';
    }
}

#define KONTROL(kosul, aciklama) kontrol((kosul), (aciklama), __LINE__)

void testDortKomutHazard() {
    using namespace kda32;

    const std::vector<std::uint32_t> prog = {
        KodlaI(Op::ADDI, 1, 0, 5),
        KodlaI(Op::ADDI, 2, 0, 7),
        KodlaR(Op::ADD,  3, 1, 2),
        KodlaR(Op::SUB,  4, 3, 1),
        KodlaJ(Op::HALT, 0)
    };

    const HazardRaporu r = HazardAnalizEt(prog, false);
    KONTROL(r.isKomutSayisi == 4, "4 is komutu sayilmali (HALT haric)");
    KONTROL(r.rawSayisi == 3, "4 komutluk ornekte tam 3 RAW olmali");
    KONTROL(r.yapisalSayisi == 0, "Yapisal tehlike 0 olmali");
    KONTROL(r.toplamBekleme == 4, "4 komutluk ornekte toplam bekleme 4 olmali");
    KONTROL(r.tahminiCevrim == 12, "4 komutluk ornekte tahmini cevrim 12 olmali");
}

void testAltiKomutZincir() {
    using namespace kda32;

    // 6 komutluk referans zincir (ADDI R1; ADD R2; ADDI R3; ADD R4; ADDI R5; ADD R6; HALT)
    const std::vector<std::uint32_t> prog = {
        KodlaI(Op::ADDI, 1, 0, 5),
        KodlaR(Op::ADD,  2, 1, 1),
        KodlaI(Op::ADDI, 3, 0, 7),
        KodlaR(Op::ADD,  4, 3, 3),
        KodlaI(Op::ADDI, 5, 0, 9),
        KodlaR(Op::ADD,  6, 5, 5),
        KodlaJ(Op::HALT, 0)
    };
    const HazardRaporu rOnce = HazardAnalizEt(prog, false);
    KONTROL(rOnce.isKomutSayisi == 6, "6 komutluk zincirde N=6 olmali");
    KONTROL(rOnce.toplamBekleme == 6, "Optimizasyon oncesi bekleme 6 olmali");
    KONTROL(rOnce.tahminiCevrim == 16, "Optimizasyon oncesi cevrim 16 olmali");

    const std::vector<std::uint32_t> opt = OptimizeEt(prog, false);
    const HazardRaporu rSonra = HazardAnalizEt(opt, false);
    KONTROL(rSonra.toplamBekleme == 0, "Optimizasyon sonrasi bekleme 0 olmali");
    KONTROL(rSonra.tahminiCevrim == 10, "Optimizasyon sonrasi cevrim 10 olmali");

    TekCevrimIslemci cpuOnce;
    TekCevrimIslemci cpuSonra;
    KONTROL(cpuOnce.Calistir(prog), "Orijinal 6 komutluk zincir calismali");
    KONTROL(cpuSonra.Calistir(opt), "Optimize 6 komutluk zincir calismali");
    KONTROL(TekCevrimIslemci::AyniMi(cpuOnce, cpuSonra),
            "6 komutluk zincirde orijinal ve optimize sonuc birebir ayni olmali");

    // cevirici.h icindeki AltiKomutZincirProgrami (LW load-use dahil) testi
    const std::vector<std::uint32_t> cevProg = AltiKomutZincirProgrami();
    const std::vector<std::uint32_t> cevOpt = OptimizeEt(cevProg, false);
    const HazardRaporu cevFwdOnce = HazardAnalizEt(cevProg, true);
    const HazardRaporu cevFwdSonra = HazardAnalizEt(cevOpt, true);
    KONTROL(cevFwdOnce.tahminiCevrim == 11 && cevFwdSonra.tahminiCevrim == 10,
            "AltiKomutZincirProgrami forwarding=1'de 11 -> 10 cevrim olmali");
    TekCevrimIslemci cpuCevOnce;
    TekCevrimIslemci cpuCevSonra;
    KONTROL(cpuCevOnce.Calistir(cevProg) && cpuCevSonra.Calistir(cevOpt) &&
                TekCevrimIslemci::AyniMi(cpuCevOnce, cpuCevSonra),
            "AltiKomutZincirProgrami orijinal == optimize");
}

void testLoadUseOptimizasyonu() {
    using namespace kda32;

    // ADDI / SW / LW / ADD (load-use) + bagimsiz ADDI'lar
    const std::vector<std::uint32_t> prog = {
        KodlaI(Op::ADDI, 1, 0, 42),
        KodlaI(Op::SW,   1, 0, 0),
        KodlaI(Op::LW,   2, 0, 0),
        KodlaR(Op::ADD,  3, 2, 1),
        KodlaI(Op::ADDI, 4, 0, 10),
        KodlaI(Op::ADDI, 5, 0, 20),
        KodlaJ(Op::HALT, 0)
    };

    const HazardRaporu rOnce = HazardAnalizEt(prog, true);
    KONTROL(rOnce.toplamBekleme == 1, "Load-use oncesi forwarding=1 bekleme 1 olmali");
    KONTROL(rOnce.tahminiCevrim == 11, "Load-use oncesi forwarding=1 cevrim 11 olmali");

    const std::vector<std::uint32_t> opt = OptimizeEt(prog, false);
    const HazardRaporu rSonra = HazardAnalizEt(opt, true);
    KONTROL(rSonra.toplamBekleme == 0, "Load-use sonrasi forwarding=1 bekleme 0 olmali");
    KONTROL(rSonra.tahminiCevrim == 10, "Load-use sonrasi forwarding=1 cevrim 10 olmali");

    TekCevrimIslemci cpuOnce;
    TekCevrimIslemci cpuSonra;
    KONTROL(cpuOnce.Calistir(prog), "Orijinal load-use programi calismali");
    KONTROL(cpuSonra.Calistir(opt), "Optimize load-use programi calismali");
    KONTROL(TekCevrimIslemci::AyniMi(cpuOnce, cpuSonra),
            "Load-use optimizasyonu sonrasi yazmac ve bellek birebir ayni olmali");
}

void testDallanmaliDongu() {
    using namespace kda32;

    // 1..5 toplama dongusu: R1=sayac (1..5), R2=toplam (15), R3=6 (ust sinir)
    const std::vector<std::uint32_t> prog = {
        KodlaI(Op::ADDI, 1, 0, 1),   // 0: R1 = 1
        KodlaI(Op::ADDI, 2, 0, 0),   // 1: R2 = 0
        KodlaI(Op::ADDI, 3, 0, 6),   // 2: R3 = 6
        KodlaI(Op::BEQ,  1, 3, 3),   // 3: R1 == 6 -> 3+1+3 = 7 (HALT)
        KodlaR(Op::ADD,  2, 2, 1),   // 4: R2 += R1
        KodlaI(Op::ADDI, 1, 1, 1),   // 5: R1 += 1
        KodlaJ(Op::J,    3),         // 6: dongu basi (3)
        KodlaJ(Op::HALT, 0)          // 7: HALT
    };

    const HazardRaporu r = HazardAnalizEt(prog, false);
    KONTROL(r.dallanmaIceriyor, "Dongu programi dallanma icermeli");
    KONTROL(r.kontrolSayisi == 2, "BEQ ve J icin 2 kontrol tehlikesi raporlanmali");

    const std::vector<std::uint32_t> opt = OptimizeEt(prog, true); // dallanmali -> olu yazma pasif
    KONTROL(opt.size() == prog.size(), "Dallanmali programda komut sayisi korunmali");

    TekCevrimIslemci cpuOnce;
    TekCevrimIslemci cpuSonra;
    KONTROL(cpuOnce.Calistir(prog), "Orijinal dongu calismali");
    KONTROL(cpuSonra.Calistir(opt), "Optimize dongu calismali");
    KONTROL(cpuOnce.R[2] == 15u, "Orijinal dongude R2 = 15 olmali");
    KONTROL(cpuSonra.R[2] == 15u, "Optimize dongude R2 = 15 olmali");
    KONTROL(TekCevrimIslemci::AyniMi(cpuOnce, cpuSonra),
            "Dallanmali dongu optimizasyonda bozulmamali");
}

void testOluYazmaTemizligi() {
    using namespace kda32;

    const std::vector<std::uint32_t> prog = {
        KodlaI(Op::ADDI, 1, 0, 100), // olu yazma (R1 okunmadan asagida eziliyor)
        KodlaI(Op::ADDI, 2, 0, 7),
        KodlaI(Op::ADDI, 1, 0, 5),   // R1 gercek deger
        KodlaR(Op::ADD,  3, 1, 2),   // R3 = 12
        KodlaJ(Op::HALT, 0)
    };

    const std::vector<std::uint32_t> opt = OptimizeEt(prog, true);
    KONTROL(opt.size() == prog.size() - 1u, "1 olu yazma komutu temizlenmeli");

    TekCevrimIslemci cpuOnce;
    TekCevrimIslemci cpuSonra;
    KONTROL(cpuOnce.Calistir(prog), "Orijinal olu-yazmali program calismali");
    KONTROL(cpuSonra.Calistir(opt), "Olu yazma temizlenmis program calismali");
    KONTROL(TekCevrimIslemci::AyniMi(cpuOnce, cpuSonra),
            "Olu yazma temizligi sonrasi sonuc birebir ayni olmali");
}

void testYirmiRastgeleProgram() {
    using namespace kda32;

    std::mt19937 rng(20260731u);
    std::uniform_int_distribution<int> uzunlukDist(10, 20);
    std::uniform_int_distribution<int> opDist(0, 7);
    std::uniform_int_distribution<int> regDist(1, 6);
    std::uniform_int_distribution<int> immDist(-32, 64);
    std::uniform_int_distribution<int> shiftDist(0, 4);
    std::uniform_int_distribution<int> adresDist(0, 7);

    for (int p = 0; p < 20; ++p) {
        const int len = uzunlukDist(rng);
        std::vector<std::uint32_t> prog;
        prog.reserve(static_cast<std::size_t>(len + 1));

        for (int i = 0; i < len; ++i) {
            const int tur = opDist(rng);
            const std::uint8_t rd = static_cast<std::uint8_t>(regDist(rng));
            const std::uint8_t rs1 = static_cast<std::uint8_t>(regDist(rng));
            const std::uint8_t rs2 = static_cast<std::uint8_t>(regDist(rng));

            switch (tur) {
                case 0: prog.push_back(KodlaI(Op::ADDI, rd, rs1, immDist(rng))); break;
                case 1: prog.push_back(KodlaR(Op::ADD,  rd, rs1, rs2)); break;
                case 2: prog.push_back(KodlaR(Op::SUB,  rd, rs1, rs2)); break;
                case 3: prog.push_back(KodlaR(Op::AND,  rd, rs1, rs2)); break;
                case 4: prog.push_back(KodlaR(Op::OR,   rd, rs1, rs2)); break;
                case 5: prog.push_back(KodlaI(Op::SHLI, rd, rs1, shiftDist(rng))); break;
                case 6: prog.push_back(KodlaI(Op::SW,   rd, 0, adresDist(rng))); break;
                default: prog.push_back(KodlaI(Op::LW,  rd, 0, adresDist(rng))); break;
            }
        }
        prog.push_back(KodlaJ(Op::HALT, 0));

        const std::vector<std::uint32_t> opt = OptimizeEt(prog, false);
        const std::vector<std::uint32_t> optOlu = OptimizeEt(prog, true);

        TekCevrimIslemci cpuOrijinal;
        TekCevrimIslemci cpuOpt;
        TekCevrimIslemci cpuOptOlu;

        KONTROL(cpuOrijinal.Calistir(prog), "Rastgele orijinal program calismali");
        KONTROL(cpuOpt.Calistir(opt), "Rastgele optimize program calismali");
        KONTROL(cpuOptOlu.Calistir(optOlu), "Rastgele olu-yazma optimize program calismali");
        KONTROL(TekCevrimIslemci::AyniMi(cpuOrijinal, cpuOpt),
                "Rastgele programda orijinal == optimize (AyniMi)");
        KONTROL(TekCevrimIslemci::AyniMi(cpuOrijinal, cpuOptOlu),
                "Rastgele programda orijinal == optimize+oluYazma (AyniMi)");
    }
}

void testKkdCeviriciVeOpt() {
    using namespace kda32;

    const DerlemeSonucu ozel = KkdDerle(OrnekKkdMetni(), false);
    const DerlemeSonucu temel = KkdDerle(OrnekKkdMetni(), true);
    KONTROL(ozel.basarili && temel.basarili, "Ornek .kkd her iki modda derlenmeli");

    const std::vector<std::uint32_t> ozelOpt = OptimizeEt(ozel.program, false);
    const std::vector<std::uint32_t> temelOpt = OptimizeEt(temel.program, false);

    TekCevrimIslemci cpuOzel;
    TekCevrimIslemci cpuOzelOpt;
    TekCevrimIslemci cpuTemel;
    TekCevrimIslemci cpuTemelOpt;

    KONTROL(cpuOzel.Calistir(ozel.program), "Ozel komutlu .kkd calismali");
    KONTROL(cpuOzelOpt.Calistir(ozelOpt), "Optimize ozel komutlu .kkd calismali");
    KONTROL(cpuTemel.Calistir(temel.program), "-ozel_komut_yok .kkd calismali");
    KONTROL(cpuTemelOpt.Calistir(temelOpt), "Optimize -ozel_komut_yok .kkd calismali");

    KONTROL(TekCevrimIslemci::AyniMi(cpuOzel, cpuOzelOpt),
            "Ornek .kkd ozel komutlu orijinal == optimize");
    KONTROL(TekCevrimIslemci::AyniMi(cpuTemel, cpuTemelOpt),
            "Ornek .kkd -ozel_komut_yok orijinal == optimize");

    const int* rS1 = ozel.degiskenTablosu.bul("s1");
    const int* rU1 = ozel.degiskenTablosu.bul("u1");
    const int* rK1 = ozel.degiskenTablosu.bul("k1");
    KONTROL(rS1 != nullptr && cpuOzelOpt.R[*rS1] == 118u,
            "Optimize .kkd sonunda s1 == 118 olmali");
    KONTROL(rU1 != nullptr && cpuOzelOpt.R[*rU1] == 1u,
            "Optimize .kkd sonunda u1 == 1 olmali");
    KONTROL(rK1 != nullptr && cpuOzelOpt.R[*rK1] == 12u,
            "Optimize .kkd sonunda k1 == 12 olmali");
}

} // namespace

int main() {
    testDortKomutHazard();
    testAltiKomutZincir();
    testLoadUseOptimizasyonu();
    testDallanmaliDongu();
    testOluYazmaTemizligi();
    testYirmiRastgeleProgram();
    testKkdCeviriciVeOpt();

    std::cout << "test_derleyici_opt -> Gecen: " << g_gecen
              << ", Kalan: " << g_kalan << '\n';
    return (g_kalan == 0) ? 0 : 1;
}
