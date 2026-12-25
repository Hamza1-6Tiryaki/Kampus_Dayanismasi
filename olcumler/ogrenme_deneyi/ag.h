#pragma once
#include <algorithm>
#include <cmath>
#include <vector>
#include "src/simulator/davranis.h"
using namespace kampus; using namespace simulator;
inline double Sg(double z){return 1/(1+std::exp(-z));}
struct Ver{float x[40];int y,m;};           // y: kabul, m: -1 bilinmiyor / tamam 0-1
struct Mlp{float qh=0;int G=0,H=0;std::vector<float> p;   // cikis: kabul z, tamam z
 void bas(int g,int h,unsigned t){G=g;H=h;p.assign((size_t)(g*h+h+2*h+2),0);yz::Rng r(t);for(int i=0;i<g*h;++i)p[(size_t)i]=(float)(r.normal()*std::sqrt(2.0/g));for(int i=0;i<2*h;++i)p[(size_t)(g*h+h+i)]=(float)(r.normal()*std::sqrt(1.0/h));}
 void ileri(const float*x,float*h,float*z)const{const float*w=p.data(),*b=w+G*H,*v=b+H,*c=v+2*H;for(int j=0;j<H;++j)h[j]=b[j];for(int i=0;i<G;++i){const float xi=x[i];if(xi!=0)for(int j=0;j<H;++j)h[j]+=xi*w[i*H+j];}z[0]=c[0];z[1]=c[1];for(int j=0;j<H;++j){h[j]=h[j]>0?h[j]:0;if(qh>0)h[j]=(std::min)(127.f,std::floor(h[j]/qh+.5f))*qh;z[0]+=h[j]*v[j];z[1]+=h[j]*v[H+j];}}
 // agirlik ve gizli katman 8 bit; KDA-S'deki tam sayi cikarimin benzetimi
 Mlp int8(const std::vector<Ver>&d)const{Mlp q=*this;float e1=0,e2=0,eh=0,h[64],z[2];for(int i=0;i<G*H;++i)e1=(std::max)(e1,std::fabs(p[(size_t)i]));for(int i=0;i<2*H;++i)e2=(std::max)(e2,std::fabs(p[(size_t)(G*H+H+i)]));for(size_t i=0;i<d.size()&&i<20000;++i){ileri(d[i].x,h,z);for(int j=0;j<H;++j)eh=(std::max)(eh,h[j]);}for(int i=0;i<G*H;++i){float&w=q.p[(size_t)i];w=std::round(w/e1*127)*e1/127;}for(int i=0;i<2*H;++i){float&w=q.p[(size_t)(G*H+H+i)];w=std::round(w/e2*127)*e2/127;}q.qh=eh/127;return q;}
 double kayip(const std::vector<Ver>&d)const{double t=0;float h[64],z[2];auto k=[](double a,int y){return (a>0?a:0)-a*y+std::log1p(std::exp(-std::fabs(a)));};for(auto&o:d){ileri(o.x,h,z);t+=k(z[0],o.y);if(o.m>=0)t+=k(z[1],o.m);}return t/(double)d.size();}
 void egit(const std::vector<Ver>&e,const std::vector<Ver>&d,int gecis,float lr0,unsigned t){std::vector<float> m(p.size()),s(p.size()),g(p.size()),en=p;double eh=kayip(d);std::vector<int> o(e.size());for(size_t i=0;i<o.size();++i)o[i]=(int)i;yz::Rng r(t,9);long n=0;
  for(int ep=0;ep<gecis;++ep){for(size_t i=o.size()-1;i>0;--i)std::swap(o[i],o[(size_t)r.tam((int)i+1)]);float lr=lr0*(0.5f+0.5f*std::cos(3.14159f*(float)ep/(float)gecis));
   for(size_t b=0;b+128<=o.size();b+=128){std::fill(g.begin(),g.end(),0.f);float h[64],z[2];for(size_t q=b;q<b+128;++q){const Ver&a=e[(size_t)o[q]];ileri(a.x,h,z);float d0=(float)Sg(z[0])-(float)a.y,d1=a.m>=0?(float)Sg(z[1])-(float)a.m:0.f;float*gw=g.data(),*gb=gw+G*H,*gv=gb+H,*gc=gv+2*H;const float*v=p.data()+G*H+H;gc[0]+=d0;gc[1]+=d1;float dh[64];for(int j=0;j<H;++j){gv[j]+=h[j]*d0;gv[H+j]+=h[j]*d1;dh[j]=h[j]>0?d0*v[j]+d1*v[H+j]:0;gb[j]+=dh[j];}for(int i=0;i<G;++i){const float xi=a.x[i];if(xi!=0)for(int j=0;j<H;++j)gw[i*H+j]+=xi*dh[j];}}
    ++n;float c1=1-std::pow(.9f,(float)n),c2=1-std::pow(.999f,(float)n);for(size_t i=0;i<p.size();++i){float q=g[i]/128;m[i]=.9f*m[i]+.1f*q;s[i]=.999f*s[i]+.001f*q*q;p[i]-=lr*(m[i]/c1)/(std::sqrt(s[i]/c2)+1e-8f);}}
   double k=kayip(d);if(k<eh){eh=k;en=p;}}p=en;}
};
template<int N> struct Bayes{double w[N]={},C[N][N]={};double z(const double*f)const{double t=0;for(int i=0;i<N;++i)t+=w[i]*f[i];return t;}
 void gunc(const double*f,double p,int y){double c[N],v=0,s=p*(1-p);for(int i=0;i<N;++i){c[i]=0;for(int j=0;j<N;++j)c[i]+=C[i][j]*f[j];}for(int i=0;i<N;++i)v+=f[i]*c[i];for(int i=0;i<N;++i)for(int j=0;j<N;++j)C[i][j]-=s*c[i]*c[j]/(1+s*v);for(int i=0;i<N;++i)w[i]+=c[i]/(1+s*v)*(y-p);}};
// --- sinir olcen politikalar: simulatorun kurallarini bilir
struct Parca{double i,g,t;};
inline double pK(const Gorunum&v,const Parca&q,const Varsayim&V){double z=.4+q.i;z-=1.5*(std::min)(2.0,(std::max)(0.0,(v.a.mesafe-q.t)/q.t));if(v.a.D)z-=v.aciliyet>=12?.48:1.6;z-=(.5+V.gorevEki)*v.a.aktifGorev;z+=.8*(std::min)(v.a.ortakSaat,6)/6.0;if(v.kat==5)z+=.5;if(v.deneyim>=3)z+=.6;return Sg(z*V.belirginlik);}
inline double pT(const Gorunum&v,const Parca&q,const Varsayim&V){double z=1.2+q.g-.6*(std::max)(0,v.a.aktifGorev-2);if(v.a.ortakSaat<2)z-=1;if(v.kat==3&&v.ust)z+=.4;if(v.kat==1&&!v.lab)z-=.8;return Sg(z*V.belirginlik);}
struct Sinir:Politika{enum{N=400};Varsayim V;bool ogren,beyan;std::vector<Parca> q;std::vector<double> w;std::vector<char> b;
 Sinir(Varsayim v,bool o,bool by,unsigned t):V(v),ogren(o),beyan(by),q(200*N),w(200*N,1.0),b(200,0){yz::Rng r(t,123);for(auto&p:q)p={.6*r.normal()*v.kisilik,.6*r.normal()*v.kisilik,500*std::exp(.4*r.normal())*v.tolerans};}
 void hazir(const Gorunum&v){if(!beyan||b[(size_t)v.kisi])return;b[(size_t)v.kisi]=1;for(int k=0;k<N;++k){size_t j=(size_t)(v.kisi*N+k);double d=std::log(v.beyan/q[j].t)/.3;w[j]*=std::exp(-.5*d*d)+1e-12;}}
 double skor(const Gorunum&v)override{hazir(v);double t=0,s=0;for(int k=0;k<N;++k){size_t j=(size_t)(v.kisi*N+k);t+=w[j]*pK(v,q[j],V)*pT(v,q[j],V);s+=w[j];}return t/s;}
 void guncel(const Gorunum&v,bool y,bool kab){if(!ogren)return;double s=0;for(int k=0;k<N;++k){size_t j=(size_t)(v.kisi*N+k);double p=kab?pK(v,q[j],V):pT(v,q[j],V);w[j]*=y?p:1-p;s+=w[j];}for(int k=0;k<N;++k)w[(size_t)(v.kisi*N+k)]/=s;}
 void kabulSonuc(const Gorunum&v,bool y)override{guncel(v,y,true);} void tamamSonuc(const Gorunum&v,bool y)override{guncel(v,y,false);}};
// --- gecmisi okuyan ag + istege bagli anlik duzeltme
struct Ayar{int dar=0;double kampus=0,kisi=0;bool beyan=false,gecmis=true;};
struct AgPol:Politika{enum{G=36};const Mlp*m;Ayar A;std::vector<Ver>*kay=nullptr;double eps=0;yz::Rng r;struct H{float k[3]={},n[3]={},tk=0,tn=0,uk=0,un=0;};std::vector<H> h{200};H top;Bayes<17> K[2];std::vector<Bayes<2>> B[2];
 AgPol(const Mlp*q,Ayar a,unsigned t):m(q),A(a),r(t,55){for(int c=0;c<2;++c){for(int i=0;i<17;++i)K[c].C[i][i]=a.kampus;B[c].resize(200);for(auto&b:B[c])b.C[0][0]=b.C[1][1]=a.kisi;}}
 static int bol(int d){return d<350?0:d<750?1:2;}
 void oz(const Gorunum&v,float*x)const{for(int i=0;i<16;++i)x[i]=v.a.oz[i]/127.f;if(A.dar)return;x[16]=(std::min)(v.a.ortakSaat,6)/6.f;x[17]=(std::min)(v.deneyim,3)/3.f;x[18]=(float)(v.kat==1);x[19]=(float)(v.kat==3);x[20]=(std::min)(v.a.mesafe,1000)/1000.f;
  if(A.gecmis){const H&q=h[(size_t)v.kisi];for(int i=0;i<3;++i){const float ort=(top.k[i]+1)/(top.n[i]+2);x[21+i]=(q.k[i]-ort*q.n[i])/(q.n[i]+3);x[24+i]=q.n[i]/(q.n[i]+3);x[27+i]=ort*(std::min)(1.f,top.n[i]/50);}const float o=(top.tk+3)/(top.tn+4);x[30]=(q.tk-o*q.tn)/(q.tn+3);x[31]=q.tn/(q.tn+3);x[32]=o;}
  if(A.beyan){x[33]=(float)(std::min)(v.beyan/1000,2.0);x[34]=(float)(std::min)(2.0,(std::max)(0.0,v.a.mesafe/v.beyan-1));x[35]=(float)(std::min)(1.0,v.a.mesafe/v.beyan);}}
 void zz(const Gorunum&v,const float*x,double*z)const{float hh[64],q[2]={0,0};if(m)m->ileri(x,hh,q);double f[17],k[2]={1,(v.a.oz[4]/127.0-.25)*4};for(int i=0;i<16;++i)f[i]=v.a.oz[i]/127.0;f[16]=1;for(int c=0;c<2;++c)z[c]=q[c]+(A.kampus>0?K[c].z(f):0)+(A.kisi>0?B[c][(size_t)v.kisi].z(k):0);}
 double skor(const Gorunum&v)override{if(!m||(eps>0&&rast))return r.birim();float x[40]={};oz(v,x);double z[2];zz(v,x,z);return A.dar==1?z[0]:Sg(z[0])*Sg(z[1]);}
 bool rast=false;
 void secildi(Gorunum&v)override{oz(v,v.x);if(eps>0)rast=r.birim()<eps;}
 void ogren(const Gorunum&v,int c,int y){double z[2],f[17],k[2]={1,(v.a.oz[4]/127.0-.25)*4};for(int i=0;i<16;++i)f[i]=v.a.oz[i]/127.0;f[16]=1;if(A.kampus>0){zz(v,v.x,z);K[c].gunc(f,Sg(z[c]),y);}if(A.kisi>0){zz(v,v.x,z);B[c][(size_t)v.kisi].gunc(k,Sg(z[c]),y);}}
 void kabulSonuc(const Gorunum&v,bool y)override{ogren(v,0,y);for(H*q:{&h[(size_t)v.kisi],&top}){q->n[bol(v.a.mesafe)]+=1;q->k[bol(v.a.mesafe)]+=y;}if(kay&&!y&&v.gun>=5){Ver o;std::copy(v.x,v.x+40,o.x);o.y=0;o.m=-1;kay->push_back(o);}}
 void tamamSonuc(const Gorunum&v,bool y)override{ogren(v,1,y);for(H*q:{&h[(size_t)v.kisi],&top}){q->tn+=1;q->tk+=y;}if(kay&&v.gun>=5){Ver o;std::copy(v.x,v.x+40,o.x);if(A.dar==1){o.y=y;o.m=-1;}else{o.y=1;o.m=y;}kay->push_back(o);}}
};
