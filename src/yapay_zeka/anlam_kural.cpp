#include "anlam_agi.h"

#include <initializer_list>

// Elle yazilmis anahtar kelime kurallari. Ag ile birlikte kullanilir: kuralin gosterdigi sinifa sabit bir oy eklenir.
namespace kampus::yz {
namespace {
struct Satir { int sinif; std::initializer_list<const char*> kelimeler; };   // sadelesmis metinde aranir; ilk eslesen kazanir
const Satir KATEGORI[] = {
    {6, {"satilik", "satiyor", "kaybet", "kayip", "bulan ", "wifi", "eduroam", "ev arkadasi", "kiralik", "devrediyorum", "bozuk", "arizali", "tamir", "cekmiyo", "menude", "turnuva", "kaleci", "halisaha", "hali saha", "konser", "dusurdum", "dusmus"}},
    {5, {"refakat", "eslik", "tekerlekli", "gorme engel", "engelli", "degnek", "degneg", "alcida", "alcili", "baston", "yurumekte"}},
    {4, {"askida", "yemek kart", "yemek param", "kirtasiye", "defter lazim", "kalem", "fotokopi", "bursum"}},
    {1, {"onluk", "onlug", "breadboard", "multimetre", "arduino", "gozluk", "gozlug", "pipet", "eldiven", "lehim", "osiloskop", "stetoskop", "mikroskop", "kumpas", "deney icin", "deneyi icin", "deneyinde", "lab malzeme", "bileklik", "kronometre", "ph kagi", "turnusol", "direnc", "jumper", "keski", "kargaburun", "havya", "beher"}},
    {4, {"kagid", "kagit", "karton", "yapistirici", "maddi", "param kalmadi", "param bitti"}},
    {2, {" not", "ozet", "cikmis", "slayt", "vize soru", "final soru"}},
    {0, {"kitab", "kitap"}},
    {3, {"anlat", "calistir", "mentor", "anlamadim", "beraber", "birlikte", "cozemiyorum", "ogretebil", "gosterecek", "gosterebil", "anlamam lazim", "oturtamadim", "yakalayamadim", "pratig", "soru coz", "sorusu coz"}},
};
const Satir ACILIYET[] = {
    {0, {"acelesi yok", "acele yok", "acelem yok", "acil degil", "haftaya", "gelecek hafta", "onumuzdeki hafta", "ne zaman olursa", "ne zaman uyarsa", "musait ol", "hafta sonra", "ay sonra", "vakit var"}},
    {3, {"hemen", " hmn", "cok acil", "acilen", " simdi ", "su an", "dakika", " dk", "dkya", "saat icinde", "yarim saat", "1 saat", "bir saat", "girmek uzere"}},
    {2, {"yarin", " bugun ", "acil", "aksama", "bu aksam"}},
};
const Satir BINA[] = {
    {1, {"kutuphane", " kutup ", " kutupte", "ktp", "okuma salonu"}},
    {6, {"ogrenci isleri", "ogr isleri"}},
    {4, {"yemekhane", "kafeterya"}},
    {2, {"fen edebiyat", " fef", "edebiyat fak"}},
    {5, {"saglik bil", "sbf", "hemsirelik bin", "saglik fak"}},
    {3, {"lab merkez", "lab bina", "laboratuvar bina", "laboratuvar merkez"}},
    {7, {"yurt", "yurd", "kyk"}},
    {8, {"spor", "kultur merkez"}},
    {0, {"muhendislik", " muh "}},
};
template <std::size_t N>
void Bul(const Satir (&t)[N], const std::string& s, int yok, int& tahmin, bool& bulundu) {
    tahmin = yok;
    bulundu = false;
    for (const Satir& r : t) for (const char* k : r.kelimeler) if (s.find(k) != std::string::npos) { tahmin = r.sinif; bulundu = true; return; }
}
} // namespace

AnlamKural AnlamKuralBul(const std::string& utf8) {
    const std::string s = ' ' + MetinSade(utf8) + ' ';
    AnlamKural r;
    Bul(KATEGORI, s, ANLAM_KATEGORI - 1, r.tahmin[0], r.bulundu[0]);
    Bul(ACILIYET, s, 1, r.tahmin[1], r.bulundu[1]);
    Bul(BINA, s, ANLAM_BINA - 1, r.tahmin[2], r.bulundu[2]);
    return r;
}
} // namespace kampus::yz
