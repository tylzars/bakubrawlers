// Double-precision divide. Registers as in rt_soft_float_a.s.

    .text
    .arm

// func_0201fd60: reverse-operand entry for _ddiv: swaps the two double operands (r1:r0 with
// r3:r2) with three exclusive-ors per word and falls through into _ddiv, which follows
// directly. Nothing in the program calls it, so the link keeps it with a force_active entry.
// Not compiled: has no return. After swapping the operands it runs on into _ddiv, which is placed directly after it.
// A compiled function always ends in a return or a branch: `return _ddiv(b, a);` moves the operands through spare
// registers and calls _ddiv.
    .global func_0201fd60
    .type func_0201fd60, @function
func_0201fd60:
    eor r1, r1, r3
    eor r3, r1, r3
    eor r1, r1, r3
    eor r0, r0, r2
    eor r2, r0, r2
    eor r0, r0, r2
    .size func_0201fd60, . - func_0201fd60

// _ddiv: double-precision divide, a / b (a in r1:r0, b in r3:r2), round to nearest even.
// Sign is a^b (computed in r4, then carried in bit 0 of ip). Exponent fields are extracted with
// the mask 0xffe (a literal-pool constant), so each exponent is held doubled in the working
// registers; mantissas get the implicit bit. The quotient is built from a reciprocal of b: an
// 8-bit table estimate (256-byte table in the middle of the code, read pc-relative) is refined
// with several multiplies, producing a quotient estimate in r4:r5 plus a guard word in lr. If
// the guard word's top bit is set the result is rounded up directly; otherwise the low bits of
// b*(2q+1) are compared with a to decide the round bit. Overflow gives a signed infinity;
// underflow builds a denormal, corrected and rounded (nearest, ties to even) with exact
// remainder checks, or a signed zero.
// Special cases: a signaling NaN in a is returned quieted; otherwise a quiet NaN in b is
// returned, else a quiet NaN in a. The other NaN cases (signaling NaN in b, 0/0, inf/inf) or
// 0x7ff80000 into the working high word with r0 unchanged, which for 0/0 and inf/inf gives
// 0x7ff80000_00000000 with a's sign. x/0 and inf/finite give a signed infinity; 0/finite and
// finite/inf give signed zero; denormal operands are normalised with clz first.
// Not compiled: keeps its 256-byte reciprocal table inside its own code and addresses it with `sub r4, pc, #0x24` (pc
// read as data), and normalises denormal operands with `clz`, which this compiler never emits: it has no clz
// intrinsic, and `__builtin_clz` and `__clz` compile as calls to an external function. func_0201fd60 runs into its
// first instruction.
    .global _ddiv
    .type _ddiv, @function
_ddiv:
    stmdb sp!, {r4, r5, r6, lr}
    ldr lr, _ddiv_pool_0
    eor r4, r1, r3
    ands ip, lr, r1, lsr #0x13
    cmpne ip, lr
    beq .L_02020124
    bic r1, r1, lr, lsl #0x14
    orr r1, r1, #0x100000
    add ip, ip, r4, lsr #0x1f
    // a is normalised; now unpack b
.L_0201fd9c:
    ands r4, lr, r3, lsr #0x13
    cmpne r4, lr
    beq .L_020201bc
    bic r3, r3, lr, lsl #0x14
    orr r3, r3, #0x100000
    // both normalised: ip = exponent difference, a/b mantissas in r1:r0 / r3:r2
.L_0201fdb0:
    sub ip, ip, r4
    cmp r1, r3
    cmpeq r0, r2
    bhs .L_0201fdcc
    adds r0, r0, r0
    adc r1, r1, r1
    sub ip, ip, #0x2
    // compute reciprocal estimate and refine it
.L_0201fdcc:
    sub r4, pc, #0x24
    ldrb lr, [r4, r3, lsr #0xc]
    rsbs r2, r2, #0x0
    rsc r3, r3, #0x0
    mov r4, #0x20000000
    mla r5, lr, r3, r4
    mov r6, r3, lsl #0xa
    mov r5, r5, lsr #0x7
    mul lr, r5, lr
    orr r6, r6, r2, lsr #0x16
    mov lr, lr, lsr #0xd
    mul r5, lr, r6
    mov r6, r1, lsl #0xa
    orr r6, r6, r0, lsr #0x16
    mov r5, r5, lsr #0x10
    mul r5, lr, r5
    mov lr, lr, lsl #0xe
    add lr, lr, r5, lsr #0x10
    umull r5, r6, lr, r6
    umull r4, r5, r6, r2
    mla r5, r3, r6, r5
    mov r4, r4, lsr #0x1a
    orr r4, r4, r5, lsl #0x6
    add r4, r4, r0, lsl #0x2
    umull lr, r5, r4, lr
    mov r4, #0x0
    adds r5, r5, r6, lsl #0x18
    adc r4, r4, r6, lsr #0x8
    cmp ip, #0x800
    bge .L_0201ffb0
    add ip, ip, #0x7f0
    adds ip, ip, #0xc
    bmi .L_0201ffc8
    orr r1, r4, ip, lsl #0x1f
    bic ip, ip, #0x1
    add r1, r1, ip, lsl #0x13
    tst lr, #0x80000000
    bne .L_0201fea0
    rsbs r2, r2, #0x0
    mov r4, r4, lsl #0x1
    add r4, r4, r5, lsr #0x1f
    mul lr, r2, r4
    mov r6, #0x0
    mov r4, r5, lsl #0x1
    orr r4, r4, #0x1
    umlal r6, lr, r4, r2
    rsc r3, r3, #0x0
    mla lr, r4, r3, lr
    cmp lr, r0, lsl #0x15
    bmi .L_0201fea0
    mov r0, r5
    ldmia sp!, {r4, r5, r6, lr}
    bx lr
    // round up: add 1 to the 64-bit result
.L_0201fea0:
    adds r0, r5, #0x1
    adc r1, r1, #0x0
    ldmia sp!, {r4, r5, r6, lr}
    bx lr
    // reciprocal-estimate table (256 bytes)
    .global DoubleReciprocalEstimates
DoubleReciprocalEstimates:
    .byte 255, 255, 254, 253, 252, 251, 250, 249, 248, 247, 246, 245, 244, 243, 242, 241
    .byte 240, 240, 239, 238, 237, 236, 235, 234, 234, 233, 232, 231, 230, 230, 229, 228
    .byte 227, 226, 226, 225, 224, 223, 223, 222, 221, 220, 220, 219, 218, 217, 217, 216
    .byte 215, 215, 214, 213, 212, 212, 211, 210, 210, 209, 208, 208, 207, 206, 206, 205
    .byte 204, 204, 203, 203, 202, 201, 201, 200, 200, 199, 198, 198, 197, 197, 196, 195
    .byte 195, 194, 194, 193, 192, 192, 191, 191, 190, 190, 189, 189, 188, 188, 187, 186
    .byte 186, 185, 185, 184, 184, 183, 183, 182, 182, 181, 181, 180, 180, 179, 179, 178
    .byte 178, 177, 177, 176, 176, 175, 175, 175, 174, 174, 173, 173, 172, 172, 171, 171
    .byte 170, 170, 170, 169, 169, 168, 168, 167, 167, 167, 166, 166, 165, 165, 164, 164
    .byte 164, 163, 163, 162, 162, 162, 161, 161, 160, 160, 160, 159, 159, 158, 158, 158
    .byte 157, 157, 157, 156, 156, 155, 155, 155, 154, 154, 154, 153, 153, 153, 152, 152
    .byte 152, 151, 151, 150, 150, 150, 149, 149, 149, 148, 148, 148, 147, 147, 147, 146
    .byte 146, 146, 145, 145, 145, 145, 144, 144, 144, 143, 143, 143, 142, 142, 142, 141
    .byte 141, 141, 140, 140, 140, 140, 139, 139, 139, 138, 138, 138, 138, 137, 137, 137
    .byte 136, 136, 136, 136, 135, 135, 135, 134, 134, 134, 134, 133, 133, 133, 133, 132
    .byte 132, 132, 131, 131, 131, 131, 130, 130, 130, 130, 129, 129, 129, 129, 128, 128
    // exponent too large: signed infinity
.L_0201ffb0:
    movs r1, ip, lsl #0x1f
    orr r1, r1, #0x7f000000
    orr r1, r1, #0xf00000
    mov r0, #0x0
    ldmia sp!, {r4, r5, r6, lr}
    bx lr
    // exponent underflow: build a denormal
.L_0201ffc8:
    mvn r6, ip, asr #0x1
    cmp r6, #0x34
    bgt .L_02020114
    beq .L_020200f0
    cmp r6, #0x14
    bge .L_02020010
    rsb r6, r6, #0x13
    mov lr, r0, lsl r6
    rsb r6, r6, #0x14
    mov r0, r5, lsr r6
    rsb r6, r6, #0x20
    orr r0, r0, r4, lsl r6
    rsb r6, r6, #0x20
    mov r4, r4, lsr r6
    orr r1, r4, ip, lsl #0x1f
    mov ip, lr
    mov lr, #0x0
    b .L_02020040
.L_02020010:
    rsb r6, r6, #0x33
    mov lr, r1, lsl r6
    mov r1, ip, lsl #0x1f
    rsb r6, r6, #0x20
    orr ip, lr, r0, lsr r6
    rsb r6, r6, #0x20
    mov lr, r0, lsl r6
    mov r5, r5, lsr #0x15
    orr r5, r5, r4, lsl #0xb
    rsb r6, r6, #0x1f
    mov r0, r5, lsr r6
    mov r4, #0x0
    // check the remainder of the denormal quotient
.L_02020040:
    rsbs r2, r2, #0x0
    mul r4, r2, r4
    mov r5, #0x0
    umlal r5, r4, r2, r0
    rsc r3, r3, #0x0
    mla r4, r0, r3, r4
    cmp r4, ip
    cmpeq r5, lr
    ldmeqia sp!, {r4, r5, r6, lr}
    bxeq lr
    adds r5, r5, r2
    adc r4, r4, r3
    cmp r4, ip
    bmi .L_020200e4
    bne .L_02020088
    cmp r5, lr
    beq .L_020200d4
    blo .L_020200e4
.L_02020088:
    subs r5, r5, r2
    sbc r4, r4, r3
    // tie check: compare doubled remainder with the divisor
.L_02020090:
    adds r5, r5, r5
    adc r4, r4, r4
    adds r5, r5, r2
    adc r4, r4, r3
    adds lr, lr, lr
    adc ip, ip, ip
    cmp r4, ip
    bmi .L_020200d4
    ldmneia sp!, {r4, r5, r6, lr}
    bxne lr
    cmp r5, lr
    blo .L_020200d4
    ldmneia sp!, {r4, r5, r6, lr}
    bxne lr
    tst r0, #0x1
    ldmeqia sp!, {r4, r5, r6, lr}
    bxeq lr
    // round up
.L_020200d4:
    adds r0, r0, #0x1
    adc r1, r1, #0x0
    ldmia sp!, {r4, r5, r6, lr}
    bx lr
.L_020200e4:
    adds r0, r0, #0x1
    adc r1, r1, #0x0
    b .L_02020090
    // shift is exactly 52 bits: result is 0 or the smallest denormal
.L_020200f0:
    rsbs r2, r2, #0x0
    rsc r3, r3, #0x0
    cmp r1, r3
    cmpeq r0, r2
    mov r1, ip, lsl #0x1f
    mov r0, #0x0
    movne r0, #0x1
    ldmia sp!, {r4, r5, r6, lr}
    bx lr
    // result underflows to signed zero
.L_02020114:
    mov r1, ip, lsl #0x1f
    mov r0, #0x0
    ldmia sp!, {r4, r5, r6, lr}
    bx lr
    // a has exponent 0 or 0x7ff
.L_02020124:
    orrs r5, r0, r1, lsl #0x1
    beq .L_02020248
    cmp ip, lr
    beq .L_0202018c
    movs r1, r1, lsl #0xc
    beq .L_02020168
    clz r5, r1
    movs r1, r1, lsl r5
    sub ip, ip, r5
    add r5, ip, #0x1f
    mov r1, r1, lsr #0xb
    orr r1, r1, r0, lsr r5
    rsb r5, r5, #0x20
    mov r0, r0, lsl r5
    mov ip, ip, lsl #0x1
    orr ip, ip, r4, lsr #0x1f
    b .L_0201fd9c
.L_02020168:
    mvn ip, #0x13
    clz r5, r0
    movs r0, r0, lsl r5
    sub ip, ip, r5
    mov r1, r0, lsr #0xb
    mov r0, r0, lsl #0x15
    mov ip, ip, lsl #0x1
    orr ip, ip, r4, lsr #0x1f
    b .L_0201fd9c
    // a is infinity or NaN
.L_0202018c:
    orrs r5, r0, r1, lsl #0xc
    bne .L_02020270
    bic r5, r3, #0x80000000
    cmp r5, lr, lsl #0x13
    bhs .L_020201b0
    and r5, r3, #0x80000000
    eor r1, r5, r1
    ldmia sp!, {r4, r5, r6, lr}
    bx lr
.L_020201b0:
    orrs r5, r2, r3, lsl #0xc
    bne .L_02020290
    b .L_020202a8
    // b has exponent 0 or 0x7ff
.L_020201bc:
    orrs r5, r2, r3, lsl #0x1
    beq .L_02020234
    cmp r4, lr
    beq .L_0202021c
    movs r3, r3, lsl #0xc
    beq .L_020201fc
    clz r5, r3
    movs r3, r3, lsl r5
    sub r4, r4, r5
    add r5, r4, #0x1f
    mov r3, r3, lsr #0xb
    orr r3, r3, r2, lsr r5
    rsb r5, r5, #0x20
    mov r2, r2, lsl r5
    mov r4, r4, lsl #0x1
    b .L_0201fdb0
.L_020201fc:
    mvn r4, #0x13
    clz r5, r2
    movs r2, r2, lsl r5
    sub r4, r4, r5
    mov r3, r2, lsr #0xb
    mov r2, r2, lsl #0x15
    mov r4, r4, lsl #0x1
    b .L_0201fdb0
    // b is infinity or NaN
.L_0202021c:
    orrs r5, r2, r3, lsl #0xc
    bne .L_02020290
    mov r1, ip, lsl #0x1f
    mov r0, #0x0
    ldmia sp!, {r4, r5, r6, lr}
    bx lr
    // b is zero: signed infinity
.L_02020234:
    mov r1, ip, lsl #0x1f
    orr r1, r1, lr, lsl #0x13
    mov r0, #0x0
    ldmia sp!, {r4, r5, r6, lr}
    bx lr
    // a is zero
.L_02020248:
    orrs r5, r2, r3, lsl #0x1
    beq .L_020202a8
    bic r5, r3, #0x80000000
    cmp r5, lr, lsl #0x13
    cmpeq r2, #0x0
    bhi .L_02020290
    eor r1, r1, r3
    and r1, r1, #0x80000000
    ldmia sp!, {r4, r5, r6, lr}
    bx lr
    // a is NaN: a signaling one is quieted; a quiet one is returned unless b is a NaN
.L_02020270:
    tst r1, #0x80000
    beq .L_020202a8
    bic r5, r3, #0x80000000
    cmp r5, lr, lsl #0x13
    cmpeq r2, #0x0
    bhi .L_02020290
    ldmia sp!, {r4, r5, r6, lr}
    bx lr
    // b is NaN: return it if quiet, else take the exit below
.L_02020290:
    tst r3, #0x80000
    beq .L_020202a8
    mov r1, r3
    mov r0, r2
    ldmia sp!, {r4, r5, r6, lr}
    bx lr
    // or 0x7ff80000 into the high word (quiet NaN), r0 unchanged
.L_020202a8:
    orr r1, r1, #0x7f000000
    orr r1, r1, #0xf80000
    ldmia sp!, {r4, r5, r6, lr}
    bx lr
_ddiv_pool_0:
    .word 0xffe
    .size _ddiv, . - _ddiv
