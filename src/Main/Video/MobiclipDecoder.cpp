#include "Video/MobiclipDecoder.hpp"
extern "C" {
typedef void *(*F4)(void *, void *, u32);
int PlayerNextFrame(P *p) {
    if (p->mAdvancedFrames == p->frames) {
        return 0;
    }
    p->mAdvancedFrames++;
    int old = p->mBufIndex;
    p->mBufIndex = (old + 1) % 2;
    p->src->adv();
    u32 w = *(u32 *) (p->mBuf[p->mBufIndex] + (p->mFrameOffset[p->mBufIndex] + p->mFrameSize[p->mBufIndex]));
    p->mFrameSize[old] = w >> 14;
    p->mAudioBlockCount[old] = w & 0x3fff;
    p->ctx->ptr = p->mBuf[p->mBufIndex] + p->mFrameOffset[p->mBufIndex];
    if (p->mAdvancedFrames < p->frames) {
        p->mFrameOffset[old] = p->src->read(p->mBuf[old], p->mFrameSize[old] + 4);
    }
    for (int i = 0; i < 6; i++) {
        p->ctx->mPlanesY[i] = p->mPlaneY[p->mPlaneIndices[i]];
        p->ctx->mPlanesC[i] = p->mPlaneC[p->mPlaneIndices[i]];
    }
    p->mFrameAudioBlockCount = p->mChannels * p->mAudioBlockCount[p->mBufIndex];
    return 1;
}
}

extern "C" {
extern "C" void *MobiclipAlloc(u32 size);
extern "C" void MobiclipFree(void *p);
void MobiclipFilterFrameEdges(void *);
extern "C" void *GetClampTable();
void ConvertPlanes(void *args);
int MobiclipDecodeType1Frame(Chan *);
void MobiclipDecodeType2Block(Chan *);
extern "C" void MobiclipSetAdpcmState(Chan *, u8 *);
extern "C" void MobiclipDecodeAdpcm(Chan *, u8 *, int, u32);
extern "C" void MIi_CpuCopy16(void *, u32, u32);
extern const int gMobiclipType1FrameSizes[];

int PlayerDecodeFrame(P *p) {
    if (p->mConsumedFrames > p->mDecodedFrames) {
        return 0;
    }
    int k;
    if (*(u16 *) p->ctx->ptr & 0x8000) {
        p->mAdpcmStatePending = 1;
        k = 4;
    } else {
        k = 0;
        p->mAdpcmStatePending = k;
    }
    p->ctx->ptr += p->mDecodeFunc(p->ctx);
    if (p->mFormatLetter == 'N' && p->mFormatDigit == '3') {
        p->ctx->ptr += k;
    }
    p->mPlaneCoefficientScales[p->mPlaneIndices[0]] = p->ctx->mCoefficientScale;
    int i = 0;
    p->mAudioBlocksRead = 0;
    p->mAudioChannelIndex = 0;
    for (i = 0; i < 6; i++) {
        p->mPlaneIndices[i]++;
        if (p->mNumPlanes == p->mPlaneIndices[i]) {
            p->mPlaneIndices[i] = 0;
        }
    }
    p->mDecodedFrames++;
    return 1;
}

struct Conv {
    void *y, *u, *dst;
    u32 w;
    u32 a, b, c;
};
int PlayerConvertFrame(P *p, u32 dest, u32 stride, int filterMode) {
    if (p->mConsumedFrames >= p->mDecodedFrames) {
        return 0;
    }
    if (filterMode != 0) {
        if (p->mFilteredPlaneY == 0) {
            p->mFilteredPlaneY = MobiclipAlloc(p->mHeight << 8);
            if (p->mFilteredPlaneY == 0) {
                return 0;
            }
        }
        if (p->mFilteredPlaneC == 0) {
            p->mFilteredPlaneC = MobiclipAlloc((p->mHeight >> 1) << 8);
            if (p->mFilteredPlaneC == 0) {
                return 0;
            }
        }
        void *s[9];
        s[0] = p->mPlaneY[p->mConvertPlaneIndex];
        s[1] = p->mPlaneC[p->mConvertPlaneIndex];
        s[2] = p->mFilteredPlaneY;
        s[3] = p->mFilteredPlaneC;
        s[4] = (void *) p->mWidth;
        s[5] = (void *) p->mHeight;
        s[6] = p->mPlaneCoefficientScales[p->mConvertPlaneIndex];
        s[7] = GetClampTable();
        if (filterMode == 2) {
            s[8] = 0;
        } else {
            s[8] = (void *) 1;
        }
        MobiclipFilterFrameEdges(s);
        p->mConvertPlaneY = p->mFilteredPlaneY;
        p->mConvertPlaneC = p->mFilteredPlaneC;
    } else {
        p->mConvertPlaneY = p->mPlaneY[p->mConvertPlaneIndex];
        p->mConvertPlaneC = p->mPlaneC[p->mConvertPlaneIndex];
    }
    p->mConvertDest = (void *) dest;
    p->mConvertStride = stride << 1;
    ConvertPlanes(&p->mConvertPlaneY);
    p->mConsumedFrames++;
    p->mConvertPlaneIndex++;
    if (p->mConvertPlaneIndex == p->mNumPlanes) {
        p->mConvertPlaneIndex = 0;
    }
    return 1;
}

int PlayerSkipFrame(P *p) {
    if (p->mConsumedFrames >= p->mDecodedFrames) {
        return 0;
    }
    p->mConsumedFrames++;
    p->mConvertPlaneIndex++;
    if (p->mConvertPlaneIndex == p->mNumPlanes) {
        p->mConvertPlaneIndex = 0;
    }
    return 1;
}

// blocks per channel in the current frame (oc8 = o1e channels times this)
u32 PlayerGetAudioBlockCount(P *p) {
    return p->mAudioBlockCount[p->mBufIndex];
}

#define CH(p) ((Chan *) ((p)->mAudio + (p)->mAudioChannelIndex * 0x14f8))
int PlayerReadAudioBlock(P *p, u32 buffer) {
    if (p->mAudioBlocksRead == p->mFrameAudioBlockCount) {
        return 0;
    }
    u32 t = p->mAudioType;
    if (t == 0) {
        return 0;
    }
    if (t == 1) {
        *(u8 **) (p->mAudio + p->mAudioChannelIndex * 0x14f8) = p->ctx->ptr;
        ((u32 *) CH(p))[1] = buffer;
        p->ctx->ptr += MobiclipDecodeType1Frame(CH(p));
    } else if (t == 2) {
        *(u8 **) (p->mAudio + p->mAudioChannelIndex * 0x14f8) = p->ctx->ptr;
        ((u32 *) CH(p))[1] = buffer;
        MobiclipDecodeType2Block(CH(p));
        p->ctx->ptr += 0x28;
    } else if (t == 3) {
        if (p->mAdpcmStatePending == 1) {
            MobiclipSetAdpcmState(CH(p), p->ctx->ptr);
            p->ctx->ptr += 4;
        }
        MobiclipDecodeAdpcm(CH(p), p->ctx->ptr, 0x80, buffer);
        p->ctx->ptr += 0x80;
    } else {
        MIi_CpuCopy16(p->ctx->ptr, buffer, 0x200);
        p->ctx->ptr += 0x200;
    }
    p->mAudioChannelIndex++;
    if (p->mAudioChannelIndex == p->mChannels) {
        p->mAudioChannelIndex = 0;
        p->mAdpcmStatePending = 0;
    }
    p->mAudioBlocksRead++;
    return 1;
}

// Tests o20 == 0 where PlayerReadAudioBlock tests the type o1c == 0, so a type-0 stream with o20 != 0 skips 0x200.
int PlayerSkipAudioBlock(P *p) {
    if (p->mAudioBlocksRead == p->mFrameAudioBlockCount) {
        return 0;
    }
    if (p->mAudioRate == 0) {
        return 0;
    }
    u32 t = p->mAudioType;
    if (t == 1) {
        u8 *q = p->ctx->ptr;
        p->ctx->ptr = q + gMobiclipType1FrameSizes[((u32) * (u16 *) (q + 2) >> 12) & 3];
    } else if (t == 2) {
        p->ctx->ptr += 0x28;
    } else if (t == 3) {
        if (p->mAdpcmStatePending == 1) {
            p->ctx->ptr += 0x84;
        } else {
            p->ctx->ptr += 0x80;
        }
    } else {
        p->ctx->ptr += 0x200;
    }
    p->mAudioChannelIndex++;
    if (p->mAudioChannelIndex == p->mChannels) {
        p->mAudioChannelIndex = 0;
        p->mAdpcmStatePending = 0;
    }
    p->mAudioBlocksRead++;
    return 1;
}
}

// the byte reader Mobiclip.cpp allocates with new
struct Reader {
    static void *operator new(unsigned long size);
};
const int gMobiclipType1FrameSizes[4] = {0x14, 0xe, 0xc, 0xa};

void *Reader::operator new(unsigned long n) {
    return MobiclipAlloc(n);
}

extern "C" {
void MobiclipFreeReader(void *q) {
    MobiclipFree(q);
}
}
