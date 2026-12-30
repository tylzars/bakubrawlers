// NitroSystem sound library: loading sequences, sequence archives, banks and wave archives (singly and by group).
#include <nnsys/private/nns_snd_arc.h>

typedef struct { u8 type; u8 flags; u16 pad; u32 id; } SndGroupEnt;   // 0 sequence, 1 bank, 2 wave archive, 3 sequence archive
typedef struct { u32 count; SndGroupEnt ent[1]; } SndGroup;
typedef struct { u32 file; u16 wave[4]; } SndBankInfo;  // INFO bank record
typedef struct { u32 file:24; u32 split:8; } SndFileInfo;   // file id; split bit 0 = wave data is stored per entry


// 1 when every item loaded (NNSi_SndArcLoadGroup returns 0 then): the opposite polarity of NNSi_SndArcLoadGroup.
int NNS_SndArcLoadGroup(int group, SndHeap *heap) {
    return NNSi_SndArcLoadGroup(group, heap) == 0 ? 1 : 0;
}

int NNSi_SndArcLoadGroup(int group, SndHeap *heap) {   // load every item of a group: 0 when all loaded, else the error
    SndGroup *g = NNS_SndArcGetGroupInfo(group);
    u32 i;
    SndGroupEnt *e;
    int r;
    if (g == 0) return 1;
    for (i = 0; i < g->count; i++) {
        e = &g->ent[i];
        switch (e->type) {
        case 0:
            r = NNSi_SndArcLoadSeq(e->id, e->flags, heap, 1, 0);
            if (r != 0) return r;
            break;
        case 3:
            r = NNSi_SndArcLoadSeqArc(e->id, e->flags, heap, 1, 0);
            if (r != 0) return r;
            break;
        case 1:
            r = NNSi_SndArcLoadBank(e->id, e->flags, heap, 1, 0);
            if (r != 0) return r;
            break;
        case 2:
            r = NNSi_SndArcLoadWaveArc(e->id, e->flags, heap, 1, 0);
            if (r != 0) return r;
            break;
        }
    }
    return 0;
}

int NNSi_SndArcLoadSeq(int id, u32 flags, SndHeap *heap, int flag, void **out) {   // load a sequence and its bank
    SndSeqInfo *info = NNS_SndArcGetSeqInfo(id);
    void *seq;
    int r;
    if (info == 0) return 2;
    r = NNSi_SndArcLoadBank(info->bank, flags, heap, flag, 0);
    if (r != 0) return r;
    if ((flags & 1) != 0) {
        seq = LoadSeq(info->file, heap, flag);
        if (seq == 0) return 6;
    } else {
        seq = NNS_SndArcGetFileAddress(info->file);
    }
    if (out != 0) *out = seq;
    return 0;
}

int NNSi_SndArcLoadSeqArc(int id, u32 flags, SndHeap *heap, int flag, void **out) {   // load a sequence archive
    SndSeqInfo *info = NNS_SndArcGetSeqArcInfo(id);
    void *seq;
    if (info == 0) return 3;
    if ((flags & 8) != 0) {
        seq = LoadSeqArc(info->file, heap, flag);
        if (seq == 0) return 7;
    } else {
        seq = NNS_SndArcGetFileAddress(info->file);
    }
    if (out != 0) *out = seq;
    return 0;
}

int NNSi_SndArcLoadBank(int id, u32 flags, SndHeap *heap, int flag, void **out) {   // load a bank and its wave archives
    SndBankInfo *bank = NNS_SndArcGetBankInfo(id);
    SndFileInfo *wave;
    void *file, *tmp;
    int i, r;
    u32 loadWave;
    if (bank == 0) return 4;
    if ((flags & 2) != 0) {
        file = LoadBankFile(bank->file, heap, flag);
        if (file == 0) return 8;
    } else {
        file = NNS_SndArcGetFileAddress(bank->file);
    }
    loadWave = flags & 4;
    for (i = 0; i < 4; i++) {
        if (bank->wave[i] == 0xffff) continue;
        wave = NNS_SndArcGetWaveArcInfo(bank->wave[i]);
        if (wave == 0) return 5;
        r = NNSi_SndArcLoadWaveArc(bank->wave[i], flags, heap, flag, &tmp);
        if (r != 0) return r;
        if (((wave->split & 1)) != 0 && loadWave != 0) {
            if (LoadBankWaveArcEntries(tmp, file, i, wave->file, heap) == 0) return 9;
        }
        if (file != 0 && tmp != 0) SND_AssignWaveArc(file, i, tmp);
    }
    if (out != 0) *out = file;
    return 0;
}

int NNSi_SndArcLoadWaveArc(int id, u32 flags, SndHeap *heap, int flag, void **out) {   // load a wave archive
    SndFileInfo *wave = NNS_SndArcGetWaveArcInfo(id);
    void *w;
    if (wave == 0) return 5;
    if ((flags & 4) != 0) {
        if (((wave->split & 1)) != 0) {
            w = LoadSplitWaveArcHeaderAndTable(wave->file, heap, flag);
        } else {
            w = LoadWaveArcFile(wave->file, heap, flag);
        }
        if (w == 0) return 9;
    } else {
        w = NNS_SndArcGetFileAddress(wave->file);
    }
    if (out != 0) *out = w;
    return 0;
}
