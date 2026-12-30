#include "cri_obj_b.h"
#include "cri_adx_hdr.h"

extern double sqrt(double);
extern double cos(double);

void CriAdxComputeCoefs(int cutoffHz, int sampleRate, short *coef1, short *coef2) {
    double rootTwo = sqrt(2.0);
    float omega = 6.2831855f * cutoffHz / sampleRate;
    float diff = (float) rootTwo - (float) cos(omega);
    float rootTwoLessOne = (float) sqrt(2.0) - 1.0f;
    float root = (diff - (float) sqrt((double) ((diff + rootTwoLessOne) * (diff - rootTwoLessOne)))) / rootTwoLessOne;
    *coef1 = (short) (4096.0f * (2.0f * root));
    *coef2 = (short) (4096.0f * ((0.0f - root) * root));
}

/* 0 when found, -1 when not; *out = the byte offset (even offsets from p are tested). */
int FindHalfword0x80(unsigned char *data, int len, short *out) {
    int lim = len - 1;
    int found = 0x7fffffff;
    int i = 0;
    if (lim > 0) {
        do {
            if (*(unsigned short *) (data + i) == 0x80) {
                if (i >= 0x7fffffff) i = 0x7fffffff;
                found = i;
                break;
            }
            i += 2;
        } while (i < lim);
    }
    if (found != 0x7fffffff) {
        *out = found;
        return 0;
    }
    *out = 0;
    return -1;
}

#define SW16(x) ((((x) >> 8) & 0xff) | (((x) << 8) & 0xff00))
#define SW32(x) ((((x) >> 24) & 0xff) | (((x) >> 8) & 0xff00) | (((x) << 8) & 0xff0000) | ((x) << 24))
#define U16(p) (*(unsigned short *)(p))
#define S16(p) (*(short *)(p))
#define S32(p) (*(int *)(p))

int CriAdxReadBasicInfo(unsigned char *data, int len, short *dataOffset, signed char *encodingType,
                        signed char *bitsPerSample, signed char *blockSize, signed char *numChannels, int *rate,
                        int *total, int *blockSamples) {
    if (len < 16) return -1;
    if ((unsigned short) ((data[0] << 8) | data[1]) != 0x8000) {
        return -2;
    }
    *dataOffset = ((data[2] << 8) | data[3]) + 4;
    *encodingType = ((signed char *) data)[4];
    *blockSize = ((signed char *) data)[5];
    *bitsPerSample = ((signed char *) data)[6];
    *numChannels = ((signed char *) data)[7];
    *rate = (data[8] << 24) | (data[9] << 16) | (data[10] << 8) | data[11];
    *total = (data[12] << 24) | (data[13] << 16) | (data[14] << 8) | data[15];
    if (*bitsPerSample == 0) {
        *blockSamples = 0;
    } else {
        *blockSamples = (*blockSize - 2) * 8 / *bitsPerSample;
    }
    return 0;
}

int CriAdxReadCutoffHz(unsigned char *data, int len, short *cutoffHz) {
    if (len < 0x12) return -1;
    if ((unsigned short) (short) SW16(U16(data)) != 0x8000) {
        return -2;
    }
    if ((short) SW16(S16(data + 2)) < 0xe) {
        return -1;
    }
    *cutoffHz = SW16(U16(data + 0x10));
    return 0;
}

int CriAdxReadVersionAndKeyType(unsigned char *data, int len, unsigned char *version, unsigned char *keyType) {
    if (len < 0x14) return -1;
    if ((unsigned short) (short) SW16(U16(data)) != 0x8000) {
        return -2;
    }
    if ((short) SW16(S16(data + 2)) < 0x10) {
        return -1;
    }
    *version = data[0x12];
    *keyType = data[0x13];
    return 0;
}

int CriAdxReadHistory(unsigned char *data, int len, short *hist1, short *hist2) {
    unsigned char version, keyType;
    if (CriAdxReadVersionAndKeyType(data, len, &version, &keyType) != 0) {
        return -1;
    }
    if (version >= 4) {
        if (len < 0x20) return -1;
        if ((unsigned short) (short) SW16(U16(data)) != 0x8000) {
            return -2;
        }
        if ((short) SW16(S16(data + 2)) < 0x1c) {
            return -1;
        }
        hist1[0] = SW16(U16(data + 0x18));
        hist2[0] = SW16(U16(data + 0x1a));
        hist1[1] = SW16(U16(data + 0x1c));
        hist2[1] = SW16(U16(data + 0x1e));
    } else {
        hist2[1] = 0;
        hist1[1] = 0;
        hist2[0] = 0;
        hist1[0] = 0;
    }
    return 0;
}

int CriAdxReadLoopInfo(unsigned char *data, int len, int *loopWord, short *numLoops, short *entryWord,
                       int *loopStartSample, int *loopStartByte, int *loopEndSample, int *loopEndByte) {
    unsigned char version, keyType;
    int need, offset, result;
    unsigned char *loop;
    *numLoops = 0;
    result = CriAdxReadVersionAndKeyType(data, len, &version, &keyType);
    if (result != 0) {
        return result;
    }
    need = 0x18;
    need += 0x18;
    if (version == 4) {
        need += 0xc;
    }
    if (len < need) return -1;
    if ((unsigned short) (short) SW16(U16(data)) != 0x8000) {
        return -2;
    }
    if ((short) SW16(S16(data + 2)) < need - 4) {
        return -1;
    }
    offset = 0x14;
    if (version == 4) {
        offset += 0xc;
    }
    loop = data + offset;
    *loopWord = (short) SW16(S16(loop));
    *numLoops = SW16(S16(loop + 2));
    if (*numLoops != 1) {
        return -2;
    }
    *entryWord = SW16(S16(loop + 6));
    *loopStartSample = SW32(S32(loop + 8));
    *loopStartByte = SW32(S32(loop + 0xc));
    *loopEndSample = SW32(S32(loop + 0x10));
    *loopEndByte = SW32(S32(loop + 0x14));
    return 0;
}

int CriAdxReadAinf(unsigned char *data, int len, int *ainfLength, signed char *ainfData, short *defaultVolume,
                   short *defaultPan) {
    unsigned char version, keyType;
    int need, offset, result, numLoops;
    unsigned i;
    unsigned char *chunk, *ainfSrc;
    *ainfLength = 0;
    result = CriAdxReadVersionAndKeyType(data, len, &version, &keyType);
    if (result != 0) {
        return result;
    }
    need = 0x18;
    need += 0x24;
    if (version == 4) {
        need += 0xc;
    }
    if (len < need) return -1;
    if ((unsigned short) (short) SW16(U16(data)) != 0x8000) {
        return -2;
    }
    if ((short) SW16(S16(data + 2)) < need - 4) {
        return -1;
    }
    offset = 0x14;
    if (version == 4) {
        offset += 0xc;
    }
    chunk = data + offset;
    numLoops = (short) SW16(S16(chunk + 2));
    offset += 4;
    if (numLoops != 0) {
        offset += 0x14;
    }
    chunk = data + offset;
    if (((chunk[0] << 24) | (chunk[1] << 16) | (chunk[2] << 8) | chunk[3]) != 0x41494e46) {
        return -2;
    }
    *ainfLength = SW32(S32(chunk + 4));
    ainfSrc = data + (offset + 8);
    i = 8;
    do {
        unsigned char a = ainfSrc[0];
        unsigned char b = ainfSrc[1];
        ainfSrc += 2;
        ainfData[0] = a;
        ainfData[1] = b;
        ainfData += 2;
    } while (--i);
    *defaultVolume = SW16(S16(data + 0x18 + offset));
    defaultPan[0] = SW16(S16(data + 0x1c + offset));
    defaultPan[1] = SW16(S16(data + 0x1e + offset));
    return 0;
}

int CriAdxReadFooterSize(unsigned char *data, int len, short *size) {
    if (len < 0x10) return -1;
    if ((unsigned short) (short) SW16(U16(data)) != 0x8001) {
        return -2;
    }
    *size = SW16(S16(data + 2));
    *size = *size + 4;
    return 0;
}
