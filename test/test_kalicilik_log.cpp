#include <cstdint>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <string>
#include <vector>

#include "../src/kalicilik/kalicilik_bin.h"
#include "../src/log/sistem_gunlugu.h"

namespace fs = std::filesystem;

namespace {

int g_gecen = 0;
int g_kalan = 0;

void kontrol(bool kosul, const char* aciklama, int satir) {
    if (kosul) {
        ++g_gecen;
    } else {
        ++g_kalan;
        std::cerr << "[HATA] satir " << satir << ": " << aciklama << '\n';
    }
}

#define KONTROL(kosul, aciklama) kontrol((kosul), (aciklama), __LINE__)

void geciciDizinSil(const fs::path& yol) {
    std::error_code ec;
    fs::remove_all(yol, ec);
}

void testKalicilik() {
    using namespace kampus::kalicilik;

    const fs::path temel = fs::temp_directory_path() / "kampus_test_kalicilik_bin";
    geciciDizinSil(temel);

    const std::string binYol = (temel / "kampus_dayanisma_bellek.bin").string();
    const std::string yedekYol = (temel / "yedek").string();

    // 1. Roundtrip ve Little-Endian format kontrolu
    BellekAnlikGoruntu kaynak;
    kaynak.profiller.push_back({1001u, 0x3C2D0605u});
    kaynak.profiller.push_back({2002u, 0x00000041u});
    kaynak.talepler.push_back({0x10010020u, 0x0000000Fu, 7u});

    std::vector<std::uint8_t> ham;
    const KalicilikSonuc serSonuc = anlikGoruntuSerilestir(kaynak, ham);
    KONTROL(serSonuc.basarili(), "Serilestirme basarili olmali");
    // 16 (baslik) + 2*8 (profil) + 1*12 (talep) + 4 (checksum) = 48 bayt
    KONTROL(ham.size() == 48u, "Serilestirilmis boyut tam 48 bayt olmali");
    // Little-endian 'KDA1' (0x4B444131) -> 31 41 44 4B
    KONTROL(ham[0] == 0x31u && ham[1] == 0x41u && ham[2] == 0x44u && ham[3] == 0x4Bu,
            "Sihirli imza Little-Endian KDA1 olmali");
    // Surum 1 -> 01 00 00 00
    KONTROL(ham[4] == 1u && ham[5] == 0u && ham[6] == 0u && ham[7] == 0u,
            "Format surumu Little-Endian 1 olmali");

    BellekAnlikGoruntu hedef;
    const KalicilikSonuc cozSonuc = anlikGoruntuCoz(ham, hedef);
    KONTROL(cozSonuc.basarili(), "Gecerli tampon cozulmeli");
    KONTROL(hedef.profiller.size() == 2u, "2 profil geri okunmali");
    KONTROL(hedef.profiller[0].ogrNo == 1001u && hedef.profiller[0].paket32 == 0x3C2D0605u,
            "Ilk profil alanlari birebir eslesmeli");
    KONTROL(hedef.profiller[1].ogrNo == 2002u && hedef.profiller[1].paket32 == 0x00000041u,
            "Ikinci profil alanlari birebir eslesmeli");
    KONTROL(hedef.talepler.size() == 1u, "1 talep geri okunmali");
    KONTROL(hedef.talepler[0].komut32 == 0x10010020u &&
                hedef.talepler[0].paket32 == 0x0000000Fu &&
                hedef.talepler[0].beklemeGunu == 7u,
            "Talep alanlari birebir eslesmeli");

    // 2. Bozuk sihirli imza
    std::vector<std::uint8_t> bozukImza = ham;
    bozukImza[0] ^= 0xFFu;
    KONTROL(anlikGoruntuCoz(bozukImza, hedef).durum == KalicilikDurum::ImzaHatasi,
            "Bozuk sihirli imza reddedilmeli");

    // 3. Bozuk surum
    std::vector<std::uint8_t> bozukSurum = ham;
    bozukSurum[4] = 2u;
    KONTROL(anlikGoruntuCoz(bozukSurum, hedef).durum == KalicilikDurum::SurumHatasi,
            "Desteklenmeyen surum reddedilmeli");

    // 4. Eksik (kesik) dosya
    std::vector<std::uint8_t> eksik = ham;
    eksik.pop_back();
    KONTROL(anlikGoruntuCoz(eksik, hedef).durum == KalicilikDurum::BoyutHatasi,
            "Eksik baytli dosya reddedilmeli");

    // 5. Fazladan bayt iceren dosya
    std::vector<std::uint8_t> fazla = ham;
    fazla.push_back(0x00u);
    KONTROL(anlikGoruntuCoz(fazla, hedef).durum == KalicilikDurum::BoyutHatasi,
            "Fazladan bayt iceren dosya reddedilmeli");

    // 6. Checksum hatasi
    std::vector<std::uint8_t> bozukChecksum = ham;
    bozukChecksum[20] ^= 0x01u;
    KONTROL(anlikGoruntuCoz(bozukChecksum, hedef).durum == KalicilikDurum::ChecksumHatasi,
            "Bozuk checksum reddedilmeli");

    // 7. Ust sinir (100000) asimi (OOM / overflow korumasi)
    std::vector<std::uint8_t> sinir(20u, 0u);
    sinir[0] = 0x31u; sinir[1] = 0x41u; sinir[2] = 0x44u; sinir[3] = 0x4Bu;
    sinir[4] = 1u;
    const std::uint32_t asiriP = MAKS_KAYIT_SAYISI + 1u;
    sinir[8] = static_cast<std::uint8_t>(asiriP & 0xFFu);
    sinir[9] = static_cast<std::uint8_t>((asiriP >> 8u) & 0xFFu);
    sinir[10] = static_cast<std::uint8_t>((asiriP >> 16u) & 0xFFu);
    sinir[11] = static_cast<std::uint8_t>((asiriP >> 24u) & 0xFFu);
    KONTROL(anlikGoruntuCoz(sinir, hedef).durum == KalicilikDurum::SinirAsildi,
            "Kayit sayisi ust siniri asildiginda reddedilmeli");

    // 8. 32-bit alan sinirlari ve hata aninda hedefi koruma garantisi
    AlanDogrulamaSinirlari alanSinir;
    alanSinir.maksBeklemeGunu = 5u;
    BellekAnlikGoruntu korunan = hedef;
    KONTROL(anlikGoruntuCoz(ham, korunan, alanSinir).durum == KalicilikDurum::AlanHatasi,
            "Alan sinirini asan kayit reddedilmeli");
    KONTROL(korunan.profiller.size() == 2u && korunan.talepler.size() == 1u,
            "Basarisiz yukleme hedef veriyi degistirmemeli");

    AlanDogrulamaSinirlari maskeSinir;
    maskeSinir.yasakPaketMaskesi = 0x00000080u;
    BellekAnlikGoruntu maskeHedef;
    KONTROL(anlikGoruntuCoz(ham, maskeHedef, maskeSinir).basarili(),
            "Yasak bit kapaliysa yukleme gecmeli");

    // 9. Atomik yazma (.tmp -> flush -> yedekle -> degistir) ve son 5 donen yedek
    for (int i = 0; i < 7; ++i) {
        kaynak.talepler[0].beklemeGunu = static_cast<std::uint32_t>(i);
        KONTROL(kalicilikKaydet(kaynak, binYol, yedekYol, VARSAYILAN_YEDEK_SAYISI).basarili(),
                "Atomik kayit basarili olmali");
    }

    KONTROL(!fs::exists(binYol + ".tmp"), "Basarili kayit sonrasi .tmp kalmamali");

    std::size_t yedekSayisi = 0u;
    for (const fs::directory_entry& giris : fs::directory_iterator(yedekYol)) {
        if (giris.is_regular_file()) {
            ++yedekSayisi;
        }
    }
    KONTROL(yedekSayisi == VARSAYILAN_YEDEK_SAYISI,
            "Donen yedek dizininde tam 5 yedek korunmali");

    BellekAnlikGoruntu yuklenen;
    KONTROL(kalicilikYukle(yuklenen, binYol).basarili(), "Diskten yukleme basarili olmali");
    KONTROL(yuklenen.talepler.size() == 1u && yuklenen.talepler[0].beklemeGunu == 6u,
            "Son kaydedilen deger diskten okunmali");

    // 10. Sahipsiz .tmp tespiti ve temizligi
    {
        std::ofstream sahipsiz(binYol + ".tmp", std::ios::binary);
        sahipsiz << "yarim_kalmis_veri";
    }
    bool temizlendi = false;
    KONTROL(sahipsizTmpTemizle(binYol, &temizlendi).basarili(),
            "Sahipsiz .tmp temizligi hata vermemeli");
    KONTROL(temizlendi, "Sahipsiz .tmp tespit edilip temizlendi olarak bildirilmeli");
    KONTROL(!fs::exists(binYol + ".tmp"), "Sahipsiz .tmp dosyasi silinmis olmali");

    // Ikinci cagri: dosya artik yok
    temizlendi = true;
    KONTROL(sahipsizTmpTemizle(binYol, &temizlendi).basarili() && !temizlendi,
            "Sahipsiz .tmp yoksa temizlendi=false olmali");

    geciciDizinSil(temel);
}

void testLog() {
    using namespace kampus::log;

    const fs::path temel = fs::temp_directory_path() / "kampus_test_sistem_gunlugu";
    geciciDizinSil(temel);

    const std::string logYol = (temel / "alt" / "sistem_gunlugu.log").string();

    // Varsayilan 1 MB esikle log rotasyonu (.1, .2, .3; .4 olmamali)
    {
        SistemGunlugu gunluk(logYol, VARSAYILAN_LOG_ESIK_BAYT, VARSAYILAN_LOG_YEDEK_SAYISI);
        KONTROL(gunluk.acikMi(), "Log dosyasi ve alt dizini acilmali");
        KONTROL(gunluk.maksBoyutBayt() == 1024u * 1024u, "Varsayilan esik 1 MB olmali");
        KONTROL(gunluk.maksYedekSayisi() == 3u, "Varsayilan yedek sayisi 3 olmali");

        const std::string yuk(1000u, 'X');
        // 4 rotasyondan fazla olacak sekilde ~4.3 MB yaz
        for (int i = 0; i < 4300; ++i) {
            const LogSeviyesi seviye = (i % 3 == 0)
                                           ? LogSeviyesi::Bilgi
                                           : ((i % 3 == 1) ? LogSeviyesi::Uyari : LogSeviyesi::Hata);
            if (!gunluk.yaz(seviye, yuk)) {
                KONTROL(false, "1 MB rotasyon sirasinda yazma basarisiz oldu");
                break;
            }
        }
    }

    KONTROL(fs::exists(logYol), "Aktif log dosyasi mevcut olmali");
    KONTROL(fs::exists(logYol + ".1"), "Log yedegi .1 mevcut olmali");
    KONTROL(fs::exists(logYol + ".2"), "Log yedegi .2 mevcut olmali");
    KONTROL(fs::exists(logYol + ".3"), "Log yedegi .3 mevcut olmali");
    KONTROL(!fs::exists(logYol + ".4"), "Log yedegi .4 olusturulmamali");

    std::ifstream is(logYol);
    const std::string icerik((std::istreambuf_iterator<char>(is)),
                             std::istreambuf_iterator<char>());
    KONTROL(icerik.find("[BILGI]") != std::string::npos, "[BILGI] etiketi yazilmali");
    KONTROL(icerik.find("[UYARI]") != std::string::npos, "[UYARI] etiketi yazilmali");
    KONTROL(icerik.find("[HATA]") != std::string::npos, "[HATA] etiketi yazilmali");

    geciciDizinSil(temel);
}

} // namespace

int main() {
    testKalicilik();
    testLog();

    std::cout << "test_kalicilik_log -> Gecen: " << g_gecen
              << ", Kalan: " << g_kalan << '\n';
    return (g_kalan == 0) ? 0 : 1;
}
