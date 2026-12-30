#include <nitro/private/fs_dev.h>
#include <nitro/private/sdk.h>

typedef struct {
    u32 mLockId;     // result of OS_GetLockID
    u32 dma;    // dma channel argument of FSi_InitRom
    u32 mOvt9Data, mOvt9Size, mOvt7Data, mOvt7Size;
} FSRomWork;

typedef struct {
    u32 id;
    u32 ram_addr;
    u32 ram_size;
    u32 bss_size;
    u32 sinit_start;
    u32 sinit_end;
    u32 file_id;
    u32 comp_size : 24;
    u32 flags : 8;
} FSOverlayInfo;

typedef struct {
    u16 mode;
    u8 pad[0x1fe];
    u32 fnt, fnt_size, fat, fat_size;
} RomHdr;
extern FSRomWork gFsRomWork;
extern FSArchive fsi_arc_rom;
extern char gRomArchiveLabel[];

void CARD_Init(void);
int CARD_IsPulledOut(void);
void CARDi_ReadRom(u32 dma, u32 src, void *dst, u32 len, void (*cb)(void *), void *arg, int async);
void CARD_LockRom(u32 v);
void CARD_UnlockRom(u32 v);
void IC_InvalidateRange(void *p, u32 n);
void DC_InvalidateRange(void *p, u32 n);
void FS_InitArchive(FSArchive *a);
BOOL FS_RegisterArchiveName(FSArchive *a, const char *name, int len);
void FS_SetArchiveProc(FSArchive *a, void (*proc)(void *, int), u32 mask);
BOOL FS_LoadArchive(FSArchive *arc, u32 base, u32 fat, u32 fat_size, u32 fnt, u32 fnt_size, FSReadFunc rd,
                     FSReadFunc wr);
u32 FS_LoadArchiveTables(FSArchive *arc, void *mem, u32 size);
void FS_NotifyArchiveAsyncEnd(FSArchive *arc, int result);

int FSi_ReadRomCallback(FSArchive *arc, void *dst, u32 pos, u32 len);
int FSi_WriteDummyCallback(FSArchive *arc, void *dst, u32 pos, u32 len);
int FSi_ReadDummyCallback(FSArchive *arc, void *dst, u32 pos, u32 len);
int FSi_EmptyArchiveProc(void *arc, int ev);
int FSi_RomArchiveProc(void *arc, int ev);

char gRomArchiveLabel[] = "rom";

void FSi_OnRomReadDone(FSArchive *arc) {
    FS_NotifyArchiveAsyncEnd(arc, CARD_IsPulledOut() ? 5 : 0);
}

int FSi_ReadRomCallback(FSArchive *arc, void *dst, u32 pos, u32 len) {
    CARDi_ReadRom(gFsRomWork.dma, pos, dst, len, (void (*)(void *)) FSi_OnRomReadDone, arc, 1);
    return 6;
}

int FSi_WriteDummyCallback(FSArchive *arc, void *dst, u32 pos, u32 len) {
    return 1;
}

int FSi_RomArchiveProc(void *arc, int ev) {
    switch (ev) {
        case 9:
            CARD_LockRom((u16) gFsRomWork.mLockId);
            return 0;
        case 10:
            CARD_UnlockRom((u16) gFsRomWork.mLockId);
            return 0;
        case 1:
            return 4;
    }
    return 8;
}

int FSi_ReadDummyCallback(FSArchive *arc, void *dst, u32 pos, u32 len) {
    return 1;
}

int FSi_EmptyArchiveProc(void *arc, int ev) {
    return 4;
}

typedef enum { HDR_BASE = 0x027ffc40 } HdrBase;
void FSi_InitRom(u32 dma) {
    volatile RomHdr *hdr;
    u32 fnt, fat;
    HdrBase base;
    gFsRomWork.dma = dma;
    gFsRomWork.mLockId = OS_GetLockID();
    gFsRomWork.mOvt9Data = 0;
    gFsRomWork.mOvt9Size = 0;
    gFsRomWork.mOvt7Data = 0;
    gFsRomWork.mOvt7Size = 0;
    CARD_Init();
    FS_InitArchive(&fsi_arc_rom);
    FS_RegisterArchiveName(&fsi_arc_rom, gRomArchiveLabel, 3);
    base = HDR_BASE;
    hdr = (volatile RomHdr *) base;
    if (hdr->mode == 2) {
        gFsRomWork.mOvt9Data = -1;
        gFsRomWork.mOvt9Size = 0;
        gFsRomWork.mOvt7Data = -1;
        gFsRomWork.mOvt7Size = 0;
        FS_SetArchiveProc(&fsi_arc_rom, (void (*)(void *, int)) FSi_EmptyArchiveProc, -1);
        FS_LoadArchive(&fsi_arc_rom, 0, 0, 0, 0, 0, FSi_ReadDummyCallback, FSi_WriteDummyCallback);
    } else {
        FS_SetArchiveProc(&fsi_arc_rom, (void (*)(void *, int)) FSi_RomArchiveProc, 0x602);
        fnt = hdr->fnt;
        if (fnt != -1 && fnt != 0) {
            fat = hdr->fat;
            if (fat != -1 && fat != 0) {
                FS_LoadArchive(&fsi_arc_rom, 0, fat, hdr->fat_size, fnt, hdr->fnt_size, FSi_ReadRomCallback,
                                FSi_WriteDummyCallback);
            }
        }
    }
}

// FS_LoadArchiveTables of the ROM archive: loads nothing when size is too small, only returns the size needed.
u32 FS_TryLoadTable(void *mem, u32 size) {
    return FS_LoadArchiveTables(&fsi_arc_rom, mem, size);
}

u32 FSi_GetOverlayBinarySize(FSOverlayInfo *ov) {
    if ((ov->flags & 1) != 0) {
        return ov->comp_size;
    }
    return ov->ram_size;
}

void FS_ClearOverlayImage(FSOverlayInfo *ov) {
    u32 base = ov->ram_addr;
    u32 size = ov->ram_size;
    u32 end = size + ov->bss_size;
    IC_InvalidateRange((void *) base, end);
    DC_InvalidateRange((void *) base, end);
    MI_CpuFill8((void *) (base + size), 0, end - size);
}

FSFileID FS_GetOverlayFileID(FSOverlayInfo *ov) {
    FSFileID id;
    id.arc = &fsi_arc_rom;
    id.file_id = ov->file_id;
    return id;
}

FSRomWork gFsRomWork;
FSArchive fsi_arc_rom;
