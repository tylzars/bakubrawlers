#include "Battle/BattleBase.hpp"
#include "Battle/BattleMapTypes.hpp"
#include "Game/GameData.hpp"
#include "Graphics/Camera.hpp"
#include "Graphics/Model.hpp"
#include "Graphics/ModelTransform.hpp"
#include "System/FileSystem.hpp"
#include <nitro/mi.h>
#include <stdio.h>

BattleMapObjPart::~BattleMapObjPart() {
    ModelInstance *model = mModel;
    if (model) {
        model->mOwnFlags = (MODEL_OWN_ANIM | MODEL_OWN_FILE | MODEL_OWN_ANIM_DATA);
        delete model;
        mModel = 0;
    }
}

void BattleMapObjPart::LoadModel(TextureFile *texture, const char *nsbmd, const char *data, u32 animEnabled) {
    NitroModel *model = new NitroModel(nsbmd, texture);
    if (data != 0) {
        ModelAnimData *animData = new ModelAnimData(data);
        ModelAnim *anim = new ModelAnim(animData, model);
        mModel = model->CreateInstance(anim);
        mModel->StartAnimWithIncrement(0, 1, 0x1000);
        mAnimEnabled = animEnabled;
    } else {
        mModel = model->CreateInstance(0);
        mAnimEnabled = 0;
    }
}

BattleMapObj::BattleMapObj(int kind) {
    mKind = kind;
    MI_CpuClear32(this, 0x20);
    mCount = 0;
}

BattleMapObj::~BattleMapObj() {
    u8 i = 0;
    TextureFile *texture = mParts[0]->mModel->mModelFile->mTexture;
    do {
        BattleMapObjPart *part = mParts[i];
        if (part) {
            delete part;
        }
        i++;
    } while (i < 8);
    if (texture) {
        texture->Release();
        delete texture;
    }
}

void BattleMapObj::AddPart(const char *nsbtx, const char *nsbmd, const char *data, u32 useBoxTest) {
    mParts[mCount] = new BattleMapObjPart();
    mParts[mCount]->LoadFiles(nsbtx, nsbmd, data, 1);
    mParts[mCount]->mModel->mUseBoxTest = useBoxTest;
    mCount++;
}

void BattleMapObj::AddPartWithTexture(TextureFile *texture, const char *nsbmd, const char *data, u32 useBoxTest) {
    mParts[mCount] = new BattleMapObjPart();
    mParts[mCount]->LoadModel(texture, nsbmd, data, 1);
    mParts[mCount]->mModel->mUseBoxTest = useBoxTest;
    mCount++;
}

void BattleMapObj::AddTableParts(const BattleMapObjTable *table) {
    char path[0x20];
    char name[0x20];
    char data[0x20];
    sprintf(path, "%s.nsbtx", table->mEntries[0].mName);
    NitroTexture *texture = new NitroTexture(path);
    u8 i = 0;
    do {
        sprintf(name, "%s.nsbmd", table->mEntries[i].mName);
        const BattleMapObjEntry *entry = &table->mEntries[i];
        if (entry->mHasData != 0) {
            sprintf(data, "%s_data.bin", table->mEntries[i].mName);
            AddPartWithTexture(texture, name, data, table->mEntries[i].mFlag);
        } else {
            AddPartWithTexture(texture, name, 0, entry->mFlag);
        }
        i++;
    } while (i < table->mCount);
    texture->FreeFile();
}

extern const BattleMapObjEntry gMapObjEntriesToy[1] = {
    {"00_Toy", 0, 1},
};

extern const BattleMapObjEntry gMapObjEntriesPyrus[6] = {
    {"Pyrus", 0, 1},       {"Pyrus_sky", 0, 1},   {"pyr_haichi0", 1, 1},
    {"pyr_haichi1", 1, 1}, {"pyr_haichi2", 1, 1}, {"pyr_haichi3", 1, 1},
};

extern const BattleMapObjEntry gMapObjEntriesAquos[6] = {
    {"aquos", 0, 1}, {"Aquos_sky", 0, 1}, {"Aqu_bg1", 1, 1}, {"Aqu_bg2", 1, 1}, {"Aqu_bg3", 1, 1}, {"Aqu_bg4", 1, 1},
};

extern const BattleMapObjEntry gMapObjEntriesVentus[2] = {
    {"ventus", 0, 1},
    {"ventus_sky", 0, 1},
};

extern const BattleMapObjEntry gMapObjEntriesSubterra[6] = {
    {"subterra", 0, 1},     {"Subterra_fl", 1, 1},  {"Subterra_bg1", 1, 1},
    {"Subterra_bg2", 1, 1}, {"Subterra_bg3", 1, 1}, {"Subterra_bg4", 1, 1},
};

extern const BattleMapObjEntry gMapObjEntriesHaos[7] = {
    {"Haos", 0, 0},     {"haos_sky", 0, 1}, {"haos_cris", 0, 1}, {"haos_bg1", 1, 0},
    {"haos_bg2", 1, 0}, {"haos_bg3", 1, 0}, {"haos_bg4", 1, 0},
};

extern const BattleMapObjEntry gMapObjEntriesDarkus[7] = {
    {"Darkus", 0, 1},   {"Dark_uzu01", 1, 1}, {"Dark_uzu02", 1, 1}, {"Dark_bg1", 1, 1},
    {"Dark_bg2", 1, 1}, {"Dark_bg3", 1, 1},   {"Dark_bg4", 1, 1},
};

extern const BattleMapObjEntry gMapObjEntriesAnime[1] = {
    {"anime", 0, 1},
};

extern const BattleMapObjEntry gMapObjEntriesToyThrow[1] = {
    {"Toythrow_00", 0, 1},
};

extern const BattleMapObjEntry gMapObjEntriesPyrusThrow[2] = {
    {"Pyrusthrow_00", 0, 1},
    {"Pyrus_sky", 0, 1},
};

extern const BattleMapObjEntry gMapObjEntriesAquosThrow[3] = {
    {"aquosthrow_00", 0, 1},
    {"aquosthrow_obj", 1, 1},
    {"aqu_throwsky", 0, 1},
};

extern const BattleMapObjEntry gMapObjEntriesVentusThrow[2] = {
    {"ventusthrow_00", 0, 1},
    {"ventus_skyth", 0, 1},
};

extern const BattleMapObjEntry gMapObjEntriesSubterraThrow[2] = {
    {"Subtethrow_00", 0, 1},
    {"subterra_majin", 1, 1},
};

extern const BattleMapObjEntry gMapObjEntriesHaosThrow[2] = {
    {"Haosthrow_00", 0, 1},
    {"Haosthrow_tig", 0, 1},
};

extern const BattleMapObjEntry gMapObjEntriesDarkusThrow[1] = {
    {"Darkusthrow_00", 0, 1},
};

extern const BattleMapObjEntry gMapObjEntriesAnimeThrow[1] = {
    {"animethrow", 0, 1},
};

extern const BattleMapObjTable gMapObjKindTables[8] = {
    {1, gMapObjEntriesToy},      {6, gMapObjEntriesPyrus}, {6, gMapObjEntriesAquos},  {2, gMapObjEntriesVentus},
    {6, gMapObjEntriesSubterra}, {7, gMapObjEntriesHaos},  {7, gMapObjEntriesDarkus}, {1, gMapObjEntriesAnime},
};

extern const BattleMapObjTable gMapObjFieldTables[8] = {
    {1, gMapObjEntriesToyThrow},    {2, gMapObjEntriesPyrusThrow},    {3, gMapObjEntriesAquosThrow},
    {2, gMapObjEntriesVentusThrow}, {2, gMapObjEntriesSubterraThrow}, {2, gMapObjEntriesHaosThrow},
    {1, gMapObjEntriesDarkusThrow}, {1, gMapObjEntriesAnimeThrow},
};

void BattleMapObj::Load() {
    ChangeDir("/Game/Battle/3d/Map");
    switch (mKind) {
        case MAP_OBJ_KIND_THROWFIELD00:
            AddPart("throwfield00.nsbtx", "throwfield00.nsbmd", "throwfield00_data.bin", 1);
            break;
        case MAP_OBJ_KIND_THROWFIELD01:
            AddPart("throwfield01.nsbtx", "throwfield01.nsbmd", "throwfield01_data.bin", 0);
            break;
        case MAP_OBJ_KIND_REALPOP:
            AddPart("realpop.nsbtx", "realpop.nsbmd", 0, 0);
            break;
        case MAP_OBJ_KIND_COMMANDFILED0:
            AddPart("commandfiled0.nsbtx", "commandfiled0.nsbmd", "commandfiled0_data.bin", 0);
            break;
        case MAP_OBJ_KIND_FIELD_TABLE:
            AddTableParts(&gMapObjFieldTables[gGameData.mFieldId]);
            break;
        default:
            AddTableParts(&gMapObjKindTables[mKind]);
            break;
    }
    ChangeDir("/");
}

void BattleMapObj::Draw() {
    if (mKind == MAP_OBJ_KIND_THROWFIELD00) {
        MtxFx43 *camera = NNS_G3dGlbGetInvV();
        MtxFx43 mtx = gIdentityMtx43;
        VecFx32 scale = {0x1000, 0x1000, 0x1000};
        VecFx32 offset = {0, 0, -0x12c000};
        mtx = gIdentityMtx43;
        MTX_SetTranslation43(&mtx, &offset);
        MTX_Concat43(&mtx, camera, &mtx);
        mParts[0]->mModel->AdvanceAnim();
        mParts[0]->mModel->Draw(&mtx, &scale);
    } else {
        if (mCount != 0) {
            u8 i = 0;
            do {
                mParts[i]->DrawInstance();
                i++;
            } while (i < mCount);
        }
    }
}
