// NitroSystem sound library: sound archive file cache and archive loader callbacks.
#include <nnsys/private/nns_snd_arc.h>

void GetCurrentArcFileId(FSFileID *out) {   // copy the current archive's FSFileID
    SndArc *a = sCurrent;
    FSFileID id = a->fileId;
    *out = id;
}

void *NNS_SndArcGetFileAddress(u32 idx) {   // cached copy of a FAT entry, or 0
    SndArcFat *fat = sCurrent->fat;
    if (idx >= fat->count) return 0;
    return fat->ent[idx].cache;
}

void NNS_SndArcSetFileAddress(u32 idx, void *v) {   // set the cached copy of a FAT entry
    sCurrent->fat->ent[idx].cache = v;
}

void SetArcReadChunk(u32 chunk) {   // set the archive read chunk size
    sCurrent->chunk = chunk;
}

// heap-block free callbacks: the third argument is the owning SndArc
void ArcInfoFreeCallback(void *p, u32 size, SndArc *arc) { arc->info = 0; }
void ArcFatFreeCallback(void *p, u32 size, SndArc *arc) { arc->fat = 0; }
void ArcSymbFreeCallback(void *p, u32 size, SndArc *arc) { arc->symb = 0; }
