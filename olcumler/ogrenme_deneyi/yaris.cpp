#include <atomic>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <functional>
#include <memory>
#include <thread>
#include "ag.h"
static int IS=1;
static void Par(int n,const std::function<void(int)>& f){std::atomic<int> s{0};std::vector<std::thread> t;for(int k=0;k<IS;++k)t.emplace_back([&]{for(int i;(i=s++)<n;)f(i);});for(auto&x:t)x.join();}
static Varsayim RasV(unsigned t){yz::Rng r(t,8);Varsayim v;v.tolerans=std::exp(std::log(.4)+r.birim()*std::log(1.5/.4));v.kisilik=.5+1.7*r.birim();v.gorevEki=.3*r.birim();v.belirginlik=.7+.7*r.birim();v.saatUst=.15+.45*r.birim();return v;}
// tur 1 rastgele secimle, tur 2 agin kendi secimleriyle toplanan veri
static Mlp Egit(Ayar a,bool cesit,int H,unsigned t){a.kampus=a.kisi=0;Mlp m;m.bas(AgPol::G,H,t);std::vector<Ver> e,d;for(int tur=0;tur<2;++tur){const int N=240;std::vector<std::vector<Ver>> p(N);Mlp o=m;Par(N,[&](int i){SimAyar s;s.tohum=200000u+t*1000u+(unsigned)(tur*N+i);s.gun=i%4==0?240:120;s.secim=Secim::UYUM_KAYAN;s.haftalikSinir=2;s.varsayim=cesit?RasV(s.tohum):Varsayim{};AgPol q(tur?&o:nullptr,a,s.tohum);q.eps=tur?.25:0;q.kay=&p[(size_t)i];s.pol=&q;Calistir(s);});for(int i=0;i<N;++i){auto&h=i%10==9?d:e;h.insert(h.end(),p[(size_t)i].begin(),p[(size_t)i].end());}m.egit(e,d,tur?14:8,.004f,t+(unsigned)tur);}std::printf("  ag H=%d cesit=%d gecmis=%d beyan=%d: %zu ornek, dogrulama %.4f\n",H,cesit,a.gecmis,a.beyan,e.size(),m.kayip(d));Mlp q=m.int8(d);char ad[64];for(int k=0;k<2;++k){std::snprintf(ad,64,"m%u_%d.bin",t,k);FILE*f=std::fopen(ad,"wb");const Mlp&w=k?q:m;std::fwrite(&w.G,4,1,f);std::fwrite(&w.H,4,1,f);std::fwrite(&w.qh,4,1,f);std::fwrite(w.p.data(),4,w.p.size(),f);std::fclose(f);}return m;}
static Mlp Oku(int t,int k){char ad[64];std::snprintf(ad,64,"m%d_%d.bin",t,k);Mlp m;FILE*f=std::fopen(ad,"rb");int G,H;float q;std::fread(&G,4,1,f);std::fread(&H,4,1,f);std::fread(&q,4,1,f);m.bas(G,H,1);m.qh=q;std::fread(m.p.data(),4,m.p.size(),f);std::fclose(f);return m;}
int main(int c,char**v){(void)c;
 //         dar kampus kisi beyan gecmis
 const Ayar AA[6]={{1,0,0,false,false},{2,0,0,false,false},{0,0,0,false,false},{0,0,0,false,true},{0,0,0,false,true},{0,0,0,true,true}};const bool C[6]={false,false,false,true,true,true};const int H[6]={8,8,16,16,32,32};
 if(v[1][0]=='e'){std::vector<std::thread> th;for(int i=0;i<6;++i)if(v[1][1]-'0'==i)Egit(AA[i],C[i],H[i],11u+(unsigned)i);return 0;}
 IS=atoi(v[4]);const unsigned T=(unsigned)atoi(v[1]);const int K=atoi(v[2]),GUN=atoi(v[3]);
 std::vector<Mlp> M,Q;for(int i=0;i<6;++i){M.push_back(Oku(11+i,0));Q.push_back(Oku(11+i,1));}
 const std::pair<const char*,Varsayim> V[]={{"temel",{}},{"tolerans yari",{.5,1,0,1}},{"kisilik 2 kat",{1,2,0,1}},{"bos saat az",{1,1,0,1,.05,.20}},{"egitimde olmayan",{.35,1,.5,.6}}};
 struct Y{const char*ad;int tur,m;Ayar a;};const Y y[]={{"su anki ag",0,0,{}},{"1 ayni ag, iyi egitim",1,0,AA[0]},{"2 +iki cikis",1,1,AA[1]},{"3 +ek girdi, 16 noron",1,2,AA[2]},{"4 +gecmis+cesitli kampus",1,3,AA[3]},{"5 +32 noron",1,4,AA[4]},{"5 int8",4,4,AA[4]},{"6 +mesafe sorusu",1,5,AA[5]},{"6 int8",4,5,AA[5]},{"SINIR gecmis",2,1,{}},{"SINIR gecmis+soru",2,2,{}},{"kusursuz bilgi",3,0,{}}};const int N=sizeof y/sizeof*y;
 std::vector<double> gen((size_t)N),genK((size_t)N);
 for(auto&w:V){std::vector<double> A((size_t)(N*K)),B(A);Par(N*K,[&](int i){const Y&q=y[i/K];SimAyar s;s.tohum=T+(unsigned)(i%K);s.gun=GUN;s.haftalikSinir=2;s.varsayim=w.second;s.model=&yz::BaslangicModeli();s.secim=q.tur==3?Secim::UST_SINIR:Secim::UYUM_KAYAN;std::unique_ptr<Politika> p;if(q.tur==1||q.tur==4)p=std::make_unique<AgPol>(q.tur==4?&Q[(size_t)q.m]:&M[(size_t)q.m],q.a,s.tohum);if(q.tur==2)p=std::make_unique<Sinir>(w.second,q.m>0,q.m>1,s.tohum+7777u);s.pol=p.get();auto r=Calistir(s);A[(size_t)i]=100*r.ilkTop/r.ilkN;B[(size_t)i]=100.0*r.karsilanan/r.talep;});
  std::printf("== %s\n",w.first);for(int m=0;m<N;++m){double o=0,o2=0,h=0;for(int k=0;k<K;++k){o+=A[(size_t)(m*K+k)]/K;o2+=B[(size_t)(m*K+k)]/K;}double d=0;for(int k=0;k<K;++k)d+=(A[(size_t)(m*K+k)]-A[(size_t)k])/K;for(int k=0;k<K;++k){double e=A[(size_t)(m*K+k)]-A[(size_t)k]-d;h+=e*e;}std::printf("  %-28s ilk %5.1f (%+5.1f +-%.1f)  karsilanan %5.1f\n",y[m].ad,o,d,1.96*std::sqrt(h/(K-1)/K),o2);gen[(size_t)m]+=o/5;genK[(size_t)m]+=o2/5;}std::fflush(stdout);}
 std::printf("== ORTALAMA\n");for(int m=0;m<N;++m)std::printf("  %-28s ilk %5.1f  karsilanan %5.1f\n",y[m].ad,gen[(size_t)m],genK[(size_t)m]);
}
