#pragma once

#include "global.h"
#include "types.h"

#include <nitro/fx.h>

// One of the four lights of a ModelLightGroup (0x14 bytes, ctor 02029b5c; vtable 020a569c).
class ModelLight {
public:
    /* 00 (vtable) */
    /* 04 */ u32 mEnabled;
    /* 08 */ u32 mIndex;
    /* 0c */ u16 mColor;
    /* 0e */ s16 mDirection[3];
    /* 14 */

    ModelLight(u32 index, u32 enabled, u16 color, const s16 *direction);
    virtual ~ModelLight();
    void Apply(); // sends the light to the 3D engine state; nothing while mEnabled == 0
    void SetDirection(const s16 *direction);
};

struct ModelLightEntry {
    /* 00 */ u8 mEnabled;
    /* 01 */ PAD(0x01, 0x02);
    /* 02 */ u16 mColor;
    /* 04 */ s16 mDirection[3];
    /* 0a */
};

// Four lights read from a 10 byte per light table (ctor 02029ca8, dtor 02029d18).
class ModelLightGroup {
public:
    /* 00 */ ModelLight *mLights[4];
    /* 10 */

    ModelLightGroup(const void *data);
    ~ModelLightGroup();
    void ApplyAll(); // apply all lights
};

class ModelInstance;
struct CharacterParams;

// The CharacterModel (Graphics/CharacterModel.hpp) seen through CharacterPreview::mCharacter; still to be merged
// into that class (CharacterEditScene reads 0x65-0x74 as an array).
struct CharacterModelView {
    /* 00 */ PAD(0x00, 0x12);
    /* 12 */ u16 mRotY;
    /* 14 */ PAD(0x14, 0x64);
    /* 64 */ u8 mVisible;
    /* 65 */ u8 mLookValues[16];
    /* 75 */ u8 mAttribute;
    /* 76 */
};

// A model of a scene (ctor 0205401c, destroyed with 02054034).
class CharacterPreview {
public:
    /* 00 */ ModelInstance *mShadow; // shadow
    /* 04 */ CharacterModelView *mCharacter; // CharacterModel (editable character, kind 0x15)
    /* 08 */ void *mStoryCharacter;                  // StoryCharacterModel (every other kind)
    /* 0c */ volatile u8 mUseCharacter;                   // 1: mCharacter is used
    /* 0d */ u8 mBuilt;                     // set up
    /* 0e */ PAD(0x0e, 0x10);
    /* 10 */

    CharacterPreview();
    CharacterPreview *
    Release(); // SpriteManager::RestoreSlot(0), then deletes the story character, character and shadow
    void Create(u32 characterId, u32 saveTexSlot, u32 look,
                u32 variant); // saveTexSlot != 0 first calls SpriteManager::SaveSlot(0)
    void SetParams(const CharacterParams *params);
    void StartAnim(u32 animSet, u32 loop);
    void Draw();
    void StartLoad(u32 characterId, u32 saveTexSlot, u32 look, u8 variant);
    BOOL UpdateLoad();
    void FinishLoad();
    void SetExtraAnimSetAndStartAnim(u32 extraAnimSet, u32 animSet);
    void SetExtraAnimEnabled(u32 enabled);
    void SetVisible(u8 visible);
    u8 IsVisible();
    u16 *GetModelRotation();
    void SetModelRotation(const u16 *rot);
    s32 IsAnimEndReached();
    void LoadShadow();
};

class NitroModel;
class ModelInstance;
class ModelAnimData;
class TextureFile;
class ModelFile;

struct NNSG3dRS;
struct NNSG3dAnmObj;

// One animation file (8 bytes, ctor 02029248): the file data and whether it was allocated by us.
class ModelAnimFile {
public:
    /* 00 */ void *mFile;
    /* 04 */ u8 mOwnsFile;
    /* 05 */ PAD(0x05, 0x08);
    /* 08 */

    void Init();
    BOOL SetFile(void *file);
    void *CreateAnimObj(u32 index, ModelFile *model, TextureFile *texture); // creates an animation object
    void Release();
};

// The set of animation files of a model (one per channel; 0x1c bytes). Ctor 02029324 loads the files by name,
// ctor 020293b8 takes a file in memory.
struct ModelAnimEntry {
    /* 00 */ u32 mFile; // offset in the data, relocated to a pointer when loaded
    /* 04 */ u32 mTable; // likewise
};

class ModelAnimData {
public:
    /* 00 */ ModelAnimEntry *mFile;
    /* 04 */ ModelAnimFile *mAnims[5];
    /* 18 */ u8 mOwnsFile;
    /* 19 */ PAD(0x19, 0x1c);
    /* 1c */

    ModelAnimData(const char *path);
    ModelAnimData(void *data);
    ~ModelAnimData();
    void CreateAnimFiles(); // creates the ModelAnimFile of every file entry
};

// Animation controller of a ModelInstance (0x60 bytes, ctor 020294e8).
class ModelAnim {
public:
    /* 00 (vtable) */
    /* 04 */ u32 mPaused;
    /* 08 */ u32 mLoop; // loop
    /* 0c */ s32 mFramePerFrame; // fx32 added to each channel's frame per step; negative plays backward
    /* 10 */ u32 mReachedEnd;
    /* 14 */ NitroModel *mNitroModel;
    /* 18 */ ModelAnimData *mAnimData;
    /* 1c */ ModelAnimFile *mAnimFiles[5];
    /* 30 */ NNSG3dAnmObj **mAnimObjs[5];
    /* 44 */ u8 *mAnimObjHandles[5];
    /* 58 */ u8 mAnimObjCounts[5];
    /* 5d */ u8 mSet;
    /* 5e */ PAD(0x5e, 0x60);
    /* 60 */

    ModelAnim(const void *data, NitroModel *model);
    virtual ~ModelAnim();
    void SetFrame(u32 value, u32 index); // index 5 = all channels
    void Init();
    BOOL Advance();
    void InitChannel(u32 channel, ModelAnimFile *anim, u8 *table);
    void ResetFrames(); // clears mReachedEnd, every channel to frame 0 (channel 0 also EnableAllJoints, channel 2
 // func_02031518 per entry)
    s32 GetFrameCountForSet(u32 set);
    void StepAnimObjAndRecordEnd(NNSG3dAnmObj *obj);
    BOOL StepAnimObj(NNSG3dAnmObj *obj);
    void FreeAnimObjs();
    void FreeAnimData();
    void EnableAllJoints();
    NNSG3dAnmObj *GetAnimObj(u32 channel);
    NNSG3dAnmObj *GetAnimObjForSet(u32 channel, u32 set);
    void SelectSet(u32 set);
};

// Render data of a ModelInstance (the model file object: only the pointer at +04 is used outside this module).
typedef ModelFile ModelInstanceData;

// ModelInstance::mOwnFlags bits: what ~ModelInstance frees besides the instance (0 = nothing).
#define MODEL_OWN_ANIM 1 // delete mAnim
#define MODEL_OWN_FILE 2 // mModelFile->Release() and delete
#define MODEL_OWN_TEXTURE 4 // mModelFile->mTexture->Release() and delete
#define MODEL_OWN_ANIM_DATA 8 // mAnim->FreeAnimData()
#define MODEL_OWN_ALL (MODEL_OWN_ANIM | MODEL_OWN_FILE | MODEL_OWN_TEXTURE | MODEL_OWN_ANIM_DATA)

// A drawable instance of an NSBMD model; deleted through its virtual destructor.
class ModelInstance {
public:
    /* 00 (vtable) */
    /* 04 */ u8 mRenderObj[0x2c]; // NNSG3dRenderObj
    /* 30 */ ModelInstance *mUserData;
    /* 34 */ PAD(0x34, 0x38);
    /* 38 */ void *mNodeStore;
    /* 3c */ u32 mMatStore;
    /* 40 */ PAD(0x40, 0x58);
    /* 58 */ ModelFile *mModelFile;
    /* 5c */ ModelAnim *mAnim;
    /* 60 */ NNSG3dAnmObj *mExtraAnim;
    /* 64 */ MtxFx43
        *mCallbackMtx; // StoreCallbackMtx writes entry -1 (before the array) when rs->mFlags & 0x10 is clear
    /* 68 */ u8 mOwnFlags;
    /* 69 */ u8 mUseBoxTest;
    /* 6a */ u8 mAnimStarted;
    /* 6b */ u8 mCallbackMtxStored;
    /* 6c */

    ModelInstance(ModelFile *model);
    virtual ~ModelInstance();
    BOOL AdvanceAnim();
    BOOL AdvanceExtraAnim();
    void SetAnim(ModelAnim *anim);
    void StartAnim(u32 animSet, u32 loop);
    void StartAnimWithIncrement(u32 animSet, u32 loop, fx32 framePerFrame);
    void SetAnimFrame(s32 frame); // sets the animation frame of all five channels
    s32 GetAnimFrame();
    void DetachAllAnims();
    s32 IsAnimFinished();
    void AttachExtraAnim(NNSG3dAnmObj *obj);
    void DetachExtraAnim();
    static void StoreCallbackMtx(NNSG3dRS *rs);
    void EnableCallbackMtx();
    void DisableCallbackMtx();
    MtxFx43 *GetCallbackMtx(s32 index);
    BOOL BoxTest();
    BOOL Draw(MtxFx43 *mtx, VecFx32 *scale);
};

struct NNSG3dResTex;

// Base of the texture file object (ctor 02028308), 0x1c bytes.
class TextureFile {
public:
    /* 00 */ void *mFile;
    /* 04 */ NNSG3dResTex *mTex;
    /* 08 */ u32 mLoaded;
    /* 0c */ u32 mTexHandle;
    /* 10 */ u32 m4x4Handle;
    /* 14 */ u32 mPlttHandle;
    /* 18 */ u8 mOwnsFile;
    /* 19 */ PAD(0x19, 0x1c);
    /* 1c */

    TextureFile();
    void FreeFile();
    BOOL LoadData(void *file);
    void Release(); // release VRAM and file
    void FreeVram(); // free VRAM
    void AllocVramAndUpload(); // allocate VRAM and upload
    void UploadTextures();
    void UploadPalettes();
    BOOL LoadTextureFile(const char *name, const char *file, u32 size); // upload part of the textures from file.ntft
    BOOL UploadNamedTexture(const char *name, void *data, u32 size);
    BOOL LoadPaletteFile(const char *name, const char *file, u32 size); // upload a palette from file.ntfp
    BOOL UploadNamedPalette(const char *name, void *data, u32 size);
};

// An NSBTX texture file (0x1c bytes).
class NitroTexture : public TextureFile {
public:
    NitroTexture(const char *name) {
        Load(name);
    }
    void Load(const char *name);
};

// Base of the model file object (ctor 020289c8), 0x10 bytes.
class ModelFile {
public:
    /* 00 */ void *mFile;     // NSBMD file data
    /* 04 */ void *mResModel;   // NNSG3dResMdl in the file
    /* 08 */ TextureFile *mTexture; // texture bound to the model
    /* 0c */ u8 mOwnsFile;
    /* 0d */ PAD(0x0d, 0x10);
    /* 10 */

    ModelFile();
    ModelInstance *CreateInstance(ModelAnim *anim);
    void BindTexture(TextureFile *texture);
    BOOL Load(const char *name, TextureFile *texture);
    BOOL LoadData(void *file, TextureFile *texture);
    BOOL LoadAndSetupResFile(const char *name);
    void Release();
};

// An NSBMD model file (0x10 bytes).
class NitroModel : public ModelFile {
public:
    NitroModel() {}
    NitroModel(const char *name, TextureFile *texture) {
        Load(name, texture);
    }
};
