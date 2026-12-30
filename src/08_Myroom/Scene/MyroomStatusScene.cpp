#include "Scene/MyroomStatusScene.hpp"
#include "Game/SaveData.hpp"
#include "Graphics/Camera.hpp"
#include "Graphics/CellAnimation.hpp"
#include "Graphics/Display.hpp"
#include "Graphics/Model.hpp"
#include "Graphics/SpriteManager.hpp"
#include "System/FileSystem.hpp"
#include "Text/TextManager.hpp"
#include "Game/Ranking.hpp"

#include <nitro/mi.h>
#include <nitro/os.h>

extern const ModelLightEntry gMyroomStatusLightData[];

extern const u8 gMyroomStatusLineTextPos[36][3] = {
    {0x6a, 0x37, 0},   {0xdc, 0x5b, 0},   {0xc4, 0x6d, 0},   {0xc4, 0x7f, 0},   {0xb8, 0x91, 0},   {0x0, 0x0, 0},
    {0x0, 0x0, 0},     {0x3e, 0x37, 0},   {0xdc, 0x49, 0},   {0xdc, 0x5b, 0},   {0xca, 0x6d, 0},   {0xd0, 0x7f, 0},
    {0xd0, 0x91, 0},   {0xd0, 0xa3, 0},   {0xd0, 0x7f, 0},   {0xd0, 0x91, 0},   {0xd0, 0xa3, 0},   {0x0, 0x0, 0},
    {0x0, 0x0, 0},     {0x0, 0x0, 0},     {0x0, 0x0, 0},     {0x12, 0x37, 208}, {0x12, 0x49, 208}, {0x12, 0x5b, 208},
    {0x12, 0x6d, 208}, {0x12, 0x7f, 208}, {0x12, 0x91, 208}, {0x12, 0xa3, 208}, {0x0, 0x0, 0},     {0x0, 0x0, 0},
    {0x0, 0x0, 0},     {0x0, 0x0, 0},     {0x0, 0x0, 0},     {0x0, 0x0, 0},     {0x0, 0x0, 0},     {0x0, 0x0, 0},
};
extern const u32 gMyroomStatusLineVramOffsets[5];

const u32 gMyroomStatusLineVramOffsets[5] = {0x3000, 0x4000, 0x5000, 0x6000, 0x7000};
const ModelLightEntry gMyroomStatusLightData[4] = {
    {1, {0}, 0x7fff, {-0x99a, -0xa14, -0x7d7}},
    {0, {0}, 0, {0, 0, 0}},
    {0, {0}, 0, {0, 0, 0}},
    {0, {0}, 0, {0, 0, 0}},
};

MyroomStatusScene::MyroomStatusScene(u32 unk) : SceneBase(2, 0) {
    mMyroombgModel = NULL;
    mCamera = NULL;
    mReady = 0;
    mState = 0;
    mUnk_4c = unk;
    mRanking = NULL;
    mCellAnim = NULL;
    for (u8 i = 0; i < 5; i++) {
        mTextBuffers[i] = NULL;
    }
    mMessages = NULL;
    mGlyphBuffer = NULL;
    mTextBufferSize = 0;
    mGlyphCount = 0;
    mLights = new ModelLightGroup(gMyroomStatusLightData);
    mRanking = new Ranking();
    u32 frames = gSaveData[0].mPlayFrames;
    mHours = frames / 216000;
    frames -= mHours * 216000;
    mMinutes = frames / 3600;
    frames -= mMinutes * 3600;
    mSeconds = frames / 60;
}

MyroomStatusScene::~MyroomStatusScene() {
    CameraManager::Get().SetCamerasAndRequestMode(0, NULL, 0);
    ModelInstance *p14 = mMyroombgModel;
    if (p14 != NULL) {
        p14->mOwnFlags = MODEL_OWN_ALL;
        delete p14;
        mMyroombgModel = NULL;
    }
    UnkStruct_0205401c *model = mModel;
    if (model != NULL) {
        model->Release();
        delete model;
    }
    delete mCamera;
    ModelLightGroup *lights = mLights;
    if (lights != NULL) {
        delete lights;
    }
    CellAnimation *cell = mCellAnim;
    if (cell != NULL) {
        delete cell;
    }
    if (mRanking != NULL) {
        delete mRanking;
    }
    FreeText();
    MI_CpuClearFast((void *) 0x6000000, 0x80000);
}

void MyroomStatusScene::Update() {
    BOOL draw = TRUE;
    switch (mState) {
        case 0:
            draw = FALSE;
            InitDisplay();
            Setup3D();
            mState++;
            break;
        case 1:
            draw = FALSE;
            for (u8 i = 0; i < 5; i++) {
                PrintLine(i);
            }
            mState++;
            break;
        case 2:
            if (mReady != 0) {
                mState = 3;
            }
            break;
        case 3:
            RequestScene(1);
            mFinished = TRUE;
            break;
    }
    if (draw) {
        UpdateTime();
        Draw3D();
    }
}

void MyroomStatusScene::SetReady() {
    mReady = 1;
}

void MyroomStatusScene::InitDisplay() {
    MI_CpuClearFast((void *) 0x6000000, 0x80000);
    SpriteManager::Get().SetupMode(0, 7);
    GX_SetGraphicsMode(1, 0, 1);
    GXS_SetGraphicsMode(0);
}

void MyroomStatusScene::CreateModel() {
    mModel = new UnkStruct_0205401c();
    mModel->Create(0x15, 0, 0, 0);
    mModel->StartAnim(0, 1);
    mModel->mCharacter->mVisible = 1;
    mModel->mCharacter->mRotY += 0x4cd;
}

void MyroomStatusScene::Setup3D() {
    CreateModel();
    mCamera = new Camera();
    mCamera->SetUp(0, 0x1000, 0);
    mCamera->SetTarget(0x2b000, 0x6e000, 0);
    mCamera->SetClip(0x1000, 0x1388000);
    mCamera->SetFov(0x2aaa);
    mCamera->SetPosition(0x19000, 0x5a000, 0x96000);
    CameraManager::Get().mCameraIndex = 0;
    CameraManager::Get().SetCamerasAndRequestMode(1, mCamera, 0);
    CameraManager &manager = CameraManager::Get();
    Camera *camera = manager.mCameras[manager.mCameraIndex];
    data_02211374.mCameraPosition = camera->mPosition;
    data_02211374.mCameraUp = camera->mUp;
    data_02211374.mCameraTarget = camera->mTarget;
    MTX_LookAt(&camera->mPosition, &camera->mUp, &camera->mTarget, &data_02211374.mView);
    data_02211374.mFlags &= ~0xe8;
    manager.mProjection[manager.mCameraIndex] = data_02211374.mProjection;
    manager.mView[manager.mCameraIndex] = data_02211374.mView;
    manager.mMtxA[manager.mCameraIndex] = *func_02032710();
    manager.mMtxB[manager.mCameraIndex] = *func_02032604();
    manager.mMtxC[manager.mCameraIndex] = *func_020323b8();
    ChangeDir("/Game/Myroom/Map/");
    NitroTexture *texture = new NitroTexture("myroombg.nsbtx");
    NitroModel *model = new NitroModel("myroombg.nsbmd", texture);
    texture->FreeFile();
    mMyroombgModel = model->CreateInstance(0);
    SpriteScreen &screen = SpriteManager::Get().Screen(0);
    screen.SetObjVramMode(1);
    ChangeDir("/Game/Myroom/");
    screen.LoadCharacters("myroom_status_u_obj_32k.nce_ncg1D.bin", 0, 0);
    screen.LoadPalette("myroom_status_u_obj_32k_ncl.bin", 0, 0);
    mCellAnim = new CellAnimation("myroom_status_u_obj_32k_nce.bin", 0, 1, 1);
    mCellAnim->mCharBase = screen.GetCharBase(0);
    mCellAnim->mPaletteBase = 0;
    mCellAnim->SetAnimation(0);
    LoadText();
    ChangeDir("/");
}

void MyroomStatusScene::Draw3D() {
    DrawLines();
    DrawCell();
    MtxFx43 *view = func_020323b8();
    MtxFx43 mtx = gIdentityMtx43;
    VecFx32 b = {0x1000, 0x1000, 0x1000};
    VecFx32 a = {0, 0, -0xe6000};
    MTX_SetTranslation43(&mtx, &a);
    MTX_Concat43(&mtx, view, &mtx);
    mMyroombgModel->AdvanceAnim();
    mMyroombgModel->Draw(&mtx, &b);
    mModel->Draw();
}

void MyroomStatusScene::DrawCell() {
    if (mCellAnim == NULL) {
        return;
    }
    mCellAnim->Update();
    mCellAnim->Draw(0, 0x80, 0x60, 0);
}

void MyroomStatusScene::LoadText() {
    ChangeDir("/font/");
    mMessages = (MessageFile *) LoadFile("mes_myroom_status.mes", 0, 0, 0, 0, 0);
    mTextBufferSize = TextManager::Get().BufferSize(0x20, 2);
    for (u8 i = 0; i < 5; i++) {
        mTextBuffers[i] = OS_Alloc(mTextBufferSize);
        MI_CpuClear16(mTextBuffers[i], mTextBufferSize);
    }
    mGlyphCount = TextManager::Get().GlyphCount(8);
    mGlyphBuffer = OS_Alloc((s16) mGlyphCount * (s16) 0xc);
    TextManager::Get().Init(mGlyphBuffer, 0, 0, 0x20, 2, 0x21);
    TextManager::Get().SetColor(0, 0, 0xf);
    ClearTextBuffers();
}

void MyroomStatusScene::ClearTextBuffers() {
    for (u8 i = 0; i < 5; i++) {
        if (mTextBuffers[i] != NULL) {
            MI_CpuClear16(mTextBuffers[i], mTextBufferSize);
        }
    }
}

void MyroomStatusScene::PrintLine(u8 line) {
    Ranking *info = mRanking;
    s16 x;
    s16 y;
    s16 zeroMin;
    s16 zeroSec;
    s16 hoursW;
    s16 hoursH;
    s16 minW;
    s16 minH;
    x = 0;
    y = 0;
    switch (line) {
        case MYROOM_STATUS_LINE_NAME:
            TextManager::Get().mUse4bppFont = 1;
            TextManager::Get().Print(gSaveData[0].mName, 0x18, mTextBuffers[line], 0x20, 2, &x, &y, 0, 0, 2, 0x21, 0, 0,
                                     0, 0, 1, 1);
            TextManager::Get().mUse4bppFont = 0;
            break;
        case MYROOM_STATUS_LINE_RANK:
            TextManager::Get().PrintNumber(info->mPlayerRank, 3, 0, mTextBuffers[line], 0x20, 2, &x, &y, 0, 2, 0x21, 0,
                                           0, 1, 1);
            break;
        case MYROOM_STATUS_LINE_MONEY:
            TextManager::Get().PrintNumber(gSaveData[0].mMoney, 7, 0, mTextBuffers[line], 0x20, 2, &x, &y, 0, 2, 0x21,
                                           0, 0, 1, 1);
            break;
        case MYROOM_STATUS_LINE_SCORE:
            TextManager::Get().PrintNumber(info->mPlayerScore, 7, 0, mTextBuffers[line], 0x20, 2, &x, &y, 0, 2, 0x21, 0,
                                           0, 1, 1);
            break;
        case MYROOM_STATUS_LINE_PLAY_TIME:
            if (mHours == 0) {
                x += 0x18;
            } else {
                TextManager::Get().PrintNumber(mHours, 3, 0, mTextBuffers[line], 0x20, 2, &x, &y, 0, 2, 0x21, 0, 0, 1,
                                               1);
                TextManager &text = TextManager::Get();
                hoursH = y;
                hoursW = x;
                MessageFile *file = mMessages;
                text.Print(file->GetText(0), file->GetLength(0), mTextBuffers[line], 0x20, 2, &hoursW, &hoursH, 0, 0, 2,
                           0x21, 0, 0, 0, 0, 1, 1);
                x += 6;
            }
            if (mHours == 0 && mMinutes == 0) {
                x += 0x12;
            } else {
                if (mHours != 0 && mMinutes < 10) {
                    zeroMin = x;
                    TextManager::Get().PrintNumber(0, 1, 0, mTextBuffers[line], 0x20, 2, &zeroMin, &y, 0, 2, 0x21, 0, 0,
                                                   1, 1);
                }
                TextManager::Get().PrintNumber(mMinutes, 2, 0, mTextBuffers[line], 0x20, 2, &x, &y, 0, 2, 0x21, 0, 0, 1,
                                               1);
                TextManager &text = TextManager::Get();
                minH = y;
                minW = x;
                MessageFile *file = mMessages;
                text.Print(file->GetText(0), file->GetLength(0), mTextBuffers[line], 0x20, 2, &minW, &minH, 0, 0, 2,
                           0x21, 0, 0, 0, 0, 1, 1);
                x += 6;
            }
            if ((mHours != 0 || mMinutes != 0) && mSeconds < 10) {
                zeroSec = x;
                TextManager::Get().PrintNumber(0, 1, 0, mTextBuffers[line], 0x20, 2, &zeroSec, &y, 0, 2, 0x21, 0, 0, 1,
                                               1);
            }
            TextManager::Get().PrintNumber(mSeconds, 2, 0, mTextBuffers[line], 0x20, 2, &x, &y, 0, 2, 0x21, 0, 0, 1, 1);
            break;
    }
    SpriteManager &sprites = SpriteManager::Get();
    QueueUpload(sprites.Screen(0).mBgIndex, UPLOAD_KIND_OBJ, gMyroomStatusLineVramOffsets[line], mTextBuffers[line],
                mTextBufferSize, 0);
}

void MyroomStatusScene::DrawLines() {
    for (u8 i = 0; i < 5; i++) {
        SpriteManager::Get().Screen(0).AddOam(mGlyphBuffer, mGlyphCount, gMyroomStatusLineTextPos[i][0],
                                              gMyroomStatusLineTextPos[i][1], 0,
                                              (gMyroomStatusLineVramOffsets[i] << 11) >> 16, 0xf, 0);
    }
}

void MyroomStatusScene::FreeText() {
    u8 i = 0;
    ClearTextBuffers();
    for (; i < 5; i++) {
        if (mTextBuffers[i] != NULL) {
            OS_Free(mTextBuffers[i]);
            mTextBuffers[i] = NULL;
        }
    }
    if (mMessages != NULL) {
        OS_Free(mMessages);
        mMessages = NULL;
    }
    if (mGlyphBuffer != NULL) {
        OS_Free(mGlyphBuffer);
        mGlyphBuffer = NULL;
    }
}

void MyroomStatusScene::UpdateTime() {
    u32 frames = gSaveData[0].mPlayFrames;
    mHours = frames / 216000;
    frames -= mHours * 216000;
    mMinutes = frames / 3600;
    frames -= mMinutes * 3600;
    u8 seconds = frames / 60;
    if (seconds != mSeconds) {
        mSeconds = seconds;
        if (mTextBuffers[MYROOM_STATUS_LINE_PLAY_TIME] != NULL) {
            MI_CpuClear16(mTextBuffers[MYROOM_STATUS_LINE_PLAY_TIME], mTextBufferSize);
        }
        PrintLine(MYROOM_STATUS_LINE_PLAY_TIME);
    }
}
