// Soft-float and integer-division runtime, second part: comparisons, float divide, multiply, subtract and conversions,
// and 64-bit integer division. Registers as in rt_soft_float_a.s; 32-bit division is in rt_div32.s.

    .text
    .arm
    .extern data_020c1790
    .extern _fadd_add_magnitudes
    .extern _s32_div_f
    .extern _u32_div_f_nonzero_divisor

// _dgeq: returns 1 if a >= b (doubles a in r1:r0, b in r3:r2), else 0.
// A NaN in either operand gives 0 (unordered) and clears the C flag; +0 and -0 compare
// equal (C set). Non-negative operands compare as unsigned 64-bit values; if either is
// negative the raw bits are compared in reverse order, which is correct for two negatives
// and for mixed signs. The flags are left as the result of the final comparison.
// Not compiled: sets or clears the C flag with `mrs ip, cpsr` / `msr cpsr_f, ip`, which C has no expression for. The
// result is returned in the flags as well as in r0, which no C calling convention provides.
    .global _dgeq
    .type _dgeq, @function
_dgeq:
    mov ip, #0x200000
    cmn ip, r1, lsl #0x1
    bhs .L_0201e858
    cmn ip, r3, lsl #0x1
    bhs .L_0201e86c
    // ordered: compare
.L_0201e7f8:
    orrs ip, r3, r1
    bmi .L_0201e828
    cmp r1, r3
    cmpeq r0, r2
    movhs r0, #0x1
    movlo r0, #0x0
    bx lr
    // unordered (NaN)
.L_0201e814:
    mov r0, #0x0
    mrs ip, cpsr
    bic ip, ip, #0x20000000
    msr cpsr_f, ip
    bx lr
    // at least one negative: equal zeros check, then reversed compare
.L_0201e828:
    orr ip, r0, ip, lsl #0x1
    orrs ip, ip, r2
    moveq r0, #0x1
    mrs ip, cpsr
    orr ip, ip, #0x20000000
    msr cpsr_f, ip
    bxeq lr
    cmp r3, r1
    cmpeq r2, r0
    movhs r0, #0x1
    movlo r0, #0x0
    bx lr
    // first operand has exponent 0x7ff: NaN if mantissa nonzero
.L_0201e858:
    bne .L_0201e814
    cmp r0, #0x0
    bhi .L_0201e814
    cmn ip, r3, lsl #0x1
    blo .L_0201e7f8
    // second operand has exponent 0x7ff: NaN if mantissa nonzero
.L_0201e86c:
    bne .L_0201e814
    cmp r2, #0x0
    bhi .L_0201e814
    b .L_0201e7f8
    .size _dgeq, . - _dgeq

// _dgr: returns 1 if a > b (doubles), else 0. Same structure as _dgeq; unordered gives 0
// with C cleared, and the +0 == -0 case gives 0 with C cleared.
// Not compiled: clears the C flag with `mrs ip, cpsr` / `msr cpsr_f, ip`, which C has no expression for. The result
// is returned in the flags as well as in r0, which no C calling convention provides.
    .global _dgr
    .type _dgr, @function
_dgr:
    mov ip, #0x200000
    cmn ip, r1, lsl #0x1
    bhs .L_0201e8f0
    cmn ip, r3, lsl #0x1
    bhs .L_0201e904
    // ordered: compare
.L_0201e890:
    orrs ip, r3, r1
    bmi .L_0201e8c0
    cmp r1, r3
    cmpeq r0, r2
    movhi r0, #0x1
    movls r0, #0x0
    bx lr
    // unordered (NaN)
.L_0201e8ac:
    mov r0, #0x0
    mrs ip, cpsr
    bic ip, ip, #0x20000000
    msr cpsr_f, ip
    bx lr
    // at least one negative: equal zeros check, then reversed compare
.L_0201e8c0:
    orr ip, r0, ip, lsl #0x1
    orrs ip, ip, r2
    moveq r0, #0x0
    mrs ip, cpsr
    bic ip, ip, #0x20000000
    msr cpsr_f, ip
    bxeq lr
    cmp r3, r1
    cmpeq r2, r0
    movhi r0, #0x1
    movls r0, #0x0
    bx lr
    // first operand has exponent 0x7ff: NaN if mantissa nonzero
.L_0201e8f0:
    bne .L_0201e8ac
    cmp r0, #0x0
    bhi .L_0201e8ac
    cmn ip, r3, lsl #0x1
    blo .L_0201e890
    // second operand has exponent 0x7ff: NaN if mantissa nonzero
.L_0201e904:
    bne .L_0201e8ac
    cmp r2, #0x0
    bhi .L_0201e8ac
    b .L_0201e890
    .size _dgr, . - _dgr

// _dleq: returns 1 if a <= b (doubles), else 0. Same structure as _dgeq.
// Unordered gives 0 with Z cleared and C set; equal zeros give 1 with Z set and C cleared.
// Not compiled: sets or clears the C and Z flags with `mrs ip, cpsr` / `msr cpsr_f, ip`, which C has no expression
// for. The result is returned in the flags as well as in r0, which no C calling convention provides.
    .global _dleq
    .type _dleq, @function
_dleq:
    mov ip, #0x200000
    cmn ip, r1, lsl #0x1
    bhs .L_0201e994
    cmn ip, r3, lsl #0x1
    bhs .L_0201e9a8
    // ordered: compare
.L_0201e928:
    orrs ip, r3, r1
    bmi .L_0201e95c
    cmp r1, r3
    cmpeq r0, r2
    movls r0, #0x1
    movhi r0, #0x0
    bx lr
    // unordered (NaN)
.L_0201e944:
    mov r0, #0x0
    mrs ip, cpsr
    bic ip, ip, #0x40000000
    orr ip, ip, #0x20000000
    msr cpsr_f, ip
    bx lr
    // at least one negative: equal zeros check, then reversed compare
.L_0201e95c:
    orr ip, r0, ip, lsl #0x1
    orrs ip, ip, r2
    moveq r0, #0x1
    bne .L_0201e980
    mrs ip, cpsr
    bic ip, ip, #0x20000000
    orr ip, ip, #0x40000000
    msr cpsr_f, ip
    bxeq lr
    // compare reversed (negative operands)
.L_0201e980:
    cmp r3, r1
    cmpeq r2, r0
    movls r0, #0x1
    movhi r0, #0x0
    bx lr
    // first operand has exponent 0x7ff: NaN if mantissa nonzero
.L_0201e994:
    bne .L_0201e944
    cmp r0, #0x0
    bhi .L_0201e944
    cmn ip, r3, lsl #0x1
    blo .L_0201e928
    // second operand has exponent 0x7ff: NaN if mantissa nonzero
.L_0201e9a8:
    bne .L_0201e944
    cmp r2, #0x0
    bhi .L_0201e944
    b .L_0201e928
    .size _dleq, . - _dleq

// _dls: returns 1 if a < b (doubles), else 0. Same structure as _dgeq.
// Unordered and the +0/-0 case give 0 with C set.
// Not compiled: sets the C flag with `mrs ip, cpsr` / `msr cpsr_f, ip`, which C has no expression for. The result is
// returned in the flags as well as in r0, which no C calling convention provides.
    .global _dls
    .type _dls, @function
_dls:
    mov ip, #0x200000
    cmn ip, r1, lsl #0x1
    bhs .L_0201ea30
    cmn ip, r3, lsl #0x1
    bhs .L_0201ea44
    // ordered: compare
.L_0201e9cc:
    orrs ip, r3, r1
    bmi .L_0201e9fc
    cmp r1, r3
    cmpeq r0, r2
    movlo r0, #0x1
    movhs r0, #0x0
    bx lr
    // unordered (NaN)
.L_0201e9e8:
    mov r0, #0x0
    mrs ip, cpsr
    orr ip, ip, #0x20000000
    msr cpsr_f, ip
    bx lr
    // at least one negative: equal zeros check, then reversed compare
.L_0201e9fc:
    orr ip, r0, ip, lsl #0x1
    orrs ip, ip, r2
    moveq r0, #0x0
    bne .L_0201ea1c
    mrs ip, cpsr
    orr ip, ip, #0x20000000
    msr cpsr_f, ip
    bxeq lr
    // compare reversed (negative operands)
.L_0201ea1c:
    cmp r3, r1
    cmpeq r2, r0
    movlo r0, #0x1
    movhs r0, #0x0
    bx lr
    // first operand has exponent 0x7ff: NaN if mantissa nonzero
.L_0201ea30:
    bne .L_0201e9e8
    cmp r0, #0x0
    bhi .L_0201e9e8
    cmn ip, r3, lsl #0x1
    blo .L_0201e9cc
    // second operand has exponent 0x7ff: NaN if mantissa nonzero
.L_0201ea44:
    bne .L_0201e9e8
    cmp r2, #0x0
    bhi .L_0201e9e8
    b .L_0201e9cc
    .size _dls, . - _dls

// _deq: returns 1 if a == b (doubles), else 0. NaN gives 0 with Z cleared; +0 equals -0;
// otherwise both words must be equal.
// Not compiled: clears the Z flag with `mrs ip, cpsr` / `msr cpsr_f, ip`, which C has no expression for. The result
// is returned in the flags as well as in r0, which no C calling convention provides.
    .global _deq
    .type _deq, @function
_deq:
    mov ip, #0x200000
    cmn ip, r1, lsl #0x1
    bhs .L_0201eabc
    cmn ip, r3, lsl #0x1
    bhs .L_0201ead0
    // ordered: compare
.L_0201ea68:
    orrs ip, r3, r1
    bmi .L_0201ea98
    cmp r1, r3
    cmpeq r0, r2
    moveq r0, #0x1
    movne r0, #0x0
    bx lr
    // unordered (NaN)
.L_0201ea84:
    mov r0, #0x0
    mrs ip, cpsr
    bic ip, ip, #0x40000000
    msr cpsr_f, ip
    bx lr
    // at least one negative: equal zeros check, then reversed compare
.L_0201ea98:
    orr ip, r0, ip, lsl #0x1
    orrs ip, ip, r2
    moveq r0, #0x1
    bxeq lr
    cmp r3, r1
    cmpeq r2, r0
    moveq r0, #0x1
    movne r0, #0x0
    bx lr
    // first operand has exponent 0x7ff: NaN if mantissa nonzero
.L_0201eabc:
    bne .L_0201ea84
    cmp r0, #0x0
    bhi .L_0201ea84
    cmn ip, r3, lsl #0x1
    blo .L_0201ea68
    // second operand has exponent 0x7ff: NaN if mantissa nonzero
.L_0201ead0:
    bne .L_0201ea84
    cmp r2, #0x0
    bhi .L_0201ea84
    b .L_0201ea68
    .size _deq, . - _deq

// _dneq: returns 1 if a != b (doubles), else 0. NaN gives 1 with Z cleared;
// +0 and -0 are equal (0).
// Not compiled: clears the Z flag with `mrs ip, cpsr` / `msr cpsr_f, ip`, which C has no expression for. The result
// is returned in the flags as well as in r0, which no C calling convention provides.
    .global _dneq
    .type _dneq, @function
_dneq:
    mov ip, #0x200000
    cmn ip, r1, lsl #0x1
    bhs .L_0201eb48
    cmn ip, r3, lsl #0x1
    bhs .L_0201eb5c
    // ordered: compare
.L_0201eaf4:
    orrs ip, r3, r1
    bmi .L_0201eb24
    cmp r1, r3
    cmpeq r0, r2
    movne r0, #0x1
    moveq r0, #0x0
    bx lr
    // unordered (NaN)
.L_0201eb10:
    mov r0, #0x1
    mrs ip, cpsr
    bic ip, ip, #0x40000000
    msr cpsr_f, ip
    bx lr
    // at least one negative: equal zeros check, then reversed compare
.L_0201eb24:
    orr ip, r0, ip, lsl #0x1
    orrs ip, ip, r2
    moveq r0, #0x0
    bxeq lr
    cmp r3, r1
    cmpeq r2, r0
    movne r0, #0x1
    moveq r0, #0x0
    bx lr
    // first operand has exponent 0x7ff: NaN if mantissa nonzero
.L_0201eb48:
    bne .L_0201eb10
    cmp r0, #0x0
    bhi .L_0201eb10
    cmn ip, r3, lsl #0x1
    blo .L_0201eaf4
    // second operand has exponent 0x7ff: NaN if mantissa nonzero
.L_0201eb5c:
    bne .L_0201eb10
    cmp r2, #0x0
    bhi .L_0201eb10
    b .L_0201eaf4
    .size _dneq, . - _dneq

// _fgeq: returns 1 if a >= b (floats a in r0, b in r1), else 0; C cleared when unordered.
// A NaN (magnitude above 0xff000000 when shifted left once) in either operand gives 0.
// Otherwise each operand is converted from sign-magnitude to two's complement and the two
// are compared as signed integers, so +0 and -0 compare equal. The flags are left set to
// match the returned condition.
// Not compiled: sets or clears the C flag with `mrs ip, cpsr` / `msr cpsr_f, ip`, which C has no expression for. The
// result is returned in the flags as well as in r0, which no C calling convention provides.
    .global _fgeq
    .type _fgeq, @function
_fgeq:
    mov r3, #0xff000000
    cmp r3, r0, lsl #0x1
    cmphs r3, r1, lsl #0x1
    blo .L_0201ebb4
    // sign-magnitude to two's complement for each operand
    cmp r0, #0x0
    bicmi r0, r0, #0x80000000
    rsbmi r0, r0, #0x0
    cmp r1, #0x0
    bicmi r1, r1, #0x80000000
    rsbmi r1, r1, #0x0
    cmp r0, r1
    movge r0, #0x1
    movlt r0, #0x0
    mrs ip, cpsr
    biclt ip, ip, #0x20000000
    orrge ip, ip, #0x20000000
    msr cpsr_f, ip
    bx lr
    // unordered (NaN) result
.L_0201ebb4:
    mov r0, #0x0
    mrs ip, cpsr
    bic ip, ip, #0x20000000
    msr cpsr_f, ip
    bx lr
    .size _fgeq, . - _fgeq

// _fgr: returns 1 if a > b (floats a in r0, b in r1), else 0; C cleared when unordered.
// A NaN (magnitude above 0xff000000 when shifted left once) in either operand gives 0.
// Otherwise each operand is converted from sign-magnitude to two's complement and the two
// are compared as signed integers, so +0 and -0 compare equal. The flags are left set to
// match the returned condition.
// Not compiled: sets or clears the C flag with `mrs ip, cpsr` / `msr cpsr_f, ip`, which C has no expression for. The
// result is returned in the flags as well as in r0, which no C calling convention provides.
    .global _fgr
    .type _fgr, @function
_fgr:
    mov r3, #0xff000000
    cmp r3, r0, lsl #0x1
    cmphs r3, r1, lsl #0x1
    blo .L_0201ec10
    // sign-magnitude to two's complement for each operand
    cmp r0, #0x0
    bicmi r0, r0, #0x80000000
    rsbmi r0, r0, #0x0
    cmp r1, #0x0
    bicmi r1, r1, #0x80000000
    rsbmi r1, r1, #0x0
    cmp r0, r1
    movgt r0, #0x1
    movle r0, #0x0
    mrs ip, cpsr
    bicle ip, ip, #0x20000000
    orrgt ip, ip, #0x20000000
    msr cpsr_f, ip
    bx lr
    // unordered (NaN) result
.L_0201ec10:
    mov r0, #0x0
    mrs ip, cpsr
    bic ip, ip, #0x20000000
    msr cpsr_f, ip
    bx lr
    .size _fgr, . - _fgr

// _fleq: returns 1 if a <= b (floats a in r0, b in r1), else 0; unordered: C set, Z cleared.
// A NaN (magnitude above 0xff000000 when shifted left once) in either operand gives 0.
// Otherwise each operand is converted from sign-magnitude to two's complement and the two
// are compared as signed integers, so +0 and -0 compare equal. The flags are left set to
// match the returned condition.
// Not compiled: sets or clears the C and Z flags with `mrs ip, cpsr` / `msr cpsr_f, ip`, which C has no expression
// for. The result is returned in the flags as well as in r0, which no C calling convention provides.
    .global _fleq
    .type _fleq, @function
_fleq:
    mov r3, #0xff000000
    cmp r3, r0, lsl #0x1
    cmphs r3, r1, lsl #0x1
    blo .L_0201ec74
    // sign-magnitude to two's complement for each operand
    cmp r0, #0x0
    bicmi r0, r0, #0x80000000
    rsbmi r0, r0, #0x0
    cmp r1, #0x0
    bicmi r1, r1, #0x80000000
    rsbmi r1, r1, #0x0
    cmp r0, r1
    movle r0, #0x1
    movgt r0, #0x0
    mrs ip, cpsr
    orrgt ip, ip, #0x20000000
    bicgt ip, ip, #0x40000000
    bicle ip, ip, #0x20000000
    orrle ip, ip, #0x40000000
    msr cpsr_f, ip
    bx lr
    // unordered (NaN) result
.L_0201ec74:
    mov r0, #0x0
    mrs ip, cpsr
    bic ip, ip, #0x40000000
    orr ip, ip, #0x20000000
    msr cpsr_f, ip
    bx lr
    .size _fleq, . - _fleq

// _fls: returns 1 if a < b (floats a in r0, b in r1), else 0; unordered: C set.
// A NaN (magnitude above 0xff000000 when shifted left once) in either operand gives 0.
// Otherwise each operand is converted from sign-magnitude to two's complement and the two
// are compared as signed integers, so +0 and -0 compare equal. The flags are left set to
// match the returned condition.
// Not compiled: sets or clears the C flag with `mrs ip, cpsr` / `msr cpsr_f, ip`, which C has no expression for. The
// result is returned in the flags as well as in r0, which no C calling convention provides.
    .global _fls
    .type _fls, @function
_fls:
    mov r3, #0xff000000
    cmp r3, r0, lsl #0x1
    cmphs r3, r1, lsl #0x1
    blo .L_0201ecd4
    // sign-magnitude to two's complement for each operand
    cmp r0, #0x0
    bicmi r0, r0, #0x80000000
    rsbmi r0, r0, #0x0
    cmp r1, #0x0
    bicmi r1, r1, #0x80000000
    rsbmi r1, r1, #0x0
    cmp r0, r1
    movlt r0, #0x1
    movge r0, #0x0
    mrs ip, cpsr
    orrge ip, ip, #0x20000000
    biclt ip, ip, #0x20000000
    msr cpsr_f, ip
    bx lr
    // unordered (NaN) result
.L_0201ecd4:
    mov r0, #0x0
    mrs ip, cpsr
    orr ip, ip, #0x20000000
    msr cpsr_f, ip
    bx lr
    .size _fls, . - _fls

// _feq: returns 1 if a == b (floats), else 0. NaN -> 0 with Z cleared. Two zeros of either
// sign are equal (Z set); otherwise the raw bit patterns are compared.
// Not compiled: sets or clears the Z flag with `mrs ip, cpsr` / `msr cpsr_f, ip`, which C has no expression for. The
// result is returned in the flags as well as in r0, which no C calling convention provides.
    .global _feq
    .type _feq, @function
_feq:
    mov r3, #0xff000000
    cmp r3, r0, lsl #0x1
    blo .L_0201ed3c
    cmp r3, r1, lsl #0x1
    blo .L_0201ed3c
    // both zero (ignoring sign)?
    orr r3, r0, r1
    movs r3, r3, lsl #0x1
    moveq r0, #0x1
    bne .L_0201ed1c
    mrs ip, cpsr
    orr ip, ip, #0x40000000
    msr cpsr_f, ip
    bx lr
    // not both zero: compare raw bits
.L_0201ed1c:
    cmp r0, r1
    moveq r0, #0x1
    movne r0, #0x0
    mrs ip, cpsr
    orreq ip, ip, #0x40000000
    bicne ip, ip, #0x40000000
    msr cpsr_f, ip
    bx lr
    // unordered (NaN) result
.L_0201ed3c:
    mov r0, #0x0
    mrs ip, cpsr
    bic ip, ip, #0x40000000
    msr cpsr_f, ip
    bx lr
    .size _feq, . - _feq

// _fneq: returns 1 if a != b (floats), else 0. NaN -> 1 with Z cleared. Two zeros of either
// sign are equal (returns 0); otherwise the raw bit patterns are compared.
// Not compiled: sets or clears the Z flag with `mrs ip, cpsr` / `msr cpsr_f, ip`, which C has no expression for. The
// result is returned in the flags as well as in r0, which no C calling convention provides.
    .global _fneq
    .type _fneq, @function
_fneq:
    mov r3, #0xff000000
    cmp r3, r0, lsl #0x1
    blo .L_0201eda4
    cmp r3, r1, lsl #0x1
    blo .L_0201eda4
    // both zero (ignoring sign)?
    orr r3, r0, r1
    movs r3, r3, lsl #0x1
    moveq r0, #0x0
    bne .L_0201ed84
    mrs ip, cpsr
    orr ip, ip, #0x40000000
    msr cpsr_f, ip
    bx lr
    // not both zero: compare raw bits
.L_0201ed84:
    cmp r0, r1
    movne r0, #0x1
    moveq r0, #0x0
    mrs ip, cpsr
    bicne ip, ip, #0x40000000
    orreq ip, ip, #0x40000000
    msr cpsr_f, ip
    bx lr
    // unordered (NaN): not equal
.L_0201eda4:
    mov r0, #0x1
    mrs ip, cpsr
    bic ip, ip, #0x40000000
    msr cpsr_f, ip
    bx lr
    .size _fneq, . - _fneq

// func_0201edb8: reverse-operand entry for _fdiv: swaps the two float operands with three
// exclusive-ors each and falls through into _fdiv, which follows directly. Nothing in
// the program calls it, so the link keeps it with a force_active entry.
// Not compiled: has no return. After swapping the operands it runs on into _fdiv, which is placed directly after it.
// A compiled function always ends in a return or a branch: `return _fdiv(b, a);` moves the operands through a spare
// register and ends in a tail call (`ldr ip, =_fdiv; bx ip`).
    .global func_0201edb8
    .type func_0201edb8, @function
func_0201edb8:
    eor r0, r0, r1
    eor r1, r0, r1
    eor r0, r0, r1
    .size func_0201edb8, . - func_0201edb8

// Single-precision divide/convert/multiply/subtract and the 64-bit integer dividers.
//
// Notes:
//  - A few routines branch into the middle of a neighbouring routine (_fsub into _fadd+0xc,
//    func_0201f768 into _ll_sdiv+0x10, _ll_udiv into _ull_mod+0x8, and _ull_mod into the
//    64-bit divide inside _ll_sdiv and into _u32_div_f past its zero test).
//  - func_0201f768 and _ll_udiv are short entry stubs: they set a mode flag in r4 and branch
//    into the bodies of _ll_sdiv and _ull_mod.
//  - _fdiv carries a 256-byte lookup table (initial reciprocal estimates) in the
//    middle of the code, read with a pc-relative address.

// _fdiv: single-precision divide, r0 = a / b (a in r0, b in r1), round to nearest even.
// Result sign is a^b. Normal case: both mantissas get the implicit bit; if a's mantissa is
// smaller than b's it is doubled and the exponent drops by one. The quotient is formed from a
// reciprocal of b: an initial estimate comes from a 256-entry byte table indexed by the top
// bits of b's mantissa, then refined with a few multiply steps, and finally multiplied by a's
// mantissa (umull). Exponent = ea - eb + bias; underflow goes to the denormal path, overflow to
// infinity. When the low bits of the product are in the ambiguous range, the remainder is
// recomputed exactly to decide the last rounding bit.
// Special cases: NaN operand, 0/0 and inf/inf return the quiet NaN 0x7fffffff; x/0 and
// inf/finite return a signed infinity; 0/finite and finite/inf return a signed zero. Denormal
// operands are normalised with clz first.
// Not compiled: keeps its 256-byte reciprocal table inside its own code and addresses it with `sub r0, pc, #0x94` (pc
// read as data), and normalises denormal operands with `clz`, which this compiler never emits: it has no clz
// intrinsic, and `__builtin_clz` and `__clz` compile as calls to an external function. func_0201edb8 runs into its
// first instruction.
    .global _fdiv
    .type _fdiv, @function
_fdiv:
    stmdb sp!, {lr}
    mov ip, #0xff
    ands r3, ip, r0, lsr #0x17
    cmpne r3, #0xff
    beq .L_0201ef98
    ands ip, ip, r1, lsr #0x17
    cmpne ip, #0xff
    beq .L_0201efd4
    orr r1, r1, #0x800000
    orr r0, r0, #0x800000
    bic r2, r0, #0xff000000
    bic lr, r1, #0xff000000
    // both operands are now normalised mantissas (a in r2, b in lr) with exponents in r3 / ip
.L_0201edf4:
    cmp r2, lr
    movlo r2, r2, lsl #0x1
    sublo r3, r3, #0x1
    teq r0, r1
    sub r0, pc, #0x94
    ldrb r1, [r0, lr, lsr #0xf]
    rsb lr, lr, #0x0
    mov r0, lr, asr #0x1
    mul r0, r1, r0
    add r0, r0, #0x80000000
    mov r0, r0, lsr #0x6
    mul r0, r1, r0
    mov r0, r0, lsr #0xe
    mul r1, lr, r0
    sub ip, r3, ip
    mov r1, r1, lsr #0xc
    mul r1, r0, r1
    mov r0, r0, lsl #0xe
    add r0, r0, r1, lsr #0xf
    umull r1, r0, r2, r0
    mov r3, r0
    orrmi r0, r0, #0x80000000
    adds ip, ip, #0x7e
    bmi .L_0201f09c
    cmp ip, #0xfe
    bge .L_0201f150
    add r0, r0, ip, lsl #0x17
    mov ip, r1, lsr #0x1c
    cmp ip, #0x7
    beq .L_0201ef78
    add r0, r0, r1, lsr #0x1f
    ldmia sp!, {lr}
    bx lr
    // reciprocal-estimate table (256 bytes), addressed pc-relative above
    .global ReciprocalEstimates
ReciprocalEstimates:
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
    // near-tie: check the exact remainder to decide whether to round up
.L_0201ef78:
    mov r1, r3, lsl #0x1
    add r1, r1, #0x1
    rsb lr, lr, #0x0
    mul r1, lr, r1
    cmp r1, r2, lsl #0x18
    addmi r0, r0, #0x1
    ldmia sp!, {lr}
    bx lr
    // a has exponent 0 or 255
.L_0201ef98:
    eor lr, r0, r1
    and lr, lr, #0x80000000
    cmp r3, #0x0
    beq .L_0201eff0
    movs r0, r0, lsl #0x9
    bne .L_0201f138
    mov ip, r1, lsr #0x17
    mov r1, r1, lsl #0x9
    ands ip, ip, #0xff
    beq .L_0201f128
    cmp ip, #0xff
    blt .L_0201f128
    cmp r1, #0x0
    beq .L_0201f144
    b .L_0201f120
    // a is normal, b has exponent 0 or 255
.L_0201efd4:
    eor lr, r0, r1
    and lr, lr, #0x80000000
    cmp ip, #0x0
    beq .L_0201f054
.L_0201efe4:
    movs r1, r1, lsl #0x9
    bne .L_0201f120
    b .L_0201f170
    // a has exponent 0: zero or denormal
.L_0201eff0:
    movs r2, r0, lsl #0x9
    beq .L_0201f024
    clz r3, r2
    movs r2, r2, lsl r3
    rsb r3, r3, #0x0
    mov r2, r2, lsr #0x8
    ands ip, ip, r1, lsr #0x17
    beq .L_0201f07c
    cmp ip, #0xff
    beq .L_0201efe4
    orr r1, r1, #0x800000
    bic lr, r1, #0xff000000
    b .L_0201edf4
    // a is zero: result is zero unless b is zero or NaN
.L_0201f024:
    mov ip, r1, lsr #0x17
    mov r1, r1, lsl #0x9
    ands ip, ip, #0xff
    beq .L_0201f048
    cmp ip, #0xff
    blt .L_0201f170
    cmp r1, #0x0
    beq .L_0201f170
    b .L_0201f120
.L_0201f048:
    cmp r1, #0x0
    beq .L_0201f144
    b .L_0201f170
    // b is zero or denormal: zero gives infinity, else normalise b
.L_0201f054:
    movs ip, r1, lsl #0x9
    beq .L_0201f128
    mov lr, ip
    clz ip, lr
    movs lr, lr, lsl ip
    rsb ip, ip, #0x0
    mov lr, lr, lsr #0x8
    orr r0, r0, #0x800000
    bic r2, r0, #0xff000000
    b .L_0201edf4
    // a already normalised, b is zero or denormal
.L_0201f07c:
    movs ip, r1, lsl #0x9
    beq .L_0201f128
    mov lr, ip
    clz ip, lr
    movs lr, lr, lsl ip
    rsb ip, ip, #0x0
    mov lr, lr, lsr #0x8
    b .L_0201edf4
    // exponent below range: build a denormal (or zero) result; the shifted quotient is
    // corrected and rounded (nearest, ties to even) with exact remainder checks
.L_0201f09c:
    and r0, r0, #0x80000000
    cmn ip, #0x18
    beq .L_0201f110
    bmi .L_0201f168
    add r1, ip, #0x17
    mov r2, r2, lsl r1
    rsb ip, ip, #0x0
    mov r3, r3, lsr ip
    orr r0, r0, r3
    rsb lr, lr, #0x0
    mul r1, lr, r3
    cmp r1, r2
    ldmeqia sp!, {lr}
    bxeq lr
    add r1, r1, lr
    cmp r1, r2
    beq .L_0201f104
    addmi r0, r0, #0x1
    subpl r1, r1, lr
    add r1, lr, r1, lsl #0x1
    cmp r1, r2, lsl #0x1
    and r3, r0, #0x1
    addmi r0, r0, #0x1
    addeq r0, r0, r3
    ldmia sp!, {lr}
    bx lr
    // quotient was one too low and is exact after the increment
.L_0201f104:
    add r0, r0, #0x1
    ldmia sp!, {lr}
    bx lr
    // exponent -24: rounds up to the smallest denormal unless the mantissas are equal
    // (an exact half, which rounds to the even zero)
.L_0201f110:
    cmn r2, lr
    addne r0, r0, #0x1
    ldmia sp!, {lr}
    bx lr
    // NaN
.L_0201f120:
    mov r0, r1
    b .L_0201f138
    // return signed infinity
.L_0201f128:
    mov r0, #0xff000000
    orr r0, lr, r0, lsr #0x1
    ldmia sp!, {lr}
    bx lr
    // return quiet NaN
.L_0201f138:
    mvn r0, #0x80000000
    ldmia sp!, {lr}
    bx lr
.L_0201f144:
    mvn r0, #0x80000000
    ldmia sp!, {lr}
    bx lr
    // exponent overflow: return signed infinity
.L_0201f150:
    tst r0, #0x80000000
    mov r0, #0xff000000
    movne r0, r0, asr #0x1
    moveq r0, r0, lsr #0x1
    ldmia sp!, {lr}
    bx lr
    // result underflows to zero keeping only the sign
.L_0201f168:
    ldmia sp!, {lr}
    bx lr
    // return signed zero (sign in lr)
.L_0201f170:
    mov r0, lr
    ldmia sp!, {lr}
    bx lr
    .size _fdiv, . - _fdiv

// _f2d: widen a float (r0) to a double (r1:r0).
// Normal numbers: rebias the exponent (+0x380) and shift the 23-bit mantissa into the 52-bit
// field. Zero maps to signed zero; a float denormal is normalised with clz so it becomes a
// normal double; infinity becomes the double infinity; any NaN becomes 0x7fffffff_ffffffff.
// Not compiled: normalises a denormal with `clz`, which this compiler never emits: it has no clz intrinsic, and
// `__builtin_clz` and `__clz` compile as calls to an external function.
    .global _f2d
    .type _f2d, @function
_f2d:
    and r2, r0, #0x80000000
    mov ip, r0, lsr #0x17
    mov r3, r0, lsl #0x9
    ands ip, ip, #0xff
    beq .L_0201f1ac
    cmp ip, #0xff
    beq .L_0201f1d8
    // assemble sign | exponent | mantissa
.L_0201f198:
    add ip, ip, #0x380
    mov r0, r3, lsl #0x14
    orr r1, r2, r3, lsr #0xc
    orr r1, r1, ip, lsl #0x14
    bx lr
    // exponent 0: zero or denormal
.L_0201f1ac:
    cmp r3, #0x0
    bne .L_0201f1c0
    mov r1, r2
    mov r0, #0x0
    bx lr
.L_0201f1c0:
    mov r3, r3, lsr #0x1
    clz ip, r3
    movs r3, r3, lsl ip
    rsb ip, ip, #0x1
    add r3, r3, r3
    b .L_0201f198
    // exponent 255: infinity or NaN
.L_0201f1d8:
    cmp r3, #0x0
    bhi .L_0201f1f0
    ldr r1, _f2d_pool_0
    orr r1, r1, r2
    mov r0, #0x0
    bx lr
.L_0201f1f0:
    mvn r0, #0x0
    bic r1, r0, #0x80000000
    bx lr
_f2d_pool_0:
    .word 0x7ff00000
    .size _f2d, . - _f2d

// _ffix: float (r0) to signed int, truncating toward zero.
// The shift is 0x9e minus the biased exponent; if it is not positive (|a| >= 2^31, infinity,
// NaN) the result saturates to 0x7fffffff for a non-negative input or 0x80000000 for a negative
// one. Otherwise the mantissa with its implicit bit is shifted right and negated if a < 0.
// Not compiled: `subs r2, r2, r1, lsr #0x17` is followed by `ble`, a signed test of the subtract's own flags. In this
// build's compiled code and in every form tried, a 32-bit flag-setting subtract is tested only with eq, ne, mi or pl
// (or feeds the carry of a 64-bit subtract): the compiler folds a compare with zero into the subtract for those tests
// only. Written in C, `s = 0x9e - (m >> 23); if (s <= 0)` compiles to `lsr; rsb; cmp rN, #0`, `if (s < 0)` to `rsbs`
// with mi, and `if (0x9e <= (m >> 23))` to `cmp` plus a separate `rsb`.
    .global _ffix
    .type _ffix, @function
_ffix:
    bic r1, r0, #0x80000000
    mov r2, #0x9e
    subs r2, r2, r1, lsr #0x17
    ble .L_0201f228
    mov r1, r1, lsl #0x8
    orr r1, r1, #0x80000000
    cmp r0, #0x0
    mov r0, r1, lsr r2
    rsbmi r0, r0, #0x0
    bx lr
    // out of range: saturate
.L_0201f228:
    mvn r0, r0, asr #0x1f
    add r0, r0, #0x80000000
    bx lr
    .size _ffix, . - _ffix

// _ffixu: float (r0) to unsigned int, truncating.
// Negative inputs give 0, except NaN which gives 0xffffffff. Non-negative inputs too large for
// 32 bits (including infinity and NaN) give 0xffffffff; otherwise the mantissa with its
// implicit bit is shifted right by (0x9e - exponent).
// Not compiled: `subs r1, r1, r0, lsr #0x17` is followed by `blt`, a signed test of the subtract's own flags. In this
// build's compiled code and in every form tried, a 32-bit flag-setting subtract is tested only with eq, ne, mi or pl
// (or feeds the carry of a 64-bit subtract): the compiler folds a compare with zero into the subtract for those tests
// only. Written in C, `s = 0x9e - (a >> 23); if (s < 0)` compiles to `rsbs` with mi, `if (s <= 0)` to
// `rsb; cmp rN, #0`, and `if (0x9e < (a >> 23))` to `cmp` plus a separate `rsb`.
    .global _ffixu
    .type _ffixu, @function
_ffixu:
    tst r0, #0x80000000
    bne .L_0201f258
    mov r1, #0x9e
    subs r1, r1, r0, lsr #0x17
    blt .L_0201f26c
    mov r2, r0, lsl #0x8
    orr r0, r2, #0x80000000
    mov r0, r0, lsr r1
    bx lr
    // negative input: 0, or all ones for NaN
.L_0201f258:
    mov r2, #0xff000000
    cmp r2, r0, lsl #0x1
    movhs r0, #0x0
    mvnlo r0, #0x0
    bx lr
    // too large: saturate to 0xffffffff
.L_0201f26c:
    mvn r0, #0x0
    bx lr
    .size _ffixu, . - _ffixu

// _fflt: signed int (r0) to float, round to nearest even.
// Takes the magnitude (remembering the sign), returns 0 for 0, normalises with clz, sets the
// exponent to 0x9e - clz, packs sign | exponent | top 23 mantissa bits, and uses the 8 bits
// shifted out below the mantissa to round: exact or below half truncates, above half rounds up,
// exactly half rounds to even.
// Not compiled: normalises with `clz`, which this compiler never emits: it has no clz intrinsic, and `__builtin_clz`
// and `__clz` compile as calls to an external function.
    .global _fflt
    .type _fflt, @function
_fflt:
    ands r2, r0, #0x80000000
    rsbmi r0, r0, #0x0
    cmp r0, #0x0
    bxeq lr
    clz r3, r0
    movs r0, r0, lsl r3
    rsb r3, r3, #0x9e
    ands r1, r0, #0xff
    add r0, r0, r0
    orr r0, r2, r0, lsr #0x9
    orr r0, r0, r3, lsl #0x17
    bxeq lr
    tst r1, #0x80
    bxeq lr
    ands r3, r1, #0x7f
    andeqs r3, r0, #0x1
    addne r0, r0, #0x1
    bx lr
    .size _fflt, . - _fflt

// _ffltu: unsigned int (r0) to float, round to nearest even.
// Same as _fflt without the sign handling; a value with bit 31 set needs no normalisation.
// Not compiled: normalises with `clz`, which this compiler never emits: it has no clz intrinsic, and `__builtin_clz`
// and `__clz` compile as calls to an external function.
    .global _ffltu
    .type _ffltu, @function
_ffltu:
    cmp r0, #0x0
    bxeq lr
    mov r3, #0x9e
    bmi .L_0201f2d8
    clz ip, r0
    movs r0, r0, lsl ip
    sub r3, r3, ip
    // pack exponent and mantissa, then round using the low 8 bits
.L_0201f2d8:
    ands r2, r0, #0xff
    add r0, r0, r0
    mov r0, r0, lsr #0x9
    orr r0, r0, r3, lsl #0x17
    bxeq lr
    tst r2, #0x80
    bxeq lr
    ands r1, r2, #0x7f
    andeqs r1, r0, #0x1
    addne r0, r0, #0x1
    bx lr
    .size _ffltu, . - _ffltu

// _fmul: single-precision multiply, r0 = a * b, round to nearest even.
// Sign is a^b. Both mantissas are left-aligned with the implicit bit at bit 31 and multiplied
// with umull; if the product's top bit is clear it is doubled and the exponent reduced. The
// exponent is ea + eb - 0x7f (less one when doubled); packing then adds the implicit bit into
// the exponent field. Too large gives a signed infinity; too small goes to a denormal
// path (shift right with a sticky bit, round to even) or to signed zero. Rounding uses the 8
// bits below the mantissa plus a sticky bit from the low product word.
// Special cases: NaN operand or 0 * inf return 0x7fffffff; inf * finite gives signed infinity;
// zero * finite gives signed zero; denormal inputs are normalised with clz.
// Not compiled: normalises denormal operands with `clz`, which this compiler never emits: it has no clz intrinsic,
// and `__builtin_clz` and `__clz` compile as calls to an external function.
    .global _fmul
    .type _fmul, @function
_fmul:
    eor r2, r0, r1
    and r2, r2, #0x80000000
    mov ip, #0xff
    ands r3, ip, r0, lsr #0x17
    mov r0, r0, lsl #0x8
    cmpne r3, #0xff
    beq .L_0201f380
    orr r0, r0, #0x80000000
    ands ip, ip, r1, lsr #0x17
    mov r1, r1, lsl #0x8
    cmpne ip, #0xff
    beq .L_0201f3c0
    orr r1, r1, #0x80000000
    // operands normalised: a in r0, b in r1 (bit 31 set), exponents in r3 / ip
.L_0201f338:
    add ip, r3, ip
    umull r1, r3, r0, r1
    movs r0, r3
    addpl r0, r0, r0
    subpl ip, ip, #0x1
    subs ip, ip, #0x7f
    bmi .L_0201f44c
    cmp ip, #0xfe
    bge .L_0201f4b8
    ands r3, r0, #0xff
    orr r0, r2, r0, lsr #0x8
    add r0, r0, ip, lsl #0x17
    tst r3, #0x80
    bxeq lr
    orrs r1, r1, r3, lsl #0x19
    andeqs r3, r0, #0x1
    addne r0, r0, #0x1
    bx lr
    // a has exponent 0 or 255
.L_0201f380:
    cmp r3, #0x0
    beq .L_0201f3d4
    movs r0, r0, lsl #0x1
    bne .L_0201f4a8
    mov ip, r1, lsr #0x17
    mov r1, r1, lsl #0x9
    ands ip, ip, #0xff
    beq .L_0201f3b4
    cmp ip, #0xff
    blt .L_0201f49c
    cmp r1, #0x0
    beq .L_0201f49c
    b .L_0201f4a8
.L_0201f3b4:
    cmp r1, #0x0
    beq .L_0201f4b0
    b .L_0201f49c
    // b has exponent 0 or 255
.L_0201f3c0:
    cmp ip, #0x0
    beq .L_0201f430
.L_0201f3c8:
    movs r1, r1, lsl #0x1
    bne .L_0201f4a8
    b .L_0201f49c
    // a is zero or denormal
.L_0201f3d4:
    movs r0, r0, lsl #0x1
    beq .L_0201f40c
    mov r0, r0, lsr #0x1
    clz r3, r0
    movs r0, r0, lsl r3
    rsb r3, r3, #0x1
    mov ip, r1, lsr #0x17
    mov r1, r1, lsl #0x8
    ands ip, ip, #0xff
    beq .L_0201f430
    cmp ip, #0xff
    beq .L_0201f3c8
    orr r1, r1, #0x80000000
    b .L_0201f338
    // a is zero: result is zero unless b is infinity/NaN
.L_0201f40c:
    mov ip, r1, lsr #0x17
    mov r1, r1, lsl #0x9
    ands ip, ip, #0xff
    beq .L_0201f4dc
    cmp ip, #0xff
    blt .L_0201f4dc
    cmp r1, #0x0
    beq .L_0201f4b0
    b .L_0201f4a8
    // b is zero or denormal
.L_0201f430:
    movs r1, r1, lsl #0x1
    beq .L_0201f4dc
    mov r1, r1, lsr #0x1
    clz ip, r1
    movs r1, r1, lsl ip
    rsb ip, ip, #0x1
    b .L_0201f338
    // exponent underflow: denormal / zero result
.L_0201f44c:
    cmn ip, #0x18
    beq .L_0201f494
    bmi .L_0201f4d4
    cmp r1, #0x0
    orrne r0, r0, #0x1
    mov r3, r0
    mov r0, r0, lsr #0x8
    rsb ip, ip, #0x0
    orr r0, r2, r0, lsr ip
    rsb ip, ip, #0x18
    movs r1, r3, lsl ip
    bxeq lr
    tst r1, #0x80000000
    bxeq lr
    movs r1, r1, lsl #0x1
    andeqs r1, r0, #0x1
    addne r0, r0, #0x1
    bx lr
    // exponent -24: the top bit is the round bit; rounds up to the smallest denormal if any
    // other bit of the high product word is set (the low word is not consulted)
.L_0201f494:
    mov r0, r0, lsl #0x1
    b .L_0201f4c4
    // return signed infinity
.L_0201f49c:
    mov r0, #0xff000000
    orr r0, r2, r0, lsr #0x1
    bx lr
    // return quiet NaN
.L_0201f4a8:
    mvn r0, #0x80000000
    bx lr
.L_0201f4b0:
    mvn r0, #0x80000000
    bx lr
    // overflow: signed infinity
.L_0201f4b8:
    mov r0, #0xff000000
    orr r0, r2, r0, lsr #0x1
    bx lr
.L_0201f4c4:
    movs r1, r0
    mov r0, r2
    addne r0, r0, #0x1
    bx lr
.L_0201f4d4:
    mov r0, r2
    bx lr
    // return signed zero
.L_0201f4dc:
    mov r0, r2
    bx lr
    .size _fmul, . - _fmul

// func_0201f4e4: reverse-operand entry for _fsub: swaps r0 and r1 with three exclusive-ors
// and falls through into _fsub, which follows directly. Nothing in the program calls it, so
// the link keeps it with a force_active entry.
// Not compiled: has no return. After swapping the operands it runs on into _fsub, which is placed directly after it.
// A compiled function always ends in a return or a branch: `return _fsub(b, a);` moves the operands through a spare
// register and ends in a tail call (`ldr ip, =_fsub; bx ip`).
    .global func_0201f4e4
    .type func_0201f4e4, @function
func_0201f4e4:
    eor r0, r0, r1
    eor r1, r0, r1
    eor r0, r0, r1
    .size func_0201f4e4, . - func_0201f4e4

// _fsub: single-precision subtract, r0 = a - b.
// If the signs differ the operation is really an addition of magnitudes: b's sign is flipped
// and control goes to the add routine (_fadd_add_magnitudes). With equal signs the
// operands are ordered so |a| >= |b| (swapping and flipping the result sign if needed), b's
// mantissa is shifted right by the exponent difference keeping a sticky bit, the mantissas are
// subtracted, and the result is renormalised with clz (exact cancellation returns +0) and
// rounded to nearest even. Denormals, infinities and NaNs are handled in the tail blocks:
// inf - inf and NaN operands give 0x7fffffff, otherwise the infinity or the other operand is
// returned.
// Not compiled: part of one hand-written object with _fadd. Its `bmi` branches into the
// middle of _fadd (_fadd+0xc), _fadd branches into this routine at _fsub+0xc, and func_0201f4e4 runs into its first
// instruction; a C function can neither branch into another function's body nor be entered anywhere but at its start.
// It also normalises with `clz`, which this compiler never emits: it has no clz intrinsic, and `__builtin_clz` and
// `__clz` compile as calls to an external function.
    .global _fsub
    .type _fsub, @function
_fsub:
    eors r2, r0, r1
    eormi r1, r1, #0x80000000
    bmi _fadd_add_magnitudes
    .global _fsub_subtract_magnitudes
_fsub_subtract_magnitudes:
    subs ip, r0, r1
    eorlo ip, ip, #0x80000000
    sublo r0, r0, ip
    addlo r1, r1, ip
    mov r2, #0x80000000
    mov r3, r0, lsr #0x17
    orr r0, r2, r0, lsl #0x8
    ands ip, r3, #0xff
    cmpne ip, #0xff
    beq .L_0201f618
    mov ip, r1, lsr #0x17
    orr r1, r2, r1, lsl #0x8
    ands r2, ip, #0xff
    beq .L_0201f658
    // exponents in r3 (a) / ip (b), mantissas left-aligned in r0 / r1
.L_0201f534:
    subs ip, r3, ip
    beq .L_0201f57c
    rsb r2, ip, #0x20
    movs r2, r1, lsl r2
    mov r1, r1, lsr ip
    orrne r1, r1, #0x1
    subs r0, r0, r1
    bpl .L_0201f5c0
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
    // equal exponents: subtract directly
.L_0201f57c:
    subs r0, r0, r1
    beq .L_0201f724
    mov r2, r3, lsl #0x17
    and r2, r2, #0x80000000
    bic r3, r3, #0x100
    clz ip, r0
    movs r0, r0, lsl ip
    sub r3, r3, ip
    cmp r3, #0x0
    bgt .L_0201f5b0
    rsb r3, r3, #0x9
    orr r0, r2, r0, lsr r3
    bx lr
.L_0201f5b0:
    add r0, r0, r0
    orr r0, r2, r0, lsr #0x9
    orr r0, r0, r3, lsl #0x17
    bx lr
    // different exponents, top bit cleared by the subtraction: renormalise with clz; an
    // exponent <= 0 gives an unrounded denormal, otherwise pack and round to nearest even
.L_0201f5c0:
    mov r2, r3, lsl #0x17
    and r2, r2, #0x80000000
    bic r3, r3, #0x100
    clz ip, r0
    movs r0, r0, lsl ip
    sub r3, r3, ip
    cmp r3, #0x0
    bgt .L_0201f5ec
    rsb r3, r3, #0x9
    orr r0, r2, r0, lsr r3
    bx lr
.L_0201f5ec:
    ands r1, r0, #0xff
    add r0, r0, r0
    orr r0, r2, r0, lsr #0x9
    orr r0, r0, r3, lsl #0x17
    bxeq lr
    tst r1, #0x80
    bxeq lr
    ands r1, r1, #0x7f
    andeqs r1, r0, #0x1
    addne r0, r0, #0x1
    bx lr
    // a has exponent 0 or 255
.L_0201f618:
    cmp r3, #0x100
    movge r2, #0x80000000
    movlt r2, #0x0
    ands r3, r3, #0xff
    beq .L_0201f680
    movs r0, r0, lsl #0x1
    bne .L_0201f758
    mov ip, r1, lsr #0x17
    mov r1, r1, lsl #0x9
    ands ip, ip, #0xff
    beq .L_0201f74c
    cmp ip, #0xff
    blt .L_0201f74c
    cmp r1, #0x0
    beq .L_0201f760
    b .L_0201f758
    // b has exponent 0 or 255
.L_0201f658:
    cmp ip, #0x100
    movge r2, #0x80000000
    movlt r2, #0x0
    and r3, r3, #0xff
    ands ip, ip, #0xff
    beq .L_0201f6e8
.L_0201f670:
    eor r2, r2, #0x80000000
    movs r1, r1, lsl #0x1
    bne .L_0201f758
    b .L_0201f74c
    // a is zero or denormal
.L_0201f680:
    movs r0, r0, lsl #0x1
    beq .L_0201f6b8
    mov r0, r0, lsr #0x1
    mov r3, #0x1
    mov ip, r1, lsr #0x17
    mov r1, r1, lsl #0x8
    ands ip, ip, #0xff
    beq .L_0201f6e8
    cmp ip, #0xff
    beq .L_0201f670
    orr r1, r1, #0x80000000
    orr r3, r3, r2, lsr #0x17
    orr ip, ip, r2, lsr #0x17
    b .L_0201f534
    // a is zero: a zero b gives +0, a finite nonzero b is returned
.L_0201f6b8:
    mov r3, r1, lsr #0x17
    mov r0, r1, lsl #0x9
    ands r2, r3, #0xff
    beq .L_0201f6dc
    cmp r2, #0xff
    blt .L_0201f704
    cmp r0, #0x0
    bne .L_0201f744
    b .L_0201f74c
.L_0201f6dc:
    cmp r0, #0x0
    beq .L_0201f724
    b .L_0201f704
    // b is zero or denormal
.L_0201f6e8:
    movs r1, r1, lsl #0x1
    beq .L_0201f70c
    mov r1, r1, lsr #0x1
    mov ip, #0x1
    orr ip, ip, r2, lsr #0x17
    orr r3, r3, r2, lsr #0x17
    b .L_0201f534
.L_0201f704:
    mov r0, r1
    bx lr
    // b is zero: result is a, repacked (exponent 0 if a was denormal)
.L_0201f70c:
    cmp r0, #0x0
    subges r3, r3, #0x1
    add r0, r0, r0
    orr r0, r2, r0, lsr #0x9
    orr r0, r0, r3, lsl #0x17
    bx lr
    // return +0
.L_0201f724:
    mov r0, #0x0
    bx lr
    // unreachable repack sequence (no label leads here)
    cmp r0, #0x0
    subges r3, r3, #0x1
    add r0, r0, r0
    mov r0, r0, lsr #0x9
    orr r0, r0, r3, lsl #0x17
    bx lr
    // return quiet NaN
.L_0201f744:
    mvn r0, #0x80000000
    bx lr
    // return signed infinity
.L_0201f74c:
    mov r0, #0xff000000
    orr r0, r2, r0, lsr #0x1
    bx lr
    // return quiet NaN
.L_0201f758:
    mvn r0, #0x80000000
    bx lr
    // return quiet NaN
.L_0201f760:
    mvn r0, #0x80000000
    bx lr
    .size _fsub, . - _fsub

// func_0201f768: signed 64-bit remainder, a % b (a in r1:r0, b in r3:r2); the remainder takes
// the sign of a. It sets r4 = (high word of a) | 1 -- bit 0 selects "return remainder" -- and
// branches into the shared code in _ll_sdiv. _ll_sdiv, directly after it, is the
// entry for the signed 64-bit quotient: it sets r4 = (ahi ^ bhi) with bit 0 cleared (sign =
// quotient sign) and runs the shared code.
// Division by zero returns immediately with the registers unchanged. If both operands fit in 32
// bits (high words equal to the sign of the low word) the 32-bit divider _s32_div_f does the work and the
// result is sign-extended. Otherwise: both operands are made positive, the divisor is shifted
// left until its top bit is set (r5 counts the shifts), the dividend is shifted similarly to
// set the loop count (r6), and a bit-at-a-time non-restoring long division runs with the
// quotient in r11:ip (high:low) and the partial remainder in r7:r1:r0. The remainder case shifts
// the partial remainder back right by r5; finally the result is negated if bit 31 of r4 is set.
// .L_0201f7ec in _ll_sdiv is also the target of a branch in _ull_mod (code shared with _ll_udiv).
// Not compiled: an entry of the hand-written 64-bit divider. It pushes registers, puts a mode flag in r4 and branches
// into the middle of _ll_sdiv (_ll_sdiv+0x10), whose code then finishes and returns for it; a C
// function can't branch into another function's body, and no C calling convention passes r4.
    .global func_0201f768
    .type func_0201f768, @function
func_0201f768:
    stmdb sp!, {r4, r5, r6, r7, r11, ip, lr}
    mov r4, r1
    orr r4, r4, #0x1
    b .L_0201f788
    .size func_0201f768, . - func_0201f768

// _ll_sdiv: signed 64-bit quotient, a / b; also the shared body of func_0201f768 (see above).
// Not compiled: entered in the middle by two other routines, which push the registers and set the mode flag in r4
// themselves: func_0201f768 branches to _ll_sdiv+0x10 and _ull_mod to _ll_sdiv+0x74. A compiled function can be
// entered only at its start, and no C calling convention passes r4.
    .global _ll_sdiv
    .type _ll_sdiv, @function
_ll_sdiv:
    stmdb sp!, {r4, r5, r6, r7, r11, ip, lr}
    eor r4, r1, r3
    mov r4, r4, asr #0x1
    mov r4, r4, lsl #0x1
    // common code: zero divisor returns
.L_0201f788:
    orrs r5, r3, r2
    bne .L_0201f798
    ldmia sp!, {r4, r5, r6, r7, r11, ip, lr}
    bx lr
    // both operands fit in 32 bits? use the 32-bit divider
.L_0201f798:
    mov r5, r0, lsr #0x1f
    add r5, r5, r1
    mov r6, r2, lsr #0x1f
    add r6, r6, r3
    orrs r6, r5, r6
    bne .L_0201f7cc
    mov r1, r2
    bl _s32_div_f
    ands r4, r4, #0x1
    movne r0, r1
    mov r1, r0, asr #0x1f
    ldmia sp!, {r4, r5, r6, r7, r11, ip, lr}
    bx lr
    // take absolute values of a and b
.L_0201f7cc:
    cmp r1, #0x0
    bge .L_0201f7dc
    rsbs r0, r0, #0x0
    rsc r1, r1, #0x0
.L_0201f7dc:
    cmp r3, #0x0
    bge .L_0201f7ec
    rsbs r2, r2, #0x0
    rsc r3, r3, #0x0
    // dividend zero -> result zero; else align divisor and count steps
.L_0201f7ec:
    orrs r5, r1, r0
    beq .L_0201f910
    mov r5, #0x0
    mov r6, #0x1
    cmp r3, #0x0
    bmi .L_0201f818
.L_0201f804:
    add r5, r5, #0x1
    adds r2, r2, r2
    adcs r3, r3, r3
    bpl .L_0201f804
    add r6, r6, r5
.L_0201f818:
    cmp r1, #0x0
    blt .L_0201f838
.L_0201f820:
    cmp r6, #0x1
    beq .L_0201f838
    sub r6, r6, #0x1
    adds r0, r0, r0
    adcs r1, r1, r1
    bpl .L_0201f820
    // long division loop (subtract / add back, one quotient bit per pass)
.L_0201f838:
    mov r7, #0x0
    mov ip, #0x0
    mov r11, #0x0
    b .L_0201f860
.L_0201f848:
    orr ip, ip, #0x1
    subs r6, r6, #0x1
    beq .L_0201f8b8
    adds r0, r0, r0
    adcs r1, r1, r1
    adcs r7, r7, r7
.L_0201f860:
    subs r0, r0, r2
    sbcs r1, r1, r3
    sbcs r7, r7, #0x0
    adds ip, ip, ip
    adc r11, r11, r11
    cmp r7, #0x0
    bge .L_0201f848
.L_0201f87c:
    subs r6, r6, #0x1
    beq .L_0201f8b0
    adds r0, r0, r0
    adcs r1, r1, r1
    adc r7, r7, r7
    adds r0, r0, r2
    adcs r1, r1, r3
    adc r7, r7, #0x0
    adds ip, ip, ip
    adc r11, r11, r11
    cmp r7, #0x0
    bge .L_0201f848
    b .L_0201f87c
.L_0201f8b0:
    adds r0, r0, r2
    adc r1, r1, r3
    // select quotient or remainder and undo the alignment shift
.L_0201f8b8:
    ands r7, r4, #0x1
    moveq r0, ip
    moveq r1, r11
    beq .L_0201f8f0
    subs r7, r5, #0x20
    movge r0, r1, lsr r7
    bge .L_0201f914
    rsb r7, r5, #0x20
    mov r0, r0, lsr r5
    orr r0, r0, r1, lsl r7
    mov r1, r1, lsr r5
    b .L_0201f8f0
    // unreachable (no label leads here)
    mov r0, r1, lsr r7
    mov r1, #0x0
    // apply the result sign
.L_0201f8f0:
    cmp r4, #0x0
    blt .L_0201f900
    ldmia sp!, {r4, r5, r6, r7, r11, ip, lr}
    bx lr
.L_0201f900:
    rsbs r0, r0, #0x0
    rsc r1, r1, #0x0
    ldmia sp!, {r4, r5, r6, r7, r11, ip, lr}
    bx lr
    // zero dividend: result 0
.L_0201f910:
    mov r0, #0x0
.L_0201f914:
    mov r1, #0x0
    cmp r4, #0x0
    blt .L_0201f900
    ldmia sp!, {r4, r5, r6, r7, r11, ip, lr}
    bx lr
    .size _ll_sdiv, . - _ll_sdiv

// _ll_udiv: unsigned 64-bit divide, quotient of a / b (a in r1:r0, b in r3:r2). It sets r4 = 0
// and branches into the shared code in _ull_mod, which follows; _ull_mod's own entry sets r4 = 1
// to return the remainder instead. Zero divisor returns a unchanged. If both high words are zero
// it is a 32-bit divide: the compare/divide part of _u32_div_f (_u32_div_f+0x8) is called, r0
// takes the quotient (or the remainder) and r1 is cleared. Otherwise it jumps into the 64-bit
// divide in _ll_sdiv at .L_0201f7ec, past the absolute-value step.
// Not compiled: an entry of the hand-written 64-bit divider. It pushes registers, puts a mode flag in r4 and branches
// into the middle of _ull_mod (_ull_mod+0x8), whose code then finishes and returns for it; a C
// function can't branch into another function's body, and no C calling convention passes r4.
    .global _ll_udiv
    .type _ll_udiv, @function
_ll_udiv:
    stmdb sp!, {r4, r5, r6, r7, r11, ip, lr}
    mov r4, #0x0
    b .L_0201f93c
    .size _ll_udiv, . - _ll_udiv

// _ull_mod: unsigned 64-bit remainder, a % b; also the shared body of _ll_udiv (see above).
// Not compiled: part of the hand-written 64-bit divider. _ll_udiv enters it at _ull_mod+0x8 with r4 already set; it
// branches into the middle of _ll_sdiv (_ll_sdiv+0x74) and calls _u32_div_f past its zero test (_u32_div_f+0x8),
// and takes the remainder from r1 after that call. A compiled function can't branch or call
// into another function's body or be entered anywhere but at its start.
    .global _ull_mod
    .type _ull_mod, @function
_ull_mod:
    stmdb sp!, {r4, r5, r6, r7, r11, ip, lr}
    mov r4, #0x1
    // common code
.L_0201f93c:
    orrs r5, r3, r2
    bne .L_0201f94c
    ldmia sp!, {r4, r5, r6, r7, r11, ip, lr}
    bx lr
.L_0201f94c:
    orrs r5, r1, r3
    bne .L_0201f7ec
    mov r1, r2
    bl _u32_div_f_nonzero_divisor
    cmp r4, #0x0
    movne r0, r1
    mov r1, #0x0
    ldmia sp!, {r4, r5, r6, r7, r11, ip, lr}
    bx lr
    .size _ull_mod, . - _ull_mod
