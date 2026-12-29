# SİSTEM ANALİZİ VE TASARIMI

**Proje:** Yapay Zekalı, Sistolik Dizi Hızlandırmalı, Veri Tabansız Kampüs Dayanışma ve Öğrenci Yardımlaşma Ağı
**Dersler:** MYM203 Veri Yapıları, MYM205 Bilgisayar Organizasyonu
**Hazırlayan:** Hamza Tiryaki

> Bu belge planlama, çözümleme ve tasarımı içerir. Kodlama ve test sonuçları ayrı raporda verilecektir.

## 1. PLANLAMA

Kampüs Dayanışma Ağı; ders kitabı, laboratuvar malzemesi ve not paylaşımını, akran mentörlüğünü, askıda yemek/kırtasiye desteğini ve engelsiz refakat eşleştirmesini tek sistemde toplayacaktır. Sistem veri tabanı kullanmayacak, kayıtları 32 bitlik paketler hâlinde bellek içi veri yapılarında tutacaktır.

Projenin iki ayırt edici yönü olacaktır:

1. **Karar yapay zekada olacaktır.** Talep sırasını Assembly öncelik formülü, talebin cümleden anlaşılmasını Anlam Ağı, hangi destekçiye gideceğini Uyum Ağı adlı sinir ağı belirleyecektir. İnsan kendisine gelen teklifi kabul veya reddedecek, isterse başka bir işi de kendisi üstlenebilecektir.
2. **Sinir ağı bu iş için tasarlanan bir donanım modelinde çalışacaktır.** KDA-S adlı 8×8 sistolik dizi, matris çarpımlarını yürütecektir. Kampüs işlemlerinin geri kalanı x86 üzerinde kalacaktır.

@@SEKIL surec

Rapor yedi bölümden oluşmaktadır. 1. bölüm ihtiyacı, kapsamı ve riskleri; 2. bölüm gereksinimleri ve yöntem seçimini; 3. bölüm tasarımı ve ön deney sonuçlarını açıklar. 4–7. bölümler gerçekleştirme, izleme, bakım ve süreç yönetimini ele alır. Tasarım kararlarının ölçüme dayandığı yerlerde sonuç, ölçüm koşuluyla birlikte verilmiştir.

Bu belge sistemin analizini ve tasarımını anlatır. Uygulamanın test ve ölçüm sonuçları ayrı bir Gerçekleştirme ve Test Raporu'nda verilecektir.

## 1.1. MEVCUT ADIMLARIN ALT ADIMLARININ BELİRLENMESİ VE AÇIKLANMASI

### 1.1.1. BİLGİLERİN TOPLANMASI

Bilgi dört yolla toplanacaktır. Belge incelemesi yapılmıştır; görüşme ve gözlem henüz yapılmamıştır.

#### 1.1.1.1. BELGE İNCELEMESİ

| Belge | Elde edilen bilgi |
|---|---|
| Ortak proje dokümanı | Zorunlu veri yapıları, Assembly modülleri, 32 bitlik paket, kullanım senaryosu |
| Önceki sistem analizi | Çekirdek tasarım, KDA-32, yeniden kullanılabilecek modüller, test listesi |

Kampüs haritası ve sınav takvimi de incelenecek, bina grafı ile sınav haftası bilgisi bunlara göre kurulacaktır.

Belge incelemesinde üç tür bilgi birbirinden ayrılmıştır. **Zorunlu** bilgiler ortak proje dokümanından, **yeniden kullanılabilir** bilgiler önceki tasarımdan, **karar gerektiren** bilgiler ise iki kaynak arasındaki farklardan çıkarılmıştır.

**Belge incelemesinden çıkan tasarım sonuçları**

| Bulgu | Kaynak | Tasarıma etkisi |
|---|---|---|
| Talep nitelikleri 32 bitlik pakette tutulmalıdır | Ortak proje dokümanı | Paket biçimi korunmuştur |
| Öncelik puanı Assembly ile hesaplanmalıdır | Ortak proje dokümanı | Max-Heap sırası `OncelikPuani_ASM` ile belirlenir |
| Boole fonksiyonu destekçi uygunluğunu denetler | Ortak proje dokümanı | Yapay zekadan önce çalışan kapı olarak korunmuştur |
| Veri tabanı kullanılmaz | Ortak proje dokümanı | Model ağırlıkları da `.bin` dosyasında saklanır |
| Eşleştirme belirli bir destekçi seçmemektedir | Önceki sistem analizi | Destekçi seçimi yeniden tasarlanmıştır (D-1) |
| KDA-32 komut kümesinde çarpma yoktur | Önceki sistem analizi | Matris işi için ayrı bir dizi tasarlanmıştır |

#### 1.1.1.2. YÜZ YÜZE GÖRÜŞME

Farklı fakültelerden öğrencilerle kısa görüşmeler yapılacaktır. Yanıtlar isim alınmadan özetlenecek, davranış simülatörünün varsayımlarını belirlemekte kullanılacaktır.

1. Yardım isteğini en son neden reddettin?
2. Kabul ettiğin bir isteği tamamlayamadığın oldu mu, neden?
3. Yardım için en fazla kaç dakika yürürsün?
4. Kendi sınavının olduğu gün hangi istekleri kabul edersin?
5. Haftada kaç isteğe yanıt vermek sana makul gelir?
6. Bir yapay zekanın sana öneri göndermesinde seni ne rahatsız eder?

Önceki analizdeki görüşme tutanakları örnek olarak kurgulanmıştır. Bu nedenle bu raporda kanıt olarak kullanılmayacaktır.

**Görüşme sorularının simülatördeki karşılığı**

| Soru | Netleştireceği varsayım | Şu anki değer |
|---|---|---|
| 1 | Kabul kararını etkileyen nedenlerin ağırlığı | 3.6.6.3'teki katkılar |
| 2 | Tamamlama olasılığı ve güvenilirlik farkı | Başlangıç katkısı +1,2 |
| 3 | Yürüme toleransı | Ortanca 500 m |
| 4 | Sınav gününde aciliyetin etkisi | −1,6 veya −0,48 |
| 5 | Haftalık görev sınırı | 2 görev |
| 6 | Önerinin gösterilme biçimi | Gerekçeli teklif ve sıradaki iki aday |

Görüşmeye başlamadan önce katılımcıya amaç açıklanacak, katılımın gönüllü olduğu söylenecek ve ses kaydı alınmayacaktır. 5–10 kişilik bir grup istatistiksel olarak kampüsü temsil etmez. Sonuçlar bu nedenle kesin oran olarak değil, varsayımların makul olup olmadığını denetlemek için kullanılacaktır. Mesafe sorusunun yanıtı dakika cinsinden alınacak, dakikada 80 m yürüyüş hızı varsayılarak metreye çevrilecektir.

#### 1.1.1.3. PAYDAŞ GÖRÜŞMESİ

| Paydaş | Sorulacak konu |
|---|---|
| Engelli öğrenci temsilcisi | Rota bilgisi, öncelik ve mahremiyet beklentisi |
| Öğrenci kulübü temsilcisi | Gönüllülerin iş yükü |
| Laboratuvar öğrenci sorumlusu | Ekipman yetkisi ve teslim takibi |

Paydaş görüşmelerinde yalnızca süreç ve beklentiler sorulacaktır. Kişisel sağlık bilgisi istenmeyecektir. Engelli öğrenci temsilcisinin görüşü özellikle şu üç kararı etkileyecektir: 30 ek puanın yeterli olup olmadığı, refakat bayrağının destekçiye ne zaman gösterileceği ve engelsiz yol bulunamadığında kullanıcıya hangi seçeneğin gösterileceği.

#### 1.1.1.4. MEVCUT SİSTEMİN TAKİP EDİLMESİ(GÖZLEM)

Bir mesajlaşma grubunda, grup yöneticisinin izniyle bir hafta boyunca yalnızca sayılar tutulacaktır: açılan talep, yanıt alan talep ve ilk yanıt süresi. Mesaj metni ve kişi bilgisi kaydedilmeyecektir.

Görüşme ve gözlem yapılamazsa simülatör değerleri "geliştirici varsayımı" olarak etiketlenecektir.

**Gözlem formunda tutulacak alanlar**

| Alan | Örnek | Neden gerekli? |
|---|---|---|
| Gün ve saat dilimi | Salı, 12.00–14.00 | Yoğun saatleri görmek |
| Talep kategorisi | Not | Kategori dağılımını belirlemek |
| İlk yanıt süresi | 35 dakika | Mevcut süreci ölçmek |
| Sonuç | Karşılandı / yanıtsız / bilinmiyor | Karşılanma oranını hesaplamak |
| Tekrar mesajı | Var / yok | Kaybolan talepleri saymak |

Talebin grup dışında karşılanması mümkün olduğundan "bilinmiyor" sonucu ayrıca raporlanacak, yanıtsız sayılmayacaktır.

### 1.1.2. FİZİBİLİTE VE RİSK DEĞERLENDİRME RAPORU

#### 1.1.2.1. MANTIKSAL FİZİBİLİTE

Problem, talebi anlama, talep sıralama ve aday seçme kararlarından oluşmaktadır. Sıralama açık bir formülle, diğer ikisi sayısal girdilerden puan üreten küçük sinir ağlarıyla çözülebilir.

Karar iki parçaya ayrıldığında her parçanın doğruluğu ayrı sınanabilir. Talep sırası için doğru davranış baştan bellidir: daha acil, daha uzun bekleyen ve refakat gerektiren talep öne geçmelidir. Bu nedenle açık bir formül yeterlidir. Destekçinin kabul edip tamamlaması ise mesafe, saat, geçmiş ve iş yükünün birlikte etkilediği bir davranıştır. Bu etkiyi elle ağırlıklandırmak zordur; örneklerden öğrenmek daha uygundur.

Bu ayrım ön deneyle de desteklenmiştir. Talep sırasını da öğrenen bir ağ anlamlı kazanç sağlamamış, destekçi seçen ağ ise karşılanan talep oranını yükseltmiştir (3.6.7).

#### 1.1.2.2. TEKNİK FİZİBİLİTE

Uyum Ağı'nda 1.122 parametre bulunacaktır: 1.088 ağırlık ve 34 bias. Bu boyut ekran kartı gerektirmez. KDA-S ön modeli doğru matris sonucu vermiştir. Python ön denemesinde daha küçük olan 16-8-1 ağı bile sabit yöntemleri geçmiştir (3.6.7).

**Teknik fizibilitenin bileşenleri**

| Bileşen | Kanıt | Kalan belirsizlik |
|---|---|---|
| Çekirdek veri yapıları | Bilinen algoritmalardır, önceki tasarımda tanımlanmıştır | D-1 – D-3 kararlarının uygulanması |
| Assembly nöron yordamı | 100.000 rastgele denemede C++ ile aynı | Uygulamaya bağlanması |
| 8×8 sistolik dizi | Çevrim düzeyindeki ön model doğru | C++ sürümü ve görselleştirme |
| Uyum Ağı | Ön deneyde iki sabit yöntemi geçmiştir | C++ eğitim modülü ve büyütülen ağın kazancı |
| int8 hesabı | Örnek hesapta en fazla 0,003 olasılık farkı | Bütün doğrulama verisinde ölçüm |

#### 1.1.2.3. TEKNOLOJİK FİZİBİLİTE

C++17, MSVC x86 ve Git yeterlidir. Hazır yapay zeka kütüphanesi kullanılmayacaktır.

Hazır kütüphane kullanılmaması bilinçli bir tercihtir. Bir kütüphane geliştirmeyi hızlandırabilir, ancak matris çarpımını, eğitimi ve sayı gösterimini gizler. Bunlar dersin göstermesi beklenen konulardır. Ağın küçük olması, bu işlemlerin elle yazılmasını mümkün kılmaktadır.

#### 1.1.2.4. OPERASYONEL FİZİBİLİTE

Program tek bilgisayarda, internet bağlantısı olmadan çalışacaktır. Kullanıcının yapay zeka bilgisine ihtiyacı olmayacaktır.

Kullanıcı yalnızca ihtiyacını yazacak ve kendisine gelen teklifi cevaplayacaktır. Eğitim, ağırlık ve ölçek gibi kavramlar öğrenci ekranlarında görünmeyecek, donanım inceleme modunda yer alacaktır. Model kullanılamaz durumda olsa bile başlangıç ağırlıkları yükleneceğinden kullanıcıdan teknik bir işlem beklenmeyecektir.

#### 1.1.2.5. EKONOMİK FİZİBİLİTE

Ücretli araç, sunucu veya servis gerekmemektedir.

#### 1.1.2.6. YASAL FİZİBİLİTE

Ders sürümünde yalnızca sentetik veri kullanılacaktır. Gerçek kullanım için gereken koşullar 1.7'de açıklanmıştır.

#### 1.1.2.7. ETİK FİZİBİLİTE

Model hata yapabilir veya bazı öğrencileri kayırabilir. Bu nedenle 3.6.3'teki sınırlar uygulanacak, seçimin gerekçesi gösterilecek ve hiç kimse kendi onayı olmadan görevlendirilmeyecektir.

**Etik riskler ve denetlenme biçimleri**

| Risk | Nasıl ortaya çıkabilir? | Denetim |
|---|---|---|
| Aynı kişilere yüklenme | Ağ, güvenilir destekçiyi sürekli önerir | YZ-10 ve haftalık sınır |
| Yeni gönüllünün görünmez kalması | Geçmişi olmadığı için düşük puan alır | Nötr başlangıç oranı |
| Refakat talebinin geri kalması | Karşılanması daha zor olabilir | Refakat oranının ayrı raporlanması |
| Aşırı güven | Kullanıcı puanı kesin sonuç sanır | "Öneri" ifadesi ve gerekçe |
| Kısır döngü | Önerilmeyen kişi hakkında veri oluşmaz | Haftalık sınırın başka adaylara yer açması |

#### 1.1.2.8. ZAMAN FİZİBİLİTESİ

52 saatlik iş, 24 Ocak 2027'ye kadar planlanmıştır. Takvim sınırdadır; kesme sırası 2.5.1.1'de verilmiştir.

En büyük zaman belirsizliği C++ eğitim modülüdür. Bu iş Y1'e alınmış, arayüz sona bırakılmıştır. Böylece model çalışmazsa bu durum teslimden üç hafta önce görülecektir. Sistolik dizi modelden bağımsız olarak rastgele matrislerle sınanabildiği için eğitimdeki bir gecikme bu işi durdurmayacaktır.

#### 1.1.2.9. ÇEVRESEL FİZİBİLİTE

Yeni donanım alınmayacaktır. Küçük ağın eğitimi mevcut bilgisayarda yapılacaktır. Materyal paylaşımı yeniden kullanımı destekleyecektir.

#### 1.1.2.10. PAZAR (MARKET) FİZİBİLİTESİ

Proje ticari değildir. Hedef kitlesi kampüs öğrencileridir; gerçek talep düzeyi görüşme ve gözlemle anlaşılacaktır.

Benzer işlevler mesajlaşma grupları, ikinci el ilan uygulamaları ve kulüp listeleri tarafından kısmen karşılanmaktadır. Projenin farkı ücretsiz dayanışmaya odaklanması, uygunluğu denetlemesi ve sonucu öğrenmek için kullanmasıdır. Yaygın kullanım için yeterli sayıda destekçinin katılması gerekir. Destekçi azsa hiçbir sıralama yöntemi talepleri karşılayamaz.

### 1.1.3. MEVCUT SİSTEMİN ADIMLARI

#### 1.1.3.1. HAZIRLIK

Öğrenci ihtiyacını serbest mesajla gruba yazar. Aciliyet, bina ve uygun saat çoğu zaman standart biçimde belirtilmez.

Hazırlık aşamasında bilgi eksikliği sonraki adımlara taşınır. "Fizik notu olan var mı?" biçimindeki bir mesajda dönem, son tarih ve buluşma yeri bulunmaz. Yanıt vermek isteyen kişi önce bu bilgileri sormak zorunda kalır. Yeni sistemde bu alanlar talep açılırken istenecektir.

#### 1.1.3.2. YERLEŞTİRME

Mesajı gören bir gönüllü yanıt verir. Uygunluk, uzaklık ve sınav çakışması yazışarak öğrenilir.

Yerleştirmede ilk yanıt veren kişi çoğu zaman seçilir. Bu kişi en uygun kişi olmayabilir. Ayrıca iki kişi aynı anda yanıt verdiğinde hangisinin görevi üstlendiği belirsiz kalır. Yeni sistemde talebin tek bir durumu olacak ve eşleşme yalnızca yardım edecek kişinin kabulüyle oluşacaktır.

#### 1.1.3.3. DEĞERLENDİRME

Sonuç kaydedilmez. Bu yüzden hangi eşleşmelerin başarılı olduğu öğrenilemez. Yeni sistemin geri bildirim döngüsü bu boşluğu dolduracaktır.

Değerlendirme aşamasının bulunmaması iki sonuç doğurur: tamamlanmayan yardımların nedeni bilinmez ve güvenilir destekçiler görünmez kalır. Yeni sistem her eşleşme için kabul, ret veya tamamlanma sonucunu kaydedecektir. Bu kayıt cezalandırma amacıyla kullanılmayacak, kullanıcılara kişi sıralaması olarak gösterilmeyecektir.

### 1.1.4. GİRDİ VE ÇIKTILARIN BELİRLENMESİ

| Girdi | İşlem | Çıktı |
|---|---|---|
| Talep ve profil bilgileri | Assembly ile paketleme | 32 bitlik paket |
| Bina ve yol bilgileri | Dijkstra | Rota ve mesafe |
| Aciliyet, bekleme, refakat, binalar | `OncelikPuani_ASM` | Öncelik puanı ve Max-Heap sırası |
| Yardım cümlesi | Anlam Ağı | Kategori, aciliyet, bina |
| 32 öznitelik | Boole kapısı ve Uyum Ağı | Teklif gönderilecek kişi ve sıradaki iki aday |
| Öğrencinin profili ve açık talepler | Uyum Ağı | Öğrenciye uygun işlerin sıralı listesi |
| Kabul, ret, tamamlanma | Geçmiş girdileri ve yeniden eğitim | Güncel kişi puanı, yeni ağırlık sürümü |

#### 1.1.4.1. İNSAN İŞGÜCÜ

Analiz, geliştirme, eğitim, test ve teslim tek öğrenci tarafından yürütülecektir.

#### 1.1.4.2. MALZEME

Windows bilgisayar, Visual Studio Community ve Git kullanılacaktır.

#### 1.1.4.3. FİNANSAL

Finansal girdi ve gelir bulunmamaktadır.

### 1.1.5. MALİYETLERİN BELİRLENMESİ

#### 1.1.5.1. PARA

Ek harcama 0 TL olarak planlanmıştır. Mevcut bilgisayar, elektrik ve internet giderleri hesaba katılmamıştır.

#### 1.1.5.2. ZAMAN

Toplam 52 saat öngörülmüştür. Dağılım 2.5.1.1'dedir.

Zaman maliyetinin yaklaşık üçte ikisi yapay zeka ve KDA-S işlerine ayrılmıştır. Çekirdek kararları (D-1 – D-3) 4 saat, arayüz ve kabul testleri 8 saattir. Görev düzeyindeki dağılım 2.5.1.1'deki iş kırılımında verilmiştir.

#### 1.1.5.3. İNSAN

Maliyetin tamamı geliştiricinin emeğidir. Final haftası bu emeği sınırlayan ana etkendir.

### 1.1.6. MEVCUT SİSTEMİN UYGUNLUĞU

##### 1.1.6.1. TEKNİK UYGUNLUK DEĞERLENDİRMESİ

İletişim için yeterli; sıralama, eşleştirme ve rota için yetersiz.

##### 1.1.6.2. GÜVENLİK UYGUNLUĞU

Telefon numarası ve kişisel ihtiyaçlar grup üyelerine görünür.

##### 1.1.6.3. İŞ SÜREÇLERİ UYGUNLUĞU

Talebin açık, kabul edilmiş veya tamamlanmış olduğu izlenmez.

##### 1.1.6.4. STRATEJİK UYGUNLUK

Geçmiş sonuç tutulmadığı için süreç kendini geliştiremez.

## 1.2. PROBLEMLERİN VE İYİLEŞMELERİN BELİRLENMESİ

| Kod | Problem | Getirilecek iyileştirme |
|---|---|---|
| P-1 | Mesajlaşma gruplarında talepler kaybolmaktadır. | Her talep paketlenecek ve sonuçlanana kadar öncelik kuyruğunda kalacaktır. |
| P-2 | Mesajlaşma gruplarında acil ve refakat gerektiren talepler diğerlerinden ayrışmamaktadır. | Talepler Assembly öncelik puanıyla Max-Heap'te sıralanacaktır. |
| P-3 | Boole kuralı yalnızca "uygun" veya "uygun değil" der, uygun adayları sıralayamaz. | Uyum Ağı, uygun adayları başarı olasılığına göre sıralayacaktır. |
| P-4 | Bina kodlarının farkı gerçek mesafeyi göstermez. Kodları yakın iki bina kampüste uzak olabilir. | Destekçi seçiminde yapay zekaya Dijkstra ile bulunan gerçek yol mesafesi verilecektir. |
| P-5 | Sabit kurallar, geçmişteki ret ve tamamlanmama sonuçlarından ders çıkarmaz. | Sonuçlar geri bildirim olarak saklanacak ve ağ yeniden eğitilecektir. |

### 1.2.1. İŞLEVSELLİK

##### 1.2.1.1. İNSAN BAĞIMLILIĞI

**Mevcut problem:** Eşleşme, mesajı o an gören kişiye bağlıdır.

**Planlanan iyileştirme:** Sistem uygun adayları kendisi bulacaktır.

Sistem uygun kişiyi kendisi seçip teklif gönderecek, böylece arama yükünü kaldıracaktır. Yardım etme kararı kişide kalacaktır. Başarı, bir talebin elle arama yapılmadan uygun bir kişiye ulaşmasıyla ölçülecektir.

##### 1.2.1.2. VERİ KONTROLLERİ

**Mevcut problem:** Eksik bilgiyle talep açılabilir.

**Planlanan iyileştirme:** Alanlar, paketlenmeden önce denetlenecektir.

Kategori 0–5, aciliyet 1–15 ve bina tanımlı düğümlerden biri olmalıdır. Bu alanlar cümleden çıkarılacak, arayüzde yalnızca geçerli değerler arasında değiştirilebilecektir. Dosyadan yüklemede geçersiz satır düzeltilmeyecek; satır numarası ve hatalı alan bildirilecektir.

##### 1.2.1.3. DİNAMİKLİK

**Mevcut problem:** Kurallar değişen davranışa uyum sağlamaz.

**Planlanan iyileştirme:** Ağ, kişi ve kampüs geçmişini her öneride okuyacaktır. En az 32 yeni sonuç biriktiğinde ağırlıklar da yeniden eğitilebilecektir.

Ağırlıkların her sonuçtan hemen sonra değiştirilmemesi önemlidir. Tek bir ret rastlantı olabilir. 32 sonuçluk grup ve ayrı doğrulama verisi, rastlantısal değişimlerin modele geçmesini azaltacaktır.

##### 1.2.1.4. GÜVENİLİRLİK

**Mevcut problem:** Talep unutulabilir.

**Planlanan iyileştirme:** Talep, sonuçlanana kadar kuyrukta kalacaktır.

Kuyruktaki her talep AÇIK, ÖNERİLDİ, EŞLEŞTİ veya TAMAM durumlarından birinde bulunacaktır. Durum geçişleri 3.2.2'de tanımlanmıştır; tanımsız geçiş reddedilecektir.

### 1.2.2. TEKNİK VE İNSAN İŞGÜCÜ

##### 1.2.2.1. MALZEME VE TEÇHİZAT

**Mevcut problem:** Ekipmanın kimde olduğu izlenmez.

**Planlanan iyileştirme:** Her ekipman isteği ayrı bir talep olarak izlenecektir.

Ekipmanı kimin istediği ve kimin sağladığı eşleşme kaydında görünecektir. Bir talep aynı anda tek kişiyle eşleşebildiğinden aynı istek iki kişiye söz verilmeyecektir. Karşılanmayı bekleyen talepler ayrıca bir FIFO sırasında tutulacak, sıranın uzunluğu konsol menüsünde gösterilecektir.

##### 1.2.2.2. VERİ

**Mevcut problem:** Geçmiş sonuçlar tutulmaz.

**Planlanan iyileştirme:** Geri bildirimler `.bin` dosyasında saklanacaktır.

Geri bildirimle birlikte öneri anındaki 32 öznitelik de saklanacaktır. Destekçinin oranları sonradan değiştiğinden, eğitimde güncel değerler kullanılırsa model geçmişte bilinmeyen bir bilgiyi görmüş olur. Öneri anındaki değerleri saklamak bu hatayı önler.

##### 1.2.2.3. İNSAN

**Mevcut problem:** Yük aynı gönüllülerde toplanabilir.

**Planlanan iyileştirme:** Aktif görev ve haftalık sınır uygulanacak, yapay zeka işi uygun kişiler arasında dağıtacaktır.

Ön deneyde sınır konmadığında işlerin %89'u destekçilerin %10'unda toplanmıştır. Haftalık 2 görev sınırıyla bu pay %55'e inmiştir (3.6.7).

##### 1.2.2.4. MEKÂN

**Mevcut problem:** Bina uzaklığı ve engeller hesaba katılmaz.

**Planlanan iyileştirme:** Dijkstra ve engelsiz rota kullanılacaktır.

Mesafe metre cinsinden yol uzunluğudur. Kuş uçuşu uzaklık ve bina kodu farkı öneri puanında kullanılmayacaktır.

##### 1.2.2.5. EĞİTİM VE BİLGİ DÜZEYİ

**Mevcut problem:** Kullanıcı yapay zeka puanını yorumlayamayabilir.

**Planlanan iyileştirme:** Öneri kısa ve anlaşılır gerekçelerle gösterilecektir.

Gerekçe, "180 m uzakta, 4 ortak saat, geçmiş kabul oranı yüksek" gibi ölçülebilir bilgilerden oluşacaktır. Ağın iç hesabı neden-sonuç açıklaması gibi gösterilmeyecektir.

### 1.2.3. MALİYET VE ZAMAN

##### 1.2.3.1. GİDERLER VE GELİRLER

**Mevcut problem:** Materyaller gereksiz yere yeniden alınabilir.

**Planlanan iyileştirme:** Ücretsiz paylaşım kolaylaşacaktır.

##### 1.2.3.2. ZAMAN

**Mevcut problem:** Uygun kişi yazışarak aranır.

**Planlanan iyileştirme:** Uygun kişi tek işlemde seçilecek ve teklif kendiliğinden gönderilecektir.

Sistem arama süresini kısaltır, yardımın kendisini hızlandırmaz. Bu nedenle öneri süresi ile talebin karşılanma süresi ayrı ölçülecektir.

##### 1.2.3.3. VERİMLİLİK

**Mevcut problem:** Aynı talep defalarca yazılır.

**Planlanan iyileştirme:** Tek kayıt, sonuçlanana kadar izlenecektir.

##### 1.2.3.4. GERİ DÖNÜŞ SÜRESİ

**Mevcut problem:** Yanıt süresi bilinmez.

**Planlanan iyileştirme:** Talebin açılış ve sonuçlanma zamanı izlenecektir.

Talebin açılış günü ve kişinin son kabul günleri kayıtta tutulacak; teklif, kabul, ret ve tamamlanma anları günlüğe yazılacaktır. Böylece gecikmenin aday bulunamamasından mı, retlerden mi kaynaklandığı ayrılabilecektir.

## 1.3. PROJE KAPSAMI VE SINIRLARININ BELİRLENMESİ

### 1.3.1. KAPSAM TANIMI

- **Bileşen A, çekirdek sistem:** Bellek içi veri yapıları, x86 `__asm` modülleri, L1 ön bellek, uygulama düzeyi 5 aşamalı boru hattı, kontrol birimi ve `.bin` kalıcılığı.
- **Bileşen B, KDA-S:** 8×8 sistolik dizinin çevrim düzeyinde yazılım benzetimi, iş tanımlayıcısı, denetleyici ve veri akımı görünümü.
- **Bileşen C, yapay zeka:** Uyum Ağı, Anlam Ağı, kendiliğinden eşleştirme, eğitim modülü, geri bildirim döngüsü ve öğrenci davranışı simülatörü.
- **Bileşen D, karşılaştırma:** KDA-32 RISC benzetimi. Karar zincirinde yer almayacak, RISC ve boru hattı konusunu göstermek ve kıyas yapmak için kullanılacaktır.
- **Arayüz:** Konsol menüsü ve Win32 grafik arayüzü. Grafik arayüzde öğrenci bölümü (Yardım İste, Hesabım, Talepler, Tamamlanan Talepler, Kampüs Rotası) ve F9 ile açılan donanım inceleme bölümü bulunacaktır.

**Bileşenlerin teslim çıktıları**

| Bileşen | Çıktı | Tamamlandığını gösteren kanıt |
|---|---|---|
| A | Çekirdek sistem ve destekçi seçen eşleştirme | T-01 – T-13, T-17, T-18, T-21, T-22 |
| B | KDA-S benzetimi ve çevrim görünümü | YZ-1 |
| C | Simülatör, eğitim, cümle anlama, eşleştirme ve geri bildirim | YZ-2 – YZ-12 |
| D | KDA-32 karşılaştırma tablosu | T-14 – T-16 |

### 1.3.2. DIŞLAMA (SCOPE-EXCLUSİON) KRİTERLERİ

- SQL/NoSQL veri tabanı, sunucu, web ve mobil uygulama.
- Hazır yapay zeka kütüphaneleri, dış yapay zeka servisleri ve büyük dil modelleri.
- Serbest sohbet ve metin üretme. Sistem yalnızca yardım isteyen kısa cümleleri sınıflandıracaktır.
- FPGA/Verilog sentezi. KDA-S yalnızca yazılım benzetimi olacaktır.
- Gerçek öğrenci verisi.

Dışlanan özelliklerin her biri ayrı bir uzmanlık ve doğrulama gerektirir. Cümle anlama kapsamdadır, ancak grup yazışmaları kullanılmayacağı için Türkçe eğitim cümleleri üretilecektir. Bu sınır arayüzde ve raporda belirtilecek, başarı ayrı hazırlanmış cümlelerle ölçülecektir.

### 1.3.3. VARSAYIMLAR VE KISITLAR

| Kod | Kısıt veya varsayım |
|---|---|
| K-1 | `__asm` yalnızca 32 bit (Win32) hedefte derlenir. |
| K-2 | Çekirdek veri yapılarında STL kapsayıcıları kullanılmayacaktır. |
| K-3 | Proje tek kişiyle ve ticari bütçe olmadan yürütülecektir. Bitiş tarihi 24 Ocak 2027'dir. |
| K-4 | Eğitim verisi sentetiktir. Sonuçlar gerçek kampüs başarımı olarak yorumlanmayacaktır. |
| V-1 | Davranış simülatöründeki kurallar öncelik formülünden bağımsız yazılacaktır. Aksi hâlde ağ yalnızca formülü ezberler. |

K-4 projenin en önemli sınırıdır. Simülatör bir öğrencinin nasıl davranması gerektiğini değil, nasıl davranabileceğine ilişkin bir varsayımı temsil eder. Bu varsayımların değişmesi hâlinde sonucun ne kadar değiştiği 3.6.11'de ölçülmüştür.

## 1.4. KAYNAK VE ZAMAN PLANLAMASI

### 1.4.1. İNSAN KAYNAKLARI PLANLAMASI

| Rol (tek kişi) | Ana dönem | Saat |
|---|---|---|
| Sistem analisti | Y0 | 4 |
| Çekirdek kod geliştiricisi | Y0 | 4 |
| Simülatör ve model geliştirici | Y1 | 11 |
| KDA-S mimari tasarımcısı | Y2 | 11 |
| Bütünleştirme geliştiricisi | Y3 | 11 |
| Arayüz ve test sorumlusu | Y4 | 8 |
| Raporlama ve teslim | Y5 | 3 |
| **Toplam** | | **52** |

Aynı kişi hem geliştirici hem test sorumlusu olduğundan kendi hatasını görmeme riski vardır. Bunu azaltmak için beklenen sonuçlar kod yazılmadan önce belirlenecek, Assembly ve KDA-S çıktıları bağımsız yazılmış C++ hesabıyla karşılaştırılacaktır.

### 1.4.2. MALZEME VE EKİPMAN PLANLAMASI

| Kaynak | Kullanım | Durum |
|---|---|---|
| Windows bilgisayar | Geliştirme, eğitim ve test | Mevcut |
| Visual Studio, MSVC x86 | Derleme | Mevcut |
| Git | Kod ve model sürümleri | Kullanılacak |
| Yedek disk veya özel uzak depo | Yedekleme | Y0'da belirlenecek |

### 1.4.3. ZAMAN ÇİZELGESİ (TAKVİM) OLUŞTURMA

```text
Aralık/Ocak   24-27  28-03  04-10  11-17  18-21  22-24
Y0 Analiz     ████
Y1 Model             ████◆
Y2 KDA-S                    ████
Y3 Bağlama                         ████
Y4 Test                                   ████
Y5 Teslim                                        ████
◆ Karar kapısı: ağ sabit yöntemleri geçiyor mu?
```

Ayrıntılı işler ve bitiş ölçütleri 2.5.1.1'dedir.

## 1.5. KALİTE VE PERFORMANS KRİTERLERİNİN BELİRLENMESİ

Aşağıdaki değerler hedeftir, ölçülmüş sonuç değildir.

### 1.5.1. KALİTE KRİTERLERİ

Kalite üç düzeyde ele alınacaktır. **Kesin doğruluk** bit düzeyinde eşitlik ister; Assembly, KDA-S ve dosya kaydı bu gruptadır. **İstatistiksel başarı** çok sayıda denemenin ortalamasıyla ölçülür; Uyum Ağı bu gruptadır. **Kullanım kalitesi** ise deneme kullanıcılarının görevleri tamamlayabilmesiyle değerlendirilir. Bu üç grubun ölçütleri birbirinin yerine kullanılmayacaktır.

#### 1.5.1.1. İŞLEVSEL KALİTE

| Ölçüt | Hedef | Doğrulama |
|---|---|---|
| Assembly ve C++ sonuçları | Tüm testlerde eşit | T-01 – T-03 |
| KDA-S ve C++ int32 çıktıları | Tüm testlerde eşit | YZ-1 |
| Uyum Ağı'nın ilk önerisi | İki sabit yöntemden daha başarılı | YZ-2 |
| Zamanında karşılanan talep | Uyum Ağı ile en yakın yönteminden daha yüksek | YZ-6 |
| İş yükü | En yoğun %10 destekçinin payı en fazla %60 | YZ-10 |
| int8 dönüşümünün etkisi | İlk öneri başarısında en fazla 2 puan kayıp | Dönüşüm öncesi/sonrası ölçüm |

#### 1.5.1.2. KULLANILABİLİRLİK

- Talep tek cümleyle açılacaktır (NG-09).
- Eşleştirme için kullanıcının bir düğmeye basması gerekmeyecektir (FG-21).
- Öğrenci, kendisini ilgilendiren her şeyi tek ekranda, Hesabım'da bulacaktır (FG-23).
- Öneriler, onları etkileyen temel bilgilerle birlikte gösterilecektir (FG-08).
- Hatalı girişte hangi alanın düzeltileceği belirtilecektir.
- Yapay zeka önerisi olduğu ekranda açıkça yazacaktır.

#### 1.5.1.3. GÜVENİLİRLİK

- Bozuk dosya bellekteki veriyi değiştirmeyecektir (NG-05).
- Ağırlıklar okunamazsa başlangıç ağırlıkları yüklenecektir (NG-06).
- Daha kötü sonuç veren model kullanılmayacaktır (YZ-7).
- 32 aday 1 saniyeden kısa sürede puanlanıp gösterilecektir (NG-04).

## 1.6. RİSK VE GÜVENLİK PLANLAMASI

### 1.6.1. RİSK TESPİTİ VE DEĞERLENDİRMESİ

#### 1.6.1.1. RİSK LİSTESİ OLUŞTURMA

| Kod | Risk | Tür | O | E | Skor | Seviye |
|---|---|---|---|---|---|---|
| R-1 | C++ sürümünde ağın sabit yöntemleri geçememesi | Model | 2 | 5 | 10 | Yüksek |
| R-2 | Final haftasında sürenin azalması | Takvim | 4 | 4 | 16 | Kritik |
| R-3 | Simülatörün formülü tekrar etmesi | Veri | 3 | 5 | 15 | Kritik |
| R-4 | int8 dönüşümünün başarıyı düşürmesi | Model | 2 | 3 | 6 | Orta |
| R-5 | Tasarım değişikliğinin onaylanmaması | Akademik | 2 | 4 | 8 | Orta |
| R-6 | Modelin bazı destekçilere sürekli yüklenmesi | Etik | 4 | 3 | 12 | Yüksek |
| R-7 | Yeni kodun mevcut işlevleri bozması | Teknik | 2 | 4 | 8 | Orta |
| R-8 | `.bin` dosyasının bozulması | Veri | 2 | 4 | 8 | Orta |
| R-9 | Kaynak kodun kaybolması | Donanım | 2 | 5 | 10 | Yüksek |
| R-10 | Yanlışlıkla x64 hedefinde derleme | Ortam | 2 | 3 | 6 | Orta |

Seviyeler: 15–25 kritik, 10–14 yüksek, 5–9 orta, 1–4 düşük.

#### 1.6.1.2. OLASILIK X ETKİ ANALİZİ (RİSK MATRİSİ)

| Olasılık \ Etki | 1 | 2 | 3 | 4 | 5 |
|---|---|---|---|---|---|
| **5** | | | | | |
| **4** | | | R-6 | R-2 | |
| **3** | | | | | R-3 |
| **2** | | | R-4, R-10 | R-5, R-7, R-8 | R-1, R-9 |
| **1** | | | | | |

#### 1.6.1.3. KRİTİK RİSKLERİN BELİRLENMESİ

- **R-2:** Tek kişilik projede yedek iş gücü yoktur.
- **R-3:** Gerçekleşirse yüksek başarı oranı bile anlamsız olur; bu nedenle C++ eğitiminden önce denetlenecektir.

R-1, Python ön denemesindeki olumlu sonuç nedeniyle yüksek düzeye indirilmiştir. Projenin yapay zeka iddiası bu sonuca bağlı olduğundan izlenmeye devam edecektir.

### 1.6.2. RİSK AZALTMA VE ÖNLEYİCİ TEDBİRLER

#### 1.6.2.1. PROAKTİF ÖNLEMLER

- Model, arayüzden önce denenecektir.
- Simülatör kuralları eğitimden önce yazılıp sabitlenecektir.
- Önceki testler her yinelemede çalıştırılacaktır.
- Kod her çalışma günü yedeklenecektir.
- x64 derlemesi, kaynak koda konacak platform denetimiyle durdurulacaktır.

**Risklerin erken belirtileri ve ilk tepkiler**

| Kod | Erken belirti | İlk tepki |
|---|---|---|
| R-1 | Doğrulama hatası düşmüyor veya doğrusal modelden kötü | Gradyan denetimi ve Python sonucuyla karşılaştırma |
| R-2 | Haftalık çalışma 8 saatin altında | FG-18 ve FG-16'nın ertelenmesi |
| R-3 | Ağın sıralaması tek bir sabit yöntemle hemen hemen aynı | Davranış kurallarının ve etiketlerin incelenmesi |
| R-4 | int8 ile kayan nokta sıralaması sık değişiyor | Nöron bazında ölçek |
| R-5 | O-1 – O-3 yanıtının Y1 sonuna kadar gelmemesi | Öğretim üyesiyle yüz yüze görüşme |
| R-6 | Yük payı %60'a yaklaşıyor | Haftalık sınırın 1'e indirilmesi |
| R-7 | Önceki testlerden biri başarısız | Son değişikliğin geri alınması |
| R-8 | Sağlama toplamı uyuşmuyor | Son sağlam yedeğin açılması |
| R-9 | Gün sonunda yedeklenmemiş değişiklik | Commit ve uzak kopya |
| R-10 | `_M_IX86` derleme hatası | Hedefin Win32 yapılması |

#### 1.6.2.2. ALTERNATİF PLANLAR

| Durum | Uygulanacak plan |
|---|---|
| Model sabit yöntemleri geçemez | Girdiler ve eğitim ayarları incelenir; ikinci sonuç olduğu gibi raporlanır. |
| Süre azalır | 2.5.1.1'deki sırayla isteğe bağlı işler kesilir. |
| Tasarım onaylanmaz | 2.2.2'deki karşılıklar uygulanır. |
| int8 kaybı 2 puanı aşar | Ölçekler katman yerine nöron bazında belirlenir. |
| Kayıt dosyası bozulur | Son sağlam yedek yüklenir. |

Alternatif plana geçiş, işin tamamen başarısız olması beklenmeden yapılacaktır. Bir sorun 2 saat içinde küçültülemezse önce daha basit bir çalışan sürüm hazırlanacaktır. Örneğin yeniden eğitim gecikirse sistem sabit ağırlıklarla çalışmaya devam edecek, geri bildirimler yine kaydedilecektir.

#### 1.6.2.3. SORUMLULUK VE İZLEME MEKANİZMALARI

Riskleri geliştirici izleyecektir. Her yineleme sonunda skorlar güncellenecek, kritik risklerdeki değişiklik kayda geçirilecektir.

### 1.6.3. BİLGİ GÜVENLİĞİ ve SİBER GÜVENLİK

| Tehdit | Önlem |
|---|---|
| Dizi sınırının aşılması | KDA-S, ön bellek ve graf erişimlerinde sınır denetimi |
| Hatalı iş tanımlayıcısı | Ağ, katman ve boyut alanlarının çalıştırmadan önce denetlenmesi |
| Bozuk veya değiştirilmiş dosya | İmza, sürüm, boyut ve sağlama toplamı denetimi |
| Sahte geri bildirimle modelin yönlendirilmesi | Geri bildirimin yalnızca gerçekleşmiş eşleşmeden kabul edilmesi ve aday modelin ayrı veride sınanması |
| Kişisel bilginin günlüğe yazılması | Günlükte yalnızca işlem kodu ve sentetik numara tutulması |

Sağlama toplamı kazara bozulmayı yakalar, bilinçli değişikliğe karşı tek başına koruma sağlamaz. Gerçek kullanımda kimlik doğrulama, şifreleme ve erişim yetkileri ayrıca gerekecektir.

**Veri envanteri**

| Veri | Amaç | Saklama | Diğer öğrencilere gösterilir mi? |
|---|---|---|---|
| Öğrenci numarası (sentetik) | Kayıtları eşlemek | `.bin` | Evet; talep listesinde isteyenin ve teklif gönderilen kişinin numarası görünür |
| Bina ve boş saatler | Mesafe ve uygunluk | `.bin` | Yalnızca ortak saat ve buluşma yeri |
| Yetkinlik kategorileri | Uygun aday bulmak | `.bin` | Hayır |
| Kabul ve tamamlama sayıları | Uyum puanı | `.bin` | Hayır; yalnızca donanım inceleme modunda görünür |
| Refakat bayrağı | Öncelik ve engelsiz rota | `.bin` | Talebin türü olarak görünür; tanı veya açıklama tutulmaz |
| Model ağırlıkları | Öneri | `.bin` | Hayır |

## 1.7. YASAL, DÜZENLEYİCİ VE STANDART GEREKSİNİMLERİN İNCELENMESİ

Bu bölüm tasarım amaçlı bir ön değerlendirmedir, hukuki görüş yerine geçmez.

### 1.7.1. MEVZUAT VE DÜZENLEYİCİ GEREKSİNİMLER

#### 1.7.1.1. ULUSAL VE ULUSLAR ARASI KANUNLAR

| Düzenleme | Projeyle ilişkisi | Tasarımdaki karşılığı |
|---|---|---|
| 6698 sayılı KVKK | Gerçek öğrenci verisi kullanılırsa uygulanır. Sağlık verisi özel niteliklidir. | Sentetik veri, en az veri, sağlık bilgisi tutmama |
| KVKK madde 11 | Kişi, yalnızca otomatik analizle aleyhine çıkan sonuca itiraz edebilir. | Gerekçe gösterme ve destekçinin teklifi reddedebilmesi |
| AB GDPR | AB'deki kişilerin verisi işlenirse gündeme gelebilir. | Ders sürümünde kapsam dışı |
| 5378 sayılı Engelliler Hakkında Kanun | Erişilebilirlik ve ayrımcılık yasağı | Engelsiz rota ve formüldeki refakat önceliği |
| 5846 sayılı Fikir ve Sanat Eserleri Kanunu | Not ve kitap paylaşımı telif hakkı doğurabilir. | Dosya barındırmama, yalnızca fiziksel paylaşımı eşleştirme |

Refakat bayrağı tanı içermese de kişinin sağlık durumu hakkında çıkarıma yol açabilir. Herkes iş üstlenebildiği için ders sürümünde bu talepler de sentetik numarayla listede görünecektir. Gerçek kullanımda numara gizlenecek ve bu alan için ayrıca hukuki değerlendirme yapılacaktır.

**Teknik standartlar:** ISO/IEC 14882:2017 (C++17), ISO/IEC 25010 (yazılım kalitesi) ve ISO/IEC/IEEE 29148 (gereksinimler) başvuru kaynağı olarak kullanılacaktır.

**Gerçek kullanıma geçilmeden önce tamamlanması gerekenler**

| Adım | Açıklama |
|---|---|
| Veri sorumlusunun belirlenmesi | Üniversite birimi ve sorumlulukları yazılı hâle getirilecektir |
| Aydınlatma metni | Hangi verinin neden işlendiği açık dille anlatılacaktır |
| Hukuki dayanak | Her veri türü için hukuk birimiyle belirlenecektir |
| Saklama ve silme süresi | Dönem sonunda silinecek ve özetlenecek kayıtlar ayrılacaktır |
| İtiraz yolu | Öğrenci, önerilerle ilgili insan incelemesi isteyebilecektir |
| Güvenlik | Kimlik doğrulama, yetki ve şifreleme eklenecektir |

#### 1.7.1.2. LİSANS VE TELİF HAKLARI

- Visual Studio Community, bireysel ve akademik kullanım koşullarına göre kullanılacaktır.
- Git açık kaynaktır (GPLv2).
- Hazır yapay zeka modeli, kütüphanesi veya veri kümesi kullanılmayacaktır.
- Yararlanılan kaynaklar raporda gösterilecektir.
- Bu analizin hazırlanmasında yapay zeka araçlarından yararlanılmıştır. Kodlama ve testte Claude Code ve Antigravity kullanılacaktır. Bu kullanım, dersin kurallarına göre beyan edilecektir.

#### 1.7.1.3. DENETİM VE RAPORLAMA ZORUNLULUKLARI

| Kanıt | İçerik |
|---|---|
| Git geçmişi | Kod ve belge değişiklikleri |
| Test çıktıları | T-01 – T-22 ve YZ-1 – YZ-12 |
| Model kaydı | `.bin` dosyasında sürüm ve tohum; eğitim ayarları ve başarı değerleri ölçüm çıktılarında |
| Karşılaştırma tablosu | Sabit yöntemler ile ağın aynı verideki sonuçları |
| Başarısız denemeler | Ulaşılamayan hedefler ve nedenleri |

## 2. ÇÖZÜMLEME

Bu bölümde sistemin hedefleri, sağlayacağı kazanımlar, karşılaması gereken gereksinimler ve önceki çözümlerden farkları tanımlanacaktır. Her gereksinim bir kabul ölçütüne bağlanacaktır.

### 2.1. HEDEFLERİN BELİRLENMESİ

| Kod | Hedef | Çözdüğü problem |
|---|---|---|
| H-1 | Her dayanışma talebini sonuçlanana kadar izlemek | P-1 |
| H-2 | Acil ve refakat gerektiren talepleri öne almak | P-2 |
| H-3 | Yazılan ihtiyacı anlamak ve talebi kabul edip tamamlama olasılığı en yüksek destekçiyle kendiliğinden eşleştirmek | P-3, P-4 |
| H-4 | Kararları geçmiş sonuçlardan öğrenerek iyileştirmek | P-5 |
| H-5 | Sinir ağı hesaplarını KDA-S sistolik dizisinde yürütmek ve çevrim düzeyinde göstermek | – |
| H-6 | MYM203 ve MYM205 konularını tek çalışan sistemde karşılamak | – |

Hedefler iki gruba ayrılır. H-1 – H-4 kullanıcının göreceği sonuçları, H-5 ve H-6 dersin teknik kazanımlarını tanımlar. Teknik hedeflerin karşılanması tek başına yeterli değildir. Örneğin sistolik dizi doğru çalışsa bile öneriler rastgele seçimden iyi değilse H-3 karşılanmamış sayılacaktır.

#### 2.1.1.1. KAZANIMLAR

- **Öğrenciler için:** Talepler kaybolmayacak, uygun destekçi elle aranmayacak, engelsiz rota otomatik bulunacaktır.
- **MYM203 için:** Heap, hash, ağaç, liste, kuyruk, yığın ve graf yapıları yapay zekanın veri kaynağı olarak birlikte çalışacaktır.
- **MYM205 için:** Çarp-topla birimi, yazmaçlar, durum makinesi ve paralel veri akışı KDA-S üzerinde gözlemlenecektir.
- **Yapay zeka için:** Eğitim, int8'e dönüştürme, çıkarım ve geri bildirim adımları hazır kütüphane olmadan gerçekleştirilecektir.
- **Mimari karşılaştırma için:** Aynı matris işi CISC (x86), RISC (KDA-32) ve sistolik dizi (KDA-S) yaklaşımlarıyla incelenecektir.

#### 2.1.1.2. İŞLEVSEL GEREKSİNİMLER

Öncelik: **Z** zorunlu, **Ö** önemli, **E** zaman kalırsa eklenecek.

| Kod | Gereksinim | Öncelik | Hedef |
|---|---|---|---|
| FG-01 | Kullanıcı öğrenci profili ekleyebilecek ve güncelleyebilecektir. | Z | H-1 |
| FG-02 | Kullanıcı kategori, aciliyet ve bina bilgisiyle talep açabilecektir; bilgiler cümleden çıkarılacak, düzeltilebilecektir. | Z | H-1 |
| FG-03 | Talep ve profiller Assembly ile 32 bitlik pakete dönüştürülecektir. | Z | H-6 |
| FG-04 | Her açık talebin öncelik puanı `OncelikPuani_ASM` ile hesaplanacaktır. | Z | H-2 |
| FG-05 | Açık talepler öncelik puanına, eşitlikte açılış sırasına göre Max-Heap'te sıralanacaktır. | Z | H-2 |
| FG-06 | Boole kapısından geçmeyen destekçiler aday listesine alınmayacaktır. | Z | H-3 |
| FG-07 | Uyum Ağı adayları yığın hâlinde puanlayacak, birinci adaya teklif gidecek ve sıradaki iki aday gösterilecektir. | Z | H-3 |
| FG-08 | Her önerinin yanında onu etkileyen temel bilgiler (mesafe, ortak saat, kabul oranı) gösterilecektir. | Z | H-3 |
| FG-09 | Buluşma için en kısa rota, gerekiyorsa engelsiz rota hesaplanacaktır. | Z | H-3 |
| FG-10 | Önerinin kabul, ret veya tamamlanma sonucu kaydedilecektir. | Z | H-4 |
| FG-11 | En az 32 yeni sonuç biriktiğinde kullanıcı aday model eğitebilecek, aday yalnızca 3.6.2'deki iki kabul koşulunu sağlarsa kullanılacaktır. | Z | H-4 |
| FG-12 | Kullanıcı bir önceki model sürümüne dönebilecektir. | Ö | H-4 |
| FG-13 | Son talep veya eşleştirme geri alınabilecek, ona bağlı geri bildirim de silinecektir. | Z | H-1 |
| FG-14 | Profiller, talepler, geri bildirimler ve model ağırlıkları `.bin` dosyasında saklanacaktır. | Z | H-1, H-4 |
| FG-15 | KDA-S'nin çalışması çevrim çevrim izlenebilecektir. | Z | H-5 |
| FG-16 | Aynı küçük matris işi KDA-S'de ve KDA-32'de (kaydır-topla yordamıyla) çevrim sayısıyla karşılaştırılacaktır. | Ö | H-5 |
| FG-17 | Dairesel kuyruk bekleme sırasını tutacak, konsol istatistiklerinde yalnız uzunluğu gösterilecektir; başa sarma T-07 ile sınanacaktır. Öğrenci arayüzünde yer almayacaktır; işi yapay zeka dağıtacaktır. Dairesel liste yazılıp T-08 ile sınanacak, ana akışta kullanılmayacaktır. | Ö | H-6 |
| FG-18 | Eğitim hatasının değişimi grafik arayüzde gösterilecektir. | E | H-4 |
| FG-19 | Öğrenci ve talepler, kullanıcının seçtiği CSV dosyalarından toplu yüklenebilecek; `ornek_veri` klasöründeki dosyalar açılışta kendiliğinden eklenecektir. | Ö | H-1 |
| FG-20 | Öğrenci ihtiyacını tek cümleyle yazabilecek; kategori, aciliyet ve bina, kelime kurallarıyla desteklenen Anlam Ağı ile çıkarılacaktır. Sistemin emin olmadığı alan işaretlenecek, kullanıcı düzeltebilecektir. | Z | H-3 |
| FG-21 | Sistem bütün açık talepler için, düğmeye basılmadan, en uygun destekçiyi kendisi seçip teklif gönderecek, ret gelirse sıradaki adaya kendiliğinden geçecektir. Cevap bekleyen kişiye ikinci teklif gitmeyecektir. | Z | H-3 |
| FG-22 | Yapay zeka kapatılabilecek; kapalıyken cümle anlaşılmayacak ve sistem hiçbir talebi eşleştirmeyecektir. | Ö | H-3 |
| FG-23 | Öğrenci numarasıyla giriş yapacak; kendisine gelen teklifi, üstlendiği yardımları ve taleplerini kendi hesabında görecektir. Bir teklifi yalnızca gönderildiği kişi cevaplayabilecektir. Profil de aynı hesabın içinde düzenlenecektir. | Z | H-1, H-3 |
| FG-24 | Öğrenci, kendisine teklif gelmemiş bir talebi de kendi isteğiyle üstlenebilecektir. | Z | H-1 |
| FG-25 | Giriş yapan öğrenciye, Uyum Ağı'nın onun için en yüksek puanı verdiği açık işler sıralanacaktır. Düşük uyumlu işler listelenmeyecek, liste boşsa nedeni yazılacaktır. | Z | H-3 |
| FG-26 | Tamamlanan talepler, giriş yapan öğrencinin yardım ettikleri ve aldığı yardımlar olarak gösterilecektir. | Ö | H-1 |
| FG-27 | Yardım eden, işi bitirdiğini hesabından bildirebilecek; talep, yardım isteyen onayladığında tamamlanmış sayılacaktır. Onay bekleyen iş iki tarafın hesabında da görünecektir. | Z | H-1, H-4 |
| FG-28 | Açık talepler; talep numarası, öğrenci numarası, yardım türü ve bina adıyla aranabilecektir. Arama, kategori filtresiyle birlikte kullanılabilecektir. | Ö | H-1 |

#### 2.1.1.3. İŞLEVSEL OLMAYAN GEREKSİNİMLER

| Kod | Alan | Gereksinim |
|---|---|---|
| NG-01 | Doğruluk | Her Assembly yordamı, C++ karşılığıyla aynı sonucu verecektir. |
| NG-02 | Doğruluk | KDA-S'nin int32 çıktıları, C++ matris çarpımıyla birebir aynı olacaktır. |
| NG-03 | Tekrarlanabilirlik | Aynı veri, ağırlık ve rastgelelik tohumu aynı sonucu üretecektir. |
| NG-04 | Başarım | 32 adayın puanlanıp gösterilmesi, hedef bilgisayarda 1 saniyenin altında kalacaktır. |
| NG-05 | Dayanıklılık | Bozuk kayıt dosyası reddedilecek ve bellekteki veriler korunacaktır. |
| NG-06 | Dayanıklılık | Kayıtlı ağırlıklar okunamazsa programla gelen başlangıç ağırlıkları yüklenecektir. |
| NG-07 | Mahremiyet | Sağlık bilgisi ve gerçek öğrenci verisi saklanmayacaktır. |
| NG-08 | Çevrimdışı çalışma | Program internet bağlantısı olmadan bütün işlevlerini yerine getirecektir. |
| NG-09 | Kullanılabilirlik | Yeni talep tek cümle yazılarak açılabilecek, gerekirse en fazla üç alan düzeltilecektir. |

#### 2.1.1.4. GEREKSİNİM İZLENEBİLİRLİĞİ

| Doğrulama | Kapsadığı gereksinimler |
|---|---|
| Önceki T-01 – T-13 testleri | FG-01, FG-02, FG-03, FG-06, FG-09, FG-13, FG-17, NG-01, NG-05 |
| T-17 – T-21: Yeni çekirdek testleri | FG-06, FG-09, FG-14, NG-01 |
| YZ-1: KDA-S ile C++ çıktısının karşılaştırılması | FG-15, NG-02 |
| YZ-2, YZ-3, YZ-5: Uyum Ağı'nın sabit yöntemlerle kıyaslanması | FG-07 |
| YZ-4: Model kaydetme ve yükleme | FG-14, NG-03 |
| T-03, T-10, T-22: Öncelik puanı ve talep sırası | FG-04, FG-05 |
| YZ-6, YZ-10: Karşılanan talep oranı ve iş yükü | FG-07 |
| YZ-7: Kötü aday modelin reddedilmesi ve eski sürüme dönüş | FG-11, FG-12 |
| YZ-8: Geri alınan işlemin eğitim verisinden çıkması | FG-10, FG-13 |
| YZ-9: Bozuk ağırlık dosyasıyla açılış | NG-06 |
| Dosyadan yükleme testi | FG-19 |
| YZ-11: Anlam Ağı'nın bağımsız cümlelerle sınanması | FG-20 |
| YZ-12: Teklif, ret ve kapatma testi | FG-21, FG-22 |
| Hesap, üstlenme, yetki ve arama testi | FG-23 – FG-28 |
| Süre ölçümü ve arayüz kontrolü | FG-08, FG-16, FG-18, NG-04, NG-09 |
| Kod ve veri incelemesi | NG-07, NG-08 |

#### 2.1.1.5. KULLANIM SENARYOLARI

@@SEKIL kullanim

**KS-1: Profil kaydetme**

| Alan | Açıklama |
|---|---|
| Aktör | Öğrenci |
| Ön koşul | Program açıktır |
| Ana akış | 1. Öğrenci numarasını yazar; kayıtlı değilse "Kaydol" ile Hesabım ekranının Profilim sekmesi açılır. 2. Bina, dönem, yardım konuları, boş saatler ve sınav günleri girilir. 3. Profil paketlenir ve hash tablosuna yazılır. 4. İlgili L1 satırı güncellenir. 5. Öğrenci giriş yapmış olur ve geldiği ekrana döner. |
| Alternatif | Kayıtlı öğrenci aynı sekmede profilini günceller; geçmiş sayaçları korunur. Başkasının profili değiştirilemez. "Vazgeç" hiçbir şey kaydetmez. |
| Sonuç | Öğrenci talep açabilir; konu seçtiyse aday listelerinde yer alır. |
| Gereksinim | FG-01, FG-03, FG-23 |

**KS-2: Talep açma**

| Alan | Açıklama |
|---|---|
| Aktör | Talep açan öğrenci |
| Ön koşul | Öğrencinin profili kayıtlıdır |
| Ana akış | 1. Öğrenci ihtiyacını cümleyle yazar; Anlam Ağı kategori, aciliyet ve binayı çıkarır. 2. Öğrenci sonucu onaylar ve paket oluşturulur. 3. Öncelik puanı hesaplanır. 4. Talep Max-Heap'e ve açık talepler listesine eklenir. 5. İşlem yığına yazılır. |
| Alternatif | Yanlış anlaşılan alan oklarla düzeltilir. Cümle yardım isteği değilse talep açılmaz. Öğrenci kayıtlı değilse Hesabım ekranının Profilim sekmesine yönlendirilir, kayıttan sonra cümlesine döner. Alan geçersizse kayıt yapılmaz, hatalı alan gösterilir. Refakat kategorisi seçilirse refakat bayrağı otomatik açılır. |
| Sonuç | Talep AÇIK durumundadır. |
| Gereksinim | FG-02 – FG-05, FG-20 |

**KS-3: Yapay zekanın eşleştirmesi**

| Alan | Açıklama |
|---|---|
| Aktör | Sistem; talep açılınca kendiliğinden başlar |
| Ön koşul | En az bir açık talep vardır ve yapay zeka açıktır |
| Ana akış | 1. Heap tepesindeki talep alınır. 2. Bütün binalara uzaklık hesaplanır. 3. Boole kapısı ve görev sınırları uygulanır. 4. Kalan adayların öznitelikleri çıkarılır. 5. Uyum Ağı adayları puanlar. 6. En yüksek puanlı kişiye teklif gönderilir. 7. Teklif, seçilen kişinin hesabında görünür. |
| Alternatif | Teklifi olmayan bütün açık talepler arka planda öncelik sırasıyla eşleştirilir (3.6.14). Aday yoksa talep AÇIK kalır ve neden gösterilir. Aday başka bir teklife cevap veriyorsa atlanır. |
| Sonuç | Talep ÖNERİLDİ durumuna geçer. |
| Gereksinim | FG-06 – FG-09, FG-21 |

**KS-4: Teklife cevap verme**

| Alan | Açıklama |
|---|---|
| Aktör | Teklif alan destekçi |
| Ön koşul | Talep ÖNERİLDİ durumundadır |
| Ana akış | 1. Destekçi numarasıyla giriş yapar, gelen teklifi görür ve kabul eder. 2. Talep EŞLEŞTİ olur. 3. Rota gösterilir. 4. Destekçinin aktif görev sayısı artar. |
| Alternatif | Destekçi reddederse ret kaydedilir, kalan adaylar yeniden puanlanır ve teklif kendiliğinden sıradaki kişiye gider. Aday kalmadıysa talep AÇIK durumuna döner. |
| Sonuç | Kabul veya ret, geri bildirim olarak saklanır. |
| Gereksinim | FG-09, FG-10, FG-21, FG-23 |

**KS-5: Yardımı sonuçlandırma**

| Alan | Açıklama |
|---|---|
| Aktör | Yardım eden ve talep açan öğrenci |
| Ön koşul | Talep EŞLEŞTİ durumundadır |
| Ana akış | 1. Yardım eden, Hesabım ekranında "Yardım Ettim" seçer; iş "onay bekleniyor" olarak görünür. 2. Yardım isteyen, hesabında bildirimi görür ve "Onayla" seçer. 3. Sayaçlar güncellenir. 4. Talep geçmiş listesine taşınır ve iki öğrencinin Tamamlanan Talepler ekranında görünür. 5. Geri bildirim kaydı tamamlanır. |
| Alternatif | Yardım isteyen, bildirimi beklemeden "Tamamlandı" seçebilir. "Yarıda" seçerse veya yardım eden işi bırakırsa talep yeniden AÇIK olur, sonuç olumsuz etiketlenir ve sistem başka birini arar. |
| Sonuç | Eğitim için etiketli bir örnek oluşur. |
| Gereksinim | FG-10, FG-26, FG-27 |

**KS-6: Son işlemi geri alma**

| Alan | Açıklama |
|---|---|
| Aktör | Son işlemi yapan öğrenci |
| Ön koşul | Yığın boş değildir |
| Ana akış | 1. Son kayıt yığından alınır. 2. Talep durumu, görev sayısı ve sayaçlar eski değerine döner. 3. Eşleşme veya ret geri alındıysa geri bildirim silinir; sonuç geri alındıysa kayıt yeniden "bekliyor" olur. 4. Heap yeniden kurulur. |
| Alternatif | Yığın boşsa bilgi mesajı gösterilir ve veri değişmez. |
| Sonuç | Sistem, işlemden önceki duruma döner. |
| Gereksinim | FG-13 |

**KS-7: Modeli yeniden eğitme**

| Alan | Açıklama |
|---|---|
| Aktör | Sistem yöneticisi (geliştirici) |
| Ön koşul | En az 32 yeni etiketli sonuç vardır |
| Ana akış | 1. Aday model mevcut ağırlıklardan başlar. 2. Simülatör verisi ve yeni sonuçlarla eğitilir. 3. Ayrılmış gerçek sonuçlarda ve yansız sanal kampüslerde mevcut modelle karşılaştırılır. 4. Yalnızca 3.6.2'deki iki kabul koşulunu sağlarsa etkinleştirilir. |
| Alternatif | Koşullar sağlanmazsa aday atılır; iki hata değeri günlüğe yazılır. Kullanıcı isterse bir önceki sürüme döner. |
| Sonuç | Kullanılan modelin sürümü bellidir. |
| Gereksinim | FG-11, FG-12 |

**KS-8: Kaydetme ve yükleme**

| Alan | Açıklama |
|---|---|
| Aktör | Bütün kullanıcılar |
| Ön koşul | Veri klasörüne yazılabilir |
| Ana akış | 1. Kayıtlar geçici dosyaya yazılır. 2. Sağlama toplamı eklenir. 3. Eski dosya yedeklenir. 4. Geçici dosya asıl dosyanın yerine geçer. |
| Alternatif | Açılan dosya bozuksa bellekteki veri korunur ve yedek klasörü gösterilir. |
| Sonuç | Dosya yeniden yüklendiğinde veri ve model aynıdır. Bekleyen teklifler de korunur. Program örnek veriyle açılır; kayıt dosyasını kullanıcı yükler. |
| Gereksinim | FG-14, NG-05, NG-06 |

**KS-9: KDA-S çalışmasını izleme**

| Alan | Açıklama |
|---|---|
| Aktör | Donanımı inceleyen kullanıcı |
| Ön koşul | Puanlanacak en az bir aday vardır |
| Ana akış | 1. KDA-S ekranı açılır. 2. "Sonraki çevrim" seçilir. 3. Girdiler, PE toplamları ve çıkan sonuçlar gösterilir. 4. Sonda toplam çevrim ve doluluk yazılır. |
| Alternatif | "Sona git" seçilirse ara adımlar atlanır; sonuç değişmez. |
| Sonuç | Dizinin sonucu C++ hesabıyla yan yana görülür. |
| Gereksinim | FG-15, FG-16 |

**KS-10: Kendi isteğiyle iş üstlenme**

| Alan | Açıklama |
|---|---|
| Aktör | Yardım etmek isteyen öğrenci |
| Ön koşul | Öğrenci giriş yapmıştır |
| Ana akış | 1. Öğrenci, Hesabım'da ona uygun bulunan işlere veya Talepler ekranında bütün açık işlere bakar; isterse arama kutusuyla listeyi daraltır. 2. "Üstlen" seçer. 3. Talep EŞLEŞTİ olur ve üstlendiği yardımlara eklenir. |
| Alternatif | Teklif başkasında bekliyorsa geri çekilir. Giriş yapılmamışsa giriş ekranı açılır. Talep kendisininse, eşleşmişse veya kişinin 5 aktif görevi varsa işlem yapılmaz ve neden yazılır. |
| Sonuç | Kayıt, kabul edilmiş bir teklif gibi geri bildirime yazılır. |
| Gereksinim | FG-24, FG-25, FG-28 |

#### 2.1.1.6. İŞ KURALLARI

**Sistemin uyacağı iş kuralları**

| No | Kural |
|---|---|
| 1 | Bir talep aynı anda yalnızca bir destekçiyle eşleşebilir. |
| 2 | Öğrenci kendi talebine destekçi olarak önerilmez. |
| 3 | Yapay zeka, B = 0 olan adaya hiçbir durumda teklif göndermez. |
| 4 | Destekçinin sınavı varsa yalnızca aynı bölgede olması hâlinde aday olabilir (F fonksiyonu). |
| 5 | Refakat talebinde yalnızca engelsiz yolla ulaşabilen adaylar listelenir. |
| 6 | Aktif görev sayısı 5 olan destekçi aday listesine alınmaz. |
| 7 | Son 7 günde 2 görev kabul eden destekçi, başka uygun aday varsa önerilmez. |
| 8 | Reddeden destekçi aynı talep için yeniden önerilmez. |
| 9 | Talep sırası yalnızca Assembly öncelik puanı ve açılış sırasıyla belirlenir. |
| 10 | Sayısal uyum puanı öğrenci ekranlarında gösterilmez; yalnızca donanım inceleme modunda ve konsolda görünür. |
| 11 | Geri alınan işlemin sonucu eğitimde kullanılmaz. |
| 12 | Yeni model, gerçek sonuçlarda anlamlı biçimde daha iyi değilse veya yansız kampüslerde gerilerse kullanılmaz. |
| 13 | Bozuk dosya, bellekteki sağlam verinin üzerine yazılmaz. |
| 14 | Bir kişide aynı anda en fazla bir teklif cevap bekler. |
| 15 | Hiç kimse kendi onayı olmadan görevlendirilmez. |
| 16 | Bir teklifi yalnızca gönderildiği kişi, kendi hesabından cevaplayabilir. |
| 17 | Kendi isteğiyle iş üstlenen kişide yetkinlik, saat ve haftalık sınır aranmaz. Kendi talebi, eşleşmiş talep, 5 aktif görev ve ulaşılamayan bina kesin engeldir. |
| 18 | Yardım eden işi bitirdiğini bildirebilir veya işi bırakabilir; tamamlandığına yalnızca yardım isteyen karar verir. Bildirim sayaçları ve geçmişi değiştirmez. |
| 19 | Yazılan cümle günlüğe ve dosyaya kaydedilmez; yalnızca çıkan alanlar talebe yazılır. |

Yedinci kural bir tercihtir; 2–6 ve 8 numaralı kurallar yapay zekanın seçimi için kesin engeldir. Kişinin kendi isteğiyle iş üstlenmesinde 17. kural geçerlidir.

#### 2.1.2. YENİ SİSTEMDEN FARKLAR

| Konu | Mesajlaşma grupları | Önceki tasarım | Yeni sistem |
|---|---|---|---|
| Talep sırası | Mesajın görülmesine bağlı | Sabit öncelik formülü | Aynı formül, gerçek adayın binası ve açılış sırası ile |
| Talep girişi | Serbest mesaj, herkes okur | Form | Serbest cümle, Anlam Ağı çözer |
| Destekçi seçimi | Elle | Boole kuralı | Boole kuralından geçenler arasından Uyum Ağı seçer |
| Mesafe | Tahminî | Bina kodlarının farkı | Dijkstra yol mesafesi |
| Geçmiş sonuçlar | Kullanılmaz | Yalnızca kayıt olarak tutulur | Sonraki önerileri değiştirir |
| Hatalı işlem | Yeni mesajla düzeltilir | Geri alınır | Geri alınır ve eğitim verisinden çıkarılır |
| Kimin yardım edeceği | Yazışarak | Öğrenci seçer | Yapay zeka seçer, destekçi kabul eder; isteyen iş üstlenebilir |
| Yardım edecek kişinin haberi | Gruba bakarsa | Yok | Giriş yapınca teklifini ve ona uygun işleri görür |

Önceki tasarımın çekirdeği korunmaktadır. Değişiklik, talep-destekçi eşleşmesinin gerçekten yapılması ve bu seçimin sonuçlardan öğrenmesidir. Kullanıcının göreceği en belirgin fark, talebin yalnızca "uygun" olarak işaretlenmesi yerine doğrudan belirli bir kişiye teklif olarak gitmesidir.

##### 2.1.2.1. TEKNOLOJİK FARKLAR

| Konu | Önceki tasarım | Yeni sistem |
|---|---|---|
| Özgün mimari | KDA-32, 5 aşamalı RISC işlemci | KDA-S, 8×8 sistolik dizi |
| Denetim | Program sayacı ve komut akışı | İş tanımlayıcısı ve durum makinesi |
| Paralellik | Komutların boru hattında örtüşmesi | 64 işlem elemanının aynı anda çalışması |
| Ara veri | Yazmaç dosyası üzerinden taşınır | Doğrudan komşu işlem elemanına geçer |
| Başarım ölçütü | CPI ve bekleme sayısı | Toplam çevrim ve PE doluluğu |
| Karar yöntemi | Elle yazılmış kurallar | Talep sırasında formül, cümle anlama ve destekçi seçiminde eğitilmiş sinir ağları |
| KDA-32'nin rolü | Ana yenilik | Karşılaştırma ve ders konusu gösterimi |
| Kayıt dosyası | Profil ve talepler | Ek olarak geri bildirim ve model ağırlıkları |

KDA-32 ile KDA-S aynı işin iki sürümü değildir. KDA-32 genel amaçlı küçük bir işlemcidir ve dallanma, bellek erişimi, boru hattı tehlikeleri gibi konuları gösterir. KDA-S yalnızca matris çarpımı yapar. Her problemi çözemez, ancak kendi işini aynı anda çalışan 64 elemanla yürütür. Bu fark, genel amaçlılık ile uzmanlaşma arasındaki tasarım seçimini somutlaştırmaktadır.

### 2.2. HEDEF UYGUNLUĞUNUN ONAYLANMASI

Hedefler; mevcut süreçle, ders gereksinimleriyle, bütçeyle ve kalan süreyle karşılaştırılarak doğrulanacaktır.

#### 2.2.1. MEVCUT SİSTEM İLE KARŞILAŞTIRILMASI

"Mevcut sistem", öğrencilerin bugün kullandığı mesajlaşma grupları, ilan panoları ve elle eşleştirme sürecidir.

##### 2.2.1.1. FONKSİYONEL KARŞILAŞTIRMA

| İşlev | Mevcut süreç | Yeni sistem | Gereksinim |
|---|---|---|---|
| Talep kaydı | Serbest mesaj, kaybolabilir | Cümleden çıkarılan alanlar ve 32 bitlik paket | FG-02, FG-03, FG-20 |
| Sıralama | Mesaj sırası | Assembly öncelik puanı ve Max-Heap | FG-04, FG-05 |
| Uygunluk | Elle sorulur | Boole kapısı | FG-06 |
| Destekçi seçimi | İlk yanıt veren | Uyum Ağı seçer, teklifi sistem gönderir | FG-07, FG-21 |
| Gönüllü olma | Mesajı görürse | İstediği işi listeden arayıp üstlenir | FG-24, FG-25, FG-28 |
| Takip | Mesajlar arasında aranır | Hesabım ve Tamamlanan Talepler ekranları | FG-23, FG-26, FG-27 |
| Rota | Yön sorularak | Dijkstra, gerekiyorsa engelsiz rota | FG-09 |
| Hata düzeltme | Yeni mesaj | Yığın ile geri alma | FG-13 |
| Deneyimden öğrenme | Yok | Kişi ve kampüs geçmişi, isteğe bağlı yeniden eğitim | FG-10, FG-11 |

##### 2.2.1.2. EKONOMİK KARŞILAŞTIRMA

| Kalem | Mevcut süreç | Dış yapay zeka servisi kullanan sistem | Yeni sistem |
|---|---|---|---|
| Yazılım | Ücretsiz mesajlaşma uygulaması | Kullanıma bağlı servis ücreti | Ücretsiz geliştirme araçları |
| Sunucu | Gerekmez | Gerekebilir | Gerekmez |
| Donanım | Mevcut telefon | Bilgisayar ve internet | Mevcut bilgisayar |
| Temel maliyet | Öğrencinin arama süresi | Servis bağımlılığı | Geliştirme emeği |

Dış yapay zeka servisi daha güçlü bir model sunabilir. Buna karşılık internet bağlantısı, ücret ve öğrenci verisinin dışarı gönderilmesi gibi sonuçları vardır. Bu projedeki eşleştirme kararı 32 sayısal girdiyle, cümle anlama ise küçük bir sınıflandırma ağıyla verildiğinden büyük bir dil modeline ihtiyaç yoktur.

#### 2.2.2. YÖNETİCİLERİN ONAYI

Bu bir ders projesi olduğundan kurumsal yönetici yoktur; onay makamı dersin öğretim üyesidir. Yeni tasarım, verilen ortak proje dokümanından bazı noktalarda ayrılmaktadır. Kodlamadan önce şu konularda onay istenecektir:

| Kod | Onay istenecek konu | Onaylanmazsa |
|---|---|---|
| O-1 | Boole kapısından geçen adaylardan birinin Uyum Ağı ile seçilmesi | En yakın uygun aday seçilecek, ağın önerisi ek bilgi olarak gösterilecektir. |
| O-2 | KDA-S sistolik dizisinin özgün mimari olarak eklenmesi | Sinir ağı x86 üzerinde çalışacak, KDA-S ek çalışma olarak yer alacaktır. |
| O-3 | RISC ve pipelining konularının KDA-32 karşılaştırmasıyla gösterilmesi | KDA-32 karar zincirinin ana mimarisi olarak kullanılacaktır. |

Onay isteği kısa tutulacak; her konu için önerilen seçenek, gerekçesi ve onaylanmadığında uygulanacak karşılık belirtilecektir. O-1 için temel açıklama şudur: Boole fonksiyonu hangi destekçinin **uygun** olduğunu belirleyecek, Uyum Ağı yalnızca uygun adayları **sıralayacaktır**.

### 2.3. ÇÖZÜM YÖNTEMLERİNİN ARAŞTIRILMASI

Projede iki tür iş bulunmaktadır: arayüzü baştan belli olan işler (paketler, KDA-S, dosya biçimi) ve sonucu denemeden bilinemeyen işler (sinir ağının başarımı). Seçilecek yöntem ikisini de desteklemelidir.

#### 2.3.1. SİSTEM GELİŞTİRME YAŞAM DÖNGÜSÜ

**Projedeki işlerin belirsizlik düzeyi**

| İş | Belirsizlik | Uygun çalışma biçimi |
|---|---|---|
| Paket, komut ve dosya biçimi | Düşük | Baştan tanımlama |
| KDA-S dizisi | Orta | Küçük diziden büyüğe ilerleme |
| Eğitim ve ağ başarısı | Yüksek | Erken deneme ve ölçüm |
| Arayüz | Orta | Taslak ve kullanıcı denemesi |
| Kabul testleri | Düşük | Koddan önce yazma |

##### 2.3.1.1. GELENEKSEL YAKLAŞIMLAR (WATERFALL)

Paket biçimi, iş tanımlayıcısı ve `.bin` düzeni gibi kararları baştan sabitlemek için uygundur. Zayıf yönü, modelin başarısız olduğunu ancak projenin sonunda göstermesidir.

Bu yaklaşımın sabitleme disiplini özellikle `.bin` sürüm 3 için yararlıdır. Biçim sık değişirse eski kayıtlar açılamaz. Buna karşılık bütün geliştirmenin bitmesini bekleyip modeli en sonda sınamak kabul edilemez bir risktir.

##### 2.3.1.2. ÇEVİK YAKLAŞIMLAR (AGİLE)

Kısa yinelemeler, modelin erken denenmesini sağlar. Takım rolleri ve günlük toplantılar tek kişilik projede gereksizdir.

Her yineleme çalışan bir parça üretecektir. İlk yinelemede bu parça ekranı olmayan bir ölçüm programı olabilir. Önemli olan, parçanın bir soruya yanıt vermesidir: "Ağ, en yakın destekçi yönteminden daha mı iyi?"

##### 2.3.1.3. MODERN YAKLAŞIMLAR

Bulut dağıtımı ve konteynerler çevrimdışı bir masaüstü programı için gereksizdir. Git kullanımı, otomatik yerel testler ve model sürümlerinin saklanması bu yaklaşımdan alınacaktır.

##### 2.3.1.4. HİBRİT YAKLAŞIMLAR

Arayüzler baştan dondurulacak, geliştirme kısa yinelemelerle yürütülecektir. Aynı anda en fazla iki iş açık tutulacaktır.

**Hibrit yöntemde neyin sabit, neyin değişebilir olduğu**

| Sabit | Değişebilir |
|---|---|
| 32 bitlik paket alanları | Gizli nöron sayısı |
| Boole fonksiyonu ve öncelik formülü | Eğitim ayarları |
| İş tanımlayıcısının alanları | Ekran yerleşimi |
| `.bin` sürüm 3 bölümleri | Haftalık görev sınırı |
| Kabul ölçütlerinin tanımı | Ölçütü karşılamak için kullanılan yöntem |

Kabul ölçütleri sonuç görüldükten sonra değiştirilmeyecektir. Değişiklik zorunlu olursa eski ve yeni ölçüt birlikte raporlanacaktır.

### 2.4. UYGUN YÖNTEMİN SEÇİMİ

#### 2.4.1. MEVCUT SİSTEM İLE KARŞILAŞTIRILMASI VE DOĞRULANMASI

| Problem | Doğrulama |
|---|---|
| P-1 Kaybolan talepler | Açılan her talep, sonuçlanana veya geri alınana kadar kuyrukta bulunacaktır. |
| P-2 Acil talep ayrışmıyor | T-03, T-10, T-22 |
| P-3 Adaylar sıralanamıyor | YZ-2, YZ-6 |
| P-4 Yanlış mesafe | Kodları yakın fakat yolu uzun iki bina içeren test grafı |
| P-5 Geçmişten öğrenilmiyor | YZ-7, YZ-8 |

#### 2.4.2. PAYDAŞ ANALİZİ VE BEKLENTİLERİ

| Paydaş | Beklentisi | Tasarımdaki karşılığı |
|---|---|---|
| Talep açan öğrenci | Hızlı ve adil yanıt | Öncelik puanı, beklemeyle artan sıra |
| Destekçi öğrenci | Aşırı yüklenmemek | Aktif görev sınırı, D bayrağı |
| Engelli öğrenci | Güvenilir öncelik, mahremiyet | Formülde 30 ek puan, engelsiz rota, sağlık verisi tutmama |
| Öğretim üyesi | İki dersin konularının gösterilmesi | 3.6.5'teki eşleştirme ve kabul testleri |
| Geliştirici | Süresinde tamamlanan proje | Karar kapıları ve kapsam kesme sırası |

#### 2.4.3. MEVCUT SİSTEMİN KAPSAMLI DEĞERLENDİRMESİ

- **Güçlü yönleri:** Herkes kullanmayı bilir, kurulum gerektirmez ve hızla çok kişiye ulaşır.
- **Zayıf yönleri:** Talebin durumu izlenmez, acil olan ayrışmaz, uygunluk ve erişilebilirlik bilgisi bulunmaz.
- **Sonuç:** Yeni sistem mesajlaşmanın yerini almayacak, yalnızca dayanışma taleplerinin izlenmesini ve eşleştirilmesini üstlenecektir.

Yeni sistemin de zayıf yönleri vardır. Tek bilgisayarda çalıştığı için öğrenciler kendi telefonlarından katılamaz. Profil bilgileri güncel tutulmazsa öneriler bozulur. Ayrıca sistem, mesajlaşma grubundaki kendiliğinden iletişimi sunmaz. Bu sınırlar, ders prototipi ile gerçek hizmet arasındaki farkı göstermektedir.

#### 2.4.4. ALTERNATİF ÇÖZÜM SENARYOLARI VE PROJE YÖNTEMLERİNİN DEĞERLENDİRMESİ

Sinir ağını çalıştıracak mimari için dört seçenek değerlendirilmiştir. Puanlar 1 (zayıf) ile 5 (güçlü) arasındadır ve geliştiricinin değerlendirmesidir.

| Ölçüt | Ağırlık | RISC (KDA-32) | Veri akışı | Sistolik dizi | Nöromorfik |
|---|---|---|---|---|---|
| Sinir ağına uygunluk | %30 | 2 | 4 | 5 | 3 |
| RISC/CISC dışında olması | %20 | 1 | 5 | 5 | 5 |
| Kalan sürede yapılabilirlik | %25 | 5 | 3 | 4 | 1 |
| Ders konularıyla ilişki | %15 | 4 | 5 | 4 | 3 |
| Doğrulama kolaylığı | %10 | 5 | 3 | 5 | 2 |
| **Ağırlıklı toplam** | %100 | **3,15** | **4,00** | **4,60** | **2,80** |

Sistolik dizi seçilmiştir. Düzenli yapısı, sonucun doğrudan matris çarpımıyla karşılaştırılmasını sağlar. Zayıf yönü genel amaçlı olmamasıdır; bu nedenle diğer işlemler x86'da kalacaktır.

- **RISC (KDA-32):** Tasarımı önceki çalışmadan bilinmektedir. Ancak çarpma komutu yoktur; her ağırlık çarpımı kaydırma ve toplama döngüsüne dönüşür. Ayrıca yeni mimari isteğini karşılamaz.
- **Veri akışı:** İşlemler girdileri hazır olduğunda çalışır. Sinir ağının graf yapısına uyar. Eşleştirme belleği, etiketler ve hazır işlem kuyruğu gerektiğinden denetimi daha karmaşıktır.
- **Sistolik dizi:** Aynı işlem elemanı düzenli biçimde tekrarlanır. Veri komşudan komşuya geçtiği için denetim sadedir. Tek adayda verimsizdir ve matris dışındaki işlere uygun değildir.
- **Nöromorfik:** Bilgi, ateşleme zamanlarıyla taşınır. Seyrek olaylarda verimli olabilir. Eğitimi ve kısa sürede doğrulanması zordur.

**Ağırlıklar değiştiğinde mimari puanları**

| Ağırlık seçeneği | RISC | Veri akışı | Sistolik | Nöromorfik |
|---|---|---|---|---|
| Seçilen ağırlıklar | 3,15 | 4,00 | 4,60 | 2,80 |
| Bütün ölçütler eşit | 3,40 | 4,00 | 4,60 | 2,80 |
| Yapılabilirlik %40 | 3,52 | 3,80 | 4,48 | 2,44 |
| RISC/CISC ölçütü çıkarılmış | 3,69 | 3,75 | 4,50 | 2,25 |

Sıralama dört durumda da sistolik diziyi ilk sırada bırakmaktadır. Bu sonuç ağırlık seçiminin kararı tek başına belirlemediğini gösterir; verilen puanların kendisi yine geliştiricinin değerlendirmesidir.

#### 2.4.5. YÖNTEMLERİN KARŞILAŞTIRILMASI

| Ölçüt | Ağırlık | Geleneksel | Çevik | Modern | Hibrit |
|---|---|---|---|---|---|
| Arayüzlerin baştan sabitlenmesi | %20 | 5 | 2 | 3 | 4 |
| Model belirsizliğini erken görme | %25 | 1 | 5 | 4 | 5 |
| Tek kişiye uygunluk | %20 | 3 | 3 | 2 | 5 |
| Kapsam esnekliği | %15 | 1 | 4 | 3 | 4 |
| Yerel ve ücretsiz araçlar | %10 | 4 | 4 | 2 | 5 |
| Raporlama | %10 | 5 | 3 | 3 | 4 |
| **Ağırlıklı toplam** | %100 | **2,90** | **3,55** | **2,95** | **4,55** |

Hibrit yöntem seçilmiştir.

#### 2.4.6. MALİYET VE ZAMAN ANALİZLERİNİN DEĞERLENDİRMESİ

Parasal bütçe 0 TL'dir. Süre 24 Aralık 2026 – 24 Ocak 2027 arasıdır. Haftada yaklaşık 11 saatlik tempo esas alınmış, ilk dört güne çekirdek kararları (D-1 – D-3) için 4 saat eklenerek 52 saatlik emek öngörülmüştür. Final sınavları bu süreyi azaltabilir.

Plan, çekirdek sistemin ve KDA-32'nin önceki tasarımının temel alınmasına dayanmaktadır. Önceki tasarımın incelenmesinde değiştirilmesi gereken üç nokta belirlenmiştir (3.1.1, D-1 – D-3). Bunlar ilk yinelemede ele alınacaktır.

**Zamanın iş türlerine dağılımı**

| İş türü | Saat | Pay |
|---|---|---|
| Analiz, onay ve teslim | 7 | %13 |
| Çekirdek (D-1 – D-3) | 4 | %8 |
| Simülatör ve eğitim | 11 | %21 |
| KDA-S ve int8 | 11 | %21 |
| Bütünleştirme ve geri bildirim | 11 | %21 |
| Dosya, arayüz ve kabul testleri | 8 | %15 |
| **Toplam** | **52** | **%100** |

Paylar yuvarlandığı için toplamları %99 görünebilir. Tahminlere ayrı bir güvenlik payı eklenmemiştir; koruma, isteğe bağlı gereksinimlerin kesilmesi ve son üç günlük tamponla sağlanmaktadır.

#### 2.4.7. RİSKLERİN, FIRSATLARIN VE ETKİLERİN KARŞILAŞTIRMALI DEĞERLENDİRMESİ

Tam risk listesi 1.6.1.1'dedir. Aşağıda mimari ve yöntem seçimini etkileyen riskler değerlendirilmiştir. Skor = olasılık (1–5) × etki (1–5).

| Kod | Risk | O | E | Skor | Önlem |
|---|---|---|---|---|---|
| R-1 | C++ sürümünde ağın sabit yöntemleri geçememesi | 2 | 5 | 10 | Model ilk haftada denenecek, sonuç her durumda dürüstçe raporlanacaktır. |
| R-2 | Final haftasında sürenin azalması | 4 | 4 | 16 | Kapsam 2.5.1.1'deki sıraya göre kesilecektir. |
| R-3 | Simülatörün formülü tekrar etmesi | 3 | 5 | 15 | Davranış kuralları formülden bağımsız yazılacaktır. |
| R-4 | int8 dönüşümünün başarıyı düşürmesi | 2 | 3 | 6 | Dönüşüm öncesi ve sonrası başarı karşılaştırılacaktır. |
| R-5 | Tasarım değişikliğinin onaylanmaması | 2 | 4 | 8 | 2.2.2'deki seçenekler uygulanacaktır. |
| R-6 | Modelin bazı destekçilere sürekli yüklenmesi | 4 | 3 | 12 | Ön denemede görülmüştür; haftada 2 görev sınırı uygulanacak ve yük payı ölçülecektir. |
| R-7 | Yeni kodun mevcut işlevleri bozması | 2 | 4 | 8 | Önceki testler her yinelemede çalıştırılacaktır. |

**Fırsatlar:** Üç farklı mimari aynı iş üzerinde karşılaştırılabilecek, yapay zekanın tüm adımları açık kaynak kodla gösterilebilecektir.

#### 2.4.8. DOĞRULAMA METODOLOJİSİ VE KABUL KRİTERLERİNİN TANIMLANMASI

Bir iş ancak şu koşullarda bitmiş sayılacaktır:

1. Win32 (x86) hedefinde hatasız derlenecektir.
2. İlgili testleri ve önceki testler geçecektir.
3. Assembly ve KDA-S sonuçları C++ karşılıklarıyla aynı olacaktır.
4. Model sonuçları, eğitimde kullanılmayan veride ve en az 5 farklı rastgelelik tohumuyla ölçülecektir.

Kabul ölçütleri 3.6.4'teki YZ-1 – YZ-12 ile T-01 – T-22 testleridir.

**İstatistiksel karşılaştırma kuralları**

| Kural | Neden? |
|---|---|
| Yöntemler aynı sanal kampüslerde çalışacak | Kampüs farkının sonucu etkilemesini azaltmak |
| En az 30 kampüs kullanılacak | Tek bir örneğe bağlı kalmamak |
| Ortalama fark %95 güven aralığıyla verilecek | Rastlantı ile kazancı ayırmak |
| Güven aralığı sıfırı içeriyorsa "kazanç var" denmeyecek | Zayıf sonucu abartmamak |
| Ayar seçimi için kullanılan tohumlar son testte kullanılmayacak | Teste göre ayar yapmayı önlemek |

Bu kurallar ön deneyde uygulanmıştır. Risk Ağı'nın elenmesi, farkın güven aralığının sıfırı içermesi ve refakat oranının düşmesi üzerine kararlaştırılmıştır.

#### 2.4.9. YÖNETİCİLERİN ONAYI

Seçilen mimari, takvim ve O-1 – O-3 konuları öğretim üyesinin onayına gönderilecektir. Yanıt gelene kadar onaydan etkilenmeyen simülatör ve eğitim işleri yürütülecektir.

#### 2.4.10. KARAR SÜRECİ

Kararlar dört soruyla süzülmüştür: Ders gereksinimlerini karşılıyor mu? Ücretsiz ve çevrimdışı mı? Kalan sürede yapılabilir mi? Sonucu ölçülebilir mi?

**Verilen kararların kaydı**

| Karar | Seçilen | Elenen | Belirleyici kanıt |
|---|---|---|---|
| Özgün mimari | Sistolik dizi | RISC, veri akışı, nöromorfik | 2.4.4 |
| Talep sırası | Assembly formülü | Risk Ağı | 3.6.7 |
| Destekçi seçimi | Uyum Ağı | En yakın, geçmiş oranı | 3.6.7 |
| Yük denetimi | Haftada 2 görev | Sınırsız, 3 ve 1 görev | 3.6.7 |
| Sayı biçimi | int8 ağırlık, int32 toplam | Kayan nokta | 3.5.1, 3.6.9 |
| KDA-32'nin rolü | Karşılaştırma | Tamamen çıkarma | Müfredattaki RISC ve pipelining konuları |

##### 2.4.10.1. SONUÇ VE ÖNERİLER

- **Mimari:** x86 ana işlemci ve KDA-S 8×8 sistolik dizi.
- **Karar yöntemi:** Talep sırasında Assembly öncelik formülü, destekçi seçiminde Uyum Ağı.
- **Geliştirme yöntemi:** Arayüzleri baştan sabitlenen hibrit yöntem.
- **Öneri:** Arayüz çalışmalarına, modelin sabit yöntemlerle ilk karşılaştırması yapılmadan başlanmamalıdır.

### 2.5. YENİ PROJE PLANLAMA

#### 2.5.1.1. PLANLAMA RAPORLARININ HAZIRLANMASI

| Yineleme | Tarih | İşler | Saat | Bitiş ölçütü |
|---|---|---|---|---|
| Y0 | 24–27 Aralık | Analizin tamamlanması, ilk commit, onay isteği, D-1 – D-3 kararlarının uygulanması | 8 | Arayüzler sabit, T-17 ve T-18 |
| Y1 | 28 Aralık – 3 Ocak | Davranış simülatörü, sabit yöntemler, ilk eğitim denemesi | 11 | **Karar kapısı:** ilk YZ-2 ve YZ-6 ölçümü |
| Y2 | 4–10 Ocak | KDA-S dizisi, iş tanımlayıcısı, durum makinesi, int8 dönüşümü | 11 | YZ-1 |
| Y3 | 11–17 Ocak | Öznitelik çıkarma, ağın sisteme bağlanması, geri bildirim | 11 | YZ-7, YZ-8 |
| Y4 | 18–21 Ocak | `.bin` sürüm 3, arayüz, kabul testleri | 8 | YZ-4, YZ-9 ve tüm testler |
| Y5 | 22–24 Ocak | Tampon, rapor düzeltmeleri, son denetim | 3 | Teslim |
| **Toplam** | | | **52** | |

**Karar kapısı başarısız olursa** önce girdiler ve eğitim ayarları incelenecek, simülatör kuralları modeli kazandırmak için değiştirilmeyecektir. İkinci ölçüm de yetersizse sonuç rapora yazılacak ve proje mimari gösterimiyle sürdürülecektir.

**Süre yetmezse kesme sırası:** FG-18 (eğitim grafiği), FG-16 (KDA-32 karşılaştırması), FG-12 (sürüme dönüş). Zorunlu gereksinimler kesilmeyecektir. O-3 onaylanmazsa FG-16 bu listeden çıkarılacaktır.

**İş kırılımı**

| No | Görev | Saat | Çıktı |
|---|---|---|---|
| Y0.1 | Analizin sonlandırılması | 3 | Onaya hazır rapor |
| Y0.2 | İlk commit, yedek ve onay isteği | 1 | Geri dönülebilir kod |
| Y0.3 | D-1: aday listesi ve doğru eşleştirme | 2 | T-17 |
| Y0.4 | D-2: genel Dijkstra | 1 | T-18 |
| Y0.5 | D-3: adayın binasıyla öncelik puanı | 1 | T-03 |
| Y1.1 | Sanal kampüs ve öğrenci üretimi | 3 | Tekrarlanabilir veri |
| Y1.2 | Davranış kuralları | 2 | Kabul ve tamamlama olasılıkları |
| Y1.3 | Sabit yöntemler ve ölçüm programı | 2 | Kıyas tablosu |
| Y1.4 | İleri ve geri yayılım | 3 | Eğitilen ağ |
| Y1.5 | Karar kapısı ölçümü | 1 | YZ-2, YZ-6 ilk sonucu |
| Y2.1 | PE ve 8×8 dizi | 3 | Tek karo çarpımı |
| Y2.2 | Karolama ve durum makinesi | 3 | 32-32-2 ağının çalışması |
| Y2.3 | int8 dönüşümü ve tam sayı çıkarımı | 3 | Ölçekler ve ağırlıklar |
| Y2.4 | Karşılaştırma testleri | 2 | YZ-1, T-19 |
| Y3.1 | Öznitelik çıkarma ve T-20 | 3 | 32 girdi |
| Y3.2 | Eşleştirme akışı ve yeni komutlar | 3 | Teklif ve ret akışı |
| Y3.3 | Geri bildirim ve geri alma | 2 | YZ-8 |
| Y3.4 | Yeniden eğitim ve model seçimi | 2 | YZ-7 |
| Y3.5 | Bütünleştirme testi | 1 | YZ-6, YZ-10 |
| Y4.1 | `.bin` sürüm 3 | 2 | T-21, YZ-4, YZ-9 |
| Y4.2 | Yardım İste, Hesabım, Talepler ve eşleştirme ayrıntısı | 2 | FG-08, FG-23 – FG-28 |
| Y4.3 | KDA-S ve model ekranları | 2 | FG-15 |
| Y4.4 | Kabul testleri | 2 | Test raporu |
| Y5 | Rapor düzeltmesi ve son denetim | 3 | Teslim |
| **Toplam** | | **52** | |

Kritik yol Y0.3, Y1.1, Y1.4, Y2.3, Y3.2 ve Y4.4 görevlerinden geçmektedir. Y2.1 ve Y2.2 rastgele ağırlıklarla sınanabildiğinden eğitim beklenmeden başlatılabilir.

#### 2.5.1.2. FİZİBİLİTE

| Boyut | Değerlendirme | Dayanak |
|---|---|---|
| Teknik | Uygulanabilir | KDA-S ön modeli doğru sonuç vermiş, Uyum Ağı ön denemede sabit yöntemleri geçmiştir. Aynı sonuçlar C++ sürümünde de aranacaktır. |
| Ekonomik | Uygun | Ücretsiz araçlar ve mevcut bilgisayar yeterlidir. |
| Operasyonel | Uygun | Program tek bilgisayarda ve çevrimdışı çalışacaktır. |
| Takvim | Sınırda | 52 saatlik planda tampon yalnızca son üç gündür. |
| Hukuki ve etik | Uygun | Yalnızca sentetik veri kullanılacaktır. |

Genel sonuç: Proje, zorunlu gereksinimlerle sınırlı kaldığında uygulanabilirdir. Bütün isteğe bağlı özelliklerin aynı sürede tamamlanacağı öngörülmemektedir. Onay kararı bu ayrım bilinerek verilmelidir.

## 3. TASARIM

### 3.1. UYGULAMA, İZLEME VE DEĞERLENDİRME

#### 3.1.1. YAZILIMIN UYGULANMASI

Önce çekirdek modüller, ardından yapay zeka ve KDA-S gerçekleştirilecektir. Önceki tasarımdaki üç nokta bu projede farklı ele alınacaktır:

| Kod | Önceki tasarım | Yeni tasarım kararı |
|---|---|---|
| D-1 | `ESLESTIR` destekçi seçmez, uygun olmayan talebi de tamamlananlara taşır. | Aday listesi oluşturulacak, uygun aday yoksa talep kuyrukta kalacaktır. |
| D-2 | Normal rota BFS ile bulunur; bu, en az duraklı yoldur ve en kısa yol olmayabilir. | Dijkstra bütün yollar için de çalıştırılacaktır. |
| D-3 | Öncelik puanında destekçi binası sabit 40 alınır. | En yakın uygun adayın binası kullanılacaktır. |

##### 3.1.1.1. PROJE EKİBİNİN ATANMASI

Bütün roller Hamza Tiryaki tarafından yürütülecektir. Rollerin saat dağılımı 1.4.1'dedir.

##### 3.1.1.2. ZAMAN PLANLAMASI

Takvim, karar kapısı ve kesme sırası 2.5.1.1'dedir. İş sırası bağımlılıklara göre belirlenmiştir:

```text
D-1..D-3 ──► simülatör ──► eğitim ──► int8 ──► KDA-S'ye yükleme ──► bütünleştirme
                                               ▲
                            KDA-S dizisi ──────┘
```

##### 3.1.1.3. UYGULAMANIN GERÇEKLEŞTİRİLMESİ

| Dizin | İçerik | Bağlı olduğu gereksinimler |
|---|---|---|
| `src/asm_cekirdek/` | Paketleme, Boole, öncelik, MUX/DEMUX, L1, nöron ve ortak saat yordamları | FG-03, FG-04, FG-06, NG-01 |
| `src/veri_yapilari/` | MYM203 yapıları, Dijkstra ve BFS | FG-05, FG-09, FG-17 |
| `src/kda_s/` | Dizi, iş tanımlayıcısı, durum makinesi | FG-15, NG-02 |
| `src/yapay_zeka/` | Uyum Ağı, Anlam Ağı, öznitelik, eğitim, int8 dönüşümü | FG-07, FG-11, FG-20 |
| `src/simulator/` | Öğrenci davranışı ve sabit yöntemler | YZ-2, YZ-6 |
| `src/kalicilik/` | `.bin` kaydı, geri bildirim ve model bölümleri | FG-14, NG-05, NG-06 |
| `src/kda32/` | RISC karşılaştırması | FG-16 |
| `src/uygulama/`, `src/gui/` | Kontrol birimi, eşleştirme motoru, CSV yükleme, konsol menüsü ve grafik arayüz | FG-19 – FG-28 |

##### 3.1.1.4. TEST VE UYGUNLUK KONTROLLERİ

Beklenen sonuçlar yazılan koda göre değil, gereksinimlere göre belirlenecektir. T-01 – T-16 çekirdek sistemi ve KDA-32'yi, T-17 – T-22 yeni tasarım kararlarını, YZ testleri yapay zekayı denetleyecektir.

| Test | Girdi | Beklenen sonuç |
|---|---|---|
| T-01 | Paket `(3, 12, 45, 6, 5)` | `0x3C2D0605`, alanlar kayıpsız çözülür |
| T-02 | A, B, C, D'nin 16 durumu | Assembly ve C++ aynı, 5 durum uygun |
| T-03 | Aciliyet 12, bekleme 3, binalar 45 ve 40; negatif sonuç; farklı aday binaları | 118; negatifte 0; puan adayın binasına göre değişir |
| T-04 | Geçerli komut kodları ve 15 | Doğru modül; 15 reddedilir |
| T-05 | Aynı no, sonra aynı L1 satırına düşen no | Iska, isabet, ıska |
| T-06 | Üç ekleme, iki geri alma, boş yığın | Son iki işlem geri alınır, boş yığın güvenli |
| T-07 | Dairesel kuyrukta başa sarma | FIFO sırası korunur |
| T-08 | Üç liste türünde baş, orta, son silme | Bağlantılar sağlam kalır |
| T-09 | 1–100 sıralı ekleme | BST yüksekliği 100, AVL 7 |
| T-10 | Farklı puanlı 20 talep | Büyükten küçüğe çekilir |
| T-11 | Aynı kovaya düşen numaralar | İkisi de bulunur |
| T-12 | Merdivenli kısa ve engelsiz uzun yol | Engelsiz modda uzun yol seçilir |
| T-13 | Kaydet, yükle, bozuk imza | Veri aynı, bozuk dosya reddedilir |
| T-14 | KDA-32 komutları ve sonsuz döngü | Doğru sonuç, 100.000 adımda durma |
| T-15 | 20 rastgele KDA-32 programı | Optimizer sonucu değiştirmez |
| T-16 | KDA-32 boru hattının dört ayarı | Tek çevrimli sonuçla aynı |
| T-17 | Uygun adayı olmayan talep | Talep tamamlananlara geçmez, kuyrukta kalır |
| T-18 | Az duraklı uzun yol ile çok duraklı kısa yol | Dijkstra kısa yolu, BFS az duraklı yolu seçer |
| T-19 | Rastgele ve uç int8 değerleri | `NoronTopla_ASM` ile C++ sonucu aynıdır |
| T-20 | Rastgele saat maskeleri | `OrtakSaat_ASM` ile C++ sonucu aynıdır |
| T-21 | Sürüm 1 `.bin` dosyası | Dosya açılır, yeni alanlar varsayılan değer alır |
| T-22 | Öncelik puanı eşit iki talep | Önce açılan talep önce çekilir |
| YZ-1 – YZ-12 | 3.6.4 | Tanımlanan ölçütler sağlanır |

**Yapay zeka ve KDA-S testlerinin uygulanışı**

| Test | Hazırlık | Adımlar | Geçme koşulu |
|---|---|---|---|
| YZ-1 | 1.000 rastgele int8 matris; yığın 1, 8, 32, 64 | KDA-S ve C++ aynı girdiyle çalıştırılır | Bütün int32 çıktılar eşit |
| YZ-2 | Eğitimde kullanılmayan 30 kampüs | Her aday kümesinde ilk öneriler karşılaştırılır | Ağ iki sabit yöntemden yüksek |
| YZ-3 | Tohum listesi | Eğitim, doğrulama ve test tohumları kesiştirilir | Ortak tohum yok |
| YZ-4 | Eğitilmiş model | Puanla, kaydet, kapat, aç, yeniden puanla | Bütün puanlar eşit |
| YZ-5 | Ölçüm sonuçları | Sağlanamayan ölçütler listelenir | Raporda açıklama var |
| YZ-6 | Aynı 30 kampüs, aynı talep sırası | İki destekçi seçme yöntemi karşılaştırılır | Farkın güven aralığı sıfırın üstünde |
| YZ-7 | Ağırlıkları rastgele bozulmuş aday model | Model seçme adımı çalıştırılır | Aday reddedilir, eski sürüm kalır |
| YZ-8 | Etiketli bir eşleşme | Geri al, eğitim kümesini listele | Kayıt kümede yok |
| YZ-9 | Bir baytı değiştirilmiş dosya | Program açılır, dosya yüklenmek istenir | Dosya reddedilir, başlangıç ağırlıkları kullanılır, uyarı görünür |
| YZ-10 | YZ-6 çalışması | En yoğun %10'un payı hesaplanır | En fazla %60 |
| YZ-11 | En az 240 bağımsız cümle, dondurulmuş model | Cümleler bir kez sınıflandırılır; aynı cümleler yalnız ağa ve yalnız kurallara da verilir | KDA-S ile x86 sonucu aynı; üç yöntemin oranları raporda |
| Hesap ve üstlenme (FG-23 – FG-27) | Örnek veri, bekleyen teklif | Başka hesaptan ve giriş yapmadan cevap denenir; teklifi başkasında olan iş üstlenilir, bırakılır, bitirildiği bildirilir, onaylanır; dosyaya kaydedilip açılır | Teklifi yalnızca sahibi cevaplar; bırakılan iş başkasına gider; bildirilen iş onaylanana kadar tamamlanmış sayılmaz; tamamlanan iş iki tarafta görünür; düşük uyumlu iş listelenmez |
| Talep arama (FG-28) | Binlerce açık talep | Numara, tür ve bina ayrı ayrı ve birlikte aranır; büyük/küçük ve Türkçe harf farkı denenir; sonuçtan iş üstlenilir | Sonuç, listenin ayrıca sayılmasıyla aynı; öncelik sırası korunur; doğru talep üstlenilir; veri değişmez |
| YZ-12 | 40 açık talep, 60 destekçi | Rastgele teklif, kabul, ret, sonuç ve geri alma; ayrıca yapay zeka kapatılır | Hiç kimsede iki bekleyen teklif yok; kapalıyken sistem eşleştirme yapmaz |

YZ-1 için rastgele değerlerin yanında −128, 127 ve 0'dan oluşan uç matrisler de kullanılacaktır. YZ-7'de bozuk modelin reddedilmesi yeterli değildir; ret nedeninin günlükte görülmesi de beklenecektir.

## 3.2. SİSTEM MİMARİSİ VE 32-BİT VERİ PAKETLEME TASARIMI

Sistem heterojen olacaktır: genel işlemleri x86, matris işlemlerini KDA-S yürütecektir.

```text
 Talep ──► x86: paketle, Hash/L1, Dijkstra, öznitelik çıkar
                     │
                     ▼
           x86: OncelikPuani_ASM ──► Max-Heap (en acil talep tepede)
                     │
                     ▼
           x86: Boole kapısı F = B·(A + C·D')  (uygun olmayan elenir)
                     │
                     ▼
           KDA-S: Uyum Ağı ──► adayların başarı puanı
                     │
                     ▼
           x86: öneri, rota, Undo kaydı ──► kabul / ret / tamamlandı
                     ▲                              │
                     └──── yeniden eğitim ◄─────────┘
```

| Görev | x86 | KDA-S |
|---|---|---|
| Paketleme, öncelik puanı, Boole kapısı, sayaçlar, L1 | ✔ | |
| Veri yapıları, rota, `.bin` kaydı | ✔ | |
| Sinir ağında matris çarpımı | | ✔ |
| Bias ekleme | | ✔ |
| ReLU, ölçekleme ve sigmoid tablosu | ✔ | |
| Ağın eğitimi | ✔ | |

### 3.2.1. 32-BİT VERİ PAKETİ (EAX) BİT HARİTASI VE BAYRAK BAYTI TASARIMI

| Bit | Alan | Değer |
|---|---|---|
| 31–28 | Kategori | 0 kitap, 1 lab malzemesi, 2 not, 3 mentörlük, 4 askıda yemek, 5 refakat |
| 27–24 | Aciliyet | 1–15 |
| 23–16 | Bina | 0–255 |
| 15–8 | Dönem veya miktar | 0–255 |
| 7–0 | Bayraklar | A, B, C, D, üst dönem, lab yetkisi, refakat, boş |

Doğrulama örneği: `(3, 12, 45, 6, 5)` → `0x3C2D0605`.

A, B, C ve D iki kişi arasındaki ilişkiyi gösterir. Bu nedenle profile sabit yazılmayacak, her talep-destekçi çifti için yeniden hesaplanacaktır:

| Bayrak | Hesaplama |
|---|---|
| A | İki binanın bölge kodu aynı mı? |
| B | Destekçinin yetkinlik maskesinde ilgili kategori açık mı? |
| C | Haftalık saat maskelerinde ortak bit var mı? |
| D | Destekçinin o gün sınavı var mı? |

### 3.2.2. 32-BİT KOMUT KELİMESİ VE HAM İKİLİ (.BİN) KALICILIK PROTOKOLÜ

Komut biçimi değişmeyecektir: `OPCODE [31–28] | OGRENCI_ID [27–16] | KAYNAK_ID [15–4] | DURUM [3–0]`. Önceki 0–6 kodlarına dört komut eklenecektir:

| Kod | Komut | Görev |
|---|---|---|
| 7 | ONER | Adayları puanlar, birinciye teklif gönderir, sıradaki ikisini listeler |
| 8 | GERIBILDIRIM | Kabul, ret veya tamamlanmayı kaydeder |
| 9 | EGIT | Aday modeli eğitir ve sınar |
| 10 | MODEL_GERI | Önceki model sürümüne döner |

`ESLESTIR`, konsolda deneme amacıyla belirtilen uygun destekçiyi talebe atayacaktır; öğrenci arayüzünde kişiyi yalnızca ağ seçecektir. 11–15 arası kodlar geçersizdir. Komut kelimesindeki kimlikler 12 bittir. Talep numarası 1–4095 arasındadır. Öğrencinin tam numarası 32 bit saklanır, komutta son 12 biti kullanılır; iki öğrencinin son 12 biti aynıysa konsol komutu reddedilir ve işlem arayüzden tam numarayla yapılır.

```text
         ONER            kabul             tamamlandı
AÇIK(00) ────► ÖNERİLDİ(11) ────► EŞLEŞTİ(01) ────► TAMAM(10)
  ▲                │                  │
  └──── ret ───────┴── yarıda kaldı ──┘
```

Yardım edenin bildirimi yeni bir durum oluşturmayacaktır; talep, onaya kadar EŞLEŞTİ durumunda kalacaktır. Bildirim, dosyadaki talep kaydının komut kelimesinde 8 (GERIBILDIRIM) koduyla saklanacaktır. Bildirilmemiş talepte bu alan 0 olduğundan dosya biçimi ve kayıt boyutu değişmeyecektir.

`.bin` dosyasının 3. sürümü, bütün alanları little-endian `uint32` olarak saklayacaktır:

| Bölüm | Kayıt boyutu | İçerik |
|---|---|---|
| Başlık | 28 bayt | İmza `KDA1`, sürüm 3 ve beş bölümün kayıt sayıları |
| Profil | 8 bayt | Öğrenci no, paket |
| Talep | 24 bayt | Komut, paket, açılış günü, sahibin tam numarası, destekçi, geri bildirim sırası |
| Destekçi eki | 44 bayt | Öğrenci no, saat maskesi (3 sözcük), durum, son iki kabul günü, üç sayaç, kategori deneyimi (2 sözcük) |
| Geri bildirim | 44 bayt | Talep no, öğrenci no, sonuç ve kategori, 32 öznitelik |
| Model | 5.736 bayt | 312 sözcük tam sayı model ve yeniden eğitim için 1.122 kayan noktalı parametre |
| Sonuç | 4 bayt | FNV-1a sağlama toplamı |

Kalıcı kayıt `.bin` ile yapılacaktır. Öğrenci ve talepler ayrıca iki CSV dosyasından toplu eklenebilecektir: hatalı satırlar atlanıp satır numarasıyla bildirilecek, hiçbir kayıt eklenemezse önceki veri geri konacaktır. Öğrenci dosyasında istenirse teklif, kabul, tamamlanan yardım sayıları ve konulara göre deneyim de bulunabilecektir; tutarsız geçmiş satırı reddedilecektir.

Program açılırken `ornek_veri` klasöründeki iki dosyayı kendiliğinden ekleyecektir. Bu yolla gelen kayıtlar kullanıcının işlemi sayılmayacak, geri alma yığınına yazılmayacaktır. Örnek öğrencilerin geçmişi de sentetik olacaktır: her kişiye rastgele bir kabul ve tamamlama eğilimi verilecek, sayılar bundan üretilecektir.

En fazla iki model saklanacaktır: kullanılan ve bir önceki. Sürüm alanı üç biçimi ayırt edecektir: sürüm 1 önceki tasarımın, sürüm 2 ön denemedeki 16-8-1 ağının, sürüm 3 bu tasarımın biçimidir. İlk ikisi de okunabilecektir. Sürüm 2'de kayıtlar ve kişi geçmişi korunacak, model 32-32-2 yapısına uymadığı için başlangıç ağırlıkları kullanılacaktır. Bu dosyadaki geri bildirimlerde bütün girdiler bulunmadığından bunlar "eksik" işaretlenecek ve eğitime alınmayacaktır.

Dosya biçiminin geriye uyumlu olması için sürüm alanı ilk okunan bilgilerden biridir. Program önce imzayı, sonra sürümü denetler. Sürüm 1 ise yalnızca profil ve talepler okunur; destekçi eki için sayaçlar 0, saat maskesi boş ve model için başlangıç ağırlıkları atanır. Boş saat maskesiyle C bayrağı 0 olacağından, kullanıcıya boş saatlerini girmesi hatırlatılır.

### 3.2.3. VERİ SÖZLÜĞÜ

Bütün kayıtlar 32 bitlik sözcüklerden oluşur. Aşağıdaki tablolar sözcük sırasını ve bit alanlarını tanımlar.

**Destekçi eki (11 sözcük, 44 bayt)**

| Sözcük | Alan | Biçim |
|---|---|---|
| 0 | Öğrenci numarası | uint32 |
| 1–3 | Haftalık boş saatler | 80 bit: 5 gün × 16 saat; son 16 bit boş |
| 4 | Durum | 31–16 yetkinlik maskesi, 15–9 sınav günleri, 7–0 aktif görev |
| 5 | Son iki kabul günü | 31–16 önceki, 15–0 son; gün numarası |
| 6 | Öneri sayısı | uint32 |
| 7 | Kabul sayısı | uint32 |
| 8 | Tamamlama sayısı | uint32 |
| 9–10 | Kategori deneyimi | 16 kategori × 4 bit; 15'te doyar |

**Geri bildirim (11 sözcük, 44 bayt)**

| Sözcük | Alan | Biçim |
|---|---|---|
| 0 | Talep numarası | uint32 |
| 1 | Öğrenci numarası | uint32 |
| 2 | Sonuç ve kategori | 7–0: 0 ret, 1 yarıda kaldı, 2 tamamlandı, 3 bekliyor; 15–8: kategori; 16: eksik işareti |
| 3–10 | Öznitelikler | 32 × int8, öneri anındaki değer |

**Model (1.434 sözcük, 5.736 bayt)**

| Sözcük | Alan | Biçim |
|---|---|---|
| 0 | Model sürümü | uint32 |
| 1 | Veri tohumu | uint32 |
| 2–257 | Birinci katman ağırlıkları | 1.024 × int8 |
| 258–273 | İkinci katman ağırlıkları | 64 × int8 |
| 274–305 | Birinci katman biasları | 32 × int32 |
| 306–307 | İkinci katman biasları | 2 × int32 |
| 308–311 | Ölçekler | Her katman için çarpan ve kaydırma |
| 312–1433 | Kayan noktalı parametreler | 1.122 × float32; yalnızca eğitimde kullanılır |

**Bellekte tutulan talep kaydı**

| Alan | Tür | Geçerli değer |
|---|---|---|
| Talep no | uint32 | 1–4095 |
| Paket | uint32 | 3.2.1'deki biçim |
| Açılış günü | uint32 | 0 ve üzeri |
| Durum | uint8 | 00, 01, 10, 11 |
| Seçilen destekçi | uint32 | Eşleşme yoksa 0 |
| Reddedenler | Bağlı liste | Aynı talep için yeniden önerilmeyecek numaralar |

### 3.2.4. MODÜLLER VE ARAYÜZLERİ

@@SEKIL modul

Modüller yalnızca alt katmandaki modülleri çağıracaktır. KDA-S, öğrenci veya talep kavramını bilmeyecek; yalnızca matris ve boyut alacaktır. Bu ayrım dizinin rastgele matrislerle tek başına sınanmasını sağlayacaktır.

**Yeni modüllerin temel işlevleri**

| İşlev | Girdi | Çıktı |
|---|---|---|
| `AdayDegerlendir` | Talep, destekçi, mesafe, gün, geçmiş | Uygunluk veya elenme nedeni, 32 int8 öznitelik |
| `AgPuanla` | Öznitelik matrisi, aday sayısı | Sıralama değeri ve 0–255 arası puan |
| `SistolikDizi::calistir` | İş tanımlayıcısı, girdi, ağırlık, bias | int32 matris, çevrim sayısı, hata kodu |
| `AgEgit` | Örnekler, başlangıç ağırlıkları, tohum | Eğitilmiş model ve doğrulama hatası |
| `YenidenEgit` | Mevcut model, gerçek sonuçlar | Aday model, kabul veya ret, iki hata |
| `Int8Donustur` | Kayan noktalı model, ölçek verisi | Tam sayı model |
| `DayanismaMotoru::oner` | Talep no (0: en öncelikli) | En çok üç kart, elenme sayıları, KDA-S ölçümü |
| `DayanismaMotoru::sec`, `reddet`, `sonuclandir` | Talep, destekçi, sonuç | Başarı veya hata metni; geri bildirim kaydı |
| `DayanismaMotoru::teklifGonder` | Talep no (0: teklifi olmayan en öncelikli) | Seçilen kişi, sıradaki adaylar |
| `DayanismaMotoru::teklifCevap` | Talep no, kabul veya ret | Eşleşme ya da yeni teklif |
| `AnlamCikar` | Cümle | Kategori, aciliyet, bina, üç güven yüzdesi, KDA-S ölçümü |
| `DayanismaMotoru::ustlen` | Talep no, öğrenci | Eşleşme veya neden yapılamadığı |
| `DayanismaMotoru::bildir` | Talep no, yardım eden | Onay bekleyen iş veya hata metni |
| `DayanismaMotoru::geriAl` | – | Geri alınan işlemin özeti |
| `DayanismaMotoru::uygunIsler` | Öğrenci | O kişi için puana göre sıralı açık işler |
| `CsvYukle` | Dosya içeriği | Eklenen, güncellenen ve atlanan satırlar |

İşlevler başarısız olduğunda `false` veya hata kodu döndürecek, motorun hata metni kullanıcıya gösterilecektir.

### 3.2.5. EŞLEŞTİRME İŞLEMİNİN SIRASI

@@SEKIL sira

Şekil tek bir talebin eşleştirilmesini gösterir. Puanlama sırasında hiçbir kalıcı kayıt değişmeyecektir. Destekçinin sayaçları ve geçmişi ancak cevap verdiğinde güncellenecektir. Bekleyen teklif, açık talebin kaydındaki destekçi alanında saklanacak; dosya yeniden açıldığında kişinin girdileri güncel güne göre hesaplanacak, kişi uygun değilse teklif düşecektir. Böylece program kapatılırsa veya puanlama başarısız olursa geri alınması gereken yarım bir işlem kalmaz.

## 3.3. MYM205 DONANIM VE ASSEMBLY MODÜLLERİ TASARIMI

| Yordam | Başlıca komutlar | Görevi |
|---|---|---|
| `Paketle_ASM`, `Coz_ASM` | `SHL`, `SHR`, `AND`, `OR` | Alanları 32 bitlik pakete yerleştirme ve çözme |
| `EslesmeUygunMu_ASM` | `TEST`, koşullu atlama | Boole uygunluk kapısı |
| `OncelikPuani_ASM` | `IMUL`, `ADD`, `SUB`, `NEG` | Talebin öncelik puanı |
| `OpcodeYonlendir_ASM` | `CMP`, `JE`, `JMP` | Komutu ilgili modüle yönlendirme |
| `NoronTopla_ASM` | `MOVSX`, `IMUL`, `ADD` | int8 çarp-topla ve bias |
| `OrtakSaat_ASM` | `AND`, `SHR`, `ADC` | İki kişinin ortak boş saatini sayma |

### 3.3.1. ENCODER / DECODER (PAKETLE_ASM VE COZ_ASM) TASARIMI

Kodlayıcı her alanı maskeleyip yerine kaydıracak, `OR` ile birleştirecektir. Çözücü ters sırayla kaydırıp maskeleyecektir.

**Paketleme örneği: (3, 12, 45, 6, 5)**

| Adım | İşlem | EAX |
|---|---|---|
| 1 | Kategori 28 bit sola kaydırılır | `0x30000000` |
| 2 | Aciliyet 24 bit sola kaydırılıp `OR` ile eklenir | `0x3C000000` |
| 3 | Bina 16 bit sola kaydırılıp eklenir | `0x3C2D0000` |
| 4 | Dönem 8 bit sola kaydırılıp eklenir | `0x3C2D0600` |
| 5 | Bayraklar eklenir | `0x3C2D0605` |

Alanlar Assembly bloğuna girmeden önce maskelenir: kategori ve aciliyet `0x0F`, diğerleri `0xFF`.

Çözme işlemi bilgiyi kaybetmez; her alan kendine ayrılmış bitlerde kalır. Maskeleme, sınırı aşan bir değerin komşu alanı bozmasını önler. Örneğin 18 değerindeki aciliyet maskelenmezse kategori alanına taşar. Bu nedenle maskeleme güvenlik amacıyla da gereklidir, ancak geçersiz değer kullanıcıya önceden bildirilmelidir.

### 3.3.2. BOOLE AKRAN EŞLEŞTİRME FONKSİYONU, 16 DURUMLUK DOĞRULUK TABLOSU VE KARNAUGH HARİTASI

```text
F = A·B·D + A·B·D' + C·B·D'
  = A·B·(D + D') + C·B·D'
  = B·(A + C·D')
```

Karnaugh haritası:

| AB \ CD | 00 | 01 | 11 | 10 |
|---|---|---|---|---|
| **00** | 0 | 0 | 0 | 0 |
| **01** | 0 | 0 | 0 | 1 |
| **11** | 1 | 1 | 1 | 1 |
| **10** | 0 | 0 | 0 | 0 |

11 satırındaki dörtlü grup A·B terimini, 10 sütunundaki ikili grup B·C·D' terimini verir.

F değeri şu durumlarda 1'dir: B = 1 iken A = 1 (4 durum) veya A = 0, C = 1, D = 0 (1 durum). 16 durumun 5'i uygundur. Bu fonksiyon Uyum Ağı'ndan önce çalışacak ve ağ tarafından değiştirilemeyecektir.

**F(A, B, C, D) doğruluk tablosu**

| A | B | C | D | F | Açıklama |
|---|---|---|---|---|---|
| 0 | 0 | 0 | 0 | 0 | Yetkinlik yok |
| 0 | 0 | 0 | 1 | 0 | Yetkinlik yok |
| 0 | 0 | 1 | 0 | 0 | Yetkinlik yok |
| 0 | 0 | 1 | 1 | 0 | Yetkinlik yok |
| 0 | 1 | 0 | 0 | 0 | Ne bölge ne saat uyumlu |
| 0 | 1 | 0 | 1 | 0 | Ne bölge ne saat uyumlu |
| 0 | 1 | 1 | 0 | 1 | Saat uyumlu, sınav yok |
| 0 | 1 | 1 | 1 | 0 | Farklı bölge ve sınav var |
| 1 | 0 | 0 | 0 | 0 | Yetkinlik yok |
| 1 | 0 | 0 | 1 | 0 | Yetkinlik yok |
| 1 | 0 | 1 | 0 | 0 | Yetkinlik yok |
| 1 | 0 | 1 | 1 | 0 | Yetkinlik yok |
| 1 | 1 | 0 | 0 | 1 | Aynı bölge |
| 1 | 1 | 0 | 1 | 1 | Aynı bölge |
| 1 | 1 | 1 | 0 | 1 | Aynı bölge, saat uyumlu |
| 1 | 1 | 1 | 1 | 1 | Aynı bölge |

Sadeleştirilmiş ifade bir `NOT`, iki `AND` ve bir `OR` ile hesaplanabilir. Ham ifadede üç çarpım teriminin ayrı ayrı oluşturulması gerekir. Kazanç yalnızca kapı sayısındadır; iki ifadenin sonucu 16 durumda da aynıdır.

### 3.3.3. ÖNCELİK PUANI ARİTMETİK MODÜLÜ (ONCELİKPUANİ_ASM)

```text
puan = max(0, aciliyet × 10 + bekleme + (refakat ? 30 : 0) − |bina_talep − bina_destekçi|)
```

Örnek: aciliyet 12, bekleme 3, binalar 45 ve 40 → 118. Puan, Max-Heap'teki talep sırasını belirleyecektir. `bina_destekçi`, en yakın uygun adayın binasıdır; aday yoksa fark 0 alınır.

**Öncelik puanı örnekleri**

| Aciliyet | Bekleme | Refakat | Bina farkı | Hesap | Puan |
|---|---|---|---|---|---|
| 12 | 3 | Hayır | 5 | 120 + 3 − 5 | 118 |
| 12 | 3 | Evet | 5 | 120 + 3 + 30 − 5 | 148 |
| 15 | 0 | Hayır | 0 | 150 | 150 |
| 8 | 10 | Evet | 20 | 80 + 10 + 30 − 20 | 100 |
| 1 | 0 | Hayır | 200 | 10 − 200 | 0 |

Formüldeki bina farkı gerçek yol uzunluğu değildir. Ortak proje dokümanındaki tanım korunduğu için talep sırasında kullanılmaya devam edecektir. Destekçi seçiminde ise Dijkstra mesafesi kullanılacaktır. Böylece formülün bilinen zayıflığı kişi seçimine taşınmaz.

### 3.3.4. MUX/DEMUX YÖNLENDİRİCİ, FLİP-FLOP SAYAÇLAR, L1 ÖN BELLEK VE UYGULAMA BORU HATTI

- **MUX/DEMUX:** İşlem kodu ilgili modülü seçecektir.
- **Sayaçlar:** Talep, eşleşme, süren ödünç, teslim ve geri alma sayılır. KDA-S çevrimlerini dizinin kendi ölçüm kaydı tutar.
- **L1 ön bellek:** 16 satır; indeks `no AND 0x0F`, etiket `no SHR 4`.
- **Uygulama boru hattı:** Al, çöz, yürüt, bellek, geri yaz. KDA-S çağrısı yürüt aşamasında yapılacaktır.

**L1 ön bellek örneği**

| Sıra | İstenen numara | Satır | Etiket | Sonuç |
|---|---|---|---|---|
| 1 | 1001 | 9 | 62 | Iska, satır doldurulur |
| 2 | 1001 | 9 | 62 | İsabet |
| 3 | 1017 | 9 | 63 | Iska, 1001'in yerine geçer |
| 4 | 1001 | 9 | 62 | Iska, çakışma nedeniyle |
| 5 | 1002 | 10 | 62 | Iska, farklı satır |

1001 ve 1017'nin farkı 16 olduğundan ikisi aynı satıra düşer. Bu örnek doğrudan eşlemeli ön belleğin zayıf yönünü gösterir. Hash tablosu, ıska durumunda her zaman doğru kaydı sağlar; ön bellek yalnızca erişimi hızlandırır ve tek veri kaynağı olamaz.

### 3.3.5. NÖRON VE ORTAK SAAT YORDAMLARI

`NoronTopla_ASM`, bir nöronun ağırlıklı toplamını x86'da hesaplayacaktır. KDA-S sonuçlarını doğrulamakta ve tek çarpıcılı yaklaşımı göstermekte kullanılacaktır. Çekirdek döngüsü:

```text
dongu:
    movsx eax, byte ptr [esi]    ; işaretli 8 bit girdi
    movsx ebx, byte ptr [edi]    ; işaretli 8 bit ağırlık
    imul  eax, ebx
    add   edx, eax               ; 32 bit toplam
    inc   esi
    inc   edi
    dec   ecx
    jnz   dongu
```

`OrtakSaat_ASM`, iki saat maskesine `AND` uygulayacak, kalan 1 bitlerini `SHR` ve `ADC` ile sayacaktır.

İki yordamın ön sürümü MSVC x86 ile derlenmiş, 100.000 rastgele girdide C++ ile aynı sonucu vermiştir. En uç toplam olan 16 × (−128) × (−128) = 262.144 de doğru hesaplanmıştır.

## 3.4. MYM203 BELLEK İÇİ VERİ YAPILARI VE ALGORİTMALAR TASARIMI

| Yapı | Projedeki görevi | Temel işlem maliyeti |
|---|---|---|
| Dizi | L1, ağırlıklar, PE dizisi, sigmoid tablosu, geri bildirim defteri | Erişim O(1) |
| Yığın | Geri alma | O(1) |
| Dairesel kuyruk | Bekleme sırası; konsolda uzunluğu gösterilir | O(1) |
| Tek yönlü liste | Açık talepler | Arama O(n) |
| Çift yönlü liste | Tamamlanan paylaşımlar | Düğümden iki yöne geçiş O(1) |
| Dairesel liste | Yalnız testlerde; ana akışta kullanılmayacak | Sona ekleme O(1) |
| Hiyerarşik ağaç | Fakülte, bölüm, ders, materyal | Dolaşma O(n) |
| BST | AVL ile karşılaştırma | En kötü O(n) |
| AVL | Kaynak kataloğu | O(log n) |
| Max-Heap | Talep sırası | Tepe O(1), ekleme/çıkarma O(log n) |
| Hash (başlangıçta N = 101, doldukça büyür) | Profil ve destekçi kayıtları | Ortalama O(1) |
| Graf | Kampüs yolları | Dijkstra O(V²), BFS O(V + E) |

### 3.4.1. DOĞRUSAL VERİ YAPILARI, DİZİLER VE ÖZYİNELEME TASARIMI

- **Geri alma:** Yığın kaydı, önceki talep durumunu, seçilen destekçiyi ve geri bildirim numarasını tutacaktır. Geri almada görev sayısı ve eğitim kaydı da eski hâline dönecektir.
- **Eğitilmiş modele giren kayıt:** Geri alınan sonuç daha önce eğitimde kullanıldıysa, sonraki eğitim bu kayıt çıkarılarak yapılacaktır.
- **Özyineleme:** Ağaç yüksekliği, düğüm sayısı ve ağaç dolaşmaları özyinelemeli olacaktır.

**Yığın kaydının alanları**

| Alan | Talep ekleme | Eşleştirme | Ret | Bitti bildirimi | Sonuç |
|---|---|---|---|---|---|
| İşlem türü | EKLE | EŞLEŞTİR | RET | BİLDİR | SONUÇ |
| Talebin önceki hâli | Var | Var | Var | Var | Var |
| Destekçi no ve önceki sayaçları | – | Var | Var | Var | Var |
| Geri bildirim | – | Eklenen kaydın numarası | Eklenen kaydın numarası | Kaydın önceki hâli | Kaydın önceki hâli |

```text
GERI_AL():
    yığın boşsa → bilgi ver, çık
    k = yığından al
    k.tür EKLE ise            → talebi sil, çık
    talep = k'deki önceki talep; destekçinin sayaçlarını geri yükle
    k.tür EŞLEŞTİR veya RET   → eklenen geri bildirimi sil
    k.tür BİLDİR veya SONUÇ   → geri bildirimi önceki hâline (bekliyor) döndür
    kategori sayaçlarını ve kişi geçmişlerini defterden yeniden hesapla
```

Heap ayrıca saklanmayacak; liste her istendiğinde açık taleplerden kurulacaktır. L1 yalnızca profil paketini tutacağından geri almada değişmeyecektir.

Sayaçların yalnızca bir azaltılması yerine eski değerlerin geri yüklenmesi seçilmiştir. Böylece doyuma ulaşmış kategori deneyimi gibi alanlarda bilgi kaybı oluşmaz.

### 3.4.2. AĞAÇLAR (HİYERARŞİK, BST, AVL), MAX-HEAP VE HASH TABLOSU TASARIMI

AVL, dört döndürmeyle (LL, RR, LR, RL) dengelenecektir. 1–100 sıralı eklemede BST yüksekliği 100, AVL yüksekliği 7 olacaktır.

Max-Heap anahtarı, Assembly öncelik puanını ve açılış sırasını birleştirecektir:

```text
puan    = min(OncelikPuani_ASM(...), 2047)
anahtar = puan × 2^20 + (2^20 − 1 − talep_no)
```

- Refakat talebi formülde 30 ek puan alır, bekleyen talebin puanı her gün 1 artar.
- Eşit puanda küçük talep numarası, yani önce açılan talep öne geçer.
- En büyük anahtar 2^31 − 1'dir ve işaretli 32 bite sığar.

Gün veya en yakın uygun aday değiştiğinde heap yeniden kurulacaktır. Bu işlem, talepler tek tek eklenerek O(n log n) sürer. En yakın uygun aday bulunurken binalar yakından uzağa taranır ve ilk uygun uzaklıkta durulur; bu yüzden çoğu talepte bütün destekçilere bakılmaz.

**Heap anahtarı örneği**

| Talep no | Puan | Anahtar | Çekilme sırası |
|---|---|---|---|
| 21 | 148 | 156.237.802 | 1 |
| 17 | 123 | 130.023.406 | 2 |
| 30 | 123 | 130.023.393 | 3 |
| 12 | 100 | 105.906.163 | 4 |

17 ve 30 numaralı taleplerin puanı eşittir. Önce açılan 17 numaralı talebin anahtarı daha büyük olduğundan önce çekilir. Anahtarın üst bitleri puanı, alt 20 biti açılış sırasını taşır.

```text
HEAP_YENIDEN_KUR(bugün):
    heap'i boşalt
    her AÇIK talep t için
        b = en yakın uygun adayın binası; aday yoksa t.bina
        p = min(OncelikPuani_ASM(t.aciliyet, bugün − t.açılış, t.refakat, t.bina, b), 2047)
        heap.ekle(p × 2^20 + (2^20 − 1 − t.no), t.no)
```

### 3.4.3. KAMPÜS GRAFI, ENGELSİZ DİJKSTRA VE BFS ROTA TASARIMI

Graf en fazla 256 bina içerecek, her kenar mesafe ve engelsiz bilgisi taşıyacaktır.

- **Normal rota:** Dijkstra bütün kenarları kullanacaktır.
- **Engelsiz rota:** Dijkstra engelsiz olmayan kenarları atlayacaktır.
- **En az durak:** BFS ayrı bir seçenek olarak kalacaktır.
- **Aday mesafeleri:** Dijkstra talep binasından bir kez çalışır, bütün adayların mesafesi bu sonuçtan okunur. Sonuç, bina ve engelsiz seçeneğine göre saklanır; harita değişince silinir.

Engelsiz rota gereken talepte yolu bulunmayan destekçi elenecektir.

@@SEKIL graf

**B0'dan bütün binalara Dijkstra adımları (normal rota)**

| Adım | Kesinleşen | B1 | B2 | B3 | B4 |
|---|---|---|---|---|---|
| Başlangıç | B0 (0) | 40 | 120 | ∞ | 160 |
| 1 | B1 (40) | 40 | 120 | 90 | 160 |
| 2 | B3 (90) | 40 | 120 | 90 | 160 |
| 3 | B2 (120) | 40 | 120 | 90 | 160 |
| 4 | B4 (160) | 40 | 120 | 90 | 160 |

**Aynı grafta rota seçenekleri**

| Hedef B3 | Yol | Uzunluk |
|---|---|---|
| Normal Dijkstra | B0 – B1 – B3 | 90 m |
| Engelsiz Dijkstra | B0 – B4 – B3 | 260 m |
| Engelsiz ikinci seçenek | B0 – B2 – B3 | 290 m |

Engelsiz modda B1'e giden kenarlar kullanılamadığı için B1'e ulaşılamaz. B1'de bulunan bir destekçi, refakat talebinde aday listesinden çıkarılır.

```text
TUM_MESAFELER(kaynak, engelsiz, uzaklık[256], önceki[256]):
    bütün uzaklıkları sonsuz yap; uzaklık[kaynak] = 0
    256 kez tekrarla
        u = ziyaret edilmemiş en yakın bina; yoksa bitir
        u'yu ziyaret edildi yap
        u'nun her kenarı (v, m, e) için
            engelsiz istenmiş ve e = 0 ise atla
            uzaklık[u] + m < uzaklık[v] ise uzaklık[v] ve önceki[v] güncelle
```

`önceki` dizisi yolu geriye doğru kurmak içindir. Rota istendiğinde Dijkstra, seçilen adayın binasından talep binasına bir kez daha çalıştırılır; uzunluğun öneri kartındaki mesafeyle aynı olduğu test edilecektir.

### 3.4.4. ÖZNİTELİK ÇIKARMA TASARIMI

Her değer üst sınırında kırpılıp en yakın tam sayıya yuvarlanarak 0–127 aralığına ölçeklenir: `x = yuvarla(min(değer, üst) × 127 / üst)`. Yalnızca kişinin kabul ve tamamlama farkı eksi olabilir (−127–127).

| Öznitelik | Kaynak yapı | Üst sınır |
|---|---|---|
| Aciliyet | Paket | 15 |
| Bekleme günü | Talep kaydı | 30 |
| Mesafe | Dijkstra dizisi | 2000 m |
| Ortak boş saat | Saat maskeleri | 20 |
| Dönem farkı | Paketler | 8 |
| Aktif görev | Destekçi kaydı | 5 |
| Kabul ve tamamlama oranı | Destekçi sayaçları | %100 |
| Kategori deneyimi | Destekçi kaydı | 15 |
| Bayraklar, laboratuvar ve mentörlük kategorisi | Paket | 0 veya 127 |
| Yeterli ortak saat | Saat maskeleri | 6 |
| Ustalık | Kategori deneyimi | 3 |
| Yakın mesafe | Dijkstra dizisi | 1000 m |
| Kişi ve kampüs geçmişi (11 değer) | Geri bildirim defteri | 3.6.1 |

Kategori zorluğu, o kategoride tamamlanmayan taleplerin oranıdır. Geçmişi olmayan destekçinin oranları 64 (nötr) alınacak, böylece yeni gönüllüler baştan cezalandırılmayacaktır.

Oranların hesabında `(kabul + 1) / (öneri + 2)` ve `(tamamlama + 1) / (sonuçlanan kabul + 2)` kullanılır. Süren görevler henüz başarısız sayılmaz. Geçmişi olmayan kişide sonuç 0,5'tir. Bir kez kabul etmiş kişinin oranı da hemen %100 olmaz, 2/3 olur. Bu düzeltme, az sayıda sonuca aşırı güvenilmesini önler.

Sınır değerlerin seçimi bilgi kaybına yol açabilir. Örneğin 2000 m ile 3000 m aynı değere kırpılır. Bu aralıkta kabul olasılığı zaten düşük olduğundan kayıp kabul edilebilir görülmüştür. Gerçek kampüste en uzun yol farklıysa üst sınır eğitimden önce değiştirilecektir.

### 3.4.5. ADAY LİSTELEME ALGORİTMASI

```text
ADAYLARI_LISTELE(t, bugün):
    TUM_MESAFELER(t.bina, t.refakat, uzaklık, önceki)
    her destekçi d için
        d başka bir teklife cevap vermediyse             → ele (başka teklifte)
        d talebi açan kişi ise veya t'yi reddettiyse      → ele
        uzaklık[d.bina] sonsuz ise                       → ele (yol yok)
        d.aktif_görev ≥ 5 ise                            → ele (görev sınırı)
        A = bölge[d.bina] == bölge[t.bina]
        B = (d.yetkinlik >> t.kategori) AND 1
        C = OrtakSaat_ASM(t.saat, d.saat) > 0
        D = d.bugün_sınavı_var
        EslesmeUygunMu_ASM(A, B, C, D) = 0 ise           → ele (uygun değil)
        d'yi aday dizisine ekle
    haftalık sınırı aşmayan aday varsa, aşanları listeden çıkar
    aday dizisini döndür
```

Her eleme nedeninin sayısı tutulacaktır. Aday bulunamadığında her nedenin sayısı ekranda gösterilir: reddeden, yolu olmayan, görev sınırı dolu, yetkin olmayan, Boole kapısından geçmeyen, haftalık sınırdaki ve başka bir teklife henüz cevap vermemiş kişiler.

Aday sayısı 255'i aşarsa liste birden çok yığın hâlinde puanlanacaktır. Yığınlar aynı ağırlıkları kullandığından sonuç değişmez.

### 3.4.6. KARMAŞIKLIK VE BELLEK HESABI

**Bir önerinin adım maliyetleri**

| Adım | Karmaşıklık | 256 bina ve 200 destekçide |
|---|---|---|
| En öncelikli talebi çekme | O(log n) | 1000 talepte yaklaşık 10 düzey |
| Bütün mesafeler | O(V² + E) | En fazla yaklaşık 65.536 karşılaştırma ve kenarlar |
| Aday listeleme | O(D) | 200 destekçi |
| Öznitelik çıkarma | O(K × 32) | K aday için 32 değer |
| Uyum Ağı | O(K × 1.088) | 32 adayda 34.816 çarp-topla |
| İlk üçü seçme | O(K) | Tek geçiş |

**Yaklaşık bellek kullanımı**

| Veri | Hesap | Boyut |
|---|---|---|
| Profil ve destekçi eki | 200 × (8 + 44) bayt | 10,4 KB |
| Geri bildirimler | 4096 × 44 bayt | 180,2 KB |
| Saklanan mesafeler (en çok) | 2 × 256 × 256 × 4 bayt | 524,3 KB |
| 32 adayın öznitelikleri | 32 × 32 bayt | 1,0 KB |
| İki model | 2 × 5.736 bayt | 11,5 KB |

Boyutlar ham veri içindir; bağlı liste göstericileri ve bellek ayırma yükü dahil değildir. Bu veri miktarı, dış bir veri tabanı olmadan bellekte çalışmayı mümkün kılmaktadır.

## 3.5. KDA-S SİSTOLİK DİZİ TASARIMI

### 3.5.1. TEMEL YAPI

| Özellik | Karar |
|---|---|
| Dizi | 8×8, toplam 64 işlem elemanı (PE) |
| Veri düzeni | Ağırlık sabit (weight-stationary) |
| Ağırlık ve girdi | int8 |
| Toplam | int32 |
| Veri yönü | Girdiler sağa, kısmi toplamlar aşağıya akar |

Her PE bir ağırlık tutacak ve her çevrimde aynı işlemi yapacaktır:

```text
girdi_sağ(t+1)   = girdi_sol(t)
toplam_alt(t+1)  = toplam_üst(t) + ağırlık × girdi_sol(t)
```

Girdi satırları birer çevrim kaydırılarak verilecektir. Böylece her kısmi toplam, ihtiyaç duyduğu girdiyle doğru PE'de buluşacaktır. Ara sonuçlar belleğe yazılmadan komşu PE'ye geçecektir.

Taşma denetimi: Bir işte en fazla 64 çarpım toplanacaktır. En büyük mutlak değer 64 × 128 × 128 = 1.048.576 olup int32 sınırının çok altındadır.

**Bir PE'nin içeriği**

| Parça | Genişlik | Görev |
|---|---|---|
| Ağırlık yazmacı | 8 bit | Karo boyunca sabit kalır |
| Girdi yazmacı | 8 bit | Girdiyi sağdaki PE'ye taşır |
| Toplam yazmacı | 32 bit | Kısmi toplamı alttaki PE'ye taşır |
| Çarpıcı | 8 × 8 → 16 bit | İşaretli çarpım |
| Toplayıcı | 32 bit | Üstten gelen toplama ekleme |

64 PE'nin yazmaçları toplam 64 × (8 + 8 + 32) = 3.072 bit, yani 384 bayt tutar. Benzetimde bütün PE'lerin yeni değeri eski değerlerden hesaplanacak, sonra birlikte güncellenecektir. Aksi hâlde bir PE aynı çevrimde komşusunun yeni değerini görür ve veri iki adım ilerlemiş olur.

### 3.5.2. DENETİM: RISC VE CISC'TEN FARKI

KDA-S'de program sayacı, genel amaçlı yazmaç kümesi ve komut çözme aşaması olmayacaktır. x86 bir **iş tanımlayıcısı** yazacak, sonlu durum makinesi işi baştan sona yürütecektir:

`BOŞTA → AĞIRLIK YÜKLE → AKIT → BOŞALT → BİTTİ`

| Bit | Alan | Anlamı |
|---|---|---|
| 31–28 | AĞ | 0: Uyum Ağı, 1: Anlam Ağı, 2–15: ayrılmış |
| 27–24 | KATMAN | Katman numarası |
| 23–16 | YIĞIN | Birlikte işlenecek aday sayısı (1–255) |
| 15–8 | GİRİŞ | Katmanın girdi sayısı |
| 7–0 | ÇIKIŞ | Katmanın çıktı sayısı |

**Sınırlar:** Ana işlemci x86 olduğundan sistemin tamamı için "CISC içermez" denmeyecektir. RISC/CISC dışında olan, KDA-S hızlandırıcısıdır. Google'ın ilk TPU'su CISC tarzı komutlar kullanır; KDA-S ondan sistolik dizi fikrini alacak, komut kümesini almayacaktır.

**Durum makinesinin geçişleri**

| Durum | Yapılan iş | Sonraki duruma geçiş |
|---|---|---|
| BOŞTA | Tanımlayıcı beklenir | Geçerli tanımlayıcı geldiğinde |
| AĞIRLIK YÜKLE | Her çevrimde bir satır yüklenir | 8 çevrim sonunda |
| AKIT | Her çevrimde yeni bir aday diziye girmeye başlar | Son aday ilk PE satırına girdiğinde |
| BOŞALT | Gecikmeli girdiler tamamlanır, kalan toplamlar alınır | Son sonuç alındığında |
| BİTTİ | Çevrim sayısı yazılır | x86 sonucu okuduğunda |

Tanımlayıcıda ağ veya katman geçersizse, yığın 0 ise ya da girdi 1–64, çıktı 1–8 aralığının dışındaysa iş başlatılmayacak ve hata kodu döndürülecektir. Örneğin Uyum Ağı'nın ilk katmanını 32 adayla çalıştıran tanımlayıcı `0x00202008` olur: ağ 0, katman 0, yığın 32, giriş 32, çıkış 8.

### 3.5.3. ÇEVRİM HESABI

Girdi sayısı 8'i aşan katmanlar 8'lik karolara bölünecektir. Dizide 8 sütun olduğundan 32 nöronluk gizli katman, 8'er nöronluk dört iş olarak çalıştırılır. Çıkış katmanı beşinci iştir. B adaylık yığın ve C çıktı için:

```text
karo çevrimi = 8 (ağırlık yükleme) + B + 8 + C − 2
```

| Ağ | Yığın (B) | Çarp-topla | KDA-S çevrimi | Tek çarpıcıya göre | PE doluluğu |
|---|---|---|---|---|---|
| Uyum 32-32-2 | 1 | 1.088 | 436 | 2,5× | %3,9 |
| Uyum 32-32-2 | 8 | 8.704 | 576 | 15,1× | %23,6 |
| Uyum 32-32-2 | 32 | 34.816 | 1.056 | 33,0× | %51,5 |
| Uyum 32-32-2 | 64 | 69.632 | 1.696 | 41,1× | %64,1 |

Çevrimler yukarıdaki formülle hesaplanmıştır. Formül, rastgele int8 matrislerle çalışan çevrim düzeyindeki bir ön modelle doğrulanmıştır; matris sonuçları doğrudan çarpımla aynıdır. Kıyas noktası, çevrim başına bir çarp-topla yapan varsayımsal birimdir. Bias, ReLU ve ölçekleme gecikmesi dahil değildir. Bunlar benzetim çevrimleridir, bilgisayardaki gerçek süreyi göstermez.

**Tasarım sonucu:** Dizi tek adayda verimsizdir. Bu nedenle adaylar tek tek değil, yığın hâlinde puanlanacaktır.

**32 aday için Uyum Ağı'nın çevrim dağılımı**

| Karo | İş | Yükleme | Akıtma ve boşaltma | Toplam |
|---|---|---|---|---|
| 1–16 | Gizli katman: 4 iş × 4 karo | 128 | 736 | 864 |
| 17–20 | Çıkış katmanı: 4 karo | 32 | 160 | 192 |
| **Toplam** | | **160** | **896** | **1.056** |

Aday sayısı büyüdükçe ağırlık yükleme ve boşaltma maliyeti daha çok adaya bölünür. Çıkış katmanında dizinin yalnızca iki sütunu kullanıldığı için doluluk %100'e ulaşamaz. Sekiz adayın altındaki işlerde x86 yordamı daha basit bir seçenektir; iki yol da desteklenecektir.

### 3.5.4. ÇEVRİM ÇEVRİM ÇALIŞMA ÖRNEĞİ

Akışı elle izleyebilmek için 3×3'lük küçük bir dizi kullanılmıştır. İki aday satırı X, ağırlıklar W ile çarpılır:

```text
X = | 5  2  1 |      W = | 1   2   0 |      X·W = | 11  12   5 |
    | 3  4  2 |          | 3  −1   2 |            | 15  10  10 |
                         | 0   4   1 |
```

**PE satırlarındaki kısmi toplamlar**

| Çevrim | Verilen girdiler | 1. satır | 2. satır | 3. satır | Çıkan sonuç |
|---|---|---|---|---|---|
| 1 | 5, –, – | 5, 0, 0 | 0, 0, 0 | 0, 0, 0 | – |
| 2 | 3, 2, – | 3, 10, 0 | 11, 0, 0 | 0, 0, 0 | – |
| 3 | –, 4, 1 | 0, 6, 0 | 15, 8, 0 | 11, 0, 0 | 11 |
| 4 | –, –, 2 | 0, 0, 0 | 0, 2, 4 | 15, 12, 0 | 15 ve 12 |
| 5 | –, –, – | 0, 0, 0 | 0, 0, 8 | 0, 10, 5 | 10 ve 5 |
| 6 | –, –, – | 0, 0, 0 | 0, 0, 0 | 0, 0, 10 | 10 |

İkinci girdi sütunu bir, üçüncü sütun iki çevrim gecikmeli verilir. Bu kaydırma sayesinde 5 × 1 ile başlayan toplam, bir çevrim sonra 2 × 3 ile, sonraki çevrimde 1 × 0 ile buluşur ve 11 olur. Süre, ağırlık yükleme dışında B + R + C − 2 = 2 + 3 + 3 − 2 = 6 çevrimdir.

### 3.5.5. KAROLARA BÖLME

```text
KATMAN_CALISTIR(W[n][c], X[B][n]):
    toplam[B][c] = bias
    k = 0, 8, 16, ... < n için
        W'nin k..k+7 satırlarını diziye yükle; eksik satır ve sütunları 0 yap
        X'in k..k+7 sütunlarını kaydırarak akıt
        çıkan değerleri toplam[B][c] üzerine ekle
    toplam değerlerini ReLU ve ölçekleme birimine ver
```

32 girdili gizli katman dört karoya ayrılır. Her karonun sonucu öncekilerin üzerine eklenir. Toplama sırası int32 sınırları içinde sonucu değiştirmediğinden karolama yaklaşık değil, tam sonuç verir. Karoların boş kalan kısımlarına 0 yazılması unutulursa önceki işin ağırlıkları hesaba karışır; test listesinde bu durum özellikle sınanacaktır.

### 3.5.6. ÜÇ MİMARİNİN KARŞILAŞTIRILMASI

**x86, KDA-32 ve KDA-S**

| Özellik | x86 | KDA-32 | KDA-S |
|---|---|---|---|
| Sınıf | CISC komut kümesi | RISC | Sistolik dizi hızlandırıcısı |
| Çalışma biçimi | Gerçek işlemci | Yazılım benzetimi | Yazılım benzetimi |
| Denetim | Komut akışı | 20 komut, 5 aşamalı boru hattı | İş tanımlayıcısı ve durum makinesi |
| Çarpma | `IMUL` komutu | Komut yok; kaydır-topla yordamı | Her PE'de çarpıcı |
| Ara sonuç | Yazmaç ve bellek | 16 yazmaç ve bellek | Komşu PE |
| Paralellik | İşlemciye bağlı | Boru hattında örtüşme | Aynı çevrimde 64 PE |
| Uygun iş | Genel amaçlı | Eğitim ve komut incelemesi | Matris çarpımı |
| Uygun olmadığı iş | – | Yoğun çarpma | Dallanma, graf, dosya |

FG-16 karşılaştırmasında KDA-32'ye çarpma komutu eklenmeyecektir. Aynı küçük matris, kaydırma ve toplama komutlarıyla yazılmış bir yordamla çarpılacak ve çevrim sayısı ölçülecektir. Bu yöntem KDA-32'yi tasarlandığı biçimiyle gösterir. Sonuç yorumlanırken farkın yalnızca paralellikten değil, KDA-32'de donanım çarpıcısı bulunmamasından da kaynaklandığı yazılacaktır.

## 3.6. YAPAY ZEKA TASARIMI

### 3.6.1. UYUM AĞI

| Özellik | Karar |
|---|---|
| Soru | Bu destekçi talebi kabul edip tamamlar mı? |
| Yapı | 32 girdi, 32 gizli nöron (ReLU), 2 çıktı (sigmoid): kabul ve tamamlama |
| Uyum puanı | P(kabul) × P(kabul edilen iş tamamlanır) |
| Kullanım | Boole kapısından geçen adayların sıralanması |

Talep sırası ağın görevi değildir; `OncelikPuani_ASM` ile belirlenir. Bu ayrımın gerekçesi 3.6.7'dedir.

**Girdiler:**

1. Talep: aciliyet, bekleme günü, kategori zorluğu, refakat bayrağı.
2. Uyum: Dijkstra mesafesi, A, C ve D bayrakları, ortak boş süre, dönem farkı.
3. Destekçi: üst dönem, laboratuvar yetkisi, aktif görev sayısı, kabul oranı, tamamlama oranı, kategori deneyimi.
4. Doygun değerler: ilk 6 ortak saat, ilk 3 deneyim, ilk 1.000 metre; laboratuvar ve mentörlük kategorileri.
5. Geçmiş: yakın, orta ve uzak öneriler için kişinin kabul farkı ve öneri sayısı, kampüsün kabul oranı; ayrıca kişinin ve kampüsün tamamlama durumu.

Kişinin kabul farkı şöyle hesaplanır: k kabul, n öneri, m kampüsün aynı mesafedeki kabul oranıdır.

```text
fark = (k − n × m) / (n + 3)
```

Paydadaki 3, az sayıda sonuçla aşırı karar verilmesini önler. Bir kişinin tek reddi puanını az, art arda retleri çok değiştirir. Mesafe sınırları yaklaşık 350 ve 750 metredir.

B bayrağı girdi değildir; Boole kapısını geçen her adayda zaten 1'dir.

@@SEKIL ag

**Girdi seçiminin gerekçesi**

| Girdi grubu | Beklenen katkı |
|---|---|
| Mesafe | Uzaklık arttıkça kabulün azalması |
| Program uyumu | Ortak saatin kabul ve tamamlamayı artırması |
| Geçmiş oranlar | Gizli isteklilik ve güvenilirliğin dolaylı ölçüsü |
| Mesafeye göre kişi geçmişi | "Bu kişi uzağa gitmiyor" bilgisinin öğrenilmesi |
| Kampüs geçmişi | Simülatörden farklı davranan kampüse uyum |
| Kategori deneyimi | Benzer işi daha önce tamamlamış olma |
| Aktif görev | Yoğunluğun tamamlamayı zorlaştırması |
| Dönem ve lab yetkisi | Mentörlük ve laboratuvar işlerinde uygunluk |
| Talep bilgileri | Aynı adayın farklı talepte farklı davranması |

Aynı talebin adaylarında talep bilgileri ortaktır. Bu nedenle tek başlarına sırayı değiştiremezler; ancak gizli katmanda aday bilgileriyle birleşerek etkili olabilirler. Bu katkının gerçekten oluşup oluşmadığı 3.6.11'de sınanmıştır.

### 3.6.2. ÖĞRENME DÖNGÜSÜ

Sistem iki yolla öğrenecektir. **Geçmişten öğrenme** her sonuçtan hemen sonra çalışacaktır: ağırlıklar değişmez, ağın okuduğu kişi ve kampüs geçmişi değişir. **Yeniden eğitim** ise ağırlıkları değiştirir ve daha seyrektir.

1. Ağ, simülatörün ürettiği verilerle x86 üzerinde eğitilecektir.
2. Ağırlıklar int8'e dönüştürülüp KDA-S'ye yüklenecektir.
3. Kabul, ret ve tamamlanma sonuçları geri bildirim olarak saklanacaktır.
4. Her 32 yeni sonuçta aday bir model eğitilebilecektir.
5. Aday model, aşağıdaki iki kabul koşulunu sağlamazsa reddedilecektir.
6. Kabul edilen ağırlıklar sürüm numarasıyla `.bin` dosyasına yazılacaktır.

Yeni sonuçlar tek başına eğitim için azdır. Ön deneyde 250 örnekle eğitilen ağ %51,9, 46.254 örnekle eğitilen ağ %62,8 başarıya ulaşmıştır (3.6.11). Bu nedenle aday model sıfırdan ve yalnızca 32 sonuçla eğitilmeyecektir. Mevcut ağırlıklardan başlanacak, her eğitim adımında yeni sonuçlar simülatör verisiyle karıştırılacaktır.

**Yeniden eğitimin ayarları**

| Ayar | Değer | Gerekçe |
|---|---|---|
| Başlangıç | Mevcut ağırlıklar | Öğrenilen bilgiyi korumak |
| Veri | Davranışları farklı sanal kampüslerden 4.000 örnek ve bütün geçerli sonuçlar | Az sonuca aşırı uyumu önlemek |
| Öğrenme oranı | İlk eğitimin sekizde biri: 0,0005 | Ani değişimi önlemek |
| Geçiş sayısı | 5 | Kısa eğitim |
| Gerçek sonuçların ağırlığı | Her sonuç 2 kez | Az sayıdaki gerçek veriyi görünür kılmak |
| Sonuçların bölünmesi | 3/5 eğitim, 1/5 doğrulama, 1/5 kabul | Kabul kararını eğitimden ayırmak |
| Kabul denetimi | Gerçek sonuçlarda anlamlı iyileşme ve 6 yansız kampüste gerilememe | Seçim yanlılığına karşı koruma |

**Kabul koşulları:**

1. Ayrılmış gerçek sonuçlarda istatistiksel olarak anlamlı iyileşme olacaktır.
2. Davranışları farklı altı yansız sanal kampüste ilk önerinin başarısı düşmeyecektir.

İkinci koşul **seçim yanlılığına** karşı konmuştur. Geri bildirim yalnızca ağın önerdiği kişilerden gelecektir; yalnızca bu veriye bakılırsa daha kötü bir model de iyi görünebilir.

Kişi ve kampüs geçmişi ayrıca kaydedilmez; geri bildirim defterinden yeniden hesaplanır. Bu nedenle geri alınan bir sonuç geçmişten de silinir ve dosya açıldığında aynı puanlar elde edilir. Defter 4.096 kayıtla sınırlı olduğundan çok eski sonuçlar unutulur.

Bu ayarlar YZ-7 testinde ve ayrı bir uyum deneyinde sınanacaktır. 32 sonuç yalnızca deneme eşiğidir; bu kadar az veriyle modelin çoğunlukla değişmemesi beklenmektedir.

### 3.6.3. GÜVENLİK VE ADALET SINIRLARI

- Boole kapısından geçmeyen aday önerilmeyecektir.
- Refakat talepleri formülde 30 ek puan alacaktır; yapay zeka talep sırasını değiştiremeyecektir.
- Bekleyen talebin puanı her gün 1 artacaktır.
- Aktif görev sınırına ulaşan destekçiye yeni öneri gönderilmeyecektir.
- Son 7 günde 2 görev kabul eden destekçi, başka uygun aday varsa önerilmeyecektir.
- Sağlık bilgisi tutulmayacak ve modele verilmeyecektir.
- Kişiyi ağ seçecek, ancak kabul kararı her zaman teklif alan destekçide olacaktır.
- Bir kişiye aynı anda en fazla bir teklif gönderilecektir.
- Kendi isteğiyle iş üstlenen kişi de 5 aktif görev sınırına uyacaktır.

Sınırlar modelin dışında, ayrı kod olarak uygulanacaktır. Ağa yalnızca "refakat talebini koru" biçiminde bir girdi vermek garanti sağlamaz; eğitim bu etkiyi zayıflatabilir. Boole kapısı, görev sınırı ve talep sırası bu nedenle model çıktısından bağımsızdır.

**Sınırlardan biri uygulanamadığında izlenecek yol**

| Durum | Sistem davranışı |
|---|---|
| Bütün adaylar haftalık sınırı aşmış | En az görevi olandan başlanarak önerilir, yoğunluk uyarısı gösterilir |
| Engelsiz yol yok | Aday listelenmez; öğrenciye buluşma binasını değiştirme seçeneği verilir |
| Hiç uygun aday yok | Talep kuyrukta kalır, elenme nedenleri özetlenir |
| Model puanı üretilemiyor | Öneri yapılmaz, hata iletisi gösterilir ve talep açık kalır |

### 3.6.4. KABUL ÖLÇÜTLERİ

| Kod | Ölçüt |
|---|---|
| YZ-1 | KDA-S'nin int32 çıktıları, C++ matris çarpımıyla birebir aynı olacaktır. |
| YZ-2 | Uyum Ağı, ayrılmış test verisinde ilk önerinin başarı oranında iki sabit yöntemi de geçecektir: bina kodu farkına göre sıralama ve en kısa Dijkstra mesafesine göre sıralama. |
| YZ-3 | Eğitim ve test verisi ayrı rastgelelik tohumlarıyla üretilecektir. |
| YZ-4 | Kaydedilip yüklenen model, aynı girdiye aynı puanı verecektir. |
| YZ-5 | YZ-2 veya YZ-6 sağlanamazsa sonuç raporda açıkça belirtilecektir. |
| YZ-6 | Aynı talep sırasında Uyum Ağı, zamanında karşılanan talep oranında en yakın destekçi yöntemini geçecektir. |
| YZ-7 | Bilerek bozulan aday model reddedilecek, önceki sürüme dönülebilecektir. |
| YZ-8 | Geri alınan eşleştirmenin sonucu eğitim verisinde kalmayacaktır. |
| YZ-9 | Bozuk ağırlık dosyasında program başlangıç ağırlıklarıyla açılacaktır. |
| YZ-10 | En yoğun %10 destekçinin tamamlanan işlerdeki payı %60'ı geçmeyecektir. |
| YZ-11 | Anlam Ağı KDA-S'de ve x86'da aynı int32 sonuçları verecektir. Başarısı, eğitimde ve geliştirmede kullanılmayan cümlelerle ölçülecek; birleşik yöntem, yalnız ağ ve yalnız kurallar yan yana raporlanacaktır. |
| YZ-12 | Ret sonrasında teklif kendiliğinden sıradaki adaya geçecek, hiç kimsede iki bekleyen teklif olmayacak, yapay zeka kapalıyken sistem hiçbir talebi eşleştirmeyecektir. |

Sabit destekçi seçme yöntemleri yalnızca kıyas için kullanılacaktır.

### 3.6.5. DERSLERLE İLİŞKİ

| Yapı | Ders | Projedeki yeri |
|---|---|---|
| Dizi | MYM203 | Ağırlık matrisleri, PE dizisi |
| Kuyruk | MYM203 | BFS rota araması; bekleme sırası (konsol) |
| Max-Heap | MYM203 | Assembly öncelik puanına göre talep sırası |
| Hash tablosu | MYM203 | Destekçi özniteliklerine erişim |
| Graf | MYM203 | Dijkstra mesafesinin modele girmesi |
| Toplayıcı ve 2'ye tümleyen | MYM205 | int8 çarp-topla birimi |
| Ardışıl lojik | MYM205 | PE yazmaçları ve durum makinesi |
| Pipelining, RISC/CISC | MYM205 | KDA-32 ve x86 ile karşılaştırma |

### 3.6.6. ÖĞRENCİ DAVRANIŞI SİMÜLATÖRÜ

Simülatör, gerçek veri olmadığı için ağın eğitim ve test verisini üretecektir. Aşağıdaki sayılar **geliştirici varsayımıdır**. Görüşme sonuçları gelirse eğitimden önce güncellenecek, değişiklik ve gerekçesi kaydedilecektir. Kurallar, model daha iyi görünsün diye değiştirilmeyecektir.

Ön denemede (3.6.7) boş saat olasılığı herkes için %15 alınmıştır. Bu varsayımda kişiler birbirine çok benzediği için ağ, boş saati çok olan kişileri tanıyamaz. C++ simülatöründe olasılık kişiden kişiye değişecektir.

#### 3.6.6.1. SANAL KAMPÜS

| Öğe | Varsayım |
|---|---|
| Kampüs | 20 bina, 3 bölge; yolların %80'i engelsiz |
| Destekçi | 200 öğrenci; her kategoride yetkinlik olasılığı %35, lab yetkisi %40 |
| Haftalık saat | 80 dilim; boş olma olasılığı kişiden kişiye %5–%55 |
| Yeni talep | Günde ortalama 7, sınav haftasında 14 |
| İşleme sınırı | Günde en fazla 8 talep, talep başına günde 3 öneri |
| Son süre | Aciliyete göre 1–9 gün |
| Aciliyeti abartma | Taleplerin %20'sinde aciliyet 3 puan yüksek girilir |
| Destekçinin sınavı (D) | Normal günde %5, sınav haftasında %30 |

#### 3.6.6.2. GİZLİ KİŞİLİK ÖZELLİKLERİ

Her destekçinin **isteklilik**, **güvenilirlik** ve **yürüme toleransı** (ortanca 500 m) değeri vardır. Ağ bu değerleri görmeyecek, yalnızca geçmiş kabul ve tamamlama oranlarından dolaylı olarak öğrenebilecektir.

#### 3.6.6.3. DAVRANIŞ KURALLARI

Olasılık = σ(z), σ sigmoid fonksiyonudur. Her satır z değerine eklenir.

| Kabul kararını etkileyen | Katkı |
|---|---|
| Başlangıç | +0,4 + isteklilik |
| Toleransı aşan mesafe | −1,5 × aşım oranı (oran en fazla 2) |
| Kendi sınavı var | −1,6; aciliyet 12 ve üzerindeyse −0,48 |
| Aktif görev | Görev başına −0,5 |
| Ortak boş saat | En fazla +0,8 (6 saatte) |
| Refakat talebi | +0,5 |
| Kategoride en az 3 tamamlanmış iş | +0,6 |

| Tamamlamayı etkileyen | Katkı |
|---|---|
| Başlangıç | +1,2 + güvenilirlik |
| İkiden fazla aktif görev | Fazla görev başına −0,6 |
| Ortak boş saat 2'den az | −1,0 |
| Mentörlükte üst dönem | +0,4 |
| Lab işinde yetki yok | −0,8 |

Bu kurallar öncelik formülünü ve bina kodu farkını kullanmaz (V-1).

#### 3.6.6.4. VERİ ÜRETİMİ

- Eğitim verisi iki turda toplanır. İlk turda adaylar rastgele seçilir; ikinci turda ağın kendi seçimleri kullanılır ve dörtte biri rastgele seçimle değiştirilir.
- Her eğitim kampüsü farklı davranır: yürüme toleransı 0,4–1,5 kat, kişilik farkı 0,5–2,2 kat, görev etkisi en çok 0,3 fazla, belirginlik 0,7–1,4 kat, boş saat üst sınırı %15–%60. Kampüslerin beşte birinde geçmiş girdileri gizlenir.
- Etiketler: kabul ve tamamlama ayrı ayrı 1 veya 0.
- Eğitim, doğrulama ve testte farklı tohumlar, yani farklı kampüsler ve öğrenciler kullanılacaktır.

**Bir eğitim örneğinin oluşması**

| Adım | Örnek |
|---|---|
| 1. Talep seçilir | Mentörlük, aciliyet 12, bekleme 3 gün |
| 2. Uygun adaylardan biri alınır (ilk turda rastgele) | 260 m uzakta, 5 ortak saat |
| 3. Öznitelikler kaydedilir | 32 int8 değer |
| 4. Kabul olasılığından sonuç çekilir | Kabul |
| 5. Tamamlama olasılığından sonuç çekilir | Yarıda kaldı |
| 6. Etiketler yazılır | Kabul 1, tamamlama 0 |

Ön denemedeki ağda ret ve yarıda kalma aynı etiketi almıştır. Tasarlanan ağ iki soruyu ayrı öğrenecektir: kişi kabul eder mi, kabul ederse tamamlar mı? Reddedilen işte tamamlama etiketi yoktur ve o çıktı bu örnekten öğrenmez.

### 3.6.7. ÖN DENEME SONUÇLARI

Kurallar sabitlendikten sonra Python ile bir ön deneme yapılmıştır. Bu bölümdeki, 3.6.10'daki ve 3.6.11'deki sayılar bu ön denemeye aittir ve boş saat olasılığının herkes için %15 olduğu varsayımı kullanır. Denemede 16 girdili, 8 gizli nöronlu ve tek çıktılı küçük bir ağ (16-8-1) kullanılmıştır. 38 sanal kampüs eğitim ve doğrulama, her ölçümde 30 yeni kampüs test için kullanılmıştır. Uyum Ağı 46.254 öneriyle eğitilmiştir. Sonuçlar yalnızca bu simülatör için geçerlidir.

**Uyum Ağı: ilk önerilen adayın ortalama başarı olasılığı**

| Yöntem | Başarı |
|---|---|
| Rastgele | %31,2 |
| Bina kodu farkı | %40,0 |
| En kısa mesafe | %40,1 |
| Geçmiş oranı en yüksek aday | %50,0 |
| Doğrusal model (gizli katman yok) | %60,6 |
| **Uyum Ağı 16-8-1** | **%61,6** |
| **Uyum Ağı, int8 ağırlıklar** | **%61,7** |
| Üst sınır (gizli özellikler bilinseydi) | %72,5 |

YZ-2 ön denemede sağlanmıştır. Gizli katmanın doğrusal modele katkısı yalnızca 1 puandır; başarının büyük kısmı doğru girdilerden gelmektedir. int8 denemesinde yalnızca ağırlıklar yuvarlanmıştır, KDA-S'deki tam sayı ölçekleme ayrıca sınanacaktır.

**Sistemin tamamı: zamanında karşılanan talep oranı**

| Talep sırası | Destekçi seçimi | Tüm talepler | Refakat |
|---|---|---|---|
| Formül | En yakın | %69,4 | %86,2 |
| **Formül** | **Uyum Ağı** | **%75,4** | **%89,4** |
| Risk Ağı (elenen seçenek) | En yakın | %68,9 | %76,0 |
| Risk Ağı (elenen seçenek) | Uyum Ağı | %76,6 | %81,3 |

Uyum Ağı, formül sırasında karşılanan talepleri 6,0 puan artırmıştır (%95 güven aralığı ±1,3). YZ-6 ön denemede sağlanmıştır.

**Elenen seçenek:** Talep sırasını da öğrenen 8-8-1 yapısında bir Risk Ağı denenmiştir. Uyum Ağı ile birlikte formüle göre anlamlı artış sağlamamış (+1,2 ± 1,3), refakat taleplerini 8,2 puan geriletmiştir (±2,3). Olası neden, riski yüksek talebin öne alınınca mutlaka kurtulmamasıdır. Bu nedenle talep sırası formüle bırakılmıştır.

**İş yükü: en yoğun %10 destekçinin tamamlanan işlerdeki payı**

| Haftalık görev sınırı | Karşılanan talep | Yük payı |
|---|---|---|
| En yakın yöntemi, sınır yok | %69,2 | %36 |
| Uyum Ağı, sınır yok | %75,0 | %89 |
| Uyum Ağı, 3 görev | %75,6 | %71 |
| **Uyum Ağı, 2 görev** | **%75,5** | **%55** |
| Uyum Ağı, 1 görev | %74,6 | %32 |

Sınır yokken ağ, işlerin çoğunu az sayıda güvenilir destekçiye yüklemektedir. Haftada 2 görev sınırı bu yoğunlaşmayı başarıyı düşürmeden azalttığı için seçilmiştir. YZ-10 bu sınırla ön denemede sağlanmıştır.

**Ağın büyütülme gerekçesi.** Ön deneme, küçük bir ağın sabit yöntemleri geçebildiğini göstermiştir. Ancak bu ağın üç eksiği vardır: ret ile yarıda kalmayı ayırmaz, bir kişinin yakın ve uzak taleplerdeki davranışını ayrı göremez ve kampüsün genel davranışını bilmez. Asıl tasarımda bu nedenle iki çıktı ve geçmiş girdileri eklenmiş, girdi sayısı 32'ye, gizli nöron sayısı 32'ye çıkarılmıştır. 32 girdi KDA-S'de dört tam karoya, 32 nöron dört işe karşılık gelmektedir. Bu büyütmenin kazancı C++ sürümünde ölçülecektir.

### 3.6.8. EĞİTİM MATEMATİĞİ

**İleri hesap.** x girdi, W₁ ve b₁ ilk katman, W₂ ve b₂ çıkış katmanıdır:

```text
a = x·W₁ + b₁          (32 değer)
h = max(0, a)          (ReLU)
z = h·W₂ + b₂          (2 değer: kabul, tamamlama)
p = 1 / (1 + e^(−z))   (iki olasılık)
uyum = p_kabul × p_tamam
```

**Hata.** Her çıktı için ikili çapraz entropi kullanılır. y_k kabul, y_t tamamlama etiketidir. Tamamlama hatası yalnızca kabul edilen işlerde hesaplanır:

```text
H(y, p) = −[ y·ln(p) + (1 − y)·ln(1 − p) ]
L = H(y_k, p_kabul) + y_k · H(y_t, p_tamam)
```

**Geri yayılım.** Sigmoid ile çapraz entropinin birlikte kullanılması çıkıştaki türevi sadeleştirir:

```text
δ₂ = [ p_kabul − y_k ,  y_k·(p_tamam − y_t) ]
∂L/∂W₂ = hᵀ·δ₂          ∂L/∂b₂ = δ₂
δ₁ = (δ₂·W₂ᵀ) ⊙ [a > 0]
∂L/∂W₁ = xᵀ·δ₁          ∂L/∂b₁ = δ₁
```

⊙ eleman eleman çarpımdır. a değeri 0 veya altında kalan nöronun türevi 0 olur ve o örnekte ilk katman ağırlıkları değişmez.

**Eğitim ayarları**

| Ayar | Ön deney (16-8-1) | C++ sürümü için plan (32-32-2) |
|---|---|---|
| Eğitim örneği | 46.254 | Yaklaşık 900.000 |
| Eğitim kampüsleri | Hepsi temel kurallarla | Her biri farklı davranışla |
| Veriyi toplayan seçim | Rastgele | Önce rastgele, sonra ağın kendi seçimleri (dörtte biri rastgele) |
| Yöntem | Momentumlu gradyan inişi | Adam |
| Öğrenme oranı | 0,05 | 0,004; kosinüs ile 0'a iner |
| Grup boyutu | 64 | 128 |
| Geçiş sayısı | 40 | 8 + 14 |

Doğrulama hatası en düşük olan ağırlıklar saklanacaktır. C++ sürümünde geri yayılım **gradyan denetimi** ile doğrulanacaktır: küçük bir ε için `(L(w + ε) − L(w − ε)) / 2ε` değeri hesaplanan türevle karşılaştırılacak, bağıl fark 0,0001'den küçük olacaktır. ReLU'nun tam 0 noktasına denk gelen örnekler bu denetimde kullanılmayacaktır.

### 3.6.9. TAM SAYI ÇIKARIMI

Eğitim kayan noktalı sayılarla, KDA-S çıkarımı tam sayılarla yapılır. Bir gerçek değer, ölçek ile tam sayının çarpımı olarak gösterilir: `gerçek ≈ s × tam`. Sıfır noktası kullanılmaz, çünkü gerçek 0 değeri tam sayı 0 ile gösterilir.

**Tam sayı çıkarımının adımları**

| Adım | Hesap | Tür |
|---|---|---|
| Ağırlık | `w = yuvarla(W / s_w)`, `s_w = maks(abs(W)) / 127` | int8 |
| Bias | `b = yuvarla(B / (s_x × s_w))` | int32 |
| Nöron toplamı | `a = Σ x × w + b` | int32 |
| Yeniden ölçekleme | `h = kırp((a × çarpan + 2^(k−1)) >> k, 0, 127)` | int8 |
| Çıkış | `z = Σ h × w₂ + b₂` | int32 |
| Olasılıklar | 1.024 elemanlı sigmoid tablosu | uint16 |
| Sıralama değeri | İki tablo değerinin çarpımı, 1 bit sağa kaydırılır | int32 |

`a × çarpan` işlemi 32 bite sığmayabilir. Bu ara çarpım 64 bit tutulacaktır; x86'da `IMUL` sonucu `EDX:EAX` çiftinden okunabilir. Gizli katman ölçeği, doğrulama verisinde görülen en büyük değere göre belirlenecektir. Daha büyük değerler 127'ye kırpılacak, kırpılma oranı raporlanacaktır.

İki olasılık çarpıldığı için sigmoid tablosu sıralamada da kullanılacaktır. 256 elemanlı, 8 bitlik bir tabloda birçok adayın puanı eşit çıkabilir. Bu nedenle tablo 1.024 elemanlı ve 16 bitlik seçilmiştir. Eşitlikte daha yakın aday öne alınacaktır.

### 3.6.10. UÇTAN UCA SAYISAL ÖRNEK

Bu örnekte ön deneyde eğitilen 16-8-1 ağlarından biri kullanılmıştır; elle izlenebilecek kadar küçüktür. Asıl ağ aynı adımları 32 nöron ve iki çıktıyla uygulayacaktır. Kişiler ve değerler sentetiktir. Talep: mentörlük (3), aciliyet 12, bina 45, dönem 6, 3 gündür bekliyor.

**1. adım: Boole kapısı**

| Aday | Bina | Mesafe | A | B | C | D | F | Sonuç |
|---|---|---|---|---|---|---|---|---|
| D1 | 40 | 180 m | 1 | 1 | 1 | 0 | 1 | Devam |
| D2 | 45 | 0 m | 1 | 1 | 1 | 1 | 1 | Devam |
| D3 | 120 | 900 m | 0 | 1 | 1 | 0 | 1 | Devam |
| D4 | 44 | 90 m | 1 | 0 | 1 | 0 | 0 | Yetkinlik yok |
| D5 | 200 | 1100 m | 0 | 1 | 1 | 1 | 0 | Uzak bölge ve sınav |
| D6 | 52 | 260 m | 1 | 1 | 1 | 0 | 1 | Devam |

En yakın uygun aday D2 olduğundan öncelik puanı 12 × 10 + 3 − |45 − 45| = 123'tür. 17 numaralı talebin heap anahtarı 130.023.406 olur.

**2. adım: Ağ girdilerinin bir bölümü (0–127)**

| Aday | Mesafe | Ortak saat | Sınav | Dönem farkı | Aktif görev | Kabul oranı | Tamamlama oranı | Deneyim |
|---|---|---|---|---|---|---|---|---|
| D1 | 11 | 25 | 0 | 32 | 25 | 95 | 102 | 34 |
| D2 | 0 | 6 | 127 | 0 | 0 | 48 | 64 | 0 |
| D3 | 57 | 38 | 0 | 16 | 0 | 109 | 107 | 51 |
| D6 | 17 | 32 | 0 | 16 | 0 | 64 | 64 | 0 |

D6 yeni gönüllüdür. Geçmişi olmadığı için iki oranı da nötr değer olan 64'tür.

**3. adım: Tam sayı çıkarımı**

| Aday | Gizli katman h | z (int32) | Tam sayı olasılığı | Kayan noktalı olasılık | Sıra |
|---|---|---|---|---|---|
| D3 | 0, 0, 0, 0, 0, 0, 0, 127 | 9.976 | 0,694 | 0,694 | 1 |
| D1 | 0, 0, 0, 0, 0, 0, 0, 104 | 7.492 | 0,649 | 0,647 | 2 |
| D6 | 0, 0, 0, 0, 0, 0, 8, 70 | 2.804 | 0,557 | 0,556 | 3 |
| D2 | 0, 31, 0, 0, 0, 0, 98, 11 | −18.904 | 0,175 | 0,172 | 4 |

Çıkış katmanının ağırlıkları `[−110, −126, −41, 37, 8, −39, −127, 108]`, biası −3.740'tır. D3 için hesap 127 × 108 − 3.740 = 9.976 biçimindedir. D6 için hesap 8 × (−127) + 70 × 108 − 3.740 = 2.804 olur.

**Yorum:** "En yakın" yöntemi, aynı binada bulunan D2'yi seçerdi. Ancak D2'nin o gün sınavı, yalnızca 1 ortak saati ve düşük kabul geçmişi vardır. Ağ D3, D1 ve D6'yı önermiştir. Yeni gönüllü D6 listeye girebilmiştir. Bu tek örnek ağın genel başarısını kanıtlamaz; genel ölçüm 3.6.7'dedir.

### 3.6.11. DUYARLILIK DENEYLERİ

Bu deneyler 3.6.7'den farklı test kampüslerinde yapılmıştır: girdi ve örnek sayısı deneylerinde 20, varsayım deneyinde 12 kampüs. Oranlar bu nedenle ilk deneydekilerden biraz farklıdır. Her ağ üç başlangıç tohumuyla eğitilmiştir.

**Girdi grubu çıkarıldığında ilk önerinin başarısı**

| Çıkarılan grup | Başarı | Tam ağa göre fark (puan) |
|---|---|---|
| Hiçbiri | %62,8 | – |
| Program uyumu (A, C, D, ortak saat) | %57,1 | −5,7 |
| Kabul ve tamamlama oranı | %59,9 | −2,9 |
| Mesafe | %60,8 | −2,0 |
| Kategori zorluğu ve deneyimi | %62,0 | −0,8 |
| Aktif görev | %62,5 | −0,3 |
| Talep bilgileri | %63,0 | +0,2 |
| Dönem ve lab yetkisi | %63,0 | +0,2 |

En yararlı bilgi program uyumudur. Geçmiş oranlar ve mesafe onu izlemektedir. Son üç satırdaki küçük farklar tohumlar arasındaki değişimle aynı düzeydedir; bu girdilerin ölçülebilir bir katkısı gösterilememiştir. Aktif görev iş yükü sınırı için zaten gereklidir. Talep bilgileri ile dönem ve lab yetkisi, büyütülen ağda diğer girdilerle birlikte yararlı olabileceği için korunacaktır.

@@SEKIL ogrenme

Örnek sayısı arttıkça başarı yükselmekte, 4.000 örnekten sonra artış yavaşlamaktadır. Az veride üç tohumun sonuçları birbirinden daha uzaktır: 250 örnekte %48,3 ile %55,1 arasındadır. Bu sonuç, 32 geri bildirimle sıfırdan eğitim yapılmaması kararını desteklemektedir.

@@SEKIL duyarlilik

**Davranış varsayımları değiştiğinde sonuçlar (model temel kurallarla eğitilmiştir)**

| Değişen varsayım | En yakın | Geçmiş oranı | Uyum Ağı | Üst sınır |
|---|---|---|---|---|
| Temel kurallar | %41,1 | %52,5 | %61,7 | %72,1 |
| Yürüme toleransı 3 kat | %40,7 | %57,1 | %63,1 | %75,1 |
| Yürüme toleransı yarı | %40,3 | %40,6 | %55,5 | %68,0 |
| Kişilik farkı yarı | %41,0 | %44,4 | %57,6 | %65,1 |
| Kişilik farkı 2 kat | %39,1 | %67,3 | %70,9 | %83,5 |
| Aktif görev etkisi 2 kat | %40,4 | %48,4 | %60,2 | %71,7 |
| Davranış daha rastgele | %33,1 | %35,1 | %42,2 | %49,8 |

Uyum Ağı yedi durumun hepsinde sabit yöntemlerden yüksek sonuç vermiştir. En küçük üstünlük, kişilik farkının iki katına çıktığı durumda geçmiş oranına karşı 3,6 puandır. Bu durumda kişinin geçmişi tek başına güçlü bir göstergedir. Davranış daha rastgele olduğunda bütün yöntemler gerilemektedir.

**Bu deneyin sınırı:** Değiştirilen varsayımlar aynı simülatörün içindedir. Gerçek öğrenciler simülatörde bulunmayan nedenlerle karar verebilir. Deney, sonucun seçilen birkaç sayıya bağlı olmadığını gösterir; gerçek kampüste aynı başarının elde edileceğini göstermez.

### 3.6.12. ANLAM AĞI

Anlam Ağı, öğrencinin yazdığı cümleden talebin üç alanını çıkaracaktır. Böylece kullanıcı form doldurmak yerine ihtiyacını kendi sözleriyle yazabilecektir.

| Özellik | Karar |
|---|---|
| Girdi | En fazla 220 karakterlik Türkçe cümle |
| Yapı | 2.048 girdi, 32 gizli nöron (ReLU), 21 çıktı |
| Kategori çıktıları | 6 talep türü ve "yardım isteği değil" |
| Aciliyet çıktıları | Acelesi yok, normal, acil, çok acil: 3, 7, 11 ve 14 puan |
| Bina çıktıları | 9 bina ve "belirtilmemiş" |
| Parametre | 66.208 ağırlık ve 53 bias |
| Çalıştığı yer | KDA-S, iş tanımlayıcısında AĞ = 1 |

**Cümlenin sayılara çevrilmesi**

1. Harfler küçültülecek, Türkçe harfler sadeleştirilecek, noktalama atılacaktır.
2. Cümle kelimelere, ardışık kelime çiftlerine ve 3 ile 5 harflik parçalara ayrılacaktır. Harf parçaları, eklerin ve yazım hatalarının etkisini azaltır: "kütüphanedeyim" ve "kütüphanede" ortak parçalar taşır.
3. Her parça bir karma işleviyle 2.048 sepetten birine düşecektir. Bu, hash tablosundaki kova seçiminin aynısıdır; ayrı bir sözlük saklamak gerekmez. İki farklı parça aynı sepete düşebilir; ağ eğitimde bu çakışmalarla birlikte öğrenir.
4. Dolu sepetler, parça sayısının kareköküne bölünen eşit bir int8 değer alacaktır. Böylece uzun ve kısa cümleler benzer büyüklükte olur.

**KDA-S'de çalışması.** Bir iş en fazla 64 girdi ve 8 çıktı alır. Gizli katman bu nedenle 32 × 4 = 128 işe, çıktı katmanı 3 işe bölünecek; gizli katmanın parça toplamlarını x86 birleştirecektir. Bir cümle için hesaplanan süre:

| Katman | İş | Bir işin çevrimi | Toplam |
|---|---|---|---|
| Gizli, 64 girdi × 8 nöron | 128 | 8 karo × 23 = 184 | 23.552 |
| Çıktı, 32 girdi × 8 | 2 | 4 karo × 23 = 92 | 184 |
| Çıktı, 32 girdi × 5 | 1 | 4 karo × 20 = 80 | 80 |
| **Toplam** | **131** | | **23.816** |

**Güven yüzdesi.** Her alan için softmax ile bir yüzde hesaplanacaktır. Yüzde 60'ın altındaki alan sarı gösterilip kullanıcıdan denetlemesi istenecektir. Kategori "yardım isteği değil" çıkarsa kullanıcı düzeltmeden talep açılmayacaktır. Bina söylenmemişse öğrencinin profilindeki bina kullanılacaktır.

**Kelime kurallarıyla birleştirme.** Her alan için kısa bir anahtar kelime listesi de tutulacaktır. Listenin gösterdiği sınıfa, ağın çıktısına eklenen sabit bir oy verilecektir:

`sonuç = en büyük(ağın çıktısı + kural oyu)`

Oyun büyüklüğü, kelimenin bulunup bulunmadığına göre alan başına iki sayıdır. Bu sayılar çapraz sınamayla seçilecektir: beş ağın her biri cümlelerin beşte birini görmeden eğitilecek, oylar bu görülmemiş cümlelerin puanlarına göre belirlenecektir. Ağın kendi seçtiği sınıfa verdiği puan üstünlüğü oydan büyükse ağın kararı kalır, küçükse kuralın gösterdiği sınıf seçilir. Güven yüzdesi birleşik sonuçtan hesaplanacaktır. Ağ KDA-S'de, kelime araması ve toplama x86'da çalışacaktır.

**Eğitim verisi.** Eğitimde gerçek öğrenci mesajı kullanılmayacaktır. Cümleler; istek kalıpları, ders ve malzeme adları, aciliyet ve yer ifadelerinin rastgele birleştirilmesiyle üretilecek, yazım hataları ve ilgisiz kelimeler eklenecektir. Satış, kayıp eşya, duyuru ve şikâyet cümleleri "yardım isteği değil" sınıfını oluşturacaktır.

**Ölçme kuralı.** Üretilen cümlelerle ölçüm tek başına yeterli değildir, çünkü sınav ile eğitim aynı kalıplardan gelir. Bu nedenle üretici kodu görmeden yazılmış ayrı cümleler kullanılacaktır. Hatalarına bakılarak eğitimin iyileştirildiği cümleler **geliştirme kümesi** sayılacak, son sonuç ise model dondurulduktan sonra bir kez açılan yeni bir kümeden alınacaktır. Aynı cümleler yalnız kurallarla ve yalnız ağla da sınıflandırılacak, farkın rastlantı olup olmadığı eşleştirilmiş işaret sınamasıyla incelenecek ve sonuç ağın lehine olmasa da yazılacaktır.

**Doğal cümleler.** Kalıptan üretilen cümleler, dolaylı anlatımı ("cebimde kuruş kalmadı") yeterince içermez. Bu nedenle farklı yapay zeka modellerine, farklı öğrenci tiplerinin ağzından mesajlar da yazdırılacaktır: çekingen birinci sınıf, hızlı ve hatalı yazan, üst sınıf, esprili öğrenci gibi. Bir bölümü eğitime katılacak, sınav için ise eğitimdekilerden farklı öğrenci tipleri kullanılacaktır. Etiketleri ikinci bir model, ilk etiketi görmeden denetleyecektir. Bu cümleler gerçek öğrenci verisi değildir ve öyle sunulmayacaktır.

### 3.6.13. YAPAY ZEKANIN SİSTEMDEKİ ROLÜ

Yapay zeka **destekli** bir sistemde işi insan yapar, yapay zeka yardım eder; yapay zeka çıkarılırsa sistem eksik de olsa çalışır. Yapay **zekalı** bir sistemde ise ana işi yapay zeka yapar. Tasarım ikinci türü hedefler.

| Adım | Sorumlu |
|---|---|
| Cümleyi anlama | Anlam Ağı ve destekleyen kelime kuralları |
| Talep sırasını belirleme | Assembly öncelik formülü |
| Uygunluk sınırları (sınav, görev sayısı, engelsiz yol) | Boole kapısı ve kurallar |
| Kişiyi seçme ve teklifi gönderme | Uyum Ağı |
| Ret sonrasında yeni kişiyi seçme | Uyum Ağı |
| Kişiye uygun işleri sıralama | Uyum Ağı |
| Teklifi kabul veya reddetme | Destekçi |
| Teklif gelmemiş bir işi üstlenme | Öğrenci, isterse |
| Sonuçlardan öğrenme | Uyum Ağı'nın geçmiş girdileri |

**Kapatma testi.** Yapay zekanın sistemdeki payı, kapatılarak denetlenecektir. Bunun için model ekranında bir düğme bulunacaktır. Kapalıyken cümle anlaşılmayacak, kimse seçilmeyecek, teklif gönderilmeyecek ve kişiye uygun işler sıralanmayacaktır. Geriye yalnızca bir ilan panosu kalacaktır: öğrenciler listeye bakıp istedikleri işi kendileri üstlenebilir. Önceden gönderilmiş teklifler geçerliliğini korur.

Talep sırasının ve güvenlik sınırlarının ağa bırakılmaması bilinçli bir karardır. Sıralamayı ağa vermek ön denemede refakat taleplerini geriletmiştir (3.6.7). Destekçinin onayı ise tasarımda kalacaktır: bir insanı, haberi olmadan görevlendirmek doğru değildir.

### 3.6.14. KENDİLİĞİNDEN EŞLEŞTİRME VE İŞ ÜSTLENME

Eşleştirme bir düğmeye bağlı olmayacaktır. Teklifi olmayan her açık talep sıraya alınacak ve arayüz kullanılırken arka planda işlenecektir:

```text
ARKA_PLANDA_EŞLEŞTİR():                    (kısa aralıklarla çağrılır)
    yapay zeka kapalıysa → çık
    süre dolana kadar
        t = teklifi olmayan en öncelikli açık talep; yoksa çık
        adaylar = ADAYLARI_LISTELE(t)
        aday varsa → Uyum Ağı ile puanla, birinciye teklif gönder
        aday yoksa → t açık kalır
```

Her çağrı kısa tutulacak, böylece binlerce talep işlenirken arayüz donmayacaktır. Kabul, ret, yeni kayıt veya geri alma gibi her değişiklikten sonra teklifi olmayan talepler yeniden denenecektir, çünkü boşa çıkan veya yeni kaydolan biri uygun olabilir.

**Hesabın yapılacağı birim.** Yeni açılan talep ve ret sonrasındaki eşleştirme KDA-S'de puanlanacaktır. Açılışta bekleyen binlerce talebin toplu eşleştirmesinde ve kişiye uygun işlerin sıralanmasında aynı ağ, x86 Assembly nöron yordamıyla hesaplanacaktır; yazılım benzetiminin bu miktar için yavaş kalması beklenmektedir. İki yol aynı tam sayı ağırlıkları kullandığından aynı sonucu vermelidir ve bu testle denetlenecektir.

**Kişiye uygun işler.** Eşleştirmede bir talep için bütün kişiler puanlanır. Hesabım ekranında ise tersi yapılacaktır: giriş yapan kişi için bütün açık talepler puanlanacak ve en iyi sekizi gösterilecektir. Puan 0–255 arasındadır.

| Puan | Ekrandaki ifade | Listelenir mi? |
|---|---|---|
| 170 ve üstü | Uyum yüksek | Evet |
| 100–169 | Uyum orta | Evet |
| 100'ün altı | Uyum düşük | Hayır |

Liste boşsa nedeni yazılacaktır: konu seçilmemiş olması, boş saat girilmemiş olması veya uygun iş bulunmaması. Boş saat özellikle önemlidir; girilmediğinde kimseyle ortak saat bulunmayacağından puanların düşmesi beklenmektedir.

**İş üstlenme.** Öğrenci teklif beklemeden de yardım edebilecektir. Bu durumda yetkinlik ve Boole kapısı aranmayacaktır, çünkü kişi kendi kararıyla gönüllü olmaktadır. Kayıt aynı geri bildirim defterine yazılacak ve kişinin sonraki puanlarını etkileyecektir.

**Bitirme ve onay.** Yardım eden "Yardım Ettim" ile işi bitirdiğini bildirecek, sonuç yardım isteyenin onayıyla kesinleşecektir. Yardım edenin kendi işini tek başına tamamlanmış sayabilmesi, geçmişini gerçekte olmayan yardımlarla büyütmesine yol açabilirdi; ağ bu geçmişi okuduğundan seçimler de bozulurdu. Bilinen sınır, onayın gecikmesidir: onaylanmayan iş, yardım edenin aktif görevlerinden sayılmaya devam edecektir. Bu nedenle bekleyen onay sayısı, yardım isteyenin menüsünde gösterilecektir.

## 3.7. KULLANICI ARAYÜZÜ TASARIMI

### 3.7.1. EKRANLAR

| Ekran | İçerik | Bölüm |
|---|---|---|
| Yardım İste | Serbest cümle, anlaşılan üç alan, güven yüzdeleri, düzeltme | Öğrenci |
| Hesabım | Numarayla giriş; İşlerim sekmesinde gelen teklif, uygun işler, üstlenilenler ve kendi talepleri; Profilim sekmesinde profil | Öğrenci |
| Talepler | Bütün açık talepler, arama, eşleştirme durumu, üstlenme | Öğrenci |
| Tamamlanan Talepler | Giren öğrencinin yardım ettikleri ve aldığı yardımlar | Öğrenci |
| Kampüs Rotası | Normal ve engelsiz rota | Öğrenci |
| Eşleştirme Ayrıntısı | Teklif gönderilen kişi, gerekçe, sıradaki iki aday | Donanım inceleme |
| Paket, L1 ve veri yapıları | 32 bitlik paket, Karnaugh haritası, ön bellek, hash doluluğu ve ağaçlar | Donanım inceleme |
| KDA-32 | Boru hattı ve CPI | Donanım inceleme |
| KDA-S | PE dizisi, girdi ve toplam akışı, çevrim sayacı | Donanım inceleme |
| Model | Kişilerin öğrenilen puan değişimi, Uyum Ağı'nın ağırlıkları, Anlam Ağı'nın yapısı, yeniden eğitim, önceki sürüm, yapay zekayı kapatma | Donanım inceleme |

Öğrenci bölümü varsayılan olarak açılacak, donanım inceleme bölümü F9 ile eklenecektir. Böylece öğrenci teknik ayrıntı görmeyecek, sistemin iç çalışması ise ayrı ekranlarda izlenebilecektir.

Program 500 sentetik destekçi ve birkaç açık taleple açılacaktır. `ornek_veri` klasöründe öğrenci ve talep dosyaları varsa bunlar açılışta kendiliğinden eklenecek; böylece sistem binlerce kayıtla gösterilebilecektir. Destekçilerin yetkinliği, haftalık programı, sınav günleri ve geçmişi birbirinden farklı olacak, bir bölümü hiç görev almamış yeni gönüllülerden oluşacaktır.

Bekleme sırası, ayrı talep formu ve ayrı eşleştirme ekranı öğrenci arayüzünde bulunmayacaktır: işi yapay zeka dağıtacak, talep cümleyle açılacak, profil Hesabım'ın içinde olacaktır.

Aşağıdaki çizimler yerleşim taslağıdır, tamamlanmış ekran görüntüsü değildir.

@@SEKIL ekran0

Program bu ekranla açılacaktır. Ağın anladığı alanlar talep açılmadan önce gösterilecek, yanlış olan alan oklarla düzeltilebilecektir.

@@SEKIL ekran1

Eşleştirme kendiliğinden yapılacağı için öğrenci menüsünde ayrı bir eşleştirme ekranı bulunmayacaktır. Yapay zekanın kararını açıklayan ekran yalnızca donanım inceleme modunda açılacaktır. Bu ekranda ilk kart teklif gönderilen kişidir; yanındaki en fazla iki kart sıradaki adayları gösterir. Talep sahibi burada yalnızca kimin cevabının beklendiğini görecektir. Kabul ve ret düğmeleri, teklifi alan kişi kendi numarasıyla giriş yaptığında Hesabım ekranında çıkacaktır. Donanım inceleme modunda bu kişinin hesabına tek düğmeyle geçilebilecektir. Her kartta mesafe, ortak saat ve geçmişe ilişkin kısa bir gerekçe yer alacaktır. Kesin bir başarı oranı yerine "yüksek", "orta" veya "düşük" uyum ifadesi gösterilecektir. Sayısal puan yalnızca donanım inceleme modunda görünecektir. Böylece sentetik veriyle eğitilmiş modelin olasılığı gerçek bir ölçüm gibi algılanmayacaktır.

Taslakta teklif gönderilen kişi en uzaktaki adaydır. Bu bilinçli bir örnektir: ortak saati ve geçmişi iyi olan uzak bir aday, yakın ama uygun olmayan bir adayın önüne geçebilir.

@@SEKIL ekran4

Hesabım ekranı iki sekmeden oluşacaktır. **İşlerim** sekmesinde gelen teklif, uygun işler, üstlenilen yardımlar ve kendi talepleri yer alacaktır. Üstlenilen işte "Yardım Ettim", isteyenin talebinde "Onayla" ve "Yarıda" düğmeleri bulunacaktır. İki listede de kullanıcıdan işlem bekleyen satırlar önce gösterilecektir. **Profilim** sekmesinde bina, dönem, yardım konuları, boş saatler, sınav günleri ve laboratuvar yetkisi düzenlenecektir. Yeni öğrenci "Kaydol" dediğinde doğrudan bu sekme açılacak, kayıt bitmeden İşlerim açılmayacaktır.

@@SEKIL ekran5

Talepler ekranında her talebin eşleştirme durumu görünecektir. Öğrenci, başkasına teklif edilmiş bir işi de üstlenebilecektir.

Arama kutusu, yazıldıkça listeyi daraltacaktır. Sayılar talep ve öğrenci numaralarında, kelimeler yardım türü ve bina adlarında aranacaktır. Birden çok kelime yazılırsa hepsine uyan talepler gösterilecektir: "kütüphane notu", Kütüphane'deki ders notu taleplerini getirir. Büyük/küçük ve Türkçe harf farkı gözetilmeyecek, numaranın başına "#" konursa yalnızca tam eşleşme aranacaktır. Numarası tam yazılan talep en üstte, diğerleri öncelik sırasıyla listelenecektir. En fazla 4.095 talep bulunacağından ayrı bir dizin kurulmayacak, liste doğrusal taranacaktır (O(n)).

Tamamlanan Talepler ekranında giriş yapan öğrencinin yardım ettiği ve yardım aldığı bitmiş işler ile konulara göre geçmişi gösterilecektir.

@@SEKIL ekran2

KDA-S ekranında kullanıcı çevrimleri tek tek ilerletebilecektir. O anda çalışan PE'ler koyu gösterilecek, seçilen PE'nin ağırlığı, girdisi ve toplamı yan panelde okunacaktır. Alt bölümde KDA-S sonucu ile C++ sonucu karşılaştırılacaktır.

@@SEKIL ekran3

Model ekranı, kayıtlı sonuçların kişilerin puanını nasıl değiştirdiğini gösterecektir. Her kişi son önerisiyle aynı koşullarda iki kez puanlanacaktır: sonuçlar hiç olmasaydı ve şimdi. Yeniden eğitim ekranda ikincil bir bölüm olacaktır. "Önceki Sürüme Dön" işlemi onay isteyecektir.

**Arayüzde gösterilecek durum mesajları**

| Durum | Mesaj |
|---|---|
| Aday yok | "Şu anda uygun destekçi yok. Talebin sırada bekliyor." |
| Engelsiz yol yok | "Uygun destekçi yok; bazı destekçilere engelsiz yol bulunamadı. Buluşma binasını değiştirebilirsin." |
| Destekçi reddetti | "Destekçi #… teklifi reddetti; yapay zeka teklifi #… numaraya gönderdi." |
| Yardım isteği bulunamadı | "Bunu yardım isteği olarak anlayamadım. Daha açık yaz veya ne lazım olduğunu oklarla seç." |
| Yapay zeka kapalı | "Yapay zeka kapalı: cümle anlaşılamaz, destekçi seçilemez." |
| Numara kayıtlı değil | "Bu numara kayıtlı değil. Kaydol'a bas; kaydedince cümlene geri dönersin." |
| Boş saat girilmemiş | "Boş saatin girilmemiş; kimseyle ortak saatin olmadığı için uygun iş bulunamadı." |
| Giriş yapmadan üstlenme | "İş üstlenmek için önce giriş yap." |
| Teklif reddedildi (reddedene) | "Reddettin. Teklif, varsa sıradaki uygun kişiye geçti." |
| Yardım bildirildi (yardım edene) | "Bildirdin. #… onaylayınca iş tamamlanmış sayılacak." |
| Onay bekleniyor (yardım isteyene) | "#… yardım ettiğini bildirdi" |
| Aramaya uyan talep yok | "Aramana uyan açık talep yok." |
| Dosya bozuk | "Kayıt dosyası açılamadı. Mevcut verilerin korunuyor." Ardından neden ve yedek klasörü yazılır. |
| Yeni model reddedildi | "Yeni model daha iyi sonuç vermedi. Mevcut model kullanılmaya devam ediyor." |

### 3.7.2. UÇTAN UCA KULLANIM AKIŞI

Aşağıdaki akış, ekranların ve modüllerin birlikte nasıl çalışacağını bir talep üzerinden tanımlar. Bütünleştirme testleri bu akışa göre yapılacaktır.

| Adım | Kullanıcının işlemi | Sistemin yapacağı iş |
|---|---|---|
| 1 | Öğrenci ihtiyacını cümleyle yazar | Anlam Ağı alanları çıkarır, talep 32 bitlik pakete dönüştürülüp Max-Heap'e eklenir |
| 2 | – | Profil, L1 ön bellekten veya hash tablosundan getirilir |
| 3 | – | Uygun olmayan adaylar Boole kapısı ve sınırlarla elenir |
| 4 | – | Kalan adaylar KDA-S'de puanlanır, birinciye teklif gönderilir |
| 5 | Destekçi hesabına girer, teklifi kabul eder veya reddeder | Ret gelirse teklif sıradaki kişiye geçer; cevap geri bildirime yazılır |
| 6 | Kabul eden destekçi rotayı açar | Dijkstra, gerekiyorsa yalnızca engelsiz yollarla rota bulur |
| 7 | Destekçi "Yardım Ettim" der, yardım isteyen onaylar | Bildirim iki hesapta görünür; onaydan sonra talep geçmişe taşınır, kişinin geçmişi güncellenir |
| 8 | Kullanıcı son işlemi geri alır veya kaydeder | Yığından önceki durum yüklenir; veriler ve model `.bin` dosyasına yazılır |

1–4 ve 8. adımlar, ortak proje dokümanında istenen dört adımlı senaryoyu kapsar.

### 3.7.3. MÜFREDAT EŞLEŞTİRME TABLOLARI

**MYM203 Veri Yapıları**

| Hafta | Konu | Projedeki karşılığı |
|---|---|---|
| 1 | Temel kavramlar | Talep, profil ve kaynak veri tipleri |
| 2 | Diziler, özyineleme | Ağırlıklar, L1, ağaç dolaşmaları |
| 3 | Yığın | Geri alma |
| 4 | Kuyruk | BFS rota araması; bekleme sırası (konsol) |
| 5 | Bağlı liste | Açık talepler |
| 6 | Liste çeşitleri | Tamamlanan talepler; dairesel liste (yalnız testlerde) |
| 7 | Ağaçlar | Fakülte, bölüm, ders, materyal |
| 8 | Dolaşma, BST | Kaynak listeleme |
| 9 | Algoritma ilişkileri | Big-O karşılaştırması |
| 10 | Dengeli ağaçlar | AVL kataloğu |
| 11 | Heap | Öncelik puanıyla talep sırası |
| 12 | Hash | Profil ve destekçi kayıtları |
| 13 | Graflar | Kampüs haritası |
| 14 | Graf algoritmaları | Dijkstra, BFS |

**MYM205 Bilgisayar Organizasyonu**

| Sıra | Konu | Projedeki karşılığı |
|---|---|---|
| 1 | Boole cebiri | Uygunluk kapısı |
| 2 | Sadeleştirme | F = B·(A + C·D') |
| 3 | Toplayıcı, çıkarıcı | Öncelik puanı, KDA-S toplayıcıları |
| 4 | Kodlayıcı, MUX/DEMUX | 32 bitlik paket, komut yönlendirme |
| 5 | Ardışıl lojik | PE yazmaçları, talep durumları |
| 6 | Sayıcılar | İşlem ve çevrim sayaçları |
| 7 | Veri gösterilimi | int8, 2'ye tümleyen, sabit noktalı ölçek |
| 8 | Bilgisayar bileşenleri | x86, bellek, KDA-S, denetleyici |
| 9 | Ön bellek | 16 satırlı L1 |
| 10 | Komut kümesi, işlenenler | Assembly yordamları, komut kelimesi |
| 11 | Mantıksal işlem, karar | `TEST`, `CMP`, koşullu atlama |
| 12 | Prosedürler | C++'tan çağrılan Assembly yordamları |
| 13 | CISC, RISC, pipelining | x86, KDA-32 ve KDA-S karşılaştırması |
| 14 | Kontrol birimi | KDA-S durum makinesi, ana kontrol birimi |

### 3.7.4. TASARIM KARARLARI VE GEREKÇELERİ

| Karar | Gerekçe |
|---|---|
| Talep sırası yapay zekaya bırakılmayacaktır | Ön denemede karşılanan talep oranında anlamlı artış sağlanmamış, refakat taleplerinin karşılanma oranı 8,2 puan düşmüştür (3.6.7). |
| Destekçi yalnızca yakınlığa göre seçilmeyecektir | Yakın kişinin saati, isteği veya geçmişi uygun olmayabilir. Ön denemede en yakın yöntem %40,1, Uyum Ağı %61,6 ilk öneri başarısına ulaşmıştır. |
| Uyum Ağı'nda gizli katman bulunacaktır | Ön denemede katkısı 1 puan kalmıştır. Büyütülen ağda mesafe ile kişi geçmişinin birlikte değerlendirilmesi beklenmektedir; bunun için gizli katman gerekir. |
| Haftada 2 görev sınırı uygulanacaktır | Ön denemede sınır, en yoğun %10'un iş payını %89'dan %55'e indirmiştir. |
| Öğrenci, teklif gelmeyen işi de üstlenebilecektir | Yapay zeka işi uygun kişinin önüne getirir; yardım etmek isteyen başka bir öğrencinin engellenmesi için neden yoktur. |
| Cümle anlamada ağ ve kelime kuralları birlikte kullanılacaktır | Kurallar açık ifadelerde güçlüdür, listede olmayan sözcükte yanıt veremez. Ağ yeni ifadeleri tanıyabilir, ancak açık bir kelimeyi kaçırabilir. |
| KDA-S özel amaçlı bir hızlandırıcı olacaktır | Program sayacı ve genel komut kümesi bulunmadığından RISC veya CISC sınıfına girmez. Sistolik dizi fikri TPU'lardan bilinmektedir; 8×8 boyut, iş tanımlayıcısı ve kampüs uygulaması bu projeye özgüdür. |
| KDA-S'nin çevrim kazancı süre kazancı olarak yorumlanmayacaktır | Hesaplanan 33 kat, çevrim başına tek çarp-topla yapan varsayımsal bir birime göredir. KDA-S bir yazılım benzetimidir. |
| Çıkarımda int8 kullanılacaktır | Çarpıcıları küçültür, veri miktarını azaltır ve MYM205'teki sayı gösterimi konusunu uygular. Örnek hesapta olasılık farkı en fazla 0,003 olmuştur. |
| Assembly için hız hedefi konmayacaktır | Derleyici basit işlemler için iyi kod üretir. Assembly'nin amacı yazmaç ve bayrak düzeyindeki işlemleri göstermektir; süreler C++ ile karşılaştırılıp sonuç olduğu gibi yazılacaktır. |
| Kullanım sırasındaki öğrenme kişi geçmişine dayanacaktır | Yeniden eğitim için en az 32 sonuç aranacaktır, ancak bu sayı iyileşme garantisi değildir. Geçmiş girdileri ise her sonuçtan sonra puanı değiştirebilir. |
| Eğitim verisi simülatörden üretilecektir | Gerçek öğrenci verisi kullanılmayacaktır. Sayılar geliştirici varsayımıdır; gerçek veriye genellenebildiği bu çalışmada kanıtlanamaz. |
| En fazla 4.095 talep tutulacaktır | Talep numarası 32 bitlik komut kelimesinde 12 bit yer kaplar ve 0 kullanılmaz. Öğrencinin tam numarası ayrıca saklandığından öğrenci sayısında bu sınır yoktur. |
| Girişte şifre istenmeyecektir | Program tek bilgisayarda ve sentetik veriyle çalışacaktır. Numara yalnızca kimin adına işlem yapıldığını belirler; gerçek kullanımda üniversitenin kimlik doğrulama sistemi gerekir (6.3.6). |

## 4. GERÇEKLEŞTİRME AŞAMASI

Bu bölüm, 3. bölümdeki tasarımın çalışan yazılıma nasıl dönüştürüleceğini ve yeni sistemin nasıl devreye alınacağını açıklar.

### 4.0. SİSTEM GERÇEKLEŞTİRME

| Adım | Yapılacak iş | Tamamlanma koşulu |
|---|---|---|
| 1 | Çekirdek modüller ve D-1 – D-3 kararları | T-01 – T-18 |
| 2 | Simülatörün C++ sürümü | Aynı tohumda aynı veriyi tekrar üretmesi |
| 3 | Eğitim modülü | Python ön denemesine yakın başarı, YZ-2 |
| 4 | KDA-S ve int8 dönüşümü | YZ-1, int8 kaybı en fazla 2 puan |
| 5 | Ağın eşleştirmeye bağlanması | YZ-6, YZ-10 |
| 6 | Geri bildirim ve yeniden eğitim | YZ-7, YZ-8 |
| 7 | Anlam Ağı ve kendiliğinden eşleştirme | YZ-11, YZ-12 |
| 8 | `.bin` sürüm 3 ve arayüz | T-21, YZ-4, YZ-9 |

Python ön denemesi yalnızca kuralları sınamak için kullanılmıştır. Teslim edilecek simülatör, eğitim ve çıkarım kodu C++ ile yazılacaktır. İki dilin rastgele sayı üreteçleri farklı olduğundan sonuçların birebir aynı olması beklenmeyecektir.

**Adımlarda dikkat edilecek noktalar**

| Adım | Sık yapılabilecek hata | Denetim |
|---|---|---|
| 1 | Aday yokken talebin heap'ten silinmesi | Talep sayısının işlem öncesi ve sonrası karşılaştırılması |
| 2 | Bütün rastgele işlemlerin aynı üreteci paylaşması | Kampüs, talep ve sonuç için ayrı üreteç |
| 3 | Test verisinin eğitime karışması | Tohum listelerinin kesişim denetimi |
| 4 | PE değerlerinin sırayla güncellenmesi | Eski ve yeni durum için iki ayrı dizi |
| 5 | Destekçinin güncel oranının eski örneğe yazılması | Öneri anındaki özniteliklerin saklanması |
| 6 | Kötü modelin mevcut dosyanın üzerine yazılması | Kabulden önce yalnızca bellekte tutma |
| 7 | Sınav cümlelerine bakarak eğitimi iyileştirmek | Geliştirme ve son sınav kümelerinin ayrılması |
| 8 | Eski sürüm dosyanın bozuk sayılması | Sürüm 1 örnek dosyasıyla test |

Ayrı rastgelelik üreteçleri özellikle önemlidir. İki destekçi seçme yöntemi karşılaştırılırken yeni taleplerin de değişmesi, farkın yöntemden mi yoksa taleplerden mi geldiğini belirsizleştirir. Python ön denemesinde tek üreteç kullanıldığından seçimler ayrıştıktan sonra rastgele sonuçlar da ayrışmaktadır. C++ sürümünde talepler ve davranış sonuçları seçimden bağımsız üretilecek, aynı kişi ve talep için her yöntem aynı rastlantı değerini görecektir.

**Derleme ve çalıştırma hedefleri**

| Hedef | İçerik | Kullanım |
|---|---|---|
| Konsol programı | Bütün menüler | Geliştirme ve deneme |
| Grafik arayüz | Öğrenci ve donanım inceleme ekranları | Ana kullanım |
| Ölçüm programı | Simülatör, eğitim ve kıyas tabloları | YZ ölçütleri |
| Test programları | T ve YZ testleri | Her yineleme sonunda |

Test programları birbirinden bağımsızdır ve aynı anda çalıştırılabilir. Dosyaya yazan testler farklı geçici klasör kullanacaktır. Böylece bütün testlerin çalıştırılması kolaylaşacak ve test atlama eğilimi azalacaktır.

Test sonuçları, yapay zeka ölçümleri ve bulunan hatalar uygulama tamamlandığında ayrı bir **Gerçekleştirme ve Test Raporu**'nda verilecektir. Böylece bu belge tasarımı, diğer rapor ise ulaşılan sonucu anlatacaktır.

### 4.1. SONUÇLANDIRMA

Sistem, zorunlu gereksinimleri karşıladığında ve kabul testleri tamamlandığında sonuçlandırılacaktır.

Sonuçlandırma, kod yazımının bittiği gün değil, program ile rapor aynı davranışı anlattığı gün tamamlanmış sayılacaktır. Ön denemeyle farklı çıkan değerler Gerçekleştirme ve Test Raporu'nda açıklanacaktır.

#### 4.1.1. ESKİ SİSTEMDEN YENİ SİSTEME GEÇİŞ

| Aşama | İş | Geri dönüş yolu |
|---|---|---|
| Hazırlık | Sentetik profil, talep ve kampüs grafı yüklenir | Dosya silinip örnek veri yeniden yüklenir |
| Kayıt geçişi | Sürüm 1 veya 2 `.bin` dosyası açılıp sürüm 3 olarak kaydedilir | Geçiş öncesi yedek geri yüklenir |
| Model devreye alma | Başlangıç ağırlıkları yüklenir; en yakın yöntemiyle karşılaştırma simülatörde yapılır | Önceki modele dönülür |
| Kullanıma alma | 3.7.2'deki akış baştan sona uygulanır | Hazır örnek veriyle yeniden başlanır |

Ders sürümünde mesajlaşma gruplarından veri aktarılmayacaktır. Gerçek kampüs kullanımı bu projenin dışındadır.

**Geçişin durdurulacağı durumlar**

| Belirti | Karar |
|---|---|
| Eski sürüm kayıtlarından biri eksik yüklenirse | Sürüm 3 dosyası yazılmaz |
| Yeni model, en yakın yönteminden kötüyse | Önceki model veya başlangıç ağırlıkları kullanılır |
| Geri alma sonrasında sayaçlar uyuşmuyorsa | Teslim edilecek sürüm oluşturulmaz |
| Grafik arayüz açılmıyorsa | Aynı işlevlerle konsol programı kullanılır |

#### 4.1.2. UYGUNLUK TESTLERİ

| Test grubu | Kapsam |
|---|---|
| Çekirdek | T-01 – T-13, T-17, T-18, T-21, T-22 |
| KDA-32 karşılaştırması | T-14 – T-16 |
| Yeni Assembly yordamları | T-19, T-20 |
| KDA-S | YZ-1 |
| Yapay zeka başarımı | YZ-2, YZ-3, YZ-5, YZ-6, YZ-10, YZ-11 |
| Model yönetimi | YZ-4, YZ-7, YZ-8, YZ-9 |
| Kendiliğinden eşleştirme ve arayüz | YZ-12, FG-19, FG-23 – FG-28 |

Başarısız test silinmeyecek veya beklenen sonucu değiştirilerek geçirilmeyecektir. Hata giderilecek ya da raporda açıklanacaktır.

**Test sonuç kaydının biçimi**

| Alan | Örnek |
|---|---|
| Test kodu | YZ-1 |
| Kod sürümü | Commit kimliği |
| Tarih ve yapılandırma | Win32 Debug ve Release |
| Girdi veya tohum | Tohum 7001 |
| Beklenen ve gerçekleşen | Eşit matris / eşit matris |
| Sonuç | Geçti, kaldı veya uygulanamadı |

"Uygulanamadı" sonucu "geçti" sayılmayacaktır. Debug ve Release sürümlerinin ikisi de sınanacaktır, çünkü derleyici iyileştirmeleri Assembly yazmaçlarının yanlış kullanımını yalnızca Release sürümünde ortaya çıkarabilir.

#### 4.1.3. ONAY

Teslim onayı öğretim üyesinindir. Onay öncesinde şu liste tamamlanacaktır:

- Zorunlu gereksinimlerin tamamı çalışıyor.
- Test sonuçları ve ulaşılamayan hedefler raporda yer alıyor.
- O-1 – O-3 için alınan yanıtlar uygulanmış.
- Program, geliştirme aracı bulunmayan bir Windows bilgisayarda açılıyor.

Onay sırasında öğretim üyesine çalışan program, rapor, test sonuçları ve kaynak kod teslim edilecektir. Bilinen eksikler ayrıca belirtilecektir. Teslimden sonra yapılan değişiklikler ayrı bir sürüm olarak işaretlenecek, değerlendirilen sürümün üzerine yazılmayacaktır.

## 5. İZLEME VE DEĞERLENDİRME

Aşağıdaki uyarı koşullarını geliştirici denetler; program bunlar için otomatik uyarı üretmez. İzleme, proje ilerlemesini ve çalışan sistemi; değerlendirme ise hedeflere ne ölçüde ulaşıldığını ele alacaktır.

### 5.1. İZLEME

| İzlenen | Kaynak | Uyarı koşulu |
|---|---|---|
| Harcanan saat | Yineleme kaydı | Plandan %20 sapma |
| Açık talep sayısı | Sayaçlar | Sürekli artış |
| Kabul ve tamamlama oranı | Geri bildirimler | Son 32 sonuçta doğrulama değerinin 10 puan altı |
| İş yükü payı | Destekçi sayaçları | %60 üzeri |
| Kategori ve refakat bazında başarı | Geri bildirimler | Genel başarıdan 10 puan düşük |
| Model sürümü ve reddedilen modeller | Model kaydı | Üst üste üç ret |
| L1 isabet oranı, KDA-S çevrimi ve PE doluluğu | Donanım sayaçları | Yalnızca bilgi amaçlı |

Son 32 sonuç küçük bir örnektir. Bu nedenle uyarı modeli otomatik değiştirmeyecek, yalnızca inceleme başlatacaktır.

**Göstergelerin hesaplanması**

| Gösterge | Hesap |
|---|---|
| Karşılanma oranı | Zamanında tamamlanan talep / süresi sonuçlanan talep |
| İlk öneri kabul oranı | Birinci sıradaki adayın kabulü / birinci sıradaki adayın seçilme sayısı |
| İş yükü payı | En çok iş tamamlayan %10'un işleri / bütün tamamlanan işler |
| L1 isabet oranı | İsabet / (isabet + ıska) |
| PE doluluğu | Yararlı çarp-topla / (64 × toplam çevrim) |
| Zaman sapması | (Harcanan saat − planlanan saat) / planlanan saat |

Henüz son tarihi gelmemiş talepler karşılanma oranına katılmayacaktır. Bu talepler başarısız sayılırsa sistem yeni açılan talep çokken olduğundan kötü görünür. Ayrıca payda çok küçükse yalnızca yüzde değil, sayı da gösterilecektir: "3 talepten 2'si".

### 5.2. DEĞERLENDİRME

| Hedef | Ölçüt | Python ön denemesi | C++ sonucu |
|---|---|---|---|
| H-1 | T-06, T-17 | – | Uygulamadan sonra |
| H-2 | T-03, T-10, T-22 | – | Uygulamadan sonra |
| H-3 | YZ-2, YZ-6 | Sağlandı | Uygulamadan sonra |
| H-3 | YZ-10 | %55 (sınır %60) | Uygulamadan sonra |
| H-3 | YZ-11, YZ-12 | – | Uygulamadan sonra |
| H-4 | YZ-7, YZ-8 | Denenmedi | Uygulamadan sonra |
| H-5 | YZ-1 | Ön modelde sağlandı | Uygulamadan sonra |
| H-6 | 3.6.5 ve T-01 – T-16 | – | Uygulamadan sonra |

Değerlendirmede şu sınırlar açıkça belirtilecektir:

- Başarı oranları sentetik veriye aittir.
- Anlam Ağı üretilmiş cümlelerle eğitilecektir; gerçek öğrenci mesajlarındaki başarısı bu çalışmada ölçülemeyecektir.
- KDA-S bir benzetimdir; çevrim kazancı gerçek süre kazancı değildir.
- Gizli katmanın doğrusal modele katkısı ön denemede yaklaşık 1 puandır.
- Ağ yalnızca önerilen adayların sonucunu görür. Hiç önerilmeyen adaylar hakkında bilgi edinemez.

**Sonuçların yorumlanması**

| Ortaya çıkan durum | Yorum | Yapılacak iş |
|---|---|---|
| YZ-2 ve YZ-6 sağlandı | Ağ, simülatörde yararlı | Sonucu sınırlarıyla raporla |
| YZ-2 sağlandı, YZ-6 sağlanamadı | İyi ilk öneri bütün sistemi iyileştirmiyor | Aday sayısı ve günlük sınırı incele |
| YZ-6 sağlandı, YZ-10 sağlanamadı | Kazanç az sayıda kişiye yükleniyor | Haftalık sınırı 1'e indir ve yeniden ölç |
| Python'da sağlandı, C++'ta sağlanamadı | Uygulama veya veri farkı olabilir | Gradyan denetimi ve ara değer karşılaştırması |
| Hiçbiri sağlanamadı | Yapay zekanın yararı gösterilemedi | Sonucu açıkla, mimari gösterimini sürdür |

Değerlendirme yalnızca başarılı sonuçları seçmeyecektir. Bir deney tekrarlandığında önceki sonucun neden geçersiz sayıldığı yazılacak, neden yoksa iki sonuç birlikte verilecektir.

## 6. BAKIM AŞAMASI

Bu bölüm, ders teslimine kadar yapılacak bakım işlerini kapsar. Gerçek kullanıma özgü işler ayrıca belirtilmiştir.

### 6.1. PERFORMANS İZLEME VE DEĞERLENDİRME

Başarım, hem yazılım hem model açısından izlenecektir.

#### 6.1.1. SİSTEM BAŞARIM ÖLÇÜTLERİNİN SÜREKLİ İZLENMESİ

Puanlama süresi, KDA-S çevrimi, L1 isabet oranı ve YZ-2, YZ-6, YZ-10 değerleri her sürümde aynı tohumlarla ölçülecektir.

Karşılaştırma için sabit bir ölçüm kümesi kullanılacaktır. Küme değiştirilirse eski sürüm de yeni kümede yeniden ölçülecektir. Farklı kümelerde elde edilen iki oran doğrudan karşılaştırılmayacaktır.

#### 6.1.2. KULLANICI DENEYİMİ ÖLÇÜTLERİNİN TAKİBİ

Talep açma süresi, hatalı giriş sayısı ve ilk teklifin kabul edilme oranı izlenecektir. Deneme kullanıcılarından kimlik bilgisi alınmayacaktır.

**Kullanıcı deneme görevleri**

| Görev | Başarılı sayılma koşulu |
|---|---|
| Not talebi aç | Yardımsız tamamlanır |
| Gelen teklifi bul ve cevapla | Yardımsız tamamlanır |
| Kendine uygun bir iş üstlen | Neden uygun bulunduğunu söyleyebilir |
| Üstlendiğin işin bittiğini bildir | Kimin onaylayacağını söyleyebilir |
| Yanlış talebi geri al | İşlevi bir dakika içinde bulur |
| Engelsiz rotayı göster | Normal rotadan farkını anlar |

#### 6.1.3. SİSTEM KAYNAKLARININ KULLANIM ÇÖZÜMLEMESİ

Bellek ve işlemci kullanımı, açılıştaki örnek veriyle Visual Studio tanılama araçlarında incelenecektir.

Ölçümler Release sürümünde, aynı bilgisayarda ve en az beş tekrarla yapılacaktır. Ortanca süre raporlanacak, ilk çalıştırma ayrıca belirtilecektir. KDA-S benzetiminin süresi donanım süresi olarak yorumlanmayacaktır.

#### 6.1.4. BAŞARIM EĞİLİMLERİNİN ÇÖZÜMLENMESİ

Model başarısı sürüm sırasına göre çizilecektir. Tek ölçümdeki düşüş değil, birkaç tohumda tekrarlanan düşüş sorun sayılacaktır.

Başarı düşüşünde ilk soru modelin mi, verinin mi değiştiği olacaktır. Yeni dönemde ders programları değiştiğinde ortak saatler azalabilir. Bu durumda düşüş modelden değil, uygun adayların azalmasından kaynaklanabilir. Uygun aday sayısı bu nedenle başarı oranıyla birlikte gösterilecektir.

#### 6.1.5. DARBOĞAZ NOKTALARININ TESPİTİ

| Olası darboğaz | Önlem |
|---|---|
| Her aday için Dijkstra çalıştırmak | Talep binasından tek çalıştırma |
| Adayları tek tek puanlamak | Yığın hâlinde puanlama |
| Her talep için bütün destekçileri taramak | Binaları yakından uzağa tarayıp ilk uygun uzaklıkta durmak |
| Yeniden eğitimin arayüzü bekletmesi | Eğitimi kullanıcı onayıyla başlatmak |

#### 6.1.6. HİZMET SEVİYESİ ANLAŞMASI UYUMLULUĞU KONTROLÜ

Ders projesinde hizmet seviyesi anlaşması yoktur. Bunun yerine NG-04'teki 1 saniyelik puanlama hedefi izlenecektir.

### 6.2. HATA TESPİTİ VE DÜZELTME

Hatalar kaydedilecek, önem derecesine göre sıralanacak ve testle kapatılacaktır.

#### 6.2.1. SİSTEM GÜNLÜKLERİNİN DÜZENLİ İNCELENMESİ

`sistem_gunlugu.log` her yineleme sonunda uyarı ve hata kayıtları için incelenecektir. Model eğitimi, kabul ve ret kararları da hem konsolda hem arayüzde günlüğe yazılacaktır.

**Günlüğe eklenecek olaylar**

| Olay | Kaydedilecek bilgi |
|---|---|
| Teklif | Talep no, aday sayısı, model sürümü; toplu eşleştirmede yalnızca gönderilen teklif sayısı |
| Aday bulunamadı | Elenme nedenlerinin sayıları |
| Kabul, ret, tamamlama | Talep no ve sonuç |
| Yeniden eğitim, kabul veya ret | Sonuç sayısı, eski ve yeni hata |
| Geri alma, önceki modele dönüş | İşlem ve model sürümü |
| Dosya kaydı, yüklemesi ve hatası | Dosya yolu ve hata türü |

Refakat bayrağı, boş saatler ve kişisel açıklamalar günlüğe yazılmayacaktır.

#### 6.2.2. HATA RAPORLARININ ÇÖZÜMLENMESİ

Her hata için girdi, beklenen sonuç, gerçekleşen sonuç ve model sürümü kaydedilecektir. Model hatasında veri tohumu da yazılacaktır.

#### 6.2.3. KRİTİK HATALARIN ACİL MÜDAHALE İLE ÇÖZÜLMESİ

Çökme, veri kaybı, yanlış uygunluk kararı ve engelsiz rotada merdiven önerilmesi kritik sayılacaktır. Diğer işler durdurulup önce bu hatalar giderilecektir.

Kritik hatada önce veri korunacaktır: kayıt durdurulacak, mevcut dosyanın kopyası alınacak ve hata bu kopya üzerinde incelenecektir. Düzeltme doğrulanmadan asıl dosya kullanılmayacaktır.

#### 6.2.4. KÜÇÜK HATALARIN PLANLI BAKIM DÖNEMLERİNDE GİDERİLMESİ

Yazım, hizalama ve görünüm hataları Y4 yinelemesinde toplu olarak düzeltilecektir.

#### 6.2.5. KÖK NEDEN ÇÖZÜMLEMESİNİN YAPILMASI

Hata önce en küçük girdiyle yeniden üretilecektir. Ardından veri, öznitelik, ağırlık, KDA-S ve arayüz sırasıyla incelenerek kaynağı bulunacaktır.

**Örnek inceleme: Ağ hep aynı kişiyi öneriyor**

| Sıra | Soru | Denetim |
|---|---|---|
| 1 | Aday listesinde başka kişi var mı? | Elenme nedenleri |
| 2 | Haftalık sınır uygulanıyor mu? | Son iki kabul günü |
| 3 | Adayların girdileri farklı mı? | 32 öznitelik |
| 4 | Ağırlıklar doğru yüklendi mi? | Model sürümü ve sağlama toplamı |
| 5 | KDA-S sonucu doğru mu? | C++ matris çarpımı |
| 6 | Sıralama doğru yönde mi? | Büyükten küçüğe z değerleri |

Bu sıra, basit veri hatalarını ağın yeniden eğitilmesinden önce ortaya çıkarır.

#### 6.2.6. HATA TEKRARINI ÖNLEYİCİ TEDBİRLERİN ALINMASI

Düzeltilen her hata için, düzeltme olmadan başarısız olan bir test eklenecektir. D-1 – D-3 kararları T-17, T-18 ve T-03 ile denetlenecektir.

#### 6.2.7. HATA TAKİP SİSTEMLERİNİN KULLANILMASI

Tek kişilik projede basit bir hata tablosu yeterli olacaktır. Her kayıt ilgili commit ile eşleştirilecektir.

Hata tablosunda kod, tarih, önem, bulunduğu sürüm, yeniden üretme adımı, durum ve düzeltme commit'i bulunacaktır.

### 6.3. VERİ YEDEKLEME VE GÜVENLİK

Yedekleme, kullanıcı verisini ve kaynak kodu kapsayacaktır.

#### 6.3.1. OTOMATİK YEDEKLEME SİSTEMLERİNİN KONTROLÜ

Program `.bin` dosyasını önce `.tmp` olarak yazacak, yazma tamamlanınca asıl dosyanın yerine geçirecek ve son beş yedeği saklayacaktır.

Kaynak kod yerel Git deposunda izlenecek, `build/` klasörü depoya alınmayacak ve özel bir uzak kopya oluşturulacaktır.

**Yedekleme planı**

| Veri | Sıklık | Saklama |
|---|---|---|
| Kaynak kod | Her çalışma günü | Git ve özel uzak kopya |
| `.bin` dosyası | Her kayıtta | Son beş yedek |
| Kabul edilen model | Her kabulde | Mevcut ve önceki sürüm |
| Ölçüm sonuçları | Her karar kapısında | Teslime kadar |
| Rapor | Her değişiklikte | Git |

OneDrive eşitlemesi tek başına yedek sayılmayacaktır. Yanlışlıkla silinen veya bozulan dosya diğer kopyaya da eşitlenebilir.

#### 6.3.2. YEDEKLEME STRATEJİLERİNİN TEST EDİLMESİ

Kayıt sırasında programın kapanması ve hedef klasörün yazmaya kapalı olması denenecektir.

#### 6.3.3. VERİ GERİ YÜKLEME TESTLERİNİN YAPILMASI

En yeni yedek boş bir programa yüklenecek; profil, talep, geri bildirim ve ağırlıklar karşılaştırılacaktır.

Geri yükleme testi yalnızca dosyanın açılmasıyla tamamlanmayacaktır. Aynı talep için kayıttan önce ve sonra üretilen ilk üç aday karşılaştırılacaktır. Bu kontrol, verinin yanında ağırlık ve ölçeklerin de doğru yüklendiğini gösterir.

#### 6.3.4. GÜVENLİK AÇIKLARININ TARANMASI

Derleyici uyarıları, MSVC kod çözümlemesi ve sınır dışı girdiler kullanılacaktır. Dosya sayaçları ve iş tanımlayıcısı öncelikle incelenecektir.

#### 6.3.5. SIZMA TESTLERİNİN GERÇEKLEŞTİRİLMESİ

Program ağ bağlantısı kullanmadığından ağ sızma testi yapılmayacaktır. Bunun yerine bozuk ve rastgele değiştirilmiş `.bin` dosyalarıyla dayanıklılık testi uygulanacaktır.

**Bozuk dosya testleri**

| Bozma biçimi | Beklenen davranış |
|---|---|
| Dosyanın yarısını silme | Boyut hatası |
| İmzayı değiştirme | İmza hatası |
| Kayıt sayısını çok büyütme | Bellek ayrılmadan ret |
| Ağırlık baytını değiştirme | Sağlama toplamı hatası |
| Olmayan destekçi numarası | Kayıt tutarlılığı hatası |
| Desteklenmeyen sürüm | Sürüm mesajı |

#### 6.3.6. ERİŞİM KONTROLLERİNİN GÖZDEN GEÇİRİLMESİ

Ders sürümünde giriş yalnızca öğrenci numarasıyladır ve şifre yoktur. Bu, kimin adına işlem yapıldığını belirler, kimliği kanıtlamaz; numarayı bilen herkes o hesaba girebilir. Gerçek kullanımda üniversitenin kimlik doğrulama sistemi gerekir. Dosyalar Windows kullanıcı izinleriyle korunur. Gerçek kullanımda öğrenci, gönüllü ve yönetici yetkileri ayrılacaktır.

#### 6.3.7. GÜVENLİK YAMALARININ UYGULANMASI

Windows ve Visual Studio güncellemeleri teslimden önceki son üç günde yapılmayacaktır. Daha önce yapılan her güncellemeden sonra bütün testler çalıştırılacaktır.

#### 6.3.8. ŞİFRELEME PROTOKOLLERİNİN GÜNCELLENMESİ

`.bin` dosyası şifrelenmeyecek ve yalnızca sentetik veri içerecektir. Gerçek veri kullanılacaksa önce şifreleme ve anahtar yönetimi eklenecektir.

### 6.4. KOD YENİDEN YAPILANDIRMA VE EN İYİLEME

Kod değişiklikleri küçük adımlarla ve testler korunarak yapılacaktır.

#### 6.4.1. KODUN YENİDEN YAPILANDIRILMASI

Destekçi seçimi, kontrol biriminden ayrı bir modülde (`DayanismaMotoru`) tutulacaktır. En yakın yöntemi ile Uyum Ağı simülatörde aynı arayüzle değiştirilebilecektir.

Yeniden yapılandırma, davranış değişikliğiyle aynı commit içinde yapılmayacaktır. Önce mevcut davranışı sabitleyen test yazılacak, kod taşınacak, testler geçtikten sonra yeni davranış eklenecektir.

#### 6.4.2. GEREKSİZ KOD PARÇALARININ TEMİZLENMESİ

Önceki tasarımdaki sabit 40 bina değeri ve destekçi seçmeyen eşleştirme yolu yeni kodda yer almayacaktır. KDA-32 karşılaştırma için kullanıldığından korunacaktır.

#### 6.4.3. ALGORİTMALARIN EN İYİLENMESİ

İyileştirmeye önce ölçümle karar verilecektir. Dijkstra O(V²) olsa da en fazla 256 binada yeterli olması beklenmektedir.

Dijkstra sonucu, aynı binadan açılan talepler için saklanacaktır. Yol bilgisi değiştiğinde eski sonucun kullanılmaması için harita her atandığında bu kayıtlar silinecektir.

#### 6.4.4. KOD KALİTESİ ÖLÇÜTLERİNİN İYİLEŞTİRİLMESİ

Kod `/W4` uyarı düzeyinde derlenecektir. Yeni kodda uyarı bırakılmayacaktır.

#### 6.4.5. TASARIM KALIPLARININ UYGULANMASI

- **Strateji:** Simülatördeki destekçi seçme yöntemleri.
- **Durum makinesi:** Talep durumu ve KDA-S denetleyicisi.
- **Komut:** İşlem kodları ve geri alma kayıtları.

#### 6.4.6. KOD KUSURLARININ GİDERİLMESİ

Tekrarlanan sabitler `turler.h` içinde toplanacak, uzun fonksiyonlar görevlerine göre bölünecektir.

#### 6.4.7. TEKNİK BORCUN AZALTILMASI

| Borç | Planlanan çözüm |
|---|---|
| Geri bildirimdeki seçim yanlılığı | İki koşullu kabul kuralı; gerekirse bilinçli keşif önerileri denenecektir |
| Yalnızca x86 desteği | Ders gereksinimi olduğu için korunacaktır |
| Python ve C++ simülatörleri | Teslimde C++ sürümü esas alınacaktır |

### 6.5. VERİ TABANI BAKIMI

Projede veri tabanı yoktur. Bu başlıklar bellek içi yapılar ve `.bin` dosyası için karşılıklarıyla ele alınmıştır.

#### 6.5.1. DİZİNLERİN YENİDEN OLUŞTURULMASI VE EN İYİLENMESİ

Hash tablosu, doluluk oranı 1'i aştığında otomatik genişleyecek; veri yapıları ekranı o anki kova sayısını ve doluluğu gösterecektir. AVL her ekleme ve silmede dengelenecektir. Dosya açıldığında bütün dizinler kayıtlardan yeniden kurulacaktır.

#### 6.5.2. VERİ TABANI PARÇALANMASININ GİDERİLMESİ

Dosya her kayıtta baştan yazıldığından içinde boşluk oluşmayacaktır.

#### 6.5.3. ESKİ KAYITLARIN ARŞİVLENMESİ

Tamamlanan talepler çift yönlü listede tutulacaktır. Defterde en çok 4096 geri bildirim tutulur. Defter dolunca sonuçlanmış en eski 1024 kayıt silinir; açık taleplere ait ret kayıtları ve bekleyen eşleşmeler korunur. Destekçinin öneri, kabul ve tamamlama sayaçları silmeden etkilenmez.

Silinen geri bildirimlerin ham öznitelikleri geri getirilemez, kişi geçmişi de kalan kayıtlardan yeniden hesaplanır. Program silmeden önce kendiliğinden yedek almayacaktır; uzun kullanımda dosyanın önceden kaydedilmesi gerekir. 4096 sınırı bir tasarım varsayımıdır; ders sürümünde bu sayıya ulaşılması beklenmemektedir.

#### 6.5.4. VERİ BÜTÜNLÜĞÜ KONTROLLERİNİN YAPILMASI

İmza, sürüm, boyut, kayıt sayısı ve sağlama toplamı denetlenecektir. Geri bildirimdeki öğrenci numarasının ve eşleşmiş taleplerin geri bildirim kaydının tutarlılığı da kontrol edilir.

**Açılışta yapılacak tutarlılık denetimleri**

| Denetim | Beklenen |
|---|---|
| Tamamlama ve kabul sayısı | Tamamlama ≤ kabul ≤ öneri |
| Aktif görev | Destekçinin EŞLEŞTİ durumundaki taleplerinin sayısından az değil |
| Talep numarası | Tekrarsız ve 1–4095 arasında |
| Eşleşen talep | Geçerli bir destekçi numarası var |
| Model | Boyut, sürüm ve ölçek değerleri geçerli |

#### 6.5.5. VERİ TABANI İSTATİSTİKLERİNİN GÜNCELLENMESİ

Kabul, ret ve tamamlama sayaçları her geri bildirimde güncellenecektir. Açılışta talep ve destekçi toplamlarının tutarlılığı denetlenecektir.

#### 6.5.6. SAKLI YORDAMLARIN EN İYİLENMESİ

Saklı yordam yoktur. Karşılığı olan Assembly yordamları C++ sürümleriyle doğruluk ve süre açısından karşılaştırılacaktır.

#### 6.5.7. VERİ TABANI BOYUTUNUN KONTROL EDİLMESİ

3.2.2'deki kayıt boyutlarına göre 200 destekçi, 1000 talep, 4096 geri bildirim ve iki model yaklaşık 226 KB yer tutacaktır. Dosya boyutu her sürümde bu hesapla karşılaştırılacaktır.

### 6.6. SİSTEM KAYNAKLARININ EN İYİLENMESİ

Kaynak kullanımı yerel bilgisayar üzerinden izlenecektir.

#### 6.6.1. BELLEK SIZINTILARININ TESPİTİ VE DÜZELTİLMESİ

Debug sürümünde CRT sızıntı denetimi kullanılacak, bütün modüller bu denetimden geçecektir.

#### 6.6.2. DİSK ALANININ TEMİZLENMESİ

`build/` klasörü birkaç yüz MB yer kaplayabilir ve yeniden üretilebilir. Gerektiğinde temizlenecek, depoya eklenmeyecektir.

#### 6.6.3. GEÇİCİ DOSYALARIN SİLİNMESİ

Yarım kalan `.tmp` dosyası program açılırken silinecek ve bu davranış sınanacaktır.

#### 6.6.4. GÜNLÜK DOSYALARININ DÖNDÜRÜLMESİ

Günlük 1 MB'a ulaştığında döndürülecek ve üç eski dosya saklanacaktır.

#### 6.6.5. AĞ TRAFİĞİNİN ÇÖZÜMLENMESİ

Program ağ trafiği oluşturmayacaktır. Teslim öncesinde açık bağlantı bulunmadığı doğrulanacaktır.

#### 6.6.6. ÖNBELLEK MEKANİZMALARININ EN İYİLENMESİ

16 satırlı L1 ders kapsamındaki yapısını koruyacaktır. Profil değiştiğinde ilgili satır güncellenecek veya geçersiz kılınacaktır.

#### 6.6.7. YÜK DENGELEME AYARLARININ GÖZDEN GEÇİRİLMESİ

Sunucu yük dengelemesi yoktur. Bu projedeki karşılığı destekçilerin iş yüküdür. Haftalık 2 görev sınırı YZ-10 sonucuna göre gözden geçirilecektir.

Haftalık sınır yalnızca toplam sayıyı dengeler, işlerin ağırlığını dengelemez. Bir kitap teslimi ile uzun bir refakat aynı sayılır. Sonraki sürümde görev süresi kaydedilirse sınır saat üzerinden tanımlanabilir.

### 6.7. LİSANS YÖNETİMİ

Lisans yönetimi, kullanılan geliştirme araçlarıyla sınırlıdır.

#### 6.7.1. YAZILIM LİSANSLARININ ENVANTERİNİN TUTULMASI

| Araç | Kullanım | Lisans |
|---|---|---|
| Visual Studio Community | Derleme | Microsoft Community koşulları |
| Git | Sürüm kontrolü | GPLv2 |
| Python ve NumPy | Yalnızca ön deneme | PSF, BSD |

Python yalnızca analiz sırasında yapılan deneylerde kullanılmıştır. Teslim edilecek programın çalışması için Python kurulması gerekmeyecektir.

#### 6.7.2. LİSANS YENİLEME TARİHLERİNİN TAKİBİ

Süreli ücretli lisans yoktur. Visual Studio oturumunun açık olduğu teslimden önce kontrol edilecektir.

#### 6.7.3. LİSANS UYUMLULUĞUNUN SAĞLANMASI

Araçların kullanım koşulları teslimden önce yeniden kontrol edilecektir.

#### 6.7.4. KULLANILMAYAN LİSANSLARIN TESPİT EDİLMESİ

Kullanılmayan araçlar proje belgelerinden çıkarılacaktır.

#### 6.7.5. LİSANS MALİYETLERİNİN EN İYİLENMESİ

Lisans maliyeti 0 TL'dir ve ücretli araç eklenmeyecektir.

#### 6.7.6. AÇIK KAYNAK BİLEŞENLERİN LİSANS KONTROLÜ

Teslim edilecek C++ programına üçüncü taraf kaynak kod eklenmeyecektir. Eklenirse kaynağı ve lisansı belirtilecektir.

### 6.8. BELGELENDİRME GÜNCELLEME

Belgeler, kod değişikliğiyle aynı yinelemede güncellenecektir.

#### 6.8.1. SİSTEM DEĞİŞİKLİKLERİNİN BELGELERE İŞLENMESİ

| Değişiklik | Güncellenecek bölüm |
|---|---|
| Komut veya kayıt biçimi | 3.2.2 |
| KDA-S yapısı | 3.5 |
| Ağ, girdi veya kabul ölçütü | 3.4.4, 3.6 |
| Simülatör kuralı | 3.6.6, 3.6.7 |
| Takvim | 1.4, 2.5 |

#### 6.8.2. UYGULAMA PROGRAMLAMA ARAYÜZÜ BELGELERİNİN GÜNCELLENMESİ

Program dışarıya API açmayacaktır. Modül başlık dosyalarındaki açıklamalar güncel tutulacaktır.

#### 6.8.3. KULLANICI KILAVUZLARININ GÖZDEN GEÇİRİLMESİ

Kısa kılavuz; kayıt ve giriş, cümleyle talep açma, teklife cevap verme, iş üstlenme, sonuç bildirme, geri alma ve kaydetme adımlarını içerecektir.

**Kullanıcı kılavuzunun taslağı**

| Bölüm | İçerik |
|---|---|
| Başlangıç | Programı açma; örnek verinin kendiliğinden gelmesi |
| Hesabım | Kaydolma, giriş, bina, konu ve boş saatleri girme |
| Yardım İste | Cümleyi yazma, anlaşılan alanları denetleme |
| Teklif | Gelen teklifi kabul etme veya reddetme |
| Talepler | Talep arama, listeden iş üstlenme |
| Rota | Normal ve engelsiz yol |
| Sonuç | "Yardım Ettim" bildirimi, onaylama veya yarıda deme, tamamlananları görme |
| Geri alma | Hangi işlemlerin geri alınabildiği |
| Kayıt | Kaydetme ve yedekten açma |

#### 6.8.4. TEKNİK BELGELENDİRMENİN GÜNCEL TUTULMASI

README, derleme adımları ve test sayısı her yineleme sonunda kontrol edilecektir.

Belgede verilen her sayısal sonucun yanında kaynağı bulunacaktır: ön deneme, C++ ölçümü veya tasarım varsayımı. C++ sonucu elde edildiğinde Python değeri silinmeyecek, iki değer ayrı sütunda gösterilecektir.

#### 6.8.5. SORUN GİDERME REHBERLERİNİN GÜNCELLENMESİ

| Belirti | İlk kontrol |
|---|---|
| `__asm` derlenmiyor | Hedef Win32 olmalı |
| Öneri çıkmıyor | Yetkinlik, ortak saat, sınav ve aktif görev sınırı |
| Dosya açılmıyor | İmza, sürüm ve sağlama toplamı; ardından son yedek |
| Öneriler kötüleşti | Model sürümü ve reddedilen model kaydı |
| Rota bulunamıyor | Engelsiz yol bağlantıları |

#### 6.8.6. MİMARİ ŞEMALARININ REVİZE EDİLMESİ

3.2'deki akış, 3.2.2'deki durum ve 3.5.2'deki denetleyici şemaları kodla karşılaştırılacaktır.

## 7. SÜREÇ YÖNETİMİ VE KOORDİNASYON

Süreç yönetimi, tek kişilik projeye uygun olacak kadar sade tutulacaktır.

### 7.1. İLETİŞİM VE KOORDİNASYON

İletişimin amacı, tasarım kararlarını zamanında onaylatmak ve gerçek kullanıcı görüşünü simülatöre yansıtmaktır.

#### 7.1.1. PAYDAŞ İLETİŞİM MATRİSİ

| Paydaş | Konu | Kanal | Zaman |
|---|---|---|---|
| Öğretim üyesi | O-1 – O-3, ilerleme, teslim | Ders veya e-posta | Y0, Y1 sonu, Y5 |
| Görüşülen öğrenciler | 1.1.1.2'deki sorular | Yüz yüze | Y0–Y1 |
| Deneme kullanıcıları | Arayüzün anlaşılırlığı | Yüz yüze | Y4 |

Bütün paydaşlara aynı ayrıntı verilmeyecektir. Öğretim üyesine mimari kararlar ve ölçüm sonuçları, öğrencilere ise uygulamanın kullanımı ve kişisel veriye etkisi anlatılacaktır. Görüşmelerde alınan öneriler kaydedilecek, kabul edilmeyenlerin nedeni belirtilecektir.

#### 7.1.2. DÜZENLİ DURUM TOPLANTILARI

Her yineleme sonunda 15 dakikalık kişisel değerlendirme yapılacaktır: Ne bitti, ne kaldı, hangi risk değişti, sıradaki iş nedir?

**Yineleme değerlendirmesinde yanıtlanacak sorular**

| Soru | Kaydedilecek sonuç |
|---|---|
| Hangi ölçüt karşılandı? | Test veya ölçüt kodu |
| Plandan ne kadar sapıldı? | Saat ve yüzde |
| Hangi varsayım değişti? | Eski ve yeni değer |
| Hangi risk büyüdü? | Yeni skor |
| Sonraki yinelemede ne çıkarılabilir? | Gereksinim kodu |

#### 7.1.3. YÜKSELTME PROSEDÜRLERİ

| Durum | Yapılacak |
|---|---|
| Teknik sorun 2 saatte çözülemedi | Sorun küçültülecek, alternatif çözüme geçilecek |
| Plandan %20 sapıldı | Kapsam kesme sırası uygulanacak |
| Ders gereksinimi belirsiz | Öğretim üyesine sorulacak |
| Zorunlu gereksinim tehlikede | Öğretim üyesine beklenmeden bilgi verilecek |

#### 7.1.4. İLETİŞİM ŞABLONLARI

**İlerleme notu:** Yineleme / biten işler / test sonucu / risk / sıradaki iş.

**Öğretim üyesine soru:** Konu / mevcut durum / önerilen seçenek / istenen karar.

**Hata kaydı:** Kod / önem / girdi / beklenen / gerçekleşen / neden / düzeltme.

**Model kaydı:** Sürüm / tohum / veri sayısı / YZ-2 / YZ-6 / YZ-10 / kabul veya ret.

**Örnek ilerleme notu**

| Alan | İçerik |
|---|---|
| Yineleme | Y1, 28 Aralık – 3 Ocak |
| Biten | Bu alan çalışma tamamlandığında doldurulacaktır |
| Test sonucu | YZ-2 ve YZ-6 ölçümleri |
| Risk | R-1 ve R-3'ün güncel skoru |
| Sıradaki iş | Y2.1 veya karar kapısı planı |

#### 7.1.5. ZAMAN ÇİZELGESİ KOORDİNASYONU

Takvim 2.5.1.1'dedir. Final sınavı tarihleri kesinleşince Y1–Y4 yeniden kontrol edilecek, teslim tarihi değiştirilmeden kapsam ayarlanacaktır.

Takvim değişikliğinde önce bağımlı işler denetlenecektir. Örneğin D-1 gecikirse öneri akışı da gecikir, ancak KDA-S dizisi ilerleyebilir. Boşalan zaman öncelikle kritik yoldaki işlere verilecektir.

#### 7.1.6. EKİPLER ARASI İŞ BİRLİĞİ

Projede ayrı ekip yoktur. Birbirine bağlı modüller sabit arayüzlerle ayrılacak, böylece simülatör, KDA-S ve arayüz bağımsız sınanabilecektir.

### 7.2. KALİTE GÜVENCESİ

Kalite güvencesi; kod incelemesi, kalite kapıları, testler ve hata kaydından oluşacaktır.

#### 7.2.1. KOD İNCELEME SÜREÇLERİ

İkinci bir geliştirici olmadığından kod, yazıldıktan sonraki gün şu listeyle yeniden okunacaktır:

- Dizi ve dosya sınırları denetleniyor mu?
- Assembly yordamı `EBX`, `ESI` ve `EDI` değerlerini koruyor mu?
- Yeni işlem geri alınabiliyor mu?
- Test, hatalı davranışta gerçekten başarısız oluyor mu?

Yapay zeka araçlarından alınan kod da aynı incelemeden geçecektir. Geliştirici açıklayamadığı bir kodu teslim sürümüne almayacaktır. Bu kural hata riskini azaltır ve kodun geliştirici tarafından anlaşılmasını sağlar.

#### 7.2.2. KALİTE KAPILARININ TANIMI

| Kapı | Zaman | Geçiş koşulu |
|---|---|---|
| KP-1 Çekirdek | Y0 sonu | İlk commit, T-17 ve T-18 |
| KP-2 Model | Y1 sonu | C++ sürümünde YZ-2; YZ-6 ölçülmüş |
| KP-3 Donanım | Y2 sonu | YZ-1 ve int8 kaybı en fazla 2 puan |
| KP-4 Bütünleştirme | Y3 sonu | YZ-6, YZ-7, YZ-8, YZ-10, YZ-11, YZ-12 |
| KP-5 Teslim | Y4 sonu | Bütün testler ve 4.1.3'teki liste |

Kapı geçilemezse sonraki işe başlamadan 2.5.1.1'deki karar uygulanacaktır.

**Kapı geçilemediğinde verilecek karar**

| Kapı | En küçük kabul edilebilir çıktı | Ertelenebilecek iş |
|---|---|---|
| KP-1 | Destekçi seçebilen çekirdek (D-1) | – |
| KP-2 | Ölçülmüş model ve açıklanmış sonuç | Ayar denemeleri |
| KP-3 | Doğru 8×8 karo çarpımı | Çevrim görselleştirmesi |
| KP-4 | Çalışan öneri ve geri bildirim | FG-12 |
| KP-5 | Zorunlu gereksinimler ve rapor | FG-16, FG-18 |

#### 7.2.3. TEST STANDARTLARI

- Her yeni işlev için normal, sınır ve hatalı girdi sınanacaktır.
- Rastgele testlerin tohumu kaydedilecektir.
- Model karşılaştırmaları aynı sanal kampüslerde yapılacaktır.
- Tasarım seçimi için kullanılan tohumlar son testte kullanılmayacaktır.

**Test düzeyleri**

| Düzey | Örnek | Amaç |
|---|---|---|
| Birim | Tek Assembly yordamı | Hatanın yerini daraltmak |
| Bileşen | KDA-S'de tek katman | Modül içi akışı doğrulamak |
| Bütünleştirme | Cümleden teklife | Modüller arası veriyi doğrulamak |
| Dayanıklılık | Bozuk dosya, boş aday listesi | Güvenli hata davranışı |
| İstatistiksel | 30 sanal kampüs | Ağın yararını ölçmek |
| Kullanıcı | Altı deneme görevi (6.1.2) | Anlaşılırlığı görmek |

#### 7.2.4. KALİTE ÖLÇÜTLERİNİN TAKİBİ

| Ölçüt | Hedef |
|---|---|
| Geçen zorunlu test | %100 |
| Açık kritik hata | 0 |
| Yeni derleyici uyarısı | 0 |
| İzlenebilir gereksinim | %100 |
| Uyum Ağı ve iş yükü | YZ-2, YZ-6, YZ-10 |

#### 7.2.5. HATA YÖNETİMİ

| Önem | Örnek | Hedef |
|---|---|---|
| Kritik | Çökme, veri kaybı, yanlış engelsiz rota | Hemen |
| Yüksek | Yanlış öneri veya kayıt | Aynı yineleme |
| Orta | Yavaşlık, eksik gerekçe | Teslimden önce |
| Düşük | Görünüm hatası | Süre kalırsa |

Teslimde açık kalan hatalar gizlenmeyecek, raporda listelenecektir.

Bir hatanın düzeltilmiş sayılması için üç koşul aranacaktır: hata eski sürümde yeniden üretilmiş, test yeni sürümde geçmiş ve ilgili diğer testler yeniden çalıştırılmıştır. Yeniden üretilemeyen hata kapatılmayacak, "izleniyor" olarak işaretlenecektir.

