/* CRI MPEG audio: frame header, layer II allocation/scalefactors/requantisation */
#include "cri_ahx_bitrd.h"
#include "cri_mpa_l2.h"
#include "cri_snd_tbl.h"
#pragma dont_inline on

void SndPlayerSetKey(void *player, void *key) {
    unsigned count;
    unsigned char *src = (unsigned char *) key;
    unsigned char *dst = (unsigned char *) player + 0xa24;
    for (count = 4; count != 0; count--) {
        unsigned char first = src[0], second = src[1];
        src += 2;
        dst[0] = first;
        dst[1] = second;
        dst += 2;
    }
}

int gCriMpaSampleRates[2][4] = {
    {
        22050,
        24000,
        16000,
        0,
    },
    {
        44100,
        48000,
        32000,
        0,
    },
};
int gCriMpaBitRates[2][3][15] = {
    {
        {
            0,
            32,
            48,
            56,
            64,
            80,
            96,
            112,
            128,
            144,
            160,
            176,
            192,
            224,
            256,
        },
        {
            0,
            8,
            16,
            24,
            32,
            40,
            48,
            56,
            64,
            80,
            96,
            112,
            128,
            144,
            160,
        },
        {
            0,
            8,
            16,
            24,
            32,
            40,
            48,
            56,
            64,
            80,
            96,
            112,
            128,
            144,
            160,
        },
    },
    {
        {
            0,
            32,
            64,
            96,
            128,
            160,
            192,
            224,
            256,
            288,
            320,
            352,
            384,
            416,
            448,
        },
        {
            0,
            32,
            48,
            56,
            64,
            80,
            96,
            112,
            128,
            160,
            192,
            224,
            256,
            320,
            384,
        },
        {
            0,
            32,
            40,
            48,
            56,
            64,
            80,
            96,
            112,
            128,
            160,
            192,
            224,
            256,
            320,
        },
    },
};
int gCriMpaJointBounds[3][4] = {
    {
        4,
        8,
        12,
        16,
    },
    {
        4,
        8,
        12,
        16,
    },
    {
        0,
        4,
        8,
        16,
    },
};

int CriMpaReadFrameHdr(CriBits *reader, FrameHdr *hdr) {
    hdr->id = CriBitsRead(reader, 1);
    hdr->layer = 4 - CriBitsRead(reader, 2);
    hdr->nocrc = CriBitsRead(reader, 1) == 0;
    hdr->bitrate = CriBitsRead(reader, 4);
    hdr->freq = CriBitsRead(reader, 2);
    hdr->pad = CriBitsRead(reader, 1);
    hdr->priv = CriBitsRead(reader, 1);
    hdr->mode = CriBitsRead(reader, 2);
    hdr->modeext = CriBitsRead(reader, 2);
    hdr->copy = CriBitsRead(reader, 1);
    hdr->orig = CriBitsRead(reader, 1);
    hdr->emph = CriBitsRead(reader, 2);
    if (hdr->mode != 3 || hdr->modeext != 0) {
        return -1;
    }
    return 0;
}

int CriMpaLookupAllocTable(FrameHdr *hdr, int numChannels, QEnt (**table)[16]) {
    return CriSndGetAllocTable(0, table);
}

void CriMpaSetSbInfo(FrameHdr *hdr, SbInfo *info) {
    int limit;
    if (info->mHasHdrInfo == 0) {
        if (hdr->mode == 3) {
            info->nch = 1;
        } else {
            info->nch = 2;
        }
    }
    if (hdr->layer != 2) {
        limit = 0x20;
    } else {
        limit = CriMpaLookupAllocTable(hdr, info->nch, &info->alloc);
    }
    info->sblimit = limit;
    if (hdr->mode == 1) {
        limit = gCriMpaJointBounds[hdr->layer][hdr->modeext];
    } else {
        limit = info->sblimit;
    }
    info->bound = limit;
    if (info->mHasHdrInfo == 0) {
        info->mSampleRate = gCriMpaSampleRates[hdr->id][hdr->freq];
    }
}

void CriMpaReadAlloc(CriBits *reader, SbInfo *info, int (*alloc)[32]) {
    int subband, channel;
    QEnt(*table)[16] = info->alloc;
    int bound = info->bound, sblimit = info->sblimit, nch = info->nch;
    for (subband = 0; subband < bound; subband++) {
        for (channel = 0; channel < nch; channel++) {
            alloc[channel][subband] = CriBitsRead(reader, table[subband][0].bits);
        }
    }
    for (subband = bound; subband < sblimit; subband++) {
        int value = CriBitsRead(reader, table[subband][0].bits);
        alloc[1][subband] = value;
        alloc[0][subband] = value;
    }
    for (subband = sblimit; subband < 32; subband++) {
        for (channel = 0; channel < nch; channel++) {
            alloc[channel][subband] = 0;
        }
    }
}

void CriMpaReadScaleFactors(CriBits *reader, SbInfo *info, int (*alloc)[32], int (*scaleSelect)[32],
                            int (*scaleFactors)[3][32]) {
    int sblimit = info->sblimit;
    int nch = info->nch;
    int subband, channel;
    short mask;
    if (alloc[0][0] != 0) {
        scaleSelect[0][0] = CriBitsRead(reader, 2);
    } else {
        scaleSelect[0][0] = 0;
    }
    mask = info->mKeyMasks[scaleSelect[0][0]];
    for (subband = 1; subband < sblimit; subband++) {
        if (alloc[0][subband] != 0) {
            scaleSelect[0][subband] = CriBitsRead(reader, 2);
            scaleSelect[0][subband] ^= mask & 3;
        }
        mask >>= 2;
    }
    for (subband = sblimit; subband < 32; subband++) {
        for (channel = 0; channel < nch; channel++) {
            scaleSelect[channel][subband] = 0;
        }
    }
    for (subband = 0; subband < sblimit; subband++) {
        for (channel = 0; channel < nch; channel++) {
            if (alloc[channel][subband] != 0) {
                switch (scaleSelect[channel][subband]) {
                    case 0:
                        scaleFactors[channel][0][subband] = CriBitsRead(reader, 6);
                        scaleFactors[channel][1][subband] = CriBitsRead(reader, 6);
                        scaleFactors[channel][2][subband] = CriBitsRead(reader, 6);
                        break;
                    case 1:
                        scaleFactors[channel][0][subband] = scaleFactors[channel][1][subband] = CriBitsRead(reader, 6);
                        scaleFactors[channel][2][subband] = CriBitsRead(reader, 6);
                        break;
                    case 3:
                        scaleFactors[channel][0][subband] = CriBitsRead(reader, 6);
                        scaleFactors[channel][1][subband] = scaleFactors[channel][2][subband] = CriBitsRead(reader, 6);
                        break;
                    case 2:
                        scaleFactors[channel][0][subband] = scaleFactors[channel][1][subband] =
                            scaleFactors[channel][2][subband] = CriBitsRead(reader, 6);
                        break;
                }
            } else {
                scaleFactors[channel][0][subband] = scaleFactors[channel][1][subband] =
                    scaleFactors[channel][2][subband] = 0x3f;
            }
        }
    }
    for (; sblimit < 32; sblimit++) {
        for (channel = 0; channel < nch; channel++) {
            scaleFactors[channel][0][sblimit] = scaleFactors[channel][1][sblimit] = scaleFactors[channel][2][sblimit] =
                0x3f;
        }
    }
}

int gCriMpaBitMasks[9] = {0, 1, 3, 7, 0xf, 0x1f, 0x3f, 0x7f, 0xff};

// `long` part/subband/channel/numChannels/bound fix the stack frame. The generic grouping loop counts with `code` (the allocation
// value, dead by then); a separate counter variable takes a different callee-saved register.
void CriMpaDecodeSamples(CriBits *reader, SbInfo *info, int (*alloc)[32], int (*scaleFactors)[3][32], long part,
                         short (*samples)[3][32], int *scaleTable) {
    long subband, channel, numChannels, bound;
    QEnt(*table)[16];
    int sblimit;
    sblimit = info->sblimit;
    numChannels = info->nch;
    bound = info->bound;
    table = info->alloc;
    for (subband = 0; subband < sblimit; subband++) {
        for (channel = 0; channel < (subband < bound ? numChannels : 1); channel++) {
            int code = alloc[channel][subband];
            if (code != 0) {
                QEnt *quant = &table[subband][code];
                int scale, offset;
                int factor;
                int sample;
                offset = quant->add;
                scale = quant->mul;
                factor = scaleTable[scaleFactors[channel][part][subband]];
                if (quant->cls == 3) {
                    int width = quant->bits;
                    if (width <= 8) {
                        int packed = CriBitsRead(reader, width * 3);
                        int mask = gCriMpaBitMasks[width];
                        int first = packed & mask;
                        int second = (packed >> width) & mask;
                        int third = (packed >> width) >> width;
                        sample = (scale * first + offset) >> 2;
                        sample = (sample * factor) >> 16;
                        samples[channel][2][subband] = sample;
                        sample = (scale * second + offset) >> 2;
                        sample = (sample * factor) >> 16;
                        samples[channel][1][subband] = sample;
                        sample = (third * scale + offset) >> 2;
                        sample = (sample * factor) >> 16;
                        samples[channel][0][subband] = sample;
                    } else {
                        sample = CriBitsRead(reader, width);
                        sample = (sample * scale + offset) >> 2;
                        sample = (sample * factor) >> 16;
                        samples[channel][0][subband] = sample;
                        sample = CriBitsRead(reader, width);
                        sample = (sample * scale + offset) >> 2;
                        sample = (sample * factor) >> 16;
                        samples[channel][1][subband] = sample;
                        sample = CriBitsRead(reader, width);
                        sample = (sample * scale + offset) >> 2;
                        sample = (sample * factor) >> 16;
                        samples[channel][2][subband] = sample;
                    }
                } else {
                    int levels = quant->grp;
                    int packed = CriBitsRead(reader, quant->bits);
                    if (levels == 3) {
                        sample = (packed % 3 * scale + offset) >> 2;
                        sample = (sample * factor) >> 16;
                        samples[channel][0][subband] = sample;
                        packed /= 3;
                        sample = (packed % 3 * scale + offset) >> 2;
                        sample = (sample * factor) >> 16;
                        samples[channel][1][subband] = sample;
                        packed /= 3;
                        sample = (packed % 3 * scale + offset) >> 2;
                        sample = (sample * factor) >> 16;
                        samples[channel][2][subband] = sample;
                    } else if (levels == 5) {
                        sample = packed % 5;
                        packed /= 5;
                        sample = (sample * scale + offset) >> 2;
                        sample = (sample * factor) >> 16;
                        samples[channel][0][subband] = sample;
                        sample = (packed % 5 * scale + offset) >> 2;
                        sample = (sample * factor) >> 16;
                        samples[channel][1][subband] = sample;
                        packed /= 5;
                        sample = (packed % 5 * scale + offset) >> 2;
                        sample = (sample * factor) >> 16;
                        samples[channel][2][subband] = sample;
                    } else if (levels == 9) {
                        sample = packed % 9;
                        packed /= 9;
                        sample = (sample * scale + offset) >> 2;
                        sample = (sample * factor) >> 16;
                        samples[channel][0][subband] = sample;
                        sample = (packed % 9 * scale + offset) >> 2;
                        sample = (sample * factor) >> 16;
                        samples[channel][1][subband] = sample;
                        packed /= 9;
                        sample = (packed % 9 * scale + offset) >> 2;
                        sample = (sample * factor) >> 16;
                        samples[channel][2][subband] = sample;
                    } else {
                        for (code = 0; code < 3; code++) {
                            sample = packed % levels;
                            sample = (sample * scale + offset) >> 2;
                            sample = (sample * factor) >> 16;
                            samples[channel][code][subband] = sample;
                            packed /= levels;
                        }
                    }
                }
            } else {
                samples[channel][0][subband] = 0;
                samples[channel][1][subband] = 0;
                samples[channel][2][subband] = 0;
            }
            if (numChannels == 2 && subband >= bound) {
                int sampleIndex;
                for (sampleIndex = 0; sampleIndex < 3; sampleIndex++) {
                    samples[1][sampleIndex][subband] = samples[0][sampleIndex][subband];
                }
            }
        }
    }
    for (; sblimit < 32; sblimit++) {
        for (subband = 0; subband < numChannels; subband++) {
            for (channel = 0; channel < 3; channel++) {
                samples[subband][channel][sblimit] = 0;
            }
        }
    }
}
