#include "cri_obj_b.h"
#include "cri_adx_buf.h"
#include "cri_slot.h"
#include "cri_adx_hooks.h"
#include "cri_state.h"
#include "cri_err.h"

extern void CopyShorts(short *, short *, int);
extern void CriObjStartDecodeJob(CriObj *);

void CriObjStartMonoJob(CriObj *obj, int blocks) {
    CriSlot *slot = obj->mSlot;
    short *pcm = obj->mJobPcm;
    pcm += obj->mWritePos;
    CriSlotSetupMode1(slot, obj->mInput, blocks, pcm, 0);
    CriSlotStart(slot);
}

void CriObjStartStereoJob(CriObj *obj, int blocks) {
    short *pcm = obj->mJobPcm + obj->mWritePos;
    CriSlot *slot = obj->mSlot;
    CriSlotSetupMode2(slot, obj->mInput, blocks * 2, pcm, pcm + obj->mJobPcmStride);
    CriSlotStart(slot);
}

void CriObjStartDecodeJob(CriObj *obj) {
    int samplesLeft, pcmSamples, channels, blocksLeft, padding, space, blocksFit, writePos, endSample, blocks,
        blockSamples, samplesFit;
    channels = obj->mJobChannels;
    blocks = obj->mInputBlocks / channels;
    samplesLeft = obj->mSamplesRemaining;
    blockSamples = obj->mJobBlockSamples;
    endSample = samplesLeft + blockSamples - 1;
    writePos = obj->mWritePos;
    space = obj->mWriteSpace;
    blocksLeft = endSample / blockSamples;
    padding = blockSamples - 1 - (endSample % blockSamples);
    pcmSamples = obj->mJobPcmSamples;
    blocksFit = (pcmSamples - writePos + blockSamples - 1) / blockSamples;
    samplesFit = blocksFit * blockSamples;
    if (blocksLeft < blocksFit) {
        if (writePos + samplesFit - padding < pcmSamples) {
            blocksFit++;
        }
    }
    if (samplesLeft < space) {
        space += padding;
    }
    space = space / blockSamples;
    if (blocks > space) {
        blocks = space;
    }
    if (blocks > blocksLeft) {
        blocks = blocksLeft;
    }
    if (blocks > blocksFit) {
        blocks = blocksFit;
    }
    if (channels == 2) {
        CriObjStartStereoJob(obj, blocks);
    } else {
        CriObjStartMonoJob(obj, blocks);
    }
}

void CopyShorts(short *dst, short *src, int count) {
    while (count > 0) {
        *dst++ = *src++;
        count--;
    }
}

void CriPcmWrapStereo(short *pcm, int wrapOffset, int channelStride, int count) {
    CopyShorts(pcm, pcm + wrapOffset, count);
    CopyShorts(pcm + channelStride, pcm + (channelStride + wrapOffset), count);
}

void CriPcmWrapMono(short *pcm, int wrapOffset, int channelStride, int count) {
    CopyShorts(pcm, pcm + wrapOffset, count);
}

extern void CriPcmWrapMono(short *, int, int, int);
extern void CriPcmWrapStereo(short *, int, int, int);

void CriObjFinishDecodeJob(CriObj *obj) {
    int blockBytes = obj->mJobBlockSize;
    int blockSamples = obj->mJobBlockSamples;
    int writePos = obj->mWritePos;
    short *pcm = obj->mJobPcm;
    int pcmSize = obj->mPcmBufSamples;
    int pcmStride = obj->mPcmStride;
    int blocks, channels, samples, blocksLeft, end, over;
    int endSample = obj->mSamplesRemaining + blockSamples - 1;
    int padding = blockSamples - 1 - (endSample % blockSamples);
    blocks = CriSlotGetResult(obj->mSlot);
    channels = obj->mJobChannels;
    samples = (blocks * blockSamples) / channels;
    blocksLeft = endSample / blockSamples;
    if (blocksLeft * channels <= blocks) {
        samples -= padding;
    }
    end = writePos + samples;
    obj->mDecodedSamples = samples;
    obj->mDecodedBytes = blocks * blockBytes;
    if (end < pcmSize) {
        return;
    }
    over = end - pcmSize;
    if (obj->mJobChannels == 2) {
        CriPcmWrapStereo(pcm, pcmSize, pcmStride, over);
    } else {
        CriPcmWrapMono(pcm, pcmSize, pcmStride, over);
    }
}

void CriObjAdvanceAdx(CriObj *obj) {
    if (obj->state == 1 && CriSlotGetState(obj->mSlot) == 0) {
        obj->mPrepareCallback(obj->mPrepareArg, &obj->mWritePos, &obj->mWriteSpace, &obj->mSamplesRemaining);
        CriObjStartDecodeJob(obj);
        obj->state = 2;
    }
    if (obj->state != 2) {
        return;
    }
    CriSlotRun(obj->mSlot);
    if (CriSlotGetState(obj->mSlot) != 3) {
        return;
    }
    CriObjFinishDecodeJob(obj);
    CriSlotClearDone(obj->mSlot);
    obj->mDoneCallback(obj->mDoneArg, obj->mDecodedBytes, obj->mDecodedSamples);
    obj->state = 3;
}

extern void CriObjReportProgress(CriObj *);

void CriObjAdvance(CriObj *obj) {
    int format = obj->mFormat;
    if (format == 0) {
        CriObjAdvanceAdx(obj);
    } else if (format == 10) {
        CriObjAdvanceAhx(obj);
    }
    if (obj->mProgressCallback != 0) {
        CriObjReportProgress(obj);
    }
}

void CriObjReportProgress(CriObj *obj) {
    int samples = obj->mDecodedSamples;
    int bytes = obj->mDecodedBytes - obj->mReportedBytes;
    if (bytes < 0) {
        bytes = 0x7fffffff - obj->mReportedBytes + obj->mDecodedBytes;
    }
    obj->mProgressCallback(obj->mProgressArg, bytes, obj->mChannelCount * (samples << 1));
    obj->mReportedBytes = obj->mDecodedBytes;
}

volatile CriLock gCriAdxLock;

void CriAdxLockAddRef(void) {
    gCriAdxLock.cnt++;
    if (gCriAdxLock.cnt == 1) {
        gCriAdxLock.f4 = 0;
    }
}

void CriAdxLockReleaseRef(void) {
    gCriAdxLock.cnt--;
    if (gCriAdxLock.cnt == 0) {
        gCriAdxLock.f4 = 0;
    }
}

void CriAdxLockEnter(void) {
    CriLockEnter1();
}

void CriAdxLockLeave(void) {
    CriLockLeave1();
}

/* Empty in this build: the outer API functions (AdxAlloc, AdxGetState, ..., StmEnterApi / StmLeaveApi)
   bracket their inner calls with CriAdxApiEnter / CriAdxApiLeave. */
void CriAdxApiEnter(void) {}

void CriAdxApiLeave(void) {}
