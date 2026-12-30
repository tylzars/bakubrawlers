#pragma once

#include "types.h"

// 3D vector of fixed-point values.
typedef struct {
    fx32 x;
    fx32 y;
    fx32 z;
} VecFx32;

// 4x3 matrix (three basis rows plus translation), row-major.
typedef struct {
    fx32 _[12];
} MtxFx43;

// 4x4 matrix, row-major.
typedef struct {
    fx32 _[16];
} MtxFx44;

// 3x3 matrix (rotation only), row-major.
typedef struct MtxFx33 {
    fx32 _[9];
} MtxFx33;

// 2x2 matrix (BG affine parameters).
typedef struct MtxFx22 {
    fx32 _[4];
} MtxFx22;
