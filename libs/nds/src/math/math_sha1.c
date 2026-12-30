#include <nitro/private/fs_dev.h>
#include <nitro/math.h>

typedef struct {
    u32 h[5];       // 0x00
    u32 len_lo;     // 0x14
    u32 len_hi;     // 0x18
    u32 fill;       // 0x1c
    u8 buf[0x40];   // 0x20
    u32 pad[2];
} SHA1Ctx;

typedef struct {
    int digest_len;
    int block_len;
    void *ctx;
    void *dig;
    void (*init)(void *);
    void (*update)(void *, const void *, u32);
    void (*final)(void *, void *);
} HashDesc;


void MIi_CpuClear32(u32 d, void *p, u32 n);
#define MI_CpuClear32(p, n) MIi_CpuClear32(0, p, n)
extern void DGTi_hash2_arm4_small(SHA1Ctx *, const void *, u32);
extern u32 strlen(const char *s);
extern int memcmp(const void *a, const void *b, u32 size);
void MATH_Hmac(u8 *out, const u8 *data, u32 len, const u8 *key, int keylen, HashDesc *hashDesc);

typedef struct {
    char *digest[4];
    char *message[4];
    int repeat[4];
} SHA1Tests;
extern SHA1Tests gSha1TestVectors;
extern char gHash2TestDigestA[], gHash2TestDigestDigits[], gHash2TestDigestAbc[], gHash2TestDigestAlphabet[];

char gHash2TestDigestAlphabet[] = "\x84\x98\x3e\x44\x1c\x3b\xd2\x6e\xba\xae\x4a\xa1\xf9\x51\x29\xe5\xe5\x46\x70\xf1";
char gHash2TestDigestDigits[] = "\xde\xa3\x56\xa2\xcd\xdd\x90\xc7\xa7\xec\xed\xc5\xeb\xb5\x63\x93\x4f\x46\x04\x52";
char gHash2TestDigestA[] = "\x34\xaa\x97\x3c\xd4\xc4\xda\xa4\xf6\x1e\xeb\x2b\xdb\xad\x27\x31\x65\x34\x01\x6f";
char gHash2TestDigestAbc[] = "\xa9\x99\x3e\x36\x47\x06\x81\x6a\xba\x3e\x25\x71\x78\x50\xc2\x6c\x9c\xd0\xd8\x9d";
void (*gHash2TestTable)(SHA1Ctx *, const void *, u32) = DGTi_hash2_arm4_small; // block transform

void DGT_Hash2Reset(SHA1Ctx *context) {
    context->h[0] = 0x67452301;
    context->h[1] = 0xefcdab89;
    context->h[2] = 0x98badcfe;
    context->h[3] = 0x10325476;
    context->h[4] = 0xc3d2e1f0;
    context->len_lo = 0;
    context->len_hi = 0;
    context->fill = 0;
}

void DGT_Hash2SetSource(SHA1Ctx *context, const u8 *data, u32 len) {
    u8 *buf = context->buf;
    u32 n, sum;
    if (len == 0) {
        return;
    }
    sum = context->len_lo + (len << 3);
    if (sum < context->len_lo) {
        context->len_hi++;
    }
    context->len_hi += len >> 29;
    context->len_lo = sum;
    if (context->fill != 0) {
        if (context->fill + len >= 0x40) {
            n = 0x40 - context->fill;
            MI_CpuCopy8(data, buf + context->fill, n);
            len -= n;
            data += n;
            gHash2TestTable(context, buf, 0x40);
            context->fill = 0;
        } else {
            MI_CpuCopy8(data, buf + context->fill, len);
            context->fill += len;
            return;
        }
    }
    if (len >= 0x40) {
        int m = len & ~0x3f;
        len -= m;
        if (((u32) data & 3) == 0) {
            gHash2TestTable(context, data, m);
            data += m;
        } else {
            do {
                MI_CpuCopy8(data, buf, 0x40);
                data += 0x40;
                gHash2TestTable(context, buf, 0x40);
                m -= 0x40;
            } while (m > 0);
        }
    }
    context->fill = len;
    if (len == 0) {
        return;
    }
    MI_CpuCopy8(data, buf, len);
}

void DGT_Hash2GetDigest(SHA1Ctx *context, u8 *out) {
    u32 *w = (u32 *) context->buf;
    int i;
    int fill = context->fill;
    u8 *b;
    i = fill >> 2;
    if ((fill & 3) == 0) {
        w[i] = 0;
    }
    b = context->buf;
    b[fill] = 0x80;
    fill++;
    while ((fill & 3) != 0) {
        b[fill] = 0;
        fill++;
    }
    i++;
    if ((int) context->fill >= 0x38) {
        for (; i < 16; i++) {
            w[i] = 0;
        }
        gHash2TestTable(context, w, 0x40);
        i = 0;
    }
    for (; i < 14; i++) {
        w[i] = 0;
    }
    {
        u32 lo = context->len_lo;
        b[0x3f] = lo;
        b[0x3e] = lo >> 8;
        b[0x3d] = lo >> 16;
        b[0x3c] = lo >> 24;
    }
    {
        u32 hi = context->len_hi;
        b[0x3b] = hi;
        b[0x3a] = hi >> 8;
        b[0x39] = hi >> 16;
        b[0x38] = hi >> 24;
    }
    gHash2TestTable(context, w, 0x40);
    {
        u32 v = context->h[0];
        out[0] = v >> 24;
        out[1] = v >> 16;
        out[2] = v >> 8;
        out[3] = v;
    }
    {
        u32 v = context->h[1];
        out[4] = v >> 24;
        out[5] = v >> 16;
        out[6] = v >> 8;
        out[7] = v;
    }
    {
        u32 v = context->h[2];
        out[8] = v >> 24;
        out[9] = v >> 16;
        out[10] = v >> 8;
        out[11] = v;
    }
    {
        u32 v = context->h[3];
        out[12] = v >> 24;
        out[13] = v >> 16;
        out[14] = v >> 8;
        out[15] = v;
    }
    {
        u32 v = context->h[4];
        out[16] = v >> 24;
        out[17] = v >> 16;
        out[18] = v >> 8;
        out[19] = v;
    }
    context->fill = 0;
    MI_CpuClear32(&context, 4);
}

void DGT_Hash2CalcHmac(u8 *out, const void *data, u32 len, const void *key, u32 keylen) {
    SHA1Ctx ctx;
    u8 dig[20];
    HashDesc d = {20, 64, NULL, NULL, NULL, NULL, NULL};
    d.ctx = &ctx;
    d.dig = dig;
    d.init = (void (*)(void *)) DGT_Hash2Reset;
    d.update = (void (*)(void *, const void *, u32)) DGT_Hash2SetSource;
    d.final = (void (*)(void *, void *)) DGT_Hash2GetDigest;
    MATH_Hmac(out, data, len, key, keylen, &d);
}

// Self-test values: expected digests, messages, and how often each message is hashed.
SHA1Tests gSha1TestVectors = {
    {
        gHash2TestDigestAbc,
        gHash2TestDigestAlphabet,
        gHash2TestDigestA,
        gHash2TestDigestDigits,
    },
    {
        "abc",
        "abcdbcdecdefdefgefghfghighijhijkijkljklmklmnlmnomnopnopq",
        "a",
        "0123456701234567012345670123456701234567012345670123456701234567",
    },
    {1, 1, 1000000, 10},
};

void MATH_Hmac(u8 *out, const u8 *data, u32 len, const u8 *key, int keylen, HashDesc *hashDesc) {
    u8 kh[0x40];
    u8 ipad[0x40];
    u8 opad[0x40];
    int i;
    if (out == NULL || data == NULL || len == 0 || key == NULL || keylen == 0 || hashDesc == NULL) {
        return;
    }
    if (keylen > hashDesc->block_len) {
        hashDesc->init(hashDesc->ctx);
        hashDesc->update(hashDesc->ctx, key, keylen);
        hashDesc->final(hashDesc->ctx, kh);
        keylen = hashDesc->digest_len;
        key = kh;
    }
    for (i = 0; i < keylen; i++) {
        ipad[i] = key[i] ^ 0x36;
    }
    for (; i < hashDesc->block_len; i++) {
        ipad[i] = 0x36;
    }
    hashDesc->init(hashDesc->ctx);
    hashDesc->update(hashDesc->ctx, ipad, hashDesc->block_len);
    hashDesc->update(hashDesc->ctx, data, len);
    hashDesc->final(hashDesc->ctx, hashDesc->dig);
    for (i = 0; i < keylen; i++) {
        opad[i] = key[i] ^ 0x5c;
    }
    for (; i < hashDesc->block_len; i++) {
        opad[i] = 0x5c;
    }
    hashDesc->init(hashDesc->ctx);
    hashDesc->update(hashDesc->ctx, opad, hashDesc->block_len);
    hashDesc->update(hashDesc->ctx, hashDesc->dig, hashDesc->digest_len);
    hashDesc->final(hashDesc->ctx, out);
}

// The block transform below (with its five-word constant block) is hand-written assembly.
// Constant block (20 bytes): a byte mask 0x00ff00ff, then four round constants
// 0x5a827999, 0x6ed9eba1, 0x8f1bbcdc, 0xca62c1d6. Not a function.
// Not compiled as C data here: a table placed in .text through a section pragma is emitted ahead of every function of
// the file (its section comes first in the object), so it would land at the start of this unit, ahead of
// DGT_Hash2Reset, not directly in front of DGTi_hash2_arm4_small.
// clang-format off
asm void Sha1Constants(void) {
    dcd 0x00ff00ff
    dcd 0x5a827999
    dcd 0x6ed9eba1
    dcd 0x8f1bbcdc
    dcd 0xca62c1d6
}
// clang-format on

// Hashes whole 64-byte blocks. r0 -> five-word running state, r1 -> input bytes, r2 = byte count
// (one block is always processed; further blocks follow while the count, less 64 per block,
// stays positive). Per block: the first 16 words are loaded big-endian (byte-swapped through the
// 0x00ff00ff mask) into a 16-word circular schedule on the stack, every word stored twice, 0x40
// bytes apart, so a 16-word window can be read without wrapping; the later words are the xor of
// the words 16, 14, 8 and 3 positions back, rotated left by 1. Four stages of 20 steps follow,
// each with its own boolean function (select, parity, majority, parity) and constant; a step adds
// the first word rotated left by 5, the fifth word, the constant, the schedule word and the
// function of words two to four, and the second word rotated right by 2 moves into the third
// position. The block result is added back into the state at r0.
// Written in assembly: reads its mask and stage constants from the block in front of it (Sha1Constants) relative to pc,
// and saves ip; C can express neither.
// clang-format off
asm void DGTi_hash2_arm4_small(SHA1Ctx *state, const void *data, u32 len) {
    stmfd sp!, {r4, r5, r6, r7, r8, r9, r10, r11, ip, lr}
    ldmia r0, {r3, r9, r10, r11, ip}    // load the five state words
    sub sp, sp, #0x84
    str r2, [sp, #0x80]                 // remaining length
L_block:
    ldr r8, [pc, #-40]                  // stage constant 1
    ldr r7, [pc, #-48]                  // byte-lane mask
    mov r6, sp
    mov r5, #0
L_load:                                 // stage 1, steps 0-15: words come from the input
    ldr r4, [r1], #4
    add r2, r8, ip
    add r2, r2, r3, ror #0x1b
    and lr, r4, r7
    and r4, r7, r4, ror #0x18
    orr r4, r4, lr, ror #8              // byte-reversed word
    str r4, [r6, #0x40]
    str r4, [r6], #4
    add r2, r2, r4
    eor r4, r10, r11
    and r4, r4, r9
    eor r4, r4, r11                     // select function
    add r2, r2, r4
    mov r9, r9, ror #2
    mov ip, r11
    mov r11, r10
    mov r10, r9
    mov r9, r3
    mov r3, r2
    add r5, r5, #4
    cmp r5, #0x40
    blt L_load
    mov r7, #0
    mov r6, sp
L_sel:                                  // stage 1, steps 16-19: expanded words, select function
    ldr r2, [r6, #0]
    ldr r5, [r6, #8]
    ldr r4, [r6, #0x20]
    ldr lr, [r6, #0x34]
    eor r2, r2, r5
    eor r4, r4, lr
    eor r2, r2, r4
    mov r2, r2, ror #0x1f
    str r2, [r6, #0x40]
    str r2, [r6], #4
    add r2, r2, ip
    add r2, r2, r8
    add r2, r2, r3, ror #0x1b
    eor r4, r10, r11
    and r4, r4, r9
    eor r4, r4, r11
    add r2, r2, r4
    mov r9, r9, ror #2
    mov ip, r11
    mov r11, r10
    mov r10, r9
    mov r9, r3
    mov r3, r2
    add r7, r7, #4
    cmp r7, #0x10
    blt L_sel
    ldr r8, [pc, #-252]                 // stage constant 2
    mov r7, #0
L_par1:                                 // stage 2: parity function, 20 steps
    ldr r2, [r6, #0]
    ldr r4, [r6, #8]
    ldr lr, [r6, #0x20]
    ldr r5, [r6, #0x34]
    eor r2, r2, r4
    eor lr, lr, r5
    eor r2, r2, lr
    mov r2, r2, ror #0x1f
    str r2, [r6, #0x40]
    str r2, [r6], #4
    add r2, r2, ip
    add r2, r2, r8
    add r2, r2, r3, ror #0x1b
    eor lr, r9, r10
    eor lr, lr, r11
    add r2, r2, lr
    mov r9, r9, ror #2
    mov ip, r11
    mov r11, r10
    mov r10, r9
    mov r9, r3
    mov r3, r2
    add r7, r7, #1
    cmp r7, #0xc
    moveq r6, sp                        // wrap the schedule window
    cmp r7, #0x14
    blt L_par1
    ldr r8, [pc, #-364]                 // stage constant 3
    mov r7, #0
L_maj:                                  // stage 3: majority function, 20 steps
    ldr r2, [r6, #0]
    ldr lr, [r6, #8]
    ldr r5, [r6, #0x20]
    ldr r4, [r6, #0x34]
    eor r2, r2, lr
    eor r5, r5, r4
    eor r2, r2, r5
    mov r2, r2, ror #0x1f
    str r2, [r6, #0x40]
    str r2, [r6], #4
    add r2, r2, ip
    add r2, r2, r8
    add r2, r2, r3, ror #0x1b
    orr r5, r9, r10
    and r5, r5, r11
    and r4, r9, r10
    orr r5, r5, r4
    add r2, r2, r5
    mov r9, r9, ror #2
    mov ip, r11
    mov r11, r10
    mov r10, r9
    mov r9, r3
    mov r3, r2
    add r7, r7, #1
    cmp r7, #8
    moveq r6, sp
    cmp r7, #0x14
    blt L_maj
    ldr r8, [pc, #-484]                 // stage constant 4
    mov r7, #0
L_par2:                                 // stage 4: parity function, 20 steps
    ldr r2, [r6, #0]
    ldr r5, [r6, #8]
    ldr r4, [r6, #0x20]
    ldr lr, [r6, #0x34]
    eor r2, r2, r5
    eor r4, r4, lr
    eor r2, r2, r4
    mov r2, r2, ror #0x1f
    str r2, [r6, #0x40]
    str r2, [r6], #4
    add r2, r2, ip
    add r2, r2, r8
    add r2, r2, r3, ror #0x1b
    eor r4, r9, r10
    eor r4, r4, r11
    add r2, r2, r4
    mov r9, r9, ror #2
    mov ip, r11
    mov r11, r10
    mov r10, r9
    mov r9, r3
    mov r3, r2
    add r7, r7, #1
    cmp r7, #4
    moveq r6, sp
    cmp r7, #0x14
    blt L_par2
    ldmia r0, {r2, r4, r6, r7, lr}      // add the block result into the state
    add r3, r3, r2
    add r9, r9, r4
    add r10, r10, r6
    add r11, r11, r7
    add ip, ip, lr
    stmia r0, {r3, r9, r10, r11, ip}
    ldr lr, [sp, #0x80]
    subs lr, lr, #0x40                  // next block while data remains
    str lr, [sp, #0x80]
    bgt L_block
    add sp, sp, #0x84
    ldmfd sp!, {r4, r5, r6, r7, r8, r9, r10, r11, ip, pc}
}
// clang-format on

// Hashes the self-test messages and counts the wrong digests. Nothing calls it, so the linker leaves it out; the
// values stay because they share a section with gHash2TestTable.
int TestSHA1(void) {
    SHA1Ctx c;
    u8 digest[20];
    int i, j;
    int failures = 0;
    for (i = 0; i < 4; i++) {
        DGT_Hash2Reset(&c);
        for (j = 0; j < gSha1TestVectors.repeat[i]; j++) {
            DGT_Hash2SetSource(&c, (const u8 *) gSha1TestVectors.message[i], strlen(gSha1TestVectors.message[i]));
        }
        DGT_Hash2GetDigest(&c, digest);
        if (memcmp(digest, gSha1TestVectors.digest[i], sizeof(digest)) != 0) {
            failures++;
        }
    }
    return failures;
}
