#ifndef CRI_MPA_DEC_H
#define CRI_MPA_DEC_H

#include "cri_ahx_play.h"
#include "cri_adx.h"
#include "cri_obj_b.h"
void CriMpaGetCosTable(void **table, int *size);
void AdxAttachAhx(Adx *adx, void *work, int workSize);
void AdxDetachAhx(Adx *adx);

#endif
