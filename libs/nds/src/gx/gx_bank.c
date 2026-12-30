#include <nitro/internal.h>
#include "registers.h"
extern u16 gVramBankMasks[];

u16 gVramBankMasks[14];

void GX_SetBankForBG(int bg) {
    gVramBankMasks[0] = (u16) ((gVramBankMasks[0] | gVramBankMasks[1]) & ~bg);
    gVramBankMasks[1] = (u16) bg;
    switch (bg) {
        case 8:
            reg_GX_VRAMCNT_D = 0x81;
            break;
        case 12:
            reg_GX_VRAMCNT_D = 0x89;
        case 4:
            reg_GX_VRAMCNT_C = 0x81;
            break;
        case 14:
            reg_GX_VRAMCNT_D = 0x91;
        case 6:
            reg_GX_VRAMCNT_C = 0x89;
        case 2:
            reg_GX_VRAMCNT_B = 0x81;
            break;
        case 15:
            reg_GX_VRAMCNT_D = 0x99;
        case 7:
            reg_GX_VRAMCNT_C = 0x91;
        case 3:
            reg_GX_VRAMCNT_B = 0x89;
        case 1:
            reg_GX_VRAMCNT_A = 0x81;
            break;
        case 11:
            reg_GX_VRAMCNT_A = 0x81;
            reg_GX_VRAMCNT_B = 0x89;
            reg_GX_VRAMCNT_D = 0x91;
            break;
        case 13:
            reg_GX_VRAMCNT_D = 0x91;
        case 5:
            reg_GX_VRAMCNT_A = 0x81;
            reg_GX_VRAMCNT_C = 0x89;
            break;
        case 9:
            reg_GX_VRAMCNT_A = 0x81;
            reg_GX_VRAMCNT_D = 0x89;
            break;
        case 10:
            reg_GX_VRAMCNT_B = 0x81;
            reg_GX_VRAMCNT_D = 0x89;
            break;
        case 0x70:
            reg_GX_VRAMCNT_G = 0x99;
        case 0x30:
            reg_GX_VRAMCNT_F = 0x91;
        case 16:
            reg_GX_VRAMCNT_E = 0x81;
            break;
        case 0x50:
            reg_GX_VRAMCNT_G = 0x91;
            reg_GX_VRAMCNT_E = 0x81;
            break;
        case 0x60:
            reg_GX_VRAMCNT_G = 0x89;
        case 32:
            reg_GX_VRAMCNT_F = 0x81;
            break;
        case 0x40:
            reg_GX_VRAMCNT_G = 0x81;
            break;
    }
    GX_VRAMCNT_SetLCDC_(gVramBankMasks[0]);
}

void GX_SetBankForOBJ(int obj) {
    gVramBankMasks[0] = (u16) ((gVramBankMasks[0] | gVramBankMasks[2]) & ~obj);
    gVramBankMasks[2] = (u16) obj;
    switch (obj) {
        case 0:
            break;
        case 3:
            reg_GX_VRAMCNT_B = 0x8a;
        case 1:
            reg_GX_VRAMCNT_A = 0x82;
            break;
        case 2:
            reg_GX_VRAMCNT_B = 0x82;
            break;
        case 0x70:
            reg_GX_VRAMCNT_G = 0x9a;
        case 0x30:
            reg_GX_VRAMCNT_F = 0x92;
        case 0x10:
            reg_GX_VRAMCNT_E = 0x82;
            break;
        case 0x50:
            reg_GX_VRAMCNT_G = 0x92;
            reg_GX_VRAMCNT_E = 0x82;
            break;
        case 0x60:
            reg_GX_VRAMCNT_G = 0x8a;
        case 0x20:
            reg_GX_VRAMCNT_F = 0x82;
            break;
        case 0x40:
            reg_GX_VRAMCNT_G = 0x82;
            break;
    }
    GX_VRAMCNT_SetLCDC_(gVramBankMasks[0]);
}

void GX_SetBankForBGExtPltt(int bg) {
    gVramBankMasks[0] = (u16) ((gVramBankMasks[0] | gVramBankMasks[7]) & ~bg);
    gVramBankMasks[7] = (u16) bg;
    switch (bg) {
        case 0x10:
            reg_GX_DISPCNT_ |= 0x40000000;
            reg_GX_VRAMCNT_E = 0x84;
            break;
        case 0x40:
            reg_GX_DISPCNT_ |= 0x40000000;
            reg_GX_VRAMCNT_G = 0x8c;
            break;
        case 0x60:
            reg_GX_VRAMCNT_G = 0x8c;
        case 0x20:
            reg_GX_VRAMCNT_F = 0x84;
            reg_GX_DISPCNT_ |= 0x40000000;
            break;
        case 0:
            reg_GX_DISPCNT_ &= ~0x40000000;
            break;
    }
    GX_VRAMCNT_SetLCDC_(gVramBankMasks[0]);
}

void GX_SetBankForOBJExtPltt(int obj) {
    gVramBankMasks[0] = (u16) ((gVramBankMasks[0] | gVramBankMasks[8]) & ~obj);
    gVramBankMasks[8] = (u16) obj;
    switch (obj) {
        case 0x20:
            reg_GX_DISPCNT_ |= 0x80000000;
            reg_GX_VRAMCNT_F = 0x85;
            break;
        case 0x40:
            reg_GX_DISPCNT_ |= 0x80000000;
            reg_GX_VRAMCNT_G = 0x85;
            break;
        case 0:
            reg_GX_DISPCNT_ &= ~0x80000000;
            break;
    }
    GX_VRAMCNT_SetLCDC_(gVramBankMasks[0]);
}

#define reg_GX_DISP3DCNT (reg_G3X_DISP3DCNT)

void GX_SetBankForTex(int tex) {
    gVramBankMasks[0] = (u16) ((gVramBankMasks[0] | gVramBankMasks[4]) & ~tex);
    gVramBankMasks[4] = (u16) tex;
    if (tex == 0) {
        reg_GX_DISP3DCNT = (u16) (reg_GX_DISP3DCNT & 0xcffe);
    } else {
        reg_GX_DISP3DCNT = (u16) ((reg_GX_DISP3DCNT & ~0x3000) | 1);
        switch (tex) {
            case 5:
                reg_GX_VRAMCNT_A = 0x83;
                reg_GX_VRAMCNT_C = 0x8b;
                break;
            case 9:
                reg_GX_VRAMCNT_A = 0x83;
                reg_GX_VRAMCNT_D = 0x8b;
                break;
            case 10:
                reg_GX_VRAMCNT_B = 0x83;
                reg_GX_VRAMCNT_D = 0x8b;
                break;
            case 11:
                reg_GX_VRAMCNT_A = 0x83;
                reg_GX_VRAMCNT_B = 0x8b;
                reg_GX_VRAMCNT_D = 0x93;
                break;
            case 13:
                reg_GX_VRAMCNT_A = 0x83;
                reg_GX_VRAMCNT_C = 0x8b;
                reg_GX_VRAMCNT_D = 0x93;
                break;
            case 8:
                reg_GX_VRAMCNT_D = 0x83;
                break;
            case 12:
                reg_GX_VRAMCNT_D = 0x8b;
            case 4:
                reg_GX_VRAMCNT_C = 0x83;
                break;
            case 14:
                reg_GX_VRAMCNT_D = 0x93;
            case 6:
                reg_GX_VRAMCNT_C = 0x8b;
            case 2:
                reg_GX_VRAMCNT_B = 0x83;
                break;
            case 15:
                reg_GX_VRAMCNT_D = 0x9b;
            case 7:
                reg_GX_VRAMCNT_C = 0x93;
            case 3:
                reg_GX_VRAMCNT_B = 0x8b;
            case 1:
                reg_GX_VRAMCNT_A = 0x83;
                break;
        }
    }
    GX_VRAMCNT_SetLCDC_(gVramBankMasks[0]);
}

void GX_SetBankForTexPltt(int pltt) {
    gVramBankMasks[0] = (u16) ((gVramBankMasks[0] | gVramBankMasks[5]) & ~pltt);
    gVramBankMasks[5] = (u16) pltt;
    switch (pltt) {
        case 0x60:
            reg_GX_VRAMCNT_G = 0x8b;
        case 0x20:
            reg_GX_VRAMCNT_F = 0x83;
            break;
        case 0x40:
            reg_GX_VRAMCNT_G = 0x83;
            break;
        case 0x70:
            reg_GX_VRAMCNT_G = 0x9b;
        case 0x30:
            reg_GX_VRAMCNT_F = 0x93;
        case 0x10:
            reg_GX_VRAMCNT_E = 0x83;
        case 0:
            break;
    }
    GX_VRAMCNT_SetLCDC_(gVramBankMasks[0]);
}

void GX_SetBankForLCDC(int lcdc) {
    gVramBankMasks[0] |= lcdc;
    GX_VRAMCNT_SetLCDC_(lcdc);
}

void GX_SetBankForSubBG(int bg) {
    gVramBankMasks[0] = (u16) ((gVramBankMasks[0] | gVramBankMasks[9]) & ~bg);
    gVramBankMasks[9] = (u16) bg;
    switch (bg) {
        case 0:
            break;
        case 4:
            reg_GX_VRAMCNT_C = 0x84;
            break;
        case 0x180:
            reg_GX_VRAMCNT_I = 0x81;
        case 0x80:
            reg_GX_VRAMCNT_H = 0x81;
            break;
    }
    GX_VRAMCNT_SetLCDC_(gVramBankMasks[0]);
}

void GX_SetBankForSubOBJ(int obj) {
    gVramBankMasks[0] = (u16) ((gVramBankMasks[0] | gVramBankMasks[10]) & ~obj);
    gVramBankMasks[10] = (u16) obj;
    switch (obj) {
        case 0:
            break;
        case 8:
            reg_GX_VRAMCNT_D = 0x84;
            break;
        case 0x100:
            reg_GX_VRAMCNT_I = 0x82;
            break;
    }
    GX_VRAMCNT_SetLCDC_(gVramBankMasks[0]);
}

void GX_SetBankForSubBGExtPltt(int bg) {
    gVramBankMasks[0] = (u16) ((gVramBankMasks[0] | gVramBankMasks[11]) & ~bg);
    gVramBankMasks[11] = (u16) bg;
    switch (bg) {
        case 0x80:
            reg_GXS_DISPCNT |= 0x40000000;
            reg_GX_VRAMCNT_H = 0x82;
            break;
        case 0:
            reg_GXS_DISPCNT &= ~0x40000000;
            break;
    }
    GX_VRAMCNT_SetLCDC_(gVramBankMasks[0]);
}

void GX_SetBankForSubOBJExtPltt(int obj) {
    gVramBankMasks[0] = (u16) ((gVramBankMasks[0] | gVramBankMasks[12]) & ~obj);
    gVramBankMasks[12] = (u16) obj;
    switch (obj) {
        case 0x100:
            reg_GXS_DISPCNT |= 0x80000000;
            reg_GX_VRAMCNT_I = 0x83;
            break;
        case 0:
            reg_GXS_DISPCNT &= ~0x80000000;
            break;
    }
    GX_VRAMCNT_SetLCDC_(gVramBankMasks[0]);
}

u16 resetBankForX_(u16 *banks) {
    u16 v = *banks;
    *banks = 0;
    gVramBankMasks[0] |= v;
    GX_VRAMCNT_SetLCDC_(v);
    return v;
}

void GX_ResetBankForBG(void) {
    resetBankForX_(&gVramBankMasks[1]);
}
void GX_ResetBankForOBJ(void) {
    resetBankForX_(&gVramBankMasks[2]);
}
u32 GX_ResetBankForBGExtPltt(void) {
    reg_GX_DISPCNT_ &= ~0x40000000;
    return resetBankForX_(&gVramBankMasks[7]);
}
u32 GX_ResetBankForOBJExtPltt(void) {
    reg_GX_DISPCNT_ &= ~0x80000000;
    return resetBankForX_(&gVramBankMasks[8]);
}
u32 GX_ResetBankForTex(void) {
    return resetBankForX_(&gVramBankMasks[4]);
}
u32 GX_ResetBankForTexPltt(void) {
    return resetBankForX_(&gVramBankMasks[5]);
}
void GX_ResetBankForSubBG(void) {
    resetBankForX_(&gVramBankMasks[9]);
}
void GX_ResetBankForSubOBJ(void) {
    resetBankForX_(&gVramBankMasks[10]);
}
u32 GX_ResetBankForSubBGExtPltt(void) {
    reg_GXS_DISPCNT &= ~0x40000000;
    return resetBankForX_(&gVramBankMasks[11]);
}
u32 GX_ResetBankForSubOBJExtPltt(void) {
    reg_GXS_DISPCNT &= ~0x80000000;
    return resetBankForX_(&gVramBankMasks[12]);
}

u32 disableBankForX_(u16 *banks) {
    u32 v = *banks;
    *banks = 0;
    if (v & 1) {
        reg_GX_VRAMCNT_A = 0;
    }
    if (v & 2) {
        reg_GX_VRAMCNT_B = 0;
    }
    if (v & 4) {
        reg_GX_VRAMCNT_C = 0;
    }
    if (v & 8) {
        reg_GX_VRAMCNT_D = 0;
    }
    if (v & 0x10) {
        reg_GX_VRAMCNT_E = 0;
    }
    if (v & 0x20) {
        reg_GX_VRAMCNT_F = 0;
    }
    if (v & 0x40) {
        reg_GX_VRAMCNT_G = 0;
    }
    if (v & 0x80) {
        reg_GX_VRAMCNT_H = 0;
    }
    if (v & 0x100) {
        reg_GX_VRAMCNT_I = 0;
    }
    OSi_UnlockVram(v, gVramLockId[0]);
    return v;
}

void GX_DisableBankForBG(void) {
    disableBankForX_(&gVramBankMasks[1]);
}
void GX_DisableBankForOBJ(void) {
    disableBankForX_(&gVramBankMasks[2]);
}
void GX_DisableBankForBGExtPltt(void) {
    reg_GX_DISPCNT_ &= ~0x40000000;
    disableBankForX_(&gVramBankMasks[7]);
}
void GX_DisableBankForOBJExtPltt(void) {
    reg_GX_DISPCNT_ &= ~0x80000000;
    disableBankForX_(&gVramBankMasks[8]);
}
void GX_DisableBankForTex(void) {
    disableBankForX_(&gVramBankMasks[4]);
}
void GX_DisableBankForTexPltt(void) {
    disableBankForX_(&gVramBankMasks[5]);
}
// These two reset bank fields 6 and 3, which no function in this file assigns; the resets of the sub-screen BG
// and OBJ fields (9 and 10) are GX_DisableBankForSubBG and GX_DisableBankForSubOBJ below, so the two names may belong to those.
void GX_DisableBankForClearImage(void) {
    disableBankForX_(&gVramBankMasks[6]);
}
void GX_DisableBankForARM7(void) {
    disableBankForX_(&gVramBankMasks[3]);
}
void GX_DisableBankForLCDC(void) {
    disableBankForX_(&gVramBankMasks[0]);
}
void GX_DisableBankForSubBG(void) {
    disableBankForX_(&gVramBankMasks[9]);
}

void GX_DisableBankForSubOBJ(void) {
    disableBankForX_(&gVramBankMasks[10]);
}

void GX_DisableBankForSubBGExtPltt(void) {
    reg_GXS_DISPCNT &= ~0x40000000;
    disableBankForX_(&gVramBankMasks[11]);
}

void GX_DisableBankForSubOBJExtPltt(void) {
    reg_GXS_DISPCNT &= ~0x80000000;
    disableBankForX_(&gVramBankMasks[12]);
}
