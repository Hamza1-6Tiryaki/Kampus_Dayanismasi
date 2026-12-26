#ifndef KAMPUS_DAYANISMA_MOTORU_H
#define KAMPUS_DAYANISMA_MOTORU_H
// Talep -> oncelik (Assembly) -> Boole kapisi -> Uyum Agi (KDA-S) -> secim -> geri bildirim.
#include <cstdint>
#include <string>
#include "../kalicilik/kalicilik_v2.h"
#include "../kda_s/sistolik.h"
#include "../ortak/turler.h"
#include "../veri_yapilari/bagli_listeler.h"
#include "../veri_yapilari/hash_tablosu.h"
#include "../veri_yapilari/kampus_grafi.h"
#include "../veri_yapilari/max_heap.h"
#include "../veri_yapilari/yigin_kuyruk.h"
#include "../yapay_zeka/yz_turler.h"

namespace kampus::uygulama {

struct ElenmeSayilari { int kendisi = 0, reddetti = 0, yolYok = 0, gorevSiniri = 0, yetkinlik = 0, uygunluk = 0, haftalikSinir = 0, teklifBekliyor = 0; };

struct OneriKarti {
    std::uint32_t ogrNo = 0u;
    int bina = 0;
    int mesafe = 0;              // metre, Dijkstra
    int ortakSaat = 0;
    int aktifGorev = 0;
    int kabulYuzde = 0;          // gecmisi yoksa 50
    yz::Gecmis gecmis;           // Uyum Agi'nin okudugu gecmis: yakin / orta / uzak oneriler
    bool yeniGonullu = false;    // hic onerilmemis
    int puan = 0;                // 0..255 (sentetik veriyle egitilmis modelin puani)
    std::int8_t oz[yz::OZNITELIK_SAYISI] = {};
};

struct OneriSonucu {
    std::uint32_t talepNo = 0u;
    int uygunAday = 0;           // puanlanan aday sayisi
    int kartSayisi = 0;          // 0..3
    OneriKarti kartlar[3];
    ElenmeSayilari elenen;
    kda_s::Olcum olcum;          // iki katmanin toplam KDA-S olcumu
    bool yogun = false;          // butun adaylar haftalik sinirda
    std::string mesaj;           // aday yoksa veya yogunluk varsa kullaniciya aciklama
};

struct TalepBilgisi {
    std::uint32_t no = 0u, ogrNo = 0u, paket32 = 0u, acilisGun = 0u, destekciNo = 0u;
    yz::TalepDurumu durum = yz::TalepDurumu::ACIK;
    int oncelik = 0;             // OncelikPuani_ASM
    std::uint32_t teklifNo = 0u; // yapay zekanin teklif gonderdigi, cevabi beklenen destekci
    bool bildirildi = false;     // yardim eden bitti dedi, isteyenin onayi bekleniyor
};

struct ModelBilgisi {
    std::uint32_t surum = 0u, tohum = 0u, oncekiSurum = 0u;
    bool oncekiVar = false;
    int etiketliSonuc = 0;       // egitimde kullanilabilecek toplam sonuc
    int yeniSonuc = 0;           // son egitimden beri biriken
    int son32Tamam = 0, son32Toplam = 0;
};

// Defterdeki sonuclarin bir kisinin puanina etkisi: kisinin son onerisiyle ayni kosullarda iki kez puanlanir.
struct OgrenmeSatiri {
    std::uint32_t ogrNo = 0u;
    int kategori = 0;
    int mesafe = 0;              // yaklasik metre (oznitelikten)
    int onceki = 0, simdiki = 0; // 0..255: defterdeki sonuclar yokken / varken
    int oneri = 0, kabul = 0, tamam = 0;   // yalnizca defterdeki sonuclar
};

// Bir ogrencinin gozunden acik talep: Uyum Agi'nin o kisi icin verdigi puan.
struct UygunIs {
    std::uint32_t talepNo = 0u;
    int puan = 0, mesafe = 0, ortakSaat = 0;
};

struct EgitimSonucu {
    bool calisti = false;        // yeterli sonuc yoksa false
    bool kabulEdildi = false;
    double eskiHata = 0.0, yeniHata = 0.0;
    std::string mesaj;
};

class DayanismaMotoru {
public:
    DayanismaMotoru();
    void sifirla();                                  // model haric her seyi temizler
    void grafAta(const veri::KampusGrafi& graf);
    void bolgeAta(int bina, int bolge);              // A bayragi icin
    void gunAyarla(std::uint32_t gun);
    std::uint32_t bugun() const { return gun_; }

    // paket32'den bina ve donem okunur.
    bool destekciKaydet(const yz::DestekciKaydi& kayit, std::uint32_t paket32);
    bool destekciGetir(std::uint32_t ogrNo, yz::DestekciKaydi& kayit, std::uint32_t& paket32) const;

    // istenenNo 0 ise yeni numara verilir. Basarisizsa 0 doner ve hata() aciklar.
    std::uint32_t talepAc(std::uint32_t ogrNo, const PaketVerisi& paket, std::uint32_t istenenNo = 0u, int beklemeGunu = 0);
    // Komut kelimesindeki 12 bitlik kimlikten tam numara; yoksa veya birden fazlaysa 0.
    std::uint32_t numaraBul(std::uint32_t kimlik12) const;
    int kimlikAdedi(std::uint32_t kimlik12) const;
    // talepNo 0 ise heap tepesindeki ACIK talep. Kalici kayit degismez; yalnizca durum ONERILDI olur.
    // hizli: puanlar KDA-S benzetimi yerine ayni sonucu veren x86 yordamiyla hesaplanir (binlerce talebin toplu eslestirmesi icin).
    bool oner(OneriSonucu& sonuc, std::uint32_t talepNo = 0u, bool hizli = false);
    bool sec(std::uint32_t talepNo, std::uint32_t destekciNo);     // ONERILDI -> ESLESTI
    bool reddet(std::uint32_t talepNo, std::uint32_t destekciNo);  // ret kaydi; talep ACIK olur
    bool sonuclandir(std::uint32_t talepNo, bool tamamlandi);      // ESLESTI -> TAMAM veya ACIK
    // Yardim eden isi bitirdigini bildirir. Durum ESLESTI kalir, sayaclar degismez; sonucu yardim isteyen onaylar.
    bool bildir(std::uint32_t talepNo, std::uint32_t destekciNo);
    // Yapay zekanin kendi eslestirmesi: kisiyi Uyum Agi secer, insan yalnizca kendisine gelen teklifi cevaplar.
    // talepNo 0: teklifi olmayan en oncelikli talep. Cevap bekleyen kisiye ikinci teklif gitmez.
    bool teklifGonder(OneriSonucu& sonuc, std::uint32_t talepNo = 0u, bool hizli = false);
    // Kabul: eslesir. Ret: kaydedilir ve teklif kendiliginden siradaki adaya gider (sonuc.kartSayisi 0: aday kalmadi).
    bool teklifCevap(std::uint32_t talepNo, bool kabul, OneriSonucu& sonuc);
    // Kisi, kendisine teklif gelmemis bir talebi de alabilir; baskasinda bekleyen teklif varsa geri cekilir.
    // Kendi talebi, eslesmis talep, 5 aktif gorev ve ulasilamayan bina disinda sinir yoktur.
    bool ustlen(std::uint32_t talepNo, std::uint32_t ogrNo);
    // Kisiye en uygun acik talepler, puana gore. Kendi talepleri, eslesenler, daha once reddettikleri ve zaten ona teklif edilmis is listelenmez.
    int uygunIsler(std::uint32_t ogrNo, UygunIs* dizi, int kapasite);
    int topluTeklif(int enCok);                      // oncelik sirasinda; gonderilen teklif sayisi
    void yzAyarla(bool acik) { yzAcik_ = acik; }     // kapaliyken destekci secilemez (sunum icin)
    bool yzAcik() const { return yzAcik_; }
    bool geriAl(std::string& ozet);                                // talepAc / sec / reddet / bildir / sonuclandir
    bool rota(std::uint32_t talepNo, std::uint32_t destekciNo, veri::YolSonucu& yol) const;

    int acikTalepler(TalepBilgisi* dizi, int kapasite) const;      // oncelik sirasinda
    int gecmis(TalepBilgisi* dizi, int kapasite) const;            // yeniden eskiye
    bool talepGetir(std::uint32_t talepNo, TalepBilgisi& bilgi) const;
    int destekciSayisi() const;
    std::size_t destekciKovaSayisi() const;                        // hash tablosunun su anki kova sayisi (doldukca buyur)
    int eslesenSayisi() const;                                     // ESLESTI durumundaki talepler
    int tamamlananSayisi() const;
    std::size_t geriAlDerinligi() const;
    void geriAlTemizle();                            // acilista yuklenen kayitlar kullanici islemi sayilmaz

    ModelBilgisi modelBilgisi() const;
    // Degisimi en buyuk olandan baslayarak yazar; donen deger gecmisi olan toplam kisi sayisidir.
    int ogrenilenler(OgrenmeSatiri* dizi, int kapasite) const;
    EgitimSonucu yenidenEgit(bool zorla = false);    // en az 32 yeni sonuc gerekir (zorla: en az 1)
    bool modelGeri();                                // onceki surume doner
    const yz::UyumModeli& model() const;

    void anlikAl(kalicilik::Anlik2& a) const;
    bool anlikYukle(const kalicilik::Anlik2& a, std::string& uyari);

    const std::string& hata() const { return hata_; }

private:
    bool esle(std::uint32_t talepNo, std::uint32_t destekciNo, const std::int8_t* oz);   // denetimler yapildiktan sonra
    struct Ic;               // gerceklemesi dayanisma_motoru.cpp icinde
    Ic* ic_;
    std::uint32_t gun_ = 0u;
    bool yzAcik_ = true;
    std::string hata_;
public:
    ~DayanismaMotoru();
    DayanismaMotoru(const DayanismaMotoru&) = delete;
    DayanismaMotoru& operator=(const DayanismaMotoru&) = delete;
};

} // namespace kampus::uygulama
#endif
