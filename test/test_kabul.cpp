#include "ortak/turler.h"
#include "asm_cekirdek/paket_asm.h"
#include "asm_cekirdek/boole_asm.h"
#include "asm_cekirdek/oncelik_asm.h"
#include "asm_cekirdek/mux_sayac_asm.h"
#include "asm_cekirdek/onbellek_l1.h"
#include "veri_yapilari/yigin_kuyruk.h"
#include "veri_yapilari/bagli_listeler.h"
#include "veri_yapilari/agaclar.h"
#include "veri_yapilari/max_heap.h"
#include "veri_yapilari/hash_tablosu.h"
#include "veri_yapilari/kampus_grafi.h"
#include "kalicilik/kalicilik_bin.h"
#include "kda32/isa.h"
#include "kda32/islemci.h"
#include "kda32/cevirici.h"
#include "kda32/hazard_opt.h"
#include "kda32/boru_hatti.h"

#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <random>
#include <string>
#include <vector>
#include <cstdlib>

#if defined(_MSC_VER) && defined(_DEBUG)
#include <crtdbg.h>
#endif

namespace
{
int gecen = 0;
int kalan = 0;

void Sonuc(const char* kimlik, const char* aciklama, bool kosul)
{
    if (kosul)
    {
        ++gecen;
        std::cout << "[PASS] " << kimlik << " " << aciklama << "\n";
    }
    else
    {
        ++kalan;
        std::cout << "[FAIL] " << kimlik << " " << aciklama << "\n";
    }
}
}

int main()
{
#if defined(_MSC_VER) && defined(_DEBUG)
    _CrtSetDbgFlag(_CRTDBG_ALLOC_MEM_DF | _CRTDBG_LEAK_CHECK_DF);
#endif

    using namespace kampus;
    using namespace kampus::asm_cekirdek;
    using namespace kampus::veri;
    using namespace kampus::kalicilik;
    using namespace kda32;

    bool t01 = true;
    const uint32_t paket = Paketle_ASM(3u, 12u, 45u, 6u, 5u);
    uint8_t kat = 0u;
    uint8_t acil = 0u;
    uint8_t bina = 0u;
    uint8_t donem = 0u;
    uint8_t bayrak = 0u;
    Coz_ASM(paket, kat, acil, bina, donem, bayrak);
    t01 = t01 && paket == 0x3C2D0605u && kat == 3u && acil == 12u &&
        bina == 45u && donem == 6u && bayrak == 5u;
    Sonuc("T-01", "paketleme ve cozme", t01);

    bool t02 = Boole16DurumDogrula();
    for (uint32_t i = 0u; i < 16u; ++i)
    {
        const uint8_t durum = static_cast<uint8_t>(i);
        t02 = t02 && EslesmeUygunMu_ASM(durum) == EslesmeUygunMu_CPP(durum);
    }
    Sonuc("T-02", "boole durumlari", t02);

    bool t03 = OncelikPuani_ASM(12, 3, false, 45, 40) == 118 &&
        OncelikPuani_ASM(12, 3, true, 45, 40) == 148 &&
        OncelikPuani_ASM(0, 0, false, 0, 50) == 0 &&
        ToplamBonus64_ASM(0xFFFFFFFFu, 5u) == ToplamBonus64_CPP(0xFFFFFFFFu, 5u);
    Sonuc("T-03", "oncelik ve 64-bit bonus", t03);

    const uint32_t komut = KomutPaketle_ASM(3u, 1001u, 205u, 1u);
    const UygulamaKomutAlanlari alanlar = KomutCoz_ASM(komut);
    bool t04 = alanlar.opcode == 3u && alanlar.ogrId == 1001u &&
        alanlar.kaynakId == 205u && alanlar.durum == 1u;
    for (uint8_t i = 0u; i <= 6u; ++i)
    {
        t04 = t04 && OpcodeYonlendir_ASM(i) == static_cast<int32_t>(i);
    }
    t04 = t04 && OpcodeYonlendir_ASM(15u) == -1;
    Sonuc("T-04", "komut paketleme ve opcode yonlendirme", t04);

    L1OnBellek onbellek;
    onbellek.Temizle();
    onbellek.Yaz(1001u, 77u);
    uint32_t veri = 0u;
    const bool ilkOku = onbellek.Oku(1001u, veri);
    onbellek.Yaz(1017u, 88u);
    const bool tahliye = !onbellek.Oku(1001u, veri);
    Sonuc("T-05", "L1 onbellek isabet ve tahliye", ilkOku && veri == 77u &&
        tahliye && onbellek.HitSayisi() == 1u && onbellek.MissSayisi() == 1u);

    Yigin<int> yigin;
    yigin.push(1);
    yigin.push(2);
    yigin.push(3);
    int deger = 0;
    bool t06 = yigin.cikar(deger) && deger == 3 &&
        yigin.cikar(deger) && deger == 2 &&
        yigin.cikar(deger) && deger == 1 &&
        !yigin.cikar(deger) && yigin.bosMu();
    Sonuc("T-06", "yigin LIFO ve underflow", t06);

    DaireselQueue<int> kuyruk(4u);
    bool t07 = true;
    for (int i = 1; i <= 4; ++i)
    {
        kuyruk.enqueue(i);
    }
    t07 = kuyruk.doluMu();
    t07 = t07 && kuyruk.cikar(deger) && deger == 1;
    t07 = t07 && kuyruk.cikar(deger) && deger == 2;
    kuyruk.enqueue(5);
    kuyruk.enqueue(6);
    kuyruk.enqueue(7);
    t07 = t07 && kuyruk.boyut() >= 5u;
    for (int i = 3; i <= 7; ++i)
    {
        t07 = t07 && kuyruk.cikar(deger) && deger == i;
    }
    t07 = t07 && kuyruk.bosMu();
    Sonuc("T-07", "dairesel kuyruk wrap-around", t07);

    TekYonluListe tek;
    CiftYonluListe cift;
    DaireselListe dairesel;
    const ListeOgesi ogeler[] = { { 1u, 10u }, { 2u, 20u }, { 3u, 30u } };
    for (size_t i = 0u; i < 3u; ++i)
    {
        tek.sonaEkle(ogeler[i]);
        cift.sonaEkle(ogeler[i]);
        dairesel.sonaEkle(ogeler[i]);
    }
    ListeOgesi kopya[3] = {};
    bool t08 = tek.boyut() == 3u && tek.bul(2u) &&
        tek.sil(2u) && !tek.bul(2u) && tek.boyut() == 2u;
    t08 = t08 && cift.ileriKopyala(kopya, 3u) == 3u &&
        kopya[0].id == 1u && kopya[2].id == 3u;
    t08 = t08 && cift.geriKopyala(kopya, 3u) == 3u &&
        kopya[0].id == 3u && kopya[2].id == 1u;
    t08 = t08 && cift.sil(2u) && cift.boyut() == 2u;
    t08 = t08 && dairesel.bul(1u) && dairesel.sil(1u) &&
        dairesel.sil(2u) && dairesel.sil(3u) && dairesel.boyut() == 0u;
    Sonuc("T-08", "bagli listeler ekleme, kopyalama ve silme", t08);

    BSTAgaci bst;
    AVLAgaci avl;
    bool t09 = true;
    for (int i = 1; i <= 100; ++i)
    {
        t09 = t09 && bst.ekle(i, static_cast<uint32_t>(i));
        t09 = t09 && avl.ekle(i, static_cast<uint32_t>(i));
    }
    int bstDizi[100] = {};
    int avlDizi[100] = {};
    t09 = t09 && bst.yukseklik() == 100 && avl.yukseklik() == 7 &&
        avl.dengeliMi() && bst.inorder(bstDizi, 100u) == 100u &&
        avl.inorder(avlDizi, 100u) == 100u;
    for (int i = 0; i < 100; ++i)
    {
        t09 = t09 && bstDizi[i] == i + 1 && avlDizi[i] == i + 1;
    }
    Sonuc("T-09", "BST ve AVL yukseklik ve inorder", t09);

    MaxHeap heap;
    for (int i = 1; i <= 20; ++i)
    {
        heap.ekle(i, static_cast<uint32_t>(i));
    }
    bool t10 = true;
    for (int i = 20; i >= 1; --i)
    {
        HeapOgesi oge = {};
        t10 = t10 && heap.cikarMax(oge) && oge.oncelik == i &&
            oge.id == static_cast<uint32_t>(i);
    }
    t10 = t10 && heap.bosMu();
    Sonuc("T-10", "max heap azalan cikis", t10);

    HashTablosu<uint32_t, uint32_t> hash;
    hash.ekle(1001u, 11u);
    hash.ekle(1102u, 22u);
    uint32_t* ilk = hash.bul(1001u);
    uint32_t* ikinci = hash.bul(1102u);
    bool t11 = hash.kovaSayisi() == 101u && hash.boyut() == 2u &&
        hash.varMi(1001u) && hash.varMi(1102u) && ilk != nullptr &&
        ikinci != nullptr && *ilk == 11u && *ikinci == 22u;
    hash.sil(1001u);
    ikinci = hash.bul(1102u);
    t11 = t11 && !hash.varMi(1001u) && ikinci != nullptr && *ikinci == 22u;
    Sonuc("T-11", "hash carpismasi ve silme", t11);

    KampusGrafi graf;
    graf.kenarEkle(0, 3, 90, false);
    graf.kenarEkle(0, 4, 120, true);
    graf.kenarEkle(4, 3, 140, true);
    graf.kenarEkle(0, 1, 80, true);
    graf.kenarEkle(1, 2, 70, true);
    graf.kenarEkle(2, 5, 110, true);
    graf.kenarEkle(4, 6, 100, true);
    graf.kenarEkle(6, 7, 95, true);
    graf.kenarEkle(7, 8, 85, true);
    graf.kenarEkle(3, 8, 130, true);
    YolSonucu yol = {};
    const bool bfsBuldu = graf.bfs(0, 3, yol, false);
    const bool bfsDogru = bfsBuldu && yol.bulundu &&
        yol.yolUzunlugu == 2 && yol.yol[0] == 0 && yol.yol[1] == 3;
    const bool dijkstraBuldu = graf.engelsizDijkstra(0, 3, yol);
    Sonuc("T-12", "kampus BFS ve engelsiz Dijkstra", bfsDogru &&
        dijkstraBuldu && yol.bulundu && yol.toplamMesafe == 260);

    BellekAnlikGoruntu goruntu;
    goruntu.profiller.push_back({ 1001u, paket });
    goruntu.talepler.push_back({ komut, paket, 7u });
    const std::string testBinYol = "build/test_kabul_bellek.bin";
    const std::string testYedekDir = "build/test_kabul_yedek";
    std::error_code ec;
    std::filesystem::remove(testBinYol, ec);
    std::filesystem::remove_all(testYedekDir, ec);
    const KalicilikSonuc kayit = kalicilikKaydet(goruntu, testBinYol, testYedekDir, 5u);
    BellekAnlikGoruntu yuklenen;
    const KalicilikSonuc yukle = kalicilikYukle(yuklenen, testBinYol);
    std::filesystem::remove(testBinYol, ec);
    std::filesystem::remove_all(testYedekDir, ec);

    std::vector<uint8_t> tampon;
    const KalicilikSonuc ser = anlikGoruntuSerilestir(goruntu, tampon);
    BellekAnlikGoruntu cozulen;
    const KalicilikSonuc coz = anlikGoruntuCoz(tampon, cozulen);
    bool t13 = kayit.basarili() && yukle.basarili() &&
        yuklenen.profiller.size() == 1u && yuklenen.talepler.size() == 1u &&
        yuklenen.profiller[0].paket32 == paket &&
        ser.durum == KalicilikDurum::Basarili &&
        coz.durum == KalicilikDurum::Basarili &&
        cozulen.profiller.size() == 1u && cozulen.talepler.size() == 1u &&
        cozulen.profiller[0].ogrNo == 1001u &&
        cozulen.profiller[0].paket32 == paket &&
        cozulen.talepler[0].komut32 == komut &&
        cozulen.talepler[0].paket32 == paket &&
        cozulen.talepler[0].beklemeGunu == 7u;
    std::vector<uint8_t> bozuk = tampon;
    if (!bozuk.empty())
    {
        bozuk[0] ^= 0xFFu;
    }
    const KalicilikSonuc imza = anlikGoruntuCoz(bozuk, cozulen);
    t13 = t13 && imza.durum == KalicilikDurum::ImzaHatasi;
    bozuk = tampon;
    bozuk.push_back(0u);
    const KalicilikSonuc boyut = anlikGoruntuCoz(bozuk, cozulen);
    t13 = t13 && boyut.durum == KalicilikDurum::BoyutHatasi;
    bozuk = tampon;
    if (bozuk.size() > 12u)
    {
        bozuk[bozuk.size() - 1u] ^= 0x80u;
    }
    const KalicilikSonuc checksum = anlikGoruntuCoz(bozuk, cozulen);
    t13 = t13 && checksum.durum == KalicilikDurum::ChecksumHatasi;
    Sonuc("T-13", "kalicilik dosya/serilestirme ve bozuk tamponlar", t13);

    const DerlemeSonucu ornekDerleme = KkdDerle(OrnekKkdMetni());
    TekCevrimIslemci ornekCpu;
    const bool ornekCalisti = ornekDerleme.basarili && ornekCpu.Calistir(ornekDerleme.program);
    const int* regS1 = ornekDerleme.degiskenTablosu.bul("s1");
    const int* regU1 = ornekDerleme.degiskenTablosu.bul("u1");
    const int* regK1 = ornekDerleme.degiskenTablosu.bul("k1");
    const bool ornekSonuc = ornekCalisti &&
        regS1 != nullptr && ornekCpu.R[*regS1] == 118u &&
        regU1 != nullptr && ornekCpu.R[*regU1] == 1u &&
        regK1 != nullptr && ornekCpu.R[*regK1] == 12u;
    const std::vector<uint32_t> sonsuzDongu = { KodlaJ(Op::J, 0u) };
    TekCevrimIslemci islemci;
    islemci.Calistir(sonsuzDongu);
    const bool t14 = ornekSonuc &&
        islemci.watchdogTetiklendi &&
        islemci.calisanKomut == WATCHDOG_LIMIT;
    Sonuc("T-14", "KDA-32 ozel komutlar ve 100.000 watchdog", t14);

    const std::vector<uint32_t> zincir = {
        KodlaI(Op::ADDI, 1u, 0u, 5),
        KodlaR(Op::ADD, 2u, 1u, 1u),
        KodlaI(Op::ADDI, 3u, 0u, 7),
        KodlaR(Op::ADD, 4u, 3u, 3u),
        KodlaI(Op::ADDI, 5u, 0u, 9),
        KodlaR(Op::ADD, 6u, 5u, 5u),
        KodlaR(Op::HALT, 0u, 0u, 0u)
    };
    const std::vector<uint32_t> optimize = OptimizeEt(zincir);
    const HazardRaporu hazardOnce = HazardAnalizEt(zincir, false);
    const HazardRaporu hazardSonra = HazardAnalizEt(optimize, false);
    bool t15 = ornekSonuc && hazardOnce.tahminiCevrim == 16 &&
        hazardOnce.toplamBekleme == 6 &&
        hazardSonra.tahminiCevrim == 10 &&
        hazardSonra.toplamBekleme == 0;
    std::mt19937 rng(20261222u);
    std::uniform_int_distribution<int> opDist(0, 7);
    std::uniform_int_distribution<int> regDist(1, 6);
    std::uniform_int_distribution<int> immDist(0, 15);
    std::uniform_int_distribution<int> memDist(0, 7);
    for (int pIdx = 0; pIdx < 20; ++pIdx)
    {
        std::vector<uint32_t> program;
        for (int k = 0; k < 14; ++k)
        {
            const uint8_t rd = static_cast<uint8_t>(regDist(rng));
            const uint8_t rs1 = static_cast<uint8_t>(regDist(rng));
            const uint8_t rs2 = static_cast<uint8_t>(regDist(rng));
            switch (opDist(rng))
            {
                case 0: program.push_back(KodlaI(Op::ADDI, rd, rs1, immDist(rng))); break;
                case 1: program.push_back(KodlaR(Op::ADD, rd, rs1, rs2)); break;
                case 2: program.push_back(KodlaR(Op::SUB, rd, rs1, rs2)); break;
                case 3: program.push_back(KodlaR(Op::AND, rd, rs1, rs2)); break;
                case 4: program.push_back(KodlaR(Op::OR, rd, rs1, rs2)); break;
                case 5: program.push_back(KodlaI(Op::SHLI, rd, rs1, immDist(rng) % 8)); break;
                case 6: program.push_back(KodlaI(Op::SW, rs1, 0u, memDist(rng))); break;
                default: program.push_back(KodlaI(Op::LW, rd, 0u, memDist(rng))); break;
            }
        }
        program.push_back(KodlaR(Op::HALT, 0u, 0u, 0u));
        const std::vector<uint32_t> iyilestirilmis = OptimizeEt(program);
        TekCevrimIslemci cpuOnce;
        TekCevrimIslemci cpuSonra;
        const bool ok1 = cpuOnce.Calistir(program);
        const bool ok2 = cpuSonra.Calistir(iyilestirilmis);
        t15 = t15 && ok1 && ok2 && TekCevrimIslemci::AyniMi(cpuOnce, cpuSonra);
    }
    Sonuc("T-15", "derleyici optimizasyonu ve 20 rastgele AyniMi", t15);

    BoruHattiSimulatoru simulator;
    const BoruHattiSonuc boru = simulator.Calistir(zincir, false);
    const BoruHattiSonuc boruOpt = simulator.Calistir(optimize, false);
    const BoruHattiSonuc boruFwd = simulator.Calistir(zincir, true);
    const BoruHattiSonuc boruOptFwd = simulator.Calistir(optimize, true);
    const std::string cpi = BoruHattiSimulatoru::DortSenaryoCpiTablosu(zincir, optimize);
    const std::vector<uint32_t> loadUseProg = AltiKomutZincirProgrami();
    const std::vector<uint32_t> loadUseOpt = OptimizeEt(loadUseProg);
    const BoruHattiSonuc luOnce = simulator.Calistir(loadUseProg, true);
    const BoruHattiSonuc luSonra = simulator.Calistir(loadUseOpt, true);
    const std::vector<uint32_t> donguProg = {
        KodlaI(Op::ADDI, 1u, 0u, 1),
        KodlaI(Op::ADDI, 2u, 0u, 0),
        KodlaI(Op::ADDI, 3u, 0u, 6),
        KodlaR(Op::ADD, 2u, 2u, 1u),
        KodlaI(Op::ADDI, 1u, 1u, 1),
        KodlaI(Op::BNE, 1u, 3u, -3),
        KodlaR(Op::HALT, 0u, 0u, 0u)
    };
    const BoruHattiSonuc donguSonuc = simulator.Calistir(donguProg, true);
    const bool t16 = boru.beklemeSayisi == static_cast<uint64_t>(hazardOnce.toplamBekleme) &&
        boru.beklemeSayisi == 6u && boru.toplamCevrim == 16u &&
        boruOpt.toplamCevrim == 10u &&
        boruFwd.beklemeSayisi == 0u && boruFwd.toplamCevrim == 10u &&
        boruOptFwd.beklemeSayisi == 0u && boruOptFwd.toplamCevrim == 10u &&
        !cpi.empty() &&
        luOnce.toplamCevrim == 11u && luSonra.toplamCevrim == 10u &&
        donguSonuc.R[2] == 15u && donguSonuc.iptalSayisi > 0u;
    Sonuc("T-16", "boru hatti 4 senaryo, load-use 11->10 ve dallanma X", t16);

    const std::string parantezli = "x = " + std::string(200u, '(') + "1";
    const DerlemeSonucu fuzzDerleme = KkdDerle(parantezli);
    const std::vector<uint8_t> kesik(10u, 0u);
    BellekAnlikGoruntu geciciGoruntu;
    const KalicilikSonuc kesikSonuc = anlikGoruntuCoz(kesik, geciciGoruntu);
    std::vector<uint8_t> buyukProfil(20u, 0u);
    auto yazLE = [&](size_t off, uint32_t v) {
        buyukProfil[off + 0u] = static_cast<uint8_t>(v & 0xFFu);
        buyukProfil[off + 1u] = static_cast<uint8_t>((v >> 8) & 0xFFu);
        buyukProfil[off + 2u] = static_cast<uint8_t>((v >> 16) & 0xFFu);
        buyukProfil[off + 3u] = static_cast<uint8_t>((v >> 24) & 0xFFu);
    };
    yazLE(0u, SIHIRLI_IMZA);
    yazLE(4u, FORMAT_SURUMU);
    yazLE(8u, 0x00FFFFFFu);
    yazLE(12u, 0u);
    const KalicilikSonuc sinirSonuc = anlikGoruntuCoz(buyukProfil, geciciGoruntu);
    const bool dayan = !fuzzDerleme.basarili &&
        kesikSonuc.durum == KalicilikDurum::BoyutHatasi &&
        sinirSonuc.durum == KalicilikDurum::SinirAsildi;
    Sonuc("F-01..F-03", "bozuk derleme ve kalicilik sinirlari", dayan);

    std::cout << "Gecen: " << gecen << ", Kalan: " << kalan << "\n";
    return kalan == 0 ? 0 : 1;
}
