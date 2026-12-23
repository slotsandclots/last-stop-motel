#include "FaceBook.h"
#include <fstream>
#include <iterator>
#include <cstdlib>
// ft wav start seed mood < "side up" per frame at 30 fps  -> weights
int main(int c,char**v){ std::ifstream f(v[1],std::ios::binary); std::vector<char> b((std::istreambuf_iterator<char>(f)),{}); TArray<int16> P; for(size_t i=44;i+1<b.size();i+=2) P.Add(int16(uint8_t(b[i])|uint8_t(b[i+1])<<8));
 auto L=FFaceBook::Mouth(P,24000); float st=atof(v[2]); FFace F(atoi(v[3])); float mood=atof(v[4]); double s,u; int i=0; float quiet=10; for(int k=0;k<90;k++) F.Step(1/30.f,true,0,0,false,mood,{});
 while(std::scanf("%lf %lf",&s,&u)==2){ float t=i/30.f-st; auto M=FFaceBook::MouthAt(L,t); bool T=t>=0&&t*30<L.Num(); F.Step(1/30.f,true,s,u,T,mood,M); quiet=T?0:quiet+1/30.f;
 std::printf("%d %f %f %f %f %f %f %f %f\n",quiet<.35f,FMath::Max(F.Blink,-F.LookUp*.02f),F.Smile,F.BrowUp,F.Mouth.Jaw*.85f,F.Mouth.Wide*.7f,F.Mouth.Round*.8f,F.LookSide,F.LookUp); i++; } }
