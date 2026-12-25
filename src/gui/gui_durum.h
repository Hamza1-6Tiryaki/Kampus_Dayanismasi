#ifndef KAMPUS_GUI_DURUM_H
#define KAMPUS_GUI_DURUM_H

#include <cstdint>
#include <string>
#include <utility>
#include <vector>

#include "gui_tema.h"
#include "../kda32/boru_hatti.h"
#include "../kda32/hazard_opt.h"
#include "../log/sistem_gunlugu.h"
#include "../uygulama/kontrol_birimi.h"
#include "../veri_yapilari/kampus_grafi.h"

namespace gui {

// Ortak metin kutusu odak ID'leri (KlavyeKarakterIsle + ogrenci ekranlari paylasir)
constexpr int HIT_INPUT_ARAMA_OGR  = HIT_OGR_AKIS_BASE + 1;     // 7001
constexpr int HIT_INPUT_FORM_OGR   = HIT_OGR_FORM_BASE + 1;     // 8001
constexpr int HIT_INPUT_FORM_BEK   = HIT_OGR_FORM_BASE + 2;     // 8002
constexpr int HIT_INPUT_KUYRUK_OGR = HIT_OGR_TOPLULUK_BASE + 1; // 9001
constexpr int HIT_INPUT_NOBET_OGR  = HIT_OGR_TOPLULUK_BASE + 2; // 9002

struct TestMaddeSonucu {
    std::string kod;
    std::string ad;
    bool gecti = false;
};

struct BenchmarkSonucu {
    double paketCppUs = 0.0;
    double paketAsmUs = 0.0;
    double booleCppUs = 0.0;
    double booleAsmUs = 0.0;
    double oncCppUs   = 0.0;
    double oncAsmUs   = 0.0;
    bool olculdu = false;
};

struct AktifTalepKart {
    std::uint32_t ogrNo    = 0u;
    std::uint32_t kaynakId = 0u;
    std::uint32_t paket32  = 0u;
    std::uint32_t komut32  = 0u;
    int           bekleme  = 0;
    int           oncelik  = 0;
    std::uint32_t kat      = 0u;
    std::uint32_t acil     = 0u;
    std::uint32_t bina     = 0u;
    std::uint32_t donem    = 0u;
    std::uint32_t bayrak   = 0u;
};

struct GuiDurum {
    kampus::log::SistemGunlugu gunluk;
    kampus::uygulama::KontrolBirimi sistem;
    kampus::veri::KampusGrafi kampusGrafi;

    bool koyuTema = true;
    bool sunumModu = false; // VARSAYILAN FALSE: Acilista saf ogrenci uygulamasi (0..3)
    // Ogrenci (0..3): 0=Aktif Talepler, 1=Profil & Yeni Talep, 2=Kampus Rotasi, 3=Sira/Nobet/Gecmis
    // Sunum   (4..7): 4=EAX & Karnaugh, 5=L1 & Veri Yapilari, 6=KDA-32 Boru Hatti, 7=Test & Demo
    int aktifEkran = 0;
    int hoverHitId = -1;
    int odakliGirdiId = -1;
    bool otomatikOynat = false;
    int kdaCevrimKaydirma = 0;

    // Ogrenci Uygulamasi (Ekran 0, 1, 3) durumlari
    std::string aramaOgrNoStr;
    std::string aramaSonucMetni;
    int kategoriFiltre = -1; // -1=Tumu, 0..5 kategori
    std::string sonEslesmeOzeti;

    std::string formOgrNo = "2026101";
    std::uint32_t formKat = 0u;
    std::uint32_t formAcil = 10u;
    std::uint32_t formBina = 0u;
    std::uint32_t formDonem = 4u;
    std::uint32_t formBayrak = 0x07u; // A+B+C acik
    std::string formBeklemeStr = "1";

    std::string kuyrukOgrNoStr = "2026105";
    std::string nobetOgrNoStr = "2026110";
    int gecmisSeciliIndeks = 0;

    std::vector<AktifTalepKart> canliTalepler;
    std::vector<std::uint32_t> canliKuyruk;
    std::vector<std::uint32_t> canliNobetListesi;
    std::uint32_t aktifNobetci = 0u;
    std::vector<std::string> canliGecmis;

    // Sunum Modu — EAX & Karnaugh
    std::uint32_t kat = 3u;
    std::uint32_t acil = 12u;
    std::uint32_t bina = 45u;
    std::uint32_t donem = 6u;
    std::uint32_t bayrak = 5u;
    int destekciBina = 40;
    int beklemeGunu = 3;

    // Kampus Haritasi (Sekil 3.4 B0..B8)
    int baslangicBina = 0;
    int hedefBina = 3;
    bool sadeceEngelsiz = false;
    bool bfsModu = false;

    // L1 Cache & Canli Veri Yapilari
    std::uint32_t sonArananOgr = 1001u;
    std::string l1DurumMesaji;
    int bstYukseklik = 100;
    int avlYukseklik = 7;
    std::size_t canliProfilSayisi = 0u;
    std::size_t canliTalepSayisi = 0u;
    std::size_t canliHashKova = 101u;
    double canliHashYuk = 0.0;
    std::vector<std::pair<int, std::uint32_t>> canliHeapOgeleri;

    // KDA-32 Boru Hatti + 4 Senaryo CPI Onbellegi
    int seciliDemo = 0;
    bool fwdAcik = true;
    bool optAcik = true;
    bool ozelKomutYok = false;
    int gosterilenCevrim = -1;
    std::vector<std::uint32_t> kdaOrijinalProg;
    std::vector<std::uint32_t> kdaOptProg;
    kda32::BoruHattiSonuc kdaSonuc;
    kda32::HazardRaporu kdaHazard;
    kda32::BoruHattiSonuc kdaCpiOnbellek[4];
    bool kdaGuncel = false;

    // T-01..T-16 Test & Benchmark
    std::vector<TestMaddeSonucu> testSonuclari;
    BenchmarkSonucu benchmark;

    // Alt durum cubugu & son islem gunlugu
    std::string sonBildirim;
    std::vector<std::string> islemGunlugu;

    GuiDurum();
};

// Baslangicta 12 profil, Sekil 3.4 (9 bina B0..B8), 6 talep, kuyruk ve nobet yukler.
void DemoBaslat(GuiDurum& d);

// Canli veri metriklerini (Ekran 0, 3, 5) gunceller.
void CanliVeriMetrikleriniGuncelle(GuiDurum& d);
void CanliOzetYenile(GuiDurum& d);

// Ekran 6 (KDA-32) icin secili demo + 4 senaryo CPI onbellegini tek seferde hesaplar.
void Kda32YenidenHesapla(GuiDurum& d);

// Ekran 7 icin 16 maddelik oz-dogrulama ve 100.000x C++ vs __asm benchmark calistirir.
void TestVeBenchmarkCalistir(GuiDurum& d);

// Alt durum cubuguna ve oturum gunlugune kayit ekler.
void GunlukEkle(GuiDurum& d, const std::string& mesaj);

// WM_CHAR klavye girisi (yalnizca odakli metin kutusuna rakam + Backspace; Enter aksiyon).
bool KlavyeKarakterIsle(GuiDurum& d, wchar_t ch);

// Kategori ve bina yardimci adlari (ogrenci arayuzu icin sade Turkce)
const wchar_t* KategoriAdi(std::uint32_t kat);
const wchar_t* BinaAdi(std::uint32_t bina);

// Ogrenci Modu peer ekran sozlesmeleri (Ekran 0, 1, 3):
void EkranOgrenciAkisCiz(D2dCizici& c, const TemaPaleti& tema, const GuiDurum& d,
                         D2D1_RECT_F alan, HitListesi& hitler);
bool EkranOgrenciAkisTikla(GuiDurum& d, int hitId, bool sagTik);

void EkranOgrenciFormCiz(D2dCizici& c, const TemaPaleti& tema, const GuiDurum& d,
                         D2D1_RECT_F alan, HitListesi& hitler);
bool EkranOgrenciFormTikla(GuiDurum& d, int hitId, bool sagTik);

void EkranOgrenciToplulukCiz(D2dCizici& c, const TemaPaleti& tema, const GuiDurum& d,
                             D2D1_RECT_F alan, HitListesi& hitler);
bool EkranOgrenciToplulukTikla(GuiDurum& d, int hitId, bool sagTik);

// Donanim / Sunum Modu peer ekran sozlesmeleri:
void EkranPaketBooleCiz(D2dCizici& c, const TemaPaleti& tema, const GuiDurum& d,
                        D2D1_RECT_F alan, HitListesi& hitler);
bool EkranPaketBooleTikla(GuiDurum& d, int hitId, bool sagTik);

void EkranGrafVeriCiz(D2dCizici& c, const TemaPaleti& tema, const GuiDurum& d,
                      D2D1_RECT_F alan, HitListesi& hitler);
bool EkranGrafVeriTikla(GuiDurum& d, int hitId, bool sagTik);

void EkranKda32Ciz(D2dCizici& c, const TemaPaleti& tema, const GuiDurum& d,
                   D2D1_RECT_F alan, HitListesi& hitler);
bool EkranKda32Tikla(GuiDurum& d, int hitId, bool sagTik);

} // namespace gui

#endif // KAMPUS_GUI_DURUM_H
