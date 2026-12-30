#include <nitro/private/ctrdg_dev.h>

extern vu16 data_04000300; // the 0x04000300 register, an absolute symbol (lcf_edits.txt)

// The cartridge header as read from the slot; the first words also take the logo the BIOS holds.
typedef struct {
    u32 f00;
    u8 logo[0x9c];
    u8 pada0[0xc];
    u32 fac;
    u16 fb0;
    u8 fb2[3];
    u8 fb5[3];
    u8 fb8[6];
    u16 fbe;
} CartHeader;

CTRDGWork data_020c11a0;
CartHeader data_020c11c0 __attribute__((aligned(32))); // cache-line aligned for the DMA read
// Work of the cartridge thread: the thread, the pending request and the request buffer.
CtrdgThread data_020c1280;

void InitCtrdg(void) {
    if (data_020c11a0.init != 0) {
        return;
    }
    data_020c11a0.init = 1;
    func_02011ab0();
    data_020c11a0.f0c = 0;
    PXI_Init();
    while (!PXI_IsCallbackReady(0xd, 1)) {
    }
    PXI_SetFifoRecvCallback(0xd, (void *) func_02012070);
    func_02011e7c();
    PXI_SetFifoRecvCallback(0xd, 0);
    PXI_SetFifoRecvCallback(0xd, (void *) func_0201209c);
    data_020c11a0.cb = 0;
    CreateCtrdgTaskThread(&data_020c1280);
    PXI_SetFifoRecvCallback(0x11, (void *) func_0201210c);
    func_02011d80(0);
}

typedef struct {
    u16 f0;
    u8 f2[3];
    u8 pad5;
    u16 f6;
    u32 f8;
} CartInfo;

// The 0x04000300 register is read through an absolute symbol (data_04000300, defined in lcf_edits.txt) via a
// pointer local. The backend gives a read through a constant address the worst-case alias class, so it stays
// ordered after the f00 store; a read through a symbol's address gets that symbol's own class, so the scheduler can
// put the ldrh ahead of the store as the original does. The pointer local (numbered before temporaries) keeps the
// original's registers. Using data_020c11c0 as a 32-byte-aligned object makes the compiler skip its IR optimizer for
// this function, which gives the original's unrotated loops and pool reloads.
void func_02011e7c(void) {
    CTRDGLock lock;
    CTRDGTiming timing;
    u32 irq;
    u16 ime;
    s32 cart;
    vu16 *reg;
    u16 imeold;
    if (data_020c11a0.f00 != 0) {
        return;
    }
    reg = &data_04000300;
    data_020c11a0.f00 = 1;
    if (!(*reg & 1)) {
        return;
    }
    irq = OS_SetIrqMask(0x40000);
    ime = *(vu16 *) 0x04000208;
    *(vu16 *) 0x04000208 = 1;
    LockCtrdg(data_020c1184.id, &lock);
    cart = (EXMEMCNT & 0x8000) >> 15;
    func_02011c34(&timing);
    EXMEMCNT &= ~0x8000;
    DC_InvalidateRange((u8 *) &data_020c11c0 + 0x80, 0x40);
    MI_DmaCopy16(1, 0x8000080, (u8 *) &data_020c11c0 + 0x80, 0x40);
    EXMEMCNT = (EXMEMCNT & ~0x8000) | (cart << 15);
    func_02011c7c(&timing);
    UnlockCtrdg(data_020c1184.id, &lock);
    if (*(u8 *) 0x027fff9b == 0 && *(u8 *) 0x027fff9a != 0) {
    } else {
        int i;
        CartHeader *hdr = &data_020c11c0;
        CartInfo *dst = (CartInfo *) 0x027ffc30;
        dst->f0 = hdr->fbe;
        i = 0;
        while (i < 3) {
            dst->f2[i] = hdr->fb5[i];
            i++;
        }
        dst->f6 = hdr->fb0;
        dst->f8 = hdr->fac;
        *(u8 *) 0x027fff9b = func_02011b28() != 0;
        *(u8 *) 0x027fff9a = 1;
    }
    MIi_CpuCopy32((void *) 0xffff0020, data_020c11c0.logo, 0x9c);
    DC_FlushAll();
    CtrdgFifoSend((((u32) &data_020c11c0 - 0x02000000) >> 5 << 6) | 1);
    while (data_020c1184.flag != 1) {
        WaitByLoop(1);
    }
    imeold = *(vu16 *) 0x04000208;
    *(vu16 *) 0x04000208 = ime;
    OS_SetIrqMask(irq);
}

void func_02012070(u32 tag, u32 data) {
    if ((data & 0x3f) == 1) {
        data_020c1184.flag = 1;
        return;
    }
    OS_Terminate();
}

void func_0201209c(u32 tag, u32 data) {
    if ((data & 0x3f) == 0x11) {
        u32 r;
        if (data_020c11a0.f0c != 0) {
            return;
        }
        r = 0;
        if (data_020c11a0.cb) {
            r = data_020c11a0.cb();
        }
        if (r) {
            func_020120f8();
        }
        data_020c11a0.f0c = 1;
        return;
    }
    OS_Terminate();
}

void func_020120f8(void) {
    CtrdgFifoSend(2);
    OS_Terminate();
}

void func_0201210c(u32 tag, u32 data) {
    data_020c11a0.f04 = 0;
}
