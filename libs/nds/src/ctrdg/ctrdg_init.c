#include <nitro/private/wm_dev.h>
#include <nitro/private/ctrdg_dev.h>

CTRDGState data_020c1184;
u32 data_020c1180;

void func_02011ab0(void) {
    u32 z = 0;
    CpuSet(&z, &data_020c1184, 0x5000001);
    data_020c1184.id = OS_GetLockID();
}

extern CtrdgInfo data_027ffc30; // the cartridge info block the boot code leaves in main RAM (lcf_edits.txt)
int func_02011ae8(void) {
    if (func_02011b28() != 0) {
        if (func_02011b10() == 0) {
            return 1;
        }
    }
    return 0;
}

int func_02011b10(void) {
    return data_027ffc30.b.f0;
}

int func_02011b28(void) {
    CtrdgInfo *info = (CtrdgInfo *) 0x27ffc30;
    CTRDGLock b;
    CTRDGTiming a;
    u8 *rom = (u8 *) 0x8000000;
    int ok = 1;
    u8 tag;
    if (info->h0 == 0xffff) {
        return 0;
    }
    if (info->b.f1 == 1) {
        return 0;
    }
    LockCtrdg(data_020c1184.id, &b);
    func_02011c34(&a);
    tag = rom[0xb2];
    if (tag == 0x96 && info->h0 != *(u16 *) (rom + 0xbe)) {
        goto bad;
    }
    if (tag != 0x96 && info->h0 != *(u16 *) 0x801fffe) {
        goto bad;
    }
    if (info->w8 != *(u32 *) (rom + 0xac) && info->b.f0) {
        goto bad;
    }
    goto done;
bad:
    ok = 0;
    info->b.f1 = 1;
done:
    func_02011c7c(&a);
    UnlockCtrdg(data_020c1184.id, &b);
    return ok;
}

void func_02011c34(CTRDGTiming *t) {
    t->rom1st = (EXMEMCNT & 0xc) >> 2;
    t->rom2nd = (EXMEMCNT & 0x10) >> 4;
    EXMEMCNT = (EXMEMCNT & ~0xc) | 0xc;
    EXMEMCNT = EXMEMCNT & ~0x10;
}

void func_02011c7c(CTRDGTiming *t) {
    EXMEMCNT = (t->rom1st << 2) | (EXMEMCNT & ~0xc);
    EXMEMCNT = (t->rom2nd << 4) | (EXMEMCNT & ~0x10);
}

/* Returns with interrupts disabled; the lock is not taken when owner bit 0x40 is set (l->locked != 0). */
void LockCtrdg(u16 id, CTRDGLock *l) {
    for (;;) {
        l->irq = OS_DisableInterrupts();
        l->locked = OS_ReadOwnerOfLockWord((void *) 0x027fffe8) & 0x40;
        if (l->locked) {
            return;
        }
        if (OS_TryLockCartridge(id) == 0) {
            return;
        }
        OS_RestoreInterrupts(l->irq);
        WaitByLoop(1);
    }
}

void UnlockCtrdg(u16 id, CTRDGLock *l) {
    if (l->locked == 0) {
        OS_UnLockCartridge(id);
    }
    OS_RestoreInterrupts(l->irq);
}

void CtrdgFifoSend(u32 data) {
    while (PXI_SendWordByFifo(0xd, data, 0) != 0) {
        WaitByLoop(1);
    }
}

void func_02011d80(u32 v) {
    u32 e = OS_DisableInterrupts();
    data_020c1180 = v;
    if (func_02011ae8() == 0) {
        func_02006860(0xf000, v ? 0x1000 : 0x5000);
    }
    OS_RestoreInterrupts(e);
}
