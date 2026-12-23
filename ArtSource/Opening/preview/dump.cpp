#include <map>
#include <array>
#include <fstream>
#include <sstream>
#include <cstdlib>
#include <iostream>
#include "MotelSite.h"
#include "OpeningPlan.h"
#include "OpeningSound.h"
struct M{double m[12];};// rows: X axis,Y axis,Z axis,T
static M Local(USceneComponent*c){FVector a,b,d;c->R.Axes(a,b,d);a=a*c->Sc.X;b=b*c->Sc.Y;d=d*c->Sc.Z;return {{a.X,a.Y,a.Z,b.X,b.Y,b.Z,d.X,d.Y,d.Z,c->P.X,c->P.Y,c->P.Z}};}
static M Mul(const M&l,const M&p){M r;for(int i=0;i<4;++i)for(int j=0;j<3;++j){r.m[i*3+j]=l.m[i*3]*p.m[j]+l.m[i*3+1]*p.m[3+j]+l.m[i*3+2]*p.m[6+j]+(i==3?p.m[9+j]:0);}return r;}
static M World(USceneComponent*c){M m=Local(c);for(auto p=c->Parent;p;p=p->Parent)m=Mul(m,Local(p));return m;}
int main(int n,char**v){
 double fps=n>2?atof(v[2]):24;GPlain=n>3;
 AMotelSite*S=new AMotelSite;S->Root->Reg=true;S->OnConstruction(FTransform{});S->BeginPlay();
 std::ofstream o(v[1]);o.precision(6);
 std::map<int,std::string>last;std::vector<char>known;
 int frames=(int)std::ceil(FOpeningPlan::Length*fps);
 double t=0;
 for(int f=0;f<=frames;++f){
  if(f){S->Tick(1/fps);GWorldStub.T+=1/fps;}
  t=f/fps;
  std::ostringstream add,ch;ch.precision(6);bool a1=true,c1=true;
  auto&A=USceneComponent::All;
  for(size_t i=0;i<A.size();++i){auto c=A[i];
   auto me=dynamic_cast<UStaticMeshComponent*>(c);auto te=dynamic_cast<UTextRenderComponent*>(c);auto li=dynamic_cast<ULightComponent*>(c);auto sk=dynamic_cast<USkeletalMeshComponent*>(c);
   if(!me&&!te&&!li&&!sk)continue;if(me&&!me->M)continue;auto stem=[](const FString&p){std::string s=*p;return s.substr(s.rfind('.')+1);};
   if(known.size()<=i)known.resize(A.size());
   if(!known[i]){known[i]=1;add<<(a1?"":",")<<"["<<i;a1=false;
    if(sk)add<<",\"k\",\""<<stem(sk->K->Path)<<"\"";
    else if(me&&!me->Mat)add<<",\"M\",\""<<stem(me->M->Path)<<"\"";
    else if(me){auto mi=(UMaterialInstanceDynamic*)me->Mat;add<<",\"m\",\""<<*me->M->Path<<"\","<<mi->C.R<<","<<mi->C.G<<","<<mi->C.B<<","<<me->Shadow<<","<<(mi->Al>=0);}
    else if(te)add<<",\"t\","<<te->Size<<",\""<<int(te->C.R)<<","<<int(te->C.G)<<","<<int(te->C.B)<<"\"";
    else add<<",\""<<(dynamic_cast<UPointLightComponent*>(c)?"p":dynamic_cast<UDirectionalLightComponent*>(c)?"d":"s")<<"\"";
    add<<"]";}
   std::ostringstream s;s.precision(6);bool vis=c->Reg&&c->Vis&&!c->bHiddenInGame;s<<i<<","<<vis;
   if(vis){M w=World(c);for(double x:w.m)s<<","<<x;
    if(me&&me->Mat){auto mi=(UMaterialInstanceDynamic*)me->Mat;if(mi->Al>=0)s<<","<<mi->Al;}
    if(te){std::string q=*te->T.S,e;for(char k:q){if(k=='"'||k=='\\')e+='\\';e+=k;}s<<",\""<<e<<"\"";}
    if(sk){s<<",\""<<(sk->A?stem(sk->A->Path):"")<<"\","<<sk->At<<",\"";for(auto&g:sk->Gone)s<<g<<" ";s<<"\"";}
    if(li)s<<","<<li->I<<","<<int(li->C.R)<<","<<int(li->C.G)<<","<<int(li->C.B)<<","<<li->Rad;}
   if(last[i]!=s.str()){last[i]=s.str();ch<<(c1?"":",")<<"["<<s.str()<<"]";c1=false;}
  }
  double T=f==frames?FOpeningPlan::Length-1e-6:t;
  FVector HE(-1110,-195,161),HL=HE+FRotator(0,14,0).Vector()*100;
  auto C=FOpeningPlan::Camera(T,HE,HL,90);
  o<<"{\"t\":"<<t<<",\"cam\":["<<C.Eye.X<<","<<C.Eye.Y<<","<<C.Eye.Z<<","<<C.Look.X<<","<<C.Look.Y<<","<<C.Look.Z<<","<<C.Fov<<"],\"hud\":["<<FOpeningPlan::Fade(T)<<","<<FOpeningPlan::Bars(T)<<","<<FOpeningPlan::Title(T)<<",\""<<FOpeningPlan::Caption(T)<<"\"],\"add\":["<<add.str()<<"],\"ch\":["<<ch.str()<<"]}\n";
 }
 fprintf(stderr,"ended=%d comps=%zu tick=%d\n",!S->InOpening(),USceneComponent::All.size(),S->Ticking);
 auto tr=FOpeningSound::Make();std::ofstream w(std::string(v[1])+".pcm",std::ios::binary);w.write((char*)tr.GetData(),tr.Num()*2);
}
void AMotelSite::ScatterScrub(){} void AMotelSite::SkinScenery(){}
//
UStaticMeshComponent* AMotelSite::PlaceArt(const TCHAR*,FVector,int32,FVector,double,UMaterialInterface*){return {};}
UMaterialInterface* AMotelSite::Surface(const TCHAR*,const FString& H){return Color(H);}
