#include "Video/MoviePlayer.hpp"
#include "Video/MobiclipPlayer.hpp"

#include "Graphics/Display.hpp"
#include "Graphics/SpriteManager.hpp"
#include "System/FrameUpdate.hpp"
#include <nitro/mi.h>
#include <nitro/os.h>

extern "C" {
extern "C" void DC_StoreRange(void *buffer, u32 size);
extern "C" void SND_StartTimer(u32 a, u32 b, u32 c, u32 d);
extern "C" void SND_StopTimer(u32 a, u32 b, u32 c, u32 d);
extern "C" void SND_SetupAlarm(u32 a, u32 b, u32 c, void (*callback)(void *), void *arg);
extern "C" void SND_LockChannel(u32 a, u32 b);
extern "C" void SND_UnlockChannel(u32 a, u32 b);
extern "C" void SND_SetupChannelPcm(u32 a, u32 b, void *data, u32 c, u32 d, u32 e, u32 f, u32 g, u32 h, u32 i);
extern "C" void SND_FlushCommand(u32 a);
extern "C" u32 G2S_GetBG2ScrPtr(u32 a);
extern "C" void GX_ResetBankForBG();
extern "C" void GX_ResetBankForOBJ();
extern "C" void GX_ResetBankForBGExtPltt();
extern "C" void GX_ResetBankForOBJExtPltt();
extern "C" void GX_ResetBankForTex();
extern "C" void GX_ResetBankForTexPltt();
extern "C" void GX_ResetBankForSubBG();
extern "C" void GX_ResetBankForSubOBJ();
extern "C" void GX_ResetBankForSubBGExtPltt();
extern "C" void GX_ResetBankForSubOBJExtPltt();
extern "C" u32 OS_GetConsoleType();
extern "C" void PM_GoSleepMode(u32 a, u32 b, u32 c);
extern "C" void PM_SetLCDPower(u32 a);
extern "C" void HaltUntilIrq(u32 a, u32 b);
u32 OS_GetDTCMAddress();
extern "C" void OS_CreateAlarm(void *alarm);
extern "C" void OS_SetPeriodicAlarm(void *alarm, u64 start, u64 period, void (*handler)(void *), void *arg);
extern "C" void OS_CancelAlarm(void *alarm);
extern "C" u32 GetDecodeFuncSize();
extern "C" u32 GetTableBufferSize();
extern "C" void SetDecodeFuncBuffer(u32 a, u32 b);
extern "C" void SetTableBuffer(u32 a, u32 b);
}
extern "C" u64 OS_GetTick();
extern "C" BOOL PM_GetLCDPower();
extern "C" void GX_SetBankForLCDC(u32 a);
extern "C" void GX_SetBankForSubBG(u32 a);
extern "C" void GX_SetBankForSubOBJ(u32 a);
extern "C" void GX_DisableBankForLCDC();
extern "C" void GXS_LoadOAM(const void *data, u32 offset, u32 size);
extern "C" void FS_InitFile(void *file);
extern "C" void FS_OpenFile(void *file, const char *path);
extern "C" void FS_CloseFile(void *file);
extern "C" int OS_GetArenaLo(int a);
extern "C" int OS_GetArenaHi(int a);

MoviePlayer::MoviePlayer() {
    mPlaneCount = 0;
    mFrameBlockCount = 0;
    mFrameCount = 0;
    mFrameIndex = 0;
    mDecodedFrames = 0;
    mUseBuffer2 = 0;
    mSoundStarted = 0;
    mLastFrameSkipped = 0;
    mSeekedToEnd = 0;
}

MoviePlayer::~MoviePlayer() {}

void CountTick(MoviePlayer *player) {
    player->mTickCount += 1;
}

void MoviePlayer::StartSound(u32 rate) {
    u32 v = 0xffb0ff / rate;
    u32 size = mBufferBlockCount * mBlockLength;
    u32 total = (mBlockLength >> 6) * (v << 1);
    DC_StoreRange(mBuffer, size << 1);
    if (mUseBuffer2 == 1) {
        DC_StoreRange(mBuffer2, mBufferBlockCount * mBlockLength << 1);
    }
    SND_LockChannel(3, 0);
    if (mUseBuffer2 == 1) {
        SND_SetupChannelPcm(0, 1, mBuffer, 1, 0, (mBufferBlockCount * mBlockLength) >> 1, 0x7f, 0, v, 0);
        SND_SetupChannelPcm(1, 1, mBuffer2, 1, 0, (mBufferBlockCount * mBlockLength) >> 1, 0x7f, 0, v, 0x7f);
    } else {
        SND_SetupChannelPcm(0, 1, mBuffer, 1, 0, (mBufferBlockCount * mBlockLength) >> 1, 0x7f, 0, v, 0x40);
    }
    SND_SetupAlarm(0, total, total, (void (*)(void *)) CountTick, this);
    SND_StartTimer(3, 0, 1, 0);
    SND_FlushCommand(1);
}

void MoviePlayer::StopSound() {
    SND_StopTimer(3, 0, 1, 0);
    SND_UnlockChannel(3, 0);
    SND_FlushCommand(1);
}

u32 MoviePlayer::GetVideoTarget() {
    return mVramPage == 0 ? 0x6820000 : 0x6800000;
}

u32 MoviePlayer::GetVideo2Target() {
    u32 result = 0;
    if (mUseVideo2) {
        if (mVramPage == 0) {
            result = 0x6600000;
        } else {
            result = G2S_GetBG2ScrPtr(mVramPage);
        }
    }
    return result;
}

void MoviePlayer::DrawFrame() {
    while (mFlipDone == 0) {
    }
    while (mFrameDue != 1) {
    }
    mFrameDue = 0;
    MobiclipConvertFrame(mVideo, GetVideoTarget(), 0x100, 0);
    if (mUseVideo2) {
        MobiclipConvertFrame(mVideo2, GetVideo2Target(), 0x100, 0);
    }
    mFlipDone = 0;
}

void SetFrameDue(MoviePlayer *player) {
    player->mFrameDue = 1;
}

void FlipVramPage(MoviePlayer *player) {
    if (player->mFlipDone != 0) {
        return;
    }
    player->mFlipDone = 1;
    if (player->mVramPage == 0) {
        GX_SetGraphicsMode(6, 0, 0);
        if (player->mUseVideo2) {
            *(vu32 *) 0x4001000 = (*(vu32 *) 0x4001000 & ~0x60) | 0x20;
            SpriteOamEntry *oam = SpriteManager::Get().mScreens[1].mOam;
            for (int i = 0; i < 12; i++) {
                int row = i / 4;
                int col = i % 4;
                SpriteOamEntry *e = oam++;
                e->mAttr01 = ((row * 64) & 0xff) | 0xc0000c00 | ((col & 7) << 22);
                e->mAttr2 = ((col << 3) + (row << 8)) | 0xf000;
            }
            GXS_LoadOAM(oam, 0, 0x400);
        }
    } else {
        GX_SetGraphicsMode(2, 0, 0);
        if (player->mUseVideo2) {
            *(vu32 *) 0x4001000 = (*(vu32 *) 0x4001000 & ~0x1f00) | 0x400;
        }
    }
    player->mVramPage ^= 1;
}

void MoviePlayer::Open(void *path, void *secondPath, u8 useBuffer2, u32 audioGroupIndex) {
    mMainPathGiven = path != 0;
    mUseVideo2 = path != 0 && secondPath != 0;
    GX_ResetBankForBG();
    GX_ResetBankForBGExtPltt();
    GX_ResetBankForOBJ();
    GX_ResetBankForOBJExtPltt();
    GX_ResetBankForTex();
    GX_ResetBankForTexPltt();
    GX_ResetBankForSubBG();
    GX_ResetBankForSubBGExtPltt();
    GX_ResetBankForSubOBJ();
    GX_ResetBankForSubOBJExtPltt();
    MIi_CpuClearFast(0, (void *) 0x5000000, 0x200);
    MIi_CpuClearFast(0, (void *) 0x5000400, 0x200);
    GX_SetBankForLCDC(0x1ff);
    MIi_CpuClearFast(0, (void *) 0x6800000, 0xa4000);
    GX_DisableBankForLCDC();
    GX_SetBankForLCDC(3);
    GX_SetGraphicsMode(2, 0, 0);
    if (mUseVideo2) {
        GX_SetBankForSubOBJ(8);
        GX_SetBankForSubBG(4);
        GXS_SetGraphicsMode(5);
        vu32 *dispcnt = (vu32 *) 0x4001000;
        *dispcnt = (*dispcnt & ~0x1f00) | 0x400;
        vu16 *bgcnt = (vu16 *) 0x400100c;
        *bgcnt = *bgcnt & ~3;
        *bgcnt = ((*bgcnt & 0x43) | 0x84) | 0x4000;
        *dispcnt = (*dispcnt & ~0x60) | 0x20;
    }
    vu16 *powcnt = (vu16 *) 0x4000304;
    if (mUseVideo2) {
        *powcnt = *powcnt | 0x8000;
    } else if (mMainPathGiven) {
        *powcnt = *powcnt | 0x8000;
    } else {
        path = secondPath;
        *powcnt = *powcnt & ~0x8000;
    }
    u32 startA = OS_GetArenaLo(3);
    u32 sizeA = OS_GetArenaHi(3) - startA;
    if (sizeA >= GetDecodeFuncSize()) {
        sizeA = GetDecodeFuncSize();
    }
    u32 sizeB = OS_GetArenaLo(4);
    sizeB = OS_GetDTCMAddress() + 0x4000 - sizeB;
    if (sizeB >= GetTableBufferSize()) {
        sizeB = GetTableBufferSize();
    }
    SetDecodeFuncBuffer(OS_GetArenaLo(3), sizeA);
    SetTableBuffer(OS_GetArenaLo(4), sizeB);
    FS_InitFile(mFile);
    FS_OpenFile(mFile, (const char *) path);
    mPlaneCount = 6;
    mVideo = MobiclipCreate((Reader *) mFile, mPlaneCount);
    mFrameCount = MobiclipGetFrameCount(mVideo);
    mBlockLength = MobiclipGetAudioBlockLength(mVideo);
    if (mUseVideo2) {
        FS_InitFile(mFile2);
        FS_OpenFile(mFile2, (const char *) secondPath);
        mVideo2 = MobiclipCreate((Reader *) mFile2, mPlaneCount);
    }
    mUseBuffer2 = useBuffer2;
    u32 soundRate = MobiclipGetAudioRate(mVideo);
    u32 rate = MobiclipGetFrameRate(mVideo);
    mFrameBlockCount = (u32) (((u64) soundRate << 24) / ((u64) mBlockLength * rate)) + 1;
    mBufferBlockCount = mFrameBlockCount * (mPlaneCount + 1);
    mBuffer = (u16 *) OS_Alloc(mBufferBlockCount * mBlockLength * 2);
    MIi_CpuClearFast(0, mBuffer, mBufferBlockCount * mBlockLength * 2);
    if (mUseBuffer2 == 1) {
        mBuffer2 = (u16 *) OS_Alloc(mBufferBlockCount * mBlockLength * 2);
        MIi_CpuClearFast(0, mBuffer2, mBufferBlockCount * mBlockLength * 2);
    }
    mTickCount = 0;
    mWriteOffset = 0;
    mWrittenBlockCount = 0;
    mVramPage = 0;
    mFlipDone = 1;
    OS_CreateAlarm(mAlarm);
    u64 tick = OS_GetTick();
    u64 period = (((((u64) 1000000 << 24) / MobiclipGetFrameRate(mVideo)) * 0x82ea) >> 6) / 1000;
    OS_SetPeriodicAlarm(mAlarm, tick + 5, (u32) period, (void (*)(void *)) SetFrameDue, this);
    mAudioChannelCount = MobiclipGetAudioChannelCount(mVideo);
    int n = mUseBuffer2 + 1;
    int q = mAudioChannelCount / n;
    if (*(u8 *) &audioGroupIndex >= q) {
        *(u8 *) &audioGroupIndex = q - 1;
    }
    mAudioChannelIndex = *(u8 *) &audioGroupIndex * n;
}

void MoviePlayer::Close() {
    if ((OS_GetConsoleType() & 0x40000000) || (OS_GetConsoleType() & 0x80000000)) {
        if (mSoundStarted == 1) {
            StopSound();
        }
    }
    OS_CancelAlarm(mAlarm);
    if (mUseBuffer2 == 1) {
        OS_Free(mBuffer2);
    }
    OS_Free(mBuffer);
    MobiclipDelete(mVideo);
    FS_CloseFile(mFile);
    if (!mUseVideo2) {
        return;
    }
    MobiclipDelete(mVideo2);
    FS_CloseFile(mFile2);
}

void MoviePlayer::SeekToEnd() {
    mSeekedToEnd = 1;
    mFrameIndex = mFrameCount;
}

BOOL MoviePlayer::Update() {
    int i;
    u64 count;
    u8 j;
    BOOL result = FALSE;
    if (MobiclipNextFrame(mVideo)) {
        MobiclipDecodeFrame(mVideo);
        if (mUseVideo2) {
            MobiclipNextFrame(mVideo2);
            MobiclipDecodeFrame(mVideo2);
        }
        mDecodedFrames++;
        if ((OS_GetConsoleType() & 0x40000000) || (OS_GetConsoleType() & 0x80000000)) {
            if (MobiclipGetAudioRate(mVideo)) {
                count = MobiclipGetAudioBlockCount(mVideo);
                i = 0;
                j = 0;
                while (i < count) {
                    if (mSoundStarted) {
                        while ((u64) mBufferBlockCount - (u64) (mWrittenBlockCount - mTickCount) == 0) {
                        }
                    }
                    j = 0;
                    do {
                        if (j == mAudioChannelIndex) {
                            MobiclipReadAudioBlock(mVideo, mBuffer + mWriteOffset);
                            if (mUseBuffer2 == 1) {
                                MobiclipReadAudioBlock(mVideo, mBuffer2 + mWriteOffset);
                            }
                            DC_StoreRange(mBuffer + mWriteOffset, mBlockLength * 2);
                            if (mUseBuffer2 == 1) {
                                DC_StoreRange(mBuffer2 + mWriteOffset, mBlockLength * 2);
                            }
                            mWriteOffset += mBlockLength;
                            if (mWriteOffset == mBufferBlockCount * mBlockLength) {
                                mWriteOffset = 0;
                            }
                            mWrittenBlockCount += 1;
                        } else {
                            MobiclipSkipAudioBlock(mVideo);
                            if (mUseBuffer2 == 1) {
                                MobiclipSkipAudioBlock(mVideo);
                            }
                        }
                        j = j + (mUseBuffer2 + 1);
                    } while (j < mAudioChannelCount);
                    i++;
                }
                if (!mSoundStarted) {
                    if (mDecodedFrames >= mPlaneCount) {
                        StartSound(MobiclipGetAudioRate(mVideo));
                        mSoundStarted = 1;
                    }
                }
            }
        }
        if (mDecodedFrames >= mPlaneCount || MobiclipGetAudioRate(mVideo) == 0) {
            if ((s32) (mWrittenBlockCount - mTickCount) <= (s32) (mFrameBlockCount * 3) && !mLastFrameSkipped &&
                MobiclipGetAudioRate(mVideo) != 0) {
                MobiclipSkipFrame(mVideo);
                if (mUseVideo2) {
                    MobiclipSkipFrame(mVideo2);
                }
                mLastFrameSkipped = 1;
            } else {
                DrawFrame();
                mLastFrameSkipped = 0;
            }
        }
        if (((*(vu16 *) 0x27fffa8 & 0x8000) >> 15) == 1) {
            if (mSoundStarted == 1) {
                StopSound();
            }
            PM_SetLCDPower(0);
            PM_GoSleepMode(0xc, 0, 0);
            while ((*(vu16 *) 0x27fffa8 & 0x8000) >> 15) {
                HaltUntilIrq(0, 1);
            }
            if (!PM_GetLCDPower()) {
                do {
                    PM_SetLCDPower(1);
                    HaltUntilIrq(0, 1);
                } while (!PM_GetLCDPower());
            }
            if (mSoundStarted == 1) {
                MIi_CpuClearFast(0, mBuffer, mBufferBlockCount * mBlockLength * 2);
                if (mUseBuffer2 == 1) {
                    MIi_CpuClearFast(0, mBuffer2, mBufferBlockCount * mBlockLength * 2);
                }
                mWrittenBlockCount -= mTickCount;
                mTickCount = 0;
                mWriteOffset = (u32) mWrittenBlockCount * mBlockLength;
                if (mWriteOffset == mBufferBlockCount * mBlockLength) {
                    mWriteOffset = 0;
                }
                StartSound(MobiclipGetAudioRate(mVideo));
            }
        }
        mFrameIndex++;
        if (mFrameIndex >= mFrameCount) {
            result = TRUE;
        } else {
            QueueFrameCallback((void (*)(void *)) FlipVramPage, this);
        }
    }
    return result;
}
