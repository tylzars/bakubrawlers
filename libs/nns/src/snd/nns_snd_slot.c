// NitroSystem sound library: sound slot allocation and player heap blocks.
#include <nnsys/private/nns_snd_arc.h>

extern SndPlayer sPlayer[32];
extern NNSFndList sPrioList;
extern NNSFndList sFreeList;


void ForceStopSeq(SndSound *s) {   // stop a sound and release its slot
    if (s->status == 2) {
        SND_SetPlayerVolume(s->channel, -723);
    }
    SND_StopSeq(s->channel);
    ReleaseSound(s);
}

SndSound *AllocSound(int prio) {   // allocate a sound slot, stealing a lower priority one if none is free
    SndSound *s = NNS_FndGetNextListObject(&sFreeList, 0);
    if (s == 0) {
        s = NNS_FndGetNextListObject(&sPrioList, 0);
        if (prio < s->priority) return 0;
        ForceStopSeq(s);
    }
    NNS_FndRemoveListObject(&sFreeList, s);
    s->priority = prio;
    InsertSoundIntoUsedList(s);
    return s;
}

void ReleaseSound(SndSound *s) {   // free a sound slot
    SndPlayer *p;
    if (s->handle != 0) {
        s->handle->sound = 0;
        s->handle = 0;
    }
    p = s->player;
    NNS_FndRemoveListObject(&p->sounds, s);
    s->player = 0;
    if (s->heapBlk != 0) {
        NNS_FndAppendListObject(&p->heaps, s->heapBlk);
        s->heapBlk->owner = 0;
        s->heapBlk = 0;
    }
    NNS_FndRemoveListObject(&sPrioList, s);
    NNS_FndAppendListObject(&sFreeList, s);
    s->status = 0;
}

void PlayerHeapFreeCallback(SndPlayerHeapBlk *b) {   // player heap block free callback
    if (b->heap == 0) return;
    NNS_SndHeapDestroy(b->heap);
    if (b->owner != 0) {
        b->owner->heapBlk = 0;
        return;
    }
    NNS_FndRemoveListObject(&sPlayer[b->player].heaps, b);
}

void SetSoundPriority(SndSound *s, u32 prio) {   // change a sound's priority and reinsert it
    SndPlayer *p = s->player;
    if (p != 0) {
        NNS_FndRemoveListObject(&p->sounds, s);
        s->player = 0;
    }
    NNS_FndRemoveListObject(&sPrioList, s);
    s->priority = prio;
    if (p != 0) InsertSoundIntoPlayer(p, s);
    InsertSoundIntoUsedList(s);
}
