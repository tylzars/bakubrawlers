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

int NNS_SndArcPlayerStartSeq(SndHandle *handle, int id) {   // start sequence `id` with its default parameters
    SndSeqInfo *rec = NNS_SndArcGetSeqInfo(id);
    if (rec == 0) return 0;
    return StartSeqSound(handle, rec->player, rec->bank, rec->prio, rec, id);
}

int NNS_SndArcPlayerStartSeqArcEx(
    SndHandle *handle, int player, int bankId, int prio, int seqArcNo,
    int index) {   // start a sequence of a sequence archive; negative parameters use the defaults
    u32 *arc = NNS_SndArcGetSeqArcInfo(seqArcNo);
    SndSeqFile *seq;
    SndSeqInfo *rec;
    if (arc == 0) return 0;
    seq = NNS_SndArcGetFileAddress(arc[0]);
    if (seq == 0) return 0;
    rec = NNSi_SndSeqArcGetSeqInfo(seq, index);
    if (rec == 0) return 0;
    if (prio < 0) {
        prio = rec->prio;
    }
    if (bankId < 0) {
        bankId = rec->bank;
    }
    if (player < 0) {
        player = rec->player;
    }
    return StartSeqArc(handle, player, bankId, prio, rec, seq, seqArcNo, index);
}
