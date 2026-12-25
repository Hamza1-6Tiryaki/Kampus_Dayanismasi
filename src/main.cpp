#if defined(_DEBUG)
#define _CRTDBG_MAP_ALLOC
#include <crtdbg.h>
#endif

#include <iostream>
#include <string>

#include "kalicilik/kalicilik_bin.h"
#include "log/sistem_gunlugu.h"
#include "uygulama/kontrol_birimi.h"
#include "uygulama/menuler.h"

int main(int argc, char* argv[]) {
#if defined(_DEBUG)
    _CrtSetDbgFlag(_CRTDBG_ALLOC_MEM_DF | _CRTDBG_LEAK_CHECK_DF);
#endif

    kampus::uygulama::KonsoluHazirla();

    kampus::log::SistemGunlugu gunluk(kampus::log::VARSAYILAN_LOG_YOLU);
    gunluk.bilgi("Kampus Dayanisma Agi baslatildi (Win32 x86).");

    bool tmpTemizlendi = false;
    const kampus::kalicilik::KalicilikSonuc tmpSonuc =
        kampus::kalicilik::sahipsizTmpTemizle(kampus::kalicilik::VARSAYILAN_BELLEK_YOLU,
                                               &tmpTemizlendi);
    if (tmpTemizlendi) {
        gunluk.uyari("Acilista sahipsiz .tmp dosyasi tespit edilip temizlendi.");
    } else if (!tmpSonuc.basarili()) {
        gunluk.uyari("Sahipsiz .tmp kontrolu uyarisi: " + tmpSonuc.mesaj);
    }

    kampus::uygulama::KontrolBirimi kontrol(gunluk);

    // Duman testi (smoke) modu: etkilesimsiz hizli dogrulama
    if (argc > 1 && std::string(argv[1]) == "--ozet") {
        kontrol.AgacKarsilastir(std::cout);
        kontrol.IstatistikYazdir(std::cout);
        gunluk.bilgi("Ozet modu tamamlandi.");
        return 0;
    }

    kampus::uygulama::AnaMenuDongusu(kontrol, gunluk);
    return 0;
}
