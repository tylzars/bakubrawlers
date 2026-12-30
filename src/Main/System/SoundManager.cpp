#include "System/SoundManager.hpp"

// NitroSystem sound library, addresses in the main module.
extern "C" void InitSnd();
extern "C" void UpdateSnd();
extern "C" void func_020367b0(u32 volume);
extern "C" u32 CreateSndHeap(void *buffer, u32 size);
extern "C" void OpenSndArc(void *arc, const char *path, u32 heap, u32 unk);
extern "C" void InitWavStrms(u32 a, u32 heap);
extern "C" void InitPlayersFromArc(u32 heap);
extern "C" void LoadGroup(s32 id, u32 heap);
extern "C" void RecordSndHeapState(u32 heap);
extern "C" void InitSndHandle(void *handle);
extern "C" void SetPlayerMaxSounds(u32 a, u32 b);
extern "C" void RestoreSndHeapState(u32 heap, u32 a);
extern "C" void StopHandleSound(void *handle, u32 fadeFrames);
extern "C" void StartSeqFromInfo(void *handle, s32 id);
extern "C" void SetArcReadChunk(u32 a);
extern "C" void func_02039090(void *handle, u32 a, s32 b, s32 c, s32 d, s32 e);
extern "C" void StopPlayerSounds(u32 a, u32 b);
extern "C" void StopSoundsWithIdPair(s32 a, s32 b, u32 c);
extern "C" int CountSoundsWithIdPair(s32 a, s32 b);
extern "C" void SetHandleVolB(void *handle, s32 a);
extern "C" void func_02036b88(void *handle, u32 a, s32 b);

extern const u32 gSeqArcPlayerIndex[2] = {0, 0}; // the second is never read
extern const SoundEntry gSeqTable[2] = {{1, 0}, {5, 1}};
extern const SoundEntry gSeqArcTable[113] = {
    {0, 0},  {0, 1},  {0, 2},  {4, 0},  {4, 1},  {0, 3},  {4, 2},  {2, 17}, {0, 20}, {0, 4},  {3, 1},  {3, 2},  {3, 3},
    {3, 4},  {4, 3},  {4, 4},  {4, 5},  {3, 0},  {1, 0},  {1, 1},  {1, 2},  {1, 3},  {1, 4},  {1, 5},  {0, 8},  {1, 6},
    {1, 7},  {1, 8},  {1, 9},  {1, 10}, {1, 11}, {1, 12}, {1, 13}, {1, 14}, {1, 15}, {2, 0},  {2, 16}, {2, 1},  {2, 2},
    {2, 3},  {2, 4},  {2, 5},  {2, 6},  {2, 7},  {2, 8},  {2, 9},  {2, 10}, {2, 11}, {2, 12}, {2, 13}, {2, 14}, {2, 15},
    {0, 5},  {0, 6},  {4, 6},  {4, 7},  {4, 8},  {4, 9},  {4, 10}, {4, 11}, {4, 12}, {4, 13}, {4, 14}, {4, 15}, {4, 16},
    {4, 17}, {4, 18}, {4, 19}, {1, 16}, {1, 17}, {1, 18}, {1, 19}, {1, 20}, {1, 21}, {1, 22}, {1, 23}, {1, 24}, {1, 25},
    {1, 26}, {1, 27}, {1, 28}, {1, 29}, {1, 30}, {1, 31}, {1, 32}, {1, 33}, {1, 34}, {1, 35}, {0, 7},  {4, 20}, {4, 21},
    {4, 22}, {4, 23}, {4, 24}, {4, 25}, {4, 26}, {4, 27}, {4, 28}, {4, 29}, {4, 30}, {4, 31}, {0, 9},  {0, 10}, {0, 11},
    {0, 12}, {0, 13}, {0, 14}, {0, 15}, {0, 16}, {0, 17}, {0, 18}, {0, 19}, {4, 32},
};

u32 gSoundHeapBuffer[0x139000 / sizeof(u32)] __attribute__((aligned(32)));

void SoundManager::Init() {
    InitSnd();
    func_020245c4(0x32);
    mHeap = CreateSndHeap(gSoundHeapBuffer, 0x139000);
    OpenSndArc(mArchive, "/Snd/sound_data.sdat", mHeap, 0);
    mSeqTable = gSeqTable;
    mSeqArcTable = gSeqArcTable;
    InitWavStrms(1, mHeap);
    InitPlayersFromArc(mHeap);
    LoadGroup(0, mHeap);
    RecordSndHeapState(mHeap);
    InitSndHandle(&mSeqSndHandle);
    InitSndHandle(&mSeqArcSndHandle);
    SetPlayerMaxSounds(mSeqArcPlayerIndex, 8);
    mSeqIndex = -1;
    mSeqArcPlayerIndex = gSeqArcPlayerIndex[0];
    mSeqArcVolume = 0x7f;
    mSeqVolume = 0x7f;
}

void SoundManager::Update() {
    UpdateSnd();
}

void SoundManager::RestoreHeapState() {
    RestoreSndHeapState(mHeap, 1);
    mSeqIndex = -1;
}

void SoundManager::func_020245c4(u32 unk1) {
    func_020367b0(unk1);
}

void SoundManager::LoadAndStartSeq(u32 unk1) {
    LoadSeqGroup(unk1);
    StartSeq(unk1);
}

void SoundManager::LoadSeqGroup(u32 unk1) {
    s16 id = mSeqTable[unk1].mUnk_00;
    if (id < 0) {
        return;
    }
    if (unk1 == mSeqIndex) {
        return;
    }
    LoadGroup(id, mHeap);
}

void SoundManager::StartSeq(u32 unk1) {
    if (mSeqTable[unk1].mUnk_02 < 0) {
        return;
    }
    if (unk1 == mSeqIndex) {
        return;
    }
    StopHandleSound(&mSeqSndHandle, 1);
    StartSeqFromInfo(&mSeqSndHandle, mSeqTable[unk1].mUnk_02);
    SetSeqVolume(0x7f);
    mSeqIndex = unk1;
}

void SoundManager::StopSeq(u32 fadeFrames) {
    StopHandleSound(&mSeqSndHandle, fadeFrames);
    mSeqIndex = -1;
}

void SoundManager::SetSeqVolume(s32 unk1) {
    SetHandleVolB(&mSeqSndHandle, mSeqVolume * unk1 / 0x7f);
}

void SoundManager::LoadSoundGroup(u32 unk1) {
    SetArcReadChunk(0x8000);
    LoadGroup(unk1, mHeap);
}

void SoundManager::StartSeqArc(u32 unk1) {
    const SoundEntry *table = mSeqArcTable;
    if (table[unk1].mUnk_02 >= 0 && table[unk1].mUnk_00 >= 0) {
        func_02039090(&mSeqArcSndHandle, mSeqArcPlayerIndex, -1, -1, table[unk1].mUnk_00, table[unk1].mUnk_02);
        SetSeqArcVolume(0x7f);
    }
}

void SoundManager::StopSeqArcPlayerSounds(u32 unk1) {
    StopPlayerSounds(mSeqArcPlayerIndex, unk1);
}

extern "C" void StopSeqArc(SoundManager *manager, u32 unk1, u32 unk2) {
    const SoundEntry *table = manager->mSeqArcTable;
    if (table[unk1].mUnk_02 >= 0 && table[unk1].mUnk_00 >= 0) {
        StopSoundsWithIdPair(table[unk1].mUnk_00, table[unk1].mUnk_02, unk2);
    }
}

extern "C" int CountSeqArcSounds(SoundManager *manager, u32 unk1) {
    const SoundEntry *table = manager->mSeqArcTable;
    if (table[unk1].mUnk_02 < 0) {
        return 0;
    }
    if (table[unk1].mUnk_00 < 0) {
        return 0;
    }
    return (u8) CountSoundsWithIdPair(table[unk1].mUnk_00, table[unk1].mUnk_02);
}

void SoundManager::SetSeqArcVolume(s32 unk1) {
    SetHandleVolB(&mSeqArcSndHandle, mSeqArcVolume * unk1 / 0x7f);
}

extern "C" void func_020247fc(SoundManager *manager, s16 unk1) {
    func_02036b88(&manager->mSeqArcSndHandle, 0xffff, unk1);
}
