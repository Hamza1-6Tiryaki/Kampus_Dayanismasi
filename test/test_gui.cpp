// Arayuz tiklama akisi: dugmeler gercekten motoru degistiriyor mu? (Cizim yapilmaz.)
#include <chrono>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <string>
#include "../src/asm_cekirdek/paket_asm.h"
#include "../src/gui/gui_durum.h"
#include "../src/gui/dosya_yukle.h"
#include "../src/gui/ekran_oneri.h"
#include "../src/gui/ekran_kdas.h"
#include "../src/gui/ekran_model.h"
#include "../src/gui/ekran_yardim.h"
#include "../src/gui/ekran_hesap.h"
#include "../src/gui/ekran_ogrenci_akis.h"
#include "../src/yapay_zeka/uyum_agi.h"
using namespace gui; using namespace kampus;
// Ekran .cpp dosyalarindaki yerel kimliklerle ayni degerler
enum { HIT_KDAS_BASA_DON = HIT_KDAS_BASE + 1, HIT_KDAS_ILERLE, HIT_KDAS_SONA_GIT, HIT_MODEL_YENIDEN_EGIT = HIT_MODEL_BASE + 1,
       HIT_FORM_BINA_BASE = HIT_OGR_FORM_BASE + 20, HIT_FORM_SAAT_BASE = HIT_OGR_FORM_BASE + 60,
       HIT_FORM_KAYDET = HIT_OGR_FORM_BASE + 100, HIT_FORM_YAYINLA, HIT_ONERI_TAMAMLANDI = HIT_ONERI_BASE + 4, HIT_ONERI_YARIDA,
       HIT_ONERI_SEC_BASE = HIT_ONERI_BASE + 30, HIT_ONERI_RED_BASE = HIT_ONERI_BASE + 40 };
static int gecen = 0, kalan = 0;
static void K(bool k, const char* ad) { if (k) ++gecen; else { ++kalan; std::printf("[FAIL] %s\n", ad); } }
static void Yaz(GuiDurum& d, const char* s) { for (; *s; ++s) KlavyeKarakterIsle(d, static_cast<wchar_t>(*s)); }
static std::wstring DosyaYaz(const wchar_t* ad, const std::string& s) { const auto y = std::filesystem::absolute(std::filesystem::path(L"veri") / ad); std::ofstream(y, std::ios::binary) << s; return y.wstring(); }
static std::vector<std::uint8_t> Goruntu(GuiDurum& d) { kalicilik::Anlik2 a; d.sistem.Motor().anlikAl(a); std::vector<std::uint8_t> v; kalicilik::serilestir2(a, v); return v; }
static void DosyadanYukleme() {
    static GuiDurum d; DemoBaslat(d, 0); auto& m = d.sistem.Motor();
    const auto kok = std::filesystem::u8path(__FILE__).parent_path().parent_path() / "ornek_veri";
    const std::wstring ogr = (kok / "ogrenciler.csv").wstring(), tal = (kok / "talepler.csv").wstring();
    auto once = Goruntu(d);
    // Uygun olmayan dosyalar hicbir seyi degistirmez
    const std::wstring bozuk = DosyaYaz(L"bozuk.csv", "ad;soyad\nAli;Veli\n"), hepsiHatali = DosyaYaz(L"hatali.csv", "ogrenci_no;bina;donem;yetkinlik;bos_saat\nabc;1;2;not;hepsi\n5;99;2;not;hepsi\n");
    K(!DosyadanYukle(d, {ogr, bozuk}, true).basarili && Goruntu(d) == once, "taninmayan dosya varsa hicbiri yuklenmez");
    K(!DosyadanYukle(d, {L"veri/a.xlsx"}, true).basarili && !DosyadanYukle(d, {L"veri/olmayan.csv"}, true).basarili && Goruntu(d) == once, "xlsx ve olmayan dosya reddedilir");
    auto s = DosyadanYukle(d, {hepsiHatali}, true);
    std::uint32_t pk = 0u; bool hit = false;
    K(!s.basarili && Goruntu(d) == once && m.bugun() == 10u && d.sistem.ProfilBul(1001u, pk, hit) && s.ayrinti.find("Satır 2") != std::string::npos && s.ayrinti.find("Satır 3") != std::string::npos, "hepsi hataliysa silinen veri geri gelir, satir no soylenir");
    K(!DosyadanYukle(d, {tal}, true).basarili && Goruntu(d) == once, "ogrencisi olmayan talep dosyasi veriyi silmez");
    // Ornek dosyalar, ters sirada secilse de. Kullanici dosyalari baska sayida uretebilir: beklenen sayi satir sayisidir.
    const auto satir = [](const std::wstring& y) { std::ifstream f(std::filesystem::path(y), std::ios::binary); int n = -1; for (std::string s; std::getline(f, s);) n += !s.empty() && s != "\r"; return n; };
    const int beklenenOgr = satir(ogr), beklenenTal = satir(tal), sonSayfa = (beklenenTal + 7) / 8 - 1;
    s = DosyadanYukle(d, {tal, ogr}, true);
    std::printf("  %s\n", s.ozet.c_str());
    K(s.basarili && m.destekciSayisi() == beklenenOgr && static_cast<int>(d.canliTalepler.size()) == beklenenTal && beklenenOgr >= 500 && beklenenTal >= 300 && s.ozet.find("atlandı") == std::string::npos, "ornek dosyalar eksiksiz yuklenir");
    yz::DestekciKaydi k; K(!m.destekciGetir(1001u, k, pk), "temizle secilince demo ogrencileri kalmaz");
    int bekleyen = 0; for (const auto& t : d.canliTalepler) bekleyen += t.bekleme > 0; K(bekleyen > 100, "bekleme gunleri okunur");
    // Sayfalama: sayfa basina 8 talep; ikinci sayfanin ilk satiri 9. taleptir
    EkranOgrenciAkisTikla(d, HIT_OGR_AKIS_BASE + 15, false); const std::uint32_t yedinci = d.canliTalepler[8].kaynakId;
    d.sunumModu = true; EkranOgrenciAkisTikla(d, HIT_OGR_AKIS_BASE + 60, false); d.sunumModu = false; K(d.talepSayfa == 1 && d.seciliTalepNo == yedinci, "ikinci sayfadaki kart dogru talebi acar");
    for (int i = 0; i < 700; ++i) EkranOgrenciAkisTikla(d, HIT_OGR_AKIS_BASE + 15, false); K(d.talepSayfa == sonSayfa, "son sayfada durur");
    {   // Arama: yazildikca daralir. Beklenen sonuc listeden ayrica sayilir; dugmeyle dogru talebin acildigi sonda denenir
        const int ARA = HIT_INPUT_ARAMA, SIL = HIT_OGR_AKIS_BASE + 13, FILTRE = HIT_OGR_AKIS_BASE + 20;
        const auto ara = [&](const wchar_t* w) { d.aktifEkran = EKRAN_TALEPLER; EkranOgrenciAkisTikla(d, SIL, false); for (; *w; ++w) KlavyeKarakterIsle(d, *w); };
        const auto bulunan = [&] { std::vector<std::uint32_t> v; for (const auto* t : TalepListesi(d)) v.push_back(t->kaynakId); return v; };
        const auto beklenen = [&](auto kosul) { std::vector<std::uint32_t> v; for (const auto& t : d.canliTalepler) if (kosul(t)) v.push_back(t.kaynakId); return v; };
        const auto veri = Goruntu(d); const AktifTalepKart h = d.canliTalepler[300];
        ara(L"x"); K(d.talepArama == L"x" && d.talepSayfa == 0 && bulunan().empty(), "uymayan aramada liste bos, ilk sayfaya donulur");
        const auto not_ = beklenen([](const auto& t) { return t.bina == 1u && t.kat == 2u; });
        ara(L"kutuphane NOTU"); K(!not_.empty() && bulunan() == not_, "tur ve bina birlikte aranir, sira korunur"); ara(L"KÜTÜPHANE notu"); K(bulunan() == not_, "Turkce harf ve buyukluk farki onemsiz");
        ara(L"b1"); EkranOgrenciAkisTikla(d, FILTRE + 3, false); K(bulunan() == not_ && d.talepArama == L"b1", "arama kategori filtresiyle birlikte calisir"); EkranOgrenciAkisTikla(d, FILTRE, false);
        ara((L"#" + std::to_wstring(h.kaynakId)).c_str()); K(bulunan() == beklenen([&](const auto& t) { return t.kaynakId == h.kaynakId || t.ogrNo == h.kaynakId || t.teklifNo == h.kaynakId; }), "# ile yalniz tam numara bulunur");
        ara(L"15"); auto v = bulunan(); const auto on = [](std::uint32_t n) { return n == 15u || n / 10u == 15u || n / 100u == 15u; }; auto b15 = beklenen([&](const auto& t) { return on(t.kaynakId); }); K(!v.empty() && v[0] == 15u && v.size() == b15.size(), "numarasi tam yazilan talep basta, sonra 15 ile baslayanlar");
        ara(std::to_wstring(h.ogrNo).c_str()); v = bulunan(); K(v == beklenen([&](const auto& t) { return t.ogrNo == h.ogrNo || t.teklifNo == h.ogrNo || t.destekciNo == h.ogrNo; }) && !v.empty(), "ogrenci numarasiyla isteyen ve teklif sahibi bulunur");
        ara(L"0"); K(bulunan().empty(), "0 her seyle eslesmez"); ara(L"#"); K(bulunan().size() == d.canliTalepler.size(), "yalniz # listeyi daraltmaz");
        ara(L"kitap"); const std::size_t n = d.talepArama.size(); KlavyeKarakterIsle(d, L'\b'); K(d.talepArama.size() == n - 1u, "Backspace siler"); KlavyeKarakterIsle(d, 27); KlavyeKarakterIsle(d, L'z'); K(d.odakliGirdiId == -1 && d.talepArama.size() == n - 1u, "Esc kutudan cikar");
        EkranOgrenciAkisTikla(d, ARA, false); d.aktifEkran = EKRAN_ROTA; KlavyeKarakterIsle(d, L'z'); K(d.talepArama.size() == n - 1u, "baska ekranda aramaya yazilmaz");
        ara((L"#" + std::to_wstring(h.kaynakId)).c_str()); OturumKapat(d); EkranOgrenciAkisTikla(d, HIT_OGR_AKIS_BASE + 40, false); K(d.aktifEkran == EKRAN_HESAP && d.odakliGirdiId == HIT_INPUT_YARDIM_OGR, "girissiz ustlenme giris kutusuna goturur");
        std::uint32_t kisi = 0u; for (std::uint32_t i = 1u; i < 200u && !kisi; ++i) if (2026000u + i != h.ogrNo && m.destekciGetir(2026000u + i, k, pk) && k.aktifGorev < 5u) kisi = 2026000u + i; d.aktifEkran = EKRAN_TALEPLER; K(Goruntu(d) == veri, "arama veriyi degistirmez");
        OturumAc(d, kisi); EkranOgrenciAkisTikla(d, HIT_OGR_AKIS_BASE + 40, false); uygulama::TalepBilgisi b; K(m.talepGetir(h.kaynakId, b) && b.destekciNo == kisi && b.durum == yz::TalepDurumu::ESLESTI && d.odakliGirdiId == -1, "arama sonucundan dogru talep ustlenilir"); SonIslemiGeriAl(d); OturumKapat(d); EkranOgrenciAkisTikla(d, SIL, false); d.odakliGirdiId = -1;
    }
    // .bin olarak kaydet, baska oturumda (demo takvimi) ac: bekleme gunleri korunur
    K(d.sistem.Kaydet("veri/buyuk.bin").basarili(), "kaydedilir"); once = Goruntu(d);
    static GuiDurum d2; DemoBaslat(d2, 0); s = DosyadanYukle(d2, {std::filesystem::absolute(L"veri/buyuk.bin").wstring()}, false);
    K(s.basarili && Goruntu(d2) == once && d2.sistem.Motor().bugun() == m.bugun(), ".bin secilen yoldan yuklenir, takvim uyar");
    s = DosyadanYukle(d2, {DosyaYaz(L"sahte.bin", "KDA")}, false); K(!s.basarili && s.ayrinti.find("Mevcut verilerin korunuyor") != std::string::npos && s.ayrinti.find("yedek") != std::string::npos && Goruntu(d2) == once, "bozuk .bin veriyi degistirmez");
    // Ekleme kipi, virgul + tirnak, Windows-1254 ve UTF-16, sutun sirasi serbest, guncelleme gecmisi korur
    DemoBaslat(d, 0); m.destekciGetir(1004u, k, pk); const std::uint32_t oneri = k.oneri;
    s = DosyadanYukle(d, {DosyaYaz(L"karisik.csv", "\xD6\xD0RENC\xDD_NO,Yetkinlik,D\xF6nem,Bina,Bo\xFE_Saat,S\xFDnav_G\xFCn\xFC\r\n1004,\"kitap,Ders Notu\",7,B3,\"Pzt 08:00-10:00,\xC7" "ar 22-24\",Sal\r\n\r\n55,hepsi,2,0,Cuma,\r\n56,resim,2,0,Cum,\r\n57,not,2,0,Pzt 12-9,\r\n")}, false);
    K(m.destekciGetir(1004u, k, pk) && k.oneri == oneri && k.yetkinlik == 5u && k.saat[0] == 3u && k.saat[1] == 0xC000u && k.saat[2] == 0u && k.sinavGun == 2u && asm_cekirdek::Coz_ASM(pk).bina == 3u && asm_cekirdek::Coz_ASM(pk).donem == 7u, "Windows-1254, virgul ve tirnak; gecmis korunur");
    K(m.destekciGetir(55u, k, pk) && k.yetkinlik == 63u && k.saat[2] == 0xFFFFu && k.saat[0] == 0u && !m.destekciGetir(56u, k, pk) && !m.destekciGetir(57u, k, pk) && m.destekciSayisi() == 15 && s.ayrinti.find("Satır 5") != std::string::npos && s.ayrinti.find("Satır 6") != std::string::npos, "hatali satirlar atlanir, bos satir sayilir");
    std::string u16 = "\xFF\xFE"; for (char c : std::string("ogrenci_no\tkategori\taciliyet\tbina\n55\trefakat\t9\t2\n55\tnot\t16\t2\n99999\tnot\t5\t2\n")) { u16 += c; u16 += '\0'; }
    s = DosyadanYukle(d, {DosyaYaz(L"utf16.txt", u16)}, false);
    K(s.basarili && d.canliTalepler.size() == 7u && s.ayrinti.find("1 talep açıldı, 2 satır atlandı") != std::string::npos, "UTF-16 ve sekme; gecersiz aciliyet ve kayitsiz ogrenci atlanir");
    // Cok veri: 20.000 ogrenci, 4.200 talep (sinir 4.095)
    std::string o = "ogrenci_no;bina;donem;yetkinlik;bos_saat\n", t = "ogrenci_no;kategori;aciliyet;bina\n"; yz::Rng r(5u);
    for (int i = 1; i <= 20000; ++i) o += std::to_string(i) + ";" + std::to_string(r.tam(9)) + ";" + std::to_string(1 + r.tam(8)) + ";" + std::to_string(r.tam(6)) + "|" + std::to_string(r.tam(6)) + ";Pzt 08-1" + std::to_string(r.tam(10)) + "\n";
    for (int i = 0; i < 4200; ++i) t += std::to_string(1 + r.tam(20000)) + ";" + std::to_string(r.tam(6)) + ";" + std::to_string(1 + r.tam(15)) + ";" + std::to_string(r.tam(9)) + "\n";
    const std::wstring bo = DosyaYaz(L"buyuk_ogr.csv", o), bt = DosyaYaz(L"buyuk_tal.csv", t);
    const auto sure = [](auto f) { const auto a = std::chrono::steady_clock::now(); f(); return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - a).count(); };
    const double y = sure([&] { s = DosyadanYukle(d, {bo, bt}, true); }), z = sure([&] { CanliOzetYenile(d); }), q = sure([&] { OneriEkraniAc(d, 0u); });
    std::printf("  20.000 ogrenci + 4.095 talep: yukleme %.0f ms, ekran yenileme %.0f ms, destekci bul %.0f ms\n", y, z, q);
    K(s.basarili && m.destekciSayisi() == 20000 && d.canliTalepler.size() == 4095u && s.ozet.find("105 satır atlandı") != std::string::npos && d.sonOneri.kartSayisi == 3, "20.000 ogrenci ve talep siniri");
}
static void YardimIste() {
    static GuiDurum d; DemoBaslat(d, 0); auto& m = d.sistem.Motor(); uygulama::TalepBilgisi b; const int ANLA = HIT_YARDIM_BASE + 10, AC = HIT_YARDIM_BASE + 11, ALAN = HIT_YARDIM_BASE + 30, YZ = HIT_MODEL_BASE + 4;
    K(d.aktifEkran == EKRAN_YARDIM && d.oturumNo == 0u && d.yardimOgrStr.empty(), "program Yardim Iste ekraniyla, giris yapilmadan acilir"); d.yardimOgrStr = "1001";
    const auto yaz = [](const wchar_t* s) { for (; *s; ++s) KlavyeKarakterIsle(d, *s); };
    EkranYardimTikla(d, HIT_INPUT_METIN, false); yaz(L"Yarın sınavım var, kütüphanedeyim, fizik notu lazımx"); KlavyeKarakterIsle(d, L'\b'); KlavyeKarakterIsle(d, L'\r');
    K(d.yardimMetin == L"Yarın sınavım var, kütüphanedeyim, fizik notu lazım" && d.yardimVar && d.yardimAnlam.kategori == 2 && d.yardimAnlam.aciliyet == 2 && d.yardimAnlam.bina == 1, "Turkce cumle yazilir, Enter ile anlasilir");
    const std::size_t once = d.canliTalepler.size();
    K(EkranYardimTikla(d, AC, false) && d.canliTalepler.size() == once + 1u && d.aktifEkran == EKRAN_HESAP && !d.hesapMesaji.empty() && m.talepGetir(d.seciliTalepNo, b) && b.ogrNo == 1001u && b.teklifNo == d.sonOneri.kartlar[0].ogrNo && asm_cekirdek::Coz_ASM(b.paket32).kategori == 2u && asm_cekirdek::Coz_ASM(b.paket32).bina == 1u, "talep acilir ve ag teklifi kendisi gonderir");
    // Elle duzeltme, kategori bulunamazsa acilmaz, bina yoksa profilden
    EkranYardimTikla(d, HIT_YARDIM_BASE + 20, false); d.yardimAnlam.kategori = 6; const auto g = Goruntu(d); K(!EkranYardimTikla(d, AC, false) && Goruntu(d) == g, "yardim istegi degilse talep acilmaz");
    EkranYardimTikla(d, ALAN + 1, false); d.yardimAnlam.bina = 9; K(d.yardimAnlam.kategori == 0 && d.yardimElle[0] && EkranYardimTikla(d, AC, false) && m.talepGetir(d.seciliTalepNo, b), "okla duzeltilen kategoriyle acilir");
    yz::DestekciKaydi k; std::uint32_t pk = 0u; m.destekciGetir(1001u, k, pk); K(asm_cekirdek::Coz_ASM(b.paket32).bina == asm_cekirdek::Coz_ASM(pk).bina, "bina soylenmezse profilden alinir");
    K(d.oturumNo == 1001u, "talebi acan kisi giris yapmis olur"); OturumKapat(d); d.yardimOgrStr = "4000000"; EkranYardimTikla(d, HIT_YARDIM_BASE + 20, false); K(!EkranYardimTikla(d, AC, false), "kayitsiz ogrenci talep acamaz");
    {   // Kaydol: numara dolu profil ekrani, kayittan sonra ayni cumleye donus
        const int KAYDOL = HIT_YARDIM_BASE + 13; const std::wstring metin = d.yardimMetin; const int kat = d.yardimAnlam.kategori; const int kisi = m.destekciSayisi(); const std::size_t talep = d.canliTalepler.size();
        K(EkranYardimTikla(d, KAYDOL, false) && d.aktifEkran == EKRAN_FORM && d.formOgrNo == "4000000" && d.formBina == static_cast<std::uint32_t>(d.yardimAnlam.bina) && d.formYetkinlik == 0u && d.formSaat[0] == 0u, "Kaydol numara dolu ve ornek bilgiler bos olarak profil ekranini acar"); K(EkranOgrenciFormTikla(d, HIT_HESAP_BASE + 8, false) && d.aktifEkran == EKRAN_FORM && !d.formHataMesaji.empty(), "kayit bitmeden Islerim acilmaz");
        K(EkranOgrenciFormTikla(d, HIT_FORM_YAYINLA, false) && d.aktifEkran == EKRAN_YARDIM && m.destekciSayisi() == kisi && d.canliTalepler.size() == talep && d.yardimVar, "Vazgec kaydetmeden ve talep acmadan doner");
        EkranYardimTikla(d, KAYDOL, false); EkranOgrenciFormTikla(d, HIT_FORM_KAYDET, false);
        K(d.aktifEkran == EKRAN_YARDIM && m.destekciSayisi() == kisi + 1 && d.yardimMetin == metin && d.yardimVar && d.yardimAnlam.kategori == kat && d.yardimOgrStr == "4000000" && !EkranYardimTikla(d, KAYDOL, false), "kayittan sonra cumleye doner");
        K(EkranYardimTikla(d, AC, false) && m.talepGetir(d.seciliTalepNo, b) && b.ogrNo == 4000000u && b.teklifNo != 0u, "yeni kayitli ogrencinin talebi eslesir");
        d.aktifEkran = EKRAN_FORM; EkranOgrenciFormTikla(d, HIT_FORM_KAYDET, false); K(d.aktifEkran == EKRAN_FORM && d.oturumNo == 4000000u, "normal kayit ekran degistirmez");
    }
    d.yardimOgrStr = "1001";
    while (OtoEslestir(d, 5.0)) {} int teklif = 0; for (const auto& t : d.canliTalepler) { teklif += t.teklifNo != 0u; m.talepGetir(t.kaynakId, b); teklif -= b.teklifNo != t.teklifNo; } K(teklif == static_cast<int>(d.canliTalepler.size()) && !OtoEslestir(d, 5.0), "butun talepler dugmesiz, kendiliginden eslesir");
    // Kapatma testi
    DemoBaslat(d, 0); EkranModelTikla(d, YZ, false); d.yardimMetin = L"yarına fizik notu lazım"; EkranYardimTikla(d, ANLA, false); OneriEkraniAc(d, 0u); K(!OtoEslestir(d, 50.0), "kapaliyken otomatik eslestirme durur");
    teklif = 0; for (const auto& t : d.canliTalepler) teklif += t.durum != yz::TalepDurumu::ACIK; K(!d.yardimVar && teklif == 0 && d.canliTalepler.size() == 6u, "yapay zeka kapaliyken ne anlama ne eslestirme var");
    EkranModelTikla(d, YZ, false); EkranYardimTikla(d, ANLA, false); K(d.yardimVar && m.yzAcik() && OtoEslestir(d, 5.0), "yeniden acilinca calisir");
}
// Teklif, secilen kisinin hesabinda gorunur ve yalnizca orada cevaplanir.
static void Hesap() {
    static GuiDurum d; DemoBaslat(d, 0); auto& m = d.sistem.Motor(); uygulama::TalepBilgisi b; const int CIK = HIT_HESAP_BASE + 2, KABUL = HIT_HESAP_BASE + 4, RED = HIT_HESAP_BASE + 5;
    const auto gir = [&](std::uint32_t no) { if (d.oturumNo) EkranHesapTikla(d, CIK, false); d.aktifEkran = EKRAN_HESAP; EkranHesapTikla(d, HIT_INPUT_YARDIM_OGR, false); d.yardimOgrStr.clear(); Yaz(d, std::to_string(no).c_str()); KlavyeKarakterIsle(d, L'\r'); return no != 0u && d.oturumNo == no; };
    K(!gir(0) && !gir(7777777) && !d.hesapMesaji.empty() && gir(1001), "yalnizca kayitli numara giris yapar, Enter ile");
    OneriEkraniAc(d, 0u); const std::uint32_t t = d.seciliTalepNo; m.talepGetir(t, b); const std::uint32_t ilk = b.teklifNo; auto g = Goruntu(d);
    K(ilk != 0u && ilk != 1001u && GelenTeklifSayisi(d) == 0, "teklif baskasina gitti");
    EkranOneriTikla(d, HIT_ONERI_SEC_BASE, false); EkranOneriTikla(d, HIT_ONERI_RED_BASE, false); EkranHesapTikla(d, KABUL, false); EkranHesapTikla(d, RED, false); EkranOneriTikla(d, HIT_ONERI_BASE + 50, false);
    K(Goruntu(d) == g && d.oturumNo == 1001u, "baskasinin teklifini kimse cevaplayamaz");
    EkranHesapTikla(d, CIK, false); EkranOneriTikla(d, HIT_ONERI_SEC_BASE, false); EkranHesapTikla(d, KABUL, false); K(Goruntu(d) == g, "giris yapmadan cevap verilemez");
    // Kaydet, programi yeniden ac: teklif ayni kiside durur
    K(d.sistem.Kaydet("veri/hesap.bin").basarili(), "bekleyen teklifle kaydedilir");
    static GuiDurum d2; DemoBaslat(d2, 0); DosyadanYukle(d2, {std::filesystem::absolute(L"veri/hesap.bin").wstring()}, false);
    K(Goruntu(d2) == g && OturumAc(d2, ilk) && GelenTeklifSayisi(d2) == 1 && EkranHesapTikla(d2, KABUL, false) && d2.sistem.Motor().talepGetir(t, b) && b.durum == yz::TalepDurumu::ESLESTI && b.destekciNo == ilk, "teklif dosyada korunur ve kabul edilebilir");
    // Ret: teklif siradaki kisinin hesabina gecer
    K(gir(ilk) && GelenTeklifSayisi(d) == 1 && EkranHesapTikla(d, RED, false) && GelenTeklifSayisi(d) == 0 && m.talepGetir(t, b) && b.teklifNo != 0u && b.teklifNo != ilk, "ret eden kisinin teklifi kalkar, siradakine gider");
    const std::uint32_t ikinci = b.teklifNo; K(gir(ikinci) && GelenTeklifSayisi(d) == 1 && EkranHesapTikla(d, KABUL, false) && m.talepGetir(t, b) && b.destekciNo == ikinci && GelenTeklifSayisi(d) == 0, "ikinci kisi kendi hesabindan kabul eder");
    d.sunumModu = true; OneriEkraniAc(d, 0u); m.talepGetir(d.seciliTalepNo, b); K(EkranOneriTikla(d, HIT_ONERI_BASE + 50, false) && d.oturumNo == b.teklifNo && d.aktifEkran == EKRAN_HESAP, "sunumda teklif alan kisinin hesabina gecilir"); d.sunumModu = false;
    EkranHesapTikla(d, CIK, false); d.yardimOgrStr = "4000001"; K(EkranHesapTikla(d, HIT_HESAP_BASE + 3, false) && d.aktifEkran == EKRAN_FORM && EkranOgrenciFormTikla(d, HIT_FORM_KAYDET, false) && d.oturumNo == 4000001u && d.aktifEkran == EKRAN_HESAP, "hesap ekranindan kayit ve giris");
    DemoBaslat(d, 0); K(d.oturumNo == 0u, "veri degisince oturum kapanir");
}
// Kisi kendisine gelmemis isi de alabilir; sonucu yardim isteyen isaretler; biten is iki tarafin gecmisinde gorunur.
static void Ustlenme() {
    static GuiDurum d; DemoBaslat(d, 0); auto& m = d.sistem.Motor(); uygulama::TalepBilgisi b; while (OtoEslestir(d, 50.0)) {}
    const int UST = HIT_OGR_AKIS_BASE + 40, TAMAM = HIT_HESAP_BASE + 20, BIRAK = HIT_HESAP_BASE + 50, ONERI = HIT_HESAP_BASE + 60, BITTI = HIT_HESAP_BASE + 80; const auto g = Goruntu(d);
    EkranOgrenciAkisTikla(d, UST, false); K(Goruntu(d) == g && d.aktifEkran == EKRAN_HESAP && !d.hesapMesaji.empty(), "giris yoksa ustlenmek giris ekranina goturur");
    // Baskasina teklif edilmis isi al
    const AktifTalepKart ilk = d.canliTalepler[0]; std::uint32_t kisi = 0u; for (std::uint32_t n = 1001u; n <= 1014u && !kisi; ++n) { yz::DestekciKaydi k; std::uint32_t p; if (m.destekciGetir(n, k, p) && n != ilk.ogrNo && n != ilk.teklifNo && k.aktifGorev < 4u && ((k.yetkinlik >> ilk.kat) & 1u) == 0u) { bool mesgul = false; for (const auto& t : d.canliTalepler) mesgul = mesgul || t.teklifNo == n; if (!mesgul) kisi = n; } }
    K(kisi != 0u && ilk.teklifNo != 0u && OturumAc(d, kisi) && EkranOgrenciAkisTikla(d, UST, false) && m.talepGetir(ilk.kaynakId, b) && b.durum == yz::TalepDurumu::ESLESTI && b.destekciNo == kisi && b.teklifNo == 0u, "teklifi baskasinda bekleyen ve yetkinligi olmayan isi de ustlenebilir");
    const auto g2 = Goruntu(d); EkranOgrenciAkisTikla(d, UST, false); K(Goruntu(d) == g2, "eslesmis is yeniden alinamaz"); OturumAc(d, ilk.ogrNo); K(!m.ustlen(d.canliTalepler[0].kaynakId, d.canliTalepler[0].ogrNo), "kendi talebini ustlenemez");
    // Birakma: yapay zeka yeni birini bulur, birakan kisiye yeniden gitmez
    OturumAc(d, kisi); K(EkranHesapTikla(d, BIRAK, false) && m.talepGetir(ilk.kaynakId, b) && b.durum == yz::TalepDurumu::ACIK, "birakilan is yeniden acilir"); while (OtoEslestir(d, 50.0)) {} m.talepGetir(ilk.kaynakId, b); K(b.teklifNo != 0u && b.teklifNo != kisi, "birakilan is kendiliginden baskasina gider");
    // Uygun isler: sirali, kendi talebi yok, ustlenilebilir
    std::uint32_t aday = 0u; for (std::uint32_t n = 1001u; n <= 1014u && !aday; ++n) if (OturumAc(d, n) && d.uygunIsSayisi > 1) aday = n;
    bool sirali = aday != 0u; for (int i = 0; i < d.uygunIsSayisi; ++i) { m.talepGetir(d.uygunIsler[i].talepNo, b); sirali = sirali && b.ogrNo != aday && b.teklifNo != aday && b.durum != yz::TalepDurumu::ESLESTI && (i == 0 || d.uygunIsler[i].puan <= d.uygunIsler[i - 1].puan); } K(sirali, "uygun isler puana gore sirali");
    const std::uint32_t is = d.uygunIsler[0].talepNo; K(EkranHesapTikla(d, ONERI, false) && m.talepGetir(is, b) && b.destekciNo == aday, "onerilen is hesaptan ustlenilir"); const std::uint32_t isteyen = b.ogrNo;
    {   // Dusuk uyumlu is listelenmez: bos saati olmayan kisi (ortak saat 0)
        static GuiDurum e; DemoBaslat(e); auto& n = e.sistem.Motor(); yz::DestekciKaydi x; x.ogrNo = 250710060u; x.yetkinlik = 63u; n.destekciKaydet(x, asm_cekirdek::Paketle_ASM(0u, 1u, 0u, 4u, 0u)); uygulama::UygunIs ham[8]; const int hepsi = n.uygunIsler(x.ogrNo, ham, 8); OturumAc(e, x.ogrNo); int dusuk = 0, beklenen = 0; for (int i = 0; i < hepsi; ++i) beklenen += ham[i].puan >= UYUM_ORTA; for (int i = 0; i < e.uygunIsSayisi; ++i) dusuk += e.uygunIsler[i].puan < UYUM_ORTA;
        std::printf("  bos saatsiz kisi: %d is, orta ve ustu %d\n", hepsi, beklenen); K(hepsi > beklenen && dusuk == 0 && e.uygunIsSayisi == beklenen, "yalniz orta ve yuksek uyumlu isler listelenir");
    }
    // Tamamlama yalniz isteyenin hesabinda
    const std::size_t biten = d.canliGecmis.size(); EkranHesapTikla(d, TAMAM, false); m.talepGetir(is, b); K(b.durum == yz::TalepDurumu::ESLESTI, "yardim eden tamamlandi diyemez");
    // Yardim eden bildirir; sonuc ve sayaclar isteyen onaylayana kadar degismez
    const auto once = Goruntu(d); yz::DestekciKaydi s1, s2; std::uint32_t sp = 0u; m.destekciGetir(aday, s1, sp); K(!m.bildir(is, isteyen) && Goruntu(d) == once, "isi ustlenmeyen bildiremez");
    K(EkranHesapTikla(d, BITTI, false) && m.talepGetir(is, b) && b.bildirildi && b.durum == yz::TalepDurumu::ESLESTI && m.destekciGetir(aday, s2, sp) && s1.tamam == s2.tamam && s1.aktifGorev == s2.aktifGorev && d.canliGecmis.size() == biten, "yardim eden bildirir, is tamamlanmis sayilmaz");
    const auto bil = Goruntu(d); EkranHesapTikla(d, BITTI, false); K(!m.bildir(is, aday) && Goruntu(d) == bil, "ikinci bildirim yok"); SonIslemiGeriAl(d); m.talepGetir(is, b); K(!b.bildirildi && Goruntu(d) == once, "bildirim geri alinir");
    EkranHesapTikla(d, BITTI, false); { kalicilik::Anlik2 a; std::string u; static uygulama::DayanismaMotoru y; K(kalicilik::coz2(Goruntu(d), a).basarili() && y.anlikYukle(a, u) && y.talepGetir(is, b) && b.bildirildi && y.sonuclandir(is, false) && y.talepGetir(is, b) && !b.bildirildi && b.durum == yz::TalepDurumu::ACIK, "bildirim dosyada korunur; yarida denince silinir"); }
    K(HesapUyarisi(d).find(L"onay") == std::wstring::npos, "yardim edene onay uyarisi cikmaz"); OturumAc(d, isteyen); K(HesapUyarisi(d).find(L"1 onay") != std::wstring::npos, "isteyen onay uyarisini gorur");
    for (int i = 0; i < 3; ++i) { m.talepGetir(is, b); if (b.durum == yz::TalepDurumu::ESLESTI) EkranHesapTikla(d, TAMAM + i, false); } m.talepGetir(is, b); K(b.durum == yz::TalepDurumu::TAMAM && d.canliGecmis.size() == biten + 1u && d.canliGecmis[0].no == is && d.canliGecmis[0].destekciNo == aday, "isteyen tamamlar, is tamamlananlara gecer");
    SonIslemiGeriAl(d); m.talepGetir(is, b); K(b.durum == yz::TalepDurumu::ESLESTI && d.canliGecmis.size() == biten, "tamamlama geri alinir");
    // Gorev siniri
    yz::DestekciKaydi k; std::uint32_t p = 0u; m.destekciGetir(kisi, k, p); k.aktifGorev = 5u; k.oneri += 5u; k.kabul += 5u; m.destekciKaydet(k, p); std::uint32_t acik = 0u; for (const auto& t : d.canliTalepler) if (t.durum != yz::TalepDurumu::ESLESTI && t.ogrNo != kisi) acik = t.kaynakId; K(acik != 0u && !m.ustlen(acik, kisi), "bes aktif gorevi olan yeni is alamaz");
}
static void AcilisVerisi() {
    static GuiDurum d; auto& m = d.sistem.Motor(); const auto once = Goruntu(d);
    K(!AcilisVerisiYukle(d, {L"C:/olmayan_klasor/a/b"}) && Goruntu(d) == once, "veri klasoru yoksa demo aynen kalir");
    const auto kok = std::filesystem::u8path(__FILE__).parent_path().parent_path(); const auto satir = [&](const char* f) { std::ifstream s(kok / "ornek_veri" / f, std::ios::binary); int n = -1; for (std::string x; std::getline(s, x);) n += !x.empty() && x != "\r"; return n; };
    const int o = satir("ogrenciler.csv"), t = satir("talepler.csv"); const auto a = std::chrono::steady_clock::now();
    const bool ok = AcilisVerisiYukle(d, {(kok / "build" / "release").wstring()}); const double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - a).count();
    std::printf("  acilis verisi: %d ogrenci, %zu talep, %.0f ms; %s\n", m.destekciSayisi(), d.canliTalepler.size(), ms, d.sonBildirim.c_str());
    K(ok && m.destekciSayisi() == 500 + o && static_cast<int>(d.canliTalepler.size()) == (std::min)(4095, 6 + t), "ornek_veri ust klasorde bulunur, demo ustune eksiksiz eklenir"); std::printf("  hash: %zu profil, %zu kova, doluluk %.2f\n", d.canliProfilSayisi, d.canliHashKova, d.canliHashYuk); K(d.canliHashKova == m.destekciKovaSayisi() && d.canliHashYuk <= 1.0, "20.000 kayitta tablo buyumus, doluluk 1'i asmaz");
    yz::DestekciKaydi k; std::uint32_t p = 0u; std::string oz; K(m.geriAlDerinligi() == 0u && !m.geriAl(oz) && m.destekciGetir(1001u, k, p) && k.oneri > 0u && m.destekciGetir(2026001u, k, p) && k.oneri == 5u && k.kabul == 3u && k.tamam == 3u && k.deneyim[4] == 2u && k.deneyim[3] == 1u, "yuklenen kayitlar geri alinmaz, iki grup da kayitli");
    int gecmisli = 0, bozuk = 0, dosyadan = 0, konulu = 0; for (int i = 1; i <= o; ++i) { m.destekciGetir(2026000u + static_cast<std::uint32_t>(i), k, p); gecmisli += k.oneri > 0u; konulu += k.yetkinlik != 0u; int is = 0; for (auto x : k.deneyim) is += x; bozuk += k.tamam > k.kabul || k.kabul > k.oneri || is > static_cast<int>(k.tamam) || (k.yetkinlik != 0u) != (k.oneri > 0u); }
    K(bozuk == 0 && gecmisli == konulu && gecmisli > 0.9 * o, "konusu olan her ogrencinin tutarli bir gecmisi var");
    // Toplu eslestirme (x86) KDA-S ile ayni kisiyi secer
    uygulama::OneriSonucu r1, r2; int ayni = 0; for (int i = 0; i < 5; ++i) { const auto no = d.canliTalepler[static_cast<std::size_t>(i * 700)].kaynakId; m.oner(r1, no, true); m.oner(r2, no, false); ayni += r1.kartSayisi == r2.kartSayisi && r1.kartlar[0].ogrNo == r2.kartlar[0].ogrNo && r1.kartlar[0].puan == r2.kartlar[0].puan && r1.kartlar[2].ogrNo == r2.kartlar[2].ogrNo; } K(ayni == 5, "hizli puanlama KDA-S ile ayni sonucu verir");
    CanliOzetYenile(d); const auto s0 = std::chrono::steady_clock::now(); for (int i = 0; i < 40; ++i) OtoEslestir(d, 14.0); const double s1 = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - s0).count(); for (const auto& x : d.canliTalepler) if (x.teklifNo) ++dosyadan;
    std::printf("  otomatik eslestirme: %zu talep %.0f ms, talep basina %.1f ms\n", d.otoSira, s1, s1 / static_cast<double>(d.otoSira)); K(dosyadan >= 40 && d.otoSira < d.otoKuyruk.size(), "buyuk veride eslestirme parca parca ilerler");
}
static void AcilisDestekcileri() {
    static GuiDurum d; auto& m = d.sistem.Motor(); int yeni = 0, saatsiz = 0, tutarsiz = 0, sinirda = 0; int kat[6] = {}, bina[9] = {};
    K(m.destekciSayisi() == 500 && d.canliTalepler.size() == 6u, "program 500 destekciyle acilir"); K(d.canliHashKova == m.destekciKovaSayisi() && d.canliHashKova > 101u && d.canliHashYuk > 0.0 && d.canliHashYuk <= 1.0, "ekran gercek kova sayisini gosterir");
    for (std::uint32_t no = 1015u; no <= 1500u; ++no) {
        yz::DestekciKaydi k; std::uint32_t p = 0u; if (!m.destekciGetir(no, k, p)) { ++tutarsiz; continue; }
        yeni += k.oneri == 0u; saatsiz += (k.saat[0] | k.saat[1] | k.saat[2]) == 0u; sinirda += k.aktifGorev >= 5u; for (int c = 0; c < 6; ++c) kat[c] += (k.yetkinlik >> c) & 1; ++bina[asm_cekirdek::Coz_ASM(p).bina];
        int is = 0; for (auto x : k.deneyim) is += x; tutarsiz += k.yetkinlik == 0u || k.tamam > k.kabul || k.kabul > k.oneri || is > static_cast<int>(k.tamam) || k.aktifGorev > k.kabul - k.tamam || (k.kabulGun[1] != yz::GUN_YOK && k.kabulGun[1] >= m.bugun());
    }
    std::printf("  486 ek destekci: %d yeni gonullu, %d saatsiz; kategoriler %d %d %d %d %d %d\n", yeni, saatsiz, kat[0], kat[1], kat[2], kat[3], kat[4], kat[5]);
    bool dolu = true; for (int c : kat) dolu = dolu && c > 100; for (int b : bina) dolu = dolu && b > 25;
    K(tutarsiz == 0 && dolu && yeni > 50 && yeni < 150 && saatsiz < 10 && sinirda == 0, "ek destekciler tutarli ve cesitli");
    int uc = 0; for (const auto& t : std::vector<AktifTalepKart>(d.canliTalepler)) { OneriEkraniAc(d, t.kaynakId); uc += d.sonOneri.kartSayisi == 3 && d.sonOneri.uygunAday > 14; } K(uc == 6, "her talebe 14'ten cok aday ve uc oneri");
    const auto a = Goruntu(d); DemoBaslat(d); const auto b = Goruntu(d); DemoBaslat(d); K(b == Goruntu(d) && b.size() == a.size(), "demo her acilista ayni");
}
int main() {
    YardimIste();
    Hesap();
    Ustlenme();
    AcilisVerisi();
    AcilisDestekcileri();
    DosyadanYukleme();
    static GuiDurum d; DemoBaslat(d, 0);
    auto& m = d.sistem.Motor(); uygulama::TalepBilgisi b; uygulama::TalepBilgisi l[64];
    K(d.canliTalepler.size() == 6u && m.acikTalepler(l, 64) == 6 && m.destekciSayisi() >= 12, "demo 6 talep, 12+ destekci");
    // Oneri -> ret -> sec -> yarida -> geri al -> tamamlandi
    OneriEkraniAc(d, 0u);
    K(d.sonOneriVar && d.sonOneri.kartSayisi == 3 && d.seciliTalepNo == l[0].no, "Destekci Bul en acil talebi acar");
    for (int i = 0; i < 3; ++i) { const auto& k = d.sonOneri.kartlar[i]; std::int32_t z = 0; std::uint8_t p = 0; yz::AgPuanla_ASM(m.model(), k.oz, 1, &z, &p); const double kayan = 255.0 * yz::AgIleri(m.model(), k.oz); std::printf("  kart %d: #%u puan %d, z %d, kayan nokta %.1f\n", i + 1, k.ogrNo, k.puan, z, kayan); K(p == k.puan && std::fabs(kayan - k.puan) < 4.0, "kart puani kayan nokta modeliyle uyumlu"); }
    const std::uint32_t t = d.seciliTalepNo, ilk = d.sonOneri.kartlar[0].ogrNo;
    OturumAc(d, ilk); EkranOneriTikla(d, HIT_ONERI_RED_BASE, false);
    bool var = false; for (int i = 0; i < d.sonOneri.kartSayisi; ++i) var = var || d.sonOneri.kartlar[i].ogrNo == ilk;
    { const uygulama::OgrenmeSatiri* o = nullptr; for (int i = 0; i < d.ogrenilenKisi && i < 8; ++i) if (d.ogrenilen[i].ogrNo == ilk) o = &d.ogrenilen[i]; K(o != nullptr && o->oneri == 1 && o->kabul == 0 && o->simdiki < o->onceki, "model ekrani reddedenin puan dususunu gosterir"); }
    K(d.sonOneri.kartSayisi > 0 && !var && m.modelBilgisi().etiketliSonuc == 2, "reddedilen aday listeden cikar, ret kaydedilir");
    const std::uint32_t sec = d.sonOneri.kartlar[0].ogrNo;
    OturumAc(d, sec); EkranOneriTikla(d, HIT_ONERI_SEC_BASE, false);
    K(m.talepGetir(t, b) && b.durum == yz::TalepDurumu::ESLESTI && b.destekciNo == sec, "Sec destekciyi atar");
    EkranOneriTikla(d, HIT_ONERI_YARIDA, false);
    K(m.talepGetir(t, b) && (b.durum == yz::TalepDurumu::ACIK || b.durum == yz::TalepDurumu::ONERILDI) && b.destekciNo == 0u, "Yarida kaldi talebi yeniden acar");
    SonIslemiGeriAl(d);
    K(m.talepGetir(t, b) && b.durum == yz::TalepDurumu::ESLESTI, "Geri al eslesmeyi geri getirir");
    OneriEkraniAc(d, t); EkranOneriTikla(d, HIT_ONERI_TAMAMLANDI, false);
    K(m.talepGetir(t, b) && b.durum == yz::TalepDurumu::TAMAM && d.canliTalepler.size() == 5u && m.tamamlananSayisi() == 2, "Tamamlandi gecmise tasir");
    // Profil: yeni ogrenci (12 bitten buyuk numara); baskasinin profili degistirilemez, sayaclar korunur
    OturumKapat(d); KaydolBaslat(d, "2026101", EKRAN_HESAP); EkranOgrenciFormTikla(d, HIT_FORM_BINA_BASE + 3, false); EkranOgrenciFormTikla(d, HIT_OGR_FORM_BASE + 35, false); EkranOgrenciFormTikla(d, HIT_OGR_FORM_BASE + 52, false);
    const std::uint32_t s0 = d.formSaat[0]; EkranOgrenciFormTikla(d, HIT_FORM_SAAT_BASE, false); K(d.formSaat[0] != s0, "saat dilimi degisir"); EkranOgrenciFormTikla(d, HIT_FORM_KAYDET, false);
    yz::DestekciKaydi k; std::uint32_t pk = 0u; K(m.destekciGetir(2026101u, k, pk) && k.saat[0] == 0xFu && k.yetkinlik == 4u && asm_cekirdek::Coz_ASM(pk).bina == 3u && asm_cekirdek::Coz_ASM(pk).donem == 6u && d.oturumNo == 2026101u, "profil formdaki bilgilerle kaydedilir");
    m.destekciGetir(sec, k, pk); const std::uint32_t oneri = k.oneri, tamam = k.tamam; d.aktifEkran = EKRAN_FORM; d.formOgrNo = std::to_string(sec); const auto gp = Goruntu(d); EkranOgrenciFormTikla(d, HIT_FORM_KAYDET, false); K(Goruntu(d) == gp, "baskasinin profili kaydedilemez");
    OturumAc(d, sec); EkranHesapTikla(d, HIT_HESAP_BASE + 7, false); K(d.aktifEkran == EKRAN_FORM, "Profilim sekmesi"); EkranOgrenciFormTikla(d, HIT_FORM_KAYDET, false); K(m.destekciGetir(sec, k, pk) && k.oneri == oneri && k.tamam == tamam && oneri > 0u, "profil guncellemesi sayaclari sifirlamaz");
    // KDA-S ekrani
    EkranKdasTikla(d, HIT_KDAS_BASA_DON, false); for (int i = 0; i < 400; ++i) EkranKdasTikla(d, HIT_KDAS_ILERLE, false);
    EkranKdasTikla(d, HIT_KDAS_SONA_GIT, false);
    // Rastgele tiklama: cokme veya tutarsiz durum olmamali
    yz::Rng r(77u); int hatali = 0;
    for (int i = 0; i < 40000; ++i) {
        int h = r.tam(3) ? HIT_OGR_AKIS_BASE + r.tam(8) * 1000 + r.tam(130) : 100 + r.tam(7000);
        if (h == HIT_MODEL_YENIDEN_EGIT) continue;           // egitim ayri testte
        const bool sag = r.tam(8) == 0;
        switch (r.tam(9)) {
            case 0: case 1: EkranOgrenciAkisTikla(d, h, sag); break;
            case 2: EkranOgrenciFormTikla(d, h, sag); break;
            case 3: EkranOgrenciToplulukTikla(d, h, sag); if (r.tam(5) == 0) SonIslemiGeriAl(d); break;
            case 4: EkranOneriTikla(d, h, sag); break;
            case 5: if (r.tam(3) == 0) for (const auto& kart : d.canliTalepler) if (kart.teklifNo) { OturumAc(d, kart.teklifNo); break; }
                EkranHesapTikla(d, HIT_HESAP_BASE + r.tam(90), sag); if (r.tam(4) == 0) OtoEslestir(d, 0.0); EkranOneriTikla(d, h, sag); break;
            case 6: EkranKdasTikla(d, h, sag); EkranModelTikla(d, h, sag); EkranYardimTikla(d, r.tam(2) ? HIT_YARDIM_BASE + r.tam(40) : h, sag); break;
            case 7: EkranGrafVeriTikla(d, h, sag); EkranPaketBooleTikla(d, h, sag); break;
            default: KlavyeKarakterIsle(d, static_cast<wchar_t>(r.tam(128)));
        }
        if (i % 50 == 0) m.yzAyarla(true);
        if (i % 500 == 0) { kalicilik::Anlik2 a; m.anlikAl(a); std::vector<std::uint8_t> v; hatali += !kalicilik::serilestir2(a, v).basarili(); hatali += static_cast<int>(d.canliTalepler.size()) != m.acikTalepler(l, 64) && m.acikTalepler(l, 64) < 64; }
    }
    K(hatali == 0, "40000 rastgele tiklamadan sonra durum tutarli");
    {   // Oneri, ret, eslesme ve geri alma gunluk dosyasina yazilir; refakat bilgisi yazilmaz
        d.gunluk.temizle(); std::string g; for (const char* y : {"veri/sistem_gunlugu.log.1", "veri/sistem_gunlugu.log"}) { std::ifstream f(y, std::ios::binary); g.append(std::istreambuf_iterator<char>(f), {}); }
        K(g.find("yapay zeka teklifi destekçi #") != std::string::npos && g.find("teklifi reddetti") != std::string::npos && g.find("Geri alındı") != std::string::npos && g.find("eşleşti") != std::string::npos, "olaylar gunluk dosyasinda");
        K(g.find("efakat") == std::string::npos, "gunlukte refakat bilgisi yok");
    }
    std::printf("test_gui -> Gecen: %d, Kalan: %d\n", gecen, kalan);
    return kalan == 0 ? 0 : 1;
}
