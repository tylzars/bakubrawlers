#pragma once

#include "global.h"
#include "types.h"

// One entry of a sound table: two ids, negative when unused.
struct SoundEntry {
    /* 0 */ s16 mGroupOrSeqArcId; // mSeqTable: the group NNS_SndArcLoadGroup loads; mSeqArcTable: first id of the pair
    /* 2 */ s16 mSeqId; // mSeqTable: the id NNS_SndArcPlayerStartSeq starts; mSeqArcTable: second id of the pair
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
    void SetVolume(u32 volume);
    void LoadAndStartSeq(u32 seqIndex); // each step is skipped for a negative id or when seqIndex is already mSeqIndex
    void LoadSeqGroup(u32 seqIndex); // NNS_SndArcLoadGroup(mSeqTable[seqIndex].mGroupOrSeqArcId); skipped when that is
                                     // < 0 or seqIndex is mSeqIndex
    void StartSeq(u32 seqIndex);
    void StopSeq(u32 fadeFrames);
    void SetSeqVolume(s32 volume);
    void LoadSoundGroup(u32 groupId); // SetArcReadChunk(0x8000), then NNS_SndArcLoadGroup(groupId, mHeap)
    void StartSeqArc(u32 seqArcIndex);
    void StopSeqArcPlayerSounds(u32 fadeFrames);
    void SetSeqArcVolume(s32 volume);
};

// Sound helpers with C linkage that take the manager explicitly.
extern "C" void StopSeqArc(SoundManager *manager, u32 seqArcIndex, u32 fadeFrames);
extern "C" int CountSeqArcSounds(SoundManager *manager, u32 seqArcIndex);
extern "C" void SetSeqArcPitch(SoundManager *manager, s16 pitch);
