#include "Video/MobiclipDecoder.hpp"
typedef struct {
    u8 pad[0x24];
    u32 o24, o28, o2c;
} FSFile;
extern "C" {
void MIi_CpuCopyFast(const void *src, void *dst, u32 n);
void FS_WaitFile(FSFile *);
int FS_SeekFile(FSFile *, u32, u32);
int FS_ReadFile(FSFile *, void *, u32);
int FS_ReadFileAsync(FSFile *, void *, u32);
void *OS_AllocFromHeap(int, int, u32);
void OS_FreeToHeap(int, int, void *);
struct F {
    u32 o0;
    u32 o4;
    u32 o8;
    FSFile *file;
    u8 flag;
};
int ReaderInit(F *f, FSFile *file) {
    f->file = file;
    f->o4 = file->o28 - file->o24;
    f->o8 = f->file->o2c - f->file->o24;
    f->flag = 0;
    return 1;
}
int ReaderSeek(F *f, u32 pos) {
    if (f->flag == 1) {
        FS_WaitFile(f->file);
        f->flag = 0;
    }
    if (FS_SeekFile(f->file, pos, 0) == 0) {
        return 0;
    }
    f->o8 = pos;
    return 1;
}
int ReaderRead(F *f, void *buf, u32 n) {
    if (f->flag == 1) {
        FS_WaitFile(f->file);
        FS_SeekFile(f->file, f->o8, 0);
        f->flag = 0;
    }
    if (FS_ReadFile(f->file, buf, n) == -1) {
        return 0;
    }
    f->o8 += n;
    return 1;
}
// Returns the offset of the wanted bytes inside buf (0 when the read does not start).
int ReaderStartAlignedRead(F *f, void *buf, u32 n) {
    u32 aligned = f->o8 & -0x200;
    u32 off = f->o8 - aligned;
    u32 len = n + off;
    if (len & 0x1ff) {
        len = (len & -0x200) + 0x200;
    }
    FS_SeekFile(f->file, aligned, 0);
    if (FS_ReadFileAsync(f->file, buf, len) == -1) {
        return 0;
    }
    f->o8 += n;
    f->flag = 1;
    return off;
}
void ReaderWait(F *f) {
    if (f->flag == 1) {
        FS_WaitFile(f->file);
    }
    f->flag = 0;
}
void ReaderClose(Src *s) {
    s->adv();
} // Reader's Close slot (PlayerRelease calls Close before deleting the reader)
void ReaderDtor() {}
// YUV-to-RGB555 conversion (hand-written assembly): args points at {Y, UV, dst, stride, width, height, table}.
// Y rows are 0x100 bytes apart; each U/V row (0x100 bytes, U in the first 0x80, V in the second) serves two Y
// rows, one U/V pair per 2x2 pixels. Output pixels are 16-bit with bit 15 set. The loops take 16 pixels and two
// rows per pass.
// Not compiled: saves ip with the callee-saved registers (`stmfd sp!, {r4-r11, ip, lr}`) and moves sp inside the body
// to keep values on the stack (`stmfd sp!, {r5-r10}`, `str r10, [sp, #-4]!`, `ldr r10, [sp], #4`,
// `add sp, sp, #0x18`). No compiled function in this build saves ip, pushes registers after its prologue or moves sp
// with a single `str`/`ldr`; with this unit's compiler a function needing r4-r11 and lr pushes {r3-r11, lr}. Its
// loops also end in `subs ...; bgt`, where `while ((n -= 16) > 0)` compiles to `sub; cmp rN, #0; bgt`.
// clang-format off
asm void ConvertPlanes(void *args) {
    // save the registers; unpack the argument block
    stmfd sp!, {r4, r5, r6, r7, r8, r9, r10, r11, ip, lr}
    ldr r8, [r0, #0xc]              // stride: bytes per output row
    ldr r9, [r0, #0x10]             // width in pixels
    ldr r10, [r0, #0x14]            // height in pixels
    ldr r3, [r0, #0x18]             // lookup table
    mov r4, #0x100
    rsb r5, r9, r4, lsl #0x1        // Y step to the next row pair: 0x200 - width
    sub r6, r4, r9, lsr #0x1        // U/V step to the next row: 0x100 - width / 2
    sub r7, r8, r9
    mov r7, r7, lsl #0x1            // output step over the second row: 2 * (stride - width)
    stmfd sp!, {r5, r6, r7, r8, r9, r10} // kept on the stack for the whole call
    ldr r1, [r0, #0x4]              // r1 = U/V
    ldr r2, [r0, #0x8]              // r2 = output, first row of the pair
    ldr r0, [r0, #0x0]              // r0 = Y
    add r3, r3, #0x100              // r3 = table + 0x100, indexed with signed offsets
    add lr, r2, r8                  // lr = output, second row of the pair
    // one pass per pair of rows
L0203b848:
    str r10, [sp, #-4]!             // save the rows left
    ldr r10, [sp, #0x14]            // r10 = pixels left in this row pair
L0203b850:
    // 16 pixels per pass, as eight 2x2 blocks. Each block shares one U and one V byte: three table bases
    // are formed from them, each indexed by a Y byte, and the three results are packed into one 16-bit
    // pixel. Two of the four pixels use Y - 4.
    ldrb r5, [r1], #0x80            // U
    ldrb r6, [r1], #-0x7f           // V, 0x80 bytes after U; r1 moves on to the next U
    ldrb r4, [r0], #0x1             // Y, first row, left pixel
    sub r5, r5, #0x80               // u = U - 0x80
    sub r6, r6, #0x80               // v = V - 0x80
    add r7, r3, r6                  // r7 = table + v
    sub r6, r5, r6
    add r6, r6, r3                  // r6 = table + u - v
    sub r5, r6, r5, lsl #0x1        // r5 = table - u - v
    ldrb r8, [r7, r4]               // each base indexed by Y
    ldrb r11, [r6, r4]
    ldrb ip, [r5, r4]
    ldrb r4, [r0], #0xff            // Y, first row, right pixel; r0 moves to the second row
    add r8, r11, r8, lsl #0x5       // r6 lookup in bits 0-4, r7 in bits 5-9
    add r8, r8, ip, lsl #0xa        // r5 in bits 10-14
    orr r8, r8, #0x8000             // and bit 15
    sub r4, r4, #0x4                // this pixel uses Y - 4
    ldrb r9, [r7, r4]
    ldrb r11, [r6, r4]
    ldrb ip, [r5, r4]
    ldrb r4, [r0], #0x1             // Y, second row, left pixel
    add r8, r8, r9, lsl #0x15       // same packing for the upper halfword
    add r8, r8, r11, lsl #0x10
    add r8, r8, ip, lsl #0x1a
    orr r8, r8, #0x80000000         // bit 31
    str r8, [r2], #0x4              // two pixels to the first row
    sub r4, r4, #0x4                // this pixel uses Y - 4 too
    ldrb r8, [r7, r4]
    ldrb r11, [r6, r4]
    ldrb ip, [r5, r4]
    ldrb r4, [r0], #-0xff           // Y, second row, right pixel; r0 back to the first row, next pair of columns
    add r8, r11, r8, lsl #0x5
    add r8, r8, ip, lsl #0xa
    orr r8, r8, #0x8000
    ldrb r9, [r7, r4]
    ldrb r11, [r6, r4]
    ldrb ip, [r5, r4]
    add r8, r8, r9, lsl #0x15
    add r8, r8, r11, lsl #0x10
    add r8, r8, ip, lsl #0x1a
    orr r8, r8, #0x80000000
    str r8, [lr], #0x4              // two pixels to the second row
    // block 2: the same, two columns on
    ldrb r5, [r1], #0x80
    ldrb r6, [r1], #-0x7f
    ldrb r4, [r0], #0x1
    sub r5, r5, #0x80
    sub r6, r6, #0x80
    add r7, r3, r6
    sub r6, r5, r6
    add r6, r6, r3
    sub r5, r6, r5, lsl #0x1
    ldrb r8, [r7, r4]
    ldrb r11, [r6, r4]
    ldrb ip, [r5, r4]
    ldrb r4, [r0], #0xff
    add r8, r11, r8, lsl #0x5
    add r8, r8, ip, lsl #0xa
    orr r8, r8, #0x8000
    sub r4, r4, #0x4
    ldrb r9, [r7, r4]
    ldrb r11, [r6, r4]
    ldrb ip, [r5, r4]
    ldrb r4, [r0], #0x1
    add r8, r8, r9, lsl #0x15
    add r8, r8, r11, lsl #0x10
    add r8, r8, ip, lsl #0x1a
    orr r8, r8, #0x80000000
    str r8, [r2], #0x4
    sub r4, r4, #0x4
    ldrb r8, [r7, r4]
    ldrb r11, [r6, r4]
    ldrb ip, [r5, r4]
    ldrb r4, [r0], #-0xff
    add r8, r11, r8, lsl #0x5
    add r8, r8, ip, lsl #0xa
    orr r8, r8, #0x8000
    ldrb r9, [r7, r4]
    ldrb r11, [r6, r4]
    ldrb ip, [r5, r4]
    add r8, r8, r9, lsl #0x15
    add r8, r8, r11, lsl #0x10
    add r8, r8, ip, lsl #0x1a
    orr r8, r8, #0x80000000
    str r8, [lr], #0x4
    // block 3: the same, two columns on
    ldrb r5, [r1], #0x80
    ldrb r6, [r1], #-0x7f
    ldrb r4, [r0], #0x1
    sub r5, r5, #0x80
    sub r6, r6, #0x80
    add r7, r3, r6
    sub r6, r5, r6
    add r6, r6, r3
    sub r5, r6, r5, lsl #0x1
    ldrb r8, [r7, r4]
    ldrb r11, [r6, r4]
    ldrb ip, [r5, r4]
    ldrb r4, [r0], #0xff
    add r8, r11, r8, lsl #0x5
    add r8, r8, ip, lsl #0xa
    orr r8, r8, #0x8000
    sub r4, r4, #0x4
    ldrb r9, [r7, r4]
    ldrb r11, [r6, r4]
    ldrb ip, [r5, r4]
    ldrb r4, [r0], #0x1
    add r8, r8, r9, lsl #0x15
    add r8, r8, r11, lsl #0x10
    add r8, r8, ip, lsl #0x1a
    orr r8, r8, #0x80000000
    str r8, [r2], #0x4
    sub r4, r4, #0x4
    ldrb r8, [r7, r4]
    ldrb r11, [r6, r4]
    ldrb ip, [r5, r4]
    ldrb r4, [r0], #-0xff
    add r8, r11, r8, lsl #0x5
    add r8, r8, ip, lsl #0xa
    orr r8, r8, #0x8000
    ldrb r9, [r7, r4]
    ldrb r11, [r6, r4]
    ldrb ip, [r5, r4]
    add r8, r8, r9, lsl #0x15
    add r8, r8, r11, lsl #0x10
    add r8, r8, ip, lsl #0x1a
    orr r8, r8, #0x80000000
    str r8, [lr], #0x4
    // block 4: the same, two columns on
    ldrb r5, [r1], #0x80
    ldrb r6, [r1], #-0x7f
    ldrb r4, [r0], #0x1
    sub r5, r5, #0x80
    sub r6, r6, #0x80
    add r7, r3, r6
    sub r6, r5, r6
    add r6, r6, r3
    sub r5, r6, r5, lsl #0x1
    ldrb r8, [r7, r4]
    ldrb r11, [r6, r4]
    ldrb ip, [r5, r4]
    ldrb r4, [r0], #0xff
    add r8, r11, r8, lsl #0x5
    add r8, r8, ip, lsl #0xa
    orr r8, r8, #0x8000
    sub r4, r4, #0x4
    ldrb r9, [r7, r4]
    ldrb r11, [r6, r4]
    ldrb ip, [r5, r4]
    ldrb r4, [r0], #0x1
    add r8, r8, r9, lsl #0x15
    add r8, r8, r11, lsl #0x10
    add r8, r8, ip, lsl #0x1a
    orr r8, r8, #0x80000000
    str r8, [r2], #0x4
    sub r4, r4, #0x4
    ldrb r8, [r7, r4]
    ldrb r11, [r6, r4]
    ldrb ip, [r5, r4]
    ldrb r4, [r0], #-0xff
    add r8, r11, r8, lsl #0x5
    add r8, r8, ip, lsl #0xa
    orr r8, r8, #0x8000
    ldrb r9, [r7, r4]
    ldrb r11, [r6, r4]
    ldrb ip, [r5, r4]
    add r8, r8, r9, lsl #0x15
    add r8, r8, r11, lsl #0x10
    add r8, r8, ip, lsl #0x1a
    orr r8, r8, #0x80000000
    str r8, [lr], #0x4
    // block 5: the same, two columns on
    ldrb r5, [r1], #0x80
    ldrb r6, [r1], #-0x7f
    ldrb r4, [r0], #0x1
    sub r5, r5, #0x80
    sub r6, r6, #0x80
    add r7, r3, r6
    sub r6, r5, r6
    add r6, r6, r3
    sub r5, r6, r5, lsl #0x1
    ldrb r8, [r7, r4]
    ldrb r11, [r6, r4]
    ldrb ip, [r5, r4]
    ldrb r4, [r0], #0xff
    add r8, r11, r8, lsl #0x5
    add r8, r8, ip, lsl #0xa
    orr r8, r8, #0x8000
    sub r4, r4, #0x4
    ldrb r9, [r7, r4]
    ldrb r11, [r6, r4]
    ldrb ip, [r5, r4]
    ldrb r4, [r0], #0x1
    add r8, r8, r9, lsl #0x15
    add r8, r8, r11, lsl #0x10
    add r8, r8, ip, lsl #0x1a
    orr r8, r8, #0x80000000
    str r8, [r2], #0x4
    sub r4, r4, #0x4
    ldrb r8, [r7, r4]
    ldrb r11, [r6, r4]
    ldrb ip, [r5, r4]
    ldrb r4, [r0], #-0xff
    add r8, r11, r8, lsl #0x5
    add r8, r8, ip, lsl #0xa
    orr r8, r8, #0x8000
    ldrb r9, [r7, r4]
    ldrb r11, [r6, r4]
    ldrb ip, [r5, r4]
    add r8, r8, r9, lsl #0x15
    add r8, r8, r11, lsl #0x10
    add r8, r8, ip, lsl #0x1a
    orr r8, r8, #0x80000000
    str r8, [lr], #0x4
    // block 6: the same, two columns on
    ldrb r5, [r1], #0x80
    ldrb r6, [r1], #-0x7f
    ldrb r4, [r0], #0x1
    sub r5, r5, #0x80
    sub r6, r6, #0x80
    add r7, r3, r6
    sub r6, r5, r6
    add r6, r6, r3
    sub r5, r6, r5, lsl #0x1
    ldrb r8, [r7, r4]
    ldrb r11, [r6, r4]
    ldrb ip, [r5, r4]
    ldrb r4, [r0], #0xff
    add r8, r11, r8, lsl #0x5
    add r8, r8, ip, lsl #0xa
    orr r8, r8, #0x8000
    sub r4, r4, #0x4
    ldrb r9, [r7, r4]
    ldrb r11, [r6, r4]
    ldrb ip, [r5, r4]
    ldrb r4, [r0], #0x1
    add r8, r8, r9, lsl #0x15
    add r8, r8, r11, lsl #0x10
    add r8, r8, ip, lsl #0x1a
    orr r8, r8, #0x80000000
    str r8, [r2], #0x4
    sub r4, r4, #0x4
    ldrb r8, [r7, r4]
    ldrb r11, [r6, r4]
    ldrb ip, [r5, r4]
    ldrb r4, [r0], #-0xff
    add r8, r11, r8, lsl #0x5
    add r8, r8, ip, lsl #0xa
    orr r8, r8, #0x8000
    ldrb r9, [r7, r4]
    ldrb r11, [r6, r4]
    ldrb ip, [r5, r4]
    add r8, r8, r9, lsl #0x15
    add r8, r8, r11, lsl #0x10
    add r8, r8, ip, lsl #0x1a
    orr r8, r8, #0x80000000
    str r8, [lr], #0x4
    // block 7: the same, two columns on
    ldrb r5, [r1], #0x80
    ldrb r6, [r1], #-0x7f
    ldrb r4, [r0], #0x1
    sub r5, r5, #0x80
    sub r6, r6, #0x80
    add r7, r3, r6
    sub r6, r5, r6
    add r6, r6, r3
    sub r5, r6, r5, lsl #0x1
    ldrb r8, [r7, r4]
    ldrb r11, [r6, r4]
    ldrb ip, [r5, r4]
    ldrb r4, [r0], #0xff
    add r8, r11, r8, lsl #0x5
    add r8, r8, ip, lsl #0xa
    orr r8, r8, #0x8000
    sub r4, r4, #0x4
    ldrb r9, [r7, r4]
    ldrb r11, [r6, r4]
    ldrb ip, [r5, r4]
    ldrb r4, [r0], #0x1
    add r8, r8, r9, lsl #0x15
    add r8, r8, r11, lsl #0x10
    add r8, r8, ip, lsl #0x1a
    orr r8, r8, #0x80000000
    str r8, [r2], #0x4
    sub r4, r4, #0x4
    ldrb r8, [r7, r4]
    ldrb r11, [r6, r4]
    ldrb ip, [r5, r4]
    ldrb r4, [r0], #-0xff
    add r8, r11, r8, lsl #0x5
    add r8, r8, ip, lsl #0xa
    orr r8, r8, #0x8000
    ldrb r9, [r7, r4]
    ldrb r11, [r6, r4]
    ldrb ip, [r5, r4]
    add r8, r8, r9, lsl #0x15
    add r8, r8, r11, lsl #0x10
    add r8, r8, ip, lsl #0x1a
    orr r8, r8, #0x80000000
    str r8, [lr], #0x4
    // block 8: the same, two columns on
    ldrb r5, [r1], #0x80
    ldrb r6, [r1], #-0x7f
    ldrb r4, [r0], #0x1
    sub r5, r5, #0x80
    sub r6, r6, #0x80
    add r7, r3, r6
    sub r6, r5, r6
    add r6, r6, r3
    sub r5, r6, r5, lsl #0x1
    ldrb r8, [r7, r4]
    ldrb r11, [r6, r4]
    ldrb ip, [r5, r4]
    ldrb r4, [r0], #0xff
    add r8, r11, r8, lsl #0x5
    add r8, r8, ip, lsl #0xa
    orr r8, r8, #0x8000
    sub r4, r4, #0x4
    ldrb r9, [r7, r4]
    ldrb r11, [r6, r4]
    ldrb ip, [r5, r4]
    ldrb r4, [r0], #0x1
    add r8, r8, r9, lsl #0x15
    add r8, r8, r11, lsl #0x10
    add r8, r8, ip, lsl #0x1a
    orr r8, r8, #0x80000000
    str r8, [r2], #0x4
    sub r4, r4, #0x4
    ldrb r8, [r7, r4]
    ldrb r11, [r6, r4]
    ldrb ip, [r5, r4]
    ldrb r4, [r0], #-0xff
    add r8, r11, r8, lsl #0x5
    add r8, r8, ip, lsl #0xa
    orr r8, r8, #0x8000
    ldrb r9, [r7, r4]
    ldrb r11, [r6, r4]
    ldrb ip, [r5, r4]
    add r8, r8, r9, lsl #0x15
    add r8, r8, r11, lsl #0x10
    add r8, r8, ip, lsl #0x1a
    orr r8, r8, #0x80000000
    str r8, [lr], #0x4
    subs r10, r10, #0x10            // 16 pixels done
    bgt L0203b850
    ldr r10, [sp], #4               // rows left
    // next row pair: advance Y, U/V and both output rows by the saved steps
    ldr r5, [sp, #0x0]
    ldr r6, [sp, #0x4]
    ldr r7, [sp, #0x8]
    add r0, r0, r5
    add r1, r1, r6
    add r2, r2, r7
    add lr, lr, r7
    subs r10, r10, #0x2             // two rows done
    bgt L0203b848
    add sp, sp, #0x18               // drop the six saved values
    ldmfd sp!, {r4, r5, r6, r7, r8, r9, r10, r11, ip, pc}
}
// clang-format on

struct G {
    u32 a, b, c, s0c;
    u8 *p10;
    u32 s14;
    u8 *p18;
    u32 pad;
    u32 d;
};
G data_02215860;
u32 GetDecodeFuncSize() {
    return 0x659c;
}
u32 func_0203bdd4() {
    return 0x2580;
}
void SetDecodeFuncBuffer(u8 *p, u32 n) {
    data_02215860.p18 = p;
    data_02215860.s14 = n & ~3;
    data_02215860.c = 0;
}
void func_0203bdfc(u8 *p, u32 n) {
    data_02215860.p10 = p;
    data_02215860.s0c = n & ~3;
    data_02215860.b = 0;
    data_02215860.a = 0;
    data_02215860.d = 0;
}
#define ALLOC(name, field, size, src)                                                                                  \
    void *name() {                                                                                                     \
        if (data_02215860.field == 0) {                                                                                \
            if (data_02215860.s0c >= size) {                                                                           \
                data_02215860.field = (u32) data_02215860.p10;                                                         \
                MIi_CpuCopyFast((void *) src, data_02215860.p10, size);                                                \
                data_02215860.p10 += size;                                                                             \
                data_02215860.s0c -= size;                                                                             \
            } else {                                                                                                   \
                return (void *) src;                                                                                   \
            }                                                                                                          \
        }                                                                                                              \
        return (void *) data_02215860.field;                                                                           \
    }
extern u8 data_02096a90[];
void *GetDecodeFunc() {
    if (data_02215860.c == 0) {
        if (data_02215860.s14 >= 0x659c) {
            data_02215860.c = (u32) data_02215860.p18;
            MIi_CpuCopyFast(data_02096a90, data_02215860.p18, 0x659c);
            data_02215860.p18 += 0x659c;
            data_02215860.s14 -= 0x659c;
        } else {
            return data_02096a90;
        }
    }
    return (void *) data_02215860.c;
}
extern const u8 data_0209d578[0x180] = {
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    1,    2,    3,    4,    5,    6,    7,    8,    9,    0xa,  0xb,
    0xc,  0xd,  0xe,  0xf,  0x10, 0x11, 0x12, 0x13, 0x14, 0x15, 0x16, 0x17, 0x18, 0x19, 0x1a, 0x1b, 0x1c, 0x1d, 0x1e,
    0x1f, 0x20, 0x21, 0x22, 0x23, 0x24, 0x25, 0x26, 0x27, 0x28, 0x29, 0x2a, 0x2b, 0x2c, 0x2d, 0x2e, 0x2f, 0x30, 0x31,
    0x32, 0x33, 0x34, 0x35, 0x36, 0x37, 0x38, 0x39, 0x3a, 0x3b, 0x3c, 0x3d, 0x3e, 0x3f, 0x40, 0x41, 0x42, 0x43, 0x44,
    0x45, 0x46, 0x47, 0x48, 0x49, 0x4a, 0x4b, 0x4c, 0x4d, 0x4e, 0x4f, 0x50, 0x51, 0x52, 0x53, 0x54, 0x55, 0x56, 0x57,
    0x58, 0x59, 0x5a, 0x5b, 0x5c, 0x5d, 0x5e, 0x5f, 0x60, 0x61, 0x62, 0x63, 0x64, 0x65, 0x66, 0x67, 0x68, 0x69, 0x6a,
    0x6b, 0x6c, 0x6d, 0x6e, 0x6f, 0x70, 0x71, 0x72, 0x73, 0x74, 0x75, 0x76, 0x77, 0x78, 0x79, 0x7a, 0x7b, 0x7c, 0x7d,
    0x7e, 0x7f, 0x80, 0x81, 0x82, 0x83, 0x84, 0x85, 0x86, 0x87, 0x88, 0x89, 0x8a, 0x8b, 0x8c, 0x8d, 0x8e, 0x8f, 0x90,
    0x91, 0x92, 0x93, 0x94, 0x95, 0x96, 0x97, 0x98, 0x99, 0x9a, 0x9b, 0x9c, 0x9d, 0x9e, 0x9f, 0xa0, 0xa1, 0xa2, 0xa3,
    0xa4, 0xa5, 0xa6, 0xa7, 0xa8, 0xa9, 0xaa, 0xab, 0xac, 0xad, 0xae, 0xaf, 0xb0, 0xb1, 0xb2, 0xb3, 0xb4, 0xb5, 0xb6,
    0xb7, 0xb8, 0xb9, 0xba, 0xbb, 0xbc, 0xbd, 0xbe, 0xbf, 0xc0, 0xc1, 0xc2, 0xc3, 0xc4, 0xc5, 0xc6, 0xc7, 0xc8, 0xc9,
    0xca, 0xcb, 0xcc, 0xcd, 0xce, 0xcf, 0xd0, 0xd1, 0xd2, 0xd3, 0xd4, 0xd5, 0xd6, 0xd7, 0xd8, 0xd9, 0xda, 0xdb, 0xdc,
    0xdd, 0xde, 0xdf, 0xe0, 0xe1, 0xe2, 0xe3, 0xe4, 0xe5, 0xe6, 0xe7, 0xe8, 0xe9, 0xea, 0xeb, 0xec, 0xed, 0xee, 0xef,
    0xf0, 0xf1, 0xf2, 0xf3, 0xf4, 0xf5, 0xf6, 0xf7, 0xf8, 0xf9, 0xfa, 0xfb, 0xfc, 0xfd, 0xfe, 0xff, 0xff, 0xff, 0xff,
    0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
    0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
    0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
    0xff, 0xff, 0xff, 0xff,
};
extern const u8 gMobiclipConvertTable[0x300] = {
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    1,    1,
    1,    1,    1,    1,    1,    1,    2,    2,    2,    2,    2,    2,    2,    2,    3,    3,    3,    3,    3,
    3,    3,    3,    4,    4,    4,    4,    4,    4,    4,    4,    5,    5,    5,    5,    5,    5,    5,    5,
    6,    6,    6,    6,    6,    6,    6,    6,    7,    7,    7,    7,    7,    7,    7,    7,    8,    8,    8,
    8,    8,    8,    8,    8,    9,    9,    9,    9,    9,    9,    9,    9,    0xa,  0xa,  0xa,  0xa,  0xa,  0xa,
    0xa,  0xa,  0xb,  0xb,  0xb,  0xb,  0xb,  0xb,  0xb,  0xb,  0xc,  0xc,  0xc,  0xc,  0xc,  0xc,  0xc,  0xc,  0xd,
    0xd,  0xd,  0xd,  0xd,  0xd,  0xd,  0xd,  0xe,  0xe,  0xe,  0xe,  0xe,  0xe,  0xe,  0xe,  0xf,  0xf,  0xf,  0xf,
    0xf,  0xf,  0xf,  0xf,  0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x11, 0x11, 0x11, 0x11, 0x11, 0x11, 0x11,
    0x11, 0x12, 0x12, 0x12, 0x12, 0x12, 0x12, 0x12, 0x12, 0x13, 0x13, 0x13, 0x13, 0x13, 0x13, 0x13, 0x13, 0x14, 0x14,
    0x14, 0x14, 0x14, 0x14, 0x14, 0x14, 0x15, 0x15, 0x15, 0x15, 0x15, 0x15, 0x15, 0x15, 0x16, 0x16, 0x16, 0x16, 0x16,
    0x16, 0x16, 0x16, 0x17, 0x17, 0x17, 0x17, 0x17, 0x17, 0x17, 0x17, 0x18, 0x18, 0x18, 0x18, 0x18, 0x18, 0x18, 0x18,
    0x19, 0x19, 0x19, 0x19, 0x19, 0x19, 0x19, 0x19, 0x1a, 0x1a, 0x1a, 0x1a, 0x1a, 0x1a, 0x1a, 0x1a, 0x1b, 0x1b, 0x1b,
    0x1b, 0x1b, 0x1b, 0x1b, 0x1b, 0x1c, 0x1c, 0x1c, 0x1c, 0x1c, 0x1c, 0x1c, 0x1c, 0x1d, 0x1d, 0x1d, 0x1d, 0x1d, 0x1d,
    0x1d, 0x1d, 0x1e, 0x1e, 0x1e, 0x1e, 0x1e, 0x1e, 0x1e, 0x1e, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f,
    0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f,
    0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f,
    0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f,
    0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f,
    0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f,
    0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f,
    0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f,
    0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f,
    0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f,
    0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f,
    0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f,
    0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f,
    0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f,
    0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f,
};
ALLOC(func_0203bea0, b, 0x2100, &data_02094990)
ALLOC(GetConvertTable, a, 0x300, gMobiclipConvertTable)
ALLOC(func_0203bf80, d, 0x180, data_0209d578)
void MobiclipSetAdpcmState(u32 *s, u8 *p) {
    s[1] = p[0];
    s[0] = *(s16 *) (p + 2);
}
struct AdSt {
    int pred;
    int idx;
};
extern const s8 gMobiclipAdpcmIndexAdjust[];
extern const s16 gMobiclipAdpcmDiffScale[89] = {
    7,    8,     9,     10,    11,    12,    13,    14,    16,    17,    19,    21,    23,    25,    28,
    31,   34,    37,    41,    45,    50,    55,    60,    66,    73,    80,    88,    97,    107,   118,
    130,  143,   157,   173,   190,   209,   230,   253,   279,   307,   337,   371,   408,   449,   494,
    544,  598,   658,   724,   796,   876,   963,   1060,  1166,  1282,  1411,  1552,  1707,  1878,  2066,
    2272, 2499,  2749,  3024,  3327,  3660,  4026,  4428,  4871,  5358,  5894,  6484,  7132,  7845,  8630,
    9493, 10442, 11487, 12635, 13899, 15289, 16818, 18500, 20350, 22385, 24623, 27086, 29794, 32767,
};
#define NIB(n)                                                                                                         \
    {                                                                                                                  \
        s16 step = gMobiclipAdpcmDiffScale[st->idx];                                                                   \
        st->idx += gMobiclipAdpcmIndexAdjust[(n) & 7];                                                                 \
        if (st->idx < 0)                                                                                               \
            st->idx = 0;                                                                                               \
        if (st->idx > 0x58)                                                                                            \
            st->idx = 0x58;                                                                                            \
        int diff = step >> 3;                                                                                          \
        if ((n) & 4)                                                                                                   \
            diff += step;                                                                                              \
        if ((n) & 2)                                                                                                   \
            diff += step >> 1;                                                                                         \
        if ((n) & 1)                                                                                                   \
            diff += step >> 2;                                                                                         \
        if ((n) & 8)                                                                                                   \
            st->pred -= diff;                                                                                          \
        else                                                                                                           \
            st->pred += diff;                                                                                          \
        if (st->pred < -0x8000)                                                                                        \
            st->pred = -0x8000;                                                                                        \
        if (st->pred > 0x7fff)                                                                                         \
            st->pred = 0x7fff;                                                                                         \
    }
void MobiclipDecodeAdpcm(AdSt *st, u8 *in, int n, u32 *out) {
    for (int i = 0; i < n; i++) {
        int b = in[i];
        NIB(b)
        int s1 = st->pred;
        b >>= 4;
        NIB(b)
        *out++ = (u16) s1 | (st->pred << 16);
    }
}

void *MobiclipAlloc(u32 n) {
    return OS_AllocFromHeap(0, -1, n);
}
void MobiclipFree(void *q) {
    OS_FreeToHeap(0, -1, q);
}
}

const s8 gMobiclipAdpcmIndexAdjust[16] = {-1, -1, -1, -1, 2, 4, 6, 8, -1, -1, -1, -1, 2, 4, 6, 8};
