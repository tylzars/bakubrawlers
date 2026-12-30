/* CRI middleware */
#include "cri_adx_player.h"
#include "cri_misc_tail.h"
#include "cri_slot.h"
#include "cri_adx_err.h"
#include "cri_adx_hdr.h"
#include "cri_obj_b.h"
#include "cri_adx_dec.h"
typedef struct CriGlobals {
    int f0, f4;
    int init; /* 0x08 */
} CriGlobals;
typedef struct CriDecGlobals {
    void (*mAhxKeyCallback)(CriPlay *, short *);   /* 0x00 */
    short mDefaultKey[3];                    /* 0x04 */
    short pad16;
    int mIgnoreErrors;                         /* 0x0c */
} CriDecGlobals;

extern CriObj gCriObjs[4];
/* also read by cri_snd_tbl.c */
const short gCriPrimeTable[1024] = {
    16411, 16417, 16421, 16427, 16433, 16447, 16451, 16453, 16477, 16481, 16487, 16493, 16519, 16529, 16547, 16553,
    16561, 16567, 16573, 16603, 16607, 16619, 16631, 16633, 16649, 16651, 16657, 16661, 16673, 16691, 16693, 16699,
    16703, 16729, 16741, 16747, 16759, 16763, 16787, 16811, 16823, 16829, 16831, 16843, 16871, 16879, 16883, 16889,
    16901, 16903, 16921, 16927, 16931, 16937, 16943, 16963, 16979, 16981, 16987, 16993, 17011, 17021, 17027, 17029,
    17033, 17041, 17047, 17053, 17077, 17093, 17099, 17107, 17117, 17123, 17137, 17159, 17167, 17183, 17189, 17191,
    17203, 17207, 17209, 17231, 17239, 17257, 17291, 17293, 17299, 17317, 17321, 17327, 17333, 17341, 17351, 17359,
    17377, 17383, 17387, 17389, 17393, 17401, 17417, 17419, 17431, 17443, 17449, 17467, 17471, 17477, 17483, 17489,
    17491, 17497, 17509, 17519, 17539, 17551, 17569, 17573, 17579, 17581, 17597, 17599, 17609, 17623, 17627, 17657,
    17659, 17669, 17681, 17683, 17707, 17713, 17729, 17737, 17747, 17749, 17761, 17783, 17789, 17791, 17807, 17827,
    17837, 17839, 17851, 17863, 17881, 17891, 17903, 17909, 17911, 17921, 17923, 17929, 17939, 17957, 17959, 17971,
    17977, 17981, 17987, 17989, 18013, 18041, 18043, 18047, 18049, 18059, 18061, 18077, 18089, 18097, 18119, 18121,
    18127, 18131, 18133, 18143, 18149, 18169, 18181, 18191, 18199, 18211, 18217, 18223, 18229, 18233, 18251, 18253,
    18257, 18269, 18287, 18289, 18301, 18307, 18311, 18313, 18329, 18341, 18353, 18367, 18371, 18379, 18397, 18401,
    18413, 18427, 18433, 18439, 18443, 18451, 18457, 18461, 18481, 18493, 18503, 18517, 18521, 18523, 18539, 18541,
    18553, 18583, 18587, 18593, 18617, 18637, 18661, 18671, 18679, 18691, 18701, 18713, 18719, 18731, 18743, 18749,
    18757, 18773, 18787, 18793, 18797, 18803, 18839, 18859, 18869, 18899, 18911, 18913, 18917, 18919, 18947, 18959,
    18973, 18979, 19001, 19009, 19013, 19031, 19037, 19051, 19069, 19073, 19079, 19081, 19087, 19121, 19139, 19141,
    19157, 19163, 19181, 19183, 19207, 19211, 19213, 19219, 19231, 19237, 19249, 19259, 19267, 19273, 19289, 19301,
    19309, 19319, 19333, 19373, 19379, 19381, 19387, 19391, 19403, 19417, 19421, 19423, 19427, 19429, 19433, 19441,
    19447, 19457, 19463, 19469, 19471, 19477, 19483, 19489, 19501, 19507, 19531, 19541, 19543, 19553, 19559, 19571,
    19577, 19583, 19597, 19603, 19609, 19661, 19681, 19687, 19697, 19699, 19709, 19717, 19727, 19739, 19751, 19753,
    19759, 19763, 19777, 19793, 19801, 19813, 19819, 19841, 19843, 19853, 19861, 19867, 19889, 19891, 19913, 19919,
    19927, 19937, 19949, 19961, 19963, 19973, 19979, 19991, 19993, 19997, 20011, 20021, 20023, 20029, 20047, 20051,
    20063, 20071, 20089, 20101, 20107, 20113, 20117, 20123, 20129, 20143, 20147, 20149, 20161, 20173, 20177, 20183,
    20201, 20219, 20231, 20233, 20249, 20261, 20269, 20287, 20297, 20323, 20327, 20333, 20341, 20347, 20353, 20357,
    20359, 20369, 20389, 20393, 20399, 20407, 20411, 20431, 20441, 20443, 20477, 20479, 20483, 20507, 20509, 20521,
    20533, 20543, 20549, 20551, 20563, 20593, 20599, 20611, 20627, 20639, 20641, 20663, 20681, 20693, 20707, 20717,
    20719, 20731, 20743, 20747, 20749, 20753, 20759, 20771, 20773, 20789, 20807, 20809, 20849, 20857, 20873, 20879,
    20887, 20897, 20899, 20903, 20921, 20929, 20939, 20947, 20959, 20963, 20981, 20983, 21001, 21011, 21013, 21017,
    21019, 21023, 21031, 21059, 21061, 21067, 21089, 21101, 21107, 21121, 21139, 21143, 21149, 21157, 21163, 21169,
    21179, 21187, 21191, 21193, 21211, 21221, 21227, 21247, 21269, 21277, 21283, 21313, 21317, 21319, 21323, 21341,
    21347, 21377, 21379, 21383, 21391, 21397, 21401, 21407, 21419, 21433, 21467, 21481, 21487, 21491, 21493, 21499,
    21503, 21517, 21521, 21523, 21529, 21557, 21559, 21563, 21569, 21577, 21587, 21589, 21599, 21601, 21611, 21613,
    21617, 21647, 21649, 21661, 21673, 21683, 21701, 21713, 21727, 21737, 21739, 21751, 21757, 21767, 21773, 21787,
    21799, 21803, 21817, 21821, 21839, 21841, 21851, 21859, 21863, 21871, 21881, 21893, 21911, 21929, 21937, 21943,
    21961, 21977, 21991, 21997, 22003, 22013, 22027, 22031, 22037, 22039, 22051, 22063, 22067, 22073, 22079, 22091,
    22093, 22109, 22111, 22123, 22129, 22133, 22147, 22153, 22157, 22159, 22171, 22189, 22193, 22229, 22247, 22259,
    22271, 22273, 22277, 22279, 22283, 22291, 22303, 22307, 22343, 22349, 22367, 22369, 22381, 22391, 22397, 22409,
    22433, 22441, 22447, 22453, 22469, 22481, 22483, 22501, 22511, 22531, 22541, 22543, 22549, 22567, 22571, 22573,
    22613, 22619, 22621, 22637, 22639, 22643, 22651, 22669, 22679, 22691, 22697, 22699, 22709, 22717, 22721, 22727,
    22739, 22741, 22751, 22769, 22777, 22783, 22787, 22807, 22811, 22817, 22853, 22859, 22861, 22871, 22877, 22901,
    22907, 22921, 22937, 22943, 22961, 22963, 22973, 22993, 23003, 23011, 23017, 23021, 23027, 23029, 23039, 23041,
    23053, 23057, 23059, 23063, 23071, 23081, 23087, 23099, 23117, 23131, 23143, 23159, 23167, 23173, 23189, 23197,
    23201, 23203, 23209, 23227, 23251, 23269, 23279, 23291, 23293, 23297, 23311, 23321, 23327, 23333, 23339, 23357,
    23369, 23371, 23399, 23417, 23431, 23447, 23459, 23473, 23497, 23509, 23531, 23537, 23539, 23549, 23557, 23561,
    23563, 23567, 23581, 23593, 23599, 23603, 23609, 23623, 23627, 23629, 23633, 23663, 23669, 23671, 23677, 23687,
    23689, 23719, 23741, 23743, 23747, 23753, 23761, 23767, 23773, 23789, 23801, 23813, 23819, 23827, 23831, 23833,
    23857, 23869, 23873, 23879, 23887, 23893, 23899, 23909, 23911, 23917, 23929, 23957, 23971, 23977, 23981, 23993,
    24001, 24007, 24019, 24023, 24029, 24043, 24049, 24061, 24071, 24077, 24083, 24091, 24097, 24103, 24107, 24109,
    24113, 24121, 24133, 24137, 24151, 24169, 24179, 24181, 24197, 24203, 24223, 24229, 24239, 24247, 24251, 24281,
    24317, 24329, 24337, 24359, 24371, 24373, 24379, 24391, 24407, 24413, 24419, 24421, 24439, 24443, 24469, 24473,
    24481, 24499, 24509, 24517, 24527, 24533, 24547, 24551, 24571, 24593, 24611, 24623, 24631, 24659, 24671, 24677,
    24683, 24691, 24697, 24709, 24733, 24749, 24763, 24767, 24781, 24793, 24799, 24809, 24821, 24841, 24847, 24851,
    24859, 24877, 24889, 24907, 24917, 24919, 24923, 24943, 24953, 24967, 24971, 24977, 24979, 24989, 25013, 25031,
    25033, 25037, 25057, 25073, 25087, 25097, 25111, 25117, 25121, 25127, 25147, 25153, 25163, 25169, 25171, 25183,
    25189, 25219, 25229, 25237, 25243, 25247, 25253, 25261, 25301, 25303, 25307, 25309, 25321, 25339, 25343, 25349,
    25357, 25367, 25373, 25391, 25409, 25411, 25423, 25439, 25447, 25453, 25457, 25463, 25469, 25471, 25523, 25537,
    25541, 25561, 25577, 25579, 25583, 25589, 25601, 25603, 25609, 25621, 25633, 25639, 25643, 25657, 25667, 25673,
    25679, 25693, 25703, 25717, 25733, 25741, 25747, 25759, 25763, 25771, 25793, 25799, 25801, 25819, 25841, 25847,
    25849, 25867, 25873, 25889, 25903, 25913, 25919, 25931, 25933, 25939, 25943, 25951, 25969, 25981, 25997, 25999,
    26003, 26017, 26021, 26029, 26041, 26053, 26083, 26099, 26107, 26111, 26113, 26119, 26141, 26153, 26161, 26171,
    26177, 26183, 26189, 26203, 26209, 26227, 26237, 26249, 26251, 26261, 26263, 26267, 26293, 26297, 26309, 26317,
    26321, 26339, 26347, 26357, 26371, 26387, 26393, 26399, 26407, 26417, 26423, 26431, 26437, 26449, 26459, 26479,
    26489, 26497, 26501, 26513, 26539, 26557, 26561, 26573, 26591, 26597, 26627, 26633, 26641, 26647, 26669, 26681,
};

extern void *memset(void *, int, int);

CriGlobals gCri = {0};
CriDecGlobals gCriDecGlobals = {0};
CriObj gCriObjs[4];

int CriKeyInit(void) {
    gCri.init++;
    return 0;
}

int CriKeyGenerate(signed char *text, int length, short *outSeed, short *outMul, short *outAdd) {
    int i;
    short seed, mul, add;
    if (gCri.init == 0) {
        CriKeyInit();
    }
    *outSeed = 0;
    *outMul = 0;
    *outAdd = 0;
    if (text == 0 && length <= 0) {
        return 0;
    }
    seed = gCriPrimeTable[256];
    for (i = 0; i < length; i++) {
        seed = gCriPrimeTable[(seed * gCriPrimeTable[128 + text[i]]) % 1024];
    }
    mul = gCriPrimeTable[512];
    for (i = 0; i < length; i++) {
        mul = gCriPrimeTable[(mul * gCriPrimeTable[128 + text[i]]) % 1024];
    }
    add = gCriPrimeTable[768];
    for (i = 0; i < length; i++) {
        add = gCriPrimeTable[(add * gCriPrimeTable[128 + text[i]]) % 1024];
    }
    *outSeed = seed;
    *outMul = mul;
    *outAdd = add;
    return 0;
}

void CriObjSetIgnoreErrors(int ignore);
int CriObjGetDecodeKey(CriObj *obj, unsigned version, unsigned flags, int total, short *outSeed, short *outMul,
                       short *outAdd);

void CriObjSetIgnoreErrors(int ignore) {
    gCriDecGlobals.mIgnoreErrors = ignore;
}

int CriObjGetIgnoreErrors(void) {
    return gCriDecGlobals.mIgnoreErrors;
}

void CriObjInitAll(void) {
    CriSlotClearAll();
    CriKeyInit();
    __clear(gCriObjs, sizeof(gCriObjs));
    CriObjSetIgnoreErrors(0);
}

int CriObjDefaultPrepare(void *arg, int *outPos, int *outSpace, int *outRemaining) {
    CriObj *obj = arg;
    *outPos = obj->mNextWritePos;
    *outSpace = obj->mPcmBufSamples - obj->mNextWritePos;
    *outRemaining = obj->mTotalSamples - obj->mDecodedTotal;
    return (int) obj->mPcmBuf;
}

void CriObjDefaultDone(void *arg, int unused, int count) {
    CriObj *obj = arg;
    obj->mNextWritePos += count;
    obj->mDecodedTotal += count;
}

void CriObjClearAinf(CriObj *obj) {
    enum { ZERO } zero = ZERO;
    unsigned i;
    signed char *data;
    obj->mAinfLength = zero;
    obj->mDefaultVolume = zero;
    obj->mDefaultPan = -128;
    obj->mDefaultPan2 = -128;
    data = obj->mAinfData;
    i = 4;
    do {
        data[0] = (unsigned char) zero;
        data[1] = (unsigned char) zero;
        data[2] = (unsigned char) zero;
        data[3] = (unsigned char) zero;
        data += 4;
    } while (--i);
}

CriObj *CriObjAlloc(int nch, short *buf, int samples, int stride) {
    CriObj *entry = gCriObjs;
    int i;
    CriObj *obj;
    for (i = 0; i < 4; i++) {
        if (entry->used == 0) {
            break;
        }
        entry++;
    }
    if (i == 4) {
        return 0;
    }
    obj = &gCriObjs[i];
    memset(obj, 0, 0xec);
    gCriObjs[i].used = 1;
    obj->mSlot = CriSlotAlloc();
    if (obj->mSlot == 0) {
        CriObjDealloc(obj);
        return 0;
    }
    obj->i38 = nch;
    obj->mPcmBuf = buf;
    obj->mPcmBufSamples = samples;
    obj->mPcmStride = stride;
    obj->mPrepareCallback = CriObjDefaultPrepare;
    obj->mPrepareArg = obj;
    obj->mDoneCallback = CriObjDefaultDone;
    obj->mDoneArg = obj;
    CriObjClearAinf(obj);
    return obj;
}

void CriObjDealloc(CriObj *obj) {
    CriSlot *slot;
    if (obj == 0) {
        return;
    }
    slot = obj->mSlot;
    obj->mSlot = 0;
    CriSlotDealloc(slot);
    memset(obj, 0, 0xec);
    obj->used = 0;
}

int CriObjDecodeHeaderAdx(CriObj *obj, unsigned char *input, int length) {
    int unused;
    short history[4];
    short ahxAdd, ahxMul, ahxSeed;
    short ahxKey;
    short headerLength;
    short seed, mul, add;
    unsigned char version, flags;
    if (((int) input & 1) && CriObjGetIgnoreErrors() == 0) {
        SendErrConcat("E04102501 adxsjd_decode_prep: ", "The data alignment is illegal.");
        return -1;
    }
    obj->s2 = 1;
    if (CriAdxReadBasicInfo(input, length, &headerLength, &obj->mEncodingType, &obj->mBitsPerSample, &obj->mBlockSize,
                            &obj->mChannelCount, &obj->mSampleRate, &obj->mTotalSamples, &obj->mBlockSamples) < 0) {
        return 0;
    }
    if (obj->mEncodingType > 4) {
        if (obj->mAhx == 0) {
            SendErrConcat("E1060101 ADXB_DecodeHeaderAdx: ", "can't play AHX data by this handle");
            return -1;
        }
        obj->mBitsPerSample = 8;
        obj->mBlockSize = obj->mChannelCount * 0xc0;
        obj->mBlockSamples = 0x60;
        obj->mFormat = 10;
        obj->mCutoffHz = 0;
        obj->mLoopCount = 0;
        obj->s26 = 0;
        obj->i20 = 0;
        obj->mLoopStartSample = 0;
        obj->mLoopStartByte = 0;
        obj->mLoopEndSample = 0;
        obj->mLoopEndByte = 0;
        obj->mDecodedTotal = 0;
        if (CriAdxReadVersionAndKeyType(input, length, &version, &flags) < 0) {
            return 0;
        }
        ahxKey = 0;
        if (CriObjGetDecodeKey(obj, version, flags, obj->mTotalSamples, &ahxSeed, &ahxMul, &ahxAdd) < 0) {
            return -1;
        }
        if (gCriDecGlobals.mAhxKeyCallback != 0) {
            gCriDecGlobals.mAhxKeyCallback(obj->mAhx, &ahxKey);
        }
    } else {
        if (CriAdxReadVersionAndKeyType(input, length, &version, &flags) < 0) {
            return 0;
        }
        if (CriObjGetDecodeKey(obj, version, flags, obj->mTotalSamples, &seed, &mul, &add) < 0) {
            return -1;
        }
        CriSlotSetKey(obj->mSlot, seed, mul, add);
        if (CriAdxReadCutoffHz(input, length, &obj->mCutoffHz) < 0) {
            return 0;
        }
        if (CriAdxReadHistory(input, length, &history[2], &history[0]) < 0) {
            return 0;
        }
        CriSlotSetCutoff(obj->mSlot, obj->mSampleRate, obj->mCutoffHz);
        CriSlotSetHistory(obj->mSlot, &history[2], &history[0]);
        CriAdxReadLoopInfo(input, length, &obj->i20, &obj->mLoopCount, &obj->s26, &obj->mLoopStartSample,
                           &obj->mLoopStartByte, &obj->mLoopEndSample, &obj->mLoopEndByte);
        CriAdxReadAinf(input, length, &obj->mAinfLength, obj->mAinfData, &obj->mDefaultVolume, &obj->mDefaultPan);
        obj->mFormat = 0;
    }
    obj->mJobChannels = obj->mChannelCount;
    obj->mJobBlockSize = obj->mBlockSize;
    obj->mJobBlockSamples = obj->mBlockSamples;
    obj->mJobPcm = obj->mPcmBuf;
    obj->mJobPcmSamples = obj->mPcmBufSamples;
    obj->mJobPcmStride = obj->mPcmStride;
    obj->mNextWritePos = 0;
    return headerLength;
}

void CriObjApplyDefaultFormat(CriObj *obj) {
    obj->s2 = 1;
    obj->mSampleRate = 0xbb80;
    obj->mChannelCount = 2;
    obj->mBitsPerSample = 16;
    obj->mTotalSamples = 0x7fffffff;
    obj->mBlockSize = 0x7f;
    obj->mBlockSamples = 0x400;
    obj->mFormat = obj->mDefaultFormat;
    obj->mJobChannels = obj->mChannelCount;
    obj->mJobBlockSize = obj->mBlockSize;
    obj->mJobBlockSamples = obj->mBlockSamples;
    obj->mJobPcm = obj->mPcmBuf;
    obj->mJobPcmSamples = obj->mPcmBufSamples;
    obj->mJobPcmStride = obj->mPcmStride;
    obj->mNextWritePos = 0;
    obj->mCutoffHz = 0;
    obj->mLoopCount = 0;
    obj->s26 = 0;
    obj->i20 = 0;
    obj->mLoopStartSample = 0;
    obj->mLoopStartByte = 0;
    obj->mLoopEndSample = 0;
    obj->mLoopEndByte = 0;
    obj->mDecodedTotal = 0;
}

int CriObjDecodeHeader(CriObj *obj, unsigned char *data, int len) {
    CriObjClearAinf(obj);
    if ((unsigned short) ((data[0] << 8) | data[1]) != 0x8000) {
        return -1;
    }
    return CriObjDecodeHeaderAdx(obj, data, len);
}

void CriObjSetPrepareCallback(CriObj *obj, CriObjPrepareCb callback, void *arg) {
    obj->mPrepareCallback = callback;
    obj->mPrepareArg = arg;
}
int CriObjGetPcmBuf(CriObj *obj) {
    return (int) obj->mPcmBuf;
}
int CriObjGetFormat(CriObj *obj) {
    return obj->mFormat;
}
int CriObjGetSampleRate(CriObj *obj) {
    return obj->mSampleRate;
}
int CriObjGetNumChannels(CriObj *obj) {
    if (obj != 0) {
        return obj->mChannelCount;
    }
    SendErr("E2005042701 : NULL pointer is passed.");
    return -1;
}
int CriObjGetBitsPerSample(CriObj *obj) {
    return obj->mBitsPerSample;
}
int CriObjGetOutputBits(CriObj *obj) {
    return 16;
}
int CriObjGetBlockSamples(CriObj *obj) {
    return obj->mBlockSamples;
}
int CriObjGetTotalSamples(CriObj *obj) {
    return obj->mTotalSamples;
}
int CriObjGetNumLoops(CriObj *obj) {
    return obj->mLoopCount;
}
int CriObjGetLoopStartSample(CriObj *obj) {
    return obj->mLoopStartSample;
}
int CriObjGetLoopStartByte(CriObj *obj) {
    if (obj == 0) {
        return 0;
    }
    return obj->mLoopStartByte;
}
int CriObjGetLoopEndSample(CriObj *obj) {
    return obj->mLoopEndSample;
}
int CriObjGetLoopEndByte(CriObj *obj) {
    return obj->mLoopEndByte;
}
int CriObjGetAinfLength(CriObj *obj) {
    return obj->mAinfLength;
}
int CriObjGetDefaultVolume(CriObj *obj) {
    return obj->mDefaultVolume;
}
int CriObjGetDefaultPan(CriObj *obj, int channel) {
    return (&obj->mDefaultPan)[channel];
}

/* mHistory and mKeySeed / mKeyMul / mKeyAdd only (not mCoef1 / mCoef2). */
void CriObjSaveSlotValues(CriObj *obj) {
    CriSlotGetHistory(obj->mSlot, obj->mSavedHistory, obj->mSavedHistory2);
    CriSlotGetKey(obj->mSlot, &obj->mSavedKeySeed, &obj->mSavedKeyMul, &obj->mSavedKeyAdd);
}

void CriObjRestoreSlotValues(CriObj *obj) {
    CriSlotSetHistory(obj->mSlot, obj->mSavedHistory, obj->mSavedHistory2);
    CriSlotSetKey(obj->mSlot, obj->mSavedKeySeed, obj->mSavedKeyMul, obj->mSavedKeyAdd);
}

int CriObjGetDecodeKey(CriObj *obj, unsigned version, unsigned flags, int total, short *outSeed, short *outMul,
                       short *outAdd) {
    char buf[16];
    if (version < 4) {
        *outSeed = 0;
        *outMul = 0;
        *outAdd = 0;
    } else if (flags >= 16) {
        CriFormatString(buf, 16, "%08X");
        CriKeyGenerate((signed char *) buf, 8, outSeed, outMul, outAdd);
    } else if (flags >= 8) {
        if (obj->mKeySeed == 0 && obj->mKeyMul == 0 && obj->mKeyAdd == 0) {
            obj->mKeySeed = gCriDecGlobals.mDefaultKey[0];
            obj->mKeyMul = gCriDecGlobals.mDefaultKey[1];
            obj->mKeyAdd = gCriDecGlobals.mDefaultKey[2];
        }
        *outSeed = obj->mKeySeed;
        *outMul = obj->mKeyMul;
        *outAdd = obj->mKeyAdd;
    } else {
        *outSeed = 0;
        *outMul = 0;
        *outAdd = 0;
    }
    return 0;
}

int CriObjGetState(CriObj *obj) {
    return obj->state;
}

void CriObjSetInput(CriObj *obj, void *data, int len) {
    if (obj->mFormat == 0) {
        obj->mInput = data;
        obj->mInputBlocks = len / obj->mBlockSize;
        obj->i74 = 0;
    } else {
        obj->mInput = data;
        obj->mInputBlocks = len / ((obj->mBitsPerSample / 8) * obj->mChannelCount);
        obj->i74 = 0;
    }
    obj->mDecodedSamples = 0;
    obj->mDecodedBytes = 0;
    obj->ie0 = 0;
    obj->mReportedBytes = 0;
}

void StartCriObj(CriObj *obj) {
    if (obj->state == 0) {
        obj->state = 1;
    }
}   /* nothing unless state is 0 */

/* CriSlotStop also zeroes the slot's state and mHistory values (the ones CriObjSaveSlotValues copies). */
void StopCriObj(CriObj *obj) {
    CriSlotStop(obj->mSlot);
    obj->state = 0;
}

void CriObjClearDecodeDone(CriObj *obj) {
    if (obj->state != 3) {
        return;
    }
    CriSlotClearDone(obj->mSlot);
    obj->mNextWritePos = 0;
    obj->state = 0;
}
int CriObjGetDecodedBytes(CriObj *obj) {
    return obj->mDecodedBytes;
}
int CriObjGetDecodedSamples(CriObj *obj) {
    return obj->mDecodedSamples;
}
