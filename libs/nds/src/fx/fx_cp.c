#include <nitro/internal.h>
#include <nitro/fx.h>
#include <nitro/private/geom.h>
#include "registers.h"

void FX_InvAsync(fx32 x);
fx32 FX_GetSqrtResult(void);

fx32 FX_Div(fx32 num, fx32 den) {
    FX_DivAsync(num, den);
    return FX_GetDivResult();
}

s64 FX_DivFx64c(fx32 num, fx32 den) {
    FX_DivAsync(num, den);
    while (reg_CP_DIVCNT & 0x8000) {
    }
    return reg_CP_DIV_RESULT;
}

fx64 FX_InvFx64c(fx32 x) {
    FX_InvAsync(x);
    while (reg_CP_DIVCNT & 0x8000) {
    }
    return reg_CP_DIV_RESULT;
}

fx32 FX_Sqrt(fx32 x) {
    if (x <= 0) {
        return 0;
    }
    reg_CP_SQRTCNT = 1;
    reg_CP_SQRT_PARAM_L = 0;
    reg_CP_SQRT_PARAM_H = x;
    return FX_GetSqrtResult();
}

fx64 FX_GetDivResultFx64c(void) {
    while (reg_CP_DIVCNT & 0x8000) {
    }
    return reg_CP_DIV_RESULT;
}

fx32 FX_GetDivResult(void) {
    s64 r;
    while (reg_CP_DIVCNT & 0x8000) {
    }
    r = reg_CP_DIV_RESULT;
    return (fx32) ((r + 0x80000) >> 20);
}

void FX_InvAsync(fx32 x) {
    reg_CP_DIVCNT = 1;
    reg_CP_DIV_NUMER = 0x1000LL << 32;
    reg_CP_DIV_DENOM = (u32) x;
}

fx32 FX_GetSqrtResult(void) {
    while (reg_CP_SQRTCNT & 0x8000) {
    }
    return (reg_CP_SQRT_RESULT + 0x200) >> 10;
}

void FX_DivAsync(fx32 num, fx32 den) {
    reg_CP_DIVCNT = 1;
    reg_CP_DIV_NUMER = (s64) num << 32;
    reg_CP_DIV_DENOM = (u32) den;
}
