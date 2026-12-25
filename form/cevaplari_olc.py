"""Form yanitlarini (Google Formlar > Yanitlar > .csv) sinav dosyasina cevirir ve Anlam Agi'ni olcer.
Kullanim: python form/cevaplari_olc.py yanitlar.csv
Zaman damgasi gibi diger sutunlar okunmaz ve yazilmaz; programa yalnizca mesaj ile uc secim girer."""
import csv, pathlib, re, subprocess, sys

KOK = pathlib.Path(__file__).resolve().parent.parent
NE = ["ders kitab", "laboratuvar", "ders notu", "birinin konu", "ask\u0131da", "engelsiz", "yard\u0131m istemiyorum"]
ACIL = ["acelesi yok", "belirtmedim", "acil (", "\u00e7ok acil"]
YER = ["m\u00fchendislik", "k\u00fct\u00fcphane", "fen-edebiyat", "lab merkezi", "yemekhane", "sa\u011fl\u0131k", "\u00f6\u011frenci i\u015fleri", "yurtlar", "spor", "mesajda yer"]
KISISEL = re.compile(r"\b0?5\d{2}[ -]?\d{3}[ -]?\d{2}[ -]?\d{2}\b|\S+@\S+\.\S+|\b\d{8,}\b")

def kod(deger, liste):
    d = deger.replace("\u0130", "i").replace("I", "\u0131").lower().strip()
    return next((i for i, x in enumerate(liste) if d.startswith(x)), None)

def main():
    if len(sys.argv) != 2: sys.exit(__doc__)
    satirlar = list(csv.reader(open(sys.argv[1], encoding="utf-8-sig", newline="")))
    if len(satirlar) < 2: sys.exit("Dosyada yan\u0131t yok.")
    sutun = [[i for i, b in enumerate(satirlar[0]) if b.strip().startswith(f"Mesaj {n}:")] for n in (1, 2, 3)]
    if any(len(s) != 4 for s in sutun): sys.exit("S\u00fctun ba\u015fl\u0131klar\u0131 formdakiyle ayn\u0131 de\u011fil.")
    cikti, gorulen, eksik, kisisel = [], set(), 0, 0
    for r in satirlar[1:]:
        for s in sutun:
            m, a, b, c = (r[i] if i < len(r) else "" for i in s)
            m = " ".join(m.split())
            if not m: continue
            if KISISEL.search(m): kisisel += 1; continue
            k = (kod(a, NE), kod(b, ACIL), kod(c, YER))
            if None in k: eksik += 1; continue
            if m.lower() in gorulen: continue
            gorulen.add(m.lower())
            if k[0] == 6: k = (6, 1, 9)                     # yardim istegi degilse digerleri anlamsiz
            cikti.append("%d\t%d\t%d\t%s" % (*k, m))
    if not cikti: sys.exit("Kullan\u0131labilir mesaj yok.")
    hedef = KOK / "test" / "veri" / "gercek_cumleler.tsv"
    if hedef.exists(): sys.exit(f"{hedef} zaten var. \u00d6nce onu ba\u015fka ada ta\u015f\u0131.")
    hedef.write_text("\n".join(cikti) + "\n", encoding="utf-8", newline="\n")
    print(f"{len(cikti)} mesaj yaz\u0131ld\u0131; {eksik} eksik cevapl\u0131, {kisisel} ki\u015fisel bilgi i\u00e7erebilecek mesaj at\u0131ld\u0131.", flush=True)
    exe = KOK / "build" / "release" / "olcum_anlam.exe"
    if not exe.exists(): sys.exit("\u00d6nce derle: python -X utf8 derle.py release olcum_anlam")
    sys.exit(subprocess.run([str(exe), str(hedef.relative_to(KOK)), "ayrinti"], cwd=KOK).returncode)

main()
