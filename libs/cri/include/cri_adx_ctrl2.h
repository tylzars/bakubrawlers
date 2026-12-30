#ifndef CRI_ADX_CTRL2_H
#define CRI_ADX_CTRL2_H

#include "cri_sj.h"
#include "cri_adx.h"

void AdxAdvanceState1(Adx *adx);
void AdxAdvanceState2(Adx *adx);
void AdxAdvanceState3(Adx *adx);
void AdxAdvanceState4(Adx *adx);
void AdxAdvanceState5(Adx *adx);
void AdxCheckError(Adx *adx);
void AdxCheckInputEnd(Adx *adx);

#endif
