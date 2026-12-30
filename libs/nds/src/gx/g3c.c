#include <nitro/internal.h>
#include <nitro/private/geom.h>

void G3_LoadMtx43(const MtxFx43 *mtx) {
    reg_G3X_GXFIFO = 0x17;
    GX_SendFifo48B(mtx, &reg_G3X_GXFIFO);
}

void G3_MultMtx43(const MtxFx43 *mtx) {
    reg_G3X_GXFIFO = 0x19;
    GX_SendFifo48B(mtx, &reg_G3X_GXFIFO);
}

void G3_MultMtx33(const MtxFx33 *mtx) {
    reg_G3X_GXFIFO = 0x1a;
    MI_Copy36B(mtx, &reg_G3X_GXFIFO);
}

void G3_Shininess(const u32 *table) {
    reg_G3X_GXFIFO = 0x34;
    MI_Send128B(table, &reg_G3X_GXFIFO);
}
