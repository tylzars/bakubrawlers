// Soft-float runtime, first part: double add, subtract, multiply, square root and conversions, and float add.
// Hand-written ARM assembly. A float or int travels in r0 (second operand r1); a double or 64-bit integer in the pair
// r0 (low word) / r1 (high word), the second operand in r2/r3.

    .text
    .arm
    .extern data_020c1790
    .extern _fsub_subtract_magnitudes

// _dadd: double-precision addition, a in r1:r0 (high:low), b in r3:r2, result in r1:r0.
// Hand-written; no compiler produced this. Layout of the working registers:
//   ip   = sign (bit 11) | biased exponent of the larger-magnitude operand
//   r1:r0 = its mantissa, left-justified with the hidden 1 forced into bit 63
//   r4   = exponent of the other operand, r3:r2 = its mantissa in the same form
// Operands whose signs differ are not handled here: b's sign is flipped and control
// jumps into the magnitude-subtract body inside _dsub (_dsub_subtract_magnitudes).
// _dsub in turn jumps back to _dadd_add_magnitudes for operands that end up with equal signs.
// Special cases: NaN in either operand gives the all-ones-mantissa NaN 0x7fffffffffffffff,
// Inf + finite = Inf, Inf + Inf (same sign) = Inf, zero + x returns x, denormal inputs are
// treated as exponent 1 without hidden bit. Overflow gives +-Inf. Result is rounded to
// nearest, ties to even, using the 11 bits shifted out plus a sticky bit.
// Not compiled: part of one hand-written object with _dsub. Its `bmi` branches into the
// middle of _dsub (_dsub+0x10), and _dsub branches back into this routine at _dadd+0x10; a C function can neither
// branch into another function's body nor be entered anywhere but at its start.
    .global _dadd
    .type _dadd, @function
_dadd:
    stmfd sp!, {r4, lr}
    // different signs? then flip b's sign and take the subtract path
    eors ip, r1, r3
    eormi r3, r3, #0x80000000
    bmi _dsub_subtract_magnitudes
    // order the operands so r1:r0 has the larger magnitude (swap using the difference)
    .global _dadd_add_magnitudes
_dadd_add_magnitudes:
    subs ip, r0, r2
    sbcs lr, r1, r3
    bhs .L_0201d758
    adds r2, r2, ip
    adc r3, r3, lr
    subs r0, r0, ip
    sbc r1, r1, lr
    // join point for both add and subtract: r1:r0 holds the larger magnitude. Unpack it
.L_0201d758:
    mov lr, #0x80000000
    mov ip, r1, lsr #0x14
    orr r1, lr, r1, lsl #0xb
    orr r1, r1, r0, lsr #0x15
    mov r0, r0, lsl #0xb
    // exponent of a zero or 0x7ff?
    movs r4, ip, lsl #0x15
    cmnne r4, #0x200000
    beq .L_0201d854
    // unpack b the same way
    mov r4, r3, lsr #0x14
    orr r3, lr, r3, lsl #0xb
    orr r3, r3, r2, lsr #0x15
    mov r2, r2, lsl #0xb
    movs lr, r4, lsl #0x15
    beq .L_0201d89c
    // both operands normal: ip = exponent difference; align the smaller mantissa
.L_0201d790:
    subs r4, ip, r4
    beq .L_0201d7e8
    cmp r4, #0x20
    ble .L_0201d7cc
    cmp r4, #0x38
    movge r4, #0x3f
    sub r4, r4, #0x20
    rsb lr, r4, #0x20
    orrs lr, r2, r3, lsl lr
    mov r2, r3, lsr r4
    orrne r2, r2, #0x1
    adds r0, r0, r2
    adcs r1, r1, #0x0
    blo .L_0201d810
    b .L_0201d7f4
    // difference 1..32: shift the smaller mantissa right across both words, sticky into bit 0
.L_0201d7cc:
    rsb lr, r4, #0x20
    movs lr, r2, lsl lr
    rsb lr, r4, #0x20
    mov r2, r2, lsr r4
    orr r2, r2, r3, lsl lr
    mov r3, r3, lsr r4
    orrne r2, r2, #0x1
    // exponents equal (or aligned): add mantissas; no carry means already normalized
.L_0201d7e8:
    adds r0, r0, r2
    adcs r1, r1, r3
    blo .L_0201d810
    // carry out: shift right one (keep sticky), exponent + 1, overflow to Inf if exponent is 0x7ff
.L_0201d7f4:
    add ip, ip, #0x1
    and r4, r0, #0x1
    movs r1, r1, rrx
    orr r0, r4, r0, rrx
    mov lr, ip, lsl #0x15
    cmn lr, #0x200000
    beq .L_0201da20
    // pack: drop 11 low bits (round bits in r2), remove hidden bit, insert exponent; round to nearest even
.L_0201d810:
    movs r2, r0, lsl #0x15
    mov r0, r0, lsr #0xb
    orr r0, r0, r1, lsl #0x15
    add r1, r1, r1
    mov r1, r1, lsr #0xc
    orr r1, r1, ip, lsl #0x14
    tst r2, #0x80000000
    ldmeqfd sp!, {r4, lr}
    bxeq lr
    movs r2, r2, lsl #0x1
    andeqs r2, r0, #0x1
    ldmeqfd sp!, {r4, lr}
    bxeq lr
    adds r0, r0, #0x1
    adc r1, r1, #0x0
    ldmfd sp!, {r4, lr}
    bx lr
    // first operand has exponent 0 or 0x7ff; lr = its sign
.L_0201d854:
    cmp ip, #0x800
    movge lr, #0x80000000
    movlt lr, #0x0
    bics ip, ip, #0x800
    beq .L_0201d8c0
    orrs r4, r0, r1, lsl #0x1
    bne .L_0201d9fc
    mov r4, r3, lsr #0x14
    mov r3, r3, lsl #0xb
    orr r3, r3, r2, lsr #0x15
    mov r2, r2, lsl #0xb
    movs r4, r4, lsl #0x15
    beq .L_0201d9e8
    cmn r4, #0x200000
    bne .L_0201d9e8
    orrs r4, r2, r3, lsl #0x1
    beq .L_0201d9e8
    b .L_0201d9fc
    // second operand has exponent 0 or 0x7ff; lr = its sign
.L_0201d89c:
    cmp r4, #0x800
    movge lr, #0x80000000
    movlt lr, #0x0
    bic ip, ip, #0x800
    bics r4, r4, #0x800
    beq .L_0201d92c
    orrs r4, r2, r3, lsl #0x1
    bne .L_0201d9fc
    b .L_0201d9e8
    // first operand is a denormal (nonzero): use exponent 1, no hidden bit, then unpack the other
.L_0201d8c0:
    orrs r4, r0, r1, lsl #0x1
    beq .L_0201d900
    mov ip, #0x1
    bic r1, r1, #0x80000000
    mov r4, r3, lsr #0x14
    mov r3, r3, lsl #0xb
    orr r3, r3, r2, lsr #0x15
    mov r2, r2, lsl #0xb
    movs r4, r4, lsl #0x15
    cmnne r4, #0x200000
    mov r4, r4, lsr #0x15
    orr r4, r4, lr, lsr #0x14
    beq .L_0201d89c
    orr r3, r3, #0x80000000
    orr ip, ip, lr, lsr #0x14
    b .L_0201d790
    // first operand is zero: the result is the other operand (after NaN/Inf checks)
.L_0201d900:
    mov ip, r3, lsr #0x14
    mov r1, r3, lsl #0xb
    orr r1, r1, r2, lsr #0x15
    mov r0, r2, lsl #0xb
    movs r4, ip, lsl #0x15
    beq .L_0201d9b4
    cmn r4, #0x200000
    bne .L_0201d9b4
    orrs r4, r0, r1, lsl #0x1
    beq .L_0201d9e8
    b .L_0201da00
    // second operand is zero or denormal
.L_0201d92c:
    orrs r4, r2, r3, lsl #0x1
    beq .L_0201d9c4
    mov r4, #0x1
    bic r3, r3, #0x80000000
    cmp r1, #0x0
    bpl .L_0201d950
    orr ip, ip, lr, lsr #0x14
    orr r4, r4, lr, lsr #0x14
    b .L_0201d790
    // both denormal-like: add mantissas directly
.L_0201d950:
    adds r0, r0, r2
    adcs r1, r1, r3
    blo .L_0201d970
    add ip, ip, #0x1
    and r4, r0, #0x1
    movs r1, r1, rrx
    mov r0, r0, rrx
    orr r0, r0, r4
    // pack (exponent 0 unless the sum reached bit 63); returns when the round bits are clear or a
    // tie meets an even result. A denormal sum has no round bits, so the round-up case never
    // occurs; the code would fall through into the next block
.L_0201d970:
    cmp r1, #0x0
    subges ip, ip, #0x1
    movs r2, r0, lsl #0x15
    mov r0, r0, lsr #0xb
    orr r0, r0, r1, lsl #0x15
    add r1, r1, r1
    orr r1, lr, r1, lsr #0xc
    orr r1, r1, ip, lsl #0x14
    ldmeqfd sp!, {r4, lr}
    bxeq lr
    tst r2, #0x80000000
    ldmeqfd sp!, {r4, lr}
    bxeq lr
    movs r2, r2, lsl #0x1
    andeqs r2, r0, #0x1
    ldmeqfd sp!, {r4, lr}
    bxeq lr
    // return the second operand unchanged
.L_0201d9b4:
    mov r1, r3
    mov r0, r2
    ldmfd sp!, {r4, lr}
    bx lr
    // second operand is zero: repack the first operand
.L_0201d9c4:
    cmp r1, #0x0
    subges ip, ip, #0x1
    mov r0, r0, lsr #0xb
    orr r0, r0, r1, lsl #0x15
    add r1, r1, r1
    orr r1, lr, r1, lsr #0xc
    orr r1, r1, ip, lsl #0x14
    ldmfd sp!, {r4, lr}
    bx lr
    // result is a signed infinity (sign in lr)
.L_0201d9e8:
    ldr r1, _dadd_pool_0
    orr r1, lr, r1
    mov r0, #0x0
    ldmfd sp!, {r4, lr}
    bx lr
    // NaN result: all-ones mantissa, exponent 0x7ff, sign cleared
.L_0201d9fc:
    mov r1, r3
    // second entry; both give the same constant (r1 is overwritten)
.L_0201da00:
    mvn r0, #0x0
    bic r1, r0, #0x80000000
    ldmfd sp!, {r4, lr}
    bx lr
    // unreachable duplicate of the NaN return
    mvn r0, #0x0
    bic r1, r0, #0x80000000
    ldmfd sp!, {r4, lr}
    bx lr
    // exponent overflow: signed infinity
.L_0201da20:
    cmp ip, #0x800
    movge lr, #0x80000000
    movlt lr, #0x0
    ldr r1, _dadd_pool_0
    orr r1, lr, r1
    mov r0, #0x0
    ldmfd sp!, {r4, lr}
    bx lr
_dadd_pool_0:
    .word 0x7ff00000
    .size _dadd, . - _dadd

// _d2f: converts a double (r1:r0) to a single (r0).
// Zero/denormal doubles give a signed zero; Inf gives +-Inf; NaN gives 0x7fffffff.
// The exponent is rebiased (1023 -> 127, subtract 0x380). Exponent >= 255 after rebias
// gives +-Inf; a result exponent <= 0 goes to the denormal path, where the mantissa
// (with hidden bit) is shifted right, keeping a sticky bit. The 29 dropped mantissa bits
// are rounded to nearest, ties to even.
// Not compiled: `subs ip, ip, #0x380` is followed by `bls`, a test of the subtract's own carry and zero flags. In
// this build's compiled code and in every form tried, a 32-bit flag-setting subtract is tested only with eq, ne, mi
// or pl (or feeds the carry of a 64-bit subtract): the compiler folds a compare with zero into the subtract for those
// tests only. Written in C, unsigned `if (e <= 0x380)` with `e - 0x380` used afterwards compiles to `cmp rN, #0x380`
// and a separate `sub`, and signed `s = e - 0x380; if (s <= 0)` to `sub; cmp rN, #0`.
    .global _d2f
    .type _d2f, @function
_d2f:
    // r2 = sign; ip = biased exponent
    and r2, r1, #0x80000000
    mov ip, r1, lsr #0x14
    bics ip, ip, #0x800
    beq .L_0201dabc
    mov r3, ip, lsl #0x15
    cmn r3, #0x200000
    bhs .L_0201daa0
    // rebias 1023 -> 127
    subs ip, ip, #0x380
    bls .L_0201dacc
    cmp ip, #0xff
    bge .L_0201db3c
    mov r1, r1, lsl #0xc
    orr r3, r2, r1, lsr #0x9
    orr r3, r3, r0, lsr #0x1d
    movs r1, r0, lsl #0x3
    orr r0, r3, ip, lsl #0x17
    bxeq lr
    tst r1, #0x80000000
    bxeq lr
    movs r1, r1, lsl #0x1
    andeqs r1, r0, #0x1
    addne r0, r0, #0x1
    bx lr
    // exponent 0x7ff: Inf (mantissa zero) -> +-Inf, else NaN 0x7fffffff
.L_0201daa0:
    orrs r3, r0, r1, lsl #0xc
    bne .L_0201dab4
    mov r0, #0xff000000
    orr r0, r2, r0, lsr #0x1
    bx lr
    // NaN
.L_0201dab4:
    mvn r0, #0x80000000
    bx lr
    // exponent 0: zero or denormal -> signed zero (denormals underflow)
.L_0201dabc:
    orrs r3, r0, r1, lsl #0xc
    bne .L_0201db34
    mov r0, r2
    bx lr
    // rebiased exponent <= 0: denormal single or underflow
.L_0201dacc:
    cmn ip, #0x17
    beq .L_0201db20
    bmi .L_0201db34
    mov r1, r1, lsl #0xb
    orr r1, r1, #0x80000000
    mov r3, r1, lsr #0x8
    orr r3, r3, r0, lsr #0x1d
    rsb ip, ip, #0x1
    movs r1, r0, lsl #0x3
    orr r0, r2, r3, lsr ip
    rsb ip, ip, #0x20
    mov r3, r3, lsl ip
    orrne r3, r3, #0x1
    movs r1, r3
    bxeq lr
    tst r1, #0x80000000
    bxeq lr
    movs r1, r1, lsl #0x1
    andeqs r1, r0, #0x1
    addne r0, r0, #0x1
    bx lr
    // rebiased exponent -23: the value is at least half the smallest denormal; any fraction bit
    // set rounds up to it, an exact half rounds to signed zero
.L_0201db20:
    orr r0, r0, r1, lsl #0xc
    movs r1, r0
    mov r0, r2
    addne r0, r0, #0x1
    bx lr
    // signed zero
.L_0201db34:
    mov r0, r2
    bx lr
    // overflow: signed infinity
.L_0201db3c:
    mov r0, #0xff000000
    orr r0, r2, r0, lsr #0x1
    bx lr
    .size _d2f, . - _d2f

// _dfix: double (r1:r0) to signed 32-bit integer, truncating toward zero.
// shift = 0x41e - biased exponent. shift <= 0 (|x| >= 2^31, Inf, NaN) saturates by sign
// to 0x7fffffff / 0x80000000; shift >= 32 (|x| < 1) gives 0; otherwise the top 32
// mantissa bits (hidden bit included) are shifted right by `shift` and negated if x < 0.
// Not compiled: `subs r2, r2, r3, lsr #0x14` is followed by `ble`, a signed test of the subtract's own flags. In this
// build's compiled code and in every form tried, a 32-bit flag-setting subtract is tested only with eq, ne, mi or pl
// (or feeds the carry of a 64-bit subtract): the compiler folds a compare with zero into the subtract for those tests
// only. Written in C, `s = k - (e >> 20); if (s <= 0)` compiles to `sub; cmp rN, #0`, `if (s < 0)` to `subs` with mi,
// and `if (k <= (e >> 20))` to `cmp` plus a separate `sub`.
    .global _dfix
    .type _dfix, @function
_dfix:
    bic r3, r1, #0x80000000
    ldr r2, _dfix_pool_0
    subs r2, r2, r3, lsr #0x14
    ble .L_0201db84
    cmp r2, #0x20
    bge .L_0201db7c
    mov r3, r1, lsl #0xb
    orr r3, r3, #0x80000000
    orr r3, r3, r0, lsr #0x15
    cmp r1, #0x0
    mov r0, r3, lsr r2
    rsbmi r0, r0, #0x0
    bx lr
    // |x| < 1: zero
.L_0201db7c:
    mov r0, #0x0
    bx lr
    // out of range: saturate by sign
.L_0201db84:
    mvn r0, r1, asr #0x1f
    add r0, r0, #0x80000000
    bx lr
_dfix_pool_0:
    .word 0x41e
    .size _dfix, . - _dfix

// _dfixu: double (r1:r0) to unsigned 32-bit integer, truncating.
// Negative inputs give 0, except a negative NaN which gives 0xffffffff. For positive
// inputs shift = 0x41e - biased exponent: shift < 0 (>= 2^32, +Inf, NaN) gives
// 0xffffffff, shift >= 32 (< 1) gives 0, otherwise the mantissa is shifted right.
// Not compiled: `subs r2, r2, r1, lsr #0x14` is followed by `blt`, a signed test of the subtract's own flags. In this
// build's compiled code and in every form tried, a 32-bit flag-setting subtract is tested only with eq, ne, mi or pl
// (or feeds the carry of a 64-bit subtract): the compiler folds a compare with zero into the subtract for those tests
// only. Written in C, `s = k - (e >> 20); if (s < 0)` compiles to `subs` with mi, `if (s <= 0)` to `sub; cmp rN, #0`,
// and `if (k < (e >> 20))` to `cmp` plus a separate `sub`.
    .global _dfixu
    .type _dfixu, @function
_dfixu:
    tst r1, #0x80000000
    bne .L_0201dbcc
    ldr r2, _dfixu_pool_0
    subs r2, r2, r1, lsr #0x14
    blt .L_0201dbe0
    cmp r2, #0x20
    bge .L_0201dbc4
    mov r3, r1, lsl #0xb
    orr r3, r3, #0x80000000
    orr r3, r3, r0, lsr #0x15
    mov r0, r3, lsr r2
    bx lr
    // |x| < 1: zero
.L_0201dbc4:
    mov r0, #0x0
    bx lr
    // negative input: 0, or 0xffffffff for a negative NaN
.L_0201dbcc:
    cmn r1, #0x100000
    cmpeq r0, #0x0
    movls r0, #0x0
    mvnhi r0, #0x0
    bx lr
    // too large: saturate to 0xffffffff
.L_0201dbe0:
    mvn r0, #0x0
    bx lr
_dfixu_pool_0:
    .word 0x41e
    .size _dfixu, . - _dfixu

// func_0201dbec: double (r1:r0) to unsigned 64-bit integer (result r1:r0), truncating.
// Same scheme as _dfixu with limit 2^64: shift = 0x43e - biased exponent. Negative
// inputs give 0 (a negative NaN gives all ones); shift < 0 saturates to all ones;
// shift >= 64 gives 0; otherwise the 53-bit mantissa, left-justified in a 64-bit value,
// is shifted right by `shift`.
// Not compiled: `subs r2, r2, r1, lsr #0x14` is followed by `blt`, a signed test of the subtract's own flags. In this
// build's compiled code and in every form tried, a 32-bit flag-setting subtract is tested only with eq, ne, mi or pl
// (or feeds the carry of a 64-bit subtract): the compiler folds a compare with zero into the subtract for those tests
// only. Written in C, `s = k - (e >> 20); if (s < 0)` compiles to `subs` with mi, `if (s <= 0)` to `sub; cmp rN, #0`,
// and `if (k < (e >> 20))` to `cmp` plus a separate `sub`.
    .global func_0201dbec
    .type func_0201dbec, @function
func_0201dbec:
    tst r1, #0x80000000
    bne .L_0201dc50
    ldr r2, func_0201dbec_pool_0
    subs r2, r2, r1, lsr #0x14
    blt .L_0201dc68
    cmp r2, #0x40
    bge .L_0201dc44
    mov ip, r1, lsl #0xb
    orr ip, ip, #0x80000000
    orr ip, ip, r0, lsr #0x15
    cmp r2, #0x20
    ble .L_0201dc2c
    sub r2, r2, #0x20
    mov r1, #0x0
    mov r0, ip, lsr r2
    bx lr
    // shift <= 32: two-word shift
.L_0201dc2c:
    mov r3, r0, lsl #0xb
    mov r1, ip, lsr r2
    mov r0, r3, lsr r2
    rsb r2, r2, #0x20
    orr r0, r0, ip, lsl r2
    bx lr
    // |x| < 1: zero
.L_0201dc44:
    mov r1, #0x0
    mov r0, #0x0
    bx lr
    // negative input: 0 unless NaN
.L_0201dc50:
    cmn r1, #0x100000
    cmpeq r0, #0x0
    bhi .L_0201dc68
    mov r1, #0x0
    mov r0, #0x0
    bx lr
    // saturate to all ones
.L_0201dc68:
    mvn r1, #0x0
    mvn r0, #0x0
    bx lr
func_0201dbec_pool_0:
    .word 0x43e
    .size func_0201dbec, . - func_0201dbec

// _dflt: signed 32-bit integer (r0) to double (r1:r0).
// Takes the magnitude, returns +0 for zero, normalizes with a leading-zero count, and
// builds the exponent as 0x41e - clz. The 32-bit value always fits in the 53-bit
// mantissa, so no rounding is needed; the hidden bit is dropped when packing.
// Not compiled: normalises with `clz`, which this compiler never emits: it has no clz intrinsic, and `__builtin_clz`
// and `__clz` compile as calls to an external function.
    .global _dflt
    .type _dflt, @function
_dflt:
    // r2 = sign; take magnitude
    ands r2, r0, #0x80000000
    rsbmi r0, r0, #0x0
    cmp r0, #0x0
    mov r1, #0x0
    bxeq lr
    mov r3, #0x400
    add r3, r3, #0x1e
    // normalize: shift left by the leading-zero count, exponent = 0x41e - count
    clz ip, r0
    movs r0, r0, lsl ip
    sub r3, r3, ip
    movs r1, r0
    mov r0, r1, lsl #0x15
    add r1, r1, r1
    orr r1, r2, r1, lsr #0xc
    orr r1, r1, r3, lsl #0x14
    bx lr
    .size _dflt, . - _dflt

// _dfltu: unsigned 32-bit integer (r0) to double (r1:r0). Like _dflt but with no sign
// handling; if the top bit is already set the normalization step is skipped.
// Not compiled: normalises with `clz`, which this compiler never emits: it has no clz intrinsic, and `__builtin_clz`
// and `__clz` compile as calls to an external function.
    .global _dfltu
    .type _dfltu, @function
_dfltu:
    cmp r0, #0x0
    mov r1, #0x0
    bxeq lr
    mov r3, #0x400
    add r3, r3, #0x1e
    bmi .L_0201dcdc
    clz ip, r0
    movs r0, r0, lsl ip
    sub r3, r3, ip
    // pack: low word from the shifted-out bits, high word without hidden bit, plus exponent
.L_0201dcdc:
    mov r1, r0
    mov r0, r1, lsl #0x15
    add r1, r1, r1
    mov r1, r1, lsr #0xc
    orr r1, r1, r3, lsl #0x14
    bx lr
    .size _dfltu, . - _dfltu

// _dmul: double-precision multiplication, a in r1:r0, b in r3:r2, result in r1:r0.
// lr = sign of the result (xor of the input signs). Both mantissas are unpacked
// left-justified with the hidden bit; the 64x64 -> 128-bit product is formed from four
// 32x32 umull partial products, the top 64 bits are kept and any nonzero low half is
// folded into bit 0 as a sticky bit. The exponent is ea + eb - 0x3fe; if the product's
// top bit is clear it is shifted left once and the exponent decremented.
// Special cases: NaN operand -> NaN (0x7fffffffffffffff); Inf * 0 -> the same NaN;
// Inf * nonzero -> signed Inf; zero * finite -> signed zero; denormal operands are
// normalized first with a leading-zero count. Exponent overflow -> signed Inf; exponent
// underflow shifts into a denormal (smallest denormal / zero when far enough down).
// Rounding is to nearest, ties to even.
// Not compiled: normalises denormal operands with `clz`, which this compiler never emits: it has no clz intrinsic,
// and `__builtin_clz` and `__clz` compile as calls to an external function.
    .global _dmul
    .type _dmul, @function
_dmul:
    stmfd sp!, {r4, r5, r6, r7, lr}
    // sign of the product
    eor lr, r1, r3
    and lr, lr, #0x80000000
    mov ip, r1, lsr #0x14
    mov r1, r1, lsl #0xb
    orr r1, r1, r0, lsr #0x15
    mov r0, r0, lsl #0xb
    movs r6, ip, lsl #0x15
    cmnne r6, #0x200000
    beq .L_0201ddfc
    orr r1, r1, #0x80000000
    bic ip, ip, #0x800
    mov r4, r3, lsr #0x14
    mov r3, r3, lsl #0xb
    orr r3, r3, r2, lsr #0x15
    mov r2, r2, lsl #0xb
    movs r5, r4, lsl #0x15
    cmnne r5, #0x200000
    beq .L_0201de44
    orr r3, r3, #0x80000000
    bic r4, r4, #0x800
    // 128-bit product of r1:r0 and r3:r2 (four 32x32 partial products); ip = ea + eb
.L_0201dd48:
    add ip, r4, ip
    umull r5, r4, r0, r2
    umull r7, r6, r0, r3
    adds r4, r7, r4
    adc r6, r6, #0x0
    umull r7, r0, r1, r2
    adds r4, r7, r4
    adcs r0, r0, r6
    umull r7, r2, r1, r3
    adc r1, r2, #0x0
    adds r0, r0, r7
    adc r1, r1, #0x0
    orrs r4, r4, r5
    orrne r0, r0, #0x1
    cmp r1, #0x0
    blt .L_0201dd94
    sub ip, ip, #0x1
    adds r0, r0, r0
    adc r1, r1, r1
    // rebias exponent; <= 0 means underflow, >= 0x7ff means overflow
.L_0201dd94:
    add ip, ip, #0x2
    subs ip, ip, #0x400
    bmi .L_0201df30
    beq .L_0201df30
    mov r6, ip, lsl #0x14
    cmn r6, #0x100000
    bmi .L_0201e030
    movs r2, r0, lsl #0x15
    mov r0, r0, lsr #0xb
    orr r0, r0, r1, lsl #0x15
    add r1, r1, r1
    orr r1, lr, r1, lsr #0xc
    orr r1, r1, ip, lsl #0x14
    ldmeqfd sp!, {r4, r5, r6, r7, lr}
    bxeq lr
    tst r2, #0x80000000
    ldmeqfd sp!, {r4, r5, r6, r7, lr}
    bxeq lr
    movs r2, r2, lsl #0x1
    andeqs r2, r0, #0x1
    ldmeqfd sp!, {r4, r5, r6, r7, lr}
    bxeq lr
    adds r0, r0, #0x1
    adc r1, r1, #0x0
    ldmfd sp!, {r4, r5, r6, r7, lr}
    bx lr
    // first operand exponent is 0 or 0x7ff
.L_0201ddfc:
    // special-case path: strip sign from the exponent
    bics ip, ip, #0x800
    beq .L_0201de58
    orrs r6, r0, r1, lsl #0x1
    bne .L_0201dfe4
    mov r4, r3, lsr #0x14
    mov r3, r3, lsl #0xb
    orr r3, r3, r2, lsr #0x15
    mov r2, r2, lsl #0xb
    movs r5, r4, lsl #0x15
    beq .L_0201de38
    cmn r5, #0x200000
    bne .L_0201dfd0
    orrs r5, r2, r3, lsl #0x1
    beq .L_0201dfd0
    b .L_0201dfe4
    // second operand is zero/denormal: zero -> NaN (Inf * 0), else Inf
.L_0201de38:
    orrs r5, r3, r2
    beq .L_0201dff8
    b .L_0201dfd0
    // second operand exponent is 0 or 0x7ff
.L_0201de44:
    bics r4, r4, #0x800
    beq .L_0201deec
    orrs r6, r2, r3, lsl #0x1
    bne .L_0201dfe4
    b .L_0201dfd0
    // first operand is zero or denormal
.L_0201de58:
    orrs r6, r0, r1, lsl #0x1
    beq .L_0201dec0
    mov ip, #0x1
    cmp r1, #0x0
    bne .L_0201de7c
    sub ip, ip, #0x20
    movs r1, r0
    mov r0, #0x0
    bmi .L_0201de98
    // normalize first operand's denormal mantissa with a leading-zero count
.L_0201de7c:
    clz r6, r1
    movs r1, r1, lsl r6
    rsb r6, r6, #0x20
    orr r1, r1, r0, lsr r6
    rsb r6, r6, #0x20
    mov r0, r0, lsl r6
    sub ip, ip, r6
    // unpack second operand
.L_0201de98:
    mov r4, r3, lsr #0x14
    mov r3, r3, lsl #0xb
    orr r3, r3, r2, lsr #0x15
    mov r2, r2, lsl #0xb
    movs r5, r4, lsl #0x15
    cmnne r5, #0x200000
    beq .L_0201de44
    orr r3, r3, #0x80000000
    bic r4, r4, #0x800
    b .L_0201dd48
    // first operand is zero: signed zero unless second is Inf/NaN
.L_0201dec0:
    mov r4, r3, lsr #0x14
    mov r3, r3, lsl #0xb
    orr r3, r3, r2, lsr #0x15
    mov r2, r2, lsl #0xb
    movs r5, r4, lsl #0x15
    beq .L_0201e044
    cmn r5, #0x200000
    bne .L_0201e044
    orrs r6, r2, r3, lsl #0x1
    beq .L_0201dff8
    b .L_0201dfe4
    // second operand is zero or denormal
.L_0201deec:
    orrs r5, r2, r3, lsl #0x1
    beq .L_0201e044
    mov r4, #0x1
    cmp r3, #0x0
    bne .L_0201df10
    sub r4, r4, #0x20
    movs r3, r2
    mov r2, #0x0
    bmi .L_0201dd48
    // normalize second operand's denormal mantissa
.L_0201df10:
    clz r6, r3
    movs r3, r3, lsl r6
    rsb r6, r6, #0x20
    orr r3, r3, r2, lsr r6
    rsb r6, r6, #0x20
    mov r2, r2, lsl r6
    sub r4, r4, r6
    b .L_0201dd48
    // result exponent <= 0: shift right into a denormal, rounding to nearest even
.L_0201df30:
    cmn ip, #0x34
    beq .L_0201dfc8
    bmi .L_0201e020
    mov r2, r1
    mov r3, r0
    add r4, ip, #0x34
    cmp r4, #0x20
    movge r2, r3
    movge r3, #0x0
    subge r4, r4, #0x20
    rsb r5, r4, #0x20
    mov r2, r2, lsl r4
    orr r2, r2, r3, lsr r5
    movs r3, r3, lsl r4
    orrne r2, r2, #0x1
    rsb ip, ip, #0xc
    cmp ip, #0x20
    movge r0, r1
    movge r1, #0x0
    subge ip, ip, #0x20
    rsb r4, ip, #0x20
    mov r0, r0, lsr ip
    orr r0, r0, r1, lsl r4
    orr r1, lr, r1, lsr ip
    cmp r2, #0x0
    ldmeqfd sp!, {r4, r5, r6, r7, lr}
    bxeq lr
    tst r2, #0x80000000
    ldmeqfd sp!, {r4, r5, r6, r7, lr}
    bxeq lr
    movs r2, r2, lsl #0x1
    andeqs r2, r0, #0x1
    ldmeqfd sp!, {r4, r5, r6, r7, lr}
    bxeq lr
    adds r0, r0, #0x1
    adc r1, r1, #0x0
    ldmfd sp!, {r4, r5, r6, r7, lr}
    bx lr
    // half the smallest denormal: round up only if any other bit is set
.L_0201dfc8:
    orr r0, r0, r1, lsl #0x1
    b .L_0201e008
    // signed infinity
.L_0201dfd0:
    ldr r1, _dmul_pool_0
    orr r1, lr, r1
    mov r0, #0x0
    ldmfd sp!, {r4, r5, r6, r7, lr}
    bx lr
    // NaN (all-ones mantissa)
.L_0201dfe4:
    mov r1, r3
    mvn r0, #0x0
    bic r1, r0, #0x80000000
    ldmfd sp!, {r4, r5, r6, r7, lr}
    bx lr
    // NaN (Inf * 0)
.L_0201dff8:
    mvn r0, #0x0
    bic r1, r0, #0x80000000
    ldmfd sp!, {r4, r5, r6, r7, lr}
    bx lr
    // return smallest denormal if r0 nonzero, else signed zero
.L_0201e008:
    movs r2, r0
    mov r1, lr
    mov r0, #0x0
    addne r0, r0, #0x1
    ldmfd sp!, {r4, r5, r6, r7, lr}
    bx lr
    // underflow to signed zero
.L_0201e020:
    mov r1, lr
    mov r0, #0x0
    ldmfd sp!, {r4, r5, r6, r7, lr}
    bx lr
    // overflow: signed infinity
.L_0201e030:
    ldr r1, _dmul_pool_0
    orr r1, lr, r1
    mov r0, #0x0
    ldmfd sp!, {r4, r5, r6, r7, lr}
    bx lr
    // signed zero
.L_0201e044:
    mov r1, lr
    mov r0, #0x0
    ldmfd sp!, {r4, r5, r6, r7, lr}
    bx lr
_dmul_pool_0:
    .word 0x7ff00000
    .size _dmul, . - _dmul

// sqrt: square root of a double (r1:r0), result r1:r0.
// Inputs with high word >= 0x7ff00000 (negatives, Inf, NaN): -0 is returned unchanged,
// +Inf is returned unchanged, anything else is an invalid operation: the result is the
// input with the quiet-NaN bits 0x7ff80000 or'ed in, and the value 0x21 is stored to the
// global data_020c1790 (a domain-error code). Zero returns itself; denormals are
// normalized with a leading-zero count. Otherwise the biased exponent is halved, rounding
// down; when it is even (odd unbiased exponent) the half is lowered by one and the mantissa
// shifted left one extra place. The root is produced bit by bit: 22 steps for the high word
// (root bits in r2, remainder in r1:r3, r4 = twice the partial root), then one step for bit 31
// and 31 more for the rest of the low word (r0). The last root bit is the round bit: it is
// cleared when the remainder is zero, then added in after the final shift right by one, and
// the exponent is rebiased.
// Not compiled: normalises with `clz`, which this compiler never emits: it has no clz intrinsic, and `__builtin_clz`
// and `__clz` compile as calls to an external function.
    .global sqrt
    .type sqrt, @function
sqrt:
    stmfd sp!, {r4, r5, r6, lr}
    ldr r2, sqrt_pool_0
    cmp r1, r2
    bhs .L_0201e1a4
    movs ip, r1, lsr #0x14
    beq .L_0201e150
    bic r1, r1, r2
    orr r1, r1, #0x100000
    // ip = biased exponent, r1:r0 = mantissa with hidden bit (bit 52); halve the exponent
.L_0201e078:
    movs ip, ip, asr #0x1
    bhs .L_0201e08c
    sub ip, ip, #0x1
    movs r0, r0, lsl #0x1
    adc r1, r1, r1
    // high-word root, bit by bit
.L_0201e08c:
    movs r3, r0, lsl #0x1
    adc r1, r1, r1
    mov r2, #0x0
    mov r4, #0x0
    mov lr, #0x200000
    // restoring step: try adding the next bit to the partial root
.L_0201e0a0:
    add r6, r4, lr
    cmp r6, r1
    addle r4, r6, lr
    suble r1, r1, r6
    addle r2, r2, lr
    movs r3, r3, lsl #0x1
    adc r1, r1, r1
    movs lr, lr, lsr #0x1
    bne .L_0201e0a0
    mov r0, #0x0
    mov r5, #0x0
    cmp r1, r4
    cmpeq r3, #0x80000000
    blo .L_0201e0e8
    subs r3, r3, #0x80000000
    sbc r1, r1, r4
    add r4, r4, #0x1
    mov r0, #0x80000000
    // low-word root, bit by bit
.L_0201e0e8:
    movs r3, r3, lsl #0x1
    adc r1, r1, r1
    mov lr, #0x40000000
    // restoring step for the low word
.L_0201e0f4:
    add r6, r5, lr
    cmp r4, r1
    cmpeq r6, r3
    bhi .L_0201e114
    add r5, r6, lr
    subs r3, r3, r6
    sbc r1, r1, r4
    add r0, r0, lr
    // loop tail: shift the remainder, move to the next bit
.L_0201e114:
    movs r3, r3, lsl #0x1
    adc r1, r1, r1
    movs lr, lr, lsr #0x1
    bne .L_0201e0f4
    // round, merge the two halves, rebias the exponent
    orrs r1, r1, r3
    biceq r0, r0, #0x1
    movs r1, r2, lsr #0x1
    movs r0, r0, rrx
    adcs r0, r0, #0x0
    adc r1, r1, #0x0
    add r1, r1, #0x20000000
    sub r1, r1, #0x100000
    add r1, r1, ip, lsl #0x14
    ldmfd sp!, {r4, r5, r6, lr}
    bx lr
    // exponent field zero: zero returns itself, denormals are normalized
.L_0201e150:
    cmp r1, #0x0
    bne .L_0201e180
    cmp r0, #0x0
    ldmeqfd sp!, {r4, r5, r6, lr}
    bxeq lr
    mvn ip, #0x13
    clz r5, r0
    movs r0, r0, lsl r5
    sub ip, ip, r5
    mov r1, r0, lsr #0xb
    mov r0, r0, lsl #0x15
    b .L_0201e078
    // denormal with nonzero high word
.L_0201e180:
    clz r2, r1
    movs r1, r1, lsl r2
    rsb r2, r2, #0x2b
    mov r1, r1, lsr #0xb
    orr r1, r1, r0, lsr r2
    rsb r2, r2, #0x20
    mov r0, r0, lsl r2
    rsb ip, r2, #0x1
    b .L_0201e078
    // negative, Inf or NaN input
.L_0201e1a4:
    tst r1, #0x80000000
    beq .L_0201e1c0
    bics r3, r1, #0x80000000
    cmpeq r0, #0x0
    ldmeqfd sp!, {r4, r5, r6, lr}
    bxeq lr
    b .L_0201e1cc
    // positive: Inf (mantissa zero) returns itself
.L_0201e1c0:
    orrs r2, r0, r1, lsl #0xc
    ldmeqfd sp!, {r4, r5, r6, lr}
    bxeq lr
    // invalid operation: quiet NaN, store domain-error code 0x21
.L_0201e1cc:
    ldr r2, sqrt_pool_1
    orr r1, r1, r2
    ldr r3, sqrt_pool_2
    mov r4, #0x21
    str r4, [r3, #0x0]
    ldmfd sp!, {r4, r5, r6, lr}
    bx lr
sqrt_pool_0:
    .word 0x7ff00000
sqrt_pool_1:
    .word 0x7ff80000
sqrt_pool_2:
    .word data_020c1790
    .size sqrt, . - sqrt

// func_0201e1f4: reverse-operand entry for _dsub: swaps the two double operands with three
// exclusive-ors each and falls through into _dsub, which follows directly. Nothing in
// the program calls it, so the link keeps it with a force_active entry.
// Not compiled: has no return. After swapping the operands it runs on into _dsub, which is placed directly after it.
// A compiled function always ends in a return or a branch: `return _dsub(b, a);` moves the operands through spare
// registers and calls _dsub.
    .global func_0201e1f4
    .type func_0201e1f4, @function
func_0201e1f4:
    eor r1, r1, r3
    eor r3, r1, r3
    eor r1, r1, r3
    eor r0, r0, r2
    eor r2, r0, r2
    eor r0, r0, r2
    .size func_0201e1f4, . - func_0201e1f4

// _dsub: double-precision subtraction a - b (a in r1:r0, b in r3:r2), result in r1:r0.
// Mirror image of _dadd: when the signs differ, b's sign is flipped and control jumps
// into _dadd's magnitude-add body (_dadd_add_magnitudes). Otherwise magnitudes are subtracted after ordering the operands so that the
// larger is in r1:r0 (swapping them also flips the result sign). The smaller mantissa is
// aligned by shifting right with a sticky bit; the difference is renormalized with a
// leading-zero count (zero result -> +0), denormal results are shifted back down, and
// the result is rounded to nearest-even. NaN/Inf/zero/denormal inputs are handled as in
// _dadd (NaN -> 0x7fffffffffffffff; Inf - Inf of the same sign and Inf with NaN -> NaN).
// Not compiled: part of one hand-written object with _dadd. Its `bmi` branches into the
// middle of _dadd (_dadd+0x10), _dadd branches into this routine at _dsub+0x10, and func_0201e1f4 runs into its first
// instruction; a C function can neither branch into another function's body nor be entered anywhere but at its start.
// It also normalises with `clz`, which this compiler never emits: it has no clz intrinsic, and `__builtin_clz` and
// `__clz` compile as calls to an external function.
    .global _dsub
    .type _dsub, @function
_dsub:
    stmfd sp!, {r4, lr}
    // different signs? then flip b's sign and take the add path
    eors ip, r1, r3
    eormi r3, r3, #0x80000000
    bmi _dadd_add_magnitudes
    // order the operands by magnitude; a swap also flips the result sign
    .global _dsub_subtract_magnitudes
_dsub_subtract_magnitudes:
    subs ip, r0, r2
    sbcs lr, r1, r3
    bhs .L_0201e23c
    eor lr, lr, #0x80000000
    adds r2, r2, ip
    adc r3, r3, lr
    subs r0, r0, ip
    sbc r1, r1, lr
    // join point for both subtract and add: unpack the larger magnitude
.L_0201e23c:
    mov lr, #0x80000000
    mov ip, r1, lsr #0x14
    orr r1, lr, r1, lsl #0xb
    orr r1, r1, r0, lsr #0x15
    mov r0, r0, lsl #0xb
    movs r4, ip, lsl #0x15
    cmnne r4, #0x200000
    beq .L_0201e440
    mov r4, r3, lsr #0x14
    orr r3, lr, r3, lsl #0xb
    orr r3, r3, r2, lsr #0x15
    mov r2, r2, lsl #0xb
    movs lr, r4, lsl #0x15
    beq .L_0201e488
    // both normal: align the smaller mantissa and subtract
.L_0201e274:
    subs r4, ip, r4
    beq .L_0201e31c
    cmp r4, #0x20
    ble .L_0201e2b0
    cmp r4, #0x38
    movge r4, #0x3f
    sub r4, r4, #0x20
    rsb lr, r4, #0x20
    orrs lr, r2, r3, lsl lr
    mov r2, r3, lsr r4
    orrne r2, r2, #0x1
    subs r0, r0, r2
    sbcs r1, r1, #0x0
    bmi .L_0201e2d8
    b .L_0201e3c8
    // difference 1..32
.L_0201e2b0:
    rsb lr, r4, #0x20
    movs lr, r2, lsl lr
    rsb lr, r4, #0x20
    mov r2, r2, lsr r4
    orr r2, r2, r3, lsl lr
    mov r3, r3, lsr r4
    orrne r2, r2, #0x1
    subs r0, r0, r2
    sbcs r1, r1, r3
    bpl .L_0201e3c8
    // pack: drop 11 low bits, remove hidden bit, insert exponent; round to nearest even
.L_0201e2d8:
    movs r2, r0, lsl #0x15
    mov r0, r0, lsr #0xb
    orr r0, r0, r1, lsl #0x15
    add r1, r1, r1
    mov r1, r1, lsr #0xc
    orr r1, r1, ip, lsl #0x14
    tst r2, #0x80000000
    ldmeqfd sp!, {r4, lr}
    bxeq lr
    movs r2, r2, lsl #0x1
    andeqs r2, r0, #0x1
    ldmeqfd sp!, {r4, lr}
    bxeq lr
    adds r0, r0, #0x1
    adc r1, r1, #0x0
    ldmfd sp!, {r4, lr}
    bx lr
    // exponents equal: subtract; zero result gives +0, else renormalize
.L_0201e31c:
    subs r0, r0, r2
    sbc r1, r1, r3
    orrs lr, r1, r0
    beq .L_0201e5ac
    mov lr, ip, lsl #0x14
    and lr, lr, #0x80000000
    bic ip, ip, #0x800
    cmp r1, #0x0
    bmi .L_0201e3a4
    bne .L_0201e354
    sub ip, ip, #0x20
    movs r1, r0
    mov r0, #0x0
    bmi .L_0201e370
    // leading-zero normalization of the difference (high word nonzero)
.L_0201e354:
    clz r4, r1
    movs r1, r1, lsl r4
    rsb r4, r4, #0x20
    orr r1, r1, r0, lsr r4
    rsb r4, r4, #0x20
    mov r0, r0, lsl r4
    sub ip, ip, r4
    // exponent > 0: pack; otherwise the result is denormal: shift right by 12 - exponent
.L_0201e370:
    cmp ip, #0x0
    bgt .L_0201e3ac
    rsb ip, ip, #0xc
    cmp ip, #0x20
    movge r0, r1
    movge r1, #0x0
    subge ip, ip, #0x20
    rsb r4, ip, #0x20
    mov r0, r0, lsr ip
    orr r0, r0, r1, lsl r4
    orr r1, lr, r1, lsr ip
    ldmfd sp!, {r4, lr}
    bx lr
    // top bit set: already normalized (reached only with r1 negative, so the decrement
    // never applies)
.L_0201e3a4:
    cmp r1, #0x0
    subges ip, ip, #0x1
    // pack (positive exponent): remove hidden bit, insert exponent and sign
.L_0201e3ac:
    mov r0, r0, lsr #0xb
    orr r0, r0, r1, lsl #0x15
    add r1, r1, r1
    orr r1, lr, r1, lsr #0xc
    orr r1, r1, ip, lsl #0x14
    ldmfd sp!, {r4, lr}
    bx lr
    // result needs renormalization: leading-zero count shift
.L_0201e3c8:
    mov lr, ip, lsl #0x14
    and lr, lr, #0x80000000
    bic ip, ip, #0x800
    cmp r1, #0x0
    bne .L_0201e3ec
    sub ip, ip, #0x20
    movs r1, r0
    mov r0, #0x0
    bmi .L_0201e408
    // leading-zero normalization (high word nonzero)
.L_0201e3ec:
    clz r4, r1
    movs r1, r1, lsl r4
    rsb r4, r4, #0x20
    orr r1, r1, r0, lsr r4
    rsb r4, r4, #0x20
    mov r0, r0, lsl r4
    sub ip, ip, r4
    // exponent > 0: pack via the common rounding tail; else denormal shift
.L_0201e408:
    cmp ip, #0x0
    orrgt ip, ip, lr, lsr #0x14
    bgt .L_0201e2d8
    rsb ip, ip, #0xc
    cmp ip, #0x20
    movge r0, r1
    movge r1, #0x0
    subge ip, ip, #0x20
    rsb r4, ip, #0x20
    mov r0, r0, lsr ip
    orr r0, r0, r1, lsl r4
    orr r1, lr, r1, lsr ip
    ldmfd sp!, {r4, lr}
    bx lr
    // first operand exponent 0 or 0x7ff
.L_0201e440:
    cmp ip, #0x800
    movge lr, #0x80000000
    movlt lr, #0x0
    bics ip, ip, #0x800
    beq .L_0201e4ac
    orrs r4, r0, r1, lsl #0x1
    bne .L_0201e588
    mov r4, r3, lsr #0x14
    mov r3, r3, lsl #0xb
    orr r3, r3, r2, lsr #0x15
    mov r2, r2, lsl #0xb
    movs r4, r4, lsl #0x15
    beq .L_0201e574
    cmn r4, #0x200000
    bne .L_0201e574
    orrs r4, r2, r3, lsl #0x1
    beq .L_0201e59c
    b .L_0201e588
    // second operand exponent 0 or 0x7ff
.L_0201e488:
    cmp r4, #0x800
    movge lr, #0x80000000
    movlt lr, #0x0
    bic ip, ip, #0x800
    bics r4, r4, #0x800
    beq .L_0201e524
    orrs r4, r2, r3, lsl #0x1
    bne .L_0201e588
    b .L_0201e574
    // first operand denormal or zero
.L_0201e4ac:
    orrs r4, r0, r1, lsl #0x1
    beq .L_0201e4ec
    mov ip, #0x1
    bic r1, r1, #0x80000000
    mov r4, r3, lsr #0x14
    mov r3, r3, lsl #0xb
    orr r3, r3, r2, lsr #0x15
    mov r2, r2, lsl #0xb
    movs r4, r4, lsl #0x15
    cmnne r4, #0x200000
    mov r4, r4, lsr #0x15
    orr r4, r4, lr, lsr #0x14
    beq .L_0201e488
    orr r3, r3, #0x80000000
    orr ip, ip, lr, lsr #0x14
    b .L_0201e274
    // first operand is zero: a zero second operand gives +0, a finite nonzero one is returned
    // as is, Inf/NaN give +-Inf/NaN
.L_0201e4ec:
    mov ip, r3, lsr #0x14
    mov r1, r3, lsl #0xb
    orr r1, r1, r2, lsr #0x15
    mov r0, r2, lsl #0xb
    movs r4, ip, lsl #0x15
    beq .L_0201e518
    cmn r4, #0x200000
    bne .L_0201e540
    orrs r4, r0, r1, lsl #0x1
    bne .L_0201e58c
    b .L_0201e574
    // second operand exponent 0: zero gives +0, denormal is returned as is
.L_0201e518:
    orrs r4, r0, r1, lsl #0x1
    beq .L_0201e5ac
    b .L_0201e540
    // second operand zero or denormal
.L_0201e524:
    orrs r4, r2, r3, lsl #0x1
    beq .L_0201e550
    mov r4, #0x1
    bic r3, r3, #0x80000000
    orr ip, ip, lr, lsr #0x14
    orr r4, r4, lr, lsr #0x14
    b .L_0201e274
    // return the second operand unchanged
.L_0201e540:
    mov r1, r3
    mov r0, r2
    ldmfd sp!, {r4, lr}
    bx lr
    // second operand is zero: repack first
.L_0201e550:
    cmp r1, #0x0
    subges ip, ip, #0x1
    mov r0, r0, lsr #0xb
    orr r0, r0, r1, lsl #0x15
    add r1, r1, r1
    orr r1, lr, r1, lsr #0xc
    orr r1, r1, ip, lsl #0x14
    ldmfd sp!, {r4, lr}
    bx lr
    // signed infinity
.L_0201e574:
    ldr r1, _dsub_pool_0
    orr r1, lr, r1
    mov r0, #0x0
    ldmfd sp!, {r4, lr}
    bx lr
    // NaN
.L_0201e588:
    mov r1, r3
    // NaN (all-ones mantissa)
.L_0201e58c:
    mvn r0, #0x0
    bic r1, r0, #0x80000000
    ldmfd sp!, {r4, lr}
    bx lr
    // NaN (Inf - Inf)
.L_0201e59c:
    mvn r0, #0x0
    bic r1, r0, #0x80000000
    ldmfd sp!, {r4, lr}
    bx lr
    // +0
.L_0201e5ac:
    mov r1, #0x0
    mov r0, #0x0
    ldmfd sp!, {r4, lr}
    bx lr
_dsub_pool_0:
    .word 0x7ff00000
    .size _dsub, . - _dsub

// _fadd: single-precision addition, a in r0, b in r1, result r0.
// Operands with different signs get b's sign flipped and control jumps into the
// magnitude-subtract body of _fsub (_fsub_subtract_magnitudes). Otherwise
// the larger magnitude is placed in r0, both mantissas are left-justified with the hidden
// bit at bit 31, b is shifted right by the exponent difference keeping a sticky bit,
// the mantissas are added (a carry shifts right by one and bumps the exponent; exponent
// 255 gives +-Inf), and the 8 dropped bits are rounded to nearest, ties to even.
// NaN -> 0x7fffffff, Inf + finite or Inf + Inf -> Inf, a zero operand returns the other
// one, denormal inputs are treated as exponent 1 without hidden bit.
// Not compiled: part of one hand-written object with _fsub. Its `bmi` branches into the
// middle of _fsub (_fsub+0xc), and _fsub branches back into this routine at _fadd+0xc; a C function can neither
// branch into another function's body nor be entered anywhere but at its start.
    .global _fadd
    .type _fadd, @function
_fadd:
    // different signs? flip b and take the subtract path
    eors r2, r0, r1
    eormi r1, r1, #0x80000000
    bmi _fsub_subtract_magnitudes
    // order by magnitude (swap when |a| < |b|)
    .global _fadd_add_magnitudes
_fadd_add_magnitudes:
    subs ip, r0, r1
    sublo r0, r0, ip
    addlo r1, r1, ip
    // unpack a: r3 = sign|exponent, r0 = mantissa with hidden bit at bit 31
    mov r2, #0x80000000
    mov r3, r0, lsr #0x17
    orr r0, r2, r0, lsl #0x8
    ands ip, r3, #0xff
    cmpne ip, #0xff
    beq .L_0201e660
    mov ip, r1, lsr #0x17
    orr r1, r2, r1, lsl #0x8
    ands r2, ip, #0xff
    beq .L_0201e6a0
    // both normal: b's mantissa shifted right by the exponent difference, with sticky
.L_0201e600:
    subs ip, r3, ip
    beq .L_0201e618
    rsb r2, ip, #0x20
    movs r2, r1, lsl r2
    mov r1, r1, lsr ip
    orrne r1, r1, #0x1
    // add mantissas; carry shifts right by one and bumps the exponent
.L_0201e618:
    adds r0, r0, r1
    blo .L_0201e638
    and r1, r0, #0x1
    orr r0, r1, r0, rrx
    add r3, r3, #0x1
    and r2, r3, #0xff
    cmp r2, #0xff
    beq .L_0201e7a8
    // pack: remove hidden bit, insert exponent, round to nearest even using the low 8 bits
.L_0201e638:
    ands r1, r0, #0xff
    add r0, r0, r0
    mov r0, r0, lsr #0x9
    orr r0, r0, r3, lsl #0x17
    tst r1, #0x80
    bxeq lr
    ands r1, r1, #0x7f
    andeqs r1, r0, #0x1
    addne r0, r0, #0x1
    bx lr
    // a has exponent 0 or 255; r2 = its sign
.L_0201e660:
    cmp r3, #0x100
    movge r2, #0x80000000
    movlt r2, #0x0
    ands r3, r3, #0xff
    beq .L_0201e6c4
    movs r0, r0, lsl #0x1
    bne .L_0201e7d4
    mov ip, r1, lsr #0x17
    mov r1, r1, lsl #0x9
    ands ip, ip, #0xff
    beq .L_0201e7c8
    cmp ip, #0xff
    blt .L_0201e7c8
    cmp r1, #0x0
    beq .L_0201e7c8
    b .L_0201e7d4
    // b has exponent 0 or 255
.L_0201e6a0:
    cmp r3, #0x100
    movge r2, #0x80000000
    movlt r2, #0x0
    and r3, r3, #0xff
    ands ip, ip, #0xff
    beq .L_0201e720
    // b is Inf/NaN: NaN if its mantissa is nonzero else Inf
.L_0201e6b8:
    movs r1, r1, lsl #0x1
    bne .L_0201e7d4
    b .L_0201e7c8
    // a is zero or denormal
.L_0201e6c4:
    movs r0, r0, lsl #0x1
    beq .L_0201e6fc
    mov r3, #0x1
    mov r0, r0, lsr #0x1
    mov ip, r1, lsr #0x17
    mov r1, r1, lsl #0x8
    ands ip, ip, #0xff
    beq .L_0201e720
    cmp ip, #0xff
    beq .L_0201e6b8
    orr r1, r1, #0x80000000
    orr r3, r3, r2, lsr #0x17
    orr ip, ip, r2, lsr #0x17
    b .L_0201e600
    // a is zero: result is b
.L_0201e6fc:
    mov r3, r1, lsr #0x17
    mov r0, r1, lsl #0x9
    ands r3, r3, #0xff
    beq .L_0201e788
    cmp r3, #0xff
    blt .L_0201e788
    cmp r0, #0x0
    beq .L_0201e7c8
    b .L_0201e7c0
    // b is zero or denormal
.L_0201e720:
    movs r1, r1, lsl #0x1
    beq .L_0201e790
    mov r1, r1, lsr #0x1
    mov ip, #0x1
    orr r3, r3, r2, lsr #0x17
    orr ip, ip, r2, lsr #0x17
    cmp r0, #0x0
    bmi .L_0201e600
    adds r0, r0, r1
    blo .L_0201e754
    and r1, r0, #0x1
    orr r0, r1, r0, rrx
    add ip, ip, #0x1
    // pack (exponent 0 unless the sum reached bit 31), round to nearest even
.L_0201e754:
    cmp r0, #0x0
    subge ip, ip, #0x1
    ands r1, r0, #0xff
    add r0, r0, r0
    mov r0, r0, lsr #0x9
    orr r0, r0, ip, lsl #0x17
    bxeq lr
    tst r1, #0x80
    bxeq lr
    ands r1, r1, #0x7f
    andeqs r1, r0, #0x1
    addne r0, r0, #0x1
    bx lr
    // return b
.L_0201e788:
    mov r0, r1
    bx lr
    // b is zero: repack a
.L_0201e790:
    cmp r0, #0x0
    subges r3, r3, #0x1
    add r0, r0, r0
    orr r0, r2, r0, lsr #0x9
    orr r0, r0, r3, lsl #0x17
    bx lr
    // exponent overflow: signed Inf
.L_0201e7a8:
    cmp r3, #0x100
    movge r2, #0x80000000
    movlt r2, #0x0
    mov r0, #0xff000000
    orr r0, r2, r0, lsr #0x1
    bx lr
    // NaN
.L_0201e7c0:
    mvn r0, #0x80000000
    bx lr
    // signed infinity
.L_0201e7c8:
    mov r0, #0xff000000
    orr r0, r2, r0, lsr #0x1
    bx lr
    // NaN
.L_0201e7d4:
    mvn r0, #0x80000000
    bx lr
    .size _fadd, . - _fadd
