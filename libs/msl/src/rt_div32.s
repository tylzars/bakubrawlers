// 32-bit integer division: quotient in r0, remainder in r1.

    .text
    .arm

// _s32_div_f: signed 32-bit divide, a / b, quotient in r0 and remainder in r1.
// The sign flags go in ip (bit 31: quotient negative; bit 0: dividend negative, so the
// remainder follows the dividend). Both operands are made positive. Divisor zero, or dividend
// smaller than divisor, skips the loop (divisor zero leaves r0 = a and r1 = 0 once the signs
// are applied; a smaller dividend gives r0 = 0 and r1 = dividend). Otherwise
// the number of significant quotient bits is found by comparing against shifted copies of the
// dividend in steps of 16, 8 and 4 bits; the dividend is shifted up by that count, and a
// computed jump (add pc, pc, r2*12) lands in an unrolled sequence of 32 three-instruction
// steps, each of which shifts the partial remainder in r3, subtracts the divisor when it fits,
// and shifts the new quotient bit into r0. The signs are then applied.
// Not compiled: `add pc, pc, r2, lsl #0x2` (r2 = 3 * shift count) jumps straight into an unrolled run of 32
// three-instruction steps. Every computed write of pc in this build's compiled code is a switch's conditional
// `add pc, pc, rN, lsl #2` (ls, pl or ge) into a table of branches. The steps pass each quotient bit through the
// carry flag (`adcs`, `sublo`, `adcs`): written as `q = q + q + (r >= d)` or `q = (q << 1) | (r >= d)`, the compiler
// gives `cmp; movcs rN, #1; movcc rN, #0` and an add/orr, never adc. The remainder is also returned in r1 beside the
// int result, and _ll_sdiv reads it there.
    .global _s32_div_f
    .type _s32_div_f, @function
_s32_div_f:
    eor ip, r0, r1
    and ip, ip, #0x80000000
    cmp r0, #0x0
    rsblt r0, r0, #0x0
    addlt ip, ip, #0x1
    cmp r1, #0x0
    rsblt r1, r1, #0x0
    beq .L_0201fb68
    cmp r0, r1
    movlo r1, r0
    movlo r0, #0x0
    blo .L_0201fb68
    mov r2, #0x1c
    mov r3, r0, lsr #0x4
    cmp r1, r3, lsr #0xc
    suble r2, r2, #0x10
    movle r3, r3, lsr #0x10
    cmp r1, r3, lsr #0x4
    suble r2, r2, #0x8
    movle r3, r3, lsr #0x8
    cmp r1, r3
    suble r2, r2, #0x4
    movle r3, r3, lsr #0x4
    mov r0, r0, lsl r2
    rsb r1, r1, #0x0
    adds r0, r0, r0
    add r2, r2, r2, lsl #0x1
    add pc, pc, r2, lsl #0x2
    mov r0, r0
    adcs r3, r1, r3, lsl #0x1
    sublo r3, r3, r1
    adcs r0, r0, r0
    adcs r3, r1, r3, lsl #0x1
    sublo r3, r3, r1
    adcs r0, r0, r0
    adcs r3, r1, r3, lsl #0x1
    sublo r3, r3, r1
    adcs r0, r0, r0
    adcs r3, r1, r3, lsl #0x1
    sublo r3, r3, r1
    adcs r0, r0, r0
    adcs r3, r1, r3, lsl #0x1
    sublo r3, r3, r1
    adcs r0, r0, r0
    adcs r3, r1, r3, lsl #0x1
    sublo r3, r3, r1
    adcs r0, r0, r0
    adcs r3, r1, r3, lsl #0x1
    sublo r3, r3, r1
    adcs r0, r0, r0
    adcs r3, r1, r3, lsl #0x1
    sublo r3, r3, r1
    adcs r0, r0, r0
    adcs r3, r1, r3, lsl #0x1
    sublo r3, r3, r1
    adcs r0, r0, r0
    adcs r3, r1, r3, lsl #0x1
    sublo r3, r3, r1
    adcs r0, r0, r0
    adcs r3, r1, r3, lsl #0x1
    sublo r3, r3, r1
    adcs r0, r0, r0
    adcs r3, r1, r3, lsl #0x1
    sublo r3, r3, r1
    adcs r0, r0, r0
    adcs r3, r1, r3, lsl #0x1
    sublo r3, r3, r1
    adcs r0, r0, r0
    adcs r3, r1, r3, lsl #0x1
    sublo r3, r3, r1
    adcs r0, r0, r0
    adcs r3, r1, r3, lsl #0x1
    sublo r3, r3, r1
    adcs r0, r0, r0
    adcs r3, r1, r3, lsl #0x1
    sublo r3, r3, r1
    adcs r0, r0, r0
    adcs r3, r1, r3, lsl #0x1
    sublo r3, r3, r1
    adcs r0, r0, r0
    adcs r3, r1, r3, lsl #0x1
    sublo r3, r3, r1
    adcs r0, r0, r0
    adcs r3, r1, r3, lsl #0x1
    sublo r3, r3, r1
    adcs r0, r0, r0
    adcs r3, r1, r3, lsl #0x1
    sublo r3, r3, r1
    adcs r0, r0, r0
    adcs r3, r1, r3, lsl #0x1
    sublo r3, r3, r1
    adcs r0, r0, r0
    adcs r3, r1, r3, lsl #0x1
    sublo r3, r3, r1
    adcs r0, r0, r0
    adcs r3, r1, r3, lsl #0x1
    sublo r3, r3, r1
    adcs r0, r0, r0
    adcs r3, r1, r3, lsl #0x1
    sublo r3, r3, r1
    adcs r0, r0, r0
    adcs r3, r1, r3, lsl #0x1
    sublo r3, r3, r1
    adcs r0, r0, r0
    adcs r3, r1, r3, lsl #0x1
    sublo r3, r3, r1
    adcs r0, r0, r0
    adcs r3, r1, r3, lsl #0x1
    sublo r3, r3, r1
    adcs r0, r0, r0
    adcs r3, r1, r3, lsl #0x1
    sublo r3, r3, r1
    adcs r0, r0, r0
    adcs r3, r1, r3, lsl #0x1
    sublo r3, r3, r1
    adcs r0, r0, r0
    adcs r3, r1, r3, lsl #0x1
    sublo r3, r3, r1
    adcs r0, r0, r0
    adcs r3, r1, r3, lsl #0x1
    sublo r3, r3, r1
    adcs r0, r0, r0
    adcs r3, r1, r3, lsl #0x1
    sublo r3, r3, r1
    adcs r0, r0, r0
    mov r1, r3
    // apply the signs to quotient and remainder
.L_0201fb68:
    ands r3, ip, #0x80000000
    rsbne r0, r0, #0x0
    ands r3, ip, #0x1
    rsbne r1, r1, #0x0
    bx lr
    .size _s32_div_f, . - _s32_div_f

// _u32_div_f: unsigned 32-bit divide, quotient in r0 and remainder in r1. Divisor zero returns
// immediately. The part after the zero test (0x0201fb84, also called from the code _ll_udiv and
// _ull_mod share) is the same
// shift-count search and unrolled 32-step computed-jump divide as in _s32_div_f, without sign
// handling. If a < b the quotient is 0 and the remainder is a.
// Not compiled: _ull_mod calls into it at _u32_div_f+0x8, past the zero test, and a compiled function can be entered
// only at its start. Like _s32_div_f it also jumps with `add pc, pc, r2, lsl #0x2` straight into an unrolled run of
// steps that pass each quotient bit through the carry flag (`adcs`), and returns the remainder in r1 beside the
// result.
    .global _u32_div_f
    .type _u32_div_f, @function
_u32_div_f:
    cmp r1, #0x0
    bxeq lr
    // entry that skips the zero-divisor test
.L_0201fb84:
    .global _u32_div_f_nonzero_divisor
_u32_div_f_nonzero_divisor:
    cmp r0, r1
    movlo r1, r0
    movlo r0, #0x0
    bxlo lr
    mov r2, #0x1c
    mov r3, r0, lsr #0x4
    cmp r1, r3, lsr #0xc
    suble r2, r2, #0x10
    movle r3, r3, lsr #0x10
    cmp r1, r3, lsr #0x4
    suble r2, r2, #0x8
    movle r3, r3, lsr #0x8
    cmp r1, r3
    suble r2, r2, #0x4
    movle r3, r3, lsr #0x4
    mov r0, r0, lsl r2
    rsb r1, r1, #0x0
    adds r0, r0, r0
    add r2, r2, r2, lsl #0x1
    add pc, pc, r2, lsl #0x2
    mov r0, r0
    adcs r3, r1, r3, lsl #0x1
    sublo r3, r3, r1
    adcs r0, r0, r0
    adcs r3, r1, r3, lsl #0x1
    sublo r3, r3, r1
    adcs r0, r0, r0
    adcs r3, r1, r3, lsl #0x1
    sublo r3, r3, r1
    adcs r0, r0, r0
    adcs r3, r1, r3, lsl #0x1
    sublo r3, r3, r1
    adcs r0, r0, r0
    adcs r3, r1, r3, lsl #0x1
    sublo r3, r3, r1
    adcs r0, r0, r0
    adcs r3, r1, r3, lsl #0x1
    sublo r3, r3, r1
    adcs r0, r0, r0
    adcs r3, r1, r3, lsl #0x1
    sublo r3, r3, r1
    adcs r0, r0, r0
    adcs r3, r1, r3, lsl #0x1
    sublo r3, r3, r1
    adcs r0, r0, r0
    adcs r3, r1, r3, lsl #0x1
    sublo r3, r3, r1
    adcs r0, r0, r0
    adcs r3, r1, r3, lsl #0x1
    sublo r3, r3, r1
    adcs r0, r0, r0
    adcs r3, r1, r3, lsl #0x1
    sublo r3, r3, r1
    adcs r0, r0, r0
    adcs r3, r1, r3, lsl #0x1
    sublo r3, r3, r1
    adcs r0, r0, r0
    adcs r3, r1, r3, lsl #0x1
    sublo r3, r3, r1
    adcs r0, r0, r0
    adcs r3, r1, r3, lsl #0x1
    sublo r3, r3, r1
    adcs r0, r0, r0
    adcs r3, r1, r3, lsl #0x1
    sublo r3, r3, r1
    adcs r0, r0, r0
    adcs r3, r1, r3, lsl #0x1
    sublo r3, r3, r1
    adcs r0, r0, r0
    adcs r3, r1, r3, lsl #0x1
    sublo r3, r3, r1
    adcs r0, r0, r0
    adcs r3, r1, r3, lsl #0x1
    sublo r3, r3, r1
    adcs r0, r0, r0
    adcs r3, r1, r3, lsl #0x1
    sublo r3, r3, r1
    adcs r0, r0, r0
    adcs r3, r1, r3, lsl #0x1
    sublo r3, r3, r1
    adcs r0, r0, r0
    adcs r3, r1, r3, lsl #0x1
    sublo r3, r3, r1
    adcs r0, r0, r0
    adcs r3, r1, r3, lsl #0x1
    sublo r3, r3, r1
    adcs r0, r0, r0
    adcs r3, r1, r3, lsl #0x1
    sublo r3, r3, r1
    adcs r0, r0, r0
    adcs r3, r1, r3, lsl #0x1
    sublo r3, r3, r1
    adcs r0, r0, r0
    adcs r3, r1, r3, lsl #0x1
    sublo r3, r3, r1
    adcs r0, r0, r0
    adcs r3, r1, r3, lsl #0x1
    sublo r3, r3, r1
    adcs r0, r0, r0
    adcs r3, r1, r3, lsl #0x1
    sublo r3, r3, r1
    adcs r0, r0, r0
    adcs r3, r1, r3, lsl #0x1
    sublo r3, r3, r1
    adcs r0, r0, r0
    adcs r3, r1, r3, lsl #0x1
    sublo r3, r3, r1
    adcs r0, r0, r0
    adcs r3, r1, r3, lsl #0x1
    sublo r3, r3, r1
    adcs r0, r0, r0
    adcs r3, r1, r3, lsl #0x1
    sublo r3, r3, r1
    adcs r0, r0, r0
    adcs r3, r1, r3, lsl #0x1
    sublo r3, r3, r1
    adcs r0, r0, r0
    mov r1, r3
    bx lr
    .size _u32_div_f, . - _u32_div_f
