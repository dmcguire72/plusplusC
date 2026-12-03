#ifndef GR_H
#define GR_H

#include "engine/gemrush.pph"
#include "platform/platform-base.pph"

#if defined(__UEFI__)
#include "platform/uefi/platform.pph"
#elif defined(_WIN32)
#include "platform/win32/platform.pph"
#else
#error "Unsupported platform"
#endif

#endif /* GR_H */