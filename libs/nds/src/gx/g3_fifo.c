#include <nitro/internal.h>
#include <nitro/private/geom.h>

#define REG_GXFIFO ((vu32 *) 0x04000400)

extern u32 *NNS_G3dGeBuffer; // current command buffer: [0] = word count, then the words
extern volatile s32 NNS_G3dFlagGXDmaAsync; // nonzero while a DMA to the GX FIFO is running
extern s32 NNS_G3dFlagUseFastDma; // 0: use the first DMA helper, nonzero: the second

void NNS_G3dGeWaitSendDL(void);
void FifoBlockSendDoneCallback(void *arg);
void MI_SendGXCommandAsyncFast(s32 ch, const void *src, u32 size, void (*cb)(void *), void *arg);
void MI_SendGXCommandAsync(s32 ch, const void *src, u32 size, void (*cb)(void *), void *arg);

void NNS_G3dGeSetBuffer(u32 *buf) {
    if (NNS_G3dGeBuffer == 0) {
        *buf = 0;
        NNS_G3dGeBuffer = buf;
    }
}

void FlushFifoCommandBuffer(void) {
    u32 n;
    if (NNS_G3dFlagGXDmaAsync != 0) {
        NNS_G3dGeWaitSendDL();
    }
    if (NNS_G3dGeBuffer == 0 || (n = *NNS_G3dGeBuffer) == 0) {
        return;
    }
    MIi_CpuSend32(NNS_G3dGeBuffer + 1, REG_GXFIFO, n << 2);
    *NNS_G3dGeBuffer = 0;
}

void NNS_G3dGeWaitSendDL(void) {
    while (NNS_G3dFlagGXDmaAsync != 0) {
    }
}

void FifoBlockSendDoneCallback(void *arg) {
    *(s32 *) arg = 0;
}

void SendFifoCommandBlock(const void *data, u32 size) {
    const u32 *src = data;
    if (size < 0x100 || GXi_DmaId == -1) {
        NNS_G3dGeBufferOP_N(src[0], src + 1, (size >> 2) - 1);
        return;
    }
    FlushFifoCommandBuffer();
    NNS_G3dFlagGXDmaAsync = 1;
    if (NNS_G3dFlagUseFastDma != 0) {
        MI_SendGXCommandAsyncFast(GXi_DmaId, src, size, FifoBlockSendDoneCallback, (void *) &NNS_G3dFlagGXDmaAsync);
    } else {
        MI_SendGXCommandAsync(GXi_DmaId, src, size, FifoBlockSendDoneCallback, (void *) &NNS_G3dFlagGXDmaAsync);
    }
}

void NNS_G3dGeBufferOP_N(u32 cmd, const void *params, u32 count) {
    u32 *buf = NNS_G3dGeBuffer;
    if (buf != 0) {
        if (NNS_G3dFlagGXDmaAsync != 0) {
            u32 n = buf[0];
            if (n + 1 + count <= 0xc0) {
                buf[0] = n + 1;
                (NNS_G3dGeBuffer + 1)[n] = cmd;
                if (count == 0) {
                    return;
                }
                MIi_CpuCopyFast(params, NNS_G3dGeBuffer + 1 + NNS_G3dGeBuffer[0], count << 2);
                NNS_G3dGeBuffer[0] += count;
                return;
            }
        }
        if (buf[0] != 0) {
            FlushFifoCommandBuffer();
        } else if (NNS_G3dFlagGXDmaAsync != 0) {
            NNS_G3dGeWaitSendDL();
        }
    } else if (NNS_G3dFlagGXDmaAsync != 0) {
        NNS_G3dGeWaitSendDL();
    }
    *REG_GXFIFO = cmd;
    MIi_CpuSend32(params, REG_GXFIFO, count << 2);
}

s32 NNS_G3dFlagUseFastDma;
volatile s32 NNS_G3dFlagGXDmaAsync;
u32 *NNS_G3dGeBuffer;
