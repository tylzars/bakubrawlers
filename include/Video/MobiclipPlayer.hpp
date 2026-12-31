#ifndef VIDEO_MOBICLIP_PLAYER_HPP
#define VIDEO_MOBICLIP_PLAYER_HPP

#include "types.h"
#include "Video/MobiclipContext.hpp"

// byte source; the virtuals of ReaderBase are pure
struct Reader;
extern "C" void MobiclipFreeReader(Reader *r);
struct ReaderBase {
    ReaderBase() {
        mSize = 0;
        mPos = 0;
    }
    virtual ~ReaderBase() {}
    virtual int Seek(void *addr) = 0;
    virtual int Read(void *dst, u32 size) = 0;
    virtual int StartAlignedRead(void *dst, u32 size) = 0;
    virtual void Wait() = 0;
    virtual void Close() = 0;
    s32 mSize;
    s32 mPos;   // 08
};
struct Reader : ReaderBase {
    static void *operator new(unsigned long size);
    static void operator delete(void *p) {
        MobiclipFreeReader((Reader *) p);
    }
    virtual ~Reader() {}
    virtual int Seek(void *addr);
    virtual int Read(void *dst, u32 size);
    virtual int StartAlignedRead(void *dst, u32 size);
    virtual void Wait();
    virtual void Close();
    struct FSFile *mFile;  // 0c
    u8 mAsyncReadPending;  // 10: set by StartAlignedRead
};

struct AudioCh {
    u8 mPad[0x8c0];
    u8 mData[0xc34];
    u32 mMode;
};

struct Player {
    Reader *mReader;     // 00
    char mMagic[6];      // 04
    u16 mVersion;        // 0a
    u32 mFrameCount;         // 0c
    u32 mWidth;          // 10
    u32 mHeight;         // 14
    u32 mRate;           // 18
    u16 mAudioType;      // 1c
    u16 mChannels;       // 1e
    u32 mAudioRate;         // 20
    u32 mMaxFrameSize;         // 24
    u32 mAudioTableOffset;         // 28
    u32 mTableOffset;         // 2c
    u32 mTableEntryCount;         // 30
    Ctx *mCtx;           // 34
    u32 mDecodeFunc;         // 38
    u8 mPad3c[0x10];     // 3c
    u32 mConvertWidth;         // 4c
    u32 mConvertHeight;         // 50
    u32 mConvertTable;         // 54
    u8 *mAudio;          // 58
    u8 **mPlaneY;        // 5c
    u8 **mPlaneC;        // 60
    u32 *mPlaneCoefficientScales;        // 64
    void *mFilteredPlaneY;       // 68
    void *mFilteredPlaneC;       // 6c
    u8 *mBuf[2];         // 70
    u32 mFrameSize0;         // 78
    u32 mFrameSize1;         // 7c
    u32 mFrameOffset0;         // 80
    u32 mFrameOffset1;         // 84
    u32 mAudioBlockCount0;         // 88
    u32 mAudioBlockCount1;         // 8c
    u32 mBufIndex;         // 90
    u8 *mTable;         // 94
    u32 mAdvancedFrames;         // 98
    u32 mConsumedFrames;         // 9c
    u32 mDecodedFrames;         // a0
    u32 mAdpcmStatePending;         // a4
    u32 mNumPlanes;      // a8
    u32 mPlaneIndices[6];      // ac
    u32 mConvertPlaneIndex;         // c4
    u32 mUnk_c8[3];      // c8
    u32 mBase;           // d4
    static void *operator new(unsigned long size);
    static void operator delete(void *p);
    Player();
    ~Player();
};

extern "C" int PlayerNextFrame(Player *p);
extern "C" int PlayerDecodeFrame(Player *p);
extern "C" int PlayerConvertFrame(Player *p, u32 dest, u32 stride, int filterMode);
extern "C" int PlayerSkipFrame(Player *p);
extern "C" int PlayerGetAudioBlockCount(Player *p);
extern "C" int PlayerReadAudioBlock(Player *p, void *buffer);
extern "C" int PlayerSkipAudioBlock(Player *p);
int PlayerInit(Player *p, Reader *r, u32 planeCount);
void PlayerRelease(Player *p);
int PlayerGetAudioRate(Player *p);
int PlayerGetAudioChannelCount(Player *p);
int PlayerGetFrameRate(Player *p);
int PlayerGetFrameCount(Player *p);
int PlayerGetAudioBlockLength(Player *p);

int MobiclipInit(Player *p, Reader *r, u32 planeCount);
Player *MobiclipCreate(Reader *src, u32 planeCount);
void MobiclipDelete(Player *p);
u32 MobiclipGetAudioRate(Player *p);
u32 MobiclipGetAudioChannelCount(Player *p);
u32 MobiclipGetFrameRate(Player *p);
u32 MobiclipGetFrameCount(Player *p);
u32 MobiclipGetAudioBlockLength(Player *p);
int MobiclipNextFrame(Player *p);
int MobiclipDecodeFrame(Player *p);
int MobiclipConvertFrame(Player *p, u32 dest, u32 stride, int filterMode);
int MobiclipSkipFrame(Player *p);
u32 MobiclipGetAudioBlockCount(Player *p);
int MobiclipReadAudioBlock(Player *p, void *buffer);
int MobiclipSkipAudioBlock(Player *p);

#endif
