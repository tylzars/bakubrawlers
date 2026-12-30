#include "Graphics/CellAnimation.hpp"
#include "Graphics/SpriteManager.hpp"
#include "System/FileSystem.hpp"
#include "Game/MainFunctions.hpp"

#include <nitro/fx.h>
#include <nitro/gx.h>
#include <nitro/mi.h>
#include <nitro/os.h>

extern "C" void GX_LoadOAM(const void *src, u32 offset, u32 size);

extern "C" void GXS_LoadOAM(const void *src, u32 offset, u32 size);

struct OamEntry {
    u32 mAttr01;
    u16 mAttr2;
    u16 mPad;
};

struct OamSource {
    u32 mAttr01;
    u16 mAttr2;
    s16 mX;
    s16 mY;
    u16 mPad;
};

void WriteOamMatrix(void *slot_, SpriteTransform *transform);

void ApplySpriteTransform(s32 *x, s32 *y, s32 shape, SpriteTransform *transform);

extern "C" fx32 FX_Div(fx32 num, fx32 den);

void ComputeTransformMatrix(MtxFx22 *out, SpriteTransform *transform);

extern "C" void MTX_Scale22(MtxFx22 *mtx, fx32 x, fx32 y);

extern "C" void MTX_Concat22(const MtxFx22 *a, const MtxFx22 *b, MtxFx22 *out);

SpriteScreen::SpriteScreen() {
    mCharSize = 0;
    mBgIndex = 0;
    mObjVramMode = 9;
    ResetOam();
}

void SpriteScreen::SetBgIndex(u32 bgIndex) {
    mBgIndex = bgIndex;
}

void SpriteScreen::FlushOam() {
    if (mBgIndex == 0) {
        GX_LoadOAM(this, 0, 0x400);
    } else {
        GXS_LoadOAM(this, 0, 0x400);
    }
    ResetOam();
}

enum GXOBJVRamModeChar { GX_OBJVRAMMODE_CHAR_2D = 0 };
enum GXOBJVRamModeBmp { GX_OBJVRAMMODE_BMP_2D_W128 = 0 };
static inline void GX_SetOBJVRamModeChar(GXOBJVRamModeChar mode) {
    reg_GX_DISPCNT = (u32) (reg_GX_DISPCNT & ~(0x00300000 | 0x10) | mode);
}
static inline void GXS_SetOBJVRamModeChar(GXOBJVRamModeChar mode) {
    reg_GXS_DB_DISPCNT = (u32) (reg_GXS_DB_DISPCNT & ~(0x00300000 | 0x10) | mode);
}
static inline void GX_SetOBJVRamModeBmp(GXOBJVRamModeBmp mode) {
    reg_GX_DISPCNT = (u32) (reg_GX_DISPCNT & ~(0x00400000 | 0x60) | mode);
}
static inline void GXS_SetOBJVRamModeBmp(GXOBJVRamModeBmp mode) {
    reg_GXS_DB_DISPCNT = (u32) (reg_GXS_DB_DISPCNT & ~0x60 | mode);
}
void SpriteScreen::SetObjVramMode(s32 mode) {
    static u16 sCharSizes[9] = {0x20, 0x20, 0x40, 0x80, 0x100, 0x80, 0x100, 0x80, 0x100};
    static u32 sObjVramModeBits[9] = {0x0, 0x10, 0x100010, 0x200010, 0x300010, 0x40, 0x400040, 0x0, 0x20};
    mObjVramMode = mode;
    mCharSize = sCharSizes[mode];
    if (mode < 5) {
        if (mBgIndex == 0) {
            GX_SetOBJVRamModeChar((GXOBJVRamModeChar) sObjVramModeBits[mode]);
        } else {
            GXS_SetOBJVRamModeChar((GXOBJVRamModeChar) sObjVramModeBits[mode]);
        }
    } else {
        if (mBgIndex == 0) {
            GX_SetOBJVRamModeBmp((GXOBJVRamModeBmp) sObjVramModeBits[mode]);
        } else {
            GXS_SetOBJVRamModeBmp((GXOBJVRamModeBmp) sObjVramModeBits[mode]);
        }
    }
}

u32 SpriteScreen::GetCharBase(u32 offset) {
    u32 result = offset;
    if (mObjVramMode < 7) {
        result = result / mCharSize;
    } else {
        u32 size = mCharSize;
        u32 rem = result % (size * 2);
        result = (result / (size * 8)) * 32 + rem / 16;
    }
    return result;
}

void SpriteScreen::ResetOam() {
    MIi_CpuClear16(0xc0, this, 0x400);
    mOamCount = 0;
    mMatrixCount = 0;
}

void SpriteScreen::AddOam(void *buffer, u8 count, s16 baseX, s16 baseY, u32 priorityArg, u32 tileBaseArg,
                          u32 paletteBaseArg, u32 transformArg) {
    OamEntry *entry = (OamEntry *) this + mOamCount;
    OamSource *source = (OamSource *) buffer;
    SpriteTransform *transform = (SpriteTransform *) transformArg;
    u8 i;
    u32 matrix;
    matrix = i = 0;
    if (transform != NULL) {
        WriteOamMatrix((u8 *) this + mMatrixCount * 0x20, transform);
        matrix = mMatrixCount;
        mMatrixCount = matrix + 1;
    }
    s8 paletteBase = *(s8 *) &paletteBaseArg;
    u16 tileBase = *(u16 *) &tileBaseArg;
    s16 offsetY = baseY;
    u8 priority = *(u8 *) &priorityArg;
    for (;;) {
        if (mOamCount >= 0x80) {
            return;
        }
        s32 attr2 = source->mAttr2;
        s32 palette = paletteBase + ((attr2 & 0xf000) >> 12);
        s32 tile = (attr2 & 0x3ff) + tileBase;
        u32 attr = source->mAttr01;
        s32 x = source->mX;
        u32 mode = (attr & 0xc00) >> 10;
        u32 flip = attr & 0x30000300;
        s32 y = source->mY;
        s32 shape = attr & 0xc000c000;
        if (transform != NULL) {
            flip = 0x300;
            ApplySpriteTransform(&x, &y, shape, transform);
        } else if ((flip == 0x300) | (flip == 0x100)) {
            SpriteTransform identity(0x1000, 0x1000, 0);
            WriteOamMatrix((u8 *) this + mMatrixCount * 0x20, &identity);
            matrix = *(volatile u8 *) &mMatrixCount;
            mMatrixCount = mMatrixCount + 1;
        }
        s16 cull;
        if (transform != NULL) {
            s16 base = source->mY + offsetY;
            s32 height;
            switch (shape) {
                case 0:
                    height = 0x8000;
                    break;
                case 0x40000000:
                    height = 0x10000;
                    break;
                case (s32) 0x80000000:
                    height = 0x20000;
                    break;
                case (s32) 0xC0000000:
                    height = 0x40000;
                    break;
                case 0x4000:
                    height = 0x8000;
                    break;
                case 0x40004000:
                    height = 0x8000;
                    break;
                case (s32) 0x80004000:
                    height = 0x10000;
                    break;
                case (s32) 0xC0004000:
                    height = 0x20000;
                    break;
                case 0x8000:
                    height = 0x10000;
                    break;
                case 0x40008000:
                    height = 0x20000;
                    break;
                case (s32) 0x80008000:
                    height = 0x20000;
                    break;
                case (s32) 0xC0008000:
                    height = 0x40000;
                    break;
            }
            s16 adjust = (float) FX_Div(height - FX_Mul(height, transform->mScaleY), 0x2000) / 4096.0f;
            if (source->mY >= 0) {
                cull = base - adjust;
            } else {
                cull = adjust + base;
            }
        } else {
            cull = y + offsetY;
        }
        if ((cull > -0x40) & (cull < 0xc0)) {
            s32 px;
            u32 mosaic;
            u32 colorBit;
            s32 py;
            colorBit = (source->mAttr01 & 0x2000) >> 13;
            mosaic = (source->mAttr01 & 0x1000) >> 12;
            px = (y + offsetY);
            py = x + baseX;
            u32 value;
            if (flip == 0x100 || flip == 0x300) {
                if (mode == 3) {
                    value = (px & 0xff) | (matrix << 25) | (mode << 10) | (mosaic << 12) | shape |
                            ((py & 0x1ff) << 16) | flip;
                    entry->mAttr01 = value;
                } else {
                    value = (matrix << 25) | (colorBit << 13) | (px & 0xff) | (mode << 10) | (mosaic << 12) | shape |
                            ((py & 0x1ff) << 16) | flip;
                    entry->mAttr01 = value;
                }
            } else {
                if (mode == 3) {
                    value = (px & 0xff) | (mode << 10) | (mosaic << 12) | shape | ((py & 0x1ff) << 16) | flip;
                    entry->mAttr01 = value;
                } else {
                    value = (px & 0xff) | (colorBit << 13) | (mode << 10) | (mosaic << 12) | shape |
                            ((py & 0x1ff) << 16) | flip;
                    entry->mAttr01 = value;
                }
            }
            entry->mAttr2 = tile | (priority << 10) | (palette << 12);
            mOamCount++;
            entry++;
        }
        source++;
        i++;
        if (i >= count) {
            break;
        }
    }
}

void WriteOamMatrix(void *slot_, SpriteTransform *transform) {
    u8 *slot = (u8 *) slot_;
    MtxFx22 mtx;
    ComputeTransformMatrix(&mtx, transform);
    *(s16 *) (slot + 0x06) = mtx._[0] >> 4;
    *(s16 *) (slot + 0x0e) = mtx._[1] >> 4;
    *(s16 *) (slot + 0x16) = mtx._[2] >> 4;
    *(s16 *) (slot + 0x1e) = mtx._[3] >> 4;
}

void ComputeTransformMatrix(MtxFx22 *out, SpriteTransform *transform) {
    MtxFx22 scale;
    MtxFx22 rotation;
    fx32 y = FX_Div(0x1000, transform->mScaleY);
    fx32 x = FX_Div(0x1000, transform->mScaleX);
    MTX_Scale22(&scale, x, y);
    s32 index = transform->mRotation >> 4;
    fx32 sin = FX_SinCosTable_[index * 2];
    fx32 cos = FX_SinCosTable_[index * 2 + 1];
    rotation._[0] = cos;
    rotation._[1] = sin;
    rotation._[2] = -sin;
    rotation._[3] = cos;
    MTX_Concat22(&scale, &rotation, out);
}

void ApplySpriteTransform(s32 *x, s32 *y, s32 shape, SpriteTransform *transform) {
    fx32 cx = *x << 12;
    fx32 cy = *y << 12;
    fx32 width;
    fx32 height;
    switch (shape) {
        case 0:
            width = 0x4000;
            height = 0x4000;
            break;
        case 0x4000:
            width = 0x8000;
            height = 0x4000;
            break;
        case 0x8000:
            width = 0x4000;
            height = 0x8000;
            break;
        case 0x40000000:
            width = 0x8000;
            height = 0x8000;
            break;
        case (s32) 0x80008000:
            width = 0x8000;
            height = 0x10000;
            break;
        case 0x40004000:
            width = 0x10000;
            height = 0x4000;
            break;
        case 0x40008000:
            width = 0x4000;
            height = 0x10000;
            break;
        case (s32) 0x80000000:
            width = 0x10000;
            height = 0x10000;
            break;
        case (s32) 0x80004000:
            width = 0x10000;
            height = 0x8000;
            break;
        case (s32) 0xC0000000:
            width = 0x20000;
            height = 0x20000;
            break;
        case (s32) 0xC0004000:
            width = 0x20000;
            height = 0x10000;
            break;
        case (s32) 0xC0008000:
            width = 0x10000;
            height = 0x20000;
            break;
    }
    *x = cx >> 12;
    *y = cy >> 12;
    cx += width;
    cy += height;
    fx32 px = FX_Mul(cx, transform->mScaleX);
    fx32 py = FX_Mul(cy, transform->mScaleY);
    s32 index = transform->mRotation >> 4;
    fx32 sin = FX_SinCosTable_[index * 2];
    fx32 cos = FX_SinCosTable_[index * 2 + 1];
    *x = (FX_Mul(px, cos) - FX_Mul(py, sin)) >> 12;
    *y = (FX_Mul(px, sin) + FX_Mul(py, cos)) >> 12;
    *x = *x - ((width << 1) >> 12);
    *y = *y - ((height << 1) >> 12);
}

SpriteTransform::SpriteTransform(s32 scaleX, s32 scaleY, u16 rotation) {
    mScaleX = scaleX;
    mScaleY = scaleY;
    mRotation = rotation;
}

u32 SpriteScreen::LoadCharacters(const char *path, u32 offset, u32 uploadSize) {
    u32 size;
    void *data = LoadFile(path, 0, 0, 0, &size, 0);
    if (uploadSize != 0) {
        size = uploadSize;
    }
    return QueueUpload(mBgIndex, UPLOAD_KIND_OBJ, offset, data, size, 1);
}

u32 SpriteScreen::LoadPalette(const char *path, u32 offset, u32 uploadSize) {
    u32 size;
    void *data = LoadFile(path, 0, 0, 0, &size, 0);
    if (uploadSize != 0) {
        size = uploadSize;
    }
    return QueueUpload(mBgIndex, UPLOAD_KIND_OBJ_PLTT, offset, data, size, 1);
}

extern "C" fx32 FX_Div(fx32 num, fx32 den);

void SpriteScreen::LoadExtPalette(const char *path, u32 offset, u32 uploadSize) {
    u32 size;
    void *data = LoadFile(path, 0, 0, 0, &size, 0);
    if (uploadSize != 0) {
        size = uploadSize;
    }
    QueueUpload(mBgIndex, UPLOAD_KIND_OBJ_EXT_PLTT, offset, data, size, 1);
}

void *SpriteScreen::DownsampleCharacters(u8 *data) {
    u8 *buffer = (u8 *) OS_Alloc(0x1000);
    MI_CpuClear32(buffer, 0x1000);
    u16 i = 0;
    do {
        u8 a = i % 32;
        u8 b = i / 32;
        u8 x = a * 2;
        u8 y = b * 2;
        u16 source = x % 8 + (x / 8) % 8 * 64 + (y % 8 << 3) + (y / 8) % 8 * 512 + (y / 64) * 4096;
        u16 dest = a % 8 + (a / 8) % 8 * 64 + (b % 8 << 3) + (b / 8) % 8 * 512 + (b / 64) * 8 * 512;
        buffer[dest] = (data + source)[0x1000];
        i++;
    } while (i < 0x800);
    u16 j = 0;
    do {
        u8 a = j % 16;
        u8 b = j / 16;
        u8 x = a * 2;
        u8 y = b * 2;
        u16 source = x % 8 + (x / 8) % 8 * 64 + (y % 8 << 3) + (y / 8) % 8 * 256 + (y / 64) * 2048;
        u16 dest = a % 8 + (a / 8) % 8 * 64 + (b % 8 << 3) + (b / 8) % 8 * 512 + (b / 64) * 8 * 512;
        (buffer + dest)[0x100] = data[source];
        j++;
    } while (j < 0x400);
    DC_FlushRange(buffer, 0x1000);
    OS_Free(data);
    return buffer;
}
