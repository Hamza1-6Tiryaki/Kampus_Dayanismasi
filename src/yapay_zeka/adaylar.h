#ifndef KAMPUS_ADAYLAR_H
#define KAMPUS_ADAYLAR_H
// Boole kapisi, kesin sinirlar ve 16 oznitelik. Hem uygulama hem simulator bu kodu kullanir.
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
int SonYediGunKabul(const DestekciKaydi& d, std::uint32_t gun);

// mesafe < 0: yol yok. Uygunsa aday doldurulur.
Elenme AdayDegerlendir(const TalepGirdisi& t, const DestekciKaydi& d, const PaketVerisi& dPaket, int dBolge,
                       int mesafe, std::uint32_t gun, Aday& aday);
// Sinirda olmayan aday varsa sinirdakileri cikarir ve cikarilan sayiyi doner. Hepsi sinirdaysa listeye dokunmaz,
// hepsiSinirda = true yapar; bu durumda once en az gorevi olan onerilir.
int HaftalikSinirUygula(Aday* adaylar, int& sayi, bool& hepsiSinirda);

} // namespace kampus::yz
#endif
