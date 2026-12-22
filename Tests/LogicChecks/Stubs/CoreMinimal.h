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
#define UE_PI 3.1415926535897932f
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
    void SetNumZeroed(int32 Count) { Data.resize(size_t(Count)); }
    void RemoveAt(int32 I) { Data.erase(Data.begin() + I); }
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
{
    template <typename T> static T Max(T A, T B) { return A > B ? A : B; }
    template <typename T> static T Min(T A, T B) { return A < B ? A : B; }
    template <typename T> static T Max3(T A, T B, T C) { return Max(Max(A, B), C); }
    template <typename T> static T Min3(T A, T B, T C) { return Min(Min(A, B), C); }
    template <typename T> static T Abs(T A) { return A < T(0) ? -A : A; }
    template <typename T> static T Square(T A) { return A * A; }
    template <typename T> static T Clamp(T A, T Low, T High) { return A < Low ? Low : A > High ? High : A; }
    template <typename T, typename U> static T Lerp(T A, T B, U Alpha) { return T(A + (B - A) * Alpha); }
    static double Sin(double A) { return std::sin(A); }
    static double Cos(double A) { return std::cos(A); }
    static double Exp(double A) { return std::exp(A); }
    static double Pow(double A, double B) { return std::pow(A, B); }
    static double Fmod(double A, double B) { return std::fmod(A, B); }
    static double Frac(double A) { return A - std::floor(A); }
    static int32 FloorToInt(double A) { return int32(std::floor(A)); }
    static double Sqrt(double A) { return std::sqrt(A); }
    static bool IsNearlyEqual(double A, double B, double Tolerance = 1e-8) { return std::fabs(A - B) <= Tolerance; }
    static bool IsNearlyZero(double A, double Tolerance = 1e-8) { return std::fabs(A) <= Tolerance; }
};

// Unreal's colour in linear light.
struct FLinearColor
{
    float R = 0, G = 0, B = 0, A = 1;
    FLinearColor() = default;
    FLinearColor(float InR, float InG, float InB, float InA = 1.f) : R(InR), G(InG), B(InB), A(InA) {}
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
    static double Distance(const FVector2D& A, const FVector2D& B) { return (A - B).Size(); }
};
inline const FVector2D FVector2D::ZeroVector{0, 0};

struct FRotator;

struct FVector
{
    double X = 0, Y = 0, Z = 0;
    FVector() = default;
    FVector(double InX, double InY, double InZ) : X(InX), Y(InY), Z(InZ) {}
    static const FVector ZeroVector;
    FVector operator+(const FVector& O) const { return {X + O.X, Y + O.Y, Z + O.Z}; }
    FVector operator-(const FVector& O) const { return {X - O.X, Y - O.Y, Z - O.Z}; }
    FVector operator-() const { return {-X, -Y, -Z}; }
    FVector operator*(double S) const { return {X * S, Y * S, Z * S}; }
    FVector operator/(double S) const { return {X / S, Y / S, Z / S}; }
    FVector& operator+=(const FVector& O) { X += O.X; Y += O.Y; Z += O.Z; return *this; }
    bool operator==(const FVector& O) const { return X == O.X && Y == O.Y && Z == O.Z; }
    double Size() const { return std::sqrt(X * X + Y * Y + Z * Z); }
    FVector GetSafeNormal() const { const double S = Size(); return S > 1e-8 ? *this / S : FVector(); }
    static double Dist(const FVector& A, const FVector& B) { return (A - B).Size(); }
    FRotator Rotation() const;
};
inline const FVector FVector::ZeroVector{0, 0, 0};

// Unreal's rotator: angles in degrees, Pitch about Y, Yaw about Z, Roll about X,
// with the same rotation matrix as FRotationMatrix.
struct FRotator
{
    double Pitch = 0, Yaw = 0, Roll = 0;
    FRotator() = default;
    FRotator(double InPitch, double InYaw, double InRoll) : Pitch(InPitch), Yaw(InYaw), Roll(InRoll) {}
    static const FRotator ZeroRotator;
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
