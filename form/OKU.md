# Arkadaşlarından gerçek mesaj toplama

> 26 Aralık 2026: Katılan olmadığı için form kullanılmadı; cümleler yapay zeka modellerine yazdırıldı. İleride gerçek mesaj toplanırsa aşağıdaki adımlar geçerlidir.

**1. Formu oluştur (bir kez).** [script.google.com](https://script.google.com) adresinde "Yeni proje" aç, `form_olustur.gs` dosyasının içeriğini yapıştır, **Çalıştır**'a bas ve Google'ın istediği izni kendin ver. "Yürütme günlüğü"nde arkadaşlarına göndereceğin bağlantı çıkar.

**2. Şu mesajla gönder:**

> Selam! Ders projemiz öğrencilerin yardım mesajlarını anlamaya çalışıyor. 2 dakikanı ayırıp gruba yazar gibi 1-3 mesaj yazar mısın? Uydurma olabilir. İsim, numara ya da sağlık bilgisi yazma. Teşekkürler!
> (bağlantı)

En az 30 kişi veya yaklaşık 100 mesaj hedefle. 100 mesajda sonucun hata payı yaklaşık ±8 puandır; 30 mesajda ±16 puana çıkar.

**3. Yapma:** Arkadaşlarına örnek cümle verme, programı önceden gösterme. Yoksa programın bildiği gibi yazarlar.

**4. Ölç.** Formun "Yanıtlar" bölümünden **.csv** indir ve proje klasöründe çalıştır:

```powershell
python -X utf8 form/cevaplari_olc.py yanitlar.csv
```

Betik zaman damgasını almaz, telefon, e-posta veya uzun numara içeren mesajı atar, kalanları `test/veri/gercek_cumleler.tsv` dosyasına yazar ve sonucu gösterir. İsimleri kendisi tanıyamaz; dosyaya göz atıp varsa sil. Yanlış işaretlenmiş seçim görürsen sonucu görmeden önce karar ver, sonra değiştirme.
