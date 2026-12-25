"""Hizli derleme: her .cpp bir kez derlenir, hedefler ayni nesnelerden baglanir.
Kullanim: python derle.py [release] [hedef ...]   (hedef yoksa hepsi) | python derle.py test : derle ve testleri paralel calistir"""
import os,shutil,subprocess,sys,pathlib,time
from concurrent.futures import ThreadPoolExecutor
K=pathlib.Path(__file__).resolve().parent; os.chdir(K)
VC=r"C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvars32.bat"
GUI="d2d1.lib dwrite.lib dwmapi.lib windowscodecs.lib ole32.lib user32.lib gdi32.lib".split()
def ortam():
    c=subprocess.run(f'"{VC}" >nul && set',shell=True,capture_output=True,text=True,errors="replace").stdout
    return dict(l.split("=",1) for l in c.splitlines() if "=" in l)
def main():
    a=sys.argv[1:]; rel="release" in a; kos="test" in a; sec=[x for x in a if x not in("release","test")]
    env=ortam(); A=lambda x:shutil.which(x,path=env.get("Path") or env.get("PATH")); d=K/"build"/("release" if rel else ""); o=d/"obj"; o.mkdir(parents=True,exist_ok=True)
    src=[p for p in (K/"src").rglob("*.cpp")]; tst=list((K/"test").glob("*.cpp")); hep=src+tst
    bas=max((p.stat().st_mtime for q in("src","test") for p in (K/q).rglob("*.h")),default=0)
    eski=[p for p in hep if not (n:=o/(p.stem+".obj")).exists() or n.stat().st_mtime<max(p.stat().st_mtime,bas)]
    fl="/nologo /c /utf-8 /std:c++17 /W4 /EHsc /Isrc /MP4".split()+(["/O2","/MT","/GS","/DNDEBUG"] if rel else ["/O1","/Z7","/MTd","/D_DEBUG"])
    if eski:
        r=subprocess.run([A("cl.exe"),*fl,f"/Fo{o}\\",*map(str,eski)],env=env,capture_output=True,text=True,errors="replace")
        u=[l for l in r.stdout.splitlines() if "warning" in l or "error" in l]; print("\n".join(dict.fromkeys(u)))
        if r.returncode: print("DERLEME HATASI"); return 1
        print(f"{len(eski)} dosya derlendi, {sum('warning' in x for x in set(u))} uyari")
    N=lambda ps:[str(o/(p.stem+".obj")) for p in ps]; gui=[p for p in src if p.parent.name=="gui"]; cek=[p for p in src if p not in gui and p.name!="main.cpp"]
    lib=d/"cekirdek.lib"; subprocess.run([A("lib.exe"),"/nologo",f"/OUT:{lib}",*N(cek)],env=env,check=True,capture_output=True)
    H={"KampusDayanisma":N([K/"src/main.cpp"]),"KampusDayanismaGUI":N(gui)+GUI+["/SUBSYSTEM:WINDOWS"],**{p.stem:N([p])+(N([q for q in gui if q.name!="main_gui.cpp"])+GUI if p.stem=="test_gui" else []) for p in tst}}
    def bag(h):
        r=subprocess.run([A("link.exe"),"/nologo",*([] if rel else ["/DEBUG"]),f"/OUT:{d/h}.exe",*H[h],str(lib)],env=env,capture_output=True,text=True,errors="replace"); return h,r.returncode,r.stdout
    iste=[h for h in H if not sec or h in sec]
    with ThreadPoolExecutor(4) as ex: L=list(ex.map(bag,iste))
    for h,c,m in L:
        if c: print("BAGLAMA HATASI",h,m)
    if any(c for _,c,_ in L): return 1
    if not kos: print("tamam:",", ".join(iste)); return 0
    def test(h):
        w=d/"calisma"/h; (w/"build").mkdir(parents=True,exist_ok=True); (w/"veri").mkdir(exist_ok=True); t=time.time()
        try: r=subprocess.run([str(d/h)+".exe"],cwd=w,capture_output=True,text=True,encoding="utf-8",errors="replace",timeout=180,stdin=subprocess.DEVNULL)
        except subprocess.TimeoutExpired: return h,-1,"ZAMAN ASIMI",180
        return h,r.returncode,r.stdout+r.stderr,time.time()-t
    with ThreadPoolExecutor(4) as ex: S=list(ex.map(test,[h for h in iste if h.startswith("test_")]))
    for h,c,m,s in S:
        print(f"{'GECTI' if c==0 else 'KALDI'} {h} ({s:.1f} s) "+(m.strip().splitlines() or [""])[-1])
        if c: print("\n".join(l for l in m.splitlines() if any(k in l for k in("FAIL","KALDI","HATA","basarisiz")))[:3000])
    return int(any(c for _,c,_,_ in S))
if __name__=="__main__": sys.exit(main())
