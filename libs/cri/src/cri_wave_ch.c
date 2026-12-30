/* CRI sound channel objects */
#include "cri_state.h"
#include "cri_sj.h"
#include "cri_wave_ch.h"
#include "cri_file.h"
#include "cri_err.h"
#include "cri_snd_out.h"
#include "cri_file_obj.h"
#include "cri_misc_tail.h"

ChGlob gChGlob;
int gChRefCount;
extern void *gCriRnaVersionPtr;
const char gCriRnaVersion[] = "\nNITRORNA/NITRO Ver.1.03 Build:Apr 28 2008 14:12:44\n\0Append: MW4020\n";

extern void CopyBytes(void *, void *, int);

extern void ChTransferData(Ch *);

int ChGetTransfer(Ch *chan);
int ChIsSndOutStarted(Ch *chan);
void ChTransferData(Ch *chan);
void ChClearSpace(Ch *chan);
void ChAdvance(Ch *chan);

void ChAddRef(void) {
    gCriRnaVersionPtr = (void *) gCriRnaVersion;
    if (gChRefCount == 0) {
        CriMsgInit();
        __clear(&gChGlob, sizeof(ChGlob));
        SndOutInitAll();
        gChGlob.mNumChannelIds = 2;
        gChGlob.ids[0] = 4;
        gChGlob.ids[1] = 5;
    }
    gChRefCount++;
}

void ChReleaseRef(void) {
    int i;
    if (--gChRefCount != 0) {
        return;
    }
    for (i = 0; i < 4; i++) {
        if (gChGlob.ch[i].used == 1) {
            ChDealloc(&gChGlob.ch[i]);
        }
    }
    SndOutNopExitAll();
    CriMsgExit();
}

void ChSetChannelIds(void *ids, int count) {
    if (count > 8) {
        return;
    }
    gChGlob.mNumChannelIds = count;
    if (count <= 0) {
        return;
    }
    if (ids == 0) {
        return;
    }
    CopyBytes(gChGlob.ids, ids, count);
}

Ch *ChAlloc(CriVObj **srcs, int numSources, char *work) {
    Ch *chan;
    int i, j;
    unsigned char id;
    SndOut *sndOut;
    if (numSources <= 0) {
        return 0;
    }
    if (srcs == 0) {
        return 0;
    }
    for (i = 0; i < numSources; i++) {
        if (srcs[i] == 0) {
            return 0;
        }
    }
    for (i = 0; i < 4; i++) {
        if (gChGlob.ch[i].used == 0) {
            break;
        }
    }
    if (i == 4) {
        CriMsgSendText("E04051004:Not enough RNA handle.\n");
        return 0;
    }
    chan = &gChGlob.ch[i];
    chan->ncnt = numSources;
    chan->nch = chan->ncnt;
    for (i = 0; i < chan->nch; i++) {
        chan->src[i] = srcs[i];
    }
    chan->mVolume = 0;
    for (j = 0; j < numSources; j++) {
        id = 0xff;
        if (gChGlob.mAllocIdCallback != 0) {
            gChGlob.mAllocIdCallback(&id);
        } else {
            for (i = 0; i < gChGlob.mNumChannelIds; i++) {
                if (gChGlob.use[i] == 0) {
                    gChGlob.use[i] = 1;
                    id = gChGlob.ids[i];
                    break;
                }
            }
        }
        if (id == 0xff) {
            ChDealloc(chan);
            return 0;
        }
        sndOut = SndOutAlloc(j, work, id);
        if (sndOut == 0) {
            ChDealloc(chan);
            return 0;
        }
        chan->pl[j] = sndOut;
    }
    ChSetNumChannels(chan, chan->ncnt);
    ChSetSampleRate(chan, 0x7fd8);
    ChSetOutputBits(chan, 0x10);
    ChSetVolume(chan, 0);
    if (chan->nch == 2) {
        ChSetPan(chan, 0, -15);
        ChSetPan(chan, 1, 15);
    } else {
        ChSetPan(chan, 0, 0);
    }
    chan->flags = 0;
    chan->used = 1;
    chan->mMonoToStereo = 0;
    chan->mResizePercent = 0;
    chan->mState = 0;
    chan->mRateCode = 0;
    return chan;
}

void ChDealloc(Ch *chan) {
    int i, j;
    if (chan == 0) {
        return;
    }
    ChSetSndOutStarted(chan, 0);
    ChSetTransfer(chan, 0);
    for (i = 0; i < chan->nch; i++) {
        for (j = 0; j < gChGlob.mNumChannelIds; j++) {
            if (gChGlob.ids[j] == chan->pl[i]->id) {
                gChGlob.use[j] = 0;
                break;
            }
        }
        SndOutDealloc(chan->pl[i]);
    }
    chan->used = 0;
}

void ChNopDeallocHook(Ch *a) {}

static inline int nplay(Ch *c) {
    int n;
    if (c->mMonoToStereo >= 1 && c->ncnt == 1 && c->nch == 2) {
        n = 2;
    } else {
        n = c->ncnt;
    }
    return n;
}

void ChSetTransfer(Ch *chan, int enable) {
    int numOutputs, i;
    if (chan == 0) {
        return;
    }
    if (enable == ChGetTransfer(chan)) {
        return;
    }
    if (enable == 1) {
        ChLockEnter();
        numOutputs = nplay(chan);
        for (i = 0; i < numOutputs; i++) {
            SndOutStop(chan->pl[i]);
            chan->pl[i]->mPlayedSamples = 0;
            SndOutSetup(chan->pl[i]);
        }
        chan->mState = 2;
        chan->flags |= 1;
        ChLockLeave();
        chan->mBufReadPos = 0;
        chan->mBufWritePos = 0;
        chan->mBufferedBytes = 0;
    } else if (enable == 0) {
        chan->flags ^= 1;
    }
}

int ChGetTransfer(Ch *chan) {
    int enabled;
    if (chan == 0) {
        return -1;
    }
    if (chan->flags & 1) {
        enabled = 1;
    } else {
        enabled = 0;
    }
    return enabled;
}

void ChSetSndOutStarted(Ch *chan, int started) {
    int numOutputs, i;
    if (chan == 0) {
        return;
    }
    if (started == ChIsSndOutStarted(chan)) {
        return;
    }
    numOutputs = nplay(chan);
    if (started == 1) {
        if ((chan->flags & 8) == 8) {
            return;
        }
        for (i = 0; i < numOutputs; i++) {
            SndOutStart(chan->pl[i]);
        }
        chan->flags = (chan->flags | 2) & ~4;
    } else if (started == 0) {
        for (i = 0; i < numOutputs; i++) {
            SndOutStop(chan->pl[i]);
        }
        chan->flags ^= 2;
    }
}

int ChIsSndOutStarted(Ch *chan) {
    int started;
    if (chan == 0) {
        return -1;
    }
    if (chan->flags & 2) {
        started = 1;
    } else {
        started = 0;
    }
    return started;
}

int ChGetFilledSamples(Ch *chan) {
    if (chan == 0) {
        return -1;
    }
    return SndOutGetFilledSamples(chan->pl[0]);
}

int ChGetSpaceSamples(Ch *chan) {
    if (chan == 0) {
        return -1;
    }
    return SndOutGetSpaceSamples(chan->pl[0]);
}

int ChGetState(Ch *chan) {
    if (chan == 0) {
        return -1;
    }
    return chan->mState;
}

void ChTransferData(Ch *chan) {
    unsigned short writeSize;
    unsigned short channel;
    int avail;
    short *data;
    CriSpan spans[2];
    unsigned otherSize;
    unsigned short sizeL;
    unsigned short sizeR;
    int used;
    int count;
    long samples;
    int zero;
    CriSpan rests[2];
    if (chan->ncnt == 1) {
        if (chan->mBufferedBytes >= 6) {
            spans[0].ptr = 0;
            avail = chan->mBufferedBytes;
            data = chan->mResizeBuf + chan->mBufReadPos;
        } else {
            count = chan->src[0]->vt->size(chan->src[0], 1);
            if (count > 0 || count > 0) {
                chan->src[0]->vt->get(chan->src[0], 1, count, &spans[0]);
                data = spans[0].ptr;
                avail = spans[0].len;
                if (chan->mResizePercent != 0) {
                    if (count >= chan->mResizeSamples * 2) {
                        samples = chan->mResizeSamples;
                        if (avail >= chan->mResizeSamples * 2) {
                            used = (unsigned short) (chan->mResizeSamples * 2);
                        } else {
                            CopyBytes(gChGlob.tmp, data, avail);
                            chan->src[0]->vt->commit(chan->src[0], 0, &spans[0]);
                            used = (unsigned short) (samples * 2 - avail);
                            chan->src[0]->vt->get(chan->src[0], 1, used, &spans[0]);
                            CopyBytes(gChGlob.tmp + avail / 2, spans[0].ptr, spans[0].len);
                            avail = spans[0].len;
                            data = gChGlob.tmp;
                        }
                    } else if (chan->flags & 4) {
                        samples = avail / 2;
                        used = (unsigned short) avail;
                    } else {
                        data = 0;
                        avail = 0;
                        used = 0;
                    }
                    if (avail != 0) {
                        count = (samples * chan->mResizePercent / 100) & ~3;
                        avail = count * 2;
                        CriCrossFadeResizeSamples(data, samples, chan->mResizeBuf + chan->mBufWritePos, count);
                        chan->mBufWritePos += count;
                        data = chan->mResizeBuf + chan->mBufReadPos;
                        chan->mBufferedBytes += (unsigned short) avail;
                    }
                }
            } else {
                avail = chan->mBufferedBytes;
                if (avail == 0) {
                    return;
                }
                data = chan->mResizeBuf + chan->mBufReadPos;
                spans[0].ptr = 0;
            }
        }
        if (chan->nch == 2 && chan->mMonoToStereo >= 1) {
            count = SndOutComputeWriteSize(chan->pl[0], avail, &sizeL);
            otherSize = SndOutComputeWriteSize(chan->pl[1], avail, &sizeR);
            if ((unsigned) count > otherSize) {
                count = otherSize;
                writeSize = sizeR;
            } else {
                writeSize = sizeL;
            }
            if (writeSize != 0 && chan->mMonoToStereo != 2) {
                SndOutWrite(chan->pl[0], data, writeSize);
                SndOutWrite(chan->pl[1], data, writeSize);
            }
        } else {
            count = SndOutComputeWriteSize(chan->pl[0], avail, &writeSize);
            if (writeSize != 0) {
                SndOutWrite(chan->pl[0], data, writeSize);
            }
        }
        if (chan->mResizePercent != 0) {
            if (chan->mBufferedBytes != 0) {
                chan->mBufReadPos += (unsigned) count >> 1;
                chan->mBufferedBytes -= count;
                if (chan->mBufferedBytes < 6) {
                    if (chan->mBufferedBytes != 0) {
                        CopyBytes(chan->mResizeBuf, chan->mResizeBuf + chan->mBufReadPos, chan->mBufferedBytes);
                    }
                    chan->mBufWritePos = (unsigned) chan->mBufferedBytes >> 1;
                    chan->mBufReadPos = 0;
                }
            }
        } else {
            used = count;
        }
    } else {
        int availL = chan->src[0]->vt->size(chan->src[0], 1);
        int availR = chan->src[1]->vt->size(chan->src[1], 1);
        chan->src[0]->vt->get(chan->src[0], 1, availL, &spans[0]);
        chan->src[1]->vt->get(chan->src[1], 1, availR, &spans[1]);
        avail = SndOutComputeWriteSize(chan->pl[0], spans[0].len, &sizeL);
        used = SndOutComputeWriteSize(chan->pl[1], spans[1].len, &sizeR);
        if ((unsigned) avail > (unsigned) used) {
            writeSize = sizeR;
        } else {
            used = avail;
            writeSize = sizeL;
        }
        if (writeSize != 0) {
            SndOutWrite(chan->pl[0], spans[0].ptr, writeSize);
            SndOutWrite(chan->pl[1], spans[1].ptr, writeSize);
        }
    }
    if (spans[0].ptr == 0) {
        return;
    }
    zero = 0;
    for (channel = zero; chan->ncnt > channel; channel++) {
        if (used == spans[channel].len) {
            chan->src[channel]->vt->commit(chan->src[channel], zero, &spans[channel]);
        } else if (used == 0) {
            chan->src[channel]->vt->put(chan->src[channel], 1, &spans[channel]);
        } else {
            CriSplitSpan(&spans[channel], used, &spans[channel], &rests[channel]);
            chan->src[channel]->vt->commit(chan->src[channel], zero, &spans[channel]);
            chan->src[channel]->vt->put(chan->src[channel], 1, &rests[channel]);
        }
    }
}

void ChClearSpace(Ch *chan) {
    int numOutputs, i;
    numOutputs = nplay(chan);
    for (i = 0; i < numOutputs; i++) {
        SndOutClearSpace(chan->pl[i]);
    }
}

void ChAdvance(Ch *chan) {
    if (ChGetTransfer(chan) == 1) {
        ChTransferData(chan);
        return;
    }
    if (ChIsSndOutStarted(chan) != 1) {
        return;
    }
    if (chan->mBufferedBytes != 0) {
        ChTransferData(chan);
    } else {
        ChClearSpace(chan);
    }
    if (SndOutGetFilledSamples(chan->pl[0]) != 0) {
        return;
    }
    chan->mState = 0;
    ChSetSndOutStarted(chan, 0);
}

void ChAdvanceAll(void) {
    int i;
    for (i = 0; i < 4; i++) {
        if (gChGlob.ch[i].used == 1) {
            ChAdvance(&gChGlob.ch[i]);
        }
    }
}

void ChSetNumChannels(Ch *chan, int numChannels) {
    if (chan != 0) {
        chan->ncnt = numChannels;
    }
}

void ChSetSampleRate(Ch *chan, int rate) {
    int i;
    if (chan == 0) {
        return;
    }
    if (SndOutGetResample(chan->pl[0]) == 0) {
        chan->mRateCode = 0;
    } else if (rate == 0x7fd8) {
        chan->mRateCode = 0;
    } else if (rate == 0x7fd8 / 8 || rate == 0x7fd8 / 4 || rate == 0x7fd8 / 2 || rate == 0x2ff1 || rate == 0x2ff1 * 2 ||
               rate == 0x4fe7) {
        chan->mRateCode = rate / 4091;
    } else if (rate == 0x553a) {
        chan->mRateCode = 9;
    } else {
        chan->mRateCode = 0;
        CriMsgSendText("E06110200:Inaccurate frequency.\n");
    }
    for (i = 0; i < chan->nch; i++) {
        chan->mSampleRate = SndOutSetSampleRate(chan->pl[i], rate);
    }
}

void ChSetVolume(Ch *chan, int volume) {
    short clamped;
    int i;
    if (chan == 0) {
        return;
    }
    if (volume >= 0) {
        volume = 0;
    }
    clamped = volume;
    if (clamped <= -999) {
        clamped = -999;
    }
    chan->mVolume = clamped;
    for (i = 0; i < chan->nch; i++) {
        SndOutSetVolume(chan->pl[i], chan->mVolume);
    }
}

void ChSetPan(Ch *chan, int channel, int pan) {
    short clamped;
    if (chan == 0) {
        return;
    }
    if (channel >= chan->nch) {
        return;
    }
    if (pan >= 15) {
        pan = 15;
    }
    clamped = pan;
    if (clamped <= -15) {
        clamped = -15;
    }
    chan->mPan[channel] = clamped;
    if (chan->mMonoToStereo >= 1 && chan->ncnt == 1 && chan->nch == 2) {
        SndOutSetPan(chan->pl[0], -15);
        SndOutSetPan(chan->pl[1], 15);
    } else {
        SndOutSetPan(chan->pl[channel], chan->mPan[channel]);
    }
}

void ChSetOutputBits(Ch *chan, int bits) {
    if (chan != 0) {
        chan->mOutputBits = bits;
    }
}

void ChSetEndOfData(Ch *chan) {
    if (chan != 0) {
        chan->flags |= 4;
    }
}

int ChGetStatePause(Ch *chan) {
    return (chan->flags & 8) == 8 ? 1 : 0;
}

#pragma explicit_zero_data on
void *gCriRnaVersionPtr = 0;
#pragma explicit_zero_data reset
