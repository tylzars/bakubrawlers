#pragma once

#include "global.h"
#include "types.h"

// Aliases gSaveData + 0x24; kept as a separate object because merging them changes the generated code.
struct StoreVisitedView {
    /* 00 */ u8 mStoreVisited;
};

extern StoreVisitedView gStoreVisited;
