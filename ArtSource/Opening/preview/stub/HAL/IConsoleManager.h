#pragma once
#include "CoreMinimal.h"
enum EConsoleVariableFlags{ECVF_SetByCode};
struct IConsoleVariable{int GetInt()const{return 1;} void Set(int,EConsoleVariableFlags){}};
struct IConsoleManager{static IConsoleManager&Get(){static IConsoleManager m;return m;} IConsoleVariable*FindConsoleVariable(const TCHAR*){return nullptr;}};
