// NitroSystem sound library: players, player heaps, sound slots and the per-frame sound update.
#include <nnsys/private/nns_snd_arc.h>

SndSound sSeqPlayer[16];

static inline int HandleIsValid(SndHandle *h) {
    return h->sound != 0;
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

void StopHandleSound(SndHandle *h, u32 fade) {
    NNSi_SndPlayerStopSeq(h->sound, fade);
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

void StopSoundsWithIdPair(int a, int b, u32 fade) {   // stop every sound with this id pair
    int i;
    for (i = 0; i < 16; i++) {
        SndSound *s = &sSeqPlayer[i];
        if (s->status != 0 && s->kind == 2 && s->idA == a && s->idB == b) {
            NNSi_SndPlayerStopSeq(s, fade);
        }
    }
}

void NNS_SndHandleInit(SndHandle *h) {
    h->sound = 0;
}

void NNS_SndHandleReleaseSeq(SndHandle *h) {
    if (h->sound == 0) {
        return;
    }
    h->sound->handle = 0;
    h->sound = 0;
}

int CountSoundsWithIdPair(int a, int b) {   // number of live sounds with this id pair
    int n = 0;
    SndSound *s = NNS_FndGetNextListObject(&sPrioList, 0);
    while (s != 0) {
        if (s->kind == 2 && s->idA == a && s->idB == b) {
            n++;
        }
        s = NNS_FndGetNextListObject(&sPrioList, s);
    }
    return n;
}

void NNS_SndPlayerSetVolume(SndHandle *h, u8 v) {
    if (h->sound != 0) {
        h->sound->volB = v;
    }
}

void NNS_SndPlayerSetInitialVolume(SndHandle *h, u8 v) {
    if (h->sound != 0) {
        h->sound->volA = v;
    }
}

void NNS_SndPlayerSetChannelPriority(SndHandle *h, u32 a) {
    if (h->sound == 0) {
        return;
    }
    SND_SetPlayerChannelPriority(h->sound->channel, a);
}

void NNS_SndPlayerSetTrackPitch(SndHandle *h, u32 a, int b) {
    if (h->sound == 0) {
        return;
    }
    SND_SetTrackPitch(h->sound->channel, a, b);
}

void NNS_SndPlayerSetSeqNo(SndHandle *h, u32 id) {   // tag the sound with a single id
    if (h->sound == 0) {
        return;
    }
    h->sound->kind = 1;
    h->sound->idA = id;
}

void NNS_SndPlayerSetSeqArcNo(SndHandle *h, u32 a, u32 b) {   // tag the sound with an id pair
    if (h->sound == 0) {
        return;
    }
    h->sound->kind = 2;
    h->sound->idA = a;
    h->sound->idB = b;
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

SndSound *NNSi_SndPlayerAllocSeqPlayer(SndHandle *h, u32 player, int prio) {   // allocate a sound slot for a handle
    SndPlayer *p = &sPlayer[player];
    SndSound *s = *(SndSound **) h;
    if (s != 0) {
        NNS_SndHandleReleaseSeq(h);
    }
    if (p->sounds.count >= p->maxSounds) {
        SndSound *old = NNS_FndGetNextListObject(&p->sounds, 0);
        if (old == 0) {
            return 0;
        }
        if (prio < old->priority) {
            return 0;
        }
        ForceStopSeq(old);
    }
    s = AllocSound(prio);
    if (s == 0) {
        return 0;
    }
    InsertSoundIntoPlayer(p, s);
    s->handle = h;
    h->sound = s;
    return s;
}

void NNSi_SndPlayerFreeSeqPlayer(SndSound *s) {
    ReleaseSound(s);
}

void NNSi_SndPlayerStartSeq(SndSound *s, u32 data, u32 offset, u32 bank) {   // start the sound's channel
    SndPlayer *p = s->player;
    SND_PrepareSeq(s->channel, data, offset, bank);
    if (p->heapSize != 0) {
        SND_SetTrackAllocatableChannel(s->channel, 0xffff, p->heapSize);
    }
    ResetSound(s);
    s->tick = SND_GetCurrentCommandTag();
    s->pending = 1;
    s->status = 1;
}

void NNSi_SndPlayerStopSeq(SndSound *s, u32 fade) {   // stop a sound, optionally fading out
    if (s == 0 || s->status == 0) {
        return;
    }
    if (fade == 0) {
        ForceStopSeq(s);
        return;
    }
    NNSi_SndFaderSet(&s->ramp, 0, fade);
    SetSoundPriority(s, 0);
    s->status = 2;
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

void ResetSound(SndSound *s) {   // reset a slot to defaults
    s->pad2e = 0;
    s->started = 0;
    s->pending = 0;
    s->kind = 0;
    s->volume = 0;
    s->volA = 0x7f;
    s->volB = 0x7f;
    NNSi_SndFaderInit(&s->ramp);
    NNSi_SndFaderSet(&s->ramp, 0x7f00, 1);
}

void InsertSoundIntoPlayer(SndPlayer *p, SndSound *s) {   // insert into the player's priority-ordered list
    SndSound *o;
    for (o = NNS_FndGetNextListObject(&p->sounds, 0); o != 0; o = NNS_FndGetNextListObject(&p->sounds, o)) {
        if (s->priority < o->priority) {
            break;
        }
    }
    NNS_FndInsertListObject(&p->sounds, o, s);
    s->player = p;
}

void InsertSoundIntoUsedList(SndSound *s) {   // insert into the global active list
    SndSound *o;
    for (o = NNS_FndGetNextListObject(&sPrioList, 0); o != 0; o = NNS_FndGetNextListObject(&sPrioList, o)) {
        if (s->priority < o->priority) {
            break;
        }
    }
    NNS_FndInsertListObject(&sPrioList, o, s);
}

SndPlayer sPlayer[32];

NNSFndList sPrioList;

NNSFndList sFreeList;
