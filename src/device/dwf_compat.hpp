// Compatibility shim between mock dwf.h and real WaveForms SDK dwf.h.
// Provides BOOL/TRUE/FALSE and normalized type names used in our code.
#pragma once

#include <dwf.h>

#ifndef TRUE
#define TRUE 1
#endif

#ifndef FALSE
#define FALSE 0
#endif

#ifndef BOOL
typedef int BOOL;
#endif

// The real SDK uses TRIGTYPE, our code uses DwfTriggerType
#ifndef DwfTriggerTypeEdge
using DwfTriggerType = TRIGTYPE;
constexpr DwfTriggerType DwfTriggerTypeEdge  = trigtypeEdge;
constexpr DwfTriggerType DwfTriggerTypePulse = trigtypePulse;
#endif
