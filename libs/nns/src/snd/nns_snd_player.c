// NitroSystem sound library: players, player heaps, sound slots and the per-frame sound update.
#include <nnsys/private/nns_snd_arc.h>

SndSound sSeqPlayer[16];

static inline int HandleIsValid(SndHandle *handle) {
    return handle->sound != 0;
}
extern SndPlayer sPlayer[32];
extern SndSound sSeqPlayer[16];
extern NNSFndList sFreeList;
extern NNSFndList sPrioList;


void NNS_SndPlayerSetPlayableSeqCount(int player, int count) {
    sPlayer[player].maxSounds = (u16) count;
}

void NNS_SndPlayerSetAllocatableChannel(int player, int size) {
    sPlayer[player].heapSize = size;
}

int NNS_SndPlayerCreateHeap(int player, SndHeap *heap, u32 size) {
    SndPlayerHeapBlk *b = NNS_SndHeapAlloc(heap, size + 0x14, PlayerHeapFreeCallback, 0, 0);
    if (b == 0) {
        return 0;
    }
    b->owner = 0;
    b->player = player;
    b->heap = 0;
    {
        SndHeap *h = NNS_SndHeapCreate((u8 *) b + 0x14, size);
        if (h == 0) {
            return 0;
        }
        b->heap = h;
    }
    NNS_FndAppendListObject(&sPlayer[player].heaps, b);
    return 1;
}

void StopHandleSound(SndHandle *handle, u32 fade) {
    NNSi_SndPlayerStopSeq(handle->sound, fade);
}

void StopPlayerSounds(u32 player, u32 fade) {   // stop every sound on a player
    int i;
    SndSound *s = sSeqPlayer;
    SndPlayer *p = &sPlayer[player];
    for (i = 0; i < 16; i++, s++) {
        if (s->status != 0 && s->player == p) {
            NNSi_SndPlayerStopSeq(s, fade);
        }
    }
}

void StopSoundsWithIdPair(int idA, int idB, u32 fade) {   // stop every sound with this id pair
    int i;
    for (i = 0; i < 16; i++) {
        SndSound *s = &sSeqPlayer[i];
        if (s->status != 0 && s->kind == 2 && s->idA == idA && s->idB == idB) {
            NNSi_SndPlayerStopSeq(s, fade);
        }
    }
}

void NNS_SndHandleInit(SndHandle *handle) {
    handle->sound = 0;
}

void NNS_SndHandleReleaseSeq(SndHandle *handle) {
    if (handle->sound == 0) {
        return;
    }
    handle->sound->handle = 0;
    handle->sound = 0;
}

int CountSoundsWithIdPair(int idA, int idB) {   // number of live sounds with this id pair
    int n = 0;
    SndSound *s = NNS_FndGetNextListObject(&sPrioList, 0);
    while (s != 0) {
        if (s->kind == 2 && s->idA == idA && s->idB == idB) {
            n++;
        }
        s = NNS_FndGetNextListObject(&sPrioList, s);
    }
    return n;
}

void NNS_SndPlayerSetVolume(SndHandle *handle, u8 volume) {
    if (handle->sound != 0) {
        handle->sound->volB = volume;
    }
}

void NNS_SndPlayerSetInitialVolume(SndHandle *handle, u8 volume) {
    if (handle->sound != 0) {
        handle->sound->volA = volume;
    }
}

void NNS_SndPlayerSetChannelPriority(SndHandle *handle, u32 priority) {
    if (handle->sound == 0) {
        return;
    }
    SND_SetPlayerChannelPriority(handle->sound->channel, priority);
}

void NNS_SndPlayerSetTrackPitch(SndHandle *handle, u32 trackMask, int pitch) {
    if (handle->sound == 0) {
        return;
    }
    SND_SetTrackPitch(handle->sound->channel, trackMask, pitch);
}

void NNS_SndPlayerSetSeqNo(SndHandle *handle, u32 id) {   // tag the sound with a single id
    if (handle->sound == 0) {
        return;
    }
    handle->sound->kind = 1;
    handle->sound->idA = id;
}

void NNS_SndPlayerSetSeqArcNo(SndHandle *handle, u32 seqArcNo, u32 index) {   // tag the sound with an id pair
    if (handle->sound == 0) {
        return;
    }
    handle->sound->kind = 2;
    handle->sound->idA = seqArcNo;
    handle->sound->idB = index;
}

void NNSi_SndPlayerInit(void) {   // reset the sound slots and players
    int i;
    NNS_FndInitList(&sPrioList, 0x14);
    NNS_FndInitList(&sFreeList, 0x14);
    for (i = 0; i < 16; i++) {
        sSeqPlayer[i].status = 0;
        sSeqPlayer[i].channel = i;
        NNS_FndAppendListObject(&sFreeList, &sSeqPlayer[i]);
    }
    for (i = 0; i < 32; i++) {
        NNS_FndInitList(&sPlayer[i].sounds, 0xc);
        NNS_FndInitList(&sPlayer[i].heaps, 0);
        sPlayer[i].volume = 0x7f;
        sPlayer[i].maxSounds = 1;
        sPlayer[i].heapSize = 0;
    }
}

extern const s16 gVolumeDecibelTable[];

void NNSi_SndPlayerMain(void) {   // per-frame update of every active sound
    u32 runningMask = SND_GetPlayerStatus();
    SndSound *s = NNS_FndGetNextListObject(&sPrioList, 0);
    if (s == 0) {
        return;
    }
    do {
        SndSound *next = NNS_FndGetNextListObject(&sPrioList, s);
        if (s->started == 0) {
            if (SND_IsFinishedCommandTag(s->tick) != 0) {
                s->started = 1;
            }
        }
        if (s->started != 0 && !(runningMask & (1 << s->channel))) {
            ReleaseSound(s);
        } else {
            s32 vol, vB, vA, vp;
            NNSi_SndFaderUpdate(&s->ramp);
            vB = gVolumeDecibelTable[s->volB];
            vA = gVolumeDecibelTable[s->volA];
            vp = gVolumeDecibelTable[s->player->volume];
            vol = gVolumeDecibelTable[NNSi_SndFaderGet(&s->ramp) >> 8];
            vol += vp + (vA + vB);
            if (vol < -0x8000) {
                vol = -0x8000;
            } else if (vol > 0x7fff) {
                vol = 0x7fff;
            }
            if (vol != s->volume) {
                SND_SetPlayerVolume(s->channel, vol);
                s->volume = vol;
            }
            if (s->status == 2 && NNSi_SndFaderIsFinished(&s->ramp) != 0) {
                ForceStopSeq(s);
            }
            if (s->pending != 0) {
                SND_StartPreparedSeq(s->channel);
                s->pending = 0;
            }
        }
        s = next;
    } while (s != 0);
}

SndSound *NNSi_SndPlayerAllocSeqPlayer(SndHandle *sndHandle, u32 player,
                                       int prio) {   // allocate a sound slot for a handle
    SndPlayer *sndPlayer = &sPlayer[player];
    SndSound *sndSound = *(SndSound **) sndHandle;
    if (sndSound != 0) {
        NNS_SndHandleReleaseSeq(sndHandle);
    }
    if (sndPlayer->sounds.count >= sndPlayer->maxSounds) {
        SndSound *old = NNS_FndGetNextListObject(&sndPlayer->sounds, 0);
        if (old == 0) {
            return 0;
        }
        if (prio < old->priority) {
            return 0;
        }
        ForceStopSeq(old);
    }
    sndSound = AllocSound(prio);
    if (sndSound == 0) {
        return 0;
    }
    InsertSoundIntoPlayer(sndPlayer, sndSound);
    sndSound->handle = sndHandle;
    sndHandle->sound = sndSound;
    return sndSound;
}

void NNSi_SndPlayerFreeSeqPlayer(SndSound *sound) {
    ReleaseSound(sound);
}

void NNSi_SndPlayerStartSeq(SndSound *sndSound, u32 data, u32 offset, u32 bank) {   // start the sound's channel
    SndPlayer *sndPlayer = sndSound->player;
    SND_PrepareSeq(sndSound->channel, data, offset, bank);
    if (sndPlayer->heapSize != 0) {
        SND_SetTrackAllocatableChannel(sndSound->channel, 0xffff, sndPlayer->heapSize);
    }
    ResetSound(sndSound);
    sndSound->tick = SND_GetCurrentCommandTag();
    sndSound->pending = 1;
    sndSound->status = 1;
}

void NNSi_SndPlayerStopSeq(SndSound *sndSound, u32 fade) {   // stop a sound, optionally fading out
    if (sndSound == 0 || sndSound->status == 0) {
        return;
    }
    if (fade == 0) {
        ForceStopSeq(sndSound);
        return;
    }
    NNSi_SndFaderSet(&sndSound->ramp, 0, fade);
    SetSoundPriority(sndSound, 0);
    sndSound->status = 2;
}

// Takes a player heap block for a SndSound (its +8 is heapBlk) and resets the block's heap.
SndHeap *NNSi_SndPlayerAllocHeap(u32 player, SndSound *sound) {
    SndPlayer *p = &sPlayer[player];
    SndPlayerHeapBlk *b = NNS_FndGetNextListObject(&p->heaps, 0);
    if (b == 0) {
        return 0;
    }
    NNS_FndRemoveListObject(&p->heaps, b);
    b->owner = sound;
    sound->heapBlk = b;
    NNS_SndHeapClear(b->heap);
    return b->heap;
}

void ResetSound(SndSound *sound) {   // reset a slot to defaults
    sound->pad2e = 0;
    sound->started = 0;
    sound->pending = 0;
    sound->kind = 0;
    sound->volume = 0;
    sound->volA = 0x7f;
    sound->volB = 0x7f;
    NNSi_SndFaderInit(&sound->ramp);
    NNSi_SndFaderSet(&sound->ramp, 0x7f00, 1);
}

void InsertSoundIntoPlayer(SndPlayer *sndPlayer, SndSound *sound) { // insert into the player's priority-ordered list
    SndSound *o;
    for (o = NNS_FndGetNextListObject(&sndPlayer->sounds, 0); o != 0;
         o = NNS_FndGetNextListObject(&sndPlayer->sounds, o)) {
        if (sound->priority < o->priority) {
            break;
        }
    }
    NNS_FndInsertListObject(&sndPlayer->sounds, o, sound);
    sound->player = sndPlayer;
}

void InsertSoundIntoUsedList(SndSound *sound) { // insert into the global active list
    SndSound *o;
    for (o = NNS_FndGetNextListObject(&sPrioList, 0); o != 0; o = NNS_FndGetNextListObject(&sPrioList, o)) {
        if (sound->priority < o->priority) {
            break;
        }
    }
    NNS_FndInsertListObject(&sPrioList, o, sound);
}

SndPlayer sPlayer[32];

NNSFndList sPrioList;

NNSFndList sFreeList;
