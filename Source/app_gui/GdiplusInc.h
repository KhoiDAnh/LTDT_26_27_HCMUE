// Source/app_gui/GdiplusInc.h
// Person D - one place that pulls in <windows.h> + GDI+ in the right order.
//
// GDI+ uses the min/max macros that NOMINMAX removes, so we hand it the std
// versions instead. Every file of the GUI includes this header first.
#pragma once

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif

#include <windows.h>
#include <objidl.h>

#include <algorithm>

namespace Gdiplus {
    using std::max;
    using std::min;
}  // namespace Gdiplus

#include <gdiplus.h>
