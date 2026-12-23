// Stand-in for Unreal's CoreMinimal.h, used only by the cloud logic checks in Tests/LogicChecks.
// It covers just the engine types that the game's engine-free headers use (whole numbers, text,
// arrays, sets, vectors, rotators and a few math helpers), so those headers compile with a plain
// C++ compiler. The game itself never sees this file: Unreal builds only what is under Source/.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <initializer_list>
#include <set>
#include <string>
#include <vector>
#include <cstring>
#include <type_traits>

using int8 = int8_t;
using int16 = int16_t;
using int32 = int32_t;
using int64 = int64_t;
using uint8 = uint8_t;
using uint16 = uint16_t;
using uint32 = uint32_t;
using uint64 = uint64_t;
using TCHAR = char;
#define TEXT(x) x
#define UE_ARRAY_COUNT(Array) (sizeof(Array) / sizeof((Array)[0]))
#ifndef INDEX_NONE
#define INDEX_NONE (-1)
#endif

template <typename T>
class TArray
{
public:
    TArray() = default;
    TArray(std::initializer_list<T> Items) : Data(Items) {}
    int32 Add(const T& Item) { Data.push_back(Item); return int32(Data.size()) - 1; }
    int32 Num() const { return int32(Data.size()); }
    bool IsEmpty() const { return Data.empty(); }
    bool IsValidIndex(int32 I) const { return I >= 0 && I < Num(); }
    void Empty() { Data.clear(); }
    void Reset() { Data.clear(); }
    void RemoveAt(int32 I) { Data.erase(Data.begin() + I); }
    void Reserve(int32 n){Data.reserve(n);} void SetNumUninitialized(int32 n){Data.resize(n);} void SetNumZeroed(int32 n){Data.resize(n);} T* GetData(){return Data.data();} const T* GetData() const{return Data.data();} void Append(const TArray&o){Data.insert(Data.end(),o.Data.begin(),o.Data.end());}
    int32 Find(const T&i) const{for(int32 k=0;k<Num();++k)if(Data[k]==i)return k;return -1;}
    void Insert(const T& Item, int32 I) { Data.insert(Data.begin() + I, Item); }
    bool Contains(const T& Item) const { return std::find(Data.begin(), Data.end(), Item) != Data.end(); }
    T& Last() { return Data.back(); }
    const T& Last() const { return Data.back(); }
    T& operator[](int32 I) { return Data.at(size_t(I)); }
    const T& operator[](int32 I) const { return Data.at(size_t(I)); }
    auto begin() { return Data.begin(); }
    auto end() { return Data.end(); }
    auto begin() const { return Data.begin(); }
    auto end() const { return Data.end(); }
private:
    std::vector<T> Data;
};

template <typename T>
class TSet
{
public:
    void Add(const T& Item) { Data.insert(Item); }
    bool Contains(const T& Item) const { return Data.count(Item) != 0; }
    int32 Remove(const T& Item) { return int32(Data.erase(Item)); }
    int32 Num() const { return int32(Data.size()); }
    void Empty() { Data.clear(); }
    auto begin() const { return Data.begin(); }
    auto end() const { return Data.end(); }
private:
    std::set<T> Data;
};

class FString
{
public:
    bool Split(const char*,FString*,FString*)const{return false;}
    FString() = default;
    FString(const char* Text) : Data(Text ? Text : "") {}
    FString(const std::string& Text) : Data(Text) {}
    static FString Printf(const char* Format, ...)
    {
        char Buffer[2048];
        va_list Args;
        va_start(Args, Format);
        std::vsnprintf(Buffer, sizeof(Buffer), Format, Args);
        va_end(Args);
        return FString(Buffer);
    }
    const char* operator*() const { return Data.c_str(); }
    int32 Len() const { return int32(Data.size()); }
    bool IsEmpty() const { return Data.empty(); }
    void Empty() { Data.clear(); }
    TCHAR operator[](int32 Index) const { return Data[size_t(Index)]; }
    static FString FromInt(int v){return FString(std::to_string(v));} static FString Join(const TArray<FString>&a,const char*sep){FString r;for(int32 i=0;i<a.Num();++i){if(i)r+=sep;r+=a[i];}return r;}
    FString ToLower()const{std::string d=Data;for(auto&c:d)c=tolower(c);return d;} FString LeftChop(int n)const{return Data.substr(0,std::max(0,Len()-n));} FString RightChop(int n)const{return Data.substr(std::min(n,Len()));}
 FString ToUpper()const{std::string d=Data;for(auto&c:d)c=toupper(c);return d;} FString Left(int n)const{return Data.substr(0,std::max(0,n));} const FString& ToString()const{return *this;}
    bool operator<(const FString&o)const{return Data<o.Data;} friend FString operator/(FString a,const FString&b){return a+"/"+b;}
    void AppendChar(TCHAR Character) { Data += Character; }
    bool StartsWith(const FString& Prefix) const { return Data.rfind(Prefix.Data, 0) == 0; }
    bool Contains(const FString& Part) const { return Data.find(Part.Data) != std::string::npos; }
    FString& operator+=(const FString& More) { Data += More.Data; return *this; }
    friend FString operator+(FString A, const FString& B) { A += B; return A; }
    bool operator==(const FString& Other) const { return Data == Other.Data; }
    bool operator!=(const FString& Other) const { return Data != Other.Data; }
private:
    std::string Data;
};

struct FMath
{template<class T>static int FloorToInt32(T v){return int(std::floor(v));}
    template <typename T> static T Max(T A, T B) { return A > B ? A : B; }
    template <typename T> static T Min(T A, T B) { return A < B ? A : B; }
    template <typename T> static T Max3(T A, T B, T C) { return Max(Max(A, B), C); }
    template <typename T> static T Min3(T A, T B, T C) { return Min(Min(A, B), C); }
    template <typename T> static T Abs(T A) { return A < T(0) ? -A : A; }
    template <typename T> static T Square(T A) { return A * A; }
    template <typename T> static T Clamp(T A, T Low, T High) { return A < Low ? Low : A > High ? High : A; }
    template <typename T, typename U> static T Lerp(T A, T B, U Alpha) { return T(A + (B - A) * Alpha); }
    static float Sin(float a){return std::sin(a);} static double Sin(double a){return std::sin(a);} static float Cos(float a){return std::cos(a);} static double Cos(double a){return std::cos(a);} static double Atan(double a){return std::atan(a);} static double Asin(double a){return std::asin(a);}static double Atan2(double a,double b){return std::atan2(a,b);} static double Exp(double a){return std::exp(a);} static double Pow(double a,double b){return std::pow(a,b);}
    static float Fmod(float a,float b){return std::fmod(a,b);} static double Fmod(double a,double b){return std::fmod(a,b);} static double Frac(double a){return a-std::floor(a);} static int32 RoundToInt(double a){return (int32)std::floor(a+.5);} static int32 FloorToInt(double a){return (int32)std::floor(a);} static int32 CeilToInt(double a){return (int32)std::ceil(a);}
    template<class T> static T SmoothStep(T a,T b,T x){if(x<=a)return 0;if(x>=b)return 1;T t=(x-a)/(b-a);return t*t*(3-2*t);}
    static float FInterpConstantTo(float c,float t,float dt,float sp){float d=t-c;float st=dt*sp;return c+std::min(std::max(d,-st),st);}
    static double RadiansToDegrees(double a){return a*57.29577951308232;} static double DegreesToRadians(double a){return a/57.29577951308232;}
    static struct FRotator RInterpConstantTo(const struct FRotator&c,const struct FRotator&t,float dt,float sp);
    static double Sqrt(double A) { return std::sqrt(A); }
    static bool IsNearlyEqual(double A, double B, double Tolerance = 1e-8) { return std::fabs(A - B) <= Tolerance; }
    static bool IsNearlyZero(double A, double Tolerance = 1e-8) { return std::fabs(A) <= Tolerance; }
};

struct FVector2D
{
    double X = 0, Y = 0;
    FVector2D() = default;
    FVector2D(double InX, double InY) : X(InX), Y(InY) {}
    static const FVector2D ZeroVector;
    FVector2D operator+(const FVector2D& O) const { return {X + O.X, Y + O.Y}; }
    FVector2D operator-(const FVector2D& O) const { return {X - O.X, Y - O.Y}; }
    FVector2D operator*(double S) const { return {X * S, Y * S}; }
    FVector2D operator/(double S) const { return {X / S, Y / S}; }
    bool operator==(const FVector2D& O) const { return X == O.X && Y == O.Y; }
    double Size() const { return std::sqrt(X * X + Y * Y); }
    static double DotProduct(const FVector2D&A,const FVector2D&B){return A.X*B.X+A.Y*B.Y;} double SizeSquared()const{return X*X+Y*Y;} bool IsNearlyZero()const{return Size()<1e-4;}
    static double Distance(const FVector2D& A, const FVector2D& B) { return (A - B).Size(); }
};
inline const FVector2D FVector2D::ZeroVector{0, 0};

struct FRotator;

struct FVector
{
    double X = 0, Y = 0, Z = 0;
    FVector() = default;
    FVector(double InX, double InY, double InZ) : X(InX), Y(InY), Z(InZ) {}
    explicit FVector(double v):X(v),Y(v),Z(v){}
    static const FVector ZeroVector, OneVector;
    FVector operator*(const FVector&o)const{return {X*o.X,Y*o.Y,Z*o.Z};}
    FVector& operator-=(const FVector&o){X-=o.X;Y-=o.Y;Z-=o.Z;return *this;}
    bool Equals(const FVector&o,double t=1e-4)const{return std::fabs(X-o.X)<=t&&std::fabs(Y-o.Y)<=t&&std::fabs(Z-o.Z)<=t;}
    FVector GetClampedToMaxSize(double m)const{double s=Size();return s>m?*this*(m/s):*this;} bool IsNearlyZero(double t=1e-4)const{return std::fabs(X)<t&&std::fabs(Y)<t&&std::fabs(Z)<t;}FVector GetSafeNormal2D()const{double s=std::hypot(X,Y);return s>1e-8?FVector(X/s,Y/s,0):FVector(0,0,0);} static double DotProduct(const FVector&A,const FVector&B){return A.X*B.X+A.Y*B.Y+A.Z*B.Z;} FVector GetSafeNormal()const{double s=Size();return s>1e-8?*this/s:FVector(0,0,0);} double SizeSquared()const{return X*X+Y*Y+Z*Z;}
    FVector operator+(const FVector& O) const { return {X + O.X, Y + O.Y, Z + O.Z}; }
    FVector operator-(const FVector& O) const { return {X - O.X, Y - O.Y, Z - O.Z}; }
    FVector operator-() const { return {-X, -Y, -Z}; }
    FVector operator*(double S) const { return {X * S, Y * S, Z * S}; }
    FVector operator/(double S) const { return {X / S, Y / S, Z / S}; }
    FVector& operator+=(const FVector& O) { X += O.X; Y += O.Y; Z += O.Z; return *this; }
    bool operator==(const FVector& O) const { return X == O.X && Y == O.Y && Z == O.Z; }
    double Size() const { return std::sqrt(X * X + Y * Y + Z * Z); }
    static double Dist2D(const FVector&A,const FVector&B){return std::hypot(A.X-B.X,A.Y-B.Y);} bool Normalize(){double s=Size();if(s<1e-8)return false;X/=s;Y/=s;Z/=s;return true;}
    static double Dist(const FVector& A, const FVector& B) { return (A - B).Size(); }
    FRotator Rotation() const;
};
inline const FVector FVector::ZeroVector{0, 0, 0}; inline const FVector FVector::OneVector{1,1,1}; inline FVector operator*(double s,const FVector&v){return v*s;}

// Unreal's rotator: angles in degrees, Pitch about Y, Yaw about Z, Roll about X,
// with the same rotation matrix as FRotationMatrix.
struct FRotator
{
    double Pitch = 0, Yaw = 0, Roll = 0;
    FRotator() = default;
    FRotator(double InPitch, double InYaw, double InRoll) : Pitch(InPitch), Yaw(InYaw), Roll(InRoll) {}
    static const FRotator ZeroRotator; struct FQuat Quaternion()const; static double NormalizeAxis(double a){a=std::fmod(a,360.);if(a>180)a-=360;if(a<=-180)a+=360;return a;} FVector Vector()const{FVector a,b,c;Axes(a,b,c);return a;}
    void Axes(FVector& AX, FVector& AY, FVector& AZ) const
    {
        const double R = 3.14159265358979323846 / 180.0;
        const double SP = std::sin(Pitch * R), CP = std::cos(Pitch * R);
        const double SY = std::sin(Yaw * R), CY = std::cos(Yaw * R);
        const double SR = std::sin(Roll * R), CR = std::cos(Roll * R);
        AX = {CP * CY, CP * SY, SP};
        AY = {SR * SP * CY - CR * SY, SR * SP * SY + CR * CY, -SR * CP};
        AZ = {-(CR * SP * CY + SR * SY), CY * SR - CR * SP * SY, CR * CP};
    }
    FVector RotateVector(const FVector& V) const
    {
        FVector AX, AY, AZ;
        Axes(AX, AY, AZ);
        return AX * V.X + AY * V.Y + AZ * V.Z;
    }
    FVector UnrotateVector(const FVector& V) const
    {
        FVector AX, AY, AZ;
        Axes(AX, AY, AZ);
        return {AX.X * V.X + AX.Y * V.Y + AX.Z * V.Z,
                AY.X * V.X + AY.Y * V.Y + AY.Z * V.Z,
                AZ.X * V.X + AZ.Y * V.Y + AZ.Z * V.Z};
    }
};
inline const FRotator FRotator::ZeroRotator{0, 0, 0};

inline FRotator FVector::Rotation() const
{
    const double D = 180.0 / 3.14159265358979323846;
    return FRotator(std::atan2(Z, std::sqrt(X * X + Y * Y)) * D, std::atan2(Y, X) * D, 0);
}

inline FRotator FMath::RInterpConstantTo(const FRotator&c,const FRotator&t,float dt,float sp){auto f=[&](double a,double b){double d=FRotator::NormalizeAxis(b-a);double st=dt*sp;return a+std::min(std::max(d,-st),st);};return {f(c.Pitch,t.Pitch),f(c.Yaw,t.Yaw),f(c.Roll,t.Roll)};}
#define UE_PI 3.1415926535897932f
#define UCLASS(...)
#define USTRUCT(...)
#define UPROPERTY(...)
#define UFUNCTION(...)
#define GENERATED_BODY()
#define private public
#define UE_LOG(...)
#define check(x)
#define FORCEINLINE inline
#define SCENE_QUERY_STAT(x) 0
template<class T> T&& MoveTemp(T&x){return static_cast<T&&>(x);}
using FName=FString; inline const FString NAME_None;
inline bool operator==(const FString&a,const char*b){return a==FString(b);}
#define IsNone IsEmpty
struct FText{FString S;static FText FromString(const FString&s){return {s};}};
template<class T> class TObjectPtr{T*P=nullptr;public:TObjectPtr()=default;TObjectPtr(T*p):P(p){}template<class U>TObjectPtr(const TObjectPtr<U>&o):P(o.Get()){}operator T*()const{return P;}T*operator->()const{return P;}T*Get()const{return P;}};
template<class K,class V> class TMap{std::vector<std::pair<K,V>>D;public:TMap()=default;TMap(std::initializer_list<std::pair<K,V>>l):D(l){}const V*Find(const K&k)const{return const_cast<TMap*>(this)->Find(k);}void Empty(){D.clear();}V*Find(const K&k){for(auto&p:D)if(p.first==k)return &p.second;return nullptr;}void Add(const K&k,V v){D.push_back({k,v});}};
struct FColor{uint8 R=0,G=0,B=0,A=255;FColor()=default;FColor(int r,int g,int b,int a=255):R(r),G(g),B(b),A(a){}static FColor FromHex(const FString&h){unsigned v=0;sscanf(*h,"%x",&v);return FColor(v>>16&255,v>>8&255,v&255);}};
struct FLinearColor{float R=0,G=0,B=0,A=1;FColor ToFColor(bool)const{auto e=[](float v){return int(255*(v<=.0031308f?v*12.92f:1.055f*powf(v,1/2.4f)-.055f)+.5f);};return FColor(e(R),e(G),e(B));}FLinearColor()=default;FLinearColor(float r,float g,float b,float a=1):R(r),G(g),B(b),A(a){}static const FLinearColor White;FLinearColor(FColor c):R(L(c.R)),G(L(c.G)),B(L(c.B)){}static float L(int c){float x=c/255.f;return x<=.04045f?x/12.92f:std::pow((x+.055f)/1.055f,2.4f);}static FLinearColor FromSRGBColor(FColor c){return FLinearColor(c);}};
struct FTransform{FRotator R;FVector T;FVector TransformPosition(FVector p)const{return R.RotateVector(p)+T;}FVector InverseTransformPosition(FVector p)const{return R.UnrotateVector(p-T);}FRotator Rotator()const{return R;}FRotator TransformRotation(FRotator r)const{return r;}FRotator GetRotation()const{return R;}};
// UE's stream: seed*196314165+907633515, top bits as mantissa
struct FRandomStream{int32 S;explicit FRandomStream(int32 s):S(s){}float FRand(){S=int32(uint32(S)*196314165u+907633515u);uint32 v=0x3F800000u|(uint32(S)>>9);float f;memcpy(&f,&v,4);return f-1.f;}double FRandRange(double a,double b){return a+(b-a)*FRand();}float FRandRange(float a,float b){return a+(b-a)*FRand();}double FRandRange(int a,int b){return a+(b-a)*FRand();}double FRandRange(int a,double b){return a+(b-a)*FRand();}int32 RandRange(int a,int b){return a+int(FRand()*(b-a+1));}};
namespace ECollisionEnabled{enum Type{NoCollision,QueryOnly,PhysicsOnly,QueryAndPhysics};}
enum ECollisionChannel{ECC_Visibility,ECC_Pawn,ECC_Camera,ECC_WorldStatic};enum ECollisionResponse{ECR_Ignore,ECR_Overlap,ECR_Block};
namespace EComponentMobility{enum Type{Static,Stationary,Movable};}
enum class EComponentCreationMethod{Native,UserConstructionScript,Instance};
enum EHorizTextAligment{EHTA_Left,EHTA_Center,EHTA_Right};enum EVerticalTextAligment{EVRTA_TextTop,EVRTA_TextCenter,EVRTA_TextBottom};
class UObject{public:virtual ~UObject(){}};
class UMaterialInterface:public UObject{public:FString Path;};
class UMaterialInstanceDynamic:public UMaterialInterface{public:FLinearColor C;float Al=-1;static UMaterialInstanceDynamic*Create(UMaterialInterface*,UObject*){return new UMaterialInstanceDynamic;}void SetVectorParameterValue(const char*,FLinearColor c){C=c;}void SetScalarParameterValue(const char*n,float v){if(!strcmp(n,"Alpha"))Al=v;}};
class UStaticMesh:public UObject{public:FString Path;};
class AActor;
class USceneComponent:public UObject{public:
 EComponentCreationMethod CreationMethod;USceneComponent*Parent=nullptr;TArray<TObjectPtr<USceneComponent>>Kids;FVector P{0,0,0},Sc{1,1,1};FRotator R;bool Vis=true,bHiddenInGame=false,Reg=false;TArray<FName>ComponentTags;int Id=-1;
 inline static std::vector<USceneComponent*>All;USceneComponent(){Id=(int)All.size();All.push_back(this);}
 void SetMobility(EComponentMobility::Type){}void SetupAttachment(USceneComponent*p){Parent=p;if(p)p->Kids.Add(this);}void RegisterComponent(){Reg=true;}
 void SetRelativeLocation(FVector p){P=p;}void SetRelativeRotation(FRotator r){R=r;}void SetRelativeScale3D(FVector s){Sc=s;}void SetRelativeLocationAndRotation(FVector p,FRotator r){P=p;R=r;}
 FTransform GetRelativeTransform()const{return{R,P};}FVector GetRelativeLocation()const{return P;}FRotator GetRelativeRotation()const{return R;}FVector GetRelativeScale3D()const{return Sc;}
 void SetVisibility(bool v,bool prop=false){Vis=v;if(prop)for(auto k:Kids)k->SetVisibility(v,true);}bool IsVisible()const{return Vis&&!bHiddenInGame;}bool GetVisibleFlag()const{return Vis;}
 void SetHiddenInGame(bool h,bool prop=false){bHiddenInGame=h;if(prop)for(auto k:Kids)k->SetHiddenInGame(h,true);}bool bHiddenInGame_()const{return bHiddenInGame;}
 const TArray<TObjectPtr<USceneComponent>>&GetAttachChildren()const{return Kids;}void GetChildrenComponents(bool deep,TArray<USceneComponent*>&o)const{for(auto k:Kids){o.Add(k);if(deep)k->GetChildrenComponents(true,o);}}
 void AttachToComponent(USceneComponent*p,int){if(Parent){auto&k=Parent->Kids;k.RemoveAt(k.Find(this));}Parent=p;p->Kids.Add(this);}
 virtual void DestroyComponent(bool=false){Reg=false;}
 FVector GetComponentLocation()const{return P;} USceneComponent*GetAttachParent()const{return Parent;}
};
struct FAttachmentTransformRules{static const int KeepRelativeTransform=0;};
class UPrimitiveComponent:public USceneComponent{public:ECollisionEnabled::Type Col=ECollisionEnabled::NoCollision;void SetCollisionEnabled(ECollisionEnabled::Type t){Col=t;}ECollisionEnabled::Type GetCollisionEnabled()const{return Col;}void SetCanEverAffectNavigation(bool){}void SetGenerateOverlapEvents(bool){}void SetRenderInMainPass(bool){}void SetRenderInDepthPass(bool){}void SetCollisionResponseToAllChannels(ECollisionResponse){}void SetCollisionResponseToChannel(ECollisionChannel,ECollisionResponse){}bool Shadow=true;void SetCastShadow(bool b){Shadow=b;}};
class UStaticMeshComponent:public UPrimitiveComponent{public:int GetMaterialIndex(FName)const{return -1;}UMaterialInstanceDynamic*CreateDynamicMaterialInstance(int){return nullptr;}UStaticMesh*M=nullptr;UMaterialInterface*Mat=nullptr;void SetStaticMesh(UStaticMesh*m){M=m;}void SetMaterial(int,UMaterialInterface*m){Mat=m;}UMaterialInterface*GetMaterial(int)const{return Mat;}UStaticMesh*GetStaticMesh()const{return M;}};
class UTextRenderComponent:public UPrimitiveComponent{public:FText T;float Size=10;FColor C;void SetText(const FText&t){T=t;}void SetWorldSize(float s){Size=s;}void SetTextRenderColor(FColor c){C=c;}void SetHorizontalAlignment(int){}void SetVerticalAlignment(int){}};
class ULightComponent:public USceneComponent{public:float I=1;FColor C{255,255,255};float Rad=1000;bool Sh=true;void SetCastShadows(bool b){Sh=b;}void SetLightColor(FColor c){C=c;}void SetLightColor(FLinearColor c){auto f=[](float x){return int(255*std::pow(std::max(0.f,x),1/2.2f));};C=FColor(f(c.R),f(c.G),f(c.B));}void SetIntensity(float i){I=i;}};
class UPointLightComponent:public ULightComponent{public:void SetAttenuationRadius(float r){Rad=r;}};
class UDirectionalLightComponent:public ULightComponent{public:void SetAtmosphereSunLight(bool){}void SetDynamicShadowDistanceMovableLight(float){}};
class USkyAtmosphereComponent:public USceneComponent{public:void SetSkyLuminanceFactor(FLinearColor){}};
class USkyLightComponent:public ULightComponent{public:void SetLowerHemisphereColor(FLinearColor){}void RecaptureSky(){}};
class UExponentialHeightFogComponent:public USceneComponent{public:float D=.02;void SetFogDensity(float d){D=d;}void SetStartDistance(float){}};
template<class T,class U>T*Cast(U*p){return dynamic_cast<T*>(p);}template<class T,class U>T*Cast(const TObjectPtr<U>&p){return dynamic_cast<T*>(p.Get());}template<class T,class U>T*CastChecked(const TObjectPtr<U>&p){return dynamic_cast<T*>(p.Get());} template<class T,class U>T*CastChecked(U*p){return dynamic_cast<T*>(p);}
template<class T>T*NewObject(UObject*){return new T;}
class USkeletalMesh:public UObject{public:FString Path;};class UAnimationAsset:public UObject{public:FString Path;};class UAnimSequence:public UAnimationAsset{public:float GetPlayLength()const{return 1;}};
enum class EAnimationMode{AnimationSingleNode};enum class EVisibilityBasedAnimTickOption{AlwaysTickPoseAndRefreshBones};enum{PBO_None};enum{LOAD_NoWarn=1,LOAD_Quiet=2};
class USkeletalMeshComponent:public UPrimitiveComponent{public:USkeletalMesh*K=nullptr;UAnimationAsset*A=nullptr;float At=0;std::set<std::string>Gone;EVisibilityBasedAnimTickOption VisibilityBasedAnimTickOption;void SetSkeletalMeshAsset(USkeletalMesh*m){K=m;}void SetAnimationMode(EAnimationMode){}void SetBoundsScale(float){}void PlayAnimation(UAnimationAsset*a,bool){A=a;}void SetPlayRate(float){}void SetPosition(float t,bool){At=t;}void HideBoneByName(FName n,int){Gone.insert(*n);}void UnHideBoneByName(FName n){Gone.erase(*n);}};
template<class T>T*FindObject(UObject*,const char*){return nullptr;}
inline bool GPlain=false;template<class T>T*LoadObject(UObject*,const char*p,const char*,int){if(GPlain||strstr(p,"Opening_Bulb")||(!strstr(p,"/Opening/")&&!strstr(p,"Plane")))return nullptr;auto*o=new T;o->Path=p;return o;}
struct FTimerHandle{};struct FTimerManager{template<class...A>void SetTimer(A&&...){}void ClearTimer(FTimerHandle&){}};
struct FHitResult{FVector ImpactPoint,ImpactNormal;AActor*GetActor()const{return nullptr;}UPrimitiveComponent*GetComponent()const{return nullptr;}};
struct FCollisionQueryParams{template<class...A>FCollisionQueryParams(A...){}};struct FCollisionShape{static FCollisionShape MakeBox(FVector){return{};}static FCollisionShape MakeSphere(float){return{};}};
struct FQuat{FRotator R;FQuat()=default;FQuat(FRotator r):R(r){}static const FQuat Identity;FRotator Rotator()const{return R;}};inline const FQuat FQuat::Identity{}; inline FQuat FRotator::Quaternion()const{return FQuat(*this);} struct FCString{static int Atoi(const char*c){return atoi(c);}};
class APlayerController;
class UWorld:public UObject{public:double T=0;double GetTimeSeconds()const{return T;}double GetDeltaSeconds()const{return 0;}APlayerController*GetFirstPlayerController()const{return nullptr;}template<class...A>bool LineTraceSingleByChannel(A&&...)const{return false;}template<class...A>bool SweepSingleByChannel(A&&...)const{return false;}template<class...A>bool OverlapBlockingTestByChannel(A&&...)const{return false;}};
inline UWorld GWorldStub;
class AActor:public UObject{public:TArray<USceneComponent*>BlueprintCreatedComponents;struct{bool bCanEverTick,bStartWithTickEnabled;}PrimaryActorTick;USceneComponent*Root=nullptr;bool Ticking=false;void SetRootComponent(USceneComponent*c){Root=c;}USceneComponent*GetRootComponent()const{return Root;}template<class T>T*CreateDefaultSubobject(const char*){return new T;}virtual void OnConstruction(const FTransform&){}virtual void Tick(float){}virtual void BeginPlay(){}void SetActorTickEnabled(bool b){Ticking=b;}bool IsActorTickEnabled()const{return Ticking;}UWorld*GetWorld()const{return &GWorldStub;}FTimerManager&GetWorldTimerManager()const{static FTimerManager t;return t;}FTransform GetActorTransform()const{return{};}FRotator GetActorRotation()const{return{};}template<class T>void GetComponents(TArray<T*>&o)const{o.Reset();for(auto c:USceneComponent::All)if(c->Reg)if(auto t=dynamic_cast<T*>(c))o.Add(t);} FVector GetActorLocation()const{return{0,0,0};}};
class APawn:public AActor{};class APlayerController:public AActor{public:APawn*GetPawn()const{return nullptr;}void GetPlayerViewPoint(FVector&,FRotator&)const{}};
class USaveGame:public UObject{public:static int StaticClass(){return 0;}};
namespace ConstructorHelpers{template<class T>struct FObjectFinder{T*Object;FObjectFinder(const char*p){Object=new T;if constexpr(std::is_same_v<T,UStaticMesh>)Object->Path=p;}};}
struct FCommandLine{static const char*Get(){return "";}};struct FParse{static bool Param(const char*,const char*){return false;}};
class USoundWaveProcedural:public UObject{public:int NumChannels;float Duration;bool bLooping;void SetSampleRate(uint32){}void QueueAudio(const uint8*,int32){}};
class UAudioComponent:public USceneComponent{public:void FadeOut(float,float){}void Stop(){}void SetPaused(bool){}};
#define INDEFINITELY_LOOPING_DURATION 10000.f
struct APlayerCameraManager;
struct UGameplayStatics{ public: static APlayerCameraManager* GetPlayerCameraManager(const void*,int){return nullptr;} static bool DoesSaveGameExist(const FString&,int){return false;}static USaveGame*LoadGameFromSlot(const FString&,int){return nullptr;}static void DeleteGameInSlot(const FString&,int){}template<class T>static USaveGame*CreateSaveGameObject(T){return nullptr;}static bool SaveGameToSlot(USaveGame*,const FString&,int){return false;}template<class...A>static UAudioComponent*SpawnSound2D(A&&...){return nullptr;}};
struct UClassStub{};
inline const FLinearColor FLinearColor::White(1,1,1);
