#pragma once
#include <cstdint>
#include <string>
#include <vector>
#include <set>
#include <algorithm>
#include <cmath>
#include <cwchar>
#include <cwctype>
#include <cstdarg>
#include <initializer_list>
typedef int32_t int32; typedef uint8_t uint8; typedef int64_t int64; typedef uint16_t uint16; typedef uint32_t uint32; typedef wchar_t TCHAR;
#define TEXT(x) L##x
#define INDEX_NONE (-1)
#define UE_ARRAY_COUNT(Array) (sizeof(Array) / sizeof((Array)[0]))
struct FString {
  std::wstring S; FString(){} FString(const TCHAR* c):S(c?c:L""){} FString(std::wstring s):S(s){}
  const TCHAR* operator*() const { return S.c_str(); }
  TCHAR operator[](int32 i) const { return S[i]; } void AppendChar(TCHAR c){ S+=c; }
  int32 Len() const { return (int32)S.size(); } bool IsEmpty() const { return S.empty(); } void Empty(){S.clear();}
  bool StartsWith(const FString& o) const { return S.rfind(o.S,0)==0; } bool Contains(const FString& o) const { return S.find(o.S)!=std::wstring::npos; }
  FString ToLower() const { std::wstring t=S; for(auto&c:t) c=towlower(c); return t; }
  FString ToUpper() const { std::wstring t=S; for(auto&c:t) c=towupper(c); return t; }
  FString& operator+=(const FString& o){S+=o.S;return *this;} FString operator+(const FString& o) const {return S+o.S;}
  bool operator==(const FString& o) const {return S==o.S;}
  static FString Printf(const TCHAR* f,...){ TCHAR b[2048]; va_list a; va_start(a,f); std::wstring ff=f; for(size_t i=0;(i=ff.find(L"%s",i))!=std::wstring::npos;i+=3) ff.replace(i,2,L"%ls"); vswprintf(b,2048,ff.c_str(),a); va_end(a); return FString(b);} 
  static FString FromInt(int32 i){ return std::to_wstring(i);} 
};
template<class T> struct TArray { std::vector<T> V; void Add(const T& t){V.push_back(t);} int32 Num() const {return (int32)V.size();} bool IsEmpty() const {return V.empty();}
  T& operator[](int32 i){return V[i];} const T& operator[](int32 i) const {return V[i];} T& Last(){return V.back();} const T& Last() const {return V.back();}
  void RemoveAt(int32 i){V.erase(V.begin()+i);} void Insert(const T& x,int32 i){V.insert(V.begin()+i,x);} void Reset(){V.clear();} void Empty(){V.clear();} auto begin(){return V.begin();} auto end(){return V.end();} auto begin() const {return V.begin();} auto end() const {return V.end();} };
template<class T> struct TSet { std::set<T> V; void Add(const T&t){V.insert(t);} bool Contains(const T&t) const {return V.count(t);} int32 Num() const {return (int32)V.size();} };
struct FMath { template<class T> static T Max(T a,T b){return a>b?a:b;} template<class T> static T Min(T a,T b){return a<b?a:b;}
  template<class T> static T Max3(T a,T b,T c){return Max(Max(a,b),c);} template<class T> static T Min3(T a,T b,T c){return Min(Min(a,b),c);}
  template<class T> static T Abs(T a){return a<0?-a:a;} template<class T> static T Clamp(T a,T l,T h){return a<l?l:a>h?h:a;}
  static bool IsNearlyEqual(double a,double b,double e=1e-4){return std::fabs(a-b)<e;} static int32 FloorToInt(float a){return (int32)std::floor(a);} static int64_t FloorToInt(double a){return (int64_t)std::floor(a);} static int32 CeilToInt(float a){return (int32)std::ceil(a);} static int64_t CeilToInt(double a){return (int64_t)std::ceil(a);} static int32 RoundToInt(float a){return (int32)std::lround(a);} static int64_t RoundToInt(double a){return (int64_t)std::llround(a);} };
struct FVector2D { double X=0,Y=0; FVector2D(){} FVector2D(double x,double y):X(x),Y(y){} };
struct FVector { double X=0,Y=0,Z=0; FVector(){} FVector(double x,double y,double z):X(x),Y(y),Z(z){} static const FVector ZeroVector; };
inline const FVector FVector::ZeroVector{};
