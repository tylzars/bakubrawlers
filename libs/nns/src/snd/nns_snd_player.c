// NitroSystem sound library: players, player heaps, sound slots and the per-frame sound update.
#include <nnsys/private/nns_snd_arc.h>

SndSound data_02213a24[16];

static inline int HandleIsValid(SndHandle *h) {
    return h->sound != 0;
}
extern SndPlayer data_02213e64[32];
extern SndSound data_02213a24[16];
extern NNSFndList data_02213a0c;
extern NNSFndList data_02213a18;


void SetPlayerMaxSounds(int player, int count) {
    data_02213e64[player].maxSounds = (u16) count;
}

void func_02036938(int player, int size) {
    data_02213e64[player].heapSize = size;
}

int CreatePlayerHeap(int player, SndHeap *heap, u32 size) {
    SndPlayerHeapBlk *b = AllocSndHeapBlock(heap, size + 0x14, PlayerHeapFreeCallback, 0, 0);
    if (b == 0) {
        return 0;
    }
    b->owner = 0;
    b->player = player;
    b->heap = 0;
    {
        SndHeap *h = CreateSndHeap((u8 *) b + 0x14, size);
        if (h == 0) {
            return 0;
        }
        b->heap = h;
    }
    NNS_FndAppendListObject(&data_02213e64[player].heaps, b);
    return 1;
}

void StopHandleSound(SndHandle *h, u32 fade) {
    StopSndSound(h->sound, fade);
}

void StopPlayerSounds(u32 player, u32 fade) {   // stop every sound on a player
    int i;
    SndSound *s = data_02213a24;
    SndPlayer *p = &data_02213e64[player];
    for (i = 0; i < 16; i++, s++) {
        if (s->status != 0 && s->player == p) {
            StopSndSound(s, fade);
        }
    }
}

void StopSoundsWithIdPair(int a, int b, u32 fade) {   // stop every sound with this id pair
    int i;
    for (i = 0; i < 16; i++) {
        SndSound *s = &data_02213a24[i];
        if (s->status != 0 && s->kind == 2 && s->idA == a && s->idB == b) {
            StopSndSound(s, fade);
        }
    }
}

void InitSndHandle(SndHandle *h) {
    h->sound = 0;
}

void DetachSndHandle(SndHandle *h) {
    if (h->sound == 0) {
        return;
    }
    h->sound->handle = 0;
    h->sound = 0;
}

int CountSoundsWithIdPair(int a, int b) {   // number of live sounds with this id pair
    int n = 0;
    SndSound *s = NNS_FndGetNextListObject(&data_02213a18, 0);
    while (s != 0) {
        if (s->kind == 2 && s->idA == a && s->idB == b) {
            n++;
        }
        s = NNS_FndGetNextListObject(&data_02213a18, s);
    }
    return n;
}

void SetHandleVolB(SndHandle *h, u8 v) {
    if (h->sound != 0) {
        h->sound->volB = v;
    }
}

void SetHandleVolA(SndHandle *h, u8 v) {
    if (h->sound != 0) {
        h->sound->volA = v;
    }
}

void func_02036b68(SndHandle *h, u32 a) {
    if (h->sound == 0) {
        return;
    }
    SND_SetPlayerChannelPriority(h->sound->channel, a);
}

void func_02036b88(SndHandle *h, u32 a, int b) {
    if (h->sound == 0) {
        return;
    }
    SND_SetTrackPitch(h->sound->channel, a, b);
}

void SetHandleId(SndHandle *h, u32 id) {   // tag the sound with a single id
    if (h->sound == 0) {
        return;
    }
    h->sound->kind = 1;
    h->sound->idA = id;
}

void SetHandleIdPair(SndHandle *h, u32 a, u32 b) {   // tag the sound with an id pair
    if (h->sound == 0) {
        return;
    }
    h->sound->kind = 2;
    h->sound->idA = a;
    h->sound->idB = b;
}

void InitSoundsAndPlayers(void) {   // reset the sound slots and players
    int i;
    NNS_FndInitList(&data_02213a18, 0x14);
    NNS_FndInitList(&data_02213a0c, 0x14);
    for (i = 0; i < 16; i++) {
        data_02213a24[i].status = 0;
        data_02213a24[i].channel = i;
        NNS_FndAppendListObject(&data_02213a0c, &data_02213a24[i]);
    }
    for (i = 0; i < 32; i++) {
        NNS_FndInitList(&data_02213e64[i].sounds, 0xc);
        NNS_FndInitList(&data_02213e64[i].heaps, 0);
        data_02213e64[i].volume = 0x7f;
        data_02213e64[i].maxSounds = 1;
        data_02213e64[i].heapSize = 0;
    }
}

extern const s16 gVolumeDecibelTable[];

void UpdateSounds(void) {   // per-frame update of every active sound
    u32 runningMask = SND_GetPlayerStatus();
    SndSound *s = NNS_FndGetNextListObject(&data_02213a18, 0);
    if (s == 0) {
        return;
    }
    do {
        SndSound *next = NNS_FndGetNextListObject(&data_02213a18, s);
        if (s->started == 0) {
            if (SND_IsFinishedCommandTag(s->tick) != 0) {
                s->started = 1;
            }
        }
        if (s->started != 0 && !(runningMask & (1 << s->channel))) {
            ReleaseSound(s);
        } else {
            s32 vol, vB, vA, vp;
            AdvanceRamp(&s->ramp);
            vB = gVolumeDecibelTable[s->volB];
            vA = gVolumeDecibelTable[s->volA];
            vp = gVolumeDecibelTable[s->player->volume];
            vol = gVolumeDecibelTable[GetRampValue(&s->ramp) >> 8];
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
            if (s->status == 2 && IsRampDone(&s->ramp) != 0) {
                func_02037090(s);
            }
            if (s->pending != 0) {
                SND_StartPreparedSeq(s->channel);
                s->pending = 0;
            }
        }
        s = next;
    } while (s != 0);
}

SndSound *AllocHandleSound(SndHandle *h, u32 player, int prio) {   // allocate a sound slot for a handle
    SndPlayer *p = &data_02213e64[player];
    SndSound *s = *(SndSound **) h;
    if (s != 0) {
        DetachSndHandle(h);
    }
    if (p->sounds.count >= p->maxSounds) {
        SndSound *old = NNS_FndGetNextListObject(&p->sounds, 0);
        if (old == 0) {
            return 0;
        }
        if (prio < old->priority) {
            return 0;
        }
        func_02037090(old);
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

void func_02036ea8(SndSound *s) {
    ReleaseSound(s);
}

void StartSndSound(SndSound *s, u32 data, u32 offset, u32 bank) {   // start the sound's channel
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

void StopSndSound(SndSound *s, u32 fade) {   // stop a sound, optionally fading out
    if (s == 0 || s->status == 0) {
        return;
    }
    if (fade == 0) {
        func_02037090(s);
        return;
    }
    StartRamp(&s->ramp, 0, fade);
    SetSoundPriority(s, 0);
    s->status = 2;
}

// Takes a player heap block for a SndSound (its +8 is heapBlk) and resets the block's heap.
SndHeap *TakePlayerHeap(u32 player, SndSound *sound) {
    SndPlayer *p = &data_02213e64[player];
    SndPlayerHeapBlk *b = NNS_FndGetNextListObject(&p->heaps, 0);
    if (b == 0) {
        return 0;
    }
    NNS_FndRemoveListObject(&p->heaps, b);
    b->owner = sound;
    sound->heapBlk = b;
    ResetSndHeap(b->heap);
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
    ClearRamp(&s->ramp);
    StartRamp(&s->ramp, 0x7f00, 1);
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
    for (o = NNS_FndGetNextListObject(&data_02213a18, 0); o != 0; o = NNS_FndGetNextListObject(&data_02213a18, o)) {
        if (s->priority < o->priority) {
            break;
        }
    }
    NNS_FndInsertListObject(&data_02213a18, o, s);
}

SndPlayer data_02213e64[32];

NNSFndList data_02213a18;

NNSFndList data_02213a0c;
