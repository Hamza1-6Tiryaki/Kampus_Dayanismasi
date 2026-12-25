#include "demo_sunum.h"

#include <chrono>
#include <cstdint>
#include <iomanip>
#include <iostream>
#include <limits>
#include <sstream>
#include <string>
#include <vector>

#include "../asm_cekirdek/boole_asm.h"
#include "../asm_cekirdek/mux_sayac_asm.h"
#include "../asm_cekirdek/onbellek_l1.h"
#include "../asm_cekirdek/oncelik_asm.h"
#include "../asm_cekirdek/paket_asm.h"
#include "../kalicilik/kalicilik_bin.h"
#include "../kda32/boru_hatti.h"
#include "../kda32/cevirici.h"
#include "../kda32/hazard_opt.h"
#include "../kda32/isa.h"
#include "../kda32/islemci.h"
#include "../veri_yapilari/agaclar.h"
#include "../veri_yapilari/bagli_listeler.h"
#include "../veri_yapilari/hash_tablosu.h"
#include "../veri_yapilari/kampus_grafi.h"
#include "../veri_yapilari/max_heap.h"
#include "../veri_yapilari/yigin_kuyruk.h"

namespace kampus::uygulama {

namespace {

kampus::veri::KampusGrafi Sekil34GrafiOlustur() {
    // Sekil 3.4: 9 binali (B0..B8) kampus grafi
    // B0 -> B3 merdivenli kisayol 90m (engelsiz=false)
    // B0 -> B4 (120m, engelsiz) -> B3 (140m, engelsiz) = 260m engelsiz rota
    kampus::veri::KampusGrafi g;
    g.kenarEkle(0, 3, 90, false, true);
    g.kenarEkle(0, 4, 120, true, true);
    g.kenarEkle(4, 3, 140, true, true);
    g.kenarEkle(0, 1, 100, true, true);
    g.kenarEkle(1, 2, 110, true, true);
    g.kenarEkle(2, 3, 130, true, true);
    g.kenarEkle(4, 5, 150, true, true);
    g.kenarEkle(5, 6, 160, true, true);
    g.kenarEkle(6, 7, 170, true, true);
    g.kenarEkle(7, 8, 180, true, true);
    g.kenarEkle(3, 8, 220, true, true);
    return g;
}

std::vector<std::uint32_t> AltiKomutRawZincir() {
    return {
        kda32::KodlaI(kda32::Op::ADDI, 1u, 0u, 5),
        kda32::KodlaR(kda32::Op::ADD,  2u, 1u, 1u),
        kda32::KodlaI(kda32::Op::ADDI, 3u, 0u, 7),
        kda32::KodlaR(kda32::Op::ADD,  4u, 3u, 3u),
        kda32::KodlaI(kda32::Op::ADDI, 5u, 0u, 9),
        kda32::KodlaR(kda32::Op::ADD,  6u, 5u, 5u),
        kda32::KodlaR(kda32::Op::HALT, 0u, 0u, 0u)
    };
}

} // namespace

void HazirDemoVerisiYukle(KontrolBirimi& kontrol, std::ostream& os) {
    os << "\n=== Hazir Demo Verisi Yukleniyor ===\n";

    // 12 ogrenci profili (1001..1012)
    for (std::uint32_t i = 0u; i < 12u; ++i) {
        const std::uint32_t ogrNo = 1001u + i;
        const std::uint8_t kat = static_cast<std::uint8_t>((i % 5u) + 1u);
        const std::uint8_t acil = static_cast<std::uint8_t>((i % 12u) + 3u);
        const std::uint8_t bina = static_cast<std::uint8_t>(i % 9u); // B0..B8
        const std::uint8_t donem = static_cast<std::uint8_t>((i % 8u) + 1u);
        const std::uint8_t bayrak = static_cast<std::uint8_t>(
            BAYRAK_A | BAYRAK_B | ((i % 2u == 0u) ? BAYRAK_C : 0u) |
            ((i % 3u == 0u) ? BAYRAK_REFAKAT : 0u));
        const std::uint32_t pkt = asm_cekirdek::Paketle_ASM(kat, acil, bina, donem, bayrak);
        kontrol.ProfilEkleVeyaGuncelle(ogrNo, pkt);
    }

    // 6 ornek talep (5 asamali uygulama boru hattindan gecirilir)
    std::ostringstream sessiz;
    for (std::uint32_t i = 0u; i < 6u; ++i) {
        const std::uint16_t ogrId = static_cast<std::uint16_t>(1001u + i);
        const std::uint32_t pkt = asm_cekirdek::Paketle_ASM(
            static_cast<std::uint8_t>((i % 4u) + 1u),
            static_cast<std::uint8_t>(10u + (i % 5u)),
            static_cast<std::uint8_t>(i),   // B0..B5
            static_cast<std::uint8_t>(i + 2u),
            static_cast<std::uint8_t>(BAYRAK_A | BAYRAK_B | (i == 2u ? BAYRAK_REFAKAT : BAYRAK_C)));
        const std::uint32_t komut = asm_cekirdek::KomutPaketle_ASM(
            static_cast<std::uint8_t>(UygulamaOpcode::TALEP_EKLE),
            ogrId, 0u, static_cast<std::uint8_t>(KaynakDurumu::MUSAIT));
        kontrol.KomutCalistir(komut, pkt, i + 1u, false, sessiz);
    }

    os << "[OK] 12 ogrenci profili, Sekil 3.4 (9 bina B0..B8) ve 6 talep yuklendi.\n";
}

void BesAdimliCanliSunum(KontrolBirimi& kontrol, std::ostream& os) {
    os << "\n======================================================\n"
       << "  5 ADIMLI CANLI SUNUM SENARYOSU (MYM203 + MYM205)\n"
       << "======================================================\n";

    // ADIM 1: 32-bit Paketleme (0x3C2D0605) + Hash & L1 Cache
    os << "\n[ADIM 1] 32-bit Paketleme (x86 __asm) + Hash/L1 On Bellek\n";
    const std::uint32_t pAsm = asm_cekirdek::Paketle_ASM(3, 12, 45, 6, 5);
    const std::uint32_t pCpp = asm_cekirdek::Paketle_CPP(3, 12, 45, 6, 5);
    const PaketVerisi coz = asm_cekirdek::Coz_ASM(pAsm);
    kontrol.ProfilEkleVeyaGuncelle(1001u, pAsm);
    std::uint32_t okunan = 0u;
    bool hit = false;
    kontrol.ProfilBul(1001u, okunan, hit);
    os << "  Paketle_ASM(3,12,45,6,5) = 0x" << std::hex << std::uppercase << pAsm << std::dec
       << " | C++ esit=" << (pAsm == pCpp ? "EVET" : "HAYIR")
       << " | Coz=(" << static_cast<int>(coz.kategori) << "," << static_cast<int>(coz.aciliyet)
       << "," << static_cast<int>(coz.bina) << "," << static_cast<int>(coz.donem)
       << "," << static_cast<int>(coz.bayrak) << ")\n";
    os << "  Hash + L1 Arama (ogr=1001): 0x" << std::hex << std::uppercase << okunan << std::dec
       << " (" << (hit ? "L1 HIT" : "L1 MISS") << ")\n";

    // ADIM 2: Boole 16 durum + Oncelik 118/+30 + Max-Heap + Engelsiz Dijkstra
    os << "\n[ADIM 2] Boole 16 Durum + Oncelik Puani + Max-Heap + Engelsiz Dijkstra\n";
    const bool boole16 = asm_cekirdek::Boole16DurumDogrula();
    const std::int32_t puan118 = asm_cekirdek::OncelikPuani_ASM(12, 3, false, 45, 40);
    const std::int32_t puanRef = asm_cekirdek::OncelikPuani_ASM(12, 3, true, 45, 40);
    veri::MaxHeap mh;
    mh.ekle(puan118, 101u);
    mh.ekle(puanRef, 102u);
    veri::HeapOgesi tepe{};
    mh.cikarMax(tepe);

    const veri::KampusGrafi g34 = Sekil34GrafiOlustur();
    veri::YolSonucu normalYol{}, engelsizYol{};
    g34.dijkstra(0, 3, normalYol, false);
    g34.dijkstra(0, 3, engelsizYol, true);
    os << "  Boole 16/16 ASM==CPP==Ham: " << (boole16 ? "GECTI" : "HATA") << '\n';
    os << "  Oncelik(12,3,ref=0,45,40)=" << puan118 << ", ref=1 -> " << puanRef
       << " (+30) | Max-Heap Tepe: Talep#" << tepe.id << " (" << tepe.oncelik << ")\n";
    os << "  Sekil 3.4 B0->B3 Normal (Dijkstra): " << normalYol.toplamMesafe << "m | Engelsiz (Dijkstra): "
       << engelsizYol.toplamMesafe << "m (B0->B4->B3)\n";

    // ADIM 3: BST vs AVL + L1 Cakisma + Stack Undo
    os << "\n[ADIM 3] 1..100 BST vs AVL + L1 Mod-16 Cakisma + Stack Undo\n";
    veri::BSTAgaci bst;
    veri::AVLAgaci avl;
    for (int i = 1; i <= 100; ++i) {
        bst.ekle(i, static_cast<std::uint32_t>(i));
        avl.ekle(i, static_cast<std::uint32_t>(i));
    }
    asm_cekirdek::L1OnBellek l1Demo;
    l1Demo.Yaz(1001u, 0x1111u);
    std::uint32_t v = 0u;
    const bool h1 = l1Demo.Oku(1001u, v);
    l1Demo.Yaz(1017u, 0x2222u); // 1001 % 16 == 1017 % 16 == 9
    const bool h2 = l1Demo.Oku(1001u, v);
    veri::Yigin<int> undoDemo;
    undoDemo.it(1);
    undoDemo.it(2);
    undoDemo.it(3);
    int cikan = 0;
    undoDemo.cikar(cikan);
    os << "  BST yukseklik=" << bst.yukseklik() << " vs AVL yukseklik=" << avl.yukseklik()
       << " (dengeli=" << (avl.dengeliMi() ? "EVET" : "HAYIR") << ")\n";
    os << "  L1 Cakisma (1001 vs 1017, indeks 9): ilk=" << (h1 ? "HIT" : "MISS")
       << ", cakisma sonrasi=" << (h2 ? "HIT" : "MISS") << " | Stack Undo kalan=" << undoDemo.boyut() << '\n';

    // ADIM 4: .bin Kalicilik
    os << "\n[ADIM 4] Ikili Kalicilik (.bin) Kaydet / Yukle Dogrulamasi\n";
    const std::string demoYol = "veri/sunum_demo.bin";
    const auto kSonuc = kontrol.Kaydet(demoYol);
    const auto ySonuc = kontrol.Yukle(demoYol);
    os << "  Kaydet: " << (kSonuc.basarili() ? "OK" : kSonuc.mesaj)
       << " | Yukle: " << (ySonuc.basarili() ? "OK" : ySonuc.mesaj) << '\n';

    // ADIM 5: KDA-32 ornek.kkd + 6 Komutluk Zincir 4 Senaryolu CPI
    os << "\n[ADIM 5] KDA-32 ornek.kkd + 6 Komutluk Zincir 4 Senaryolu CPI\n";
    const auto der = kda32::KkdDerle(kda32::OrnekKkdMetni(), false);
    kda32::TekCevrimIslemci ref;
    ref.Calistir(der.program);
    const int* rs1 = der.degiskenTablosu.bul("s1");
    const int* ru1 = der.degiskenTablosu.bul("u1");
    const int* rk1 = der.degiskenTablosu.bul("k1");
    os << "  ornek.kkd -> s1=" << (rs1 ? ref.R[*rs1] : 0u)
       << ", u1=" << (ru1 ? ref.R[*ru1] : 0u)
       << ", k1=" << (rk1 ? ref.R[*rk1] : 0u) << '\n';

    const auto zincir = AltiKomutRawZincir();
    const auto optZincir = kda32::OptimizeEt(zincir, false);
    os << kda32::BoruHattiSimulatoru::DortSenaryoCpiTablosu(zincir, optZincir);
}

void MenuDemoVeSunum(KontrolBirimi& kontrol, log::SistemGunlugu& gunluk) {
    bool devam = true;
    while (devam) {
        std::cout << "\n=============================================\n"
                  << "  MENU 10: HAZIR DEMO VE 5 ADIMLI SUNUM\n"
                  << "=============================================\n"
                  << "1. Hazir Demo Verisi Yukle (12 Profil, 9 Bina, 6 Talep)\n"
                  << "2. 5 Adimli Canli Sunum Senaryosunu Calistir\n"
                  << "0. Ana Menuye Don\n"
                  << "---------------------------------------------\n"
                  << "Seciminiz: ";

        std::int32_t sec = -1;
        if (!(std::cin >> sec)) {
            if (std::cin.eof()) {
                break;
            }
            std::cin.clear();
            std::cin.ignore((std::numeric_limits<std::streamsize>::max)(), '\n');
            continue;
        }
        std::cin.ignore((std::numeric_limits<std::streamsize>::max)(), '\n');

        if (sec == 1) {
            HazirDemoVerisiYukle(kontrol, std::cout);
            gunluk.bilgi("Menu 10: Hazir demo verisi yuklendi.");
        } else if (sec == 2) {
            BesAdimliCanliSunum(kontrol, std::cout);
            gunluk.bilgi("Menu 10: 5 adimli canli sunum calistirildi.");
        } else if (sec == 0) {
            devam = false;
        }
    }
}

bool OzDogrulamaVeBenchmark(std::ostream& os) {
    os << "\n======================================================\n"
       << "  MENU 11: 16 MADDELIK OZ-DOGRULAMA VE BENCHMARK\n"
       << "======================================================\n";

    int gecen = 0;
    auto raporla = [&](const char* kod, const char* ad, bool ok) {
        os << (ok ? "[PASS] " : "[FAIL] ") << kod << " - " << ad << '\n';
        if (ok) ++gecen;
    };

    // T-01: Paketleme
    {
        const std::uint32_t p = asm_cekirdek::Paketle_ASM(3, 12, 45, 6, 5);
        const PaketVerisi c = asm_cekirdek::Coz_ASM(p);
        raporla("T-01", "32-bit Paketleme (0x3C2D0605 + Coz_ASM)",
                p == 0x3C2D0605u && c.kategori == 3 && c.aciliyet == 12 &&
                c.bina == 45 && c.donem == 6 && c.bayrak == 5);
    }

    // T-02: Boole 16/16
    raporla("T-02", "Boole EslesmeUygunMu_ASM 16/16 == C++", asm_cekirdek::Boole16DurumDogrula());

    // T-03: Oncelik + 64-bit ADC
    {
        const bool ok =
            asm_cekirdek::OncelikPuani_ASM(12, 3, false, 45, 40) == 118 &&
            asm_cekirdek::OncelikPuani_ASM(12, 3, true, 45, 40) == 148 &&
            asm_cekirdek::OncelikPuani_ASM(1, 0, false, 0, 200) == 0 &&
            asm_cekirdek::ToplamBonus64_ASM(0x00000001FFFFFFFFULL, 0x0000000200000005ULL) ==
                0x0000000400000004ULL;
        raporla("T-03", "OncelikPuani_ASM (118, +30, 0 kirpma, ADD/ADC)", ok);
    }

    // T-04: Opcode 0..6 & 15 red
    {
        bool ok = (asm_cekirdek::OpcodeYonlendir_ASM(15u) == -1);
        for (std::uint8_t op = 0u; op <= 6u; ++op) {
            ok = ok && (asm_cekirdek::OpcodeYonlendir_ASM(op) == static_cast<std::int32_t>(op));
        }
        raporla("T-04", "UygulamaKomutKelimesi Opcode 0..6 & gecersiz 15 red", ok);
    }

    // T-05: L1 Cache mod 16 cakisma (1001 vs 1017)
    {
        asm_cekirdek::L1OnBellek l1;
        std::uint32_t v = 0u;
        l1.Yaz(1001u, 111u);
        const bool h1 = l1.Oku(1001u, v) && v == 111u;
        l1.Yaz(1017u, 222u);
        const bool m1 = !l1.Oku(1001u, v);
        const bool h2 = l1.Oku(1017u, v) && v == 222u;
        raporla("T-05", "L1 On Bellek 16 satir Hit/Miss & mod 16 cakisma", h1 && m1 && h2);
    }

    // T-06: Stack Undo + underflow
    {
        veri::Yigin<int> y;
        int x = 0;
        const bool u0 = !y.cikar(x);
        y.it(10); y.it(20); y.it(30);
        y.cikar(x); const bool c1 = (x == 30);
        y.cikar(x); const bool c2 = (x == 20);
        raporla("T-06", "Stack Undo 3 ekle 2 geri al + underflow", u0 && c1 && c2 && y.boyut() == 1u);
    }

    // T-07: Dairesel Queue wrap-around
    {
        veri::DaireselQueue<int> q(4u);
        q.ekle(1); q.ekle(2); q.ekle(3);
        int x = 0;
        q.cikar(x); const bool ok1 = (x == 1);
        q.ekle(4); q.ekle(5);
        q.cikar(x); const bool ok2 = (x == 2);
        raporla("T-07", "Dairesel Queue wrap-around FIFO", ok1 && ok2 && q.boyut() == 3u);
    }

    // T-08: Tek/Cift/Dairesel Bagli Listeler
    {
        veri::TekYonluListe sll;
        sll.sonaEkle(veri::ListeOgesi{1u, 10u});
        sll.sonaEkle(veri::ListeOgesi{2u, 20u});
        sll.sil(1u);
        veri::CiftYonluListe dll;
        dll.sonaEkle(veri::ListeOgesi{1u, 10u});
        dll.sonaEkle(veri::ListeOgesi{2u, 20u});
        veri::ListeOgesi geri[2]{};
        dll.geriKopyala(geri, 2u);
        veri::DaireselListe cll;
        cll.sonaEkle(veri::ListeOgesi{7u, 70u});
        raporla("T-08", "Tek/Cift/Dairesel Bagli Listeler",
                sll.boyut() == 1u && geri[0].id == 2u && cll.boyut() == 1u);
    }

    // T-09: BST=100 vs AVL=7
    {
        veri::BSTAgaci bst;
        veri::AVLAgaci avl;
        for (int i = 1; i <= 100; ++i) {
            bst.ekle(i, static_cast<std::uint32_t>(i));
            avl.ekle(i, static_cast<std::uint32_t>(i));
        }
        raporla("T-09", "BST(100) vs AVL(~7) 1..100 sirali ekleme",
                bst.yukseklik() == 100 && avl.yukseklik() <= 8 && avl.dengeliMi());
    }

    // T-10: Max-Heap 20 talep azalan sira
    {
        veri::MaxHeap mh;
        for (int i = 1; i <= 20; ++i) {
            mh.ekle((i * 17) % 100, static_cast<std::uint32_t>(i));
        }
        bool sirali = true;
        int onceki = 1000;
        veri::HeapOgesi o{};
        while (mh.cikarMax(o)) {
            if (o.oncelik > onceki) sirali = false;
            onceki = o.oncelik;
        }
        raporla("T-10", "Max-Heap 20 talep azalan sira", sirali);
    }

    // T-11: Hash N=101 ayni kova (1001, 1102)
    {
        veri::HashTablosu<std::uint32_t, std::uint32_t> h(101u);
        h.ekle(1001u, 11u);
        h.ekle(1102u, 22u);
        const bool ok = h.bul(1001u) != nullptr && *h.bul(1001u) == 11u &&
                        h.bul(1102u) != nullptr && *h.bul(1102u) == 22u &&
                        h.sil(1001u) && !h.varMi(1001u) && h.varMi(1102u);
        raporla("T-11", "HashTablosu N=101 zincirleme (1001, 1102)", ok);
    }

    // T-12: Kampus Grafi Sekil 3.4 B0->B3 90m vs Engelsiz 260m
    {
        const veri::KampusGrafi g = Sekil34GrafiOlustur();
        veri::YolSonucu n{}, e{};
        g.bfs(0, 3, n, false);
        g.engelsizDijkstra(0, 3, e);
        raporla("T-12", "Kampus Grafi Sekil 3.4 B0->B3 90m vs Engelsiz 260m",
                n.bulundu && n.toplamMesafe == 90 && e.bulundu && e.toplamMesafe == 260);
    }

    // T-13: .bin roundtrip + bozuk imza reddi
    {
        kalicilik::BellekAnlikGoruntu g1, g2;
        g1.profiller.push_back(kalicilik::ProfilKaydi{1001u, 0x3C2D0605u});
        std::vector<std::uint8_t> ham;
        const bool s1 = kalicilik::anlikGoruntuSerilestir(g1, ham).basarili();
        const bool s2 = kalicilik::anlikGoruntuCoz(ham, g2).basarili() &&
                        g2.profiller.size() == 1u && g2.profiller[0].paket32 == 0x3C2D0605u;
        ham[0] ^= 0xFFu;
        const bool s3 = !kalicilik::anlikGoruntuCoz(ham, g2).basarili();
        raporla("T-13", ".bin serilestirme/cozme + bozuk imza reddi", s1 && s2 && s3);
    }

    // T-14: KDA-32 ozel komutlar + watchdog
    {
        const auto der = kda32::KkdDerle(kda32::OrnekKkdMetni(), false);
        kda32::TekCevrimIslemci p, pw;
        p.Calistir(der.program);
        const std::vector<std::uint32_t> sonsuz = { kda32::KodlaJ(kda32::Op::J, 0u) };
        const bool wd = !pw.Calistir(sonsuz) && pw.watchdogTetiklendi;
        const int* rs1 = der.degiskenTablosu.bul("s1");
        raporla("T-14", "KDA-32 ozel komutlar (s1=118) + 100.000 watchdog",
                der.basarili && rs1 != nullptr && p.R[*rs1] == 118u && wd);
    }

    // T-15: Optimizer 6 komutluk zincir 16->10 + AyniMi
    {
        const auto z = AltiKomutRawZincir();
        const auto opt = kda32::OptimizeEt(z, false);
        const auto rOnce = kda32::HazardAnalizEt(z, false);
        const auto rSonra = kda32::HazardAnalizEt(opt, false);
        kda32::TekCevrimIslemci p1, p2;
        p1.Calistir(z);
        p2.Calistir(opt);
        raporla("T-15", "Optimizer 6 komut zincir 16->10 + AyniMi",
                rOnce.tahminiCevrim == 16 && rSonra.tahminiCevrim == 10 &&
                kda32::TekCevrimIslemci::AyniMi(p1, p2));
    }

    // T-16: 5 Asamali Boru Hatti 16->10 + AyniMi
    {
        const auto z = AltiKomutRawZincir();
        const auto opt = kda32::OptimizeEt(z, false);
        kda32::BoruHattiSimulatoru sim;
        const auto b0 = sim.Calistir(z, false);
        const auto b1 = sim.Calistir(opt, true);
        kda32::TekCevrimIslemci ref;
        ref.Calistir(z);
        raporla("T-16", "5 Asamali Boru Hatti 16/6 -> 10/0 + BoruHattiAyniMi",
                b0.toplamCevrim == 16u && b0.beklemeSayisi == 6u &&
                b1.toplamCevrim == 10u && b1.beklemeSayisi == 0u &&
                kda32::BoruHattiSimulatoru::BoruHattiAyniMi(b1, ref));
    }

    os << "\nOz-Dogrulama Sonucu: " << gecen << "/16 GECTI\n";

    // 100.000 Tekrarli C++ vs x86 __asm Benchmark
    constexpr int TEKRAR = 100000;
    volatile std::uint32_t karaDelik = 0u;

    auto olc = [](auto fn) {
        const auto t0 = std::chrono::high_resolution_clock::now();
        fn();
        const auto t1 = std::chrono::high_resolution_clock::now();
        return std::chrono::duration<double, std::micro>(t1 - t0).count();
    };

    const double paketCppUs = olc([&]() {
        std::uint32_t acc = 0u;
        for (int i = 0; i < TEKRAR; ++i) {
            acc ^= asm_cekirdek::Paketle_CPP(3, 12, static_cast<std::uint8_t>(i & 0xFF), 6, 5);
        }
        karaDelik = acc;
    });
    const double paketAsmUs = olc([&]() {
        std::uint32_t acc = 0u;
        for (int i = 0; i < TEKRAR; ++i) {
            acc ^= asm_cekirdek::Paketle_ASM(3, 12, static_cast<std::uint8_t>(i & 0xFF), 6, 5);
        }
        karaDelik = acc;
    });

    const double booleCppUs = olc([&]() {
        std::uint32_t acc = 0u;
        for (int i = 0; i < TEKRAR; ++i) {
            acc += asm_cekirdek::EslesmeUygunMu_CPP(static_cast<std::uint8_t>(i & 0x0F)) ? 1u : 0u;
        }
        karaDelik = acc;
    });
    const double booleAsmUs = olc([&]() {
        std::uint32_t acc = 0u;
        for (int i = 0; i < TEKRAR; ++i) {
            acc += asm_cekirdek::EslesmeUygunMu_ASM(static_cast<std::uint8_t>(i & 0x0F)) ? 1u : 0u;
        }
        karaDelik = acc;
    });

    const double oncCppUs = olc([&]() {
        std::int32_t acc = 0;
        for (int i = 0; i < TEKRAR; ++i) {
            acc += asm_cekirdek::OncelikPuani_CPP(12, 3, (i & 1) != 0, 45, i & 0x3F);
        }
        karaDelik = static_cast<std::uint32_t>(acc);
    });
    const double oncAsmUs = olc([&]() {
        std::int32_t acc = 0;
        for (int i = 0; i < TEKRAR; ++i) {
            acc += asm_cekirdek::OncelikPuani_ASM(12, 3, (i & 1) != 0, 45, i & 0x3F);
        }
        karaDelik = static_cast<std::uint32_t>(acc);
    });

    os << "\n--- 100.000 Tekrarli C++ vs x86 __asm Benchmark (mikrosaniye) ---\n"
       << std::fixed << std::setprecision(1)
       << "Modul    |   C++ (us) | __asm (us) | Oran (CPP/ASM)\n"
       << "---------+------------+------------+---------------\n"
       << "Paketle  | " << std::setw(10) << paketCppUs << " | " << std::setw(10) << paketAsmUs
       << " | " << std::setprecision(2) << (paketAsmUs > 0.0 ? paketCppUs / paketAsmUs : 0.0) << "x\n"
       << std::setprecision(1)
       << "Boole    | " << std::setw(10) << booleCppUs << " | " << std::setw(10) << booleAsmUs
       << " | " << std::setprecision(2) << (booleAsmUs > 0.0 ? booleCppUs / booleAsmUs : 0.0) << "x\n"
       << std::setprecision(1)
       << "Oncelik  | " << std::setw(10) << oncCppUs << " | " << std::setw(10) << oncAsmUs
       << " | " << std::setprecision(2) << (oncAsmUs > 0.0 ? oncCppUs / oncAsmUs : 0.0) << "x\n";

    return gecen == 16;
}

void MenuOzDogrulamaVeBenchmark(log::SistemGunlugu& gunluk) {
    const bool ok = OzDogrulamaVeBenchmark(std::cout);
    gunluk.bilgi(ok ? "Menu 11: 16/16 oz-dogrulama ve benchmark basarili."
                    : "Menu 11: Oz-dogrulamada hata saptandi.");
}

} // namespace kampus::uygulama
