#include <nitro/internal.h>


typedef struct {
    u32 unk0;
    u32 texAddr;
    u32 plttAddr;
    u32 plttBank;
    u32 unk10;
    u32 texBank;
    u32 tex2Addr;
    u32 texLimit;
} GXTexState;
extern GXTexState gTexLoadState;
// per bank layout: first address, second address, first limit (in 4KB)
const u16 gTextureBlockTable[16][3] = {
    {0, 0, 0},      {0x6800, 0, 0},         {0x6820, 0, 0},         {0x6800, 0, 0},
    {0x6840, 0, 0}, {0x6800, 0x6840, 0x20}, {0x6820, 0, 0},         {0x6800, 0, 0},
    {0x6860, 0, 0}, {0x6800, 0x6860, 0x20}, {0x6820, 0x6860, 0x20}, {0x6800, 0x6860, 0x40},
    {0x6840, 0, 0}, {0x6800, 0x6840, 0x20}, {0x6820, 0, 0},         {0x6800, 0, 0}};
// palette start address per bank layout (in 4KB)
const u16 gTexturePaletteBaseTable[8] = {0, 0x6880, 0x6890, 0x6880, 0x6894, 0, 0x6890, 0x6880};

void GX_BeginLoadTex(void) {
    u32 bank = GX_ResetBankForTex();
    u32 a = gTextureBlockTable[bank][0];
    u32 b = gTextureBlockTable[bank][1];
    u32 c = gTextureBlockTable[bank][2];
    gTexLoadState.texBank = bank;
    gTexLoadState.texAddr = a << 12;
    gTexLoadState.tex2Addr = b << 12;
    gTexLoadState.texLimit = c << 12;
}

void GX_LoadTex(const void *src, u32 offset, u32 size) {
    u32 tex2 = gTexLoadState.tex2Addr;
    u32 dst;
    u32 limit;
    u32 first;
    u32 base;
    if (tex2 == 0) {
        dst = gTexLoadState.texAddr + offset;
    } else {
        limit = gTexLoadState.texLimit;
        if (offset + size < limit) {
            dst = gTexLoadState.texAddr + offset;
        } else if (offset >= limit) {
            dst = tex2 + offset - limit;
        } else {
            first = limit - offset;
            base = gTexLoadState.texAddr;
            if (GXi_DmaId != -1 && first > 0x30) {
                MI_DmaCopy32(GXi_DmaId, src, (void *) (base + offset), first);
            } else {
                MIi_CpuCopy32(src, (void *) (base + offset), first);
            }
            if (GXi_DmaId != -1) {
                MI_DmaCopy32Async(GXi_DmaId, (const u8 *) src + first, (void *) tex2, size - first, 0, 0);
            } else {
                MIi_CpuCopy32((const u8 *) src + first, (void *) tex2, size - first);
            }
            return;
        }
    }
    if (GXi_DmaId != -1) {
        MI_DmaCopy32Async(GXi_DmaId, src, (void *) dst, size, 0, 0);
    } else {
        MIi_CpuCopy32(src, (void *) dst, size);
    }
}

void GX_EndLoadTex(void) {
    if (GXi_DmaId != -1) {
        MI_WaitDma(GXi_DmaId);
    }
    GX_SetBankForTex(gTexLoadState.texBank);
    gTexLoadState.texLimit = 0;
    gTexLoadState.tex2Addr = 0;
    gTexLoadState.texAddr = 0;
    gTexLoadState.texBank = 0;
}

void GX_BeginLoadTexPltt(void) {
    u32 bank = GX_ResetBankForTexPltt();
    gTexLoadState.plttBank = bank;
    gTexLoadState.plttAddr = gTexturePaletteBaseTable[(int) bank >> 4] << 12;
}

void GX_LoadTexPltt(const void *src, u32 offset, u32 size) {
    u32 dst = gTexLoadState.plttAddr;
    if (GXi_DmaId != -1) {
        MI_DmaCopy32Async(GXi_DmaId, src, (void *) (dst + offset), size, 0, 0);
    } else {
        MIi_CpuCopy32(src, (void *) (dst + offset), size);
    }
}

void GX_EndLoadTexPltt(void) {
    if (GXi_DmaId != -1) {
        MI_WaitDma(GXi_DmaId);
    }
    GX_SetBankForTexPltt(gTexLoadState.plttBank);
    gTexLoadState.plttBank = 0;
    gTexLoadState.plttAddr = 0;
}

GXTexState gTexLoadState;
