#include <nitro/internal.h>

u32 GX_DisableBankForTex(void);
u32 GX_DisableBankForTexPltt(void);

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
extern GXTexState data_020bdc40;
// per bank layout: first address, second address, first limit (in 4KB)
const u16 gTextureBlockTable[16][3] = {
    {0, 0, 0},      {0x6800, 0, 0},         {0x6820, 0, 0},         {0x6800, 0, 0},
    {0x6840, 0, 0}, {0x6800, 0x6840, 0x20}, {0x6820, 0, 0},         {0x6800, 0, 0},
    {0x6860, 0, 0}, {0x6800, 0x6860, 0x20}, {0x6820, 0x6860, 0x20}, {0x6800, 0x6860, 0x40},
    {0x6840, 0, 0}, {0x6800, 0x6840, 0x20}, {0x6820, 0, 0},         {0x6800, 0, 0}};
// palette start address per bank layout (in 4KB)
const u16 gTexturePaletteBaseTable[8] = {0, 0x6880, 0x6890, 0x6880, 0x6894, 0, 0x6890, 0x6880};

void GX_BeginLoadTex(void) {
    u32 bank = GX_DisableBankForTex();
    u32 a = gTextureBlockTable[bank][0];
    u32 b = gTextureBlockTable[bank][1];
    u32 c = gTextureBlockTable[bank][2];
    data_020bdc40.texBank = bank;
    data_020bdc40.texAddr = a << 12;
    data_020bdc40.tex2Addr = b << 12;
    data_020bdc40.texLimit = c << 12;
}

void GX_LoadTex(const void *src, u32 offset, u32 size) {
    u32 tex2 = data_020bdc40.tex2Addr;
    u32 dst;
    u32 limit;
    u32 first;
    u32 base;
    if (tex2 == 0) {
        dst = data_020bdc40.texAddr + offset;
    } else {
        limit = data_020bdc40.texLimit;
        if (offset + size < limit) {
            dst = data_020bdc40.texAddr + offset;
        } else if (offset >= limit) {
            dst = tex2 + offset - limit;
        } else {
            first = limit - offset;
            base = data_020bdc40.texAddr;
            if (data_020a4f24 != -1 && first > 0x30) {
                MI_DmaCopy32(data_020a4f24, src, (void *) (base + offset), first);
            } else {
                MIi_CpuCopy32(src, (void *) (base + offset), first);
            }
            if (data_020a4f24 != -1) {
                MI_DmaCopy32Async(data_020a4f24, (const u8 *) src + first, (void *) tex2, size - first, 0, 0);
            } else {
                MIi_CpuCopy32((const u8 *) src + first, (void *) tex2, size - first);
            }
            return;
        }
    }
    if (data_020a4f24 != -1) {
        MI_DmaCopy32Async(data_020a4f24, src, (void *) dst, size, 0, 0);
    } else {
        MIi_CpuCopy32(src, (void *) dst, size);
    }
}

void GX_EndLoadTex(void) {
    if (data_020a4f24 != -1) {
        func_02007804(data_020a4f24);
    }
    GX_SetBankForTex(data_020bdc40.texBank);
    data_020bdc40.texLimit = 0;
    data_020bdc40.tex2Addr = 0;
    data_020bdc40.texAddr = 0;
    data_020bdc40.texBank = 0;
}

void GX_BeginLoadTexPltt(void) {
    u32 bank = GX_DisableBankForTexPltt();
    data_020bdc40.plttBank = bank;
    data_020bdc40.plttAddr = gTexturePaletteBaseTable[(int) bank >> 4] << 12;
}

void GX_LoadTexPltt(const void *src, u32 offset, u32 size) {
    u32 dst = data_020bdc40.plttAddr;
    if (data_020a4f24 != -1) {
        MI_DmaCopy32Async(data_020a4f24, src, (void *) (dst + offset), size, 0, 0);
    } else {
        MIi_CpuCopy32(src, (void *) (dst + offset), size);
    }
}

void GX_EndLoadTexPltt(void) {
    if (data_020a4f24 != -1) {
        func_02007804(data_020a4f24);
    }
    GX_SetBankForTexPltt(data_020bdc40.plttBank);
    data_020bdc40.plttBank = 0;
    data_020bdc40.plttAddr = 0;
}

GXTexState data_020bdc40;
