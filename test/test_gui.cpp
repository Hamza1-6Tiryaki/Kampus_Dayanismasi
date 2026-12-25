// Arayuz tiklama akisi: dugmeler gercekten motoru degistiriyor mu? (Cizim yapilmaz.)
#include <cmath>
#include <cstdio>
#include <string>
#include "../src/asm_cekirdek/paket_asm.h"
#include "../src/gui/gui_durum.h"
#include "../src/gui/ekran_oneri.h"
#include "../src/gui/ekran_kdas.h"
#include "../src/gui/ekran_model.h"
#include "../src/yapay_zeka/uyum_agi.h"
using namespace gui; using namespace kampus;
// Ekran .cpp dosyalarindaki yerel kimliklerle ayni degerler
enum { HIT_KDAS_BASA_DON = HIT_KDAS_BASE + 1, HIT_KDAS_ILERLE, HIT_KDAS_SONA_GIT, HIT_MODEL_YENIDEN_EGIT = HIT_MODEL_BASE + 1,
       HIT_FORM_KAT_BASE = HIT_OGR_FORM_BASE + 10, HIT_FORM_BINA_BASE = HIT_OGR_FORM_BASE + 20, HIT_FORM_SAAT_BASE = HIT_OGR_FORM_BASE + 60,
       HIT_FORM_KAYDET = HIT_OGR_FORM_BASE + 100, HIT_FORM_YAYINLA, HIT_ONERI_TAMAMLANDI = HIT_ONERI_BASE + 4, HIT_ONERI_YARIDA,
       HIT_ONERI_SEC_BASE = HIT_ONERI_BASE + 30, HIT_ONERI_RED_BASE = HIT_ONERI_BASE + 40 };
static int gecen = 0, kalan = 0;
static void K(bool k, const char* ad) { if (k) ++gecen; else { ++kalan; std::printf("[FAIL] %s\n", ad); } }
static void Yaz(GuiDurum& d, const char* s) { for (; *s; ++s) KlavyeKarakterIsle(d, static_cast<wchar_t>(*s)); }
int main() {
    static GuiDurum d; DemoBaslat(d);
    auto& m = d.sistem.Motor(); uygulama::TalepBilgisi b; uygulama::TalepBilgisi l[64];
    K(d.canliTalepler.size() == 6u && m.acikTalepler(l, 64) == 6 && m.destekciSayisi() >= 12, "demo 6 talep, 12+ destekci");
    // Oneri -> ret -> sec -> yarida -> geri al -> tamamlandi
    EkranOgrenciAkisTikla(d, HIT_OGR_AKIS_BASE + 10, false);
    K(d.sonOneriVar && d.sonOneri.kartSayisi == 3 && d.seciliTalepNo == l[0].no, "Destekci Bul en acil talebi acar");
    for (int i = 0; i < 3; ++i) { const auto& k = d.sonOneri.kartlar[i]; std::int32_t z = 0; std::uint8_t p = 0; yz::AgPuanla_ASM(m.model(), k.oz, 1, &z, &p); const double kayan = 255.0 / (1.0 + std::exp(-yz::AgIleri(m.model(), k.oz))); std::printf("  kart %d: #%u puan %d, z %d, kayan nokta %.1f\n", i + 1, k.ogrNo, k.puan, z, kayan); K(p == k.puan && std::fabs(kayan - k.puan) < 4.0, "kart puani kayan nokta modeliyle uyumlu"); }
    const std::uint32_t t = d.seciliTalepNo, ilk = d.sonOneri.kartlar[0].ogrNo;
    EkranOneriTikla(d, HIT_ONERI_RED_BASE, false);
    bool var = false; for (int i = 0; i < d.sonOneri.kartSayisi; ++i) var = var || d.sonOneri.kartlar[i].ogrNo == ilk;
    K(d.sonOneri.kartSayisi > 0 && !var && m.modelBilgisi().etiketliSonuc == 2, "reddedilen aday listeden cikar, ret kaydedilir");
    const std::uint32_t sec = d.sonOneri.kartlar[0].ogrNo;
    EkranOneriTikla(d, HIT_ONERI_SEC_BASE, false);
    K(m.talepGetir(t, b) && b.durum == yz::TalepDurumu::ESLESTI && b.destekciNo == sec, "Sec destekciyi atar");
    EkranOneriTikla(d, HIT_ONERI_YARIDA, false);
    K(m.talepGetir(t, b) && (b.durum == yz::TalepDurumu::ACIK || b.durum == yz::TalepDurumu::ONERILDI) && b.destekciNo == 0u, "Yarida kaldi talebi yeniden acar");
    EkranOgrenciAkisTikla(d, HIT_OGR_AKIS_BASE + 12, false);
    K(m.talepGetir(t, b) && b.durum == yz::TalepDurumu::ESLESTI, "Geri al eslesmeyi geri getirir");
    OneriEkraniAc(d, t); EkranOneriTikla(d, HIT_ONERI_TAMAMLANDI, false);
    K(m.talepGetir(t, b) && b.durum == yz::TalepDurumu::TAMAM && d.canliTalepler.size() == 5u && m.tamamlananSayisi() == 2, "Tamamlandi gecmise tasir");
    // Form: yeni ogrenci (12 bitten buyuk numara), profil + talep
    d.aktifEkran = 1; EkranOgrenciFormTikla(d, HIT_INPUT_FORM_OGR, false);
    for (int i = 0; i < 12; ++i) KlavyeKarakterIsle(d, L'\b');
    Yaz(d, "2026101");
    EkranOgrenciFormTikla(d, HIT_FORM_KAT_BASE + 2, false); EkranOgrenciFormTikla(d, HIT_FORM_BINA_BASE + 3, false);
    const std::uint32_t s0 = d.formSaat[0]; EkranOgrenciFormTikla(d, HIT_FORM_SAAT_BASE, false);
    K(d.formSaat[0] != s0, "saat dilimi degisir");
    EkranOgrenciFormTikla(d, HIT_FORM_KAYDET, false);
    yz::DestekciKaydi k; std::uint32_t pk = 0u;
    K(m.destekciGetir(2026101u, k, pk) && k.saat[0] == d.formSaat[0] && k.yetkinlik == d.formYetkinlik, "profil formdaki saat ve yetkinlikle kaydedilir");
    const std::size_t once = d.canliTalepler.size();
    EkranOgrenciFormTikla(d, HIT_FORM_YAYINLA, false);
    K(d.canliTalepler.size() == once + 1u, "talep yayinlanir");
    var = false; for (const auto& c : d.canliTalepler) var = var || (c.ogrNo == 2026101u && c.kat == 2u && c.bina == 3u);
    K(var, "talep tam ogrenci numarasi, kategori ve binayla acilir");
    // Kayitli profilin sayaclari formdan kaydedince korunur
    m.destekciGetir(sec, k, pk); const std::uint32_t oneri = k.oneri, tamam = k.tamam;
    EkranOgrenciFormTikla(d, HIT_INPUT_FORM_OGR, false); for (int i = 0; i < 12; ++i) KlavyeKarakterIsle(d, L'\b');
    Yaz(d, std::to_string(sec).c_str()); EkranOgrenciFormTikla(d, HIT_FORM_KAYDET, false);
    K(m.destekciGetir(sec, k, pk) && k.oneri == oneri && k.tamam == tamam && oneri > 0u, "profil guncellemesi sayaclari sifirlamaz");
    // KDA-S ekrani
    EkranKdasTikla(d, HIT_KDAS_BASA_DON, false); for (int i = 0; i < 400; ++i) EkranKdasTikla(d, HIT_KDAS_ILERLE, false);
    EkranKdasTikla(d, HIT_KDAS_SONA_GIT, false);
    // Rastgele tiklama: cokme veya tutarsiz durum olmamali
    yz::Rng r(77u); int hatali = 0;
    for (int i = 0; i < 40000; ++i) {
        int h = r.tam(3) ? HIT_OGR_AKIS_BASE + r.tam(6) * 1000 + r.tam(130) : 100 + r.tam(7000);
        if (h == HIT_MODEL_YENIDEN_EGIT) continue;           // egitim ayri testte
        const bool sag = r.tam(8) == 0;
        switch (r.tam(9)) {
            case 0: case 1: EkranOgrenciAkisTikla(d, h, sag); break;
            case 2: EkranOgrenciFormTikla(d, h, sag); break;
            case 3: EkranOgrenciToplulukTikla(d, h, sag); break;
            case 4: case 5: EkranOneriTikla(d, h, sag); break;
            case 6: EkranKdasTikla(d, h, sag); EkranModelTikla(d, h, sag); break;
            case 7: EkranGrafVeriTikla(d, h, sag); EkranPaketBooleTikla(d, h, sag); break;
            default: KlavyeKarakterIsle(d, static_cast<wchar_t>(r.tam(128)));
        }
        if (i % 500 == 0) { kalicilik::Anlik2 a; m.anlikAl(a); std::vector<std::uint8_t> v; hatali += !kalicilik::serilestir2(a, v).basarili(); hatali += static_cast<int>(d.canliTalepler.size()) != m.acikTalepler(l, 64) && m.acikTalepler(l, 64) < 64; }
    }
    K(hatali == 0, "40000 rastgele tiklamadan sonra durum tutarli");
    std::printf("test_gui -> Gecen: %d, Kalan: %d\n", gecen, kalan);
    return kalan == 0 ? 0 : 1;
}
