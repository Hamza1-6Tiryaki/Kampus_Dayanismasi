#include "menuler.h"
#include "mimari_kiyas.h"

#include <iostream>
#include <limits>
#include <sstream>
#include <string>
#include <vector>

#define WIN32_LEAN_AND_MEAN
#include <windows.h>

#include "../asm_cekirdek/boole_asm.h"
#include "../asm_cekirdek/mux_sayac_asm.h"
#include "../asm_cekirdek/oncelik_asm.h"
#include "../asm_cekirdek/paket_asm.h"
#include "../kda32/boru_hatti.h"
#include "../kda32/cevirici.h"
#include "../kda32/hazard_opt.h"
#include "../kda32/isa.h"
#include "../kda32/islemci.h"
#include "demo_sunum.h"

namespace kampus::uygulama {

namespace {

bool TamsayiOku(const char* istem, std::int32_t& deger, std::int32_t minVal, std::int32_t maxVal) {
    std::cout << istem;
    std::int32_t gecici = 0;
    if (!(std::cin >> gecici)) {
        if (std::cin.eof()) {
            return false;
        }
        std::cin.clear();
        std::cin.ignore((std::numeric_limits<std::streamsize>::max)(), '\n');
        std::cout << "[UYARI] Gecersiz sayi girdisi.\n";
        return false;
    }
    std::cin.ignore((std::numeric_limits<std::streamsize>::max)(), '\n');
    if (gecici < minVal || gecici > maxVal) {
        std::cout << "[UYARI] Deger [" << minVal << ", " << maxVal << "] araliginda olmalidir.\n";
        return false;
    }
    deger = gecici;
    return true;
}

void MenuTalepEkle(KontrolBirimi& kontrol) {
    std::int32_t ogrId = 1001, kat = 3, acil = 12, bina = 45, donem = 6, bayrak = 5, bekleme = 3;
    if (!TamsayiOku("Ogrenci ID (1-4095): ", ogrId, 1, 4095)) return;
    if (!TamsayiOku("Kategori (0 kitap, 1 lab, 2 not, 3 mentorluk, 4 askida, 5 refakat): ", kat, 0, 5)) return;
    if (!TamsayiOku("Aciliyet (1-15): ", acil, 1, 15)) return;
    if (!TamsayiOku("Bina kodu (0-255): ", bina, 0, 255)) return;
    if (!TamsayiOku("Donem/Miktar (0-255): ", donem, 0, 255)) return;
    if (!TamsayiOku("Bayraklar (0 veya refakat icin 64; A-D her aday icin hesaplanir): ", bayrak, 0, 255)) return;
    if (!TamsayiOku("Bekleme gunu (0-365): ", bekleme, 0, 365)) return;

    const std::uint32_t paket32 = asm_cekirdek::Paketle_ASM(
        static_cast<std::uint8_t>(kat),
        static_cast<std::uint8_t>(acil),
        static_cast<std::uint8_t>(bina),
        static_cast<std::uint8_t>(donem),
        static_cast<std::uint8_t>(bayrak));
    const std::uint32_t komut32 = asm_cekirdek::KomutPaketle_ASM(
        static_cast<std::uint8_t>(UygulamaOpcode::TALEP_EKLE),
        static_cast<std::uint16_t>(ogrId),
        0u,
        static_cast<std::uint8_t>(KaynakDurumu::MUSAIT));

    std::uint32_t yeniId = 0u;
    if (kontrol.KomutCalistir(komut32, paket32, static_cast<std::uint32_t>(bekleme),
                              true, std::cout, &yeniId)) {
        std::cout << "[OK] Talep eklendi. ID=" << yeniId
                  << " Paket=0x" << std::hex << std::uppercase << paket32
                  << std::dec << '\n';
    }
}

void MenuEslestir(KontrolBirimi& kontrol) {
    const std::uint32_t komut32 = asm_cekirdek::KomutPaketle_ASM(
        static_cast<std::uint8_t>(UygulamaOpcode::ESLESTIR),
        0u, 0u, static_cast<std::uint8_t>(KaynakDurumu::ODUNC_VERILDI));
    kontrol.KomutCalistir(komut32, 0u, 0u, true, std::cout);
}

void MenuGeriAl(KontrolBirimi& kontrol) {
    const std::uint32_t komut32 = asm_cekirdek::KomutPaketle_ASM(
        static_cast<std::uint8_t>(UygulamaOpcode::GERI_AL),
        0u, 0u, static_cast<std::uint8_t>(KaynakDurumu::MUSAIT));
    kontrol.KomutCalistir(komut32, 0u, 0u, true, std::cout);
}

void MenuRota(const KontrolBirimi& kontrol) {
    std::int32_t bas = 40, hedef = 45, engelsiz = 1, yontem = 0;
    if (!TamsayiOku("Baslangic bina (0-255, ornek 40): ", bas, 0, 255)) return;
    if (!TamsayiOku("Hedef bina (0-255, ornek 45): ", hedef, 0, 255)) return;
    if (!TamsayiOku("Sadece engelsiz rota? (1=Evet, 0=Hayir): ", engelsiz, 0, 1)) return;
    if (!TamsayiOku("Algoritma (0=Dijkstra, 1=BFS): ", yontem, 0, 1)) return;

    veri::YolSonucu sonuc{};
    if (!kontrol.RotaBul(bas, hedef, engelsiz == 1, yontem == 1, sonuc) || !sonuc.bulundu) {
        std::cout << "[BILGI] Belirtilen kriterlerle rota bulunamadi.\n";
        return;
    }
    std::cout << "[OK] Rota: ";
    for (int i = 0; i < sonuc.yolUzunlugu; ++i) {
        std::cout << sonuc.yol[i];
        if (i + 1 < sonuc.yolUzunlugu) std::cout << " -> ";
    }
    std::cout << " (Toplam mesafe/adim: " << sonuc.toplamMesafe << ")\n";
}

void MenuAsmLaboratuvar(KontrolBirimi& kontrol) {
    std::cout << "\n--- ASM & MYM205 Dogrulama Ozeti ---\n";
    const std::uint32_t p = asm_cekirdek::Paketle_ASM(3, 12, 45, 6, 5);
    std::cout << "Paketle_ASM(3,12,45,6,5) = 0x" << std::hex << std::uppercase << p
              << std::dec << " (beklenen 0x3C2D0605)\n";
    std::cout << "OncelikPuani_ASM(12,3,0,45,40) = "
              << asm_cekirdek::OncelikPuani_ASM(12, 3, false, 45, 40)
              << " (beklenen 118)\n";
    asm_cekirdek::KarnaughHaritasiYazdir(std::cout);
    kontrol.UcTaleplikSaatDarbesiYazdir(std::cout);
}

void MenuKalicilik(KontrolBirimi& kontrol) {
    std::int32_t alt = 1;
    if (!TamsayiOku("1=Kaydet (.bin), 2=Yukle (.bin): ", alt, 1, 2)) return;
    if (alt == 1) {
        const auto s = kontrol.Kaydet();
        std::cout << (s.basarili() ? "[OK] " : "[HATA] ") << s.mesaj << '\n';
    } else {
        const auto s = kontrol.Yukle();
        std::cout << (s.basarili() ? "[OK] " : "[HATA] ") << s.mesaj << '\n';
    }
}

std::vector<std::uint32_t> DemoAltiKomutRawZincir() {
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

std::vector<std::uint32_t> DemoLoadUseProgrami() {
    return {
        kda32::KodlaI(kda32::Op::ADDI, 1u, 0u, 42),
        kda32::KodlaI(kda32::Op::SW,   1u, 0u, 0),
        kda32::KodlaI(kda32::Op::LW,   2u, 0u, 0),
        kda32::KodlaR(kda32::Op::ADD,  3u, 2u, 1u),
        kda32::KodlaI(kda32::Op::ADDI, 4u, 0u, 10),
        kda32::KodlaI(kda32::Op::ADDI, 5u, 0u, 20),
        kda32::KodlaR(kda32::Op::HALT, 0u, 0u, 0u)
    };
}

std::vector<std::uint32_t> DemoToplamaDongusu1To5() {
    // R1 = 1 (sayac), R2 = 0 (toplam), R3 = 6 (sinir)
    // 3: BEQ R1, R3, 3 (PC 3+1+3 = 7 -> HALT)
    // 4: ADD R2, R2, R1
    // 5: ADDI R1, R1, 1
    // 6: J 3
    // 7: HALT  -> R2 = 15
    return {
        kda32::KodlaI(kda32::Op::ADDI, 1u, 0u, 1),
        kda32::KodlaI(kda32::Op::ADDI, 2u, 0u, 0),
        kda32::KodlaI(kda32::Op::ADDI, 3u, 0u, 6),
        kda32::KodlaI(kda32::Op::BEQ,  1u, 3u, 3),
        kda32::KodlaR(kda32::Op::ADD,  2u, 2u, 1u),
        kda32::KodlaI(kda32::Op::ADDI, 1u, 1u, 1),
        kda32::KodlaJ(kda32::Op::J,    3u),
        kda32::KodlaR(kda32::Op::HALT, 0u, 0u, 0u)
    };
}

void MenuKda32AltMenusu(log::SistemGunlugu& gunluk) {
    std::string aktifKaynakAd = "ornek.kkd (s1=118, u1=1, k1=12)";
    std::string aktifKkd = kda32::OrnekKkdMetni();
    bool kkdTabanli = true;
    std::vector<std::uint32_t> aktifProgram;
    {
        auto der = kda32::KkdDerle(aktifKkd, false);
        if (der.basarili) {
            aktifProgram = der.program;
        }
    }

    bool devam = true;
    while (devam) {
        std::cout << "\n======================================================\n"
                  << "  MENU 9: KDA-32 ISLEMCI, DERLEYICI VE VERI AKIMI\n"
                  << "  Aktif Program: " << aktifKaynakAd
                  << " (" << aktifProgram.size() << " sozcuk)\n"
                  << "======================================================\n"
                  << "1. .kkd Programini Cevir ve Listele (Normal vs -ozel_komut_yok)\n"
                  << "2. Hazard Raporu (RAW / WAR / WAW / Kontrol)\n"
                  << "3. Optimize Et (DAG Liste Cizelgeleme + AyniMi Kontrolu)\n"
                  << "4. 5 Asamali Boru Hattinda Calistir (Tablo / Adim / CSV)\n"
                  << "5. 4 Senaryolu CPI Karsilastirma Tablosu (fwd=0/1 x opt=0/1)\n"
                  << "6. Hazir Demo Programi Sec veya .kkd Kodu Gir\n"
                  << "0. Ana Menuye Don\n"
                  << "------------------------------------------------------\n";

        std::int32_t sec = -1;
        if (!TamsayiOku("KDA-32 Seciminiz: ", sec, 0, 6)) {
            if (std::cin.eof()) {
                break;
            }
            continue;
        }

        switch (sec) {
            case 1: {
                if (!kkdTabanli) {
                    std::cout << "\n--- Aktif Makine Kodu Listesi ---\n"
                              << kda32::ProgramListele(aktifProgram);
                    break;
                }
                const auto normal = kda32::KkdDerle(aktifKkd, false);
                const auto ozelYok = kda32::KkdDerle(aktifKkd, true);
                if (!normal.basarili) {
                    std::cout << "[HATA] Normal derleme: " << normal.hataMesaji << '\n';
                    break;
                }
                if (!ozelYok.basarili) {
                    std::cout << "[HATA] -ozel_komut_yok derleme: " << ozelYok.hataMesaji << '\n';
                    break;
                }
                aktifProgram = normal.program;
                std::cout << "\n--- Normal Derleme (" << normal.program.size() << " sozcuk) ---\n"
                          << kda32::ProgramListele(normal.program);
                std::cout << "\n--- -ozel_komut_yok Derleme (" << ozelYok.program.size() << " sozcuk) ---\n"
                          << kda32::ProgramListele(ozelYok.program);

                kda32::TekCevrimIslemci pNorm, pTemel;
                pNorm.Calistir(normal.program);
                pTemel.Calistir(ozelYok.program);
                bool degEsit = true;
                for (int r = 1; r <= static_cast<int>(normal.degiskenTablosu.boyut()); ++r) {
                    if (pNorm.R[r] != pTemel.R[r]) {
                        degEsit = false;
                    }
                }
                std::cout << "\n--- Tek Cevrimli Referans Sonucu ---\n"
                          << pNorm.YazmacDokumu()
                          << "Normal (" << (normal.program.size() - 1u) << " is komutu) vs -ozel_komut_yok ("
                          << (ozelYok.program.size() - 1u) << " is komutu) degisken esitligi: "
                          << (degEsit ? "EVET (%100 ESIT)" : "HAYIR")
                          << '\n';
                gunluk.bilgi("KDA-32 .kkd cevirme ve karsilastirma calistirildi.");
                break;
            }
            case 2: {
                std::int32_t fwd = 0;
                if (!TamsayiOku("Forwarding acik mi? (0=Kapali, 1=Acik): ", fwd, 0, 1)) break;
                const auto rapor = kda32::HazardAnalizEt(aktifProgram, fwd == 1);
                kda32::HazardRaporuYazdir(rapor, std::cout);
                break;
            }
            case 3: {
                std::int32_t olu = 0;
                std::int32_t fwd = 0;
                if (!TamsayiOku("Olu yazma temizligi aktif olsun mu? (0=Hayir, 1=Evet): ", olu, 0, 1)) break;
                if (!TamsayiOku("Once/sonra tahmini icin forwarding? (0=Kapali, 1=Acik): ", fwd, 0, 1)) break;

                const auto optProg = kda32::OptimizeEt(aktifProgram, olu == 1);
                kda32::OnceSonraTablosuYazdir(aktifProgram, optProg, fwd == 1, std::cout);

                kda32::TekCevrimIslemci refOrijinal, refOpt;
                const bool ok1 = refOrijinal.Calistir(aktifProgram);
                const bool ok2 = refOpt.Calistir(optProg);
                const bool ayni = ok1 && ok2 && kda32::TekCevrimIslemci::AyniMi(refOrijinal, refOpt);
                std::cout << "TekCevrimIslemci AyniMi dogrulamasi: "
                          << (ayni ? "GECTI (%100 OZDES)" : "BASARISIZ") << '\n';
                gunluk.bilgi("KDA-32 optimizer calistirildi; AyniMi=" + std::string(ayni ? "EVET" : "HAYIR"));
                break;
            }
            case 4: {
                std::int32_t fwd = 1, adim = 0, csv = 0;
                if (!TamsayiOku("Forwarding (0=Kapali, 1=Acik): ", fwd, 0, 1)) break;
                if (!TamsayiOku("Calisma modu (0=Tam Calistir, 1=Adim Adim Sunum): ", adim, 0, 1)) break;

                kda32::BoruHattiSimulatoru sim;
                kda32::BoruHattiSonuc sonuc = (adim == 1)
                    ? sim.AdimAdimCalistir(aktifProgram, fwd == 1, std::cin, std::cout)
                    : sim.Calistir(aktifProgram, fwd == 1);

                std::cout << "\n--- IF-ID-EX-MEM-WB Zaman-Uzay Tablosu ---\n"
                          << kda32::BoruHattiSimulatoru::ZamanUzayTablosu(sonuc, 30u);

                std::cout << "\n--- Forwarding Olay Gunlugu (" << sonuc.forwardingGunlugu.size() << ") ---\n";
                for (const auto& s : sonuc.forwardingGunlugu) {
                    std::cout << "  " << s << '\n';
                }

                std::cout << "\n--- Yazmac ve Bellek Degisim Izi (" << sonuc.degisimIzi.size() << ") ---\n";
                for (const auto& s : sonuc.degisimIzi) {
                    std::cout << "  " << s << '\n';
                }

                kda32::TekCevrimIslemci ref;
                ref.Calistir(aktifProgram);
                const bool ayni = kda32::BoruHattiSimulatoru::BoruHattiAyniMi(sonuc, ref);
                std::cout << "\nOzet: Cevrim=" << sonuc.toplamCevrim
                          << ", Komut=" << sonuc.tamamlananKomut
                          << ", Bekleme(S)=" << sonuc.beklemeSayisi
                          << ", Forwarding(*)=" << sonuc.forwardingSayisi
                          << ", Iptal(X)=" << sonuc.iptalSayisi
                          << ", CPI=" << sonuc.cpi
                          << ", Referans AyniMi=" << (ayni ? "EVET" : "HAYIR") << '\n';

                if (TamsayiOku("CSV dosyasina aktarilsin mi? (0=Hayir, 1=veri/boru_hatti_izi.csv): ", csv, 0, 1) &&
                    csv == 1) {
                    const std::string csvYol = "veri/boru_hatti_izi.csv";
                    if (kda32::BoruHattiSimulatoru::CsvDisaAktar(sonuc, csvYol)) {
                        std::cout << "[OK] CSV kaydedildi: " << csvYol << '\n';
                    } else {
                        std::cout << "[HATA] CSV kaydedilemedi: " << csvYol << '\n';
                    }
                }
                break;
            }
            case 5: {
                const auto optProg = kda32::OptimizeEt(aktifProgram, false);
                std::cout << "\n--- 4 Senaryolu CPI Karsilastirmasi (fwd=0/1 x opt=0/1) ---\n"
                          << kda32::BoruHattiSimulatoru::DortSenaryoCpiTablosu(aktifProgram, optProg);
                break;
            }
            case 6: {
                std::cout << "\nDemo Program Secimi:\n"
                          << "  1. ornek.kkd (s1=118, u1=1, k1=12)\n"
                          << "  2. 6 Komutluk Referans RAW Zinciri (16->10 cevrim)\n"
                          << "  3. Load-Use Test Programi (11->10 cevrim)\n"
                          << "  4. 1..5 Toplama Dongusu (BEQ/J, R2=15)\n"
                          << "  5. Kullanici .kkd Satirlari Gir\n";
                std::int32_t dSec = 1;
                if (!TamsayiOku("Secim (1-5): ", dSec, 1, 5)) break;

                if (dSec == 1) {
                    aktifKkd = kda32::OrnekKkdMetni();
                    aktifKaynakAd = "ornek.kkd (s1=118, u1=1, k1=12)";
                    kkdTabanli = true;
                    aktifProgram = kda32::KkdDerle(aktifKkd, false).program;
                } else if (dSec == 2) {
                    aktifKaynakAd = "6 Komutluk Referans RAW Zinciri";
                    kkdTabanli = false;
                    aktifProgram = DemoAltiKomutRawZincir();
                } else if (dSec == 3) {
                    aktifKaynakAd = "Load-Use Test Programi";
                    kkdTabanli = false;
                    aktifProgram = DemoLoadUseProgrami();
                } else if (dSec == 4) {
                    aktifKaynakAd = "1..5 Toplama Dongusu (R2=15)";
                    kkdTabanli = false;
                    aktifProgram = DemoToplamaDongusu1To5();
                } else if (dSec == 5) {
                    std::cout << ".kkd satirlarini girin (bitirmek icin bos satir veya BITIR yazin):\n";
                    std::ostringstream kod;
                    std::string satir;
                    while (std::getline(std::cin, satir)) {
                        if (satir.empty() || satir == "BITIR") {
                            break;
                        }
                        kod << satir << '\n';
                    }
                    const auto der = kda32::KkdDerle(kod.str(), false);
                    if (!der.basarili) {
                        std::cout << "[HATA] " << der.hataMesaji << '\n';
                    } else {
                        aktifKkd = kod.str();
                        aktifKaynakAd = "Kullanici .kkd Programi";
                        kkdTabanli = true;
                        aktifProgram = der.program;
                        std::cout << "[OK] Derlendi (" << aktifProgram.size() << " sozcuk).\n";
                    }
                }
                break;
            }
            case 0:
                devam = false;
                break;
            default:
                break;
        }
    }
}

void MenuYazdir() {
    std::cout << "\n=============================================\n"
              << "  KAMPUS DAYANISMA AGI (MYM203 + MYM205)\n"
              << "=============================================\n"
              << "1. Yeni Talep Ekle (Paketle_ASM + Boru Hatti)\n"
              << "2. En Oncelikli Talebi Eslestir (Max-Heap + Uyum Agi)\n"
              << "3. Son Islemi Geri Al (Stack Undo)\n"
              << "4. Ogrenci / L1 On Bellek Ara\n"
              << "5. Kampus Engelsiz Rota Bul (Dijkstra / BFS)\n"
              << "6. BST vs AVL (1..100) ve Istatistikler\n"
              << "7. ASM / Karnaugh / 3-Talep Saat Darbesi\n"
              << "8. Kalicilik (.bin) Kaydet / Yukle\n"
              << "9. KDA-32 Islemci, Derleyici ve Veri Akimi\n"
              << "10. Hazir Demo Verisi Yukle & 5 Adimli Canli Sunum\n"
              << "11. 16 Maddelik Oz-Dogrulama (T-01..T-16) & Benchmark\n"
              << "12. Yapay Zeka: Oneri, Geri Bildirim, Model, KDA-S\n"
              << "0. Cikis\n"
              << "---------------------------------------------\n";
}

// Tek bir komut kelimesi uretip kontrol biriminden gecirir.
bool Komut(KontrolBirimi& kontrol, UygulamaOpcode op, std::int32_t ogr, std::int32_t talep, std::int32_t durum) {
    return kontrol.KomutCalistir(asm_cekirdek::KomutPaketle_ASM(static_cast<std::uint8_t>(op), static_cast<std::uint16_t>(ogr & 0x0FFF),
                                 static_cast<std::uint16_t>(talep), static_cast<std::uint8_t>(durum)), 0u, 0u, true, std::cout);
}

std::string SatirOku(const char* istem) {              // Turkce harfler icin konsoldan UTF-16 okunur
    std::cout << istem << std::flush;
    const HANDLE h = GetStdHandle(STD_INPUT_HANDLE);
    DWORD kip = 0, n = 0;
    std::string s;
    if (GetConsoleMode(h, &kip) == 0) { std::getline(std::cin, s); return s; }
    wchar_t b[512];
    if (ReadConsoleW(h, b, 511, &n, nullptr) == 0) return s;
    while (n > 0u && (b[n - 1u] == L'\n' || b[n - 1u] == L'\r')) --n;
    s.resize(n * 3u);
    s.resize(static_cast<std::size_t>(WideCharToMultiByte(CP_UTF8, 0, b, static_cast<int>(n), s.data(), static_cast<int>(s.size()), nullptr, nullptr)));
    return s;
}
void TeklifYazdir(const OneriSonucu& r) {
    if (r.kartSayisi == 0) { std::cout << "[BILGI] " << r.mesaj << '\n'; return; }
    std::cout << "[YZ] " << r.uygunAday << " aday puanlandi. Teklif #" << r.kartlar[0].ogrNo << " numarali destekciye gonderildi (puan " << r.kartlar[0].puan << "/255, " << r.kartlar[0].mesafe << " m).\n";
}
void CumleyleTalep(KontrolBirimi& kontrol) {
    static const char* const KAT[7] = {"ders kitabi", "lab malzemesi", "ders notu", "akran mentorluk", "askida yemek/kirtasiye", "engelsiz refakat", "yardim istegi degil"};
    std::int32_t ogr = 0;
    if (!TamsayiOku("Ogrenci numarasi: ", ogr, 1, 99999999)) return;
    yz::DestekciKaydi k;
    std::uint32_t paket = 0u;
    if (!kontrol.Motor().destekciGetir(static_cast<std::uint32_t>(ogr), k, paket)) { std::cout << "[HATA] Once ogrenci profili kaydedilmeli.\n"; return; }
    yz::Anlam a;
    if (!kontrol.MetinAnla(SatirOku("Ne lazim? "), a)) { std::cout << (kontrol.Motor().yzAcik() ? "[BILGI] Cumle cok kisa.\n" : "[BILGI] Yapay zeka kapali: cumle anlasilamaz.\n"); return; }
    const PaketVerisi profil = asm_cekirdek::Coz_ASM(paket);
    const int bina = a.bina < 9 ? a.bina : profil.bina;
    std::cout << "[YZ] Kategori: " << KAT[a.kategori] << " (%" << a.guven[0] << "), aciliyet: " << yz::AciliyetPuani(a.aciliyet) << "/15 (%" << a.guven[1] << "), bina: B" << bina << (a.bina < 9 ? "" : " (profilden)") << ", KDA-S " << a.olcum.cevrim << " cevrim\n";
    if (a.kategori >= yz::KATEGORI_SAYISI) { std::cout << "[BILGI] Yardim istegi anlasilmadi; daha acik yazin.\n"; return; }
    std::int32_t onay = 0;
    if (!TamsayiOku("Dogru mu? (1 = evet, talebi ac  0 = vazgec): ", onay, 0, 1) || onay == 0) return;
    PaketVerisi p{};
    p.kategori = static_cast<std::uint8_t>(a.kategori); p.aciliyet = static_cast<std::uint8_t>(yz::AciliyetPuani(a.aciliyet));
    p.bina = static_cast<std::uint8_t>(bina); p.donem = profil.donem;
    const std::uint32_t no = kontrol.Motor().talepAc(static_cast<std::uint32_t>(ogr), p);
    if (no == 0u) { std::cout << "[HATA] " << kontrol.Motor().hata() << '\n'; return; }
    std::cout << "[OK] Talep #" << no << " acildi.\n";
    OneriSonucu r;
    kontrol.Motor().teklifGonder(r, no);
    TeklifYazdir(r);
}
void TeklifCevapla(KontrolBirimi& kontrol) {
    std::int32_t talep = 0, kabul = 0;
    if (!TamsayiOku("Talep no: ", talep, 1, 4095) || !TamsayiOku("Destekcinin cevabi (1 = kabul, 0 = ret): ", kabul, 0, 1)) return;
    OneriSonucu r;
    if (!kontrol.Motor().teklifCevap(static_cast<std::uint32_t>(talep), kabul == 1, r)) std::cout << "[HATA] " << kontrol.Motor().hata() << '\n';
    else if (kabul == 1) std::cout << "[OK] Eslesti.\n";
    else TeklifYazdir(r);
}

void MenuYapayZeka(KontrolBirimi& kontrol) {
    for (;;) {
        std::cout << "\n--- Uyum Agi (KDA-S) ---\n1. Oneri al  2. Destekci sec  3. Reddet  4. Tamamlandi  5. Yarida kaldi\n"
                     "6. Model bilgisi  7. Yeniden egit  8. Onceki modele don  9. KDA-32 / KDA-S kiyasi\n"
                     "10. Cumleyle talep ac  11. Teklife cevap ver  12. Yapay zekayi ac/kapat  0. Geri\n";
        std::int32_t s = 0, talep = 0, ogr = 0;
        if (!TamsayiOku("Seciminiz: ", s, 0, 12)) {
            if (std::cin.eof()) return;
            continue;
        }
        if (s == 0) return;
        if (s <= 5 && !TamsayiOku(s == 1 ? "Talep no (0 = en oncelikli): " : "Talep no: ", talep, s == 1 ? 0 : 1, 4095)) continue;
        if ((s == 2 || s == 3) && !TamsayiOku("Destekci numarasi: ", ogr, 1, 99999999)) continue;
        switch (s) {
            case 1: Komut(kontrol, UygulamaOpcode::ONER, 0, talep, 0); break;
            case 2: Komut(kontrol, UygulamaOpcode::ESLESTIR, ogr, talep, 0); break;
            case 3: Komut(kontrol, UygulamaOpcode::GERIBILDIRIM, ogr, talep, 0); break;
            case 4: Komut(kontrol, UygulamaOpcode::GERIBILDIRIM, 0, talep, 2); break;
            case 5: Komut(kontrol, UygulamaOpcode::GERIBILDIRIM, 0, talep, 1); break;
            case 6: kontrol.ModelYazdir(std::cout); break;
            case 7: Komut(kontrol, UygulamaOpcode::EGIT, 0, 0, 0); break;
            case 8: Komut(kontrol, UygulamaOpcode::MODEL_GERI, 0, 0, 0); break;
            case 9: MimariKiyasYazdir(std::cout); break;
            case 10: CumleyleTalep(kontrol); break;
            case 11: TeklifCevapla(kontrol); break;
            case 12: kontrol.Motor().yzAyarla(!kontrol.Motor().yzAcik()); std::cout << (kontrol.Motor().yzAcik() ? "[BILGI] Yapay zeka acik.\n" : "[BILGI] Yapay zeka kapali: cumle anlasilmaz, destekci secilemez.\n"); break;
            default: break;
        }
    }
}

} // namespace

void KonsoluHazirla() {
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
}

void AnaMenuDongusu(KontrolBirimi& kontrol, log::SistemGunlugu& gunluk) {
    gunluk.bilgi("Ana menu dongusu basladi.");
    bool devam = true;
    while (devam) {
        MenuYazdir();
        std::int32_t secim = -1;
        if (!TamsayiOku("Seciminiz: ", secim, 0, 12)) {
            if (std::cin.eof()) {
                break;
            }
            continue;
        }
        switch (secim) {
            case 1: MenuTalepEkle(kontrol); break;
            case 2: MenuEslestir(kontrol); break;
            case 3: MenuGeriAl(kontrol); break;
            case 4: {
                std::int32_t ogrId = 1001;
                if (!TamsayiOku("Aranacak Ogrenci ID: ", ogrId, 1, 999999)) break;
                const std::uint32_t komut32 = asm_cekirdek::KomutPaketle_ASM(
                    static_cast<std::uint8_t>(UygulamaOpcode::ARA),
                    static_cast<std::uint16_t>(ogrId & 0x0FFFu), 0u, 0u);
                std::uint32_t paket = 0u;
                if (kontrol.KomutCalistir(komut32, 0u, 0u, true, std::cout, &paket)) {
                    std::cout << "[OK] Bulunan paket: 0x" << std::hex << std::uppercase
                              << paket << std::dec << '\n';
                } else {
                    std::cout << "[BILGI] Ogrenci profili bulunamadi.\n";
                }
                break;
            }
            case 5: MenuRota(kontrol); break;
            case 6:
                kontrol.AgacKarsilastir(std::cout);
                kontrol.IstatistikYazdir(std::cout);
                break;
            case 7: MenuAsmLaboratuvar(kontrol); break;
            case 8: MenuKalicilik(kontrol); break;
            case 9: MenuKda32AltMenusu(gunluk); break;
            case 10: MenuDemoVeSunum(kontrol, gunluk); break;
            case 11: MenuOzDogrulamaVeBenchmark(gunluk); break;
            case 12: MenuYapayZeka(kontrol); break;
            case 0:
                devam = false;
                break;
            default:
                break;
        }
    }
    gunluk.bilgi("Kullanici uygulamadan cikti.");
}

} // namespace kampus::uygulama
