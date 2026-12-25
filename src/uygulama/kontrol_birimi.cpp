#include "kontrol_birimi.h"

#include <iomanip>
#include <sstream>

#include "../asm_cekirdek/boole_asm.h"
#include "../asm_cekirdek/oncelik_asm.h"
#include "../asm_cekirdek/paket_asm.h"

namespace kampus::uygulama {

KontrolBirimi::KontrolBirimi(log::SistemGunlugu& gunluk)
    : gunluk_(gunluk),
      l1_(),
      sayaclar_{},
      profiller_(HASH_TABLO_BOYUTU),
      talepKomutlari_(HASH_TABLO_BOYUTU),
      talepPaketleri_(HASH_TABLO_BOYUTU),
      talepBeklemeleri_(HASH_TABLO_BOYUTU),
      oncelikKuyrugu_(),
      aktifIlanlar_(),
      tamamlananlar_(),
      nobetSirasi_(),
      beklemeSirasi_(32u),
      kampusAgaci_(),
      kaynakBst_(),
      kaynakAvl_(),
      graf_(),
      undoYigini_(),
      sonrakiTalepId_(1u),
      ayrintiModu_(false),
      sonUcIslem_{},
      sonUcIndeks_(0u),
      sonUcSayi_(0u) {
    asm_cekirdek::SayaclariSifirla(sayaclar_);
    OrnekVeriYukle();
}

void KontrolBirimi::BellegiSifirla() {
    l1_.Temizle();
    asm_cekirdek::SayaclariSifirla(sayaclar_);
    profiller_.temizle();
    talepKomutlari_.temizle();
    talepPaketleri_.temizle();
    talepBeklemeleri_.temizle();
    oncelikKuyrugu_.temizle();
    aktifIlanlar_.temizle();
    tamamlananlar_.temizle();
    nobetSirasi_.temizle();
    beklemeSirasi_.temizle();
    kaynakBst_.temizle();
    kaynakAvl_.temizle();
    undoYigini_.temizle();
    sonrakiTalepId_ = 1u;
}

void KontrolBirimi::OrnekVeriYukle() {
    // 4 duzeyli kampus hiyerarsisi: Fakulte -> Bolum -> Ders -> Materyal
    kampusAgaci_.temizle();
    kampusAgaci_.kokAyarla(1, "Muhendislik Fakultesi");
    kampusAgaci_.ekle(1, 10, "Bilgisayar Muhendisligi");
    kampusAgaci_.ekle(10, 100, "MYM203 Veri Yapilari");
    kampusAgaci_.ekle(100, 1000, "Ders Kitabi: Veri Yapilari");
    kampusAgaci_.ekle(10, 101, "MYM205 Bilgisayar Organizasyonu");
    kampusAgaci_.ekle(101, 1010, "Assembly Laboratuvar Notlari");

    // Kampus grafi: binalar (0..255), mesafe + engelsiz erisim bayragi
    graf_.temizle();
    graf_.kenarEkle(40, 41, 120, true, true);   // Merkez Kutuphane <-> Muh. A (engelsiz)
    graf_.kenarEkle(41, 45, 180, true, true);   // Muh. A <-> Bilgisayar Lab (engelsiz)
    graf_.kenarEkle(40, 42, 90, false, true);   // Merdivenli kisayol (engelliye uygun degil)
    graf_.kenarEkle(42, 45, 110, true, true);   // Muh. B <-> Bilgisayar Lab (engelsiz)
    graf_.kenarEkle(45, 50, 200, true, true);   // Bilgisayar Lab <-> Yemekhane (engelsiz)
    graf_.kenarEkle(40, 50, 350, true, true);   // Kutuphane <-> Yemekhane (engelsiz)

    // Ornek ogrenci profilleri (ogrNo -> paket32)
    const std::uint32_t ogr1 = 1001u;
    const std::uint32_t ogr2 = 1002u;
    const std::uint32_t ogr3 = 1003u;
    const std::uint32_t p1 = asm_cekirdek::Paketle_ASM(
        3u, 12u, 45u, 6u, static_cast<std::uint8_t>(BAYRAK_A | BAYRAK_B | BAYRAK_C));
    const std::uint32_t p2 = asm_cekirdek::Paketle_ASM(
        1u, 10u, 40u, 4u, static_cast<std::uint8_t>(BAYRAK_B | BAYRAK_C | BAYRAK_UST_DONEM));
    const std::uint32_t p3 = asm_cekirdek::Paketle_ASM(
        4u, 14u, 50u, 2u, static_cast<std::uint8_t>(BAYRAK_A | BAYRAK_B | BAYRAK_REFAKAT));

    ProfilEkleVeyaGuncelle(ogr1, p1);
    ProfilEkleVeyaGuncelle(ogr2, p2);
    ProfilEkleVeyaGuncelle(ogr3, p3);

    nobetSirasi_.sonaEkle(veri::ListeOgesi{ogr1, 45u});
    nobetSirasi_.sonaEkle(veri::ListeOgesi{ogr2, 40u});
    nobetSirasi_.sonaEkle(veri::ListeOgesi{ogr3, 50u});

    // BST/AVL karsilastirmasi icin ornek kaynaklar
    kaynakBst_.temizle();
    kaynakAvl_.temizle();
    for (int id = 1; id <= 15; ++id) {
        const std::uint32_t p = asm_cekirdek::Paketle_ASM(
            static_cast<std::uint8_t>(id % 5),
            static_cast<std::uint8_t>((id % 14) + 1),
            static_cast<std::uint8_t>(40 + (id % 10)),
            static_cast<std::uint8_t>((id % 8) + 1),
            static_cast<std::uint8_t>(BAYRAK_A | BAYRAK_B));
        kaynakBst_.ekle(id, p);
        kaynakAvl_.ekle(id, p);
    }

    gunluk_.bilgi("Ornek kampus verileri bellekte hazirlandi.");
}

bool KontrolBirimi::ProfilEkleVeyaGuncelle(std::uint32_t ogrNo, std::uint32_t paket32) {
    if (profiller_.varMi(ogrNo)) {
        profiller_.guncelle(ogrNo, paket32);
    } else {
        profiller_.ekle(ogrNo, paket32);
    }
    l1_.Yaz(ogrNo, paket32);
    return true;
}

bool KontrolBirimi::ProfilBul(std::uint32_t ogrNo, std::uint32_t& paket32, bool& l1Hit) {
    if (l1_.Oku(ogrNo, paket32)) {
        l1Hit = true;
        return true;
    }
    l1Hit = false;
    const std::uint32_t* bulunan = profiller_.bul(ogrNo);
    if (bulunan == nullptr) {
        return false;
    }
    paket32 = *bulunan;
    l1_.Yaz(ogrNo, paket32);
    return true;
}

bool KontrolBirimi::RotaBul(int baslangic, int hedef, bool sadeceEngelsiz, bool bfsKullan,
                            veri::YolSonucu& sonuc) const {
    if (bfsKullan) {
        return graf_.bfs(baslangic, hedef, sonuc, sadeceEngelsiz);
    }
    if (sadeceEngelsiz) {
        return graf_.engelsizDijkstra(baslangic, hedef, sonuc);
    }
    return graf_.bfs(baslangic, hedef, sonuc, false);
}

bool KontrolBirimi::KayitliTalepVerisi(std::uint32_t talepId, std::uint32_t& komut32,
                                       std::uint32_t& paket32,
                                       std::uint32_t& beklemeGunu) const {
    const std::uint32_t* k = talepKomutlari_.bul(talepId);
    const std::uint32_t* p = talepPaketleri_.bul(talepId);
    const std::uint32_t* b = talepBeklemeleri_.bul(talepId);
    if (k == nullptr || p == nullptr || b == nullptr) {
        return false;
    }
    komut32 = *k;
    paket32 = *p;
    beklemeGunu = *b;
    return true;
}

void KontrolBirimi::BoruHattiKaydiEkle(std::uint32_t komut32,
                                       const UygulamaKomutAlanlari& alanlar,
                                       const std::string& ozet) {
    BoruHattiKaydi& kayit = sonUcIslem_[sonUcIndeks_];
    kayit.dolu = true;
    kayit.komut32 = komut32;
    kayit.alanlar = alanlar;
    kayit.ozet = ozet;
    sonUcIndeks_ = (sonUcIndeks_ + 1u) % 3u;
    if (sonUcSayi_ < 3u) {
        ++sonUcSayi_;
    }
}

void KontrolBirimi::UcTaleplikSaatDarbesiYazdir(std::ostream& os) const {
    os << "\n=== 5 Asamali Uygulama Boru Hatti (Son 3 Talep Saat Darbesi) ===\n";
    if (sonUcSayi_ == 0u) {
        os << "Henuz boru hattindan gecmis komut yok.\n";
        return;
    }
    os << "Komut            | C1  C2  C3  C4  C5  C6  C7\n";
    os << "-----------------+---------------------------\n";
    const char* asamalar[5] = {"IF", "ID", "EX", "MM", "WB"};
    const std::size_t bas = (sonUcIndeks_ + 3u - sonUcSayi_) % 3u;
    for (std::size_t i = 0u; i < sonUcSayi_; ++i) {
        const BoruHattiKaydi& k = sonUcIslem_[(bas + i) % 3u];
        os << std::left << std::setw(16)
           << asm_cekirdek::OpcodeAdi(k.alanlar.opcode) << " | ";
        for (std::size_t c = 0u; c < 7u; ++c) {
            if (c >= i && c < i + 5u) {
                os << std::setw(4) << asamalar[c - i];
            } else {
                os << " .  ";
            }
        }
        os << "  (" << k.ozet << ")\n";
    }
}

bool KontrolBirimi::KomutCalistir(std::uint32_t komut32,
                                  std::uint32_t paket32,
                                  std::uint32_t beklemeGunu,
                                  bool ayrintiGoster,
                                  std::ostream& os,
                                  std::uint32_t* sonucDegeri) {
    // 1. FETCH
    const std::uint32_t alinanKomut = komut32;

    // 2. DECODE (x86 __asm KomutCoz + MUX/DEMUX OpcodeYonlendir)
    const UygulamaKomutAlanlari alan = asm_cekirdek::KomutCoz_ASM(alinanKomut);
    const std::int32_t kanal = asm_cekirdek::OpcodeYonlendir_ASM(alan.opcode);
    if (kanal < 0) {
        gunluk_.uyari("Gecersiz uygulama opcode: " + std::to_string(alan.opcode));
        os << "[HATA] Gecersiz opcode: " << static_cast<unsigned>(alan.opcode) << '\n';
        return false;
    }

    const PaketVerisi paket = asm_cekirdek::Coz_ASM(paket32);
    if (ayrintiGoster || ayrintiModu_) {
        os << "\n[IF] Komut=0x" << std::hex << std::uppercase << std::setw(8) << std::setfill('0')
           << alinanKomut << std::dec << std::setfill(' ') << '\n';
        os << "[ID] Opcode=" << asm_cekirdek::OpcodeAdi(alan.opcode)
           << " (" << kanal << "), OgrId=" << alan.ogrId
           << ", KaynakId=" << alan.kaynakId
           << ", Durum=" << asm_cekirdek::DurumAdi(alan.durum) << '\n';
    }

    // 3. EXECUTE / 4. MEMORY / 5. WRITE-BACK
    bool basarili = true;
    std::ostringstream ozetAkisi;
    std::uint32_t cikti = 0u;

    switch (static_cast<UygulamaOpcode>(kanal)) {
        case UygulamaOpcode::TALEP_EKLE: {
            const std::uint32_t talepId = (alan.kaynakId != 0u) ? alan.kaynakId : sonrakiTalepId_++;
            if (talepId >= sonrakiTalepId_) {
                sonrakiTalepId_ = talepId + 1u;
            }
            const bool refakat = (paket.bayrak & BAYRAK_REFAKAT) != 0u;
            const std::int32_t puan = asm_cekirdek::OncelikPuani_ASM(
                static_cast<std::int32_t>(paket.aciliyet),
                static_cast<std::int32_t>(beklemeGunu),
                refakat,
                static_cast<std::int32_t>(paket.bina),
                40);

            talepKomutlari_.ekle(talepId, alinanKomut);
            talepPaketleri_.ekle(talepId, paket32);
            talepBeklemeleri_.ekle(talepId, beklemeGunu);
            oncelikKuyrugu_.ekle(puan, talepId);
            aktifIlanlar_.sonaEkle(veri::ListeOgesi{talepId, paket32});
            beklemeSirasi_.ekle(talepId);
            l1_.Yaz(talepId, paket32);

            UndoKaydi geri{};
            geri.tip = UndoTipi::TalepEkle;
            geri.talepId = talepId;
            geri.ogrNo = alan.ogrId;
            geri.komut32 = alinanKomut;
            geri.paket32 = paket32;
            geri.beklemeGunu = beklemeGunu;
            geri.oncelik = puan;
            undoYigini_.it(geri);

            asm_cekirdek::SayacGuncelle_ASM(sayaclar_, alan.opcode);
            cikti = talepId;
            ozetAkisi << "Talep#" << talepId << " Puan=" << puan;
            gunluk_.bilgi("TALEP_EKLE: id=" + std::to_string(talepId) +
                          " puan=" + std::to_string(puan));
            break;
        }
        case UygulamaOpcode::ESLESTIR: {
            veri::HeapOgesi tepe{};
            if (!oncelikKuyrugu_.cikarMax(tepe)) {
                os << "[BILGI] Eslestirilecek aktif talep yok.\n";
                basarili = false;
                ozetAkisi << "Kuyruk bos";
                break;
            }
            std::uint32_t tKomut = 0u, tPaket = 0u, tBekleme = 0u;
            if (!KayitliTalepVerisi(tepe.id, tKomut, tPaket, tBekleme)) {
                // Oncelik kuyrugunda geri alinmis eski bir kayit olabilir
                basarili = false;
                ozetAkisi << "Gecersiz talep#" << tepe.id;
                break;
            }
            const PaketVerisi tVeri = asm_cekirdek::Coz_ASM(tPaket);
            const bool uygun = asm_cekirdek::EslesmeUygunMu_ASM(tVeri.bayrak);
            aktifIlanlar_.sil(tepe.id);
            tamamlananlar_.sonaEkle(veri::ListeOgesi{tepe.id, tPaket});

            UndoKaydi geri{};
            geri.tip = UndoTipi::Eslestir;
            geri.talepId = tepe.id;
            geri.komut32 = tKomut;
            geri.paket32 = tPaket;
            geri.beklemeGunu = tBekleme;
            geri.oncelik = tepe.oncelik;
            undoYigini_.it(geri);

            asm_cekirdek::SayacGuncelle_ASM(sayaclar_, alan.opcode);
            cikti = tepe.id;
            ozetAkisi << "Eslesti#" << tepe.id << (uygun ? " (Uygun)" : " (Kismi)");
            gunluk_.bilgi("ESLESTIR: id=" + std::to_string(tepe.id) +
                          " puan=" + std::to_string(tepe.oncelik));
            break;
        }
        case UygulamaOpcode::GERI_AL: {
            UndoKaydi son{};
            if (!undoYigini_.cikar(son)) {
                os << "[BILGI] Geri alinacak islem yok.\n";
                basarili = false;
                ozetAkisi << "Undo bos";
                break;
            }
            if (son.tip == UndoTipi::TalepEkle) {
                aktifIlanlar_.sil(son.talepId);
                talepKomutlari_.sil(son.talepId);
                talepPaketleri_.sil(son.talepId);
                talepBeklemeleri_.sil(son.talepId);
                l1_.GecersizKil(son.talepId);
                ozetAkisi << "GeriAl Talep#" << son.talepId;
            } else {
                tamamlananlar_.sil(son.talepId);
                aktifIlanlar_.sonaEkle(veri::ListeOgesi{son.talepId, son.paket32});
                oncelikKuyrugu_.ekle(son.oncelik, son.talepId);
                ozetAkisi << "GeriAl Eslesme#" << son.talepId;
            }
            asm_cekirdek::SayacGuncelle_ASM(sayaclar_, alan.opcode);
            cikti = son.talepId;
            gunluk_.bilgi("GERI_AL: id=" + std::to_string(son.talepId));
            break;
        }
        case UygulamaOpcode::ARA: {
            bool hit = false;
            std::uint32_t bulunan = 0u;
            basarili = ProfilBul(alan.ogrId, bulunan, hit);
            cikti = bulunan;
            ozetAkisi << "Ara#" << alan.ogrId << (basarili ? (hit ? " L1-HIT" : " HASH-MISS") : " YOK");
            break;
        }
        case UygulamaOpcode::KAYDET: {
            const kalicilik::KalicilikSonuc s = Kaydet();
            basarili = s.basarili();
            ozetAkisi << (basarili ? "Kaydedildi" : s.mesaj);
            break;
        }
        case UygulamaOpcode::YUKLE: {
            const kalicilik::KalicilikSonuc s = Yukle();
            basarili = s.basarili();
            ozetAkisi << (basarili ? "Yuklendi" : s.mesaj);
            break;
        }
        case UygulamaOpcode::ISTATISTIK: {
            IstatistikYazdir(os);
            ozetAkisi << "Istatistik";
            break;
        }
        default:
            basarili = false;
            ozetAkisi << "Tanimsiz";
            break;
    }

    if (ayrintiGoster || ayrintiModu_) {
        os << "[EX] " << ozetAkisi.str() << '\n';
        os << "[MM] AktifIlan=" << aktifIlanlar_.boyut()
           << ", Tamamlanan=" << tamamlananlar_.boyut()
           << ", Undo=" << undoYigini_.boyut() << '\n';
        os << "[WB] ToplamTalep=" << sayaclar_.toplamTalep
           << ", AktifOdunc=" << sayaclar_.aktifOdunc
           << ", L1Hit=" << l1_.HitSayisi()
           << ", L1Miss=" << l1_.MissSayisi() << '\n';
    }

    BoruHattiKaydiEkle(alinanKomut, alan, ozetAkisi.str());
    if (sonucDegeri != nullptr) {
        *sonucDegeri = cikti;
    }
    return basarili;
}

bool KontrolBirimi::AgacKarsilastir(std::ostream& os) const {
    veri::BSTAgaci bst;
    veri::AVLAgaci avl;
    for (int i = 1; i <= 100; ++i) {
        bst.ekle(i, static_cast<std::uint32_t>(i));
        avl.ekle(i, static_cast<std::uint32_t>(i));
    }
    const int bstY = bst.yukseklik();
    const int avlY = avl.yukseklik();
    os << "\n=== 1..100 Sirali Ekleme: BST vs AVL ===\n";
    os << "BST yukseklik : " << bstY << " (dejenere O(n))\n";
    os << "AVL yukseklik : " << avlY << " (dengeli O(log n))\n";
    os << "AVL dengeli   : " << (avl.dengeliMi() ? "EVET" : "HAYIR") << '\n';
    return (bstY == 100) && (avlY <= 8) && avl.dengeliMi();
}

void KontrolBirimi::IstatistikYazdir(std::ostream& os) const {
    os << "\n=== Sistem Istatistikleri ===\n";
    os << "Profiller (Hash)     : " << profiller_.boyut()
       << " (kova=" << profiller_.kovaSayisi()
       << ", yuk=" << std::fixed << std::setprecision(2) << profiller_.yukFaktoru() << ")\n";
    os << "Aktif Ilanlar (List) : " << aktifIlanlar_.boyut() << '\n';
    os << "Tamamlananlar (DLL)  : " << tamamlananlar_.boyut() << '\n';
    os << "Nobet Sirasi (CLL)   : " << nobetSirasi_.boyut() << '\n';
    os << "Bekleme Sirasi (FIFO): " << beklemeSirasi_.boyut() << '\n';
    os << "Oncelik Kuyrugu(Heap): " << oncelikKuyrugu_.boyut() << '\n';
    os << "Geri Al (Stack)      : " << undoYigini_.boyut() << '\n';
    os << "Hiyerarsik Agac      : " << kampusAgaci_.dugumSayisi()
       << " dugum, yukseklik=" << kampusAgaci_.yukseklik() << '\n';
    os << "Flip-Flop Sayaclar   : Talep=" << sayaclar_.toplamTalep
       << ", Eslesme=" << sayaclar_.toplamEslesme
       << ", AktifOdunc=" << sayaclar_.aktifOdunc
       << ", GeriAl=" << sayaclar_.geriAlSayisi << '\n';
    os << "L1 On Bellek         : Hit=" << l1_.HitSayisi()
       << ", Miss=" << l1_.MissSayisi()
       << ", Oran=" << std::fixed << std::setprecision(2) << (l1_.HitOrani() * 100.0) << "%\n";
}

kalicilik::KalicilikSonuc KontrolBirimi::Kaydet(const std::string& yol) {
    kalicilik::BellekAnlikGoruntu anlik;

    // Aktif ilanlari sabit boyutlu tampona kopyala
    const std::size_t n = aktifIlanlar_.boyut();
    if (n > 0u) {
        veri::ListeOgesi* dizi = new veri::ListeOgesi[n];
        const std::size_t kopyalanan = aktifIlanlar_.diziyeKopyala(dizi, n);
        for (std::size_t i = 0u; i < kopyalanan; ++i) {
            std::uint32_t k = 0u, p = 0u, b = 0u;
            if (KayitliTalepVerisi(dizi[i].id, k, p, b)) {
                anlik.talepler.push_back(kalicilik::TalepKaydi{k, p, b});
            }
        }
        delete[] dizi;
    }

    // Bilinen nobet profillerini kaydet
    const std::size_t m = nobetSirasi_.boyut();
    if (m > 0u) {
        veri::ListeOgesi* profDizi = new veri::ListeOgesi[m];
        const std::size_t kopyalanan = nobetSirasi_.diziyeKopyala(profDizi, m);
        for (std::size_t i = 0u; i < kopyalanan; ++i) {
            const std::uint32_t* p = profiller_.bul(profDizi[i].id);
            if (p != nullptr) {
                anlik.profiller.push_back(kalicilik::ProfilKaydi{profDizi[i].id, *p});
            }
        }
        delete[] profDizi;
    }

    const kalicilik::KalicilikSonuc sonuc = kalicilik::kalicilikKaydet(anlik, yol);
    if (sonuc.basarili()) {
        gunluk_.bilgi("Bellek anlik goruntusu kaydedildi: " + yol);
    } else {
        gunluk_.hata("Kaydetme hatasi: " + sonuc.mesaj);
    }
    return sonuc;
}

kalicilik::KalicilikSonuc KontrolBirimi::Yukle(const std::string& yol) {
    kalicilik::BellekAnlikGoruntu anlik;
    kalicilik::AlanDogrulamaSinirlari sinirlar;
    sinirlar.maksOgrNo = 999999u;
    sinirlar.maksBeklemeGunu = 3650u;

    const kalicilik::KalicilikSonuc sonuc = kalicilik::kalicilikYukle(anlik, yol, sinirlar);
    if (!sonuc.basarili()) {
        gunluk_.uyari("Yukleme basarisiz (" + yol + "): " + sonuc.mesaj);
        return sonuc;
    }

    BellegiSifirla();
    for (const kalicilik::ProfilKaydi& pr : anlik.profiller) {
        ProfilEkleVeyaGuncelle(pr.ogrNo, pr.paket32);
        nobetSirasi_.sonaEkle(veri::ListeOgesi{pr.ogrNo, asm_cekirdek::Coz_ASM(pr.paket32).bina});
    }
    for (const kalicilik::TalepKaydi& tr : anlik.talepler) {
        const UygulamaKomutAlanlari alan = asm_cekirdek::KomutCoz_ASM(tr.komut32);
        const std::uint32_t tid = (alan.kaynakId != 0u) ? alan.kaynakId : sonrakiTalepId_++;
        if (tid >= sonrakiTalepId_) {
            sonrakiTalepId_ = tid + 1u;
        }
        const PaketVerisi pv = asm_cekirdek::Coz_ASM(tr.paket32);
        const std::int32_t puan = asm_cekirdek::OncelikPuani_ASM(
            static_cast<std::int32_t>(pv.aciliyet),
            static_cast<std::int32_t>(tr.beklemeGunu),
            (pv.bayrak & BAYRAK_REFAKAT) != 0u,
            static_cast<std::int32_t>(pv.bina),
            40);
        talepKomutlari_.ekle(tid, tr.komut32);
        talepPaketleri_.ekle(tid, tr.paket32);
        talepBeklemeleri_.ekle(tid, tr.beklemeGunu);
        oncelikKuyrugu_.ekle(puan, tid);
        aktifIlanlar_.sonaEkle(veri::ListeOgesi{tid, tr.paket32});
        beklemeSirasi_.ekle(tid);
        l1_.Yaz(tid, tr.paket32);
    }

    gunluk_.bilgi("Bellek anlik goruntusu yuklendi: " + yol);
    return sonuc;
}

} // namespace kampus::uygulama
