#include "Battle/BattleBase.hpp"
#include "Battle/BattleCharaAct.hpp"

#include "Game/Random.hpp"
#include "Game/GameData.hpp"
#include "Battle/BattleCardSpec.hpp"
#include "Battle/BattleCommandPage.hpp"
#include "Graphics/CellAnimation.hpp"
#include "Graphics/Display.hpp"
#include "System/SoundManager.hpp"
#include "System/InputManager.hpp"
#include "Graphics/SpriteManager.hpp"
#include "System/TouchManager.hpp"
#include "Game/MainFunctions.hpp"
#include "Graphics/AntennaIndicator.hpp"
#include <nitro/fx.h>
#include <nitro/gx.h>
#include "Battle/BattleUtil.hpp"
#include "System/WirelessManager.hpp"

extern const u8 gSideY;
extern const u8 gLargeCardTouchHeight;
extern const u8 gLargeCardTouchWidth;
extern const u8 gSmallCardTouchY;
extern const s16 gLargeCardTouchX;
extern const u8 gSmallCardX[];
extern const s16 gLargeCardTouchY[];

BOOL UpdateCameraPath(BattleField3D *field);

// Functions of other battle files.
void FreeAuras(BattleField3D *obj);
void ClearConfrontOverlayState(BattleConfrontOverlay *obj);
void SetSlot6cFlag(BattlePlayer *player, u8 a, int b);
void StartHudCardSequence(BattleHud *obj, u8 a, u8 b);
u8 IsHudSequenceRunning(BattleHud *obj);
BOOL SetMessageTypeAndCheckAll(BattlePlayerList *list, u32 id);
void StartAbilitiesSlide(BattleConfrontOverlay *obj);
void ShowModels(BattleField3D *obj);
BOOL MoveToEndThenCreateAuras(BattleField3D *obj);
BOOL MoveModelsThenHideOne(BattleField3D *obj);
void SetHudSequence(BattleHud *obj, u32 sequence);
void ShowHudBattleEnd(BattleHud *obj);
void MovePlayerAnimX(BattleHud *obj);
extern const u8 gHalfPushPercent;
extern const u8 gFullPushPercent;
struct BattleRow {
    s32 mRates[6];
};
extern const BattleRow gAttributeRates[6] = {
    {{0x1333, 0xccd, 0x1000, 0x1000, 0x1000, 0x1000}}, {{0xccd, 0x1333, 0x1000, 0x1000, 0x1000, 0x1000}},
    {{0x1000, 0x1000, 0xccd, 0x1000, 0x1000, 0x1333}}, {{0x1000, 0x1000, 0x1333, 0x1000, 0x1000, 0xccd}},
    {{0x1000, 0x1000, 0x1000, 0x1333, 0xccd, 0x1000}}, {{0x1000, 0x1000, 0x1000, 0xccd, 0x1333, 0x1000}},
};
extern const BattleParam gBattleParams[6] = {
    {0, 90, 300, 0xc, 1, 1, 5, 1}, {1, 90, 600, 0x6a, 0, 1, 5, 0}, {2, 10, 600, 0x6a, 0, 2, 5, 2},
    {3, 90, 480, 0xc, 1, 1, 5, 1}, {4, 90, 600, 0x8, 1, 1, 5, 1},  {5, 90, 600, 0xcd, 10, 1, 15, 30},
};
void ApplyNetMessages(BattleBase *scene);
void WriteNetMessage(BattleBase *scene, u16 *a, u16 *b, u16 *c, u8 flag);

void CloseHud(void *);
extern const s8 gRemovedBonusPaletteBase[];
extern const s8 gEntryNumberPaletteBase[];
extern const s16 gEntryNumberX[2] = {8, 184};

BattleBase::BattleBase() : IBattle(), SceneBase(0x3e8, 0) {
    mState = 0;
    mStep = 0;
    mLocalSide = 0;
    mSidePlayerValue = 0;
    mMultiplierIndex = -1;
    mMode = 0;
    mElapsedFrames = 0;
    mBattleEnded = 0;
    mTouched = 0;
    mFlashEnabled = 0;
    mSpectatorTouchSide = 2;
    mSpectatorTouchTimer = 0;
    mSpectatorHoldFrames = 0;
    mTouchValueFrames = 0;
    mTouchObjectFrames = 0;
    mFlashBrightness = 0;
    mFlashFalling = 0;
    mRateFloorSide = 2;
    mWaitFrames = 0;
    mBattleData = 0;
    mField3D = 0;
    mHud = 0;
    mConfrontOverlay = 0;
    mReturnState = 0;
    mCardStep = 0;
    mCardSide = 0;
    mCardKind = 0;
    mPrevCardKind = 0xff;
    mBlendAlpha = 0;
    mReturnPending = 0;
    mBothSides = 0;
    mForceBothSidesCard = 0;
    mSkipDraw = 0;
    mSlideDoneSoundPending = 0;
    mHasJudgeCard = 0;
    mLargeCardPressesRemaining = 0;
    mCardId = 0;
    mCommandPage = 0;
    mCardSpec = 0;
    mSlots[0] = mSlots[1] = mSlots[2] = mSlots[3] = 0;
    mSide0FirstPlayer = mSide0SecondPlayer = -1;
    mSide1FirstPlayer = mSide1SecondPlayer = -1;
    mSidePushBoost[0] = mSidePushBoost[1] = 0;
    mHelpers[0] = mHelpers[1] = 0;
    if (gGameData.mFieldId != 0 && gGameData.mFieldId != 7) {
        mMultiplierIndex = gGameData.mFieldId - 1;
    }
}

BattleBase::~BattleBase() {
    if (mField3D) {
        delete mField3D;
    }
    mConfrontOverlay->mState = 4;
    CloseHud(mHud);
    if (mSlots[3]) {
        delete mSlots[3];
    }
    if (mSlots[2]) {
        delete mSlots[2];
    }
    if (mSlots[1]) {
        delete mSlots[1];
    }
    if (mSlots[0]) {
        delete mSlots[0];
    }
    if (mHelpers[1]) {
        delete mHelpers[1];
    }
    if (mHelpers[0]) {
        delete mHelpers[0];
    }
}

void BattleBase::Init(BattleData *data, u32 mode) {
    mBattleData = data;
    mParam = (BattleParam *) &gBattleParams[mode];
    mMode = mode;
    BattlePlayerList *list = gGameData.mBattlePlayers;
    u8 sel = list->mLocalPlayer;
    BattleEntry *entries = data->mEntries;
    u8 first = entries[0].mPlayer;
    if (sel == first) {
        mLocalSide = 0;
    } else if (sel == entries[1].mPlayer) {
        mLocalSide = 1;
    } else {
        if (gGameData.mHasPartners != 0) {
            if (sel == list->mPlayers[first]->mPartner) {
                mLocalSide = 3;
                if (gGameData.mScriptMode != 0) {
                    mRateFloorSide = 0;
                }
            } else {
                mLocalSide = 4;
                if (gGameData.mScriptMode != 0) {
                    mRateFloorSide = 1;
                }
            }
        } else {
            mLocalSide = 2;
        }
        mMode = BATTLE_MODE_SPECTATOR;
    }
    if (gGameData.mPlayerCount == 3) {
        mSidePlayerValue = 30;
    } else if (gGameData.mPlayerCount == 4) {
        mSidePlayerValue = 15;
    }
    u8 order[2] = {0, 0};
    u8 count = 0;
    u8 i = 0;
    do {
        if (gGameData.mBattlePlayers->mPlayers[i]->IsCpu()) {
            BattleSlot *slot = new BattleSlot(data, i, mode, gGameData.mBattlePlayers->mPlayers[i]->mCharacterId,
                                              entries[0].mPlayer, entries[1].mPlayer, mParam, mSidePlayerValue);
            mSlots[i] = slot;
            if (slot->mRole == 2 || slot->mRole == 3) {
                order[count++] = i;
            }
        }
        i++;
    } while (i < gGameData.mPlayerCount);
    if (gGameData.mAutoCardPick) {
        u8 j = 0;
        do {
            u8 nib = entries[j].mPlayer;
            if (!gGameData.mBattlePlayers->mPlayers[nib]->IsCpu()) {
                mHelpers[j] = new BattleSideHelper(j, gGameData.mBattlePlayers->mPlayers[nib]->mCharacterId, entries);
            }
            j++;
        } while (j < 2);
    }
    if (count == 2 && (mode == BATTLE_MODE_CONFRONT_BG01 || mode == BATTLE_MODE_CONFRONT_BG04)) {
        mSlots[order[0]]->mFlags |= 4;
        mSlots[order[1]]->mFlags |= 4;
    }
    Init(data, mode); // virtual call: the derived screen's Init (Confront03, ConfrontBg01/02/04/05/06), not this body
    mHud = new BattleHud(data, mParam, mLocalSide, (s8 *) &mSide0FirstPlayer);
    mConfrontOverlay = new BattleConfrontOverlay(data, mLocalSide);
    mField3D = new BattleField3D(data, 0);
    if (gGameData.mAntenna) {
        gGameData.mAntenna->SetupLayout(0xb);
    }
}

void BattleBase::Update() {
    BattleEntry *entries = mBattleData->Entries();
    switch (mState) {
        case 0:
            SpriteManager::Get().StartFade(FADE_MODE_TO_ZERO);
            mState++;
        case 1:
            if (UpdateCameraPath(mField3D)) {
                mState++;
            }
            break;
        case 2:
            if (mConfrontOverlay->UpdateCircleAndSidesMove()) {
                mState++;
            }
            break;
        case 3: {
            s8 i = 1;
            BOOL found = 0;
            do {
                u32 v = 0xff;
                if (entries[i].mCardId != 0) {
                    v = GetCardInfo(entries[i].mCardId, 3);
                }
                if (v == 5) {
                    mCardSide = i;
                    found = 1;
                    break;
                }
                i--;
            } while (i >= 0);
            if (found) {
                mReturnPending = 1;
                mReturnState = 5;
                mState = 8;
                SetHudSequence(mHud, HUD_SEQUENCE_NONE);
            } else {
                mState++;
            }
            break;
        }
        case 4: {
            s8 i = 1;
            BOOL found = 0;
            do {
                if (entries[i].mCardId != 0) {
                    u8 idx = i;
                    if (GetCounteredCardKind(idx, entries) == 5) {
                        mCardSide = idx;
                        found = 1;
                        break;
                    }
                }
                i--;
            } while (i >= 0);
            if (found) {
                mReturnPending = 1;
                mReturnState = 5;
                mState = 8;
                SetHudSequence(mHud, HUD_SEQUENCE_NONE);
            } else {
                SetHudSequence(mHud, HUD_SEQUENCE_BAR_FILL_COUNTDOWN);
                mState++;
            }
            break;
        }
        case 5: {
            s8 i = 1;
            BOOL found = 0;
            do {
                u16 card = entries[i].mCardId;
                if (card >= 0x8e && card <= 0x91) {
                    mCardSide = i;
                    found = 1;
                    break;
                }
                i--;
            } while (i >= 0);
            if (found) {
                mUnk_54 |= 0x20;
                mState = 8;
                SetHudSequence(mHud, HUD_SEQUENCE_NONE);
            } else {
                SetHudSequence(mHud, HUD_SEQUENCE_BAR_FILL_COUNTDOWN);
                mState++;
            }
            break;
        }
        case 6:
            if (BattleBase::UpdateIntro()) {
                u8 i = 0;
                do {
                    if (entries[i].mKind3CardRemoved) {
                        mSidePushBoost[i] = 1;
                        mHud->StartPushBoostAnim(i);
                    }
                    i++;
                } while (i < 2);
                UpdateIntro();
                mState++;
            }
            break;
        case 7:
            if (!CheckBattleEnd()) {
                UpdateEmblems();
                UpdatePush();
            } else {
                mSide0FirstPlayer = mSide0SecondPlayer = -1;
                mSide1FirstPlayer = mSide1SecondPlayer = -1;
                mState = 14;
            }
            break;
        case 8:
            mCardStep = 0;
            mState++;
        case 9:
            if (UpdateCardSequence()) {
                if (mCardKind == 2 || mHasJudgeCard == 1) {
                    mState = 12;
                } else {
                    if (mReturnPending) {
                        mField3D = new BattleField3D(mBattleData, 2);
                    } else {
                        mField3D = new BattleField3D(mBattleData, 1);
                        SoundManager::Get().StartSeqArc(0x24);
                    }
                    switch (mCardKind) {
                        case 0:
                            SoundManager::Get().StartSeqArc(0x2f);
                            SetSeqArcPitch(&SoundManager::Get(), 0x400);
                            if (mHud->mPushPercent == 0x32) {
                                SetHudSequence(mHud, HUD_SEQUENCE_COUNTDOWN);
                                mCardKind = 4;
                            } else {
                                SetHudSequence(mHud, HUD_SEQUENCE_SWAP);
                            }
                            StartAbilitiesSlide(mConfrontOverlay);
                            break;
                        case 1:
                            if ((mCardSide == 0 && mLocalSide == 1) || (mCardSide == 1 && mLocalSide == 0)) {
                                mHud->OpenLargeCard(mCardId);
                                mLargeCardPressesRemaining = 10;
                            } else {
                                u8 j = 0;
                                do {
                                    if (gGameData.mBattlePlayers->mPlayers[j]->IsCpu()) {
                                        mSlots[j]->StartCardDelay(mCardSide);
                                    }
                                    j++;
                                } while (j < gGameData.mPlayerCount);
                            }
                            SetBlocksOpponentCard(mBattleData, mCardSide, 1);
                            SetHudSequence(mHud, HUD_SEQUENCE_COUNTDOWN);
                            StartAbilitiesSlide(mConfrontOverlay);
                            break;
                        case 3:
                            mSidePushBoost[mCardSide] = 1;
                            mHud->StartPushBoostAnim(mCardSide);
                            SetHudSequence(mHud, HUD_SEQUENCE_COUNTDOWN);
                            StartAbilitiesSlide(mConfrontOverlay);
                            break;
                        case 4:
                            if (!mReturnPending) {
                                SetHudSequence(mHud, HUD_SEQUENCE_COUNTDOWN);
                                StartAbilitiesSlide(mConfrontOverlay);
                            }
                            break;
                    }
                    mState++;
                }
            }
            break;
        case 10:
            if (SetMessageTypeAndCheckAll(gGameData.mBattlePlayers, 0xf)) {
                SpriteManager::Get().StartFade(FADE_MODE_TO_ZERO);
                mState++;
            }
            break;
        case 11:
            if (!SpriteManager::Get().IsFading()) {
                UpdateCardSequenceReturn();
            }
            break;
        case 12:
            if (SetMessageTypeAndCheckAll(gGameData.mBattlePlayers, 0xf)) {
                SoundManager::Get().StartSeqArc(0x32);
                SpriteManager::Get().StartFade(FADE_MODE_UP);
                mState++;
            }
            break;
        case 13:
            if (!SpriteManager::Get().IsFading()) {
                RequestScene(1);
                mFinished = 1;
            }
            break;
        case 14:
            UpdateOutro();
            if (BattleBase::UpdateOutro()) {
                RequestScene(1);
                mFinished = 1;
            }
            break;
    }
    if (mFlashEnabled) {
        if (UpdateFlash()) {
            mFlashEnabled = 0;
        }
    }
    if (!mSkipDraw) {
        Draw();
    }
    if (mField3D) {
        mField3D->Draw(mHud->mPushPercent);
    }
}

void BattleBase::InitMainScreen() {
    SpriteManager::Get().SetupMode(0, 7);
    GX_SetGraphicsMode(1, 0, 1);
    G2_SetBG0Priority(2);
    G2_SetBG1Priority(2);
    G2_SetBG2Priority(2);
    G2_SetBG3Priority(2);
}

void BattleBase::InitSubScreen() {
    mBlendAlpha = 7;
    G2S_SetBG2Priority(0);
    G2S_SetBlendAlpha(4, 0x1b, 0, mBlendAlpha);
}

BOOL BattleBase::RaiseBlendAlpha() {
    u8 ev = ++mBlendAlpha;
    if (ev >= 0x1f) {
        mBlendAlpha = 0x1f;
        return 1;
    }
    G2S_SetBlendAlpha(4, 0x1b, 0, ev);
    return 0;
}

void BattleBase::SetupCardSequence() {
    BattleEntry *entries = mBattleData->mEntries;
    mCardId = entries[mCardSide].mCardId;
    mCardKind = GetCardInfo(entries[mCardSide].mCardId, 3);
    mWaitFrames = 0;
    SetSlot6cFlag(gGameData.mBattlePlayers->mPlayers[entries[mCardSide].mPlayer], entries[mCardSide].mSlot6cIndex, 2);
    BattleBase::InitSubScreen();
    mSkipDraw = 1;
    if (!mReturnPending) {
        mHud->mFlags &= ~0x10;
    }
    StartHudCardSequence(mHud, mCardSide, mCardKind);
    ClearConfrontOverlayState(mConfrontOverlay);
    mSide0SecondPlayer = -1;
    mSide0FirstPlayer = mSide0SecondPlayer;
    mSide1SecondPlayer = -1;
    mSide1FirstPlayer = mSide1SecondPlayer;
    if (entries[0].mCardId == 0x8d && entries[1].mCardId == 0x8d) {
        mForceBothSidesCard = 1;
    }
    if (entries[0].mCardId == 0x8c || entries[1].mCardId == 0x8c) {
        mForceBothSidesCard = 1;
    }
}

static inline Camera *GetCam() {
    return gGameData.mBattlePlayers->mCamera;
}
BOOL BattleBase::UpdateCardSequence() {
    BattleEntry *entries = mBattleData->mEntries;
    switch (mCardStep) {
        case 0:
            SoundManager::Get().StopSeqArcPlayerSounds(1);
            SoundManager::Get().StartSeqArc(0x30);
            SpriteManager::Get().StartFade(FADE_MODE_UP);
            mCardStep++;
        case 1:
            if (SpriteManager::Get().IsFading()) {
                break;
            }
            if (mField3D) {
                delete mField3D;
            }
            mField3D = 0;
            SetupCardSequence();
            mCardStep++;
            break;
        case 2:
            if (SetMessageTypeAndCheckAll(gGameData.mBattlePlayers, 0xf)) {
                InitMainScreen();
                new BattleCharaAct(GetCam(), entries[mCardSide].mPlayer, 6, (GetCardNumber(mCardId) - 0x190) / 100, 0);
                mCardStep++;
            }
            break;
        case 3:
            if (mContext->mRequest != 0) {
                mContext->mRequest = 0;
                SpriteManager::Get().ResetSlots();
                mHud->mSmallCardStatus[mCardSide] = 0xff;
                mCardStep++;
            }
            break;
        case 4:
            mHud->StartAbilitySlideIn(mCardSide);
            mCommandPage = (u32) new BattleCommandPage(mCardId, -1);
            mCardStep++;
            break;
        case 5:
            if (mSlideDoneSoundPending) {
                if (mHud->IsAbilitySlideDone()) {
                    mSlideDoneSoundPending = 0;
                    SoundManager::Get().StartSeqArc(0x33);
                }
            }
            mWaitFrames++;
            if (mWaitFrames > 0xf0) {
                mWaitFrames = 0;
                CloseCommandPage((BattleCommandPage *) mCommandPage, 1);
                mCardStep = 6;
                if (mHasJudgeCard && mCardKind == 4 && IsSide0JudgeCardNext((int) this, mCardSide, entries)) {
                    mCardStep = 7;
                } else if (!mBothSides && mReturnPending && IsSide0Kind5CardNext((int) this, mCardSide, entries)) {
                    mCardStep = 8;
                } else if (!mBothSides && mReturnPending && IsSide0Kind5CounterNext((int) this, mCardSide, entries)) {
                    mSlideDoneSoundPending = 1;
                    mCardStep = 8;
                } else if (mCardKind != 4 && DoesOtherCardCounter((int) this, mCardSide, mCardKind, entries)) {
                    mCardStep = 9;
                }
                if (mCardStep != 6) {
                    SoundManager::Get().StartSeqArc(0x30);
                    CloseCommandPage((BattleCommandPage *) mCommandPage, 2);
                }
            }
            break;
        case 6:
            if (mContext->mRequest != 0) {
                mContext->mRequest = 0;
                if (mCardKind == 4) {
                    if (mHasJudgeCard) {
                        if (entries[0].mGp == entries[1].mGp) {
                            u8 idx = MATH_Rand32(&gRandom, 2);
                            BattleData *d = mBattleData;
                            d->mEntries[idx].mWon = 1;
                            d->mEntries[idx].mPushedToEnd = 0;
                        } else if (entries[0].mGp > entries[1].mGp) {
                            BattleData *d = mBattleData;
                            d->mEntries[0].mWon = 1;
                            d->mEntries[0].mPushedToEnd = 0;
                        } else {
                            BattleData *d = mBattleData;
                            d->mEntries[1].mWon = 1;
                            d->mEntries[1].mPushedToEnd = 0;
                        }
                        mCardStep = 0x12;
                    } else if (mReturnPending) {
                        mCardStep = 0xe;
                    } else {
                        mHud->StartAbilitySlideAcross(mCardSide);
                        mCardStep = 0x12;
                    }
                } else if (mReturnPending) {
                    mCardStep = 0xe;
                } else {
                    int k = GetNextBattleRequest((int) this, mCardSide, entries);
                    if (k) {
                        mBattleData->SetNextBattleRequest(k, mCardSide);
                    }
                    switch (mCardKind) {
                        case 0:
                            mCardStep = 0xb;
                            break;
                        case 1:
                        case 2:
                        case 3:
                            mHud->StartAbilitySlideOut(mCardSide);
                            mCardStep = 0x12;
                            break;
                    }
                }
                mBattleData->RemoveCard(mCardSide, mCardKind);
            }
            break;
        case 7:
            if (mContext->mRequest != 0) {
                mContext->mRequest = 0;
                mCardStep = 10;
                mBattleData->RemoveCard(mCardSide, mCardKind);
            }
            break;
        case 8:
            if (mContext->mRequest != 0) {
                mContext->mRequest = 0;
                mBothSides = 1;
                mCardStep = 10;
                mBattleData->RemoveCard(mCardSide, mCardKind);
            }
            break;
        case 9:
            if (mContext->mRequest != 0) {
                mContext->mRequest = 0;
                mSlideDoneSoundPending = 1;
                mCardStep = 10;
                if (mCardKind == 3) {
                    mCardKind = 4;
                }
                mBattleData->RemoveCard(mCardSide, mCardKind);
            }
            break;
        case 11: {
            InitMainScreen();
            u8 side = mCardSide;
            mCardSpec =
                (u32) new BattleCardSpec(0xb, entries[(u8) (side ^ 1)].mBakuganId, entries[(u8) (side ^ 1)].mAttribute,
                                         entries[(u8) (side ^ 1)].mCharacterId == 0x15 ? 1 : 0);
            mContext->mRequest = 0;
            mWaitFrames = 0x40;
            mCardStep++;
            break;
        }
        case 12:
            mWaitFrames++;
            if (mWaitFrames > 0xa0) {
                mWaitFrames = 0;
                BattleCardSpec *spec = (BattleCardSpec *) mCardSpec;
                spec->mSyncOnClose = 0;
                CloseCardModel(spec->mCardModel);
                mCardStep++;
            }
            break;
        case 13:
            if (mContext->mRequest != 0) {
                mContext->mRequest = 0;
                SpriteManager::Get().ResetSlots();
                mHud->StartAbilitySlideOut(mCardSide);
                mCardStep = 0x12;
            }
            break;
        case 10:
            if (mHud->IsAbilitySlideDone()) {
                s32 other = mCardSide ^ 1;
                mCardSide = other;
                mCardId = entries[other & 0xff].mCardId;
                mPrevCardKind = mCardKind;
                mCardKind = GetCardInfo(entries[mCardSide].mCardId, 3);
                SetSlot6cFlag(gGameData.mBattlePlayers->mPlayers[entries[mCardSide].mPlayer],
                              entries[mCardSide].mSlot6cIndex, 2);
                mHud->mSmallCardStatus[mCardSide] = 0;
                mCardStep = 2;
            }
            break;
        case 14:
            InitMainScreen();
            if (mForceBothSidesCard) {
                mCardId = 0x8c;
            }
            switch (mCardId) {
                case 0x8c: {
                    u8 side = mCardSide;
                    if (mLocalSide >= 2) {
                        side = 0;
                    }
                    mCardSpec = (u32) new BattleCardSpec(0xc, entries[side].mBakuganId, entries[side].mAttribute,
                                                         entries[side].mCharacterId == 0x15 ? 1 : 0);
                    mBattleData->mEntries[0].mCardGpChange =
                        entries[0].mMarkerGpBonus + entries[0].mMarkerEffectGpBonus;
                    mBattleData->mEntries[1].mCardGpChange =
                        entries[1].mMarkerGpBonus + entries[1].mMarkerEffectGpBonus;
                    mBattleData->mEntries[0].mTargetGp = entries[0].mBaseGp;
                    mBattleData->mEntries[1].mTargetGp = entries[1].mBaseGp;
                    mBothSides = 1;
                    mBattleData->mCellAnims[4]->mFrameIndex = 1;
                    s8 v = gRemovedBonusPaletteBase[0];
                    mBattleData->mCellAnims[4]->mPaletteBase = v;
                    mBattleData->mCellAnims[3]->mPaletteBase = v;
                    break;
                }
                case 0x8d: {
                    mCardSide ^= 1;
                    mCardSpec =
                        (u32) new BattleCardSpec(0xc, entries[mCardSide].mBakuganId, entries[mCardSide].mAttribute,
                                                 entries[mCardSide].mCharacterId == 0x15 ? 1 : 0);
                    mBattleData->mEntries[mCardSide].mCardGpChange =
                        entries[mCardSide].mMarkerGpBonus + entries[mCardSide].mMarkerEffectGpBonus;
                    mBattleData->mEntries[mCardSide].mTargetGp = entries[mCardSide].mBaseGp;
                    s8 v = gRemovedBonusPaletteBase[0];
                    mBattleData->mCellAnims[4]->mFrameIndex = 1;
                    mBattleData->mCellAnims[4]->mPaletteBase = v;
                    mBattleData->mCellAnims[3]->mPaletteBase = v;
                    break;
                }
                default: {
                    if (mBothSides && mLocalSide != 1) {
                        mCardSide = 0;
                    }
                    mCardSpec =
                        (u32) new BattleCardSpec(5, entries[mCardSide].mBakuganId, entries[mCardSide].mAttribute,
                                                 entries[mCardSide].mCharacterId == 0x15 ? 1 : 0);
                    if (mBothSides) {
                        mBattleData->mEntries[0].mTargetGp = entries[0].mGp + entries[0].mCardGpChange;
                        mBattleData->mEntries[1].mTargetGp = entries[1].mGp + entries[1].mCardGpChange;
                    } else {
                        mBattleData->mEntries[mCardSide].mTargetGp =
                            entries[mCardSide].mGp + entries[mCardSide].mCardGpChange;
                    }
                    mBattleData->mCellAnims[4]->mFrameIndex = 0;
                    s8 v = gEntryNumberPaletteBase[0];
                    mBattleData->mCellAnims[4]->mPaletteBase = v;
                    mBattleData->mCellAnims[3]->mPaletteBase = v;
                    break;
                }
            }
            mContext->mRequest = 0;
            mWaitFrames = 0x40;
            mCardStep++;
            break;
        case 15:
            RaiseBlendAlpha();
            if (mBothSides) {
                mBattleData->DrawEntryNumber(0, 2, 8, 0x64, 0, 0, mWaitFrames, 0x40);
                mBattleData->DrawEntryNumber(1, 2, 0xb8, 0x64, 0, 0, mWaitFrames, 0x40);
            } else {
                mBattleData->DrawEntryNumber(mCardSide, 2, gEntryNumberX[mCardSide], 0x64, 0, 0, mWaitFrames, 0x40);
            }
            mWaitFrames--;
            if (mWaitFrames == 0) {
                mWaitFrames = 0;
                mCardStep++;
            }
            break;
        case 16: {
            u8 flag = 0;
            if (mBothSides) {
                if (mBattleData->UpdateBothGp()) {
                    flag = 1;
                }
                mHud->mDrawnValues[0] = (u32) entries[0].mGp;
                mHud->mDrawnValues[1] = (u32) entries[1].mGp;
                mBattleData->DrawEntryNumber(0, 2, 8, 0x64, 0, 1, 0, 0);
                mBattleData->DrawEntryNumber(1, 2, 0xb8, 0x64, 0, 1, 0, 0);
            } else {
                if (mBattleData->UpdateSideGp(mCardSide)) {
                    flag = 1;
                }
                mHud->mDrawnValues[mCardSide] = (u32) entries[mCardSide].mGp;
                mBattleData->DrawEntryNumber(mCardSide, 2, gEntryNumberX[mCardSide], 0x64, 0, 1, 0, 0);
            }
            if (flag) {
                if (mCardId == 0x8d) {
                    mCardSide ^= 1;
                }
                if (mPrevCardKind == 5 && mCardKind == 4) {
                    mHud->StartAbilitySlideAcross(mCardSide);
                } else if (mBothSides) {
                    mHud->StartAbilitySlideOut(0);
                    mHud->StartAbilitySlideOut(1);
                } else {
                    mHud->StartAbilitySlideOut(mCardSide);
                }
                BattleCardSpec *spec = (BattleCardSpec *) mCardSpec;
                spec->mSyncOnClose = 0;
                CloseCardModel(spec->mCardModel);
                mCardStep++;
            }
            break;
        }
        case 17:
            if (mContext->mRequest != 0) {
                mContext->mRequest = 0;
                SpriteManager::Get().ResetSlots();
                SpriteManager::Get().StartFade(FADE_MODE_DOWN);
                mCardStep = 0x12;
                mBattleData->mCellAnims[4]->mFrameIndex = 0;
                s8 v = gEntryNumberPaletteBase[0];
                mBattleData->mCellAnims[4]->mPaletteBase = v;
                mBattleData->mCellAnims[3]->mPaletteBase = v;
            }
            break;
        case 18:
            if (!mHud->IsAbilitySlideDone()) {
                break;
            }
            InitMainScreen();
            InitSubScreen();
            mSkipDraw = 0;
            mHud->mPushAnimPaused = 0;
            mHud->LoadCountdown();
            mConfrontOverlay->LoadCharactersAndPalettes();
            mCardStep++;
        case 19:
            return 1;
    }
    return 0;
}

void BattleBase::UpdateCardSequenceReturn() {
    BOOL done = 0;
    if (mReturnPending) {
        done = 1;
        mState = mReturnState;
    } else {
        switch (mCardKind) {
            case 0:
                if (!IsHudSequenceRunning(mHud)) {
                    mState = 7;
                    done = 1;
                }
                break;
            case 1:
            case 3:
            case 4:
                if (!IsHudSequenceRunning(mHud)) {
                    mState = 7;
                    done = 1;
                }
                break;
        }
    }
    if (done) {
        mHud->mCardFlags &= ~4;
        mReturnPending = 0;
    }
}

BOOL IsSide0Kind5CardNext(int battle, int mode, BattleEntry *entry) {
    if (mode != 1) {
        return 0;
    }
    BOOL result = 0;
    if (entry->mCardId != 0) {
        if (GetCardInfo(entry->mCardId, 3) == 5) {
            result = 1;
        }
    }
    return result;
}

BOOL IsSide0Kind5CounterNext(int battle, int mode, BattleEntry *entry) {
    if (mode != 1) {
        return 0;
    }
    BOOL result;
    if (entry->mCardId != 0) {
        result = 0;
        if (GetCounteredCardKind(result, entry) == 5) {
            result = 1;
        }
    } else {
        result = 0;
    }
    return result;
}

BOOL IsSide0JudgeCardNext(int battle, int mode, BattleEntry *entry) {
    if (mode != 1) {
        return 0;
    }
    if (entry->mCardId >= 0x8e && entry->mCardId <= 0x91) {
        return 1;
    }
    return 0;
}

BOOL DoesOtherCardCounter(int battle, u8 side, int cardKind, BattleEntry *entries) {
    u8 other = side ^ 1;
    if (entries[other].mCardId == 0) {
        return 0;
    }
    BOOL result = 0;
    int counteredKind = GetCounteredCardKind(other, entries);
    if (counteredKind != -1) {
        if (cardKind == counteredKind) {
            result = 1;
        }
    }
    return result;
}

int GetNextBattleRequest(int battle, int index, BattleEntry *entries) {
    int result = 0;
    if (GetCardInfo(entries[index].mCardId, 3) == 2) {
        switch (entries[index].mCardId) {
            case 0x78:
                result = 1;
                break;
            case 0x79:
                result = 2;
                break;
            case 0x7a:
                result = 3;
                break;
            case 0x7b:
                result = 4;
                break;
            case 0x7c:
                result = 5;
                break;
            case 0x7d:
                result = 6;
                break;
            case 0x7e:
                result = 7;
                break;
            case 0x7f:
                result = 8;
                break;
        }
    }
    return result;
}

void BattleBase::SetPenPosition(s16 a, s16 b) {
    BattleHud *p = mHud;
    p->mPenX = a;
    p->mPenY = b;
}

void BattleBase::SetTouched() {
    if (mTouched) {
        return;
    }
    mTouched = 1;
    mHud->mStateFlags |= 4;
}

extern "C" void GXx_SetMasterBrightness_(vu16 *reg, int value);

void BattleBase::SetTouchFramesToLimits() {
    mTouchObjectFrames = mParam->mTouchObjectFrameCount;
    mTouchValueFrames = mParam->mValueFrameCount;
}

BOOL BattleBase::CheckBattleEnd() {
    BattleHud *sub = mHud;
    u8 n = sub->mPushPercent;
    BOOL done = 0;
    mElapsedFrames++;
    if (mElapsedFrames >= mParam->mBattleFrameCount) {
        if (n == gHalfPushPercent) {
            u8 idx = MATH_Rand32(&gRandom, 2);
            BattleData *d = mBattleData;
            d->mEntries[idx].mWon = 1;
            d->mEntries[idx].mPushedToEnd = 0;
        } else if (n > gHalfPushPercent) {
            BattleData *data = mBattleData;
            data->mEntries[0].mWon = 1;
            data->mEntries[0].mPushedToEnd = 0;
        } else {
            BattleData *data = mBattleData;
            data->mEntries[1].mWon = 1;
            data->mEntries[1].mPushedToEnd = 0;
        }
        done = 1;
    } else if (n >= gFullPushPercent - 1) {
        BattleData *data = mBattleData;
        done = 1;
        data->mEntries[0].mWon = 1;
        data->mEntries[0].mPushedToEnd = 1;
        mHud->mFlags |= 0x20;
    } else if (n <= 1) {
        BattleData *data = mBattleData;
        done = 1;
        data->mEntries[1].mWon = 1;
        data->mEntries[1].mPushedToEnd = 1;
        mHud->mFlags |= 0x20;
    }
    if (done) {
        ShowHudBattleEnd(mHud);
        mBattleEnded = 1;
        StopSeqArc(&SoundManager::Get(), 0x24, 1);
    } else if (!mBattleEnded) {
        MovePlayerAnimX(mHud);
    }
    return done;
}

BOOL BattleBase::UpdateIntro() {
    BOOL done = 0;
    switch (mStep) {
        case 0:
            if (SetMessageTypeAndCheckAll(gGameData.mBattlePlayers, 0xf)) {
                StartAbilitiesSlide(mConfrontOverlay);
                SpriteManager::Get().StartFade(FADE_MODE_TO_ZERO);
                mStep++;
            }
            break;
        case 1:
            mWaitFrames++;
            if (mWaitFrames >= 0x3c) {
                mWaitFrames = 0;
                mStep++;
            }
            break;
        case 2:
            if (!IsHudSequenceRunning(mHud)) {
                ShowModels(mField3D);
                mStep++;
            }
            break;
        case 3:
            if (MoveToEndThenCreateAuras(mField3D)) {
                SoundManager::Get().StartSeqArc(0x23);
                SoundManager::Get().StartSeqArc(0x24);
                mFlashEnabled = 1;
                mHud->mFlags |= 0x80;
                mHud->mFlags |= 0x10;
                mStep++;
            }
            break;
        case 4:
            if (SetMessageTypeAndCheckAll(gGameData.mBattlePlayers, 0x10)) {
                mStep = 0;
                done = 1;
            }
            break;
    }
    return done;
}

BOOL BattleBase::UpdateOutro() {
    BOOL done = 0;
    switch (mStep) {
        case 0:
            SetHudSequence(mHud, HUD_SEQUENCE_BAR_SLIDE);
            mFlashEnabled = 1;
            mStep++;
            break;
        case 1:
            if (!IsHudSequenceRunning(mHud)) {
                if (MoveModelsThenHideOne(mField3D)) {
                    mWaitFrames = 0;
                    mStep++;
                }
            }
            break;
        case 2:
            mWaitFrames++;
            if (mWaitFrames >= 0x64) {
                mWaitFrames = 0;
                SpriteManager::Get().StartFade(FADE_MODE_DOWN);
                mStep++;
            }
            break;
        case 3:
            if (!SpriteManager::Get().IsFading()) {
                mStep++;
            }
            break;
        case 4:
            if (SetMessageTypeAndCheckAll(gGameData.mBattlePlayers, 0xf)) {
                done = 1;
            }
            break;
    }
    return done;
}

int BattleBase::UpdateLocalPlayer(u16 *a, u16 *b, u16 *c, u8 *flag) {
    BattlePlayerList *list = gGameData.mBattlePlayers;
    int result = -1;
    u8 side = list->mLocalPlayer;
    BattleEntry *entries = mBattleData->mEntries;
    if (mLocalSide <= 1) {
        if (mLargeCardPressesRemaining != 0) {
            if (TouchManager::Get().IsPressedIn(gLargeCardTouchX, gLargeCardTouchY[0], gLargeCardTouchWidth,
                                                gLargeCardTouchHeight)) {
                SoundManager::Get().StartSeqArc(0x31);
                mHud->mShakesRemaining = 5;
                mLargeCardPressesRemaining--;
                if (mLargeCardPressesRemaining == 0) {
                    u8 other = mLocalSide ^ 1;
                    WirelessManager::Get();
                    if (!IsWirelessMode(&gWirelessStateView.mState)) {
                        SetBlocksOpponentCard(mBattleData, other, 0);
                    } else {
                        *flag = other + 1;
                    }
                    mHud->CloseLargeCard();
                }
            }
        } else {
            if (gGameData.mAutoCardPick) {
                WirelessManager::Get();
                if (!IsWirelessMode(&gWirelessStateView.mState)) {
                    if (mHelpers[mLocalSide]->RollForCard(mLocalSide, mHud->mPushPercent)) {
                        c[mLocalSide] = 1;
                    }
                }
            } else if (entries[mLocalSide].mCardId != 0) {
                if (mHud->mSmallCardStatus[mLocalSide] == 1) {
                    if (GetCardInfo(entries[mLocalSide].mCardId, 3) != 4) {
                        if (TouchManager::Get().IsPressedIn(gSmallCardX[mLocalSide], gSmallCardTouchY, 0x10, 0x18) ||
                            InputManager::Get().IsPressed(0x300)) {
                            c[mLocalSide] = 1;
                        }
                    }
                }
            }
            if (c[mLocalSide] == 0) {
                u8 n = mHud->mPushPercent;
                u8 low = 0;
                if (mLocalSide == 0 && n < 0x32) {
                    low = 1;
                } else if (mLocalSide == 1 && (u8) (100 - n) < 0x32) {
                    low = 1;
                }
                u8 r = UpdateTouch(low);
                if (r) {
                    result = (s8) mLocalSide;
                    if (mLocalSide == 0) {
                        a[side] = r;
                    } else {
                        b[side] = r;
                    }
                }
            }
        }
    } else {
        u8 base = gSideY - 0x10;
        if (mSpectatorTouchSide == 2) {
            if (mLocalSide == 2 || mLocalSide == 3) {
                if (UpdateTouchMoveInRect((u16) mHud->mSide0X, base, 0x50, 0x90, 10, &mSpectatorTouchTimer)) {
                    mSpectatorTouchSide = 0;
                    mSpectatorHoldFrames = 0;
                    SetTouched();
                }
            }
            if (mSpectatorTouchSide == 2) {
                if (mLocalSide == 2 || mLocalSide == 4) {
                    if (UpdateTouchMoveInRect((u16) ((u16) mHud->mSide1X - 0x10), base, 0x50, 0x90, 10,
                                              &mSpectatorTouchTimer)) {
                        mSpectatorTouchSide = 1;
                        mSpectatorHoldFrames = 0;
                        SetTouched();
                    }
                }
            }
        } else if (TouchManager::Get().mReleased) {
            mSpectatorTouchSide = 2;
            mSpectatorTouchTimer = 0;
        } else {
            u16 v;
            if (mSpectatorTouchSide == 0) {
                v = (u16) mHud->mSide0X;
            } else {
                v = (u16) mHud->mSide1X - 0x10;
            }
            if (UpdateTouchMoveInRect(v, base, 0x50, 0x90, 10, &mSpectatorTouchTimer)) {
                WirelessManager::Get();
                if (!IsWirelessMode(&gWirelessStateView.mState)) {
                    mSpectatorHoldFrames++;
                    if (mSpectatorHoldFrames >= 0x14) {
                        mSpectatorHoldFrames = 0;
                        result = (s8) mSpectatorTouchSide;
                        if (mSpectatorTouchSide == 0) {
                            a[side] = mSidePlayerValue;
                        } else {
                            b[side] = mSidePlayerValue;
                        }
                    }
                    s8 *pair = (s8 *) this + mSpectatorTouchSide * 2;
                    if (pair[0x1c] == -1) {
                        pair[0x1c] = side;
                    } else {
                        pair[0x1d] = side;
                    }
                } else {
                    mSpectatorHoldFrames++;
                    if (mSpectatorHoldFrames >= 0x14) {
                        mSpectatorHoldFrames = 0;
                        result = (s8) mSpectatorTouchSide;
                        if (mSpectatorTouchSide == 0) {
                            a[side] = 2;
                        } else {
                            b[side] = 2;
                        }
                    } else {
                        if (mSpectatorTouchSide == 0) {
                            a[side] = 1;
                        } else {
                            b[side] = 1;
                        }
                    }
                }
            } else {
                mSpectatorTouchSide = 2;
                mSpectatorTouchTimer = 0;
            }
        }
    }
    return result;
}

int BattleBase::UpdateSlots(u16 *a, u16 *b, u16 *c, u8 *d) {
    u8 i = 0;
    do {
        if (gGameData.mBattlePlayers->mPlayers[i]->IsCpu()) {
            if (mSlots[i]->Update(a, b, c, (s8(*)[2]) & mSide0FirstPlayer, mHud->mPushPercent, d) != -1) {
                break;
            }
        }
        i++;
    } while (i < gGameData.mPlayerCount);
    return -1;
}

void BattleBase::TryStartCardSequence(u16 *p) {
    if (p[0] != 0) {
        mCardSide = 0;
        mState = 8;
    } else if (p[1] != 0) {
        mCardSide = 1;
        mState = 8;
    }
}

void BattleBase::UpdatePush() {
    u16 a[4] = {0, 0, 0, 0};
    u16 b[4] = {0, 0, 0, 0};
    s32 sums[2] = {0, 0};
    u16 c[2] = {0, 0};
    u8 flag = 0;
    u32 sel = gGameData.mBattlePlayers->mLocalPlayer;
    mSide0SecondPlayer = -1;
    mSide0FirstPlayer = mSide0SecondPlayer;
    mSide1SecondPlayer = -1;
    mSide1FirstPlayer = mSide1SecondPlayer;
    WirelessManager::Get();
    const u8 *mode = &gWirelessState;
    if (IsWirelessMode(mode)) {
        ApplyNetMessages(this);
    }
    int found = UpdateLocalPlayer(a, b, c, &flag);
    BOOL doneB = 1;
    BOOL doneA = 1;
    if (found != -1) {
        if (mLocalSide <= 1) {
            mTouchObjectFrames++;
            if (mTouchObjectFrames >= mParam->mTouchObjectFrameCount) {
                mTouchObjectFrames = 0;
            } else {
                doneB = 0;
            }
            mTouchValueFrames++;
            if (mTouchValueFrames >= mParam->mValueFrameCount) {
                mTouchValueFrames = 0;
            } else {
                doneA = 0;
            }
        }
        u8 side;
        u8 k;
        u16 value = 0;
        if (a[sel] != 0) {
            side = 0;
            value = a[sel];
        } else if (b[sel] != 0) {
            value = b[sel];
            side = 1;
        }
        WirelessManager::Get();
        if (!IsWirelessMode(mode)) {
            if (doneB) {
                k = 0;
                u32 n;
                do {
                    mHud->StartObject(side, TouchManager::Get().mX, TouchManager::Get().mY, mMode);
                    n = mHud->ComputeObjectCount(value, mParam->mDefaultObjectCount, mParam->mObjectCountPercent);
                    k++;
                } while (k < n);
            }
            if (!doneA) {
                a[sel] = 0;
                b[sel] = 0;
            }
        } else {
            if (doneB) {
                u16 n = mHud->ComputeObjectCount(value, mParam->mDefaultObjectCount, mParam->mObjectCountPercent) << 8;
                if (a[sel] != 0) {
                    a[sel] |= n;
                } else {
                    b[sel] |= n;
                }
            }
            if (!doneA) {
                a[sel] &= 0xff00;
                b[sel] &= 0xff00;
            }
        }
    }
    WirelessManager::Get();
    if (!IsWirelessMode(mode)) {
        UpdateSlots(a, b, c, &flag);
        u8 i = 0;
        u8 count = gGameData.mPlayerCount;
        do {
            sums[0] += a[i];
            sums[1] += b[i];
            i++;
        } while (i < count);
        BattleEntry *entries = mBattleData->Entries();
        i = 0;
        do {
            if (sums[i] != 0) {
                s32 v = 0x1000;
                s8 cur = mMultiplierIndex;
                if (cur != -1) {
                    v = gAttributeRates[cur].mRates[entries[i].mAttribute];
                    if (entries[i].mBakuganId == 5) {
                        if (v < gAttributeRates[cur].mRates[3]) {
                            v = gAttributeRates[cur].mRates[3];
                        }
                    } else if (entries[i].mBakuganId == 6) {
                        if (v < gAttributeRates[cur].mRates[0]) {
                            v = gAttributeRates[cur].mRates[0];
                        }
                    }
                }
                if (mRateFloorSide == i && v < 0x1000) {
                    v = 0x1000;
                }
                mHud->Push(i, FX_Mul(v, mParam->mPushScale), sums[i], mSidePushBoost[i], 1);
            }
            i++;
        } while (i < 2);
        TryStartCardSequence(c);
    } else {
        WriteNetMessage(this, a, b, c, flag);
    }
}

class Camera;

void BattleBase::EndCardBlock(int a) {
    SetBlocksOpponentCard(mBattleData, a, 0);
}

void BattleBase::RollHelpersForCard(u16 *a, u16 *b, u16 *c) {
    if (!gGameData.mAutoCardPick) {
        return;
    }
    u8 i = 0;
    BattleEntry *entries = mBattleData->mEntries;
    do {
        if (mHelpers[i]) {
            u8 other = i ^ 1;
            if (!entries[other].mBlocksOpponentCard) {
                if (mHelpers[i]->RollForCard(i, mHud->mPushPercent)) {
                    c[i] = 1;
                    if (i == 0) {
                        a[entries[0].mPlayer] = 0;
                    } else {
                        b[entries[1].mPlayer] = 0;
                    }
                }
            }
        }
        i++;
    } while (i < 2);
}

void BattleBase::ApplySidePlayersFromMessages(u16 *a, u16 *b) {
    BattleData *data = mBattleData;
    u8 i = 0;
    do {
        if (i != data->mEntries[0].mPlayer && i != data->mEntries[1].mPlayer) {
            u8 flag = a[i];
            if (flag != 0) {
                if (mSide0FirstPlayer == -1) {
                    mSide0FirstPlayer = i;
                } else {
                    mSide0SecondPlayer = i;
                }
                a[i] = a[i] & 0xff00;
                if (flag == 2) {
                    a[i] |= mSidePlayerValue;
                }
            } else {
                flag = b[i];
                if (flag != 0) {
                    if (mSide1FirstPlayer == -1) {
                        mSide1FirstPlayer = i;
                    } else {
                        mSide1SecondPlayer = i;
                    }
                    b[i] = b[i] & 0xff00;
                    if (flag == 2) {
                        b[i] |= mSidePlayerValue;
                    }
                }
            }
        }
        i++;
    } while (i < gGameData.mPlayerCount);
}

void BattleBase::PushSideFromMessages(u8 a, u16 *counts) {
    BattlePlayerList *list = gGameData.mBattlePlayers;
    u8 sel = list->mLocalPlayer;
    u16 hi[4] = {0, 0, 0, 0};
    u8 i = 0;
    do {
        hi[i] = counts[i] >> 8;
        counts[i] &= 0xff;
        i++;
    } while (i < gGameData.mPlayerCount);
    u8 k;
    i = 0;
    do {
        if (hi[i] != 0) {
            k = 0;
            do {
                if (sel == i) {
                    mHud->StartObject(a, TouchManager::Get().mX, TouchManager::Get().mY, mMode);
                } else if (!gGameData.mBattlePlayers->mPlayers[i]->IsCpu()) {
                    BattleRand32(0xffff);
                }
                k++;
            } while (k < hi[i]);
        }
        i++;
    } while (i < gGameData.mPlayerCount);
    s32 total = 0;
    i = 0;
    do {
        total += counts[i];
        i++;
    } while (i < gGameData.mPlayerCount);
    if (total != 0) {
        s32 v = 0x1000;
        BattleEntry *entries = mBattleData->mEntries;
        s8 cur = mMultiplierIndex;
        if (cur != -1) {
            BattleEntry *e = &entries[a];
            v = gAttributeRates[cur].mRates[e->mAttribute];
            if (e->mBakuganId == 5) {
                if (v < gAttributeRates[cur].mRates[3]) {
                    v = gAttributeRates[cur].mRates[3];
                }
            } else if (e->mBakuganId == 6) {
                if (v < gAttributeRates[cur].mRates[0]) {
                    v = gAttributeRates[cur].mRates[0];
                }
            }
        }
        mHud->Push(a, FX_Mul(v, mParam->mPushScale), total, mSidePushBoost[a], 1);
    }
    if (mParam->mKind == 5) {
        OnPush(a, total);
    }
}

extern "C" void StopSeqArc(SoundManager *manager, u32 a, u32 b);

u32 BattleRand32(u32 max) {
    return MATH_Rand32(&gRandom, max);
}

BOOL BattleBase::UpdateFlash() {
    BOOL done = 0;
    if (mFlashFalling == 0) {
        mFlashBrightness += 3;
        if (mFlashBrightness >= 15) {
            if (mBattleEnded) {
                FreeAuras(mField3D);
                SoundManager::Get().StartSeqArc(0x25);
                ClearConfrontOverlayState(mConfrontOverlay);
            }
            mFlashFalling++;
        }
    } else {
        mFlashBrightness -= 3;
        if (mFlashBrightness <= 0) {
            mFlashBrightness = 0;
            mFlashFalling = 0;
            done = 1;
        }
    }
    GXx_SetMasterBrightness_((vu16 *) 0x400006c, mFlashBrightness);
    GXx_SetMasterBrightness_((vu16 *) 0x400106c, mFlashBrightness);
    return done;
}

void BattleBase::TryStartCardSequenceFromMessages(u16 *p) {
    TryStartCardSequence(p);
}

int BattleBase::UpdateSlotsFromMessages(u16 *a, u16 *b, u16 *c, u8 *d) {
    return UpdateSlots(a, b, c, d);
}
