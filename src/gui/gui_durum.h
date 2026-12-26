#ifndef KAMPUS_GUI_DURUM_H
#define KAMPUS_GUI_DURUM_H

#include <cstdint>
#include <string>
#include <utility>
#include <vector>

#include "gui_tema.h"
#include "../kda32/boru_hatti.h"
#include "../kda32/hazard_opt.h"
#include "../kda_s/sistolik.h"
#include "../log/sistem_gunlugu.h"
#include "../uygulama/dayanisma_motoru.h"
#include "../uygulama/kontrol_birimi.h"
#include "../veri_yapilari/kampus_grafi.h"
#include "../yapay_zeka/yz_turler.h"

namespace gui {

// Ekran indeksleri (Ogrenci 0..4, Sunum 5..10)
constexpr int EKRAN_YARDIM   = 0;
constexpr int EKRAN_HESAP    = 1;
constexpr int EKRAN_TALEPLER = 2;
constexpr int EKRAN_FORM     = 3;
constexpr int EKRAN_ROTA     = 4;
constexpr int EKRAN_TOPLULUK = 5;
constexpr int EKRAN_ONERI    = 6;
constexpr int EKRAN_PAKET    = 7;
constexpr int EKRAN_L1       = 8;
constexpr int EKRAN_KDA32    = 9;
constexpr int EKRAN_KDAS     = 10;
constexpr int EKRAN_MODEL    = 11;
constexpr int EKRAN_TEST     = 12;
constexpr int EKRAN_SAYISI   = 13;

// Ortak metin kutusu odak ID'leri (KlavyeKarakterIsle + ogrenci ekranlari paylasir)
constexpr int HIT_INPUT_METIN      = HIT_YARDIM_BASE + 1;       // serbest cumle
constexpr int HIT_INPUT_YARDIM_OGR = HIT_YARDIM_BASE + 2;
constexpr int HIT_INPUT_ARAMA      = HIT_OGR_AKIS_BASE + 12;    // Talepler ekraninda arama

struct TestMaddeSonucu {
    std::string kod;
    std::string ad;
    bool gecti = false;
    bool harici = false; // T-21 gibi ayri test programindaki maddeler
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
    std::uint32_t ogrNo      = 0u;
    std::uint32_t kaynakId   = 0u;
    std::uint32_t paket32    = 0u;
    std::uint32_t komut32    = 0u;
    std::uint32_t acilisGun  = 0u;
    std::uint32_t destekciNo = 0u;
    kampus::yz::TalepDurumu durum = kampus::yz::TalepDurumu::ACIK;
    int           bekleme    = 0;
    int           oncelik    = 0;
    std::uint32_t kat        = 0u;
    std::uint32_t acil       = 0u;
    std::uint32_t bina       = 0u;
    std::uint32_t donem      = 0u;
    std::uint32_t bayrak     = 0u;
    std::uint32_t teklifNo   = 0u;                 // cevabi beklenen destekci
    bool          bildirildi = false;              // yardim eden bitti dedi, onay bekleniyor
};

constexpr int KDAS_NORON = kampus::kda_s::BOYUT;   // bir iste hesaplanan noron sayisi

struct KdasDurum {
    kampus::kda_s::SistolikDizi dizi;
    int yigin = 4;
    bool oneridenGeldi = false;
    std::uint32_t etiketOgrNo[4] = {};
    std::int8_t girdi[4 * kampus::yz::OZNITELIK_SAYISI] = {};
    std::int8_t agirlik[kampus::yz::OZNITELIK_SAYISI * KDAS_NORON] = {};
    std::int32_t bias[KDAS_NORON] = {};
    std::int32_t ciktiKdas[4 * KDAS_NORON] = {};
    std::int32_t ciktiCpp[4 * KDAS_NORON] = {};
    std::uint32_t isTanimlayici = 0u;
    int seciliSatir = 0;
    int seciliSutun = 0;
    bool hazir = false;
};

struct GuiDurum {
    kampus::log::SistemGunlugu gunluk;
    kampus::uygulama::KontrolBirimi sistem;
    kampus::veri::KampusGrafi kampusGrafi;

    bool koyuTema = true;
    bool sunumModu = false; // VARSAYILAN FALSE: Acilista saf ogrenci uygulamasi (0..4)
    // Ogrenci menusu: Yardim Iste, Hesabim (Profilim sekmesi EKRAN_FORM), Talepler, Tamamlanan Talepler, Kampus Rotasi
    // Sunum menusu: Eslestirme Ayrintisi ve donanim ekranlari
    int aktifEkran = EKRAN_YARDIM;
    int hoverHitId = -1;
    int odakliGirdiId = -1;
    bool otomatikOynat = false;
    int kdaCevrimKaydirma = 0;

    // Yardim iste (cumleden talep)
    std::wstring yardimMetin;
    std::string yardimOgrStr;            // giris yapilmadan yazilan numara (Yardim Iste ve Hesabim ekranlari)
    std::uint32_t oturumNo = 0u;         // giris yapan ogrenci; 0: yok
    std::string hesapMesaji;
    kampus::yz::Anlam yardimAnlam{};
    bool yardimVar = false;
    bool yardimElle[3] = {};             // kullanicinin duzelttigi alanlar
    std::string yardimMesaj;
    int kayitDonusu = -1;                // profil ekrani Kaydol'dan acildiysa kayittan sonra donulecek ekran

    // Ogrenci Uygulamasi (Ekran 0, 1, 3) durumlari
    int kategoriFiltre = -1; // -1=Tumu, 0..5 kategori
    int talepSayfa = 0;      // talep listesinin sayfasi
    std::wstring talepArama; // yazildikca liste daralir
    std::string sonEslesmeOzeti;

    std::string formOgrNo = "1001";
    std::uint32_t formBina = 0u;
    std::uint32_t formDonem = 4u;
    std::uint16_t formYetkinlik = 0x2Du;
    std::uint32_t formSaat[3] = {0x0F0F0F0Fu, 0x00FF00FFu, 0x00FFu};
    std::uint8_t  formSinavGun = 0x01u;
    bool          formLabYetki = false;
    bool          formProfilKayitli = false;
    std::string formHataMesaji;

    // Oneriler ekrani durumu
    std::uint32_t seciliTalepNo = 0u;
    kampus::uygulama::TalepBilgisi seciliTalep{};
    bool seciliTalepVar = false;
    kampus::uygulama::OneriSonucu sonOneri{};
    bool sonOneriVar = false;
    std::string oneriDurumMesaji;

    // KDA-S ekrani durumu (sabit adresli tamponlar)
    KdasDurum kdas;

    // Model ekrani durumu
    kampus::uygulama::EgitimSonucu sonEgitim{};
    bool sonEgitimVar = false;
    kampus::uygulama::OgrenmeSatiri ogrenilen[8]{};   // puani en cok degisen kisiler
    int ogrenilenKisi = 0;
    bool modelGeriOnayBekliyor = false;
    std::string modelDurumMesaji;


    std::vector<AktifTalepKart> canliTalepler;
    std::vector<kampus::uygulama::TalepBilgisi> canliGecmis;   // tamamlanan talepler, yeniden eskiye
    // Otomatik eslestirme: teklifi olmayan acik taleplerin canliTalepler'deki siralari
    std::vector<std::size_t> otoKuyruk;
    std::size_t otoSira = 0u;
    int otoGonderilen = 0;
    kampus::uygulama::UygunIs uygunIsler[8]{};     // giren ogrenciye en uygun acik isler
    int uygunIsSayisi = 0;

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

    // T-01..T-22 + YZ-1 Test & Karsilastirma
    std::vector<TestMaddeSonucu> testSonuclari;
    BenchmarkSonucu benchmark;

    // Alt durum cubugu & son islem gunlugu
    std::string sonBildirim;
    std::vector<std::string> islemGunlugu;

    GuiDurum();
};

// Baslangicta 12 profil, Sekil 3.4 (9 bina B0..B8) ve 6 talep yukler.
// Elle yazilmis 14 destekciye ekDestekci kadar sentetik destekci eklenir (numara 1015'ten baslar, her acilista ayni).
constexpr int DEMO_EK_DESTEKCI = 486;            // toplam 500
void DemoBaslat(GuiDurum& d, int ekDestekci = DEMO_EK_DESTEKCI);

// Canli veri metriklerini (Ekran 0, 3, 5) gunceller.
void CanliVeriMetrikleriniGuncelle(GuiDurum& d);
void CanliOzetYenile(GuiDurum& d);
constexpr int UYUM_YUKSEK = 170, UYUM_ORTA = 100;   // 0..255 puan esikleri
void UygunIsleriYenile(GuiDurum& d);                // yalnizca orta ve yuksek uyumlu isler
// Teklifi olmayan talepleri en cok ms sure boyunca eslestirir. Arayuz bosken zamanlayiciyla cagrilir; is kalmadiysa false.
bool OtoEslestir(GuiDurum& d, double ms);
void OgrenilenleriYenile(GuiDurum& d);   // model veya sonuclar degisince

// Ekran 6 (KDA-32) icin secili demo + 4 senaryo CPI onbellegini tek seferde hesaplar.
void Kda32YenidenHesapla(GuiDurum& d);

// Ekran 7 icin 16 maddelik oz-dogrulama ve 100.000x C++ vs __asm benchmark calistirir.
void TestVeBenchmarkCalistir(GuiDurum& d);

// Alt durum cubuguna ve oturum gunlugune kayit ekler.
void GunlukEkle(GuiDurum& d, const std::string& mesaj);
// Veriyi veya modeli ilgilendiren olaylar: ayrica veri/sistem_gunlugu.log'a yazilir. Refakat, saat ve kisisel bilgi eklenmez.
std::string GenistenUtf8(const std::wstring& w);
void OlayEkle(GuiDurum& d, const std::string& mesaj, const std::string& dosyaEki = {});

// WM_CHAR klavye girisi: yalnizca odakli metin kutusuna yazar; Enter aksiyon, Esc odagi birakir.
bool KlavyeKarakterIsle(GuiDurum& d, wchar_t ch);

// Kategori ve bina yardimci adlari (ogrenci arayuzu icin sade Turkce)
const wchar_t* KategoriAdi(std::uint32_t kat);
const wchar_t* BinaAdi(std::uint32_t bina);

// Ogrenci Modu peer ekran sozlesmeleri (Ekran 0, 1, 3):
void EkranOgrenciAkisCiz(D2dCizici& c, const TemaPaleti& tema, const GuiDurum& d,
                         D2D1_RECT_F alan, HitListesi& hitler);
bool EkranOgrenciAkisTikla(GuiDurum& d, int hitId, bool sagTik);

// Formdaki ogrenci numarasina ait kayitli profil varsa forma yukler.
void FormProfilYukle(GuiDurum& d);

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

// Yeni ekranlar: Oneriler, KDA-S ve Model
void OneriEkraniAc(GuiDurum& d, std::uint32_t talepNo = 0u);
void OneriEkraniGuncelle(GuiDurum& d);
void EkranOneriCiz(D2dCizici& c, const TemaPaleti& tema, const GuiDurum& d,
                   D2D1_RECT_F alan, HitListesi& hitler);
bool EkranOneriTikla(GuiDurum& d, int hitId, bool sagTik);

void KdasBasaDon(GuiDurum& d);
void EkranKdasCiz(D2dCizici& c, const TemaPaleti& tema, const GuiDurum& d,
                  D2D1_RECT_F alan, HitListesi& hitler);
bool EkranKdasTikla(GuiDurum& d, int hitId, bool sagTik);

void EkranModelCiz(D2dCizici& c, const TemaPaleti& tema, const GuiDurum& d,
                   D2D1_RECT_F alan, HitListesi& hitler);
bool EkranModelTikla(GuiDurum& d, int hitId, bool sagTik);

} // namespace gui

#endif // KAMPUS_GUI_DURUM_H
