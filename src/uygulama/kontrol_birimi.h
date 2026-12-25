#ifndef KAMPUS_UYGULAMA_KONTROL_BIRIMI_H
#define KAMPUS_UYGULAMA_KONTROL_BIRIMI_H

#include <cstdint>
#include <ostream>
#include <string>

#include "../ortak/turler.h"
#include "dayanisma_motoru.h"
#include "../yapay_zeka/anlam_agi.h"
#include "../asm_cekirdek/mux_sayac_asm.h"
#include "../asm_cekirdek/onbellek_l1.h"
#include "../veri_yapilari/agaclar.h"
#include "../veri_yapilari/bagli_listeler.h"
#include "../veri_yapilari/hash_tablosu.h"
#include "../veri_yapilari/kampus_grafi.h"
#include "../veri_yapilari/max_heap.h"
#include "../veri_yapilari/yigin_kuyruk.h"
#include "../kalicilik/kalicilik_bin.h"
#include "../log/sistem_gunlugu.h"

namespace kampus::uygulama {

struct BoruHattiKaydi {
    bool dolu = false;
    std::uint32_t komut32 = 0u;
    UygulamaKomutAlanlari alanlar{};
    std::string ozet;
};

class KontrolBirimi {
public:
    explicit KontrolBirimi(log::SistemGunlugu& gunluk);

    // Baslangic demo verisi (kampus hiyerarsisi, binalar, ornek ogrenci ve talepler)
    void OrnekVeriYukle();

    // 5 asamali uygulama boru hatti: Fetch -> Decode -> Execute -> Memory -> WriteBack
    bool KomutCalistir(std::uint32_t komut32,
                       std::uint32_t paket32,
                       std::uint32_t beklemeGunu,
                       bool ayrintiGoster,
                       std::ostream& os,
                       std::uint32_t* sonucDegeri = nullptr);

    // Son 3 talebin cakismali saat darbesi (IF-ID-EX-MEM-WB) gorunumunu yazar.
    void UcTaleplikSaatDarbesiYazdir(std::ostream& os) const;

    // Dogrudan yardimci islemler (menu tarafindan kullanilir)
    bool ProfilEkleVeyaGuncelle(std::uint32_t ogrNo, std::uint32_t paket32);
    bool ProfilBul(std::uint32_t ogrNo, std::uint32_t& paket32, bool& l1Hit);
    bool RotaBul(int baslangic, int hedef, bool sadeceEngelsiz, bool bfsKullan,
                 veri::YolSonucu& sonuc) const;
    bool AgacKarsilastir(std::ostream& os) const;
    void IstatistikYazdir(std::ostream& os) const;

    // Kalicilik (.bin)
    kalicilik::KalicilikSonuc Kaydet(const std::string& yol = kalicilik::VARSAYILAN_BELLEK_YOLU);
    kalicilik::KalicilikSonuc Yukle(const std::string& yol = kalicilik::VARSAYILAN_BELLEK_YOLU);

    // Goruntuyu motora yukler; profil tablosu, L1 ve siralari ondan yeniden kurar. Hata varsa bellek degismez.
    bool AnlikUygula(const kalicilik::Anlik2& anlik, std::string& uyari);
    // Anlam Agi (KDA-S): serbest cumleden kategori, aciliyet ve bina. Yapay zeka kapaliysa veya metin cok kisaysa false.
    bool MetinAnla(const std::string& utf8, yz::Anlam& sonuc);
    void VeriyiTemizle();                    // ogrenci, talep ve siralar; model ve kampus grafi kalir
    void SiralariYenile() { BeklemeSirasiKur(); }
    static std::uint32_t Bugun();            // gercek takvim gunu (gun % 7 == 0: pazartesi)

    // Oturum ici boru hatti ayrinti modu
    void AyrintiModuAyarla(bool acik) { ayrintiModu_ = acik; }
    bool AyrintiModu() const { return ayrintiModu_; }

    // Aktif odunc ve teslim sayilari geri alma, yukleme ve arayuz islemlerinden sonra da motorla ayni kalir.
    asm_cekirdek::IslemSayaclari Sayaclar() const;
    // Talep, oneri, geri bildirim ve model islemlerinin tek kaynagi
    DayanismaMotoru& Motor() { return motor_; }
    const DayanismaMotoru& Motor() const { return motor_; }
    const veri::KampusGrafi& Graf() const { return graf_; }
    void ModelYazdir(std::ostream& os) const;

    const asm_cekirdek::L1OnBellek& OnBellek() const { return l1_; }
    std::size_t UndoDerinligi() const { return motor_.geriAlDerinligi(); }

private:
    void BeklemeSirasiKur();
    void OneriYazdir(const OneriSonucu& r, std::ostream& os) const;
    void BoruHattiKaydiEkle(std::uint32_t komut32, const UygulamaKomutAlanlari& alanlar,
                            const std::string& ozet);
    void BellegiSifirla();

    log::SistemGunlugu& gunluk_;
    kda_s::SistolikDizi anlamDizisi_;
    asm_cekirdek::L1OnBellek l1_;
    asm_cekirdek::IslemSayaclari sayaclar_{};

    // MYM203 bellek ici veri yapilari (sifir STL kapsayicisi)
    veri::HashTablosu<std::uint32_t, std::uint32_t> profiller_;
    DayanismaMotoru motor_;
    veri::DaireselListe nobetSirasi_;
    veri::DaireselQueue<std::uint32_t> beklemeSirasi_;
    veri::HiyerarsikAgac kampusAgaci_;
    veri::BSTAgaci kaynakBst_;
    veri::AVLAgaci kaynakAvl_;
    veri::KampusGrafi graf_;
    bool ayrintiModu_;
    BoruHattiKaydi sonUcIslem_[3];
    std::size_t sonUcIndeks_;
    std::size_t sonUcSayi_;
};

} // namespace kampus::uygulama

#endif // KAMPUS_UYGULAMA_KONTROL_BIRIMI_H
