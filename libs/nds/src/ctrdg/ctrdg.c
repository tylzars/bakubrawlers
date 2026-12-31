#include <nitro/private/ctrdg_dev.h>

extern vu16 reg_OS_PAUSE; // the 0x04000300 register, an absolute symbol (lcf_edits.txt)

// The cartridge header as read from the slot; the first words also take the logo the BIOS holds.
typedef struct {
    u32 f00;
    u8 logo[0x9c];
    u8 pada0[0xc];
    u32 mGameCode;
    u16 mMakerCode;
    u8 fb2[3];
    u8 mExLsiId[3];
    u8 fb8[6];
    u16 mModuleId;
} CartHeader;

CTRDGWork sCtrdgWork;
CartHeader gCartridgeHeaderCopy __attribute__((aligned(32))); // cache-line aligned for the DMA read
// Work of the cartridge thread: the thread, the pending request and the request buffer.
CtrdgThread gCtrdgTaskWork;

void CTRDG_Init(void) {
    if (sCtrdgWork.init != 0) {
        return;
    }
    sCtrdgWork.init = 1;
    CTRDGi_InitCommon();
    sCtrdgWork.mPulledOut = 0;
    PXI_Init();
    while (!PXI_IsCallbackReady(0xd, 1)) {
    }
    PXI_SetFifoRecvCallback(0xd, (void *) CTRDGi_CallbackForInitModuleInfo);
    CTRDGi_InitModuleInfo();
    PXI_SetFifoRecvCallback(0xd, 0);
    PXI_SetFifoRecvCallback(0xd, (void *) CTRDGi_PulledOutCallback);
    sCtrdgWork.cb = 0;
    CTRDGi_InitTaskThread(&gCtrdgTaskWork);
    PXI_SetFifoRecvCallback(0x11, (void *) ReceiveCtrdgPxiReply);
    CTRDG_Enable(0);
}

typedef struct {
    u16 mIdHalfword;
    u8 mExLsiId[3];
    u8 pad5;
    u16 mMakerCode;
    u32 mIdWord;
} CartInfo;

// Reads the cartridge header and timing. The boot flag register is read through an absolute symbol (lcf_edits.txt).
void CTRDGi_InitModuleInfo(void) {
    CTRDGLock lock;
    CTRDGTiming timing;
    u32 irq;
    u16 ime;
    s32 cart;
    vu16 *reg;
    u16 imeold;
    if (sCtrdgWork.mModuleInfoRead != 0) {
        return;
    }
    reg = &reg_OS_PAUSE;
    sCtrdgWork.mModuleInfoRead = 1;
    if (!(*reg & 1)) {
        return;
    }
    irq = OS_SetIrqMask(0x40000);
    ime = *(vu16 *) 0x04000208;
    *(vu16 *) 0x04000208 = 1;
    CTRDGi_LockByProcessor(gCartridgeWork.id, &lock);
    cart = (EXMEMCNT & 0x8000) >> 15;
    CTRDGi_ChangeLatestAccessCycle(&timing);
    EXMEMCNT &= ~0x8000;
    DC_InvalidateRange((u8 *) &gCartridgeHeaderCopy + 0x80, 0x40);
    MI_DmaCopy16(1, 0x8000080, (u8 *) &gCartridgeHeaderCopy + 0x80, 0x40);
    EXMEMCNT = (EXMEMCNT & ~0x8000) | (cart << 15);
    CTRDGi_RestoreAccessCycle(&timing);
    CTRDGi_UnlockByProcessor(gCartridgeWork.id, &lock);
    if (*(u8 *) 0x027fff9b == 0 && *(u8 *) 0x027fff9a != 0) {
    } else {
        int i;
        CartHeader *hdr = &gCartridgeHeaderCopy;
        CartInfo *dst = (CartInfo *) 0x027ffc30;
        dst->mIdHalfword = hdr->mModuleId;
        i = 0;
        while (i < 3) {
            dst->mExLsiId[i] = hdr->mExLsiId[i];
            i++;
        }
        dst->mMakerCode = hdr->mMakerCode;
        dst->mIdWord = hdr->mGameCode;
        *(u8 *) 0x027fff9b = CTRDG_IsExisting() != 0;
        *(u8 *) 0x027fff9a = 1;
    }
    MIi_CpuCopy32((void *) 0xffff0020, gCartridgeHeaderCopy.logo, 0x9c);
    DC_FlushAll();
    CTRDGi_SendtoPxi((((u32) &gCartridgeHeaderCopy - 0x02000000) >> 5 << 6) | 1);
    while (gCartridgeWork.flag != 1) {
        WaitByLoop(1);
    }
    imeold = *(vu16 *) 0x04000208;
    *(vu16 *) 0x04000208 = ime;
    OS_SetIrqMask(irq);
}

void CTRDGi_CallbackForInitModuleInfo(u32 tag, u32 data) {
    if ((data & 0x3f) == 1) {
        gCartridgeWork.flag = 1;
        return;
    }
    OS_Terminate();
}

void CTRDGi_PulledOutCallback(u32 tag, u32 data) {
    if ((data & 0x3f) == 0x11) {
        u32 r;
        if (sCtrdgWork.mPulledOut != 0) {
            return;
        }
        r = 0;
        if (sCtrdgWork.cb) {
            r = sCtrdgWork.cb();
        }
        if (r) {
            CTRDG_TerminateForPulledOut();
        }
        sCtrdgWork.mPulledOut = 1;
        return;
    }
    OS_Terminate();
}

void CTRDG_TerminateForPulledOut(void) {
    CTRDGi_SendtoPxi(2);
    OS_Terminate();
}

void ReceiveCtrdgPxiReply(u32 tag, u32 data) {
    sCtrdgWork.f04 = 0;
}
