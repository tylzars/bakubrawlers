// NitroSystem sound library: sound player setup from the archive and sound start helpers.
#include <nnsys/private/nns_snd_arc.h>
#include <nnsys/private/nns_snd_wavstrm.h>

typedef struct { u8 maxSounds; u8 pad1; u16 channels; u32 heapSize; } SndPlayerInfo;   // INFO player record
int NNS_SndArcPlayerSetup(SndHeap *heap) {   // set up the sound players from the archive
    int i;
    SndPlayerInfo *p;
    int j;
    NNS_SndArcGetCurrent();
    for (i = 0; i < 32; i++) {
        p = NNS_SndArcGetPlayerInfo(i);
        if (p == 0) continue;
        NNS_SndPlayerSetPlayableSeqCount(i, p->maxSounds);
        NNS_SndPlayerSetAllocatableChannel(i, p->channels);
        if (p->heapSize != 0 && heap != 0) {
            for (j = 0; j < p->maxSounds; j++) {
                if (NNS_SndPlayerCreateHeap(i, heap, p->heapSize) == 0) return 0;
            }
        }
    }
    return 1;
}

int NNS_SndArcPlayerStartSeq(SndHandle *h, int id) {   // start sequence `id` with its default parameters
    SndSeqInfo *rec = NNS_SndArcGetSeqInfo(id);
    if (rec == 0) return 0;
    return StartSeqSound(h, rec->player, rec->bank, rec->prio, rec, id);
}

int func_02039090(SndHandle *a, int b, int c, int d, int e, int f) {   // start a sequence of a sequence archive; negative parameters use the defaults
    u32 *arc = NNS_SndArcGetSeqArcInfo(e);
    SndSeqFile *seq;
    SndSeqInfo *rec;
    if (arc == 0) return 0;
    seq = NNS_SndArcGetFileAddress(arc[0]);
    if (seq == 0) return 0;
    rec = NNSi_SndSeqArcGetSeqInfo(seq, f);
    if (rec == 0) return 0;
    if (d < 0) d = rec->prio;
    if (c < 0) c = rec->bank;
    if (b < 0) b = rec->player;
    return StartSeqArc(a, b, c, d, rec, seq, e, f);
}
