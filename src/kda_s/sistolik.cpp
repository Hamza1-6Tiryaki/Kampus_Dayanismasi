#include "sistolik.h"

#include <cstring>

namespace kampus::kda_s {

std::uint32_t IsPaketle(const IsAlanlari& a) {
    return ((static_cast<std::uint32_t>(a.ag) & 0x0Fu) << 28) | ((static_cast<std::uint32_t>(a.katman) & 0x0Fu) << 24) |
           ((static_cast<std::uint32_t>(a.yigin) & 0xFFu) << 16) | ((static_cast<std::uint32_t>(a.giris) & 0xFFu) << 8) |
           (static_cast<std::uint32_t>(a.cikis) & 0xFFu);
}

IsAlanlari IsCoz(std::uint32_t t) {
    IsAlanlari a;
    a.ag = static_cast<int>(t >> 28);
    a.katman = static_cast<int>((t >> 24) & 0x0Fu);
    a.yigin = static_cast<int>((t >> 16) & 0xFFu);
    a.giris = static_cast<int>((t >> 8) & 0xFFu);
    a.cikis = static_cast<int>(t & 0xFFu);
    return a;
}

Hata IsDenetle(std::uint32_t t) {
    const IsAlanlari a = IsCoz(t);
    if (a.ag > 1) return Hata::GECERSIZ_AG;                 // 0: Uyum Agi, 1: Anlam Agi
    if (a.katman > 1) return Hata::GECERSIZ_KATMAN;
    if (a.yigin < 1) return Hata::GECERSIZ_YIGIN;
    if (a.giris < 1 || a.giris > MAKS_GIRIS || a.cikis < 1 || a.cikis > MAKS_CIKIS) return Hata::GECERSIZ_BOYUT;
    return Hata::YOK;
}

const char* HataMetni(Hata h) {
    switch (h) {
        case Hata::YOK: return "yok";
        case Hata::GECERSIZ_AG: return "gecersiz ag";
        case Hata::GECERSIZ_KATMAN: return "gecersiz katman";
        case Hata::GECERSIZ_YIGIN: return "gecersiz yigin";
        case Hata::GECERSIZ_BOYUT: return "gecersiz boyut";
        case Hata::BOS_ISARETCI: return "bos isaretci";
        case Hata::MESGUL: return "dizi mesgul";
    }
    return "bilinmiyor";
}

const char* DurumMetni(Durum d) {
    switch (d) {
        case Durum::BOSTA: return "BOSTA";
        case Durum::AGIRLIK_YUKLE: return "AGIRLIK YUKLE";
        case Durum::AKIT: return "AKIT";
        case Durum::BOSALT: return "BOSALT";
        case Durum::BITTI: return "BITTI";
    }
    return "?";
}

void SistolikDizi::sifirla() {
    for (auto& satir : pe_) for (PeDurumu& p : satir) p = PeDurumu{};
    durum_ = Durum::BOSTA;
    olcum_ = Olcum{};
    is_ = IsAlanlari{};
    girdi_ = agirlik_ = nullptr;
    cikti_ = nullptr;
    karo_ = sayac_ = 0;
}

void SistolikDizi::karoHazirla() {
    // Onceki karonun agirliklari dahil butun yazmaclar temizlenir.
    for (auto& satir : pe_) for (PeDurumu& p : satir) p = PeDurumu{};
    sayac_ = 0;
    durum_ = Durum::AGIRLIK_YUKLE;
    ++olcum_.karo;
}

Hata SistolikDizi::baslat(std::uint32_t t, const std::int8_t* girdi, const std::int8_t* agirlik,
                          const std::int32_t* bias, std::int32_t* cikti) {
    if (durum_ != Durum::BOSTA && durum_ != Durum::BITTI) return Hata::MESGUL;
    const Hata h = IsDenetle(t);
    if (h != Hata::YOK) return h;
    if (girdi == nullptr || agirlik == nullptr || cikti == nullptr) return Hata::BOS_ISARETCI;
    sifirla();
    is_ = IsCoz(t);
    girdi_ = girdi;
    agirlik_ = agirlik;
    cikti_ = cikti;
    olcum_.yararliCarpTopla = static_cast<std::uint64_t>(is_.yigin) * static_cast<std::uint64_t>(is_.giris) *
                              static_cast<std::uint64_t>(is_.cikis);
    for (int b = 0; b < is_.yigin; ++b)
        for (int c = 0; c < is_.cikis; ++c) cikti[b * is_.cikis + c] = (bias != nullptr) ? bias[c] : 0;
    karoHazirla();
    return Hata::YOK;
}

void SistolikDizi::akisCevrimi() {
    // Butun PE'ler ESKI komsu degerlerini okur; yeni degerler birlikte yazilir.
    PeDurumu yeni[BOYUT][BOYUT];
    const int t = sayac_;
    for (int i = 0; i < BOYUT; ++i) {
        for (int j = 0; j < BOYUT; ++j) {
            std::int8_t g = 0;
            if (j > 0) {
                g = pe_[i][j - 1].girdi;
            } else {
                const int b = t - i;                 // i. satir i cevrim gecikmeli beslenir
                const int k = karo_ * BOYUT + i;
                if (b >= 0 && b < is_.yigin && k < is_.giris) g = girdi_[b * is_.giris + k];
            }
            const std::int32_t ust = (i > 0) ? pe_[i - 1][j].toplam : 0;
            const int etkinSatir = t - i - j;
            yeni[i][j].agirlik = pe_[i][j].agirlik;
            yeni[i][j].girdi = g;
            yeni[i][j].toplam = ust + static_cast<std::int32_t>(pe_[i][j].agirlik) * static_cast<std::int32_t>(g);
            yeni[i][j].etkin = etkinSatir >= 0 && etkinSatir < is_.yigin && j < is_.cikis && karo_ * BOYUT + i < is_.giris;
        }
    }
    std::memcpy(pe_, yeni, sizeof(pe_));
    for (int j = 0; j < is_.cikis; ++j) {
        const int b = t - (BOYUT - 1) - j;
        if (b >= 0 && b < is_.yigin) cikti_[b * is_.cikis + j] += pe_[BOYUT - 1][j].toplam;
    }
}

bool SistolikDizi::cevrimIlerle() {
    if (durum_ == Durum::BOSTA || durum_ == Durum::BITTI) return false;
    ++olcum_.cevrim;
    if (durum_ == Durum::AGIRLIK_YUKLE) {
        const int k = karo_ * BOYUT + sayac_;
        for (int j = 0; j < BOYUT; ++j)
            pe_[sayac_][j].agirlik = (k < is_.giris && j < is_.cikis) ? agirlik_[k * is_.cikis + j] : std::int8_t{0};
        ++olcum_.yuklemeCevrimi;
        if (++sayac_ == BOYUT) {
            sayac_ = 0;
            durum_ = Durum::AKIT;
        }
        return true;
    }
    akisCevrimi();
    ++sayac_;
    if (sayac_ < is_.yigin) return true;                                 // AKIT surer
    durum_ = Durum::BOSALT;
    if (sayac_ < is_.yigin + BOYUT + is_.cikis - 2) return true;
    if ((karo_ + 1) * BOYUT < is_.giris) {
        ++karo_;
        karoHazirla();
        return true;
    }
    durum_ = Durum::BITTI;
    return false;
}

Hata SistolikDizi::calistir(std::uint32_t t, const std::int8_t* girdi, const std::int8_t* agirlik,
                            const std::int32_t* bias, std::int32_t* cikti) {
    const Hata h = baslat(t, girdi, agirlik, bias, cikti);
    if (h != Hata::YOK) return h;
    while (cevrimIlerle()) {}
    return Hata::YOK;
}

std::uint32_t BeklenenCevrim(int yigin, int giris, int cikis) {
    const int karo = (giris + BOYUT - 1) / BOYUT;
    return static_cast<std::uint32_t>(karo * (BOYUT + yigin + BOYUT + cikis - 2));
}

void MatrisCarp_CPP(int yigin, int giris, int cikis, const std::int8_t* girdi, const std::int8_t* agirlik,
                    const std::int32_t* bias, std::int32_t* cikti) {
    for (int b = 0; b < yigin; ++b)
        for (int c = 0; c < cikis; ++c) {
            std::int32_t t = (bias != nullptr) ? bias[c] : 0;
            for (int k = 0; k < giris; ++k)
                t += static_cast<std::int32_t>(girdi[b * giris + k]) * static_cast<std::int32_t>(agirlik[k * cikis + c]);
            cikti[b * cikis + c] = t;
        }
}

} // namespace kampus::kda_s
