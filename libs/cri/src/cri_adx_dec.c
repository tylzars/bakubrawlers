#include "cri_obj_b.h"
#include "cri_adx_dec.h"

extern long gCriAdxDecodeBias;
extern int gCriAdxStereoDownmix;     /* decoder variant: 0 = stereo split, else mono downmix */
extern const int gCriAdxNibbleTable[16];

#define SW16(x) ((((x) >> 8) & 0xff) | (((x) << 8) & 0xff00))
#define S16(p) (*(short *) (p))
#define CLIP(v)                                                                                                        \
    if ((v) > 0x7fff || (v) < -0x8000) {                                                                               \
        if ((v) < -0x8000)                                                                                             \
            (v) = -0x8000;                                                                                             \
        else if ((v) > 0x7fff)                                                                                         \
            (v) = 0x7fff;                                                                                              \
    }

static inline int clip16(int v) {
    if (v > 0x7fff || v < -0x8000) {
        if (v < -0x8000) {
            v = -0x8000;
        } else if (v > 0x7fff) {
            v = 0x7fff;
        }
    }
    return v;
}

int CriAdxDecodeMono(unsigned char *src, int numBlocks, short *out, short *hist, short coef1, short coef2,
                     short *keySeed, short keyMul, short keyAdd) {
    int scale = 0;
    int hist2 = 0;
    int i;
    int hist1;
    int code;
    int j;
    hist1 = hist[0];
    hist2 = hist[1];
    i = 0;
    if (numBlocks > 0) {
        do {
            int scaleWord;
            scale = (short) SW16(S16(src));
            if (scale & 0x8000) {
                return i;
            }
            scaleWord = scale ^ *keySeed;
            *keySeed = *keySeed * keyMul + keyAdd;
            *keySeed &= 0x7fff;
            src += 2;
            for (j = 0; j < 0x20; j += 2) {
                scale = (short) ((scaleWord & 0x1fff) + 1);
                code = *(signed char *) src++;
                hist2 = (code >> 4) * scale + ((coef1 * hist1 + coef2 * hist2) >> 12);
                hist2 += gCriAdxDecodeBias;
                hist2 = clip16(hist2);
                *out++ = hist2;
                code = gCriAdxNibbleTable[code & 0xf];
                hist1 = code * scale + ((coef1 * hist2 + coef2 * hist1) >> 12);
                hist1 += gCriAdxDecodeBias;
                hist1 = clip16(hist1);
                *out++ = hist1;
            }
            i++;
        } while (i < numBlocks);
    }
    hist[0] = hist1;
    hist[1] = hist2;
    return numBlocks;
}

int CriAdxDecodeStereoDownmix(unsigned char *src, int numBlocks, short *outL, short *histL, short *outR, short *histR,
                              short coef1, short coef2, short *keySeed, short keyMul, short keyAdd) {
    int sample;
    int i;
    int codeL;
    int codeR;
    int numPairs;
    int hist2L;
    int hist1R;
    int hist1L;
    int mix;
    int hist2R;
    int scaleL;
    int scaleR;
    int scaleWord;
    numPairs = numBlocks / 2;
    hist1L = histL[0];
    hist2L = histL[1];
    hist1R = histR[0];
    hist2R = histR[1];
    i = 0;
    if (numPairs > 0) {
        do {
            scaleL = (short) SW16(S16(src));
            if (scaleL & 0x8000) {
                return i << 1;
            }
            scaleWord = scaleL ^ *keySeed;
            scaleL = (short) ((scaleWord & 0x1fff) + 1);
            *keySeed = *keySeed * keyMul + keyAdd;
            *keySeed &= 0x7fff;
            scaleR = (short) SW16(S16(src + 0x12));
            if (scaleR & 0x8000) {
                return i << 1;
            }
            scaleWord = scaleR ^ *keySeed;
            src += 2;
            *keySeed = *keySeed * keyMul + keyAdd;
            scaleR = (short) ((scaleWord & 0x1fff) + 1);
            *keySeed &= 0x7fff;
            for (sample = 0; sample < 0x20; sample += 2) {
                codeL = *(signed char *) src;
                codeR = *(signed char *) (src + 0x12);
                src++;
                hist2L = (codeL >> 4) * scaleL + ((coef1 * hist1L + coef2 * hist2L) >> 12);
                CLIP(hist2L);
                hist2R = (codeR >> 4) * scaleR + ((coef1 * hist1R + coef2 * hist2R) >> 12);
                CLIP(hist2R);
                mix = (hist2L + hist2R) * 7 / 10;
                CLIP(mix);
                codeL = gCriAdxNibbleTable[codeL & 0xf];
                codeR = gCriAdxNibbleTable[codeR & 0xf];
                *outL++ = *outR++ = mix;
                hist1L = codeL * scaleL + ((coef1 * hist2L + coef2 * hist1L) >> 12);
                CLIP(hist1L);
                hist1R = codeR * scaleR + ((coef1 * hist2R + coef2 * hist1R) >> 12);
                CLIP(hist1R);
                mix = (hist1L + hist1R) * 7 / 10;
                mix += gCriAdxDecodeBias;
                CLIP(mix);
                *outL++ = *outR++ = mix;
            }
            src += 0x12;
            i++;
        } while (i < numPairs);
    }
    histL[0] = hist1L;
    histL[1] = hist2L;
    histR[0] = hist1R;
    histR[1] = hist2R;
    return numBlocks;
}

int CriAdxDecodeStereoSplit(unsigned char *src, int numBlocks, short *outL, short *histL, short *outR, short *histR,
                            short coef1, short coef2, short *keySeed, short keyMul, short keyAdd) {
    int scaleL = 0;
    int scaleR = 0;
    int temp = 0;
    int sample;
    int i = 0;
    int codeL;
    int codeR;
    int numPairs;
    int hist2L = 0;
    int hist1R = 0;
    int hist1L = 0;
    int hist2R;
    int scaleWord;
    hist1L = histL[0];
    hist2L = histL[1];
    hist1R = histR[0];
    hist2R = histR[1];
    numPairs = numBlocks / 2;
    if (numPairs > 0) {
        do {
            scaleL = (short) SW16(S16(src));
            if (scaleL & 0x8000) {
                return i << 1;
            }
            temp = *keySeed;
            scaleWord = scaleL ^ temp;
            scaleL = (short) ((scaleWord & 0x1fff) + 1);
            *keySeed = temp * keyMul + keyAdd;
            *keySeed &= 0x7fff;
            scaleR = (short) SW16(S16(src + 0x12));
            if (scaleR & 0x8000) {
                return i << 1;
            }
            temp = *keySeed;
            scaleWord = scaleR ^ temp;
            src += 2;
            *keySeed = temp * keyMul + keyAdd;
            scaleR = (short) ((scaleWord & 0x1fff) + 1);
            *keySeed &= 0x7fff;
            for (sample = 0; sample < 0x20; sample += 2) {
                codeL = *(signed char *) src;
                codeR = *(signed char *) (src + 0x12);
                src++;
                hist2L = (codeL >> 4) * scaleL + ((coef1 * hist1L + coef2 * hist2L) >> 12);
                temp = gCriAdxDecodeBias;
                hist2L += temp;
                hist2L = clip16(hist2L);
                hist2R = (codeR >> 4) * scaleR + ((coef1 * hist1R + coef2 * hist2R) >> 12);
                hist2R += temp;
                hist2R = clip16(hist2R);
                outL[0] = hist2L;
                codeL = gCriAdxNibbleTable[codeL & 0xf];
                outR[0] = hist2R;
                codeR = gCriAdxNibbleTable[codeR & 0xf];
                hist1L = codeL * scaleL + ((coef1 * hist2L + coef2 * hist1L) >> 12);
                temp = gCriAdxDecodeBias;
                hist1L += temp;
                hist1L = clip16(hist1L);
                hist1R = codeR * scaleR + ((coef1 * hist2R + coef2 * hist1R) >> 12);
                hist1R += temp;
                hist1R = clip16(hist1R);
                outL[1] = hist1L;
                outR[1] = hist1R;
                outL += 2;
                outR += 2;
            }
            src += 0x12;
            i++;
        } while (i < numPairs);
    }
    histL[0] = hist1L;
    histL[1] = hist2L;
    histR[0] = hist1R;
    histR[1] = hist2R;
    return numBlocks;
}

int CriAdxDecodeStereo(unsigned char *src, int numBlocks, short *outL, short *histL, short *outR, short *histR,
                       short coef1, short coef2, short *keySeed, short keyMul, short keyAdd) {
    if (gCriAdxStereoDownmix == 0) {
        return CriAdxDecodeStereoSplit(src, numBlocks, outL, histL, outR, histR, coef1, coef2, keySeed, keyMul, keyAdd);
    }
    return CriAdxDecodeStereoDownmix(src, numBlocks, outL, histL, outR, histR, coef1, coef2, keySeed, keyMul, keyAdd);
}

const int gCriAdxNibbleTable[16] = {
    0, 1, 2, 3, 4, 5, 6, 7, -8, -7, -6, -5, -4, -3, -2, -1,
};

long gCriAdxDecodeBias;
