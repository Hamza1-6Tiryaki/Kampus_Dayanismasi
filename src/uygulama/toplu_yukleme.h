#ifndef KAMPUS_TOPLU_YUKLEME_H
#define KAMPUS_TOPLU_YUKLEME_H
// CSV dosyasindan toplu ogrenci veya talep ekleme. Bicim: ornek_veri/OKUBENI.md
#include <string>
#include <vector>
#include "kontrol_birimi.h"

namespace kampus::uygulama {

enum class CsvTuru { GECERSIZ, OGRENCI, TALEP };

struct TopluSonuc {
    CsvTuru tur = CsvTuru::GECERSIZ;
    int eklenen = 0, guncellenen = 0;    // ogrenci
    int talep = 0;                       // acilan talep
    int hatali = 0;                      // atlanan satir
    std::vector<std::string> hatalar;    // en cok 20 satir: "Satir 12: ..."
    std::string mesaj;                   // dosya hic okunamadiysa neden
};

// Turu yalnizca basliktan belirler (aciliyet sutunu varsa talep dosyasidir).
CsvTuru CsvTuruBul(const std::string& icerik);
// Hatali satir atlanir, digerleri eklenir. Bina 0..binaSayisi-1 olmalidir. UTF-8, UTF-16 ve Windows-1254 kabul edilir.
TopluSonuc CsvYukle(KontrolBirimi& kontrol, const std::string& icerik, int binaSayisi);

} // namespace kampus::uygulama
#endif
