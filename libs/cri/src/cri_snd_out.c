#include "registers.h"
#include "cri_snd_out.h"
#include "cri_types.h"


#define AVG(a, b) ((s16) (((a) + (b)) / 2))
#define PACK(lo, hi) (((u32) (u16) (lo)) | ((u32) (u16) (hi) << 16))
#define PACK2(lo, hi) (((u32) (u16) (hi) << 16) | ((u32) (u16) (lo)))

extern void MIi_CpuClearFast(u32, void *, u32);
extern void (*gCriSndOutShortCallback)(SndOut *, void *);
extern char gCriSndOutShortMsg[];

extern void SndOutResetCounters(SndOut *);
extern void SndOutStrmCallback(int, int, void **, u32, int, void *);
extern void SndOutGetSpaceAndFilled(SndOut *, u16 *, u16 *);
extern void SndOutMoveSpaceToFilled(SndOut *, int);
extern u16 SndOutSplitSpace(SndOut *, u16 *, u16 *);
extern s16 *SndOutWriteResampled(SndOut *, s16 *, u32);

char gCriSndOutShortMsg[12] = {'N', 'N', 'S', ':', 's', 'h', 'o', 'r', 't', '.', 0xa, 0};

int SndOutSetup(SndOut *sndOut) {
    int result;
    if (sndOut->flags & 8) {
        return 0;
    }
    MIi_CpuClearFast(0, sndOut->buf, sndOut->size);
    SndOutResetCounters(sndOut);
    result = SetupSndStrm(&sndOut->strm, 1, sndOut->buf, sndOut->size, sndOut->mTimerPeriod, sndOut->mStrmFrames,
                          SndOutStrmCallback, sndOut);
    SetStrmChannelPan(&sndOut->strm, 0, sndOut->mChannelPan);
    NNS_SndStrmSetVolume(&sndOut->strm, sndOut->mVolume);
    SetSndStrmChannelVolume(&sndOut->strm, 0, 0);
    sndOut->prev = 0;
    sndOut->flags |= 8;
    return result;
}

void SndOutStrmCallback(int type, int chCount, void **bufs, u32 n, int format, void *arg) {
    SndOut *sndOut = arg;
    int passed = 0;
    if (type == 1) {
        sndOut->played += n;
        if (sndOut->filled != 0) {
            if (n > sndOut->filled) {
                n = sndOut->filled;
            }
            sndOut->filled -= n;
            sndOut->mPlayedSamples += n >> 1;
        }
        if (!(sndOut->flags & 2)) {
            u32 written = sndOut->mWrittenBytes;
            u32 played = sndOut->played;
            if (played > written) {
                if (played - written < 0x80000000) {
                    passed = 1;
                }
            } else {
                if (written - played >= 0x80000000) {
                    passed = 1;
                }
            }
            if (passed) {
                if (gCriSndOutShortCallback != 0) {
                    gCriSndOutShortCallback(sndOut, gCriSndOutShortMsg);
                }
                sndOut->wpos = sndOut->played % 0x1800;
                sndOut->mWrittenBytes = sndOut->played;
            }
        }
    } else {
        sndOut->played += n;
        sndOut->wpos = sndOut->played % 0x1800;
        sndOut->mWrittenBytes = sndOut->played;
    }
    sndOut->space = 0x1800 - sndOut->filled;
}

int SndOutSetSampleRate(SndOut *sndOut, int rate) {
    if (sndOut == 0) {
        return 0;
    }
    if (sndOut->resample != 0) {
        if (rate == 0xffb) {
            sndOut->mode = 1;
            rate = 0xffb << 3;
        } else if (rate == 0xffb * 2) {
            sndOut->mode = 2;
            rate = 0xffb << 3;
        } else if (rate == 0x2ff1) {
            sndOut->mode = 3;
            rate = 0xffb << 3;
        } else if (rate == 0xffb * 4) {
            sndOut->mode = 4;
            rate = 0xffb << 3;
        } else if (rate == 0x4fe7) {
            sndOut->mode = 5;
            rate = 0xffb << 3;
        } else if (rate == 0x2ff1 * 2) {
            sndOut->mode = 6;
            rate = 0xffb << 3;
        } else {
            sndOut->mode = 8;
        }
    } else {
        sndOut->mode = 8;
    }
    sndOut->mTimerPeriod = (int) (0.5f + 523655.0f / (float) rate);
    if (sndOut->flags & 8) {
        SndOutStop(sndOut);
        SndOutSetup(sndOut);
    }
    return rate;
}

void SndOutStart(SndOut *sndOut) {
    SndOutSetup(sndOut);
    NNS_SndStrmStart(&sndOut->strm);
}

void SndOutStop(SndOut *sndOut) {
    u16 space, filled;
    if (!(sndOut->flags & 8)) {
        return;
    }
    NNS_SndStrmStop(&sndOut->strm);
    sndOut->flags &= ~8;
    SndOutGetSpaceAndFilled(sndOut, &space, &filled);
    if (filled != 0) {
        sndOut->mPlayedSamples += (u32) filled >> 1;
    }
    sndOut->level = 0;
}

void SndOutGetSpaceAndFilled(SndOut *sndOut, u16 *space, u16 *filled) {
    u16 old = REG_IME;
    REG_IME = 0;
    *space = sndOut->space;
    *filled = sndOut->filled;
    REG_IME;
    REG_IME = old;
}

void SndOutMoveSpaceToFilled(SndOut *sndOut, int count) {
    u16 old = REG_IME;
    REG_IME = 0;
    sndOut->space -= count;
    sndOut->filled += count;
    REG_IME;
    REG_IME = old;
}

void SndOutResetCounters(SndOut *sndOut) {
    u16 old = REG_IME;
    REG_IME = 0;
    sndOut->wpos = 0;
    sndOut->space = 0x1800;
    sndOut->filled = 0;
    sndOut->played = 0;
    sndOut->mWrittenBytes = 0;
    sndOut->flags &= ~2;
    REG_IME;
    REG_IME = old;
}

u16 SndOutComputeWriteSize(SndOut *sndOut, u32 inSize, u16 *outSize) {
    u16 first, second;
    u16 space;
    u16 take;
    u16 size;
    u16 ratio;
    if (inSize == 0) {
        *outSize = 0;
        return 0;
    }
    SndOutSplitSpace(sndOut, &first, &second);
    space = first;
    if (space == 0) {
        *outSize = 0;
        return 0;
    }
    take = inSize;
    if (take > 0xc00) {
        take = 0xc00;
    }
    if (take > space) {
        take = space;
    }
    if (sndOut->mode != 8) {
        if (sndOut->mode == 5) {
            if (take < 10) {
                *outSize = 0;
                return take;
            }
            take = (take / 10) * 10;
            ratio = 0;
            size = (take / sndOut->mode) << 3;
        } else if (sndOut->mode == 3 || sndOut->mode == 6) {
            if (take < 6) {
                *outSize = 0;
                return take;
            }
            take = (take / 6) * 6;
            ratio = 0;
            size = (take / sndOut->mode) << 3;
        } else {
            ratio = 8 / sndOut->mode;
            size = take * ratio;
        }
    } else {
        size = take;
        ratio = 1;
    }
    if (size > space) {
        if (sndOut->mode == 3 || sndOut->mode == 5 || sndOut->mode == 6) {
            take = (sndOut->mode * space) / 8;
            *outSize = (take / sndOut->mode) << 3;
        } else {
            take = take - (size - space) / ratio;
            *outSize = take * ratio;
        }
    } else {
        *outSize = size;
    }
    return take;
}

u32 SndOutWrite(SndOut *sndOut, s16 *src, u32 size) {
    SndOutMoveSpaceToFilled(sndOut, size);
    src = SndOutWriteResampled(sndOut, src, size);
    if ((sndOut->flags & 4) && size >= 2) {
        u32 sum = 0;
        u32 i;
        for (i = 0; i < size; i++) {
            int sample = src[i];
            if (sample < 0) {
                sample = -sample;
            }
            sum += sample;
        }
        sndOut->level = sum / (size >> 1);
    }
    return size;
}

u16 SndOutSplitSpace(SndOut *sndOut, u16 *first, u16 *second) {
    u16 space, filled;
    int end;
    SndOutGetSpaceAndFilled(sndOut, &space, &filled);
    end = sndOut->wpos + space;
    if (end > 0x1800) {
        *first = 0x1800 - sndOut->wpos;
        *second = end - 0x1800;
    } else {
        *first = space;
        *second = 0;
    }
    return space;
}

s16 *SndOutWriteResampled(SndOut *sndOut, s16 *src, u32 size) {
    u16 writePos = sndOut->wpos;
    u8 *dst = sndOut->buf + writePos;
    u16 end = writePos + size;
    u16 mode;
    if (end >= 0x1800) {
        end -= 0x1800;
    }
    sndOut->flags |= 2;
    sndOut->mWrittenBytes += size;
    sndOut->wpos = end;
    sndOut->flags &= ~2;
    mode = sndOut->mode;
    if (mode != 8) {
        if (mode == 5) {
            int i;
            int cnt = (int) (size >> 1) / 8;
            for (i = 0; i < cnt; i++) {
                s16 s0 = *src++, s1 = *src++, s2 = *src++, s3 = *src++, s4 = *src++;
                s16 a0 = AVG(sndOut->prev, s0);
                s16 a1 = AVG(s1, s2);
                s16 a2 = AVG(s3, s4);
                ((u32 *) dst)[0] = PACK(a0, s0);
                ((u32 *) dst)[1] = PACK(s1, a1);
                ((u32 *) dst)[2] = PACK(s2, s3);
                ((u32 *) dst)[3] = PACK(a2, s4);
                sndOut->prev = s4;
                dst += 16;
            }
        } else if (mode == 6) {
            int cnt = (int) (size >> 1) / 4;
            int i;
            for (i = 0; i < cnt; i++) {
                s16 s0 = *src++, s1 = *src++, s2 = *src++;
                ((s16 *) dst)[0] = s0;
                ((s16 *) dst)[1] = (s0 + s1 * 2) / 3;
                ((s16 *) dst)[2] = (s2 + s1 * 2) / 3;
                ((s16 *) dst)[3] = s2;
                sndOut->prev = s2;
                dst += 8;
            }
        } else if (mode == 3) {
            int cnt = (int) (size >> 1) / 8;
            int i;
            for (i = 0; i < cnt; i++) {
                s16 s0 = *src++, s1 = *src++, s2 = *src++;
                s16 q1 = (s0 + s1 * 2) / 3;
                s16 q2 = (s2 + s1 * 2) / 3;
                ((s16 *) dst)[0] = (sndOut->prev + s0) / 2;
                ((s16 *) dst)[1] = s0;
                ((s16 *) dst)[2] = (s0 + q1) / 2;
                ((s16 *) dst)[3] = q1;
                ((s16 *) dst)[4] = (q1 + q2) / 2;
                ((s16 *) dst)[5] = q2;
                ((s16 *) dst)[6] = (s2 + q2) / 2;
                ((s16 *) dst)[7] = s2;
                sndOut->prev = s2;
                dst += 16;
            }
        } else if (mode == 4) {
            s16 prev = sndOut->prev;
            int cnt = size >> 2;
            while (cnt > 0) {
                int w = *(int *) src;
                s16 s0 = w << 16 >> 16;
                s16 a0 = AVG(prev, s0);
                s16 a1;
                prev = w >> 16;
                a1 = AVG(prev, s0);
                src += 2;
                cnt -= 2;
                ((u32 *) dst)[0] = PACK2(a0, s0);
                ((u32 *) dst)[1] = PACK2(a1, prev);
                dst += 8;
            }
            sndOut->prev = prev;
        } else if (mode == 2) {
            s16 prev = sndOut->prev;
            int cnt = size >> 3;
            while (cnt > 0) {
                int w = *(int *) src;
                s16 s0, s1, a, b, c, v1, v2, v3;
                s0 = w << 16 >> 16;
                a = AVG(prev, s0);
                b = AVG(prev, a);
                v1 = AVG(a, s0);
                ((u32 *) dst)[0] = PACK(b, a);
                ((u32 *) dst)[1] = PACK(v1, s0);
                s1 = w >> 16;
                c = AVG(s0, s1);
                v2 = AVG(s0, c);
                ((u32 *) dst)[2] = PACK(v2, c);
                v3 = AVG(c, s1);
                ((u32 *) dst)[3] = PACK(v3, s1);
                src += 2;
                cnt -= 2;
                prev = s1;
                dst += 16;
            }
            sndOut->prev = prev;
        } else if (mode == 1) {
            s16 prev = sndOut->prev;
            int cnt = (int) (size >> 1) / 8;
            int i;
            for (i = 0; i < cnt; i++) {
                int w;
                s16 s0, s1, a, b, d, c, end, f;
                s16 v0, v1, v2, v3, v4, v5, v6, v7;
                w = *(int *) src;
                src += 2;
                s0 = w << 16 >> 16;
                a = AVG(prev, s0);
                b = AVG(prev, a);
                v0 = AVG(prev, b);
                ((u32 *) dst)[0] = PACK(v0, b);
                v1 = AVG(b, a);
                ((u32 *) dst)[1] = PACK(v1, a);
                d = AVG(a, s0);
                v2 = AVG(a, d);
                ((u32 *) dst)[2] = PACK(v2, d);
                v3 = AVG(d, s0);
                ((u32 *) dst)[3] = PACK(v3, s0);
                s1 = w >> 16;
                c = AVG(s0, s1);
                end = AVG(s0, c);
                v4 = AVG(s0, end);
                ((u32 *) dst)[4] = PACK(v4, end);
                v5 = AVG(end, c);
                ((u32 *) dst)[5] = PACK(v5, c);
                f = AVG(c, s1);
                v6 = AVG(c, f);
                ((u32 *) dst)[6] = PACK(v6, f);
                v7 = AVG(f, s1);
                ((u32 *) dst)[7] = PACK(v7, s1);
                prev = s1;
                dst += 32;
            }
            sndOut->prev = prev;
        }
    } else {
        MI_CpuCopy8(src, dst, size);
        src += (int) (size >> 1);
    }
    if (sndOut->cb != 0) {
        sndOut->cb(sndOut->id, sndOut->buf + writePos, size);
    }
    return src;
}

u32 SndOutClearSpace(SndOut *sndOut) {
    u16 space, filled;
    u16 size, tail, head;
    int writePos;
    if (sndOut == 0) {
        return 0;
    }
    SndOutGetSpaceAndFilled(sndOut, &space, &filled);
    size = space;
    if (size == 0) {
        return 0;
    }
    writePos = sndOut->wpos;
    if ((int) (writePos + size) <= 0x1800) {
        head = size;
        tail = 0;
    } else {
        head = 0x1800 - writePos;
        tail = writePos + size - 0x1800;
    }
    MI_CpuFill8(sndOut->buf + writePos, 0, head);
    if (tail != 0) {
        MI_CpuFill8(sndOut->buf, 0, tail);
    }
    sndOut->prev = 0;
    return size;
}

u32 SndOutGetFilledSamples(SndOut *sndOut) {
    if (sndOut == 0) {
        return 0;
    }
    return (u32) sndOut->filled >> 1;
}

u32 SndOutGetSpaceSamples(SndOut *sndOut) {
    if (sndOut == 0) {
        return 0;
    }
    return (u32) sndOut->space >> 1;
}

int SndOutSetVolume(SndOut *sndOut, int volume) {
    sndOut->mVolume = volume;
    NNS_SndStrmSetVolume(&sndOut->strm, volume);
    SetSndStrmChannelVolume(&sndOut->strm, 0, 0);
    return volume;
}

void SndOutSetPan(SndOut *sndOut, int pan) {
    int value;
    if (pan == 0) {
        value = 0x40;
    } else if (pan == -15) {
        value = 0;
    } else if (pan == 15) {
        value = 0x7f;
    } else {
        value = ((pan + 15) << 7) / 30;
    }
    sndOut->mChannelPan = value;
    SetStrmChannelPan(&sndOut->strm, 0, value);
}
