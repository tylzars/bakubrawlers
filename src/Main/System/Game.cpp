// Gives this file's six singleton classes an empty constructor; the headers declare it only under this macro.
#define GAME_SINGLETON_CTORS

#include "System/FrameUpdate.hpp"
#include "Scene/SceneBase.hpp"

#include "Game/GameData.hpp"
#include "Game/SaveData.hpp"
#include <nitro/gx.h>
#include <nitro/os.h>

const char *gLanguageSuffixes[] = {NULL, "F", "G", "I", "S", "D", "V", "J"};
#include "System/FrameTask.hpp"
#include "Graphics/SpriteManager.hpp"
#include "System/InputManager.hpp"
#include "System/TouchManager.hpp"
#include "Text/TextManager.hpp"
#include "System/SoundManager.hpp"
#include "System/WirelessManager.hpp"
class MicManager {
public:
    /* 00 */ PAD(0x00, 0x20);
    /* 20 */ u8 mActive;
    /* 21 */ PAD(0x21, 0x28);
    MicManager() {
        mActive = 0;
    }
    ~MicManager() {}
    static MicManager &Get() {
        static MicManager instance;
        return instance;
    }
    void Init();
    void ResetTimeAndEvents();
};

#include "Scene/SceneManager.hpp"
class SceneRunner : public SceneBase {
public:
    /* 0c */ s32 mOverlay;
    /* 10 */ s16 mNextScene;
    /* 12 */ u8 mOverlayState;
    /* 13 */

    SceneRunner();
    virtual ~SceneRunner() {}
    virtual void Update();
    static SceneRunner &Get() {
        static SceneRunner instance;
        return instance;
    }
};

#include "Graphics/Camera.hpp"
#include "System/SaveManager.hpp"
#include "System/GameSystem.hpp"
extern "C" {
void OS_Init(void);
void OS_ResetSystem(u32 parameter);
void OS_InitThread(void);
void GX_Init(void);
void func_02001b34(void);
void FS_Init(u32 dma);
void CARD_Init(void);
void OS_InitTick(void);
void OS_InitAlarm(void);
extern "C" void RTC_Init(void);
void GX_DispOn(void);
void OS_SetIrqFunction(u32 mask, void (*func)(void));
void OS_EnableIrqMask(u32 mask);
int PM_GetBackLight(void *a, void *b);
u32 FS_TryLoadTable(void *mem, u32 size);
int CARD_IsPulledOut(void);
void CARD_TerminateForPulledOut(void);
int PM_SetBackLight(u32 a, u32 b);
void PM_GoSleepMode(u32 a, u32 b, u32 c);
}
void *InitGameHeap(u32 reserve);
void InitFileSystem(void);
void SeedRandomFromTick(void);
void ClearGameData(void);
void ResetSaveData(void);
void InitIdentityMatrices(void);
void UpdateAsyncLoad(void);
void UpdateUploadQueue(void);
void ClearFrameCallbacks(void);
extern u32 GXi_DmaId;
extern "C" void GXx_SetMasterBrightness_(vu16 *reg, int value);
void UpdateFrame();
void CallHBlankHooks();
void RemoveHBlankHook(void (*callback)());
void SetFrameInterval(u8 frames);

// Keys that, all down (IsDown) for three passes of Run, reset the system (OS_ResetSystem(1)): when
// WirelessManager::mState is non-zero, after Run waits for it to reach 0; when it is 0, only if no save is running
// (SaveManager::mBusy == 0), otherwise the count restarts.
#define RESET_KEYS 0x30c

const char *GameSystem::GetLanguageSuffix() {
    return gLanguageSuffixes[gGameData.mLanguage];
}

inline FrameTask::~FrameTask() {}
inline InputManager::~InputManager() {}
inline TouchManager::~TouchManager() {}
inline TextManager::~TextManager() {}
inline SoundManager::~SoundManager() {}
inline CameraManager::~CameraManager() {}
inline SaveManager::~SaveManager() {}

void GameSystem::Init() {
    u32 heap;
    OS_Init();
    OS_InitThread();
    GXi_DmaId = 3;
    GX_Init();
    func_02001b34();
    FS_Init(-1);
    CARD_Init();
    OS_InitTick();
    OS_InitAlarm();
    RTC_Init();
    reg_GX_POWCNT = (u16) ((reg_GX_POWCNT & ~0x20e) | 0xe | 0x200);
    GXx_SetMasterBrightness_((vu16 *) 0x400006c, 0x10);
    GXx_SetMasterBrightness_((vu16 *) 0x400106c, 0x10);
    GX_DispOn();
    reg_GXS_DB_DISPCNT |= 0x10000;
    ClearFrameCallbacks();
    OS_SetIrqFunction(1, UpdateFrame);
    RemoveHBlankHook(NULL);
    OS_SetIrqFunction(2, CallHBlankHooks);
    OS_EnableIrqMask(0x40003);
    GX_VBlankIntr(TRUE);
    GX_HBlankIntr(TRUE);
    u16 prev = *(vu16 *) 0x4000208;
    *(vu16 *) 0x4000208 = 1;
    while (PM_GetBackLight(this, &mBackLight1) == 1) {
    }
    heap = FS_TryLoadTable(0, 0);
    FS_TryLoadTable(InitGameHeap(heap), heap);
    FrameTask::Get().Init();
    InitFileSystem();
    SpriteManager::Get().Init();
    InputManager::Get().Init();
    TouchManager::Get().InitPanel();
    TextManager::Get().InitFont();
    SoundManager::Get().Init();
    WirelessManager::Get().Init();
    MicManager::Get().Init();
    FrameTask::Get().OpenHandles();
    mInputEnabled = 1;
    mResetHoldFrames = 0;
    mWirelessWaitFrames = 0;
    SeedRandomFromTick();
    SceneManager &manager = SceneManager::Get();
    SceneContext *context = (SceneContext *) manager.Init(&SceneRunner::Get());
    SceneRunner::Get().mContext = context;
    ClearGameData();
    ResetSaveData();
    SpriteManager::Get().SetupMode(0, 1);
    reg_GX_DISPCNT &= ~0x38000000;
    reg_GX_DISPCNT &= ~0x7000000;
    reg_GX_DISPCNT = (reg_GX_DISPCNT & 0xffcfffef) | 0x10 | 0x100000;
    reg_GXS_DB_DISPCNT = (reg_GXS_DB_DISPCNT & 0xffcfffef) | 0x200010;
    reg_G2_BG0CNT = (u16) (reg_G2_BG0CNT & ~0x40);
    reg_G2_BG1CNT = (u16) (reg_G2_BG1CNT & ~0x40);
    reg_G2_BG2CNT = (u16) (reg_G2_BG2CNT & ~0x40);
    reg_G2_BG3CNT = (u16) (reg_G2_BG3CNT & ~0x40);
    reg_G2S_DB_BG0CNT = (u16) (reg_G2S_DB_BG0CNT & ~0x40);
    reg_G2S_DB_BG1CNT = (u16) (reg_G2S_DB_BG1CNT & ~0x40);
    reg_G2S_DB_BG2CNT = (u16) (reg_G2S_DB_BG2CNT & ~0x40);
    reg_G2S_DB_BG3CNT = (u16) (reg_G2S_DB_BG3CNT & ~0x40);
    CameraManager::Get().Reset();
    InitIdentityMatrices();
    mFrameInterval = 1;
    mMinInterval = 1;
    mMaxInterval = 1;
    SaveManager::Get().Init();
    mHalted = 0;
}

static inline u8 IsAtLeast3(const u8 *value) {
    return (*value >= 3) & 1;
}

void GameSystem::Run() {
    u64 prev;
    u32 elapsed = 0;
    mFrame = 0;
    for (;;) {
        if (gSaveData[0].mPlayFrames < 0xcdfe5c4) {
            gSaveData[0].mPlayFrames++;
        }
        mFrameInterval = elapsed / 16000 + 1;
        if (mFrameInterval < mMinInterval) {
            mFrameInterval = mMinInterval;
        }
        if (mFrameInterval > mMaxInterval) {
            mFrameInterval = mMaxInterval;
        }
        SetFrameInterval(mFrameInterval);
        mExtraFrames = 0;
        if (mFrameInterval > 1) {
            CameraManager::Get().UpdateProjection();
            CameraManager::Get().ResetBaseTransform();
            CameraManager::Get().mModelsVisible = 0;
            do {
                InputManager::Get().Update(mInputEnabled);
                TouchManager::Get().Update(mInputEnabled);
                FrameTask::Get().Update();
                SoundManager::Get().Update();
                SceneManager::Get().Update();
                mFrame++;
                InputManager::Get();
                SpriteManager::Get().Screen(0).ResetOam();
                SpriteManager::Get().Screen(1).ResetOam();
                mExtraFrames++;
            } while (mExtraFrames < mFrameInterval - 1);
        }
        InputManager::Get().Update(mInputEnabled);
        TouchManager::Get().Update(mInputEnabled);
        FrameTask::Get().Update();
        SoundManager::Get().Update();
        CameraManager::Get().mModelsVisible = 1;
        CameraManager::Get().UpdateProjection();
        CameraManager::Get().ResetBaseTransform();
        SceneManager::Get().Update();
        mFrame++;
        InputManager::Get();
        if (IsAtLeast3(&mResetHoldFrames)) {
            if (WirelessManager::Get().mState != 0) {
                while (WirelessManager::Get().mState != 0) {
                    if (WirelessManager::Get().mState != 8) {
                        WirelessManager::Get().Stop();
                    }
                    FrameTask::Get().WaitFrame();
                    WirelessManager::Get().Update();
                }
                GXx_SetMasterBrightness_((vu16 *) 0x400006c, -16);
                GXx_SetMasterBrightness_((vu16 *) 0x400106c, -16);
                OS_ResetSystem(1);
            } else {
                if (SaveManager::Get().mBusy != 0) {
                    mResetHoldFrames = 0;
                } else {
                    GXx_SetMasterBrightness_((vu16 *) 0x400006c, -16);
                    GXx_SetMasterBrightness_((vu16 *) 0x400106c, -16);
                    OS_ResetSystem(1);
                }
            }
        } else {
            if (InputManager::Get().IsDown(RESET_KEYS) == RESET_KEYS) {
                mResetHoldFrames++;
                if (mResetHoldFrames > 3) {
                    mResetHoldFrames = 3;
                }
            } else {
                mResetHoldFrames = 0;
            }
        }
        CheckSleepAndCardPull();
        UpdateAsyncLoad();
        UpdateUploadQueue();
        SpriteManager::Get().EndFrame();
        u64 tick = OS_GetTick();
        FrameTask::Get().WaitFrame();
        elapsed = (u32) ((tick - prev) * 64000 / 33514);
        prev = OS_GetTick();
        WirelessManager::Get().Update();
        mWirelessWaitFrames = 0;
        if (IsWirelessMode((const u8 *) &WirelessManager::Get().mState)) {
            while (WirelessManager::Get().mHasNewRecvBlocks == 0) {
                mWirelessWaitFrames++;
                FrameTask::Get().WaitFrame();
                WirelessManager::Get().Update();
                if (!IsWirelessMode((const u8 *) &WirelessManager::Get().mState)) {
                    break;
                }
            }
        }
        if (mHalted != 0) {
            for (;;) {
                CheckSleepAndCardPull();
                FrameTask::Get().WaitFrame();
                WirelessManager::Get().Update();
                SoundManager::Get().Update();
            }
        }
    }
}

void GameSystem::CheckSleepAndCardPull() {
    if ((*(vu16 *) 0x27fffa8 & 0x8000) >> 15) {
        MicManager::Get().ResetTimeAndEvents();
        if (SaveManager::Get().mBusy != 0) {
            if (mInputEnabled != 0) {
                while (PM_SetBackLight(2, 0) != 0) {
                }
                mInputEnabled = 0;
            }
        } else {
            if (WirelessManager::Get().mState != 0) {
                if (mInputEnabled != 0) {
                    while (PM_SetBackLight(2, 0) != 0) {
                    }
                    mInputEnabled = 0;
                }
            } else {
                PM_GoSleepMode(0xc, 0, 0);
                MicManager::Get().ResetTimeAndEvents();
            }
        }
    } else if (mInputEnabled == 0) {
        while (PM_SetBackLight(0, mBackLight0) != 0) {
        }
        while (PM_SetBackLight(1, mBackLight1) != 0) {
        }
        MicManager::Get().ResetTimeAndEvents();
        mInputEnabled = 1;
    }
    if (CARD_IsPulledOut() != 0) {
        CARD_TerminateForPulledOut();
    }
    if (mInputEnabled == 0) {
        MicManager::Get().ResetTimeAndEvents();
    }
}

GameSystem::~GameSystem() {}

extern "C" void NNS_G3dGeSetBuffer(void *buffer);
extern void *data_020baf00;

void main() {
    u8 buffer[0x304];
    u8 state[0x188];
    GameSystem::Get().Init();
    NNS_G3dGeSetBuffer(buffer);
    data_020baf00 = state;
    GameSystem::Get().Run();
}

void NullScene::Update() {}
