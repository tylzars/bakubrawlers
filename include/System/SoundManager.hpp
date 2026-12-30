#pragma once

#include "global.h"
#include "types.h"

// One entry of a sound table: two ids, negative when unused.
struct SoundEntry {
    /* 0 */ s16 mUnk_00; // mSeqTable: the group NNS_SndArcLoadGroup loads; mSeqArcTable: first id of the pair
    /* 2 */ s16 mUnk_02; // mSeqTable: the id NNS_SndArcPlayerStartSeq starts; mSeqArcTable: second id of the pair
    /* 4 */
};

// Global sound player, constructed on first use and destroyed at exit.
class SoundManager {
public:
    /* 00 */ const SoundEntry *mSeqTable;
    /* 04 */ const SoundEntry *mSeqArcTable;
    /* 08 */ u8 mArchive[0x94]; // archive state (NNSSndArc)
    /* 9c */ u32 mHeap;
    /* a0 */ u32 mSeqSndHandle; // sound handle
    /* a4 */ u32 mSeqArcSndHandle; // handle of the sound StartSeqArc started
    /* a8 */ s32 mSeqIndex;
    /* ac */ u8
        mSeqArcPlayerIndex; // Init passes it to NNS_SndPlayerSetPlayableSeqCount before it copies gSeqArcPlayerIndex in
    /* ad */ u8 mSeqArcVolume;
    /* ae */ u8 mSeqVolume;
    /* af */ PAD(0xaf, 0xb0);
    /* b0 */

#ifdef GAME_SINGLETON_CTORS
    // As Game.cpp saw the class: an empty constructor, so its copies of the singleton objects join guard first.
    SoundManager() {}
#endif
    ~SoundManager();

    static SoundManager &Get() {
        static SoundManager instance;
        return instance;
    }

    void Init();
    void Update();
    void RestoreHeapState(); // NNS_SndHeapLoadState(mHeap, 1); also sets mSeqIndex = -1
    void func_020245c4(u32 unk1);
    void LoadAndStartSeq(u32 unk1); // each step is skipped for a negative id or when unk1 is already mSeqIndex
    void LoadSeqGroup(
        u32 unk1); // NNS_SndArcLoadGroup(mSeqTable[unk1].mUnk_00); skipped when that is < 0 or unk1 is mSeqIndex
    void StartSeq(u32 unk1);
    void StopSeq(u32 fadeFrames);
    void SetSeqVolume(s32 unk1);
    void LoadSoundGroup(u32 unk1); // SetArcReadChunk(0x8000), then NNS_SndArcLoadGroup(unk1, mHeap)
    void StartSeqArc(u32 unk1);
    void StopSeqArcPlayerSounds(u32 unk1);
    void SetSeqArcVolume(s32 unk1);
};

// Sound helpers with C linkage that take the manager explicitly.
extern "C" void StopSeqArc(SoundManager *manager, u32 unk1, u32 unk2);
extern "C" int CountSeqArcSounds(SoundManager *manager, u32 unk1);
extern "C" void func_020247fc(SoundManager *manager, s16 unk1);
