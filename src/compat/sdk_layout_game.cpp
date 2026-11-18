// The SDK layouts as the game compiles them (src/compat/sdk_layout_list.h).
#include <dolphin/ar/ar.h>
#include <dolphin/ar/arq.h>
#include <dolphin/card.h>
#include <dolphin/dvd/dvd.h>
#include <dolphin/gx/GX.h>
#include <dolphin/os/OS.h>
#include <dolphin/pad/Pad.h>
#include <dolphin/thp.h>
#include <dolphin/vi/vi.h>

#include <stddef.h>

// The decompilation's names for the SDK's DVDDir and DVDDirEntry.
typedef DVDDirectory DVDDir;
typedef DVDDirectoryEntry DVDDirEntry;

#define SDK_SIZE(type) sizeof(::type),
#define SDK_OFFSET(type, field) offsetof(::type, field),
extern "C" const unsigned long tww_sdk_layout_game[] = {
#include "sdk_layout_list.h"
};
