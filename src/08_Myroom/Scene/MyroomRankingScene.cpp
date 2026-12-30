#include "UI/SelectWindow.hpp"
const u8 sMyroomRankingRowCellPos[6][2] = {{0x10, 0x2e}, {0x10, 0x42}, {0x10, 0x56},
                                           {0x10, 0x6a}, {0x10, 0x7e}, {0x10, 0x92}};

// Cell 7 is the union_b cockpit cell; the others are myroom_ranking_b_obj_00 cells.
const WindowCellRecord sMyroomRankingObj00Cells[9] = {
    {"Game/Myroom/myroom_ranking_b_obj_00_nce.bin", 6, 0, 0, 0, 1, {6, 6, 6, 0}},
    {"Game/Myroom/myroom_ranking_b_obj_00_nce.bin", 4, 0, 0, 1, 1, {4, 4, 4, 0}},
    {"Game/Myroom/myroom_ranking_b_obj_00_nce.bin", 4, 0, 0, 1, 1, {4, 4, 4, 0}},
    {"Game/Myroom/myroom_ranking_b_obj_00_nce.bin", 4, 0, 0, 1, 1, {4, 4, 4, 0}},
    {"Game/Myroom/myroom_ranking_b_obj_00_nce.bin", 4, 0, 0, 1, 1, {4, 4, 4, 0}},
    {"Game/Myroom/myroom_ranking_b_obj_00_nce.bin", 4, 0, 0, 1, 1, {4, 4, 4, 0}},
    {"Game/Myroom/myroom_ranking_b_obj_00_nce.bin", 0, 0, 0, 1, 1, {0, 0, 0, 0}},
    {"Game/2D/union_b/union_b_obj_cockpit_nce.bin", 2, 49152, 12, 0, 1, {2, 3, 3, 0}},
    {"Game/Myroom/myroom_ranking_b_obj_00_nce.bin", 7, 0, 0, 0, 1, {7, 7, 7, 0}},
};

const WindowCellRecord sMyroomRankingScrollCells[4] = {
    {"union_b_obj_scroll_nce.bin", 4, 24576, 10, 0, 1, {4, 4, 4, 0}},
    {"union_b_obj_scroll_nce.bin", 0, 24576, 10, 0, 1, {0, 1, 1, 0}},
    {"union_b_obj_scroll_nce.bin", 2, 24576, 10, 0, 1, {2, 3, 3, 0}},
    {"union_b_obj_scroll_nce.bin", 7, 24576, 10, 0, 1, {7, 7, 7, 0}},
};

const WindowItemRecord sMyroomRankingWindowItems[13] = {
    {0, WINDOW_ITEM_CURSOR_SKIP, 120, 30, 0, 0, 0x0, {-1, -1, -1, -1}, 0, 0},
    {1, WINDOW_ITEM_NO_SLIDE_OUT, 16, 46, 208, 16, 0x0, {-1, -1, -1, -1}, 0, WINDOW_TOUCH_RELEASE},
    {2, WINDOW_ITEM_NO_SLIDE_OUT, 16, 66, 208, 16, 0x0, {-1, -1, -1, -1}, 0, WINDOW_TOUCH_RELEASE},
    {3, WINDOW_ITEM_NO_SLIDE_OUT, 16, 86, 208, 16, 0x0, {-1, -1, -1, -1}, 0, WINDOW_TOUCH_RELEASE},
    {4, WINDOW_ITEM_NO_SLIDE_OUT, 16, 106, 208, 16, 0x0, {-1, -1, -1, -1}, 0, WINDOW_TOUCH_RELEASE},
    {5, WINDOW_ITEM_NO_SLIDE_OUT, 16, 126, 208, 16, 0x0, {-1, -1, -1, -1}, 0, WINDOW_TOUCH_RELEASE},
    {6, WINDOW_ITEM_NO_SLIDE_OUT, 16, 146, 208, 16, 0x0, {-1, -1, -1, -1}, 0, WINDOW_TOUCH_RELEASE},
    {7, 0x2, 225, 170, 30, 20, 0x0, {-1, -1, -1, -1}, 0, WINDOW_TOUCH_RELEASE},
    {8, WINDOW_ITEM_CURSOR_SKIP, 16, 36, 0, 0, 0x0, {-1, -1, -1, -1}, 0, 0},
    {9, WINDOW_ITEM_SCROLL_DRAG, 228, 63, 32, 12, 0x0, {-1, -1, -1, -1}, 0, 0},
    {10, WINDOW_ITEM_SCROLL_PREV, 228, 44, 32, 20, 0x0, {-1, -1, -1, -1}, 0, 3},
    {11, WINDOW_ITEM_SCROLL_NEXT, 228, 144, 32, 20, 0x0, {-1, -1, -1, -1}, 0, 3},
    {12, WINDOW_ITEM_CURSOR_SKIP, 238, 64, 0, 0, 0x0, {-1, -1, -1, -1}, 0, 0},
};

// Position (x, y) of each digit cell, per ranking row, as passed to DrawFrame.
struct RankingDigitPos {
    /* 0 */ u8 mX;
    /* 1 */ u8 mY;
};
const RankingDigitPos sMyroomRankingDigitPos[6][10] = {
    {{46, 50}, {38, 50}, {30, 50}, {208, 50}, {202, 50}, {196, 50}, {190, 50}, {184, 50}, {178, 50}, {172, 50}},
    {{46, 70}, {38, 70}, {30, 70}, {208, 70}, {202, 70}, {196, 70}, {190, 70}, {184, 70}, {178, 70}, {172, 70}},
    {{46, 90}, {38, 90}, {30, 90}, {208, 90}, {202, 90}, {196, 90}, {190, 90}, {184, 90}, {178, 90}, {172, 90}},
    {{46, 110},
     {38, 110},
     {30, 110},
     {208, 110},
     {202, 110},
     {196, 110},
     {190, 110},
     {184, 110},
     {178, 110},
     {172, 110}},
    {{46, 130},
     {38, 130},
     {30, 130},
     {208, 130},
     {202, 130},
     {196, 130},
     {190, 130},
     {184, 130},
     {178, 130},
     {172, 130}},
    {{46, 150},
     {38, 150},
     {30, 150},
     {208, 150},
     {202, 150},
     {196, 150},
     {190, 150},
     {184, 150},
     {178, 150},
     {172, 150}},
};

const u8 sMyroomRankingRowTextPos[6][2] = {{0x37, 0x31}, {0x37, 0x45}, {0x37, 0x59},
                                           {0x37, 0x6d}, {0x37, 0x81}, {0x37, 0x95}};

#include "Text/TextManager.hpp"
#include "Scene/MyroomRankingScene.hpp"
#include "Game/SaveData.hpp"
#include "Graphics/CellAnimation.hpp"
#include "Graphics/Display.hpp"
#include "Graphics/SpriteManager.hpp"
#include "System/FileSystem.hpp"
#include "System/InputManager.hpp"
#include "System/SoundManager.hpp"
#include "Text/TextManager.hpp"
#include "UI/MessageWindow.hpp"
#include "UI/SelectWindow.hpp"
#include "Game/Ranking.hpp"
#include "Scene/RankingCharacterView.hpp"

#include <nitro/gx.h>
#include <nitro/mi.h>
#include <nitro/os.h>

// Selects the animation of each visible row's cell from its rank.
inline void MyroomRankingScene::UpdateRowAnimations() {
    for (u8 i = 0; i < 6; i++) {
        switch (mRows[i].mRank) {
            case 1:
                mWindow->mCellAnims[(u8) (i + 1)]->SetAnimation(1);
                break;
            case 2:
                mWindow->mCellAnims[(u8) (i + 1)]->SetAnimation(2);
                break;
            case 3:
                mWindow->mCellAnims[(u8) (i + 1)]->SetAnimation(3);
                break;
            default:
                if ((s32) mRows[i].mRank > 10) {
                    mWindow->mCellAnims[(u8) (i + 1)]->SetAnimation(0);
                } else {
                    mWindow->mCellAnims[(u8) (i + 1)]->SetAnimation(4);
                }
                break;
        }
    }
}

MyroomRankingScene::MyroomRankingScene() : SceneBase(1000, 0) {
    u8 j = 0;
    u8 i = 0;
    mRanking = NULL;
    mCharacterView = NULL;
    mResult = 0;
    mMessages = NULL;
    mMessageWindow = NULL;
    mState = 0;
    mScroll = 0;
    mRow = 0;
    mEntryIndex = 0;
    mPrintedScroll = -1;
    mEntryCount = 0;
    mTimer = 0;
    mExitPending = 0;
    for (; i < 6; i++) {
        for (j = 0; j < 10; j++) {
            mRows[i].mCellAnims[j] = NULL;
        }
    }
    mPlayerRank = mRows[0].mRank;
    mPlayerScore = mRows[0].mScore;
    mPlayerCharacterId = mRows[0].mCharacterId;
    mSelectedRank = mRows[0].mRank;
    mSelectedScore = mRows[0].mScore;
    mSelectedCharacterId = mRows[0].mCharacterId;
    for (i = 0; i < 6; i++) {
        mTextBuffers[i] = NULL;
        mGlyphBuffers[i] = NULL;
    }
    mTextBufferSize = 0;
    mGlyphCount = 0;
}

MyroomRankingScene::~MyroomRankingScene() {
    u8 j;
    u8 i;
    CellAnimation *cell;
    delete mRanking;
    delete mWindow;
    for (i = 0; i < 6; i++) {
        for (j = 0; j < 10; j++) {
            cell = mRows[i].mCellAnims[j];
            if (cell != NULL) {
                delete cell;
            }
        }
    }
    if (mMessages != NULL) {
        OS_Free(mMessages);
    }
    ClearGlyphBuffers();
    for (i = 0; i < 6; i++) {
        OS_Free(mTextBuffers[i]);
        if (mGlyphBuffers[i] != NULL) {
            OS_Free(mGlyphBuffers[i]);
        }
    }
    delete mMessageWindow;
    MI_CpuClearFast((void *) 0x6000000, 0x80000);
    MI_CpuClearFast((void *) 0x6200000, 0x20000);
    SpriteManager::Get().ResetSlots();
}

void MyroomRankingScene::Update() {
    BOOL draw = TRUE;
    switch (mState) {
        case 0:
            draw = FALSE;
            InitDisplay();
            Init();
            mTimer = 10;
            mState++;
            break;
        case 1:
            draw = FALSE;
            mTimer--;
            if (mTimer > 0) {
                break;
            }
            SpriteManager::Get().StartFade(FADE_MODE_TO_ZERO);
            mState++;
            break;
        case 2:
            if (mExitPending != 0) {
                SpriteManager::Get().StartFade(FADE_MODE_DOWN);
                mCharacterView->mFinishRequested = 1;
                mState = 4;
            } else {
                if (UpdateSelection() != -1) {
                    s32 index = mScroll + mRow;
                    if (index > 10) {
                        mEntryIndex = 10;
                    } else {
                        mEntryIndex = index;
                    }
                    RankingEntry *entry;
                    if (mEntryIndex >= 10) {
                        entry = (RankingEntry *) ((u8 *) mRanking + 0x8c);
                    } else {
                        entry = mRanking->GetEntry(mEntryIndex);
                    }
                    mSelectedCharacterId = entry->mCharacterId;
                    mSelectedRank = entry->mRank;
                    mSelectedScore = entry->mScore;
                    if (mSelectedCharacterId != mCharacterView->mCharacterId) {
                        mCharacterView->ChangeCharacter(mSelectedCharacterId, mSelectedRank, mSelectedScore);
                        mState = 3;
                    }
                }
            }
            UpdateRows();
            break;
        case 3:
            if (mCharacterView->mChanging == 0) {
                mState = 2;
            }
            break;
        case 4:
            if (mWindow->mState == 4) {
                if (!SpriteManager::Get().IsFading()) {
                    mState = 5;
                }
            }
            break;
        case 5:
            draw = FALSE;
            RequestScene(1);
            mFinished = TRUE;
            break;
    }
    if (draw) {
        u8 scroll = mWindow->mCursor->mScroll;
        mResult = mWindow->Update(FALSE);
        if (scroll != mWindow->mCursor->mScroll) {
            switch (mWindow->mCursor->mInputItem) {
                case 10:
                case 11:
                    SoundManager::Get().StartSeqArc(5);
                    break;
            }
        }
        if (mResult != 2) {
            UpdateRowAnimations();
        } else {
            SoundManager::Get().StartSeqArc(1);
            mExitPending = 1;
        }
        Draw();
    }
}

void MyroomRankingScene::InitDisplay() {
    MI_CpuClearFast((void *) 0x6000000, 0x80000);
    MI_CpuClearFast((void *) 0x6200000, 0x20000);
    GX_SetDispSelect(1);
    SpriteManager::Get().SetupMode(0, 7);
    GX_SetGraphicsMode(1, 0, 1);
    GXS_SetGraphicsMode(0);
    G2S_SetBG0Control(0, 1, 0, 1, 0);
    G2S_SetBG0Offset(0, 0);
    G2S_SetBG1Offset(0, 0);
    G2S_SetBG2Offset(0, 0);
    G2S_SetBG3Offset(0, 0);
    G2_SetBG0Priority(3);
    G2S_SetBG0Priority(3);
    G2S_SetBG1Priority(3);
    G2S_SetBG2Priority(3);
    G2S_SetBG3Priority(3);
    GX_SetVisiblePlane(0x1f);
    GXS_SetVisiblePlane(0x11);
    G2_SetBlendBrightness(0x1f, 0);
    G2S_SetBlendBrightness(0x1f, 0);
    GXS_SetVisibleWnd(0);
    G2S_SetWndOutsidePlane(0x1f, FALSE);
    G2S_SetWnd0InsidePlane(0x1f, FALSE);
    G2S_SetWnd1InsidePlane(0x1f, FALSE);
    G2S_SetWndOBJInsidePlane(0x1f, FALSE);
    G2S_SetWnd0Position(0, 0, 0, 0);
    G2S_SetWnd1Position(0, 0, 0, 0);
    G2_BlendNone();
    G2S_BlendNone();
}

void MyroomRankingScene::Init() {
    Ranking *list = new Ranking();
    mRanking = list;
    mPlayerCharacterId = list->mPlayerCharacterId;
    mPlayerRank = list->mPlayerRank;
    mPlayerScore = list->mPlayerScore;
    for (u8 i = 0; i < 6; i++) {
        RankingEntry *entry = mRanking->GetEntry(i);
        mRows[i].mCharacterId = entry->mCharacterId;
        mRows[i].mRank = entry->mRank;
        mRows[i].mScore = entry->mScore;
    }
    mSelectedCharacterId = mPlayerCharacterId;
    mSelectedRank = mPlayerRank;
    mSelectedScore = mPlayerScore;
    mCharacterView = new RankingCharacterView(mSelectedCharacterId, mSelectedRank, mSelectedScore, 0);
    ChangeDir("/Game/Myroom/");
    LoadAndQueueUpload(1, UPLOAD_KIND_BG0_SCR, 0, "myroom_b_bg_00_nsc.bin", 0, 0, 0);
    LoadAndQueueUpload(1, UPLOAD_KIND_BG0_CHAR, 0, "myroom_b_bg_00_ncg.bin", 0, 0, 0);
    LoadAndQueueUpload(1, UPLOAD_KIND_BG_EXT_PLTT, 0, "myroom_b_bg_00_ncl.bin", 0, 0, 0);
    mWindow = NULL;
    mWindow = new SelectWindow(0xd, sMyroomRankingWindowItems, -1);
    SpriteScreen &sub = SpriteManager::Get().Screen(1);
    sub.SetObjVramMode(3);
    ChangeDir("/");
    sub.LoadCharacters("Game/Myroom/myroom_ranking_b_obj_00.nce_ncg1D.bin", 0, 0);
    sub.LoadPalette("Game/Myroom/myroom_ranking_b_obj_00_ncl.bin", 0, 0);
    sub.LoadCharacters("Game/2D/union_b/union_b_obj_cockpit.nce_ncg1D.bin", 0xc000, 0);
    sub.LoadPalette("Game/2D/union_b/union_b_obj_cockpit_ncl.bin", 0x180, 0);
    mWindow->SetCells(9, sMyroomRankingObj00Cells);
    ChangeDir("/Game/2d/union_b/");
    sub.LoadCharacters("union_b_obj_scroll.nce_ncg1D.bin", 0x6000, 0);
    sub.LoadPalette("union_b_obj_scroll_ncl.bin", 0x140, 0);
    mWindow->SetCells(4, sMyroomRankingScrollCells);
    mEntryCount = 10;
    if (mPlayerRank > 10) {
        mEntryCount++;
    }
    mWindow->mCursor->SetupScroll(0x40, 0x90, 6, mEntryCount);
    sub.LoadCharacters("union_b_obj_number.nce_ncg1D.bin", 0x7000, 0);
    sub.LoadPalette("union_b_obj_number_ncl.bin", 0x160, 0);
    for (u8 i = 0; i < 6; i++) {
        for (u8 j = 0; j < 10; j++) {
            mRows[i].mCellAnims[j] = new CellAnimation("union_b_obj_number_nce.bin", 0, 1, 1);
            mRows[i].mCellAnims[j]->mCharBase = sub.GetCharBase(0x7000);
            mRows[i].mCellAnims[j]->mPaletteBase = 11;
            mRows[i].mCellAnims[j]->SetAnimation(0);
            mRows[i].mCellAnims[j]->SetMode(CELL_ANIM_MODE_STOP);
        }
    }
    ChangeDir("/font/");
    mMessages = (MessageFile *) LoadFile("mes_StoryCharaName.mes", 0, 0, 0, 0, 0);
    mTextBufferSize = TextManager::Get().BufferSize(0x10, 4);
    mGlyphCount = TextManager::Get().GlyphCount(2);
    for (u8 i = 0; i < 6; i++) {
        mTextBuffers[i] = OS_Alloc(mTextBufferSize);
        MI_CpuClear16(mTextBuffers[i], mTextBufferSize);
        mGlyphBuffers[i] = OS_Alloc(mGlyphCount * 0xc);
        TextManager::Get().Init(mGlyphBuffers[i], 1, 0, 0x10, 4, 0x42);
    }
    TextManager::Get().SetColor(1, 0, 0xf);
    mMessageWindow = new MessageWindow("mes_myroom", 1, 0xb000);
    mMessageWindow->SetPositionAndPriority(0x14, 4, 0);
    mMessageWindow->SetWidth(0xd8);
    mMessageWindow->StartMessage(0x28, 0, 1);
    if ((s32) mPlayerRank > 10) {
        mScroll = mEntryCount - 6;
        mRow = 5;
    } else if ((s32) mPlayerRank <= 4) {
        mScroll = 0;
        mRow = mPlayerRank - 1;
    } else if ((s32) mPlayerRank >= 8) {
        mScroll = mEntryCount - 6;
        mRow = mPlayerRank - 5;
    } else {
        mScroll = mPlayerRank - 4;
        mRow = 3;
    }
    Vec2s pos = {sMyroomRankingRowCellPos[mRow][0], sMyroomRankingRowCellPos[mRow][1]};
    mWindow->mCellPos[8] = pos;
    mWindow->mCursor->SetScroll(mScroll);
    if ((s32) mPlayerRank > 10) {
        mEntryIndex = 10;
    } else {
        mEntryIndex = mScroll + mRow;
    }
    ChangeDir("/");
}

void MyroomRankingScene::Draw() {
    DrawSubScreen();
}

void MyroomRankingScene::DrawSubScreen() {
    for (u8 i = 0; i < 6; i++) {
        u8 y = sMyroomRankingRowTextPos[i][1];
        u8 x = sMyroomRankingRowTextPos[i][0];
        u32 base = (i << 11) + 0x8000;
        for (u8 j = 0; j < 2; j++) {
            SpriteManager::Get().Screen(1).AddOam(mGlyphBuffers[i], 1, (s16) (x + (j % 2) * 64), y, 0,
                                                  (u16) (j * 8 + (base >> 7)), 0xf, 0);
        }
    }
    for (u8 i = 0; i < 6; i++) {
        u16 a;
        u32 b;
        u8 digit;
        a = mRows[i].mRank;
        b = mRows[i].mScore;
        for (u8 j = 0; j < 10; j++) {
            digit = 0;
            if (mRows[i].mCellAnims[j] == NULL) {
                continue;
            }
            if (j < 3) {
                if (a != 0) {
                    digit = a % 10;
                    a = a / 10;
                } else if (j != 0) {
                    continue;
                }
            } else {
                if (b != 0) {
                    digit = b % 10;
                    b = b / 10;
                } else if (j != 3) {
                    continue;
                }
            }
            mRows[i].mCellAnims[j]->Update();
            mRows[i].mCellAnims[j]->DrawFrame(1, digit, sMyroomRankingDigitPos[i][j].mX,
                                              sMyroomRankingDigitPos[i][j].mY, 0);
        }
    }
    SelectWindow *window = mWindow;
    u8 cy = window->mCursor->mScrollItemY;
    window->mCellPos[9].x = 0xe4;
    window->mCellPos[9].y = cy;
    mWindow->Draw();
    mMessageWindow->Update();
}

s32 MyroomRankingScene::UpdateSelection() {
    s32 result = -1;
    if (mResult == 3) {
        s8 id = mWindow->GetSelectedId();
        switch (id) {
            case 1:
            case 2:
            case 3:
            case 4:
            case 5:
            case 6: {
                s32 row = id - 1;
                if (mRow != row) {
                    SoundManager::Get().StartSeqArc(0);
                }
                mRow = row;
                result = (s8) (mScroll + mRow);
                break;
            }
            case 10:
            case 11:
                SoundManager::Get().StartSeqArc(5);
                break;
        }
    }
    if (result == -1) {
        result = UpdateKeySelection();
        if (result == -1) {
            s32 current = mScroll + mRow;
            if (current > 10) {
                if (mEntryIndex != 10) {
                    result = 10;
                }
            } else if (mEntryIndex != current) {
                result = (s8) current;
            }
        }
    }
    return result;
}

s32 MyroomRankingScene::UpdateKeySelection() {
    s32 result;
    BOOL scrolled;
    BOOL moved;
    u8 scroll;
    scroll = mWindow->mCursor->mScroll;
    result = -1;
    scrolled = FALSE;
    moved = TRUE;
    if (InputManager::Get().IsTrigger(KEY_UP)) {
        if (mRow == 0) {
            if (scroll == 0) {
                moved = FALSE;
            } else {
                scroll--;
                scrolled = TRUE;
            }
        } else {
            mRow--;
        }
    } else if (InputManager::Get().IsTrigger(KEY_DOWN)) {
        if (mRow == 5) {
            if (scroll >= mEntryCount - 6) {
                moved = FALSE;
            } else {
                scroll++;
                scrolled = TRUE;
            }
        } else {
            mRow++;
        }
    } else {
        moved = FALSE;
    }
    if (scrolled) {
        mWindow->mCursor->SetScroll(scroll);
    }
    if (moved) {
        result = (s8) (scroll + mRow);
        SoundManager::Get().StartSeqArc(0);
    }
    return result;
}

void MyroomRankingScene::UpdateRows() {
    mScroll = mWindow->mCursor->mScroll;
    for (u8 i = 0; i < 6; i++) {
        RankingEntry *entry;
        s32 index = mScroll + i;
        if (index >= 10) {
            entry = (RankingEntry *) ((u8 *) mRanking + 0x8c);
        } else {
            entry = mRanking->GetEntry((u8) index);
        }
        mRows[i].mCharacterId = entry->mCharacterId;
        mRows[i].mRank = entry->mRank;
        mRows[i].mScore = entry->mScore;
    }
    UpdateRowAnimations();
    Vec2s pos = {sMyroomRankingRowCellPos[mRow][0], sMyroomRankingRowCellPos[mRow][1]};
    mWindow->mCellPos[8] = pos;
    PrintNames();
}

void MyroomRankingScene::PrintNames() {
    u8 i = 0;
    if (mPrintedScroll == mScroll) {
        return;
    }
    mPrintedScroll = mScroll;
    do {
        MI_CpuClear16(mTextBuffers[i], mTextBufferSize);
        TextManager::Get().mUse4bppFont = 1;
        if (mRows[i].mCharacterId == 0x15) {
            s16 width;
            s16 height;
            width = 0;
            height = 0;
            TextManager::Get().Print(gSaveData[0].mName, 0x18, mTextBuffers[i], 0x10, 4, &width, &height, 0, 0, 2, 0x42,
                                     0, 0, 0, 0, 1, 1);
        } else {
            TextManager &text = TextManager::Get();
            s16 height;
            s16 width;
            width = 0;
            height = 0;
            MessageFile *file = mMessages;
            u8 index = mRows[i].mCharacterId;
            text.Print(file->GetText(index), file->GetLength(index), mTextBuffers[i], 0x10, 4, &height, &width, 0, 0, 2,
                       0x42, 0, 0, 0, 0, 1, 1);
        }
        TextManager::Get().mUse4bppFont = 0;
        QueueUpload(SpriteManager::Get().Screen(1).mBgIndex, UPLOAD_KIND_OBJ, 0x8000 + i * 0x800, mTextBuffers[i],
                    mTextBufferSize, 0);
        i++;
    } while (i < 6);
}

void MyroomRankingScene::ClearGlyphBuffers() {
    for (u8 i = 0; i < 6; i++) {
        MI_CpuClear16(mTextBuffers[i], mTextBufferSize);
    }
}
