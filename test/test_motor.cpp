// Talepten geri bildirime uctan uca davranis: T-03 (genisletilmis), T-17, T-18, T-22, YZ-1 (cikarim), YZ-4, YZ-7, YZ-8, YZ-9
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include "../src/asm_cekirdek/mux_sayac_asm.h"
#include "../src/asm_cekirdek/oncelik_asm.h"
#include "../src/asm_cekirdek/paket_asm.h"
#include "../src/simulator/davranis.h"
#include "../src/uygulama/kontrol_birimi.h"
#include "../src/uygulama/mimari_kiyas.h"
#include "../src/yapay_zeka/adaylar.h"
#include "../src/yapay_zeka/uyum_agi.h"
using namespace kampus;
using namespace kampus::uygulama;
static int gecen = 0, kalan = 0;
static void K(bool k, const char* ad) { if (k) ++gecen; else { ++kalan; std::printf("[FAIL] %s\n", ad); } }

static PaketVerisi P(int kat, int acil, int bina, int donem = 4, int bayrak = 0) {
    return {static_cast<std::uint8_t>(kat), static_cast<std::uint8_t>(acil), static_cast<std::uint8_t>(bina), static_cast<std::uint8_t>(donem), static_cast<std::uint8_t>(bayrak)};
}
static yz::DestekciKaydi D(std::uint32_t no, int yetkinlik, std::uint32_t saat = 0xFFFFFFFFu) {
    yz::DestekciKaydi k; k.ogrNo = no; k.yetkinlik = static_cast<std::uint16_t>(yetkinlik); k.saat[0] = saat; return k;
}
static void Kur(DayanismaMotoru& m) {
    veri::KampusGrafi g;
    g.kenarEkle(0, 1, 40, false); g.kenarEkle(1, 3, 50, false);
    g.kenarEkle(0, 4, 160, true); g.kenarEkle(4, 3, 100, true);
    g.kenarEkle(0, 2, 120, true); g.kenarEkle(2, 3, 170, true);
    m.grafAta(g);
    for (int b = 0; b < 5; ++b) m.bolgeAta(b, b < 2 ? 0 : 1);
    m.gunAyarla(701u);   // gun % 7 == 1
}
static std::vector<std::uint8_t> Goruntu(const DayanismaMotoru& m) {
    kalicilik::Anlik2 a; m.anlikAl(a);
    std::vector<std::uint8_t> b;
    K(kalicilik::serilestir2(a, b).basarili(), "motor goruntusu serilesir");
    return b;
}

static void Graf() {
    veri::KampusGrafi g;   // az durakli uzun yol: 0-3 (500); cok durakli kisa yol: 0-1-2-3 (30)
    g.kenarEkle(0, 3, 500, true); g.kenarEkle(0, 1, 10, true); g.kenarEkle(1, 2, 10, true); g.kenarEkle(2, 3, 10, false);
    veri::YolSonucu y{};
    K(g.dijkstra(0, 3, y) && y.toplamMesafe == 30 && y.yolUzunlugu == 4, "T-18 Dijkstra kisa yolu secer");
    K(g.bfs(0, 3, y) && y.yolUzunlugu == 2, "T-18 BFS az durakli yolu secer");
    K(g.dijkstra(0, 3, y, true) && y.toplamMesafe == 500, "T-18 engelsiz modda merdivenli kenar atlanir");
    K(!g.dijkstra(0, 9, y) && !y.bulundu, "ulasilamayan bina");
}

static void Eslesme() {
    DayanismaMotoru m; Kur(m);
    K(m.talepAc(1u, P(2, 10, 0)) == 0u, "profilsiz talep reddedilir");
    m.destekciKaydet(D(1u, 0), asm_cekirdek::Paketle_ASM(P(0, 0, 0)));
    const std::uint32_t t = m.talepAc(1u, P(2, 10, 0));
    OneriSonucu r;
    // T-17: aday yok -> talep tamamlananlara gecmez, kuyrukta kalir
    m.destekciKaydet(D(2u, 1 << 3), asm_cekirdek::Paketle_ASM(P(0, 0, 1)));
    TalepBilgisi b[8];
    K(t != 0u && !m.oner(r) && r.kartSayisi == 0 && r.elenen.yetkinlik == 1 && r.elenen.kendisi == 1, "T-17 aday yok, neden sayilir");
    K(m.acikTalepler(b, 8) == 1 && b[0].no == t && b[0].durum == yz::TalepDurumu::ACIK && m.gecmis(b, 8) == 0, "T-17 talep kuyrukta kalir");
    // Kontrol birimi yolu: ESLESTIR komutu uygun aday yokken basarisiz olur ve talep durur
    m.destekciKaydet(D(1u, 0, 0u), asm_cekirdek::Paketle_ASM(P(0, 0, 0)));        // istekliye hic bos saat: C = 0
    // Kesin engeller
    yz::DestekciKaydi dolu = D(3u, 1 << 2); dolu.aktifGorev = 5;
    m.destekciKaydet(dolu, asm_cekirdek::Paketle_ASM(P(0, 0, 1)));
    yz::DestekciKaydi sinav = D(4u, 1 << 2); sinav.sinavGun = 1 << 1;
    m.destekciKaydet(sinav, asm_cekirdek::Paketle_ASM(P(0, 0, 3)));   // farkli bolge + bugun sinav
    K(!m.oner(r, t) && r.elenen.gorevSiniri == 1 && r.elenen.uygunluk == 1, "gorev siniri ve Boole kapisi (saat yok, bolge farkli)");
    m.destekciKaydet(D(1u, 0, 0xFFu), asm_cekirdek::Paketle_ASM(P(0, 0, 0)));   // istekliye 8 saat
    K(!m.oner(r, t) && r.elenen.uygunluk == 1, "sinavi olan farkli bolgedeki destekci elenir");
    m.gunAyarla(702u);
    K(m.oner(r, t) && r.kartSayisi == 1 && r.kartlar[0].ogrNo == 4u && r.kartlar[0].mesafe == 90 && r.kartlar[0].ortakSaat == 8 && r.kartlar[0].yeniGonullu, "ertesi gun ayni destekci onerilir; mesafe Dijkstra");
    K(r.olcum.cevrim == 436u && r.olcum.karo == 20u, "tek adayda KDA-S 436 cevrim, 5 iste 20 karo");
    K(!m.sec(t, 2u), "onerilmeyen kisi secilemez");
    K(m.sec(t, 4u) && !m.sec(t, 4u) && !m.oner(r, t), "eslesen talep yeniden eslesmez");
    yz::DestekciKaydi k; std::uint32_t pk;
    K(m.destekciGetir(4u, k, pk) && k.aktifGorev == 1 && k.oneri == 1 && k.kabul == 1 && k.kabulGun[1] == 702, "kabul sayaclari");
    K(m.sonuclandir(t, true) && m.gecmis(b, 8) == 1 && b[0].destekciNo == 4u && m.acikTalepler(b, 8) == 0, "tamamlanan talep gecmise gecer ve destekcisi bellidir");
    K(m.destekciGetir(4u, k, pk) && k.aktifGorev == 0 && k.tamam == 1 && k.deneyim[2] == 1, "tamamlama sayaclari");
    // Refakat: yalnizca engelsiz yol
    m.destekciKaydet(D(5u, 1 << 5), asm_cekirdek::Paketle_ASM(P(0, 0, 1)));
    m.destekciKaydet(D(6u, 1 << 5), asm_cekirdek::Paketle_ASM(P(0, 0, 3)));
    const std::uint32_t f = m.talepAc(1u, P(5, 9, 0));
    veri::YolSonucu y{};
    K(m.oner(r, f) && r.kartSayisi == 1 && r.kartlar[0].ogrNo == 6u && r.kartlar[0].mesafe == 260 && r.elenen.yolYok >= 1, "refakatte engelsiz mesafe; merdivenle ulasilan aday elenir");
    K(m.rota(f, 6u, y) && y.toplamMesafe == 260, "rota oneri mesafesiyle ayni");
    // Ret: ayni kisi yeniden onerilmez
    K(m.reddet(f, 6u) && !m.oner(r, f) && r.elenen.reddetti == 1, "reddeden yeniden onerilmez");
}

static void Oncelik() {
    DayanismaMotoru m; Kur(m);
    m.destekciKaydet(D(1u, 0), asm_cekirdek::Paketle_ASM(P(0, 0, 0)));
    const std::uint32_t a = m.talepAc(1u, P(0, 8, 2)), b2 = m.talepAc(1u, P(0, 8, 2)), c = m.talepAc(1u, P(0, 12, 2)), d = m.talepAc(1u, P(5, 9, 2)), e = m.talepAc(1u, P(0, 8, 2), 0u, 5);
    TalepBilgisi b[8];
    const int n = m.acikTalepler(b, 8);
    // puanlar: c=120, d=90+30=120, e=85, a=80, b2=80
    K(n == 5 && b[0].no == c && b[1].no == d && b[2].no == e && b[3].no == a && b[4].no == b2, "T-22 esit puanda once acilan; refakat +30; bekleme +1/gun");
    K(b[0].oncelik == 120 && b[1].oncelik == 120 && b[2].oncelik == 85, "oncelik degerleri");
    m.destekciKaydet(D(2u, 1), asm_cekirdek::Paketle_ASM(P(0, 0, 4)));
    m.talepGetir(a, b[0]);
    K(b[0].oncelik == asm_cekirdek::OncelikPuani_ASM(8, 0, false, 2, 4) && b[0].oncelik == 78, "T-03 puan en yakin uygun adayin binasina gore degisir");
}

// Hizli oncelik hesabi (binalari yakindan uzaga tarar), butun destekcileri tarayan yalin hesapla ayni olmalidir.
static void OncelikYalin() {
    DayanismaMotoru m; Kur(m); yz::Rng r(8u); int bakilan = 0, uygunlu = 0, fark = 0;
    veri::KampusGrafi g; g.kenarEkle(0, 1, 40, false); g.kenarEkle(1, 3, 50, false); g.kenarEkle(0, 4, 90, true); g.kenarEkle(4, 3, 100, true); g.kenarEkle(0, 2, 120, true); g.kenarEkle(2, 3, 170, true); m.grafAta(g);
    std::vector<std::uint32_t> sira; std::string s;
    for (int adim = 0; adim < 400; ++adim) {
        const std::uint32_t no = 1u + static_cast<std::uint32_t>(r.tam(40));
        yz::DestekciKaydi k; std::uint32_t pk = 0u; const bool var = m.destekciGetir(no, k, pk);
        if (!var || r.tam(4) == 0) {   // yeni kayit veya bina degisikligi
            const auto eski = k; k = D(no, r.tam(64), r.u32() & r.u32() & r.u32()); k.oneri = eski.oneri; k.kabul = eski.kabul; k.tamam = eski.tamam; k.aktifGorev = eski.aktifGorev; k.sinavGun = static_cast<std::uint8_t>(r.tam(128));
            m.destekciKaydet(k, asm_cekirdek::Paketle_ASM(P(0, 0, r.tam(6)))); if (!var) sira.push_back(no);
        }
        const std::uint32_t t = m.talepAc(no, P(r.tam(6), 1 + r.tam(15), r.tam(5)), 0u, r.tam(9)); OneriSonucu o;
        if (r.tam(2) && m.oner(o, t)) { if (r.tam(2)) m.reddet(t, o.kartlar[0].ogrNo); else if (m.sec(t, o.kartlar[0].ogrNo) && r.tam(2)) m.sonuclandir(t, true); }
        if (r.tam(5) == 0) m.geriAl(s);
        if (adim % 8) continue;
        kalicilik::Anlik2 a; m.anlikAl(a); std::vector<TalepBilgisi> l(500); const int n = m.acikTalepler(l.data(), 500);
        for (int i = 0; i < n; ++i) {
            const TalepBilgisi& b = l[static_cast<std::size_t>(i)]; const PaketVerisi p = asm_cekirdek::Coz_ASM(b.paket32); yz::DestekciKaydi sahip; m.destekciGetir(b.ogrNo, sahip, pk);
            yz::TalepGirdisi tg; tg.paket = p; tg.saat = sahip.saat; tg.bolge = p.bina < 2 ? 0 : 1; int en = -1, bina = p.bina;
            for (std::uint32_t id : sira) {
                bool denendi = id == b.ogrNo; for (const auto& gb : a.geriBildirimler) denendi = denendi || (gb.talepNo == b.no && gb.ogrNo == id && (gb.sonuc == yz::Sonuc::RET || gb.sonuc == yz::Sonuc::YARIDA)); if (denendi) continue;
                m.destekciGetir(id, k, pk); const PaketVerisi dp = asm_cekirdek::Coz_ASM(pk); veri::YolSonucu y{}; const int uz = g.dijkstra(p.bina, dp.bina, y, (p.bayrak & BAYRAK_REFAKAT) != 0u) ? y.toplamMesafe : -1; yz::Aday x;
                if (yz::AdayDegerlendir(tg, k, dp, dp.bina < 2 || dp.bina > 4 ? 0 : 1, uz, m.bugun(), x) == yz::Elenme::UYGUN && (en < 0 || uz < en)) { en = uz; bina = dp.bina; }
            }
            ++bakilan; uygunlu += en >= 0; fark += b.oncelik != asm_cekirdek::OncelikPuani_ASM(p.aciliyet, static_cast<int>(m.bugun() - b.acilisGun), (p.bayrak & BAYRAK_REFAKAT) != 0u, p.bina, bina);
        }
    }
    std::printf("  oncelik karsilastirmasi: %d talep, %d'inde uygun destekci var, fark %d\n", bakilan, uygunlu, fark);
    K(bakilan > 1000 && uygunlu > bakilan / 2 && fark == 0, "hizli oncelik hesabi yalin hesapla ayni");
}

static void HaftalikSinir() {
    DayanismaMotoru m; Kur(m);
    m.destekciKaydet(D(1u, 0), asm_cekirdek::Paketle_ASM(P(0, 0, 0)));
    yz::DestekciKaydi yogun = D(2u, 1); yogun.kabulGun[0] = 696; yogun.kabulGun[1] = 700; yogun.oneri = yogun.kabul = yogun.tamam = 10;
    m.destekciKaydet(yogun, asm_cekirdek::Paketle_ASM(P(0, 0, 0)));
    const std::uint32_t t = m.talepAc(1u, P(0, 8, 0));
    OneriSonucu r;
    K(m.oner(r, t) && r.kartlar[0].ogrNo == 2u, "tek aday sinirda olsa da onerilir");
    m.destekciKaydet(D(3u, 1), asm_cekirdek::Paketle_ASM(P(0, 0, 1)));
    K(m.oner(r, t) && r.kartSayisi == 1 && r.kartlar[0].ogrNo == 3u && r.elenen.haftalikSinir == 1, "baska aday varken haftalik sinirdaki onerilmez");
    m.gunAyarla(702u);   // 696. gunun uzerinden 6 gun gecti: pencere hala dolu
    K(m.oner(r, t) && r.kartSayisi == 1 && r.elenen.haftalikSinir == 1, "yedinci gun dolmadan sinir surer");
    m.gunAyarla(703u);
    K(m.oner(r, t) && r.kartSayisi == 2, "yedi gun gecince yeniden onerilebilir");
}

// Rastgele islemler; her geri alma bir onceki goruntuye BAYT BAYT donmelidir (YZ-8 dahil).
static void GeriAlma() {
    DayanismaMotoru m; Kur(m);
    yz::Rng r(42u);
    for (std::uint32_t i = 1; i <= 25; ++i) {
        yz::DestekciKaydi k = D(i, 1 + r.tam(63), r.u32()); k.oneri = 6; k.kabul = 4; k.tamam = 3;
        m.destekciKaydet(k, asm_cekirdek::Paketle_ASM(P(0, 0, r.tam(5), 1 + r.tam(8), r.tam(4) << 4)));
    }
    std::vector<std::vector<std::uint8_t>> yigin;
    int islem[4] = {}, hataliGeri = 0, geri = 0;
    for (int adim = 0; adim < 1500; ++adim) {
        std::vector<std::uint8_t> once = Goruntu(m);
        TalepBilgisi l[200];
        const int n = m.acikTalepler(l, 200);
        const int z = r.tam(10);
        bool oldu = false;
        if (z < 2 || n == 0) { oldu = m.talepAc(1u + static_cast<std::uint32_t>(r.tam(25)), P(r.tam(6), 1 + r.tam(15), r.tam(5))) != 0u; islem[0] += oldu; }
        else if (z < 8) {
            const TalepBilgisi& t = l[r.tam(n)];
            if (t.durum == yz::TalepDurumu::ESLESTI) { oldu = m.sonuclandir(t.no, r.tam(3) > 0); islem[3] += oldu; }
            else {
                OneriSonucu o;
                if (m.oner(o, t.no)) {
                    const std::uint32_t k = o.kartlar[r.tam(o.kartSayisi)].ogrNo;
                    if (r.tam(3) == 0) { oldu = m.reddet(t.no, k); islem[2] += oldu; } else { oldu = m.sec(t.no, k); islem[1] += oldu; }
                }
            }
        } else {
            std::string s;
            if (m.geriAl(s)) { ++geri; if (yigin.empty() || Goruntu(m) != yigin.back()) ++hataliGeri; if (!yigin.empty()) yigin.pop_back(); }
        }
        if (oldu) yigin.push_back(once);
    }
    std::printf("  islemler: ekle %d, sec %d, ret %d, sonuc %d, geri al %d\n", islem[0], islem[1], islem[2], islem[3], geri);
    K(islem[0] > 50 && islem[1] > 50 && islem[2] > 20 && islem[3] > 50 && geri > 100, "butun islem turleri denendi");
    K(hataliGeri == 0, "YZ-8 her geri alma onceki duruma bayt bayt doner");
    // Yuklenen motor ayni goruntuyu verir ve ayni onerileri uretir (YZ-4)
    kalicilik::Anlik2 a, a2; m.anlikAl(a);
    std::vector<std::uint8_t> bayt; kalicilik::serilestir2(a, bayt);
    K(kalicilik::coz2(bayt, a2).basarili(), "goruntu cozulur");
    DayanismaMotoru m2; Kur(m2); std::string u;
    K(m2.anlikYukle(a2, u) && u.empty() && Goruntu(m2) == bayt, "YZ-4 yuklenen motorun goruntusu ayni");
    TalepBilgisi l[200]; int fark = 0, oneri = 0;
    const int n = m.acikTalepler(l, 200);
    for (int i = 0; i < n; ++i) {
        if (l[i].durum == yz::TalepDurumu::ESLESTI) continue;
        OneriSonucu x, y; const bool bx = m.oner(x, l[i].no), by = m2.oner(y, l[i].no);
        fark += bx != by || x.kartSayisi != y.kartSayisi || x.uygunAday != y.uygunAday;
        for (int k = 0; k < x.kartSayisi && k < y.kartSayisi; ++k) { ++oneri; fark += x.kartlar[k].ogrNo != y.kartlar[k].ogrNo || x.kartlar[k].puan != y.kartlar[k].puan; }
    }
    K(oneri > 10 && fark == 0, "YZ-4 yuklemeden sonra ayni oneriler ve puanlar");
}

static void Model() {
    const yz::UyumModeli& b = yz::BaslangicModeli();
    K(b.surum == 1u && b.carpan[0] > 0, "baslangic agirliklari gomulu");
    K(yz::GradyanDenetimi(3u) < 1e-4, "gradyan denetimi");
    yz::Rng r(9u); kda_s::SistolikDizi d; int fark = 0;
    for (int i = 0; i < 300; ++i) {
        const int n = 1 + r.tam(255);
        std::vector<std::int8_t> oz(static_cast<std::size_t>(n * yz::OZNITELIK_SAYISI));
        for (auto& x : oz) x = static_cast<std::int8_t>(r.tam(255) - 127);
        std::vector<std::int32_t> z1(static_cast<std::size_t>(n)), z2(static_cast<std::size_t>(n)); std::vector<std::uint8_t> p1(static_cast<std::size_t>(n)), p2(static_cast<std::size_t>(n));
        yz::AgPuanla(b, oz.data(), n, z1.data(), p1.data(), d); yz::AgPuanla_ASM(b, oz.data(), n, z2.data(), p2.data());
        fark += z1 != z2 || p1 != p2;
    }
    K(fark == 0, "YZ-1 KDA-S cikarimi x86 Assembly noronuyla ayni (300 yigin)");
    // YZ-7: bilerek bozulan aday reddedilir
    std::vector<yz::Ornek> v;
    for (std::uint32_t i = 0; i < 2u; ++i) { simulator::SimAyar a; a.tohum = 500u + i; a.secim = simulator::Secim::RASTGELE; a.ornekler = &v; simulator::Calistir(a); }
    yz::UyumModeli bozuk; yz::AgBaslat(bozuk, 5u); yz::Int8Donustur(bozuk, v);
    double e = 0, y = 0;
    K(!yz::ModelKabul(b, bozuk, v, e, y) && y > e, "YZ-7 bozuk aday model reddedilir");
    K(!yz::ModelKabul(b, b, v, e, y), "ayni model yeni surum sayilmaz");

    DayanismaMotoru m; Kur(m);
    EgitimSonucu s = m.yenidenEgit();
    K(!s.calisti && !m.modelGeri() && m.modelBilgisi().surum == 1u, "yeterli sonuc yokken egitim baslamaz");
    // 40 sonuc: yakin olmayanlar reddeder
    m.destekciKaydet(D(1u, 0, 0xFFFFu), asm_cekirdek::Paketle_ASM(P(0, 0, 0)));
    for (std::uint32_t i = 2; i < 60; ++i) m.destekciKaydet(D(i, 1, 0xFFu << (i % 9)), asm_cekirdek::Paketle_ASM(P(0, 0, static_cast<int>(i % 5))));
    int sonuc = 0;
    for (int i = 0; i < 60 && sonuc < 40; ++i) {
        const std::uint32_t t = m.talepAc(1u, P(0, 5, 0)); OneriSonucu o;
        if (!m.oner(o, t)) continue;
        if (o.kartlar[0].mesafe > 100) m.reddet(t, o.kartlar[0].ogrNo); else { m.sec(t, o.kartlar[0].ogrNo); m.sonuclandir(t, true); }
        ++sonuc;
    }
    K(m.modelBilgisi().yeniSonuc == 40, "40 etiketli sonuc birikti");
    const yz::UyumModeli onceki = m.model();
    s = m.yenidenEgit();
    std::printf("  yeniden egitim: eski %.5f yeni %.5f kabul %d - %s\n", s.eskiHata, s.yeniHata, s.kabulEdildi ? 1 : 0, s.mesaj.c_str());
    K(s.calisti && (!s.kabulEdildi || s.yeniHata < s.eskiHata), "kabul edilen aday ayrilmis veride daha iyidir");
    K(m.modelBilgisi().yeniSonuc == 0 && m.modelBilgisi().surum == (s.kabulEdildi ? 2u : 1u), "surum ve sayac");
    // FG-12: iki modelli goruntu yuklenir, onceki surume bir kez donulur
    kalicilik::Anlik2 g; m.anlikAl(g); g.modeller.clear(); yz::UyumModeli yeni = onceki; yeni.surum = 9u; yeni.w1[0][0] = static_cast<std::int8_t>(onceki.w1[0][0] ^ 1);
    g.modeller.push_back(yeni); g.modeller.push_back(onceki); std::string uy;
    K(m.anlikYukle(g, uy) && m.model().surum == 9u && m.modelBilgisi().oncekiSurum == 1u && m.modelGeri() && m.model().surum == 1u && m.model().w1[0][0] == onceki.w1[0][0] && !m.modelGeri(), "FG-12 onceki surume donulur");
}

// Yeniden egitim olmadan ogrenme: iki destekcinin toplam kabul ve tamamlama orani ayni, mesafe tercihleri terstir.
static void GecmistenOgrenme() {
    DayanismaMotoru m;
    veri::KampusGrafi g; g.kenarEkle(0, 1, 900, true); g.kenarEkle(0, 2, 100, true); m.grafAta(g);
    std::uint32_t gun = 700u; m.gunAyarla(gun);
    m.destekciKaydet(D(1u, 0), asm_cekirdek::Paketle_ASM(P(0, 0, 0)));
    for (std::uint32_t i = 2; i <= 3; ++i) m.destekciKaydet(D(i, 1), asm_cekirdek::Paketle_ASM(P(0, 0, 0)));
    const yz::UyumModeli once = m.model();
    const auto puan = [&](int bina, int (&p)[2], yz::Gecmis* gc = nullptr) {
        const std::uint32_t t = m.talepAc(1u, P(0, 8, bina)); OneriSonucu o; std::string s;
        const bool ok = m.oner(o, t) && o.kartSayisi == 2;
        for (int i = 0; i < o.kartSayisi; ++i) { p[o.kartlar[i].ogrNo - 2u] = o.kartlar[i].puan; if (gc != nullptr) gc[o.kartlar[i].ogrNo - 2u] = o.kartlar[i].gecmis; }
        return m.geriAl(s) && ok;
    };
    int uzak0[2] = {}, yakin0[2] = {}, uzak1[2] = {}, yakin1[2] = {};
    K(puan(1, uzak0) && puan(2, yakin0) && uzak0[0] == uzak0[1] && yakin0[0] == yakin0[1], "gecmisi olmayan iki es destekci ayni puani alir");
    for (int tur = 0; tur < 4; ++tur) for (int bina = 1; bina <= 2; ++bina) {
        gun += 7u; m.gunAyarla(gun);
        for (std::uint32_t k = 2; k <= 3; ++k) {   // 2: uzagi reddeder, 3: yakini reddeder
            const std::uint32_t t = m.talepAc(1u, P(0, 8, bina)); OneriSonucu o; m.oner(o, t);
            if ((k == 2u) == (bina == 1)) m.reddet(t, k); else { m.sec(t, k); m.sonuclandir(t, true); }
        }
    }
    gun += 7u; m.gunAyarla(gun);
    yz::Gecmis gc[2], gc2[2];
    K(puan(1, uzak1, gc) && puan(2, yakin1), "gecmisten sonra puanlanir");
    std::printf("  gecmisten ogrenme: uzak talep %d/%d -> %d/%d, yakin talep %d/%d -> %d/%d (uzagi reddeden / yakini reddeden)\n", uzak0[0], uzak0[1], uzak1[0], uzak1[1], yakin0[0], yakin0[1], yakin1[0], yakin1[1]);
    K(gc[0].oneri[0] == 4u && gc[0].kabul[0] == 4u && gc[0].oneri[2] == 4u && gc[0].kabul[2] == 0u && gc[0].sonuc == 4u && gc[1].kabul[0] == 0u && gc[1].kabul[2] == 4u, "gecmis mesafe bandina gore tutulur");
    K(uzak1[0] + 10 < uzak1[1] && yakin1[0] > yakin1[1], "ayni oranli iki kisi uzak ve yakin taleplerde farkli puanlanir");
    K(m.model().surum == once.surum && m.model().w1[0][0] == once.w1[0][0], "agirliklar degismeden ogrenilir");
    {   // Yalnizca ret: uzak talebi her reddediste uzak puani duser
        DayanismaMotoru y; y.grafAta(g); y.gunAyarla(700u); y.destekciKaydet(D(1u, 0), asm_cekirdek::Paketle_ASM(P(0, 0, 0))); y.destekciKaydet(D(2u, 1), asm_cekirdek::Paketle_ASM(P(0, 0, 0)));
        int son = 256; bool duser = true; OneriSonucu o;
        for (int i = 0; i < 5; ++i) { const std::uint32_t t = y.talepAc(1u, P(0, 8, 1)); duser = duser && y.oner(o, t) && o.kartlar[0].puan < son; son = o.kartlar[0].puan; std::printf("  %d ret sonrasi uzak puan %d\n", i, son); y.reddet(t, 2u); }
        K(duser, "her ret sonrasinda uzak talebin puani duser");
    }
    {   // Ekrandaki "kayitli sonuclar olmasaydi -> simdi" satirlari
        OgrenmeSatiri l[8]; const int n = m.ogrenilenler(l, 8); const OgrenmeSatiri* a = nullptr; const OgrenmeSatiri* b = nullptr;
        for (int i = 0; i < n; ++i) (l[i].ogrNo == 2u ? a : b) = &l[i];
        K(n == 2 && a != nullptr && b != nullptr && a->oneri == 8 && a->kabul == 4 && a->tamam == 4 && b->kabul == 4, "ogrenilen kisiler ve sayilari");
        // Son oneri yakin binaydi (100 m) ve kosullar esit: baslangic puanlari ayni; simdiki puan motorun verdigi puandir.
        K(n == 2 && a->mesafe > 90 && a->mesafe < 110 && a->onceki == b->onceki && a->simdiki == yakin1[0] && b->simdiki == yakin1[1], "simdiki puan onerideki puanla ayni");
        K(n == 2 && std::abs(l[0].simdiki - l[0].onceki) >= std::abs(l[1].simdiki - l[1].onceki) && m.ogrenilenler(l, 0) == 2, "en cok degisen once");
        DayanismaMotoru y; Kur(y); K(y.ogrenilenler(l, 8) == 0, "sonuc yokken liste bos");
    }
    // Ret geri alininca ve dosyadan yuklenince gecmis aynidir
    std::string s; const std::uint32_t t = m.talepAc(1u, P(0, 8, 1)); OneriSonucu o; m.oner(o, t); m.reddet(t, 3u); m.geriAl(s); m.geriAl(s);
    int p[2] = {};
    K(puan(1, p, gc2) && p[0] == uzak1[0] && p[1] == uzak1[1] && gc2[1].oneri[2] == gc[1].oneri[2], "geri alinan ret gecmisten de silinir");
    kalicilik::Anlik2 a; m.anlikAl(a); DayanismaMotoru m2; m2.grafAta(g); m2.gunAyarla(gun);
    K(m2.anlikYukle(a, s), "gecmis dosyadan kurulur");
    const std::uint32_t t2 = m2.talepAc(1u, P(0, 8, 1)); K(m2.oner(o, t2), "yuklenen motor onerir");
    for (int i = 0; i < o.kartSayisi; ++i) K(o.kartlar[i].puan == uzak1[o.kartlar[i].ogrNo - 2u], "yuklenen gecmis ayni puani verir");
    m.destekciKaydet([&] { yz::DestekciKaydi k; std::uint32_t pk = 0u; m.destekciGetir(2u, k, pk); return k; }(), asm_cekirdek::Paketle_ASM(P(0, 0, 0)));
    K(puan(1, p) && p[0] == uzak1[0], "profil guncellemesi gecmisi silmez");
}

// Surum 2 dosyasi (onceki programin urettigi): kayitlar ve gecmis korunur, model yenisiyle degisir, eski sonuclar egitime girmez.
static void Surum2() {
    const std::string yol = (std::filesystem::u8path(__FILE__).parent_path() / "veri" / "surum2_ornek.bin").string();
    kalicilik::Anlik2 a; std::string u; DayanismaMotoru m; Kur(m);
    K(kalicilik::yukle2(a, yol).basarili() && m.anlikYukle(a, u) && u.find("ağ yapısına") != std::string::npos, "surum 2 dosyasi uyariyla yuklenir");
    K(m.destekciSayisi() == 6 && m.model().surum == yz::BaslangicModeli().surum && m.modelBilgisi().etiketliSonuc == 0, "surum 2: kayitlar var, eksik sonuclar egitimde kullanilmaz");
    OneriSonucu o; int bakilan = 0; bool dogru = true;
    m.gunAyarla(720u);                              // haftalik sinir penceresi kapansin
    const std::uint32_t t = m.talepAc(101u, P(0, 8, 0));
    m.oner(o, t);
    for (int i = 0; i < o.kartSayisi; ++i) {
        std::uint32_t on = 0, ka = 0, so = 0;
        for (const auto& g : a.geriBildirimler) if (g.ogrNo == o.kartlar[i].ogrNo) { ++on; ka += g.sonuc != yz::Sonuc::RET; so += g.sonuc == yz::Sonuc::YARIDA || g.sonuc == yz::Sonuc::TAMAMLANDI; }
        const yz::Gecmis& c = o.kartlar[i].gecmis; ++bakilan;
        dogru = dogru && c.oneri[0] + c.oneri[1] + c.oneri[2] == on && c.kabul[0] + c.kabul[1] + c.kabul[2] == ka && c.sonuc == so;
    }
    K(bakilan == 3 && dogru, "surum 2: kisi gecmisi eski kayitlardan kurulur");
}

// Antigravity incelemesinde bulunan hatalar (gorevler/inceleme_raporu.md); her biri duzeltmeden once basarisizdi.
static void Inceleme() {
    std::string u; OneriSonucu r; TalepBilgisi b;
    {   // B-01, B-02, B-11: surum 1 dosyasi: talep no 0, odunc verilmis ve teslim edilmis talepler, bekleme gunu
        kalicilik::BellekAnlikGoruntu e; e.profiller.push_back({1001u, asm_cekirdek::Paketle_ASM(P(1, 5, 0, 3, BAYRAK_B))});
        const std::uint32_t p = asm_cekirdek::Paketle_ASM(P(1, 5, 0));
        e.talepler.push_back({asm_cekirdek::KomutPaketle_ASM(0u, 1001u, 0u, 0u), p, 5u});
        e.talepler.push_back({asm_cekirdek::KomutPaketle_ASM(1u, 1001u, 8u, 1u), p, 2u});
        e.talepler.push_back({asm_cekirdek::KomutPaketle_ASM(1u, 1001u, 9u, 2u), p, 1u});
        std::vector<std::uint8_t> v; kalicilik::anlikGoruntuSerilestir(e, v); kalicilik::Anlik2 a;
        DayanismaMotoru m; Kur(m);
        K(kalicilik::coz2(v, a).basarili() && m.anlikYukle(a, u), "B-02 surum 1'deki eslesmis talep yuklemeyi engellemez");
        TalepBilgisi l[8];
        K(m.acikTalepler(l, 8) == 2 && m.tamamlananSayisi() == 1 && l[0].no != 0u && l[0].acilisGun == 696u, "B-11 bekleme gunu ve teslim durumu korunur, 0 numara yenilenir");
        K(!m.oner(r) && r.kartSayisi == 0, "B-01 numarasiz eski talep sonsuz donguye sokmaz");
    }
    {   // B-03, B-04
        DayanismaMotoru m; Kur(m);
        m.destekciKaydet(D(1u, 0), asm_cekirdek::Paketle_ASM(P(0, 0, 0))); m.destekciKaydet(D(2u, 1), asm_cekirdek::Paketle_ASM(P(0, 0, 3)));
        const std::uint32_t t1 = m.talepAc(1u, P(0, 14, 0)); m.talepAc(1u, P(0, 3, 0));
        K(m.oner(r) && r.talepNo == t1 && m.oner(r) && r.talepNo == t1, "B-03 onerisi acik kalan talep sirasini kaybetmez");
        m.destekciKaydet(D(2u, 0), asm_cekirdek::Paketle_ASM(P(0, 0, 3)));
        K(!m.sec(t1, 2u) && m.talepGetir(t1, b) && b.destekciNo == 0u, "B-04 yetkinligi kalkan destekci secilemez");
        yz::DestekciKaydi s = D(2u, 1); s.sinavGun = 1 << 2; m.destekciKaydet(s, asm_cekirdek::Paketle_ASM(P(0, 0, 3)));
        K(m.oner(r, t1), "bugun uygun"); m.gunAyarla(702u);
        K(!m.sec(t1, 2u), "B-04 ertesi gun sinavi olan uzak destekci secilemez");
        yz::DestekciKaydi kotu = D(7u, 1); kotu.saat[2] = 0x10000u; K(!m.destekciKaydet(kotu, 0u), "B-23 gecersiz saat biti reddedilir");
    }
    {   // B-05: ilk kayit beklerken defter dolar; ret edilen kisi unutulmaz
        DayanismaMotoru m; Kur(m);
        m.destekciKaydet(D(1u, 0), asm_cekirdek::Paketle_ASM(P(0, 0, 0)));
        for (std::uint32_t i = 2; i < 12; ++i) m.destekciKaydet(D(i, 1), asm_cekirdek::Paketle_ASM(P(0, 0, 1)));
        const std::uint32_t ilk = m.talepAc(1u, P(0, 9, 0)); m.oner(r, ilk); const std::uint32_t ilkD = r.kartlar[0].ogrNo; m.sec(ilk, ilkD);
        const std::uint32_t red = m.talepAc(1u, P(0, 9, 0)); m.oner(r, red); const std::uint32_t redD = r.kartlar[0].ogrNo; m.reddet(red, redD);
        bool hep = true; std::string s;
        for (int i = 0; i < 4200 && hep; ++i) {
            const std::uint32_t t = m.talepAc(1u, P(0, 5, 0)); if (t == 0u) break;
            hep = m.oner(r, t) && m.sec(t, r.kartlar[0].ogrNo) && m.sonuclandir(t, true);
        }
        K(hep && m.tamamlananSayisi() == 4093, "talep numarasi sinirina kadar islem surer");
        for (int i = 0; i < 9; ++i) if (m.oner(r, red)) m.reddet(red, r.kartlar[0].ogrNo);
        K(m.modelBilgisi().etiketliSonuc < 4096 && m.sonuclandir(ilk, true), "B-05 defter doluyken eski bekleyen eslesme sonuclanir");
        kalicilik::Anlik2 a; m.anlikAl(a); DayanismaMotoru m2; Kur(m2);
        K(m2.anlikYukle(a, u) && !m2.oner(r, red) && r.elenen.reddetti == 10, "B-16 defter sikissa da reddedenler dosyada korunur");
    }
    {   // B-09, B-14: 300 aday; en uygun kisi en sonda. Hepsi sinirdayken en az gorevi olan once
        DayanismaMotoru m; Kur(m);
        m.destekciKaydet(D(1u, 0), asm_cekirdek::Paketle_ASM(P(0, 0, 0)));
        for (std::uint32_t i = 2; i <= 300; ++i) { yz::DestekciKaydi k = D(i, 1, 1u); k.aktifGorev = 4; k.oneri = 40; k.kabul = 6; m.destekciKaydet(k, asm_cekirdek::Paketle_ASM(P(0, 0, 3))); }
        yz::DestekciKaydi iyi = D(301u, 1); iyi.oneri = iyi.kabul = iyi.tamam = 40; m.destekciKaydet(iyi, asm_cekirdek::Paketle_ASM(P(0, 0, 0)));
        const std::uint32_t t = m.talepAc(1u, P(0, 9, 0));
        K(m.oner(r, t) && r.uygunAday == 300 && r.kartlar[0].ogrNo == 301u && r.kartlar[0].mesafe == 0, "B-09 255'ten sonraki aday da puanlanir");
        DayanismaMotoru y; Kur(y); y.destekciKaydet(D(1u, 0), asm_cekirdek::Paketle_ASM(P(0, 0, 0)));
        iyi.kabulGun[0] = 699; iyi.kabulGun[1] = 700; iyi.aktifGorev = 2; y.destekciKaydet(iyi, asm_cekirdek::Paketle_ASM(P(0, 0, 0)));
        yz::DestekciKaydi bos = D(302u, 1, 1u); bos.oneri = 9; bos.kabul = 2; bos.kabulGun[0] = 699; bos.kabulGun[1] = 700; y.destekciKaydet(bos, asm_cekirdek::Paketle_ASM(P(0, 0, 3)));
        K(y.oner(r, y.talepAc(1u, P(0, 9, 0))) && r.yogun && r.kartlar[0].ogrNo == 302u && !r.mesaj.empty(), "B-14 hepsi sinirdayken en az gorevi olan once, uyari var");
    }
    {   // B-18, B-08
        DayanismaMotoru m; Kur(m); m.destekciKaydet(D(1u, 0), 0u); bool hep = true;
        for (int i = 0; i < 4200; ++i) { const std::uint32_t x = m.talepAc(1u, P(0, 5, 0)), z = m.talepAc(1u, P(0, 5, 0)); hep = hep && x && z && x != z && m.geriAl(u) && m.geriAl(u); }
        K(hep, "B-18 numaralar geri alma sonrasi tukenmez");
        yz::TalepGirdisi g; const std::uint32_t saat[3] = {1u, 0u, 0u}; g.saat = saat; g.paket = P(0, 5, 0); yz::Aday a; yz::DestekciKaydi k = D(2u, 1); k.oneri = k.kabul = 4; k.tamam = 2; k.aktifGorev = 2;
        yz::AdayDegerlendir(g, k, P(0, 0, 0), 0, 0, 701u, a);
        K(a.oz[yz::OZ_TAMAM_ORANI] == yz::Oran127(2u, 2u), "B-08 suren gorev basarisiz sayilmaz");
    }
    {   // B-11: tutarsiz goruntu reddedilir, bellek degismez
        DayanismaMotoru m; Kur(m); m.destekciKaydet(D(1u, 0), 0u); m.destekciKaydet(D(2u, 1), asm_cekirdek::Paketle_ASM(P(0, 0, 0)));
        const std::uint32_t t = m.talepAc(1u, P(0, 5, 0)); m.oner(r, t); m.sec(t, 2u);
        const auto once = Goruntu(m); kalicilik::Anlik2 a, c; m.anlikAl(a);
        c = a; c.profiller.pop_back(); const bool r1 = m.anlikYukle(c, u);
        c = a; c.destekciler[1].aktifGorev = 0; const bool r2 = m.anlikYukle(c, u);
        c = a; c.modeller[0].carpan[0] = -5; const bool r3 = m.anlikYukle(c, u);
        K(!r1 && !r2 && !r3 && Goruntu(m) == once, "B-11 tutarsiz dosya bellegi degistirmez");
    }
}

static void KontrolVeDosya() {
    log::SistemGunlugu g("veri/test_motor.log");
    KontrolBirimi k(g);
    std::ostringstream os;
    const auto komut = [&](UygulamaOpcode op, int ogr, int kaynak, int durum, std::uint32_t paket = 0u, std::uint32_t* c = nullptr) {
        return k.KomutCalistir(asm_cekirdek::KomutPaketle_ASM(static_cast<std::uint8_t>(op), static_cast<std::uint16_t>(ogr), static_cast<std::uint16_t>(kaynak), static_cast<std::uint8_t>(durum)), paket, 0u, false, os, c);
    };
    std::uint32_t t1 = 0u, t2 = 0u;
    // 1002 kategori 1'de yetkin (ornek veri). Kategori 0'da kimse yok.
    K(komut(UygulamaOpcode::TALEP_EKLE, 1001, 0, 0, asm_cekirdek::Paketle_ASM(P(0, 15, 45)), &t1), "komutla talep");
    K(!komut(UygulamaOpcode::ESLESTIR, 0, 0, 0), "T-17 ESLESTIR adaysiz talebi eslestirmez");
    TalepBilgisi b; K(k.Motor().talepGetir(t1, b) && b.durum == yz::TalepDurumu::ACIK, "T-17 talep acik kalir");
    K(komut(UygulamaOpcode::TALEP_EKLE, 1001, 0, 0, asm_cekirdek::Paketle_ASM(P(1, 9, 45)), &t2), "ikinci talep");
    K(komut(UygulamaOpcode::ESLESTIR, 0, 0, 0) && k.Motor().talepGetir(t2, b) && b.destekciNo == 1002u, "ESLESTIR destekciyi secer; adaysiz talep kuyrugu tikamaz");
    K(komut(UygulamaOpcode::GERIBILDIRIM, 0, static_cast<int>(t2), 2), "sonuc komutu");
    K(komut(UygulamaOpcode::GERI_AL, 0, 0, 0) && k.Motor().talepGetir(t2, b) && b.durum == yz::TalepDurumu::ESLESTI, "sonuc geri alinir");
    K(k.Sayaclar().aktifOdunc == 1u && k.Sayaclar().toplamTeslim == 0u, "geri almadan sonra sayaclar motorla ayni");
    const auto kiyas = MimariKiyasla(4, 16, 8, 3u);
    K(kiyas.dogru && kiyas.kdasCevrim == 52u && kiyas.kda32Cevrim > kiyas.kdasCevrim, "FG-16 iki mimari ayni dogru sonucu verir");
    K(!komut(static_cast<UygulamaOpcode>(11), 0, 0, 0), "gecersiz komut 11");
    K(!komut(UygulamaOpcode::GERIBILDIRIM, 0, static_cast<int>(t2), 6), "B-22 gecersiz sonuc kodu tamamlandi sayilmaz");
    std::uint32_t pk0 = 0u, pk1 = 0u; bool hit = false; k.ProfilBul(1001u, pk0, hit); k.ProfilEkleVeyaGuncelle(1001u + 4096u, pk0);
    K(!komut(UygulamaOpcode::TALEP_EKLE, 1001, 0, 0, asm_cekirdek::Paketle_ASM(P(1, 9, 45))) && k.ProfilBul(1001u, pk1, hit) && pk0 == pk1, "B-17 numara cakismasi profili ezmez");
    const char* yol = "veri/test_motor.bin";
    const std::vector<std::uint8_t> once = Goruntu(k.Motor());
    K(k.Kaydet(yol).basarili(), "dosyaya kaydet");
    komut(UygulamaOpcode::GERI_AL, 0, 0, 0);
    K(k.Yukle(yol).basarili() && Goruntu(k.Motor()) == once, "dosyadan ayni durum");
    // YZ-9: agirlik bolgesinde bir bayt bozuk
    { std::fstream f(yol, std::ios::in | std::ios::out | std::ios::binary); f.seekg(0, std::ios::end); const std::streamoff n = f.tellg(); f.seekg(n - 300); char c = 0; f.read(&c, 1); c = static_cast<char>(c ^ 0x10); f.seekp(n - 300); f.write(&c, 1); }
    K(!k.Yukle(yol).basarili() && Goruntu(k.Motor()) == once, "NG-05 bozuk dosya bellegi degistirmez");
    KontrolBirimi k2(g);
    K(!k2.Yukle(yol).basarili() && k2.Motor().modelBilgisi().surum == 1u, "YZ-9 bozuk dosyada baslangic agirliklari");
    // T-21: surum 1 dosyasi
    kalicilik::BellekAnlikGoruntu eski; eski.profiller.push_back({2026101u, asm_cekirdek::Paketle_ASM(P(1, 5, 45, 3, BAYRAK_B))});
    eski.talepler.push_back({asm_cekirdek::KomutPaketle_ASM(0u, static_cast<std::uint16_t>(2026101u & 0xFFFu), 7u, 0u), asm_cekirdek::Paketle_ASM(P(1, 5, 45, 3)), 2u});
    kalicilik::kalicilikKaydet(eski, "veri/test_motor_v1.bin");
    const auto s = k2.Yukle("veri/test_motor_v1.bin");
    K(s.basarili() && k2.Motor().talepGetir(7u, b) && b.ogrNo == 2026101u && s.mesaj.find("Eski") != std::string::npos, "T-21 surum 1 dosyasi acilir, numara eslenir, uyari verilir");
}

int main() {
    Graf(); Eslesme(); Oncelik(); OncelikYalin(); HaftalikSinir(); GeriAlma(); Model(); GecmistenOgrenme(); Surum2(); Inceleme(); KontrolVeDosya();
    std::printf("test_motor -> Gecen: %d, Kalan: %d\n", gecen, kalan);
    return kalan == 0 ? 0 : 1;
}
