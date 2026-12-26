// Anlam Agi (YZ-11) ve yapay zekanin kendi eslestirmesi (YZ-12, FG-20..22)
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cstring>
#include <map>
#include <string>
#include <vector>
#include "../src/asm_cekirdek/paket_asm.h"
#include "../src/uygulama/kontrol_birimi.h"
#include "../src/yapay_zeka/anlam_agi.h"
#include "../src/yapay_zeka/uyum_agi.h"
using namespace kampus; using namespace kampus::uygulama;
static int gecen = 0, kalan = 0;
static void K(bool k, const char* ad) { if (k) ++gecen; else { ++kalan; std::printf("[FAIL] %s\n", ad); } }
static PaketVerisi P(int kat, int acil, int bina) { return {static_cast<std::uint8_t>(kat), static_cast<std::uint8_t>(acil), static_cast<std::uint8_t>(bina), 4u, 0u}; }

static void Ag() {
    using namespace yz;
    const AnlamModeli& m = AnlamBaslangicModeli(); kda_s::SistolikDizi dizi; Rng r(9u);
    int fark = 0, cevrim = 0;
    std::uint32_t ilk = 0u;
    for (int t = 0; t < 40; ++t) {                         // rastgele girdi: KDA-S ile x86 yolu bit bit ayni
        std::int8_t x[ANLAM_GIRIS]; for (auto& v : x) v = static_cast<std::int8_t>(t < 20 ? r.tam(255) - 127 : (r.tam(12) ? 0 : 60));
        std::int32_t a[ANLAM_CIKTI], b[ANLAM_CIKTI]; kda_s::Olcum o; AnlamPuanla(m, x, a, dizi, &o); AnlamPuanla_ASM(m, x, b);
        fark += std::memcmp(a, b, sizeof(a)) != 0; if (t == 0) ilk = o.cevrim; cevrim += o.cevrim != ilk;
    }
    std::printf("  Anlam Agi: %d girdi, %u cevrim\n", ANLAM_GIRIS, ilk);
    { std::int8_t x[ANLAM_GIRIS]; std::int32_t z[ANLAM_CIKTI]; MetinOznitelik("yarına fizik notu lazım", x); const auto olc = [&](auto f) { double en = 1e9; for (int i = 0; i < 60; ++i) { const auto s = std::chrono::steady_clock::now(); f(); en = (std::min)(en, std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - s).count()); } return en; };
      const double kda = olc([&] { AnlamPuanla(m, x, z, dizi); }), as = olc([&] { AnlamPuanla_ASM(m, x, z); }); std::printf("  bir cumle: KDA-S benzetimi %.2f ms, x86 %.3f ms\n", kda, as); }
    K(fark == 0, "YZ-11 KDA-S ve x86 sonucu bit bit ayni"); K(cevrim == 0 && ilk == 23816u, "cevrim girdiden bagimsiz: 23.816");
    K(MetinSade("ÇĞİÖŞÜ, Yemekhane'de  ıslak!") == "cgiosu yemekhanede islak", "Turkce harfler sadelesir");
    std::int8_t x[ANLAM_GIRIS]; K(MetinOznitelik("", x) == 0 && MetinOznitelik("not lazım", x) > 0, "oznitelik");
    Anlam a; K(!AnlamCikar(m, "", a, dizi) && !AnlamCikar(m, " ,.!? ", a, dizi) && !AnlamCikar(m, "\xFF\xFE\x80", a, dizi), "bos ve anlamsiz metin reddedilir");
    bool sinir = true; for (int t = 0; t < 300; ++t) { std::string s; for (int i = r.tam(300); i > 0; --i) s += static_cast<char>(r.tam(256)); if (AnlamCikar(m, s, a, dizi)) for (int k = 0; k < 3; ++k) sinir = sinir && a.guven[k] >= 0 && a.guven[k] <= 100; sinir = sinir && a.kategori >= 0 && a.kategori < 7 && a.aciliyet >= 0 && a.aciliyet < 4 && a.bina >= 0 && a.bina < 10; }
    K(sinir, "rastgele baytlarda sinir disina cikmaz");
    struct { const char* c; int k, i, b; } S[] = {{"Yarın sınavım var, kütüphanedeyim, veri yapıları notu lazım", 2, 2, 1}, {"Tekerlekli sandalyedeyim, mühendislikte derse çıkmama yardım edecek biri, hemen", 5, 3, 0},
        {"Haftaya lab için breadboard ve multimetre arıyorum, yurttayım", 1, 0, 7}, {"Yemek kartımda para kalmadı, yemekhanenin önündeyim", 4, 1, 4}};
    for (const auto& s : S) { AnlamCikar(m, s.c, a, dizi); if (a.kategori != s.k || a.aciliyet != s.i || a.bina != s.b) std::printf("  %s -> %d %d %d\n", s.c, a.kategori, a.aciliyet, a.bina); K(a.kategori == s.k && a.aciliyet == s.i && a.bina == s.b, "ekrandaki hazir ornek dogru anlasilir"); }
}
static void Kural() {
    using namespace yz;
    const auto k = [](const char* s, int a, int b, int c) { const AnlamKural r = AnlamKuralBul(s); if (r.tahmin[0] != a || r.tahmin[1] != b || r.tahmin[2] != c) std::printf("  %s -> %d %d %d\n", s, r.tahmin[0], r.tahmin[1], r.tahmin[2]); return r.tahmin[0] == a && r.tahmin[1] == b && r.tahmin[2] == c; };
    K(k("KÜTÜPHANEDEYİM, yarın sınav, çıkmış soru?", 2, 2, 1) && k("yemekhanede lab önlüğü lazım hemen", 1, 3, 4), "kural: buyuk harf ve tuzakli yer");
    K(k("bugünlerde dardayım, askıda yemek", 4, 1, 9) && k("şimdiden sağ olun, kitap arıyorum", 0, 1, 9), "kural: bugunlerde ve simdiden acil sayilmaz");
    const AnlamKural bos = AnlamKuralBul("zxq"); K(!bos.bulundu[0] && !bos.bulundu[1] && !bos.bulundu[2] && bos.tahmin[0] == 6 && bos.tahmin[1] == 1 && bos.tahmin[2] == 9, "kural: kelime yoksa varsayilan");
    // Ag ve kural ayrisinca oy sonucu degistirebilir; kural kapatilinca yalniz agin karari kalir.
    kda_s::SistolikDizi dizi; Anlam a, b; int farkli = 0; for (const char* s : {"arkadaşlar acil kitap", "haftaya", "yarın", "hemen gel", "kütüp", "fotokopi", "çok acelem yok ama hemen", "sbf", "satılık not", "kaleci"}) { AnlamCikar(AnlamBaslangicModeli(), s, a, dizi); AnlamCikar(AnlamBaslangicModeli(), s, b, dizi, false); farkli += a.kategori != b.kategori || a.aciliyet != b.aciliyet || a.bina != b.bina || a.guven[0] != b.guven[0]; }
    K(farkli > 0, "kural oyu sonuca katilir");
}
static void Kur(DayanismaMotoru& m, int kisi) {
    veri::KampusGrafi g; for (int i = 0; i < 8; ++i) g.kenarEkle(i, i + 1, 100, true);
    m.grafAta(g); m.gunAyarla(701u);
    for (int i = 0; i < kisi; ++i) { yz::DestekciKaydi k; k.ogrNo = 100u + static_cast<std::uint32_t>(i); k.yetkinlik = 63u; k.saat[0] = k.saat[1] = 0xFFFFFFFFu; k.saat[2] = 0xFFFFu; m.destekciKaydet(k, asm_cekirdek::Paketle_ASM(P(0, 1, i % 9))); }
}
// Ayni kisi iki talepte cevap beklemez; teklif yalnizca ONERILDI durumunda bulunur.
static bool Tutarli(const DayanismaMotoru& m) {
    std::vector<TalepBilgisi> l(256); const int n = m.acikTalepler(l.data(), 256); std::map<std::uint32_t, int> s; bool t = true;
    for (int i = 0; i < n; ++i) { const auto& b = l[static_cast<std::size_t>(i)]; if (b.teklifNo) { t = t && ++s[b.teklifNo] == 1 && b.durum == yz::TalepDurumu::ONERILDI; } else t = t && b.durum != yz::TalepDurumu::ONERILDI; }
    return t;
}
static void Eslestirme() {
    DayanismaMotoru m; Kur(m, 6); OneriSonucu r; TalepBilgisi b; std::string oz;
    const std::uint32_t t1 = m.talepAc(100u, P(2, 9, 1)), t2 = m.talepAc(101u, P(2, 14, 2));
    if (t1 == 0u || t2 == 0u) std::printf("  talepAc: %s\n", m.hata().c_str());
    m.yzAyarla(false);
    K(!m.teklifGonder(r) && !m.teklifGonder(r, t1) && !m.oner(r, t1) && m.topluTeklif(10) == 0 && m.talepGetir(t1, b) && b.teklifNo == 0u && b.durum == yz::TalepDurumu::ACIK, "FG-22 kapaliyken hicbir talep eslesemez");
    m.yzAyarla(true);
    K(m.teklifGonder(r) && r.talepNo == t2 && m.talepGetir(t2, b) && b.teklifNo == r.kartlar[0].ogrNo && b.durum == yz::TalepDurumu::ONERILDI, "FG-21 en acil talebe kisiyi ag secer");
    const std::uint32_t ilk = b.teklifNo;
    K(m.teklifGonder(r, t1) && r.kartlar[0].ogrNo != ilk && r.elenen.teklifBekliyor == 1 && Tutarli(m), "cevap bekleyen kisiye ikinci teklif gitmez");
    K(m.teklifCevap(t2, false, r) && r.kartSayisi > 0 && m.talepGetir(t2, b) && b.teklifNo == r.kartlar[0].ogrNo && b.teklifNo != ilk && Tutarli(m), "ret gelince teklif kendiliginden siradakine gider");
    const std::uint32_t ikinci = b.teklifNo;
    K(m.teklifCevap(t2, true, r) && m.talepGetir(t2, b) && b.durum == yz::TalepDurumu::ESLESTI && b.destekciNo == ikinci && b.teklifNo == 0u, "kabul gelince eslesir");
    K(!m.teklifCevap(t2, true, r) && !m.teklifCevap(9999u, true, r), "teklif yokken cevap reddedilir");
    int ret = 0; while (m.talepGetir(t1, b) && b.teklifNo != 0u && ret < 20) { m.teklifCevap(t1, false, r); ++ret; }
    K(ret > 1 && ret <= 6 && r.kartSayisi == 0 && b.durum == yz::TalepDurumu::ACIK, "aday bitince talep acik kalir");
    K(m.geriAl(oz) && Tutarli(m), "son ret geri alinir");
    {   // Bekleyen teklif dosyada korunur; gecersiz olan yuklenmez
        m.teklifGonder(r, t1); m.talepGetir(t1, b); const std::uint32_t kisi = b.teklifNo; kalicilik::Anlik2 a; m.anlikAl(a); std::string u; DayanismaMotoru y; Kur(y, 0);
        K(kisi != 0u && y.anlikYukle(a, u) && y.talepGetir(t1, b) && b.teklifNo == kisi && Tutarli(y), "teklif yuklenince geri gelir");
        K(y.teklifCevap(t1, true, r) && y.talepGetir(t1, b) && b.durum == yz::TalepDurumu::ESLESTI && b.destekciNo == kisi, "yuklenen teklif kabul edilir");
        K(y.anlikYukle(a, u) && y.teklifCevap(t1, false, r) && y.talepGetir(t1, b) && b.teklifNo != kisi && y.modelBilgisi().etiketliSonuc == m.modelBilgisi().etiketliSonuc + 1, "yuklenen teklif reddedilir ve ret kaydedilir");
        yz::DestekciKaydi k; std::uint32_t pk = 0u; y.anlikYukle(a, u); y.destekciGetir(kisi, k, pk); k.yetkinlik = 0u; y.destekciKaydet(k, pk);
        K(!y.teklifCevap(t1, true, r) && y.talepGetir(t1, b) && b.teklifNo != kisi && Tutarli(y), "uygunlugunu yitiren kisi kabul edemez, teklif duser");
        const auto dene = [&](std::uint32_t no) { kalicilik::Anlik2 x = a; for (auto& k : x.talepler) if (k.destekciNo == kisi && k.geriBildirimSirasi == 0xFFFFFFFFu) k.destekciNo = no; return y.anlikYukle(x, u) && y.talepGetir(t1, b) && b.teklifNo == 0u && b.durum == yz::TalepDurumu::ACIK; };
        K(dene(999999u) && dene(100u), "kayitsiz kisi veya talep sahibi teklif alamaz");
    }

    DayanismaMotoru k; Kur(k, 60); yz::Rng z(4u); std::vector<std::uint32_t> no; int bozuk = 0, kabul = 0;
    for (int i = 0; i < 40; ++i) no.push_back(k.talepAc(100u + static_cast<std::uint32_t>(z.tam(60)), P(z.tam(6), 1 + z.tam(15), z.tam(9))));
    const int g = k.topluTeklif(50); K(g == 40 && Tutarli(k), "40 talebe 40 farkli kisi");
    K(k.topluTeklif(50) == 0, "bekleyen teklif varken yenisi gitmez");
    for (int i = 0; i < 4000; ++i) {
        const std::uint32_t t = no[static_cast<std::size_t>(z.tam(40))];
        switch (z.tam(6)) { case 0: k.teklifGonder(r, t); break; case 1: case 2: kabul += k.teklifCevap(t, true, r); break; case 3: k.teklifCevap(t, false, r); break; case 4: k.geriAl(oz); break; default: k.sonuclandir(t, z.tam(2) != 0); }
        bozuk += !Tutarli(k);
    }
    if (bozuk) std::printf("  tutarsiz adim: %d\n", bozuk);
    K(bozuk == 0 && kabul > 20, "YZ-12 4000 rastgele adimda hic kimsede iki bekleyen teklif yok");
}
int main() {
    Ag(); Kural(); Eslestirme();
    log::SistemGunlugu gn("veri/test_anlam.log"); KontrolBirimi kb(gn); yz::Anlam a; K(kb.MetinAnla("yarına fizik notu lazım", a) && a.kategori == 2, "MetinAnla");
    kb.Motor().yzAyarla(false); K(!kb.MetinAnla("yarına fizik notu lazım", a), "kapaliyken cumle anlasilmaz");
    std::printf("test_anlam -> Gecen: %d, Kalan: %d\n", gecen, kalan);
    return kalan == 0 ? 0 : 1;
}
