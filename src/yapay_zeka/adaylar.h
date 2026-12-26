#ifndef KAMPUS_ADAYLAR_H
#define KAMPUS_ADAYLAR_H
// Boole kapisi, kesin sinirlar ve 32 oznitelik. Hem uygulama hem simulator bu kodu kullanir.
#include <cstdint>
#include "yz_turler.h"
#include "../ortak/turler.h"

namespace kampus::yz {

enum class Elenme : std::uint8_t { UYGUN, YOL_YOK, GOREV_SINIRI, YETKINLIK, UYGUNLUK };

struct TalepGirdisi {
    PaketVerisi paket{};
    const std::uint32_t* saat = nullptr;   // 3 sozcuk
    int bekleme = 0;                       // gun
    int zorluk = 64;                       // 0..127
    int bolge = 0;
    const Gecmis* kampus = nullptr;        // butun kampusun gecmisi (yoksa bilinmiyor sayilir)
};

struct Aday {
    int indeks = -1;
    int mesafe = 0;
    int ortakSaat = 0;
    int aktifGorev = 0;
    bool A = false, B = false, C = false, D = false;
    bool haftalikSinirda = false;
    std::int8_t oz[OZNITELIK_SAYISI] = {};
};

std::int8_t Olcek127(int deger, int ust);                         // kirp ve 0..127'ye yuvarla
std::int8_t Oran127(std::uint32_t basari, std::uint32_t deneme);  // (basari+1)/(deneme+2)
int KategoriZorlugu(std::uint32_t oneri, std::uint32_t tamam);    // 1 - (tamam+1)/(oneri+2)
int MesafeBandi(std::int8_t ozMesafe);                            // 0 yakin (< ~350 m), 1 orta (< ~750 m), 2 uzak
void GecmiseYaz(Gecmis& g, std::int8_t ozMesafe, bool kabul);     // bir onerinin cevabi
// Kisinin gecmisine bagli butun oznitelikleri yazar: oranlar, deneyim, kisi ve kampus gecmisi. Digerlerine dokunmaz.
void KisiOznitelikleri(std::int8_t* oz, const DestekciKaydi& d, int kategori, const Gecmis& kisi, const Gecmis& kampus);
int SonYediGunKabul(const DestekciKaydi& d, std::uint32_t gun);

// mesafe < 0: yol yok. Uygunsa aday doldurulur. gonullu: kisi isi kendi istegiyle aliyor; yetkinlik ve Boole kapisi aranmaz.
Elenme AdayDegerlendir(const TalepGirdisi& t, const DestekciKaydi& d, const PaketVerisi& dPaket, int dBolge,
                       int mesafe, std::uint32_t gun, Aday& aday, const Gecmis* kisi = nullptr, bool gonullu = false);
// Sinirda olmayan aday varsa sinirdakileri cikarir ve cikarilan sayiyi doner. Hepsi sinirdaysa listeye dokunmaz,
// hepsiSinirda = true yapar; bu durumda once en az gorevi olan onerilir.
int HaftalikSinirUygula(Aday* adaylar, int& sayi, bool& hepsiSinirda);

} // namespace kampus::yz
#endif
