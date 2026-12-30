// Mobiclip video wrapper
#include "Video/MobiclipPlayer.hpp"

extern "C" void OSi_ReferSymbol(u32 a);
extern "C" int ReaderInit(Reader *r, u32 a);
int MobiclipInit(Player *p, Reader *r, u32 a);

int MobiclipInit(Player *p, Reader *r, u32 a) {
    OSi_ReferSymbol(0x2000bdc);
    return PlayerInit(p, r, a);
}

Player *MobiclipCreate(Reader *src, u32 a) {
    Reader *r;
    Player *p;
    r = new Reader;
    if (r == 0) {
        return 0;
    }
    if (ReaderInit(r, (u32) src) == 0) {
        delete r;
        return 0;
    }
    p = new Player;
    if (MobiclipInit(p, r, a) == 0) {
        delete p;
        return 0;
    }
    return p;
}

void MobiclipDelete(Player *p) {
    if (p != 0) {
        delete p;
    }
}

u32 MobiclipGetAudioRate(Player *p) {
    if (p == 0) {
        return 0;
    }
    return PlayerGetAudioRate(p);
}
u32 MobiclipGetAudioChannelCount(Player *p) {
    if (p == 0) {
        return 0;
    }
    return PlayerGetAudioChannelCount(p);
}
u32 MobiclipGetFrameRate(Player *p) {
    if (p == 0) {
        return 0;
    }
    return PlayerGetFrameRate(p);
}
u32 MobiclipGetFrameCount(Player *p) {
    if (p == 0) {
        return 0;
    }
    return PlayerGetFrameCount(p);
}
u32 MobiclipGetAudioBlockLength(Player *p) {
    if (p == 0) {
        return 0;
    }
    return PlayerGetAudioBlockLength(p);
}
int MobiclipNextFrame(Player *p) {
    if (p == 0) {
        return 0;
    }
    return PlayerNextFrame(p) == 1;
}
int MobiclipDecodeFrame(Player *p) {
    if (p == 0) {
        return 0;
    }
    return PlayerDecodeFrame(p) == 1;
}
int MobiclipConvertFrame(Player *p, u32 a, u32 b, int c) {
    if (p == 0) {
        return 0;
    }
    return PlayerConvertFrame(p, a, b, c) == 1;
}
int MobiclipSkipFrame(Player *p) {
    if (p == 0) {
        return 0;
    }
    return PlayerSkipFrame(p) == 1;
}
u32 MobiclipGetAudioBlockCount(Player *p) {
    if (p == 0) {
        return 0;
    }
    return PlayerGetAudioBlockCount(p);
}
int MobiclipReadAudioBlock(Player *p, void *buffer) {
    if (p == 0) {
        return 0;
    }
    return PlayerReadAudioBlock(p, buffer) == 1;
}
int MobiclipSkipAudioBlock(Player *p) {
    if (p == 0) {
        return 0;
    }
    return PlayerSkipAudioBlock(p) == 1;
}
