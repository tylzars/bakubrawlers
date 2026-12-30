#include <nitro/internal.h>


typedef struct {
    u32 subBGBank;
    u32 objVram;
    u32 objBank;
    u32 bgOffset;
    u32 bgVram;
    u32 bgBank;
    u32 subOBJBank;
} GXExtPlttState;
extern GXExtPlttState gExtPlttState;

void GX_BeginLoadBGExtPltt(void) {
    int bank = GX_ResetBankForBGExtPltt();
    gExtPlttState.bgBank = bank;
    switch (bank) {
        case 0:
            break;
        case 0x10:
            gExtPlttState.bgVram = 0x06880000;
            gExtPlttState.bgOffset = 0;
            break;
        case 0x40:
            gExtPlttState.bgVram = 0x06894000;
            gExtPlttState.bgOffset = 0x4000;
            break;
        case 0x20:
        case 0x60:
            gExtPlttState.bgVram = 0x06890000;
            gExtPlttState.bgOffset = 0;
            break;
    }
}

void GX_LoadBGExtPltt(const void *src, u32 offset, u32 size) {
    u32 dst = gExtPlttState.bgVram + offset - gExtPlttState.bgOffset;
    if (GXi_DmaId != -1) {
        MI_DmaCopy32Async(GXi_DmaId, src, (void *) dst, size, 0, 0);
    } else {
        MIi_CpuCopy32(src, (void *) dst, size);
    }
}

void GX_EndLoadBGExtPltt(void) {
    if (GXi_DmaId != -1) {
        MI_WaitDma(GXi_DmaId);
    }
    GX_SetBankForBGExtPltt(gExtPlttState.bgBank);
    gExtPlttState.bgBank = 0;
    gExtPlttState.bgVram = 0;
    gExtPlttState.bgOffset = 0;
}

void GX_BeginLoadOBJExtPltt(void) {
    int bank = GX_ResetBankForOBJExtPltt();
    gExtPlttState.objBank = bank;
    switch (bank) {
        case 0:
            break;
        case 0x40:
            gExtPlttState.objVram = 0x06894000;
            break;
        case 0x20:
            gExtPlttState.objVram = 0x06890000;
            break;
    }
}

void GX_LoadOBJExtPltt(const void *src, u32 offset, u32 size) {
    u32 dst = gExtPlttState.objVram;
    if (GXi_DmaId != -1) {
        MI_DmaCopy32Async(GXi_DmaId, src, (void *) (dst + offset), size, 0, 0);
    } else {
        MIi_CpuCopy32(src, (void *) (dst + offset), size);
    }
}

void GX_EndLoadOBJExtPltt(void) {
    if (GXi_DmaId != -1) {
        MI_WaitDma(GXi_DmaId);
    }
    GX_SetBankForOBJExtPltt(gExtPlttState.objBank);
    gExtPlttState.objBank = 0;
    gExtPlttState.objVram = 0;
}

void GXS_BeginLoadBGExtPltt(void) {
    gExtPlttState.subBGBank = GX_ResetBankForSubBGExtPltt();
}

void GXS_LoadBGExtPltt(const void *src, u32 offset, u32 size) {
    if (GXi_DmaId != -1) {
        MI_DmaCopy32Async(GXi_DmaId, src, (void *) (0x06898000 + offset), size, 0, 0);
    } else {
        MIi_CpuCopy32(src, (void *) (0x06898000 + offset), size);
    }
}

void GXS_EndLoadBGExtPltt(void) {
    if (GXi_DmaId != -1) {
        MI_WaitDma(GXi_DmaId);
    }
    GX_SetBankForSubBGExtPltt(gExtPlttState.subBGBank);
    gExtPlttState.subBGBank = 0;
}

void GXS_BeginLoadOBJExtPltt(void) {
    gExtPlttState.subOBJBank = GX_ResetBankForSubOBJExtPltt();
}

void GXS_LoadOBJExtPltt(const void *src, u32 offset, u32 size) {
    if (GXi_DmaId != -1) {
        MI_DmaCopy32Async(GXi_DmaId, src, (void *) (0x068a0000 + offset), size, 0, 0);
    } else {
        MIi_CpuCopy32(src, (void *) (0x068a0000 + offset), size);
    }
}

void GXS_EndLoadOBJExtPltt(void) {
    if (GXi_DmaId != -1) {
        MI_WaitDma(GXi_DmaId);
    }
    GX_SetBankForSubOBJExtPltt(gExtPlttState.subOBJBank);
    gExtPlttState.subOBJBank = 0;
}

GXExtPlttState gExtPlttState;
