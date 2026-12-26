// Anlam Agi: sentetik cumle uretimi, egitim, int8 donusumu ve bagimsiz sinav.
// olcum_anlam egit <cikti.cpp>  |  olcum_anlam <sinav.tsv>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <string>
#include <thread>
#include <vector>
#include "../src/yapay_zeka/anlam_agi.h"
#include "../src/yapay_zeka/uyum_agi.h"
using namespace kampus; using namespace yz;
using L = std::vector<std::string>;
static const L DERS = {"matematik","calculus","fizik","kimya","biyoloji","veri yapıları","algoritma","programlama","c++","python","java","devre analizi","elektronik","lineer cebir","diferansiyel denklemler","istatistik","olasılık","termodinamik","statik","dinamik","mukavemet","akışkanlar","organik kimya","anatomi","fizyoloji","biyokimya","mikrobiyoloji","hukuk","iktisat","mikro iktisat","makro","muhasebe","işletme","pazarlama","psikoloji","sosyoloji","felsefe","tarih","inkılap tarihi","türk dili","edebiyat","ingilizce","almanca","mantık","sayısal analiz","ayrık matematik","işletim sistemleri","veritabanı","bilgisayar organizasyonu","mikroişlemciler","sinyaller","kontrol sistemleri","malzeme bilimi","çizim","mimari tasarım","genetik","eczacılık","hemşirelik esasları","beslenme","eğitim bilimleri","yapay zeka","ağlar","web tasarım","coğrafya","sanat tarihi"};
static const L CEK[7] = {
 {"{d} kitabı lazım","{d} ders kitabı arıyorum","{d} kitabını ödünç verebilecek var mı","elinde {d} kitabı olan var mı","{d} kitabı olan biri paylaşabilir mi","{d} dersinin kitabını alamadım","{d} için kaynak kitap gerekiyor","ders kitabım yok {d}","{d} kitabını bir süreliğine alabilir miyim","kitap lazım {d}","{d} kitabının son baskısı var mı","{d} soru bankası kitabı arıyorum","kütüphanede {d} kitabı kalmamış ödünç arıyorum","{d} kitabını bulamadım","{d} ders kitabına ihtiyacım var","eski {d} kitabını verecek olan","{d} kitabı çok pahalı ödünç almak istiyorum","{d} textbook lazım","{d} kitabı kimde var","{d} kitabını emanet alabilir miyim","ikinci cildi olan var mı {d} kitabının","{d} kitabını taratmam lazım iki günlüğüne verir misiniz"},
 {"{l} lazım","{l} arıyorum","{l} ödünç verebilecek var mı","elinde {l} olan var mı","{l} unuttum","{l} gerekiyor deney için","lab için {l} lazım","{l} olmadan laba almıyorlar","fazla {l} olan var mı","{l} ihtiyacım var","{l} bulamadım","{l} kimde var","laboratuvar dersi için {l} gerek","{l} getirebilecek biri var mı","{l} bozuldu yedeği olan","deneyde kullanmak için {l} arıyorum","{l} ve {l} lazım","proje için {l} ödünç alabilir miyim","bir günlüğüne {l} verebilecek olan"},
 {"{d} notu lazım","{d} ders notları arıyorum","{d} özeti olan var mı","{d} çıkmış soruları paylaşabilir misiniz","{d} notlarını atabilecek var mı","{d} dersine giremedim notları lazım","{d} vize soruları var mı","{d} final çıkmışları","{d} slaytları kimde var","{d} için konu özeti","{d} defterinin fotoğrafını atabilir misiniz","geçen haftanın {d} notları","{d} not lazım","{d} ders notu paylaşacak biri","{d} çalışma notu arıyorum","hocanın {d} slaytlarını bulamadım","{d} eski sınav soruları","derse gelemedim {d} notunu alabilir miyim","{d} notlarım eksik","{d} dersinin pdf notları var mı","{d} çıkmış soru","temiz tutulmuş {d} notu olan","{d} formül kağıdı olan var mı"},
 {"{d} anlatacak biri lazım","{d} çalıştıracak birini arıyorum","{d} konusunu anlamadım yardım eder misiniz","{d} için mentor arıyorum","birlikte {d} çalışacak biri","{d} ödevinde takıldım yardımcı olacak var mı","{d} sorularını çözemiyorum anlatır mısınız","{d} bilen biri bana gösterebilir mi","{d} dersinde zorlanıyorum destek lazım","{d} konusunda akran desteği","{d} projemde yol gösterecek üst dönem","{d} bilen yardım etsin","kodum çalışmıyor {d} bilen bakabilir mi","{d} çalışma arkadaşı arıyorum","{d} dersinden kalacağım anlatabilecek","{d} hakkında soru sorabileceğim biri","{d} için ders anlatacak gönüllü","{d} mantığını kavrayamadım","sınava beraber çalışalım {d}","üst sınıflardan {d} konusunda danışmak istiyorum","{d} soru çözümü yapacak biri","bana {d} öğretebilecek var mı"},
 {"askıda yemek var mı","yemek kartımda para kalmadı","öğle yemeği için destek lazım","askıda yemek almak istiyorum","yemek param yok","bugün yemek yiyemedim yardımcı olacak","yemek bursum yatmadı","kırtasiye desteği lazım","kalem ve defter alamadım","defter lazım","kalem silgi lazım","fotokopi param yok","askıdan yemek alabilir miyim","kartıma yemek yükleyebilecek","akşam yemeği için askı","kırtasiye malzemesine ihtiyacım var","a4 kağıdı lazım","askıda kırtasiye var mı","açım yemek kartım boş","param bitti yemek alamıyorum","yemek fişi olan var mı","bir öğün yemek desteği","fosforlu kalem ve dosya lazım","çıktı almak için param yok","askıda kahve ya da yemek"},
 {"tekerlekli sandalye ile gidiyorum eşlik edecek biri","refakat edecek biri lazım","görme engelliyim derse götürecek biri","ayağım alçıda yardım edecek","koltuk değneğiyle yürüyorum çantamı taşıyacak","sınıfa kadar bana eşlik eder misiniz","engelsiz yolu gösterecek biri","merdiven çıkamıyorum yardım lazım","asansör bozuk tekerlekli sandalyedeyim","yürümekte zorlanıyorum refakatçi arıyorum","refakatçi lazım","ameliyat oldum derse giderken eşlik","kampüste bana eşlik edecek gönüllü","ayağımı burktum sınıfa çıkmama yardım","görme engelli arkadaşıma refakat","binalar arası geçişte eşlik lazım","rampayı bulamıyorum yardımcı olur musunuz","tek başıma yürüyemiyorum","sandalyemi itecek biri","engelli öğrenciyim yol gösterecek","işitme engelliyim yanımda biri olsun","bacağım kırık derse yetişemiyorum eşlik","bileğim burkuldu yanımda yürüyecek biri","bastonla yürüyorum dersliğe kadar eşlik","yokuşu çıkarken destek olacak biri","görme engelim var durağa kadar refakat","ayağım incindi asansöre kadar eşlik eder misiniz","dersliğe kadar bana refakat edebilecek","hareket kısıtlılığım var kapıları açacak biri","akülü sandalyem için engelsiz giriş nerede gösterecek","dizimden ameliyatlıyım merdivende yardım","protez kullanıyorum yürürken eşlik","çantamı taşıyamıyorum kolum alçıda","az gören öğrenciyim sınıfı bulmama yardım"},
 {"merhaba","selam arkadaşlar","günaydın herkese","bugün hava çok güzel","satılık bisiklet","ev arkadaşı arıyorum","kulüp toplantısı ne zaman","maç kaçta","kim halı sahaya gelir","otobüs saatleri değişmiş","wifi çalışmıyor","yurt interneti çok yavaş","bu hocadan nefret ediyorum","konser bileti satıyorum","iphone satılık","telefonumu kaybettim gören var mı","cüzdan buldum","kedi sahiplendirme","sinemaya giden var mı","dersler ne zaman başlıyor","kayıt yenileme bitti mi","teşekkürler","tamam","nasılsınız","anket doldurur musunuz","staj ilanı paylaşıyorum","kayıp anahtar","asansörler yine bozuk şikayet edelim","doğum günü partisi","yemekler çok kötü","kütüphane kaça kadar açık","bugün ders var mı","iyi bayramlar","hangi dizi güzel","kiralık daire","araba satılık","sınav sonuçları açıklandı mı","burs başvurusu bitti mi","oyun oynayalım mı","spor salonu üyeliği ne kadar","harç ücretleri arttı","test mesajı","asdf","ne yapıyorsunuz"}};
// Yardim istegi olmayan mesajlar icin kaliplar: satis, kayip, duyuru, sikayet, bilgi sorusu
static const L DIGER = {"{y} {e} unuttum gören oldu mu","{y} {e} düşürdüm bulan var mı","{e} {y} kalmış sahibi kim","{y} çok sıcak","{y} çok soğuk donuyoruz","{y} yer yok","{y} yemek berbattı","{y} bugün menüde ne var","{y} kuyruk kapıya kadar uzamış","{y} arızalı kapıyı ne zaman onaracaklar","{e} satıyorum taşınıyorum ucuza","{e} ve {e} satılık","{d} ders notları satılık","{d} kitabı satıyorum","ev arkadaşı arıyorum okula yakın","kiralık daire okula yakın","oda arkadaşı arıyoruz","{d} dersinde yoklama alındı mı","trafik yüzünden derse geç kaldım","{o} için oyuncu eksiğimiz var gelecek var mı","telefona bakan yok saatlerdir","otobüs kaç dakikada bir geçiyor","ringler kaça kadar çalışıyor","ring saatleri değişti mi","satılık {e} temiz kullanılmış","{e} satıyorum fiyat için yazın","ikinci el {e} uygun fiyata","az kullanılmış {e} satılık","{e} alınır satılır","{e} kaybettim gören var mı","{e} buldum sahibi yazsın","dün {e} düşürdüm bulan olursa haber versin","{y} kayıp bir {e} var",
 "{k} ne zaman açıklanacak bilen var mı","{k} hakkında bilgisi olan var mı","{k} başladı mı","{k} kaçta","{k} iptal mi oldu","{k} için son gün ne zaman","{k} ne zaman yatacak","{k} ertelendi mi","{k} için başvurular açıldı","{k} listesi yayınlandı mı","{k} sonuçları kötü geldi",
 "{y} yine çok kalabalık","{y} kaçta kapanıyor","{y} bugün açık mı","{y} klimalar çalışmıyor","{y} çok gürültülü","{y} kimse telefona bakmıyor","{y} sıra çok uzun","{y} internet çekmiyor","{y} tuvaletler berbat","{y} otopark dolu","{y} asansör yine bozulmuş ne zaman yapacaklar","{y} ışıklar yanmıyor",
 "ücretli {d} özel ders verilir","{d} özel ders veriyorum saatlik ücret","{d} sınavı nasıldı sizce","{d} hocası çok zor soruyor","{d} dersi çok sıkıcı","{d} dersini geçen oldu mu","{d} notları açıklandı mı","{d} dersi hangi derslikte",
 "akşam {o} oynayacak var mı","{o} için adam eksik","{o} turnuvasına kayıtlar başladı","hafta sonu {o} var gelmek isteyen","{o} maçını izleyen oldu mu","kulüp tanışma etkinliği var herkesi bekleriz","tanıtım standımıza bekliyoruz","anket linkini doldurur musunuz","tez anketim için katılımcı arıyorum","{e} öneriniz var mı","ringler neden gelmiyor","servis kaçta kalkıyor","bugün hava yağmurlu olacakmış","bu ne biçim okul","çok yoruldum bu dönem","mezuniyet ne zaman","iyi tatiller herkese","iyi geceler","gruba yeni katıldım","yanlış gruba yazdım pardon","kim hangi derse giriyor","herkese başarılar","kahve içmeye gelen var mı","boş oda var kiraya verilecek","ev arkadaşı aranıyor","yazlık daire devredilecek","kedi mama desteği kampanyası","bağış kampanyası başlattık"};
static const L ESYA = {"bisiklet","laptop","telefon","kulaklık","cüzdan","anahtar","şemsiye","ceket","çanta","tablet","monitör","masa","sandalye","buzdolabı","scooter","gitar","mont","ayakkabı","bavul","matara","kimlik kartı","öğrenci kartı","hesap makinesi","lab önlüğü","ders kitabı","kol saati","gözlük","şarj aleti","klavye","yatak","ütü","kamera","halı","dolap"};
static const L KONU = {"sınav sonuçları","burslar","kayıt yenileme","ders programı","final tarihleri","vize programı","yaz okulu","staj başvurusu","konser","bahar şenliği","kulüp toplantısı","mezuniyet töreni","yurt başvurusu","erasmus sonuçları","çift anadal başvurusu","harç ödemeleri","seminer","kariyer günü","transkript","ders seçimi","bütünleme","öğrenci konseyi seçimi","tiyatro gösterisi","film gecesi","yoklama"};
static const L YER = {"yurtta","yemekhanede","kütüphanede","kütüphanenin üst katı","yemekhane sırası","sınıfta","ringde","kampüs girişinde","öğrenci işlerinde","kampüste","spor salonunda","otoparkta","mühendislikte","kantinde","sağlık bilimlerinde","fen edebiyatta","kültür merkezinde","lab binasında","duraklarda"};
static const L OYUN = {"halı saha","basketbol","voleybol","okey","satranç","fifa","masa tenisi","tavla","kutu oyunu","futbol"};
static const L NOTR = {"","","","","varsa yazsın","bir arkadaş çıkar mı","olan yazabilir mi","bilen biri var mı","bana yazarsanız konuşuruz","ilgilenen olursa","paylaşabilecek biri çıkarsa süper olur","geri vereceğim söz","iyi bakarım","bir türlü olmadı","çok kafam karıştı","acaba","arkadaşlar yardımcı olur musunuz","fazladan olan","elinde olan varsa","beraber hallederiz","çay ısmarlarım","zor durumdayım","uygun olan biri"};
static const L LAB = {"önlük","lab önlüğü","breadboard","multimetre","lehim makinesi","direnç seti","arduino","arduino kiti","koruyucu gözlük","eldiven","deney tüpü","osiloskop probu","pipet","mikroskop","jumper kablo","laboratuvar gözlüğü","raspberry pi","kondansatör","led ve direnç","güç kaynağı","krokodil kablo","beher","termometre","sensör","step motor","lab gözlüğü","beyaz önlük","diseksiyon seti","stetoskop","ölçü aleti","usb programlayıcı","havya","kumpas","mikrometre","laboratuvar malzemesi","nitril eldiven","petri kabı","turnusol kağıdı","pipet puarı","penset","bistüri","cetvel seti","lojik analizör","fpga kartı","servo motor","kronometre","mezür","erlenmeyer","ph metre","lamel ve lam","tornavida seti","pense","emniyet gözlüğü","iş ayakkabısı","teknik çizim takımı","tansiyon aleti","deney föyü ve önlük"};
static const L BINA[9] = {
 {"mühendislikteyim","mühendislik fakültesindeyim","mühendislik binasında","mühendislikte","müh binasındayım","mühendislik fakültesinin önünde","müh fakültesi","mühendislik kantininde","mühendislik binasına","bilgisayar mühendisliği binasında","mühendislikte buluşalım","müh fakte","mühendislik a blokta"},
 {"kütüphanedeyim","kütüphanede","merkez kütüphanede","kütüphanenin önünde","kütüphane girişinde","kütüphanede buluşalım","ktpde","okuma salonundayım","kütüphanede çalışıyorum","kütüphane binasında","kütüphaneye","kütüphanenin kantininde","kütüphane 2 katta"},
 {"fen edebiyattayım","fen edebiyat fakültesinde","fen edebiyat binası","fefteyim","fef önü","fef girişindeyim","fef koridorunda","edebiyat fakültesinde","fen edebiyatta","fen fakültesindeyim","fen edebiyatın önünde","fef binasında","fen edebiyat kantininde","fen edebiyata"},
 {"lab merkezindeyim","laboratuvar binasında","lab binasındayım","laboratuvar merkezinde","lab merkezinde","labın önünde","laboratuvarlar binası","lab binasına","merkezi laboratuvarda","laboratuvardayım","labdayım"},
 {"yemekhanedeyim","yemekhanede","yemekhanenin önünde","yemekhane girişinde","yemekhanede buluşalım","merkezi yemekhanede","kafeteryadayım","yemekhane sırasındayım","yemekhane binasında","yemekhaneye"},
 {"sağlık bilimlerindeyim","sağlık bilimleri fakültesinde","sağlık bilimlerinde","sağlık fakültesinde","sağlık bilimleri binası","hemşirelik binasında","sağlık binasının önünde","sbf binasındayım","sbf girişinde","sbf önü","sbf girişinden","sağlık bilimleri girişindeyim","sağlık bilimlerine","sağlık bilimleri kantininde"},
 {"öğrenci işlerindeyim","öğrenci işlerinde","öğrenci işlerinin önünde","öğr işlerindeyim","öğrenci işleri binasında","öğrenci işlerinde sıradayım","öğrenci işleri dairesinde","öğrenci işlerine","ögrenci işleri önü"},
 {"yurttayım","yurtta","yurdun önünde","kyk yurdunda","kız yurdundayım","erkek yurdunda","yurt binasında","yurtta kalıyorum","yurtlarda","yurt kantininde","yurtlar bölgesinde","yurda","kykdayım","yurt odasında"},
 {"spor salonundayım","kültür merkezinde","spor merkezinde","kapalı spor salonunda","kültür merkezindeyim","spor kültür merkezinde","konferans salonunda","spor salonunun önünde","kültür merkezinin girişinde","spor tesislerinde","spor merkezine","kültür merkezinde buluşalım"}};
static const L ACIL[4] = {
 {"acelesi yok","acele yok","haftaya","ne zaman olursa","müsait olunca","önümüzdeki hafta","ay sonuna kadar","vakit var","finallere kadar","boş bir zamanda","acil değil","haftaya lazım","gelecek hafta","fırsat bulunca","dönem sonuna kadar","uygun olduğunuzda","iki hafta sonra","zamanı önemli değil"},
 {"","","","","","","","","","","","","","","bu hafta","bu hafta içinde","birkaç gün içinde","hafta sonuna kadar","üç gün sonra","cuma gününe kadar","çarşambaya"},
 {"yarın","yarın sabah","bugün","bugün içinde","akşama kadar","yarına lazım","acil","yarın sınavım var","yarın sınav var","bu akşam","yarın teslim","bugün lazım","yarın sabaha","öğleden sonra","acil lazım","yarınki derse","bu akşama","yarın deney var","yarın vize var","bugün akşama","sınav yarın"},
 {"hemen","çok acil","şu an","bir saat içinde","yarım saate","derse 10 dakika var","şimdi","acilen","sınav birazdan","10 dk içinde","hemen lazım","çok çok acil","şu anda lazım","ders başlamak üzere","15 dakika sonra ders var","1 saate sınavım var","şimdi lazım","en kısa sürede hemen","acillll","derhal","beş dakikaya","sınava yarım saat kaldı","az sonra deney var","{n} dkya","{n} dakikaya sınavım var","{n} dk kaldı","{n} dakika sonra derse gireceğim","{n} dkya lazım","{n} dakika içinde","ders {n} dakikaya başlıyor","quiz başlıyor","sınav başlıyor şu an"}};
static const L SELAM = {"","","","","merhaba","selam","arkadaşlar","selamlar","merhaba arkadaşlar","hocam","günaydın","iyi günler","slm","kolay gelsin","ya","herkese merhaba","pardon"};
static const L SON = {"","","","","","lütfen","teşekkürler","şimdiden teşekkürler","yardımcı olursanız sevinirim","sağ olun","tşk","rica ediyorum","çok sevinirim","yazabilir misiniz","dm","lütfen yardım","bana ulaşın"};
struct Ornek3 { std::int8_t x[ANLAM_GIRIS]; int y[3]; };
struct Uretici {
    Rng r; bool dogrulama;
    Uretici(std::uint32_t t, bool d) : r(t, 3u), dogrulama(d) {}
    // Her listenin yaklasik yedide biri yalnizca dogrulamada kullanilir: dogrulama, gorulmemis ifadeleri olcer.
    const std::string& sec(const L& l, bool ayir = true) { for (;;) { const int i = r.tam(static_cast<int>(l.size())); if (!ayir || l.size() < 9u || l[static_cast<std::size_t>(i)].empty() || ((i % 7 == 5) == (dogrulama && r.birim() < 0.6) )) return l[static_cast<std::size_t>(i)]; } }
    std::string doldur(std::string s) { for (std::size_t p; (p = s.find('{')) != std::string::npos;) s.replace(p, 3u, yerine(s[p + 1u])); return s; }
    std::string yerine(char c) { switch (c) { case 'd': return r.birim() < 0.3 ? (r.tam(2) ? uydurma() : uydurma() + ' ' + uydurma()) : sec(DERS); case 'l': return sec(LAB); case 'e': return sec(ESYA); case 'k': return sec(KONU); case 'y': return sec(YER); case 'o': return sec(OYUN); default: { static const int N[8] = {5, 10, 15, 20, 25, 30, 40, 45}; return std::to_string(N[r.tam(8)]); } } }
    // Uydurma kelime: ag, tanimadigi ders adlarini ve sozleri yok saymayi ogrenir.
    std::string uydurma() { static const char* const H[] = {"ka","ler","me","si","tor","an","bu","do","gi","ra","ne","mu","to","le","ya","sar","ko","pe","di","ta","ri","o","u","lan","kin","ma","ber","fo","ve","zi","cal","hu","ge","min","lo","sek","tar","bi","ce","ni"}; std::string s; for (int n = 1 + r.tam(4); n > 0; --n) s += H[r.tam(40)]; return s; }
    std::string gurultu(const std::string& s) {
        const bool ekle = r.birim() < 0.5; std::string o; std::size_t i = 0;
        while (i < s.size()) { const std::size_t j = (std::min)(s.find(' ', i), s.size()); if (ekle && r.birim() < 0.22) o += (o.empty() ? "" : " ") + uydurma(); if (r.birim() > 0.02) o += (o.empty() ? "" : " ") + s.substr(i, j - i); i = j + 1u; }
        return o;
    }
    std::string bozuk(std::string s) {                     // yazim hatasi
        for (int n = r.birim() < 0.35 ? 1 + r.tam(3) : 0; n > 0 && s.size() > 8u; --n) { const std::size_t i = 1u + static_cast<std::size_t>(r.tam(static_cast<int>(s.size()) - 2)); if (s[i] == ' ' && r.tam(2)) { s.erase(i, 1u); continue; } switch (r.tam(4)) { case 0: s.erase(i, 1u); break; case 1: std::swap(s[i], s[i - 1u]); break; case 2: s.insert(i, 1u, s[i]); break; default: s[i] = static_cast<char>('a' + r.tam(26)); } }
        return s;
    }
    std::string uret(int (&y)[3]) {
        y[0] = r.birim() < 0.22 ? 6 : r.tam(6); y[1] = 1; y[2] = 9;
        std::vector<std::string> p = {doldur(y[0] == 6 && r.birim() < 0.8 ? sec(DIGER) : sec(CEK[y[0]]))};
        p.push_back(sec(NOTR));
        if (y[0] == 6) { if (r.tam(5) == 0) p.push_back(sec(CEK[6])); }
        else {
            y[1] = r.tam(4); y[2] = r.birim() < 0.35 ? 9 : r.tam(9);
            p.push_back(doldur(sec(ACIL[y[1]]))); if (y[2] < 9) p.push_back(sec(BINA[y[2]]));
        }
        for (std::size_t i = p.size() - 1u; i > 0u; --i) std::swap(p[i], p[static_cast<std::size_t>(r.tam(static_cast<int>(i) + 1))]);
        static const L ARA = {" ", " ", ", ", ". ", " ve ", " çünkü ", " o yüzden ", " ama ", " - "};
        std::string s = sec(SELAM, false);
        for (const auto& q : p) if (!q.empty()) s += (s.empty() ? "" : ARA[static_cast<std::size_t>(r.tam(9))]) + q;
        const std::string& son = sec(SON, false); if (!son.empty()) s += ' ' + son;
        return bozuk(gurultu(MetinSade(s)));
    }
};
// Yazilmis (dogal) cumleler: egitimde uretilen cumlelere karistirilir, her seferinde kelime dusurulur ve bozulur.
struct Cumle { std::string s; int y[3]; };
static std::vector<Cumle> Oku(const char* yol) {
    std::ifstream f(yol, std::ios::binary); std::string l; std::vector<Cumle> v;
    while (std::getline(f, l)) { while (!l.empty() && l.back() == '\r') l.pop_back(); if (l.size() < 8u || l[1] != '\t') continue; Cumle c; for (int k = 0; k < 3; ++k) c.y[k] = l[static_cast<std::size_t>(k * 2)] - '0'; c.s = MetinSade(l.substr(6u)); v.push_back(c); }
    return v;
}
static void Karistir(std::vector<Ornek3>& v, const std::vector<Cumle>& c, double oran, std::uint32_t t) {
    if (c.empty()) return;
    Uretici u(t, false);
    for (auto& o : v) if (u.r.birim() < oran) {
        const Cumle& k = c[static_cast<std::size_t>(u.r.tam(static_cast<int>(c.size())))]; std::string s;
        for (std::size_t i = 0; i < k.s.size();) { const std::size_t j = (std::min)(k.s.find(' ', i), k.s.size()); if (u.r.birim() > 0.08) s += (s.empty() ? "" : " ") + k.s.substr(i, j - i); i = j + 1u; }
        MetinOznitelik(u.bozuk(s), o.x); std::copy(k.y, k.y + 3, o.y);
    }
}
static std::vector<Ornek3> Veri(std::uint32_t t, int n, bool d) { Uretici u(t, d); std::vector<Ornek3> v(static_cast<std::size_t>(n)); for (auto& o : v) MetinOznitelik(u.uret(o.y), o.x); return v; }
struct Ag {
    std::vector<float> w1 = std::vector<float>(ANLAM_GIRIS * ANLAM_GIZLI), b1 = std::vector<float>(ANLAM_GIZLI), w2 = std::vector<float>(ANLAM_GIZLI * ANLAM_CIKTI), b2 = std::vector<float>(ANLAM_CIKTI);
    void ileri(const std::int8_t* x, float* h, float* z) const {
        std::copy(b1.begin(), b1.end(), h);
        for (int i = 0; i < ANLAM_GIRIS; ++i) if (x[i]) { const float v = x[i] / 127.0f; const float* w = &w1[static_cast<std::size_t>(i * ANLAM_GIZLI)]; for (int j = 0; j < ANLAM_GIZLI; ++j) h[j] += v * w[j]; }
        std::copy(b2.begin(), b2.end(), z);
        for (int j = 0; j < ANLAM_GIZLI; ++j) { if (!(h[j] > 0)) { h[j] = 0; continue; } const float* w = &w2[static_cast<std::size_t>(j * ANLAM_CIKTI)]; for (int c = 0; c < ANLAM_CIKTI; ++c) z[c] += h[j] * w[c]; }
    }
};
static void Egit(Ag& a, std::uint32_t tohum, int gecis, int n, const std::vector<Cumle>& dogal, double oran) {
    Rng r(tohum, 4u); for (float& w : a.w1) w = static_cast<float>(r.normal() * 0.3); for (float& w : a.w2) w = static_cast<float>(r.normal() * 0.2);
    std::vector<float>* P[4] = {&a.w1, &a.b1, &a.w2, &a.b2}; std::vector<float> g[4], m[4], s[4]; for (int k = 0; k < 4; ++k) { g[k].resize(P[k]->size()); m[k] = s[k] = g[k]; }
    double c1 = 1, c2 = 1;
    for (int e = 0; e < gecis; ++e) {
        auto v = Veri(tohum * 1000u + static_cast<std::uint32_t>(e), n, false); Karistir(v, dogal, oran, tohum * 7000u + static_cast<std::uint32_t>(e));      // her geciste yeni cumleler
        const double lr = 0.004 * 0.5 * (1 + std::cos(3.14159265 * e / gecis));
        for (std::size_t b = 0; b + 64u <= v.size(); b += 64u) {
            for (auto& q : g) std::fill(q.begin(), q.end(), 0.0f);
            for (std::size_t q = b; q < b + 64u; ++q) {
                float h[ANLAM_GIZLI], z[ANLAM_CIKTI], d[ANLAM_CIKTI], dh[ANLAM_GIZLI]; a.ileri(v[q].x, h, z);
                for (int k = 0; k < 3; ++k) { const int bas = ANLAM_BAS[k], son = ANLAM_BAS[k + 1]; const float en = *std::max_element(z + bas, z + son); float t = 0; for (int c = bas; c < son; ++c) t += d[c] = std::exp(z[c] - en); for (int c = bas; c < son; ++c) d[c] = d[c] / t - (c - bas == v[q].y[k] ? 0.97f : 0.0f) - 0.03f / static_cast<float>(son - bas); }
                for (int j = 0; j < ANLAM_GIZLI; ++j) { dh[j] = 0; if (h[j] > 0) for (int c = 0; c < ANLAM_CIKTI; ++c) { g[2][static_cast<std::size_t>(j * ANLAM_CIKTI + c)] += h[j] * d[c]; dh[j] += d[c] * a.w2[static_cast<std::size_t>(j * ANLAM_CIKTI + c)]; } g[1][static_cast<std::size_t>(j)] += dh[j]; }
                for (int c = 0; c < ANLAM_CIKTI; ++c) g[3][static_cast<std::size_t>(c)] += d[c];
                for (int i = 0; i < ANLAM_GIRIS; ++i) if (v[q].x[i]) { const float x = v[q].x[i] / 127.0f; float* w = &g[0][static_cast<std::size_t>(i * ANLAM_GIZLI)]; for (int j = 0; j < ANLAM_GIZLI; ++j) w[j] += x * dh[j]; }
            }
            c1 *= .9; c2 *= .999; const float adim = static_cast<float>(lr * std::sqrt(1 - c2) / (1 - c1));
            for (int k = 0; k < 4; ++k) for (std::size_t i = 0; i < g[k].size(); ++i) { const float t = g[k][i] / 64 + (k % 2 ? 0.0f : 1e-5f * (*P[k])[i]); m[k][i] = .9f * m[k][i] + .1f * t; s[k][i] = .999f * s[k][i] + .001f * t * t; (*P[k])[i] -= adim * m[k][i] / (std::sqrt(s[k][i]) + 1e-8f); }
        }
    }
}
static AnlamModeli Int8(const Ag& a, const std::vector<Ornek3>& v) {
    AnlamModeli m; float e1 = 0, e2 = 0, eh = 0, h[ANLAM_GIZLI], z[ANLAM_CIKTI]; for (float w : a.w1) e1 = (std::max)(e1, std::fabs(w)); for (float w : a.w2) e2 = (std::max)(e2, std::fabs(w));
    for (const auto& o : v) { a.ileri(o.x, h, z); eh = (std::max)(eh, *std::max_element(h, h + ANLAM_GIZLI)); }
    const double s1 = e1 / 127.0, s2 = e2 / 127.0, sh = eh / 127.0; const auto y = [](double q) { return std::floor(q + 0.5); };
    for (int i = 0; i < ANLAM_GIRIS; ++i) for (int j = 0; j < ANLAM_GIZLI; ++j) m.w1[i][j] = static_cast<std::int8_t>(y(a.w1[static_cast<std::size_t>(i * ANLAM_GIZLI + j)] / s1));
    for (int j = 0; j < ANLAM_GIZLI; ++j) { m.q1[j] = static_cast<std::int32_t>(y(a.b1[static_cast<std::size_t>(j)] * 127 / s1)); for (int c = 0; c < ANLAM_CIKTI; ++c) m.w2[j][c] = static_cast<std::int8_t>(y(a.w2[static_cast<std::size_t>(j * ANLAM_CIKTI + c)] / s2)); }
    for (int c = 0; c < ANLAM_CIKTI; ++c) m.q2[c] = static_cast<std::int32_t>(y(a.b2[static_cast<std::size_t>(c)] / (sh * s2)));
    const double M = s1 / 127 / sh; int k = 1; while (k < 31 && std::ldexp(M, k + 1) < 32767) ++k; m.kaydirma = k; m.carpan = static_cast<std::int32_t>(y(std::ldexp(M, k))); m.zOlcek = static_cast<float>(sh * s2); return m;
}
struct Sonuc3 { double d[3] = {}, hepsi = 0; };
static Sonuc3 Olc(const AnlamModeli& m, const std::vector<Ornek3>& v) { Sonuc3 s; for (const auto& o : v) { std::int32_t z[ANLAM_CIKTI]; AnlamPuanla_ASM(m, o.x, z); bool h = true; for (int k = 0; k < 3; ++k) { const bool d = std::max_element(z + ANLAM_BAS[k], z + ANLAM_BAS[k + 1]) - (z + ANLAM_BAS[k]) == o.y[k]; s.d[k] += d; h = h && d; } s.hepsi += h; } for (double& x : s.d) x *= 100.0 / static_cast<double>(v.size()); s.hepsi *= 100.0 / static_cast<double>(v.size()); return s; }
static void Yaz(const AnlamModeli& m, const char* yol) {
    std::FILE* f = nullptr; if (fopen_s(&f, yol, "wb") != 0 || !f) return;
    std::fprintf(f, "// olcum_anlam egit tarafindan uretildi; elle degistirmeyin. Veri sentetiktir.\n#include <algorithm>\n#include \"anlam_agi.h\"\nnamespace kampus::yz {\nnamespace {\n");
    const auto dizi = [&](const char* tur, const char* ad, const auto* d, int n) { std::fprintf(f, "const %s %s[%d] = {", tur, ad, n); for (int i = 0; i < n; ++i) std::fprintf(f, "%s%d,", i % 32 ? "" : "\n", static_cast<int>(d[i])); std::fprintf(f, "\n};\n"); };
    dizi("std::int8_t", "W1", &m.w1[0][0], ANLAM_GIRIS * ANLAM_GIZLI); dizi("std::int32_t", "Q1", m.q1, ANLAM_GIZLI); dizi("std::int8_t", "W2", &m.w2[0][0], ANLAM_GIZLI * ANLAM_CIKTI); dizi("std::int32_t", "Q2", m.q2, ANLAM_CIKTI);
    std::fprintf(f, "} // namespace\nconst AnlamModeli& AnlamBaslangicModeli() {\n    static const AnlamModeli m = [] {\n        AnlamModeli x;\n        std::copy(std::begin(W1), std::end(W1), &x.w1[0][0]); std::copy(std::begin(Q1), std::end(Q1), x.q1);\n        std::copy(std::begin(W2), std::end(W2), &x.w2[0][0]); std::copy(std::begin(Q2), std::end(Q2), x.q2);\n        x.carpan = %d; x.kaydirma = %d; x.zOlcek = %.9ef;\n        return x;\n    }();\n    return m;\n}\n} // namespace kampus::yz\n", m.carpan, m.kaydirma, m.zOlcek);
    std::fclose(f);
}
// "ayar": ag donuk; kelime kurali oyunun agirliklari yazilmis gelistirme cumlelerinde secilir. 5 parcali capraz sinama secimin ezber olup olmadigini gosterir.
struct AyarOrnek { double z[ANLAM_CIKTI]; AnlamKural k; int y[3]; };
static int Tahmin(const AyarOrnek& o, int b, double bulundu, double yok) {
    int en = 0; double e = -1e300; for (int i = 0; i < ANLAM_BAS[b + 1] - ANLAM_BAS[b]; ++i) { const double v = o.z[ANLAM_BAS[b] + i] + (o.k.tahmin[b] == i ? (o.k.bulundu[b] ? bulundu : yok) : 0.0); if (v > e) { e = v; en = i; } } return en;
}
static void Sec(const std::vector<AyarOrnek>& v, int b, int disKat, double& w0, double& w1) {
    int en = -1; double top0 = 0, top1 = 0, say = 0;                  // esit sonuclarin ortasi secilir
    for (double p = 0; p <= 8.0; p += 0.5) for (double q = 0; q <= 8.0; q += 0.5) { int d = 0; for (std::size_t i = 0; i < v.size(); ++i) if (static_cast<int>(i % 5u) != disKat) d += Tahmin(v[i], b, p, q) == v[i].y[b]; if (d > en) { en = d; top0 = top1 = say = 0; } if (d == en) { top0 += p; top1 += q; ++say; } }
    w0 = top0 / say; w1 = top1 / say;
}
static AyarOrnek Ornekle(const AnlamModeli& m, const Cumle& c) { AyarOrnek o; std::copy(c.y, c.y + 3, o.y); std::int8_t x[ANLAM_GIRIS]; std::int32_t z[ANLAM_CIKTI]; MetinOznitelik(c.s, x); AnlamPuanla_ASM(m, x, z); for (int i = 0; i < ANLAM_CIKTI; ++i) o.z[i] = static_cast<double>(z[i]) * m.zOlcek; o.k = AnlamKuralBul(c.s); return o; }
static int Ayar(const std::vector<AyarOrnek>& v) {
    static const char* const AD[3] = {"kategori", "aciliyet", "bina"}; std::vector<int> dogru(v.size(), 1); const double n = 0.01 * static_cast<double>(v.size());
    for (int b = 0; b < 3; ++b) {
        double p, q; int cv = 0, ag = 0, kr = 0, hep = 0; for (int k = 0; k < 5; ++k) { Sec(v, b, k, p, q); for (std::size_t i = 0; i < v.size(); ++i) if (static_cast<int>(i % 5u) == k) { const bool d = Tahmin(v[i], b, p, q) == v[i].y[b]; cv += d; if (!d && (b == 0 || v[i].y[0] != 6)) dogru[i] = 0; } }
        Sec(v, b, -1, p, q); for (const auto& o : v) { ag += Tahmin(o, b, 0, 0) == o.y[b]; kr += o.k.tahmin[b] == o.y[b]; hep += Tahmin(o, b, p, q) == o.y[b]; }
        std::printf("%s: ag %.1f kural %.1f birlesik %.1f (capraz %.1f) agirlik %.2f / %.2f\n", AD[b], ag / n, kr / n, hep / n, cv / n, p, q);
    }
    std::printf("dogru talep (capraz): %.1f\n", static_cast<double>(std::count(dogru.begin(), dogru.end(), 1)) / n);
    return 0;
}
// Bes ag, her biri cumlelerin beste birini gormeden egitilir; oylar bu gorulmemis cumlelerin puanlarindan secilir.
static int Capraz(const std::vector<Cumle>& c, double oran, int gecis, const std::vector<Ornek3>& dog) {
    std::vector<AyarOrnek> v(c.size()); std::vector<std::thread> t;
    for (int k = 0; k < 5; ++k) t.emplace_back([&, k] { std::vector<Cumle> e; for (std::size_t i = 0; i < c.size(); ++i) if (static_cast<int>(i % 5u) != k) e.push_back(c[i]); Ag a; Egit(a, static_cast<std::uint32_t>(k + 11), gecis, 30000, e, oran); const AnlamModeli m = Int8(a, dog); for (std::size_t i = 0; i < c.size(); ++i) if (static_cast<int>(i % 5u) == k) v[i] = Ornekle(m, c[i]); });
    for (auto& x : t) x.join();
    return Ayar(v);
}
int main(int c, char** a) {
    const auto dog = Veri(999001u, 6000, true);
    if (c > 4 && std::string(a[1]) == "capraz") return Capraz(Oku(a[2]), std::atof(a[3]), std::atoi(a[4]), dog);
    if (c > 5 && std::string(a[1]) == "egit") {   // egit <cikti.cpp> <cumleler.tsv> <oran> <gecis>
        const std::vector<Cumle> dogal = Oku(a[3]); const double oran = std::atof(a[4]); const int gecis = std::atoi(a[5]);
        const int N = 4; std::vector<Ag> m(N); std::vector<std::thread> t; for (int i = 0; i < N; ++i) t.emplace_back([&, i] { Egit(m[static_cast<std::size_t>(i)], static_cast<std::uint32_t>(i + 1), gecis, 30000, dogal, oran); }); for (auto& x : t) x.join();
        int en = 0; double eh = -1; std::vector<AnlamModeli> q; for (int i = 0; i < N; ++i) { q.push_back(Int8(m[static_cast<std::size_t>(i)], dog)); const auto s = Olc(q.back(), dog); std::printf("tohum %d dogrulama (int8): kategori %.1f aciliyet %.1f bina %.1f hepsi %.1f\n", i + 1, s.d[0], s.d[1], s.d[2], s.hepsi); if (s.hepsi > eh) { eh = s.hepsi; en = i; } }
        std::printf("secilen tohum %d (yalnizca dogrulamaya gore)\n", en + 1); Yaz(q[static_cast<std::size_t>(en)], a[2]); return 0;
    }
    if (c > 2 && std::string(a[1]) == "ayar") { std::vector<AyarOrnek> v; for (const Cumle& k : Oku(a[2])) v.push_back(Ornekle(AnlamBaslangicModeli(), k)); return Ayar(v); }
    const AnlamModeli& m = AnlamBaslangicModeli();
    { const auto s = Olc(m, dog); std::printf("dogrulama, sentetik ve kismen gorulmemis ifadeler (6000): kategori %.1f aciliyet %.1f bina %.1f hepsi %.1f\n", s.d[0], s.d[1], s.d[2], s.hepsi); }
    if (c < 2) return 0;
    std::ifstream f(a[1], std::ios::binary); std::string l; int kd[4] = {}, ad[4] = {}, tal[3] = {}, fark[2][2] = {}, n = 0, d[3] = {}, hepsi = 0, eminN = 0, eminD = 0, kar[7][7] = {}; kda_s::SistolikDizi dizi; Anlam r;
    while (std::getline(f, l)) {
        while (!l.empty() && l.back() == '\r') l.pop_back(); if (l.size() < 8u || l[1] != '\t') continue;
        const int y[3] = {l[0] - '0', l[2] - '0', l[4] - '0'}; const std::string s = l.substr(6u); if (!AnlamCikar(m, s, r, dizi)) continue;
        const int b[3] = {r.kategori, r.aciliyet, r.bina}; bool h = true, kuralH = false, agH = false; for (int k = 0; k < 3; ++k) { d[k] += b[k] == y[k]; h = h && b[k] == y[k]; } ++n; hepsi += h; { const AnlamKural ku = AnlamKuralBul(s); const int* q = ku.tahmin; bool kh = true; for (int k = 0; k < 3; ++k) { kd[k] += q[k] == y[k]; kh = kh && q[k] == y[k]; } kd[3] += kh; kuralH = kh; tal[1] += y[0] == 6 ? q[0] == 6 : kh; } { Anlam g; AnlamCikar(m, s, g, dizi, false); const int q[3] = {g.kategori, g.aciliyet, g.bina}; bool kh = true; for (int k = 0; k < 3; ++k) { ad[k] += q[k] == y[k]; kh = kh && q[k] == y[k]; } ad[3] += kh; agH = kh; fark[0][0] += h && !kuralH; fark[0][1] += !h && kuralH; fark[1][0] += h && !agH; fark[1][1] += !h && agH; tal[2] += y[0] == 6 ? q[0] == 6 : kh; tal[0] += y[0] == 6 ? b[0] == 6 : h; } ++kar[y[0]][b[0]]; if (r.guven[0] >= 60) { ++eminN; eminD += b[0] == y[0]; }
        if (c > 2 && !h) std::printf("  [%d %d %d] -> [%d %d %d] (%%%d %%%d %%%d) %s\n", y[0], y[1], y[2], b[0], b[1], b[2], r.guven[0], r.guven[1], r.guven[2], s.c_str());
    }
    std::printf("bagimsiz sinav (%d cumle): kategori %.1f aciliyet %.1f bina %.1f hepsi %.1f | kategoride %%60+ guvenli %d cumlede dogruluk %.1f | %u cevrim\nkarisiklik (satir gercek, sutun tahmin):\n", n, 100.0 * d[0] / n, 100.0 * d[1] / n, 100.0 * d[2] / n, 100.0 * hepsi / n, eminN, 100.0 * eminD / (std::max)(1, eminN), r.olcum.cevrim);
    for (auto& s : kar) { for (int x : s) std::printf("%4d", x); std::printf("\n"); }
    std::printf("anahtar kelime kurallari: kategori %.1f aciliyet %.1f bina %.1f hepsi %.1f\n", 100.0 * kd[0] / n, 100.0 * kd[1] / n, 100.0 * kd[2] / n, 100.0 * kd[3] / n);
    std::printf("yalniz ag: kategori %.1f aciliyet %.1f bina %.1f hepsi %.1f\n", 100.0 * ad[0] / n, 100.0 * ad[1] / n, 100.0 * ad[2] / n, 100.0 * ad[3] / n);
    std::printf("dogru talep (yardim istegi degilse yalniz kategori sayilir): birlesik %.1f kural %.1f yalniz ag %.1f\n", 100.0 * tal[0] / n, 100.0 * tal[1] / n, 100.0 * tal[2] / n);
    // Eslestirilmis isaret sinamasi (McNemar, kesin): yalnizca bir yontemin dogru oldugu cumleler
    for (int j = 0; j < 2; ++j) { const int a1 = fark[j][0], b1 = fark[j][1], m1 = a1 + b1; double p = 0; for (int i = 0; i <= (std::min)(a1, b1); ++i) p += std::exp(std::lgamma(m1 + 1.0) - std::lgamma(i + 1.0) - std::lgamma(m1 - i + 1.0) - m1 * std::log(2.0)); std::printf("birlesik - %s: yalniz birlesik dogru %d, yalniz digeri dogru %d, p = %.3f\n", j ? "yalniz ag" : "kural", a1, b1, (std::min)(1.0, 2.0 * p)); }
}
