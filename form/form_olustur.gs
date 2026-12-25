// Google Formu kendiliginden olusturur: script.google.com > Yeni proje > bu metni yapistir > Calistir.
function formOlustur() {
  var form = FormApp.create('Kampüste yardım mesajı yaz (2 dakika)');
  form.setDescription(
    'Bir ders projesi için kısa mesajlar topluyoruz. Kampüste yardıma ihtiyacın olduğunu düşün ve öğrenci grubuna ' +
    'nasıl yazacaksan öyle yaz: kısaltma, yazım hatası, küçük harf serbest.\n\n' +
    'Uydurma bir durum yazabilirsin. Ad, telefon, öğrenci numarası ve sağlık bilgisi YAZMA. ' +
    'E-posta toplanmaz. Mesajlar yalnızca projedeki programı sınamak için kullanılır. Katılım isteğe bağlıdır.');
  form.setCollectEmail(false);
  var ne = ['Ders kitabı', 'Laboratuvar malzemesi', 'Ders notu, özet veya çıkmış soru', 'Birinin konu anlatması',
            'Askıda yemek veya kırtasiye', 'Engelsiz refakat (yanımda birinin yürümesi)', 'Yardım istemiyorum (satış, duyuru, şikâyet...)'];
  var acil = ['Acelesi yok', 'Belirtmedim / normal', 'Acil (bugün, yarın)', 'Çok acil (hemen, bir saat içinde)'];
  var yer = ['Mühendislik', 'Kütüphane', 'Fen-Edebiyat', 'Lab Merkezi', 'Yemekhane', 'Sağlık Bilimleri', 'Öğrenci İşleri',
             'Yurtlar', 'Spor / Kültür Merkezi', 'Mesajda yer yazmadım'];
  for (var i = 1; i <= 3; i++) {
    var zorunlu = i === 1;
    if (i > 1) form.addPageBreakItem().setTitle('Mesaj ' + i + ' (isteğe bağlı, farklı bir konu seç)');
    form.addParagraphTextItem().setTitle('Mesaj ' + i + ': Gruba ne yazardın?').setRequired(zorunlu);
    form.addMultipleChoiceItem().setTitle('Mesaj ' + i + ': Ne istedin?').setChoiceValues(ne).setRequired(zorunlu);
    form.addMultipleChoiceItem().setTitle('Mesaj ' + i + ': Mesajda ne kadar acil olduğunu yazdın?').setChoiceValues(acil).setRequired(zorunlu);
    form.addMultipleChoiceItem().setTitle('Mesaj ' + i + ': Mesajda hangi yeri yazdın?').setChoiceValues(yer).setRequired(zorunlu);
  }
  Logger.log('Arkadaşlarına gönder: ' + form.getPublishedUrl());
  Logger.log('Düzenleme adresi: ' + form.getEditUrl());
}
