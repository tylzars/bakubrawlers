#include <nitro/internal.h>

typedef struct HmacHashFuncs {
    /* 00 */ s32 mDigestLength;
    /* 04 */ s32 mBlockLength;
    /* 08 */ void *mContext;
    /* 0c */ void *mDigestBuffer;
    /* 10 */ void (*mReset)(void *context);
    /* 14 */ void (*mSetSource)(void *context, const void *input, s32 length);
    /* 18 */ void (*mGetDigest)(void *context, void *digest);
} HmacHashFuncs;

// sizes of the hashes an HMAC can run over; the caller fills in the rest
extern const HmacHashFuncs gHmacHashFuncsTemplates[2] = {{0x14, 0x40}, {0x14, 0x40}};
