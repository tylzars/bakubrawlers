#include <nitro/private/wm_dev.h>
#include <nitro/private/ctrdg_dev.h>

CTRDGState gCartridgeWork;
u32 gCtrdgEnabled;

void CTRDGi_InitCommon(void) {
    u32 z = 0;
    CpuSet(&z, &gCartridgeWork, 0x5000001);
    gCartridgeWork.id = OS_GetLockID();
}

extern CtrdgInfo gCtrdgModuleInfo; // the cartridge info block the boot code leaves in main RAM (lcf_edits.txt)
int CTRDG_IsOptionCartridge(void) {
    if (CTRDG_IsExisting() != 0) {
        if (CTRDGi_IsAgbCartridgeAtInit() == 0) {
            return 1;
        }
    }
    return 0;
}

int CTRDGi_IsAgbCartridgeAtInit(void) {
    return gCtrdgModuleInfo.b.mIsAgbCartridge;
}

int CTRDG_IsExisting(void) {
    CtrdgInfo *info = (CtrdgInfo *) 0x27ffc30;
    CTRDGLock b;
    CTRDGTiming a;
    u8 *rom = (u8 *) 0x8000000;
    int ok = 1;
    u8 tag;
    if (info->mIdHalfword == 0xffff) {
        return 0;
    }
    if (info->b.mDetectPullOut == 1) {
        return 0;
    }
    CTRDGi_LockByProcessor(gCartridgeWork.id, &b);
    CTRDGi_ChangeLatestAccessCycle(&a);
    tag = rom[0xb2];
    if (tag == 0x96 && info->mIdHalfword != *(u16 *) (rom + 0xbe)) {
        goto bad;
    }
    if (tag != 0x96 && info->mIdHalfword != *(u16 *) 0x801fffe) {
        goto bad;
    }
    if (info->mIdWord != *(u32 *) (rom + 0xac) && info->b.mIsAgbCartridge) {
        goto bad;
    }
    goto done;
bad:
    ok = 0;
    info->b.mDetectPullOut = 1;
done:
    CTRDGi_RestoreAccessCycle(&a);
    CTRDGi_UnlockByProcessor(gCartridgeWork.id, &b);
    return ok;
}

void CTRDGi_ChangeLatestAccessCycle(CTRDGTiming *timing) {
    timing->rom1st = (EXMEMCNT & 0xc) >> 2;
    timing->rom2nd = (EXMEMCNT & 0x10) >> 4;
    EXMEMCNT = (EXMEMCNT & ~0xc) | 0xc;
    EXMEMCNT = EXMEMCNT & ~0x10;
}

void CTRDGi_RestoreAccessCycle(CTRDGTiming *timing) {
    EXMEMCNT = (timing->rom1st << 2) | (EXMEMCNT & ~0xc);
    EXMEMCNT = (timing->rom2nd << 4) | (EXMEMCNT & ~0x10);
}

/* Returns with interrupts disabled; the lock is not taken when owner bit 0x40 is set (l->locked != 0). */
void CTRDGi_LockByProcessor(u16 id, CTRDGLock *lockState) {
    for (;;) {
        lockState->irq = OS_DisableInterrupts();
        lockState->locked = OS_ReadOwnerOfLockWord((void *) 0x027fffe8) & 0x40;
        if (lockState->locked) {
            return;
        }
        if (OS_TryLockCartridge(id) == 0) {
            return;
        }
        OS_RestoreInterrupts(lockState->irq);
        WaitByLoop(1);
    }
}

void CTRDGi_UnlockByProcessor(u16 id, CTRDGLock *lockState) {
    if (lockState->locked == 0) {
        OS_UnLockCartridge(id);
    }
    OS_RestoreInterrupts(lockState->irq);
}

void CTRDGi_SendtoPxi(u32 data) {
    while (PXI_SendWordByFifo(0xd, data, 0) != 0) {
        WaitByLoop(1);
    }
}

void CTRDG_Enable(u32 enable) {
    u32 irq = OS_DisableInterrupts();
    gCtrdgEnabled = enable;
    if (CTRDG_IsOptionCartridge() == 0) {
        OS_SetDPermissionsForProtectionRegion(0xf000, enable ? 0x1000 : 0x5000);
    }
    OS_RestoreInterrupts(irq);
}
