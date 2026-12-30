#ifndef CRI_ADX_BUF_H
#define CRI_ADX_BUF_H

#include "cri_adx_player.h"

void CriObjAdvance(CriObj *obj);
void CriAdxLockAddRef(void);
void CriAdxLockReleaseRef(void);
void CriAdxLockEnter(void);
void CriAdxLockLeave(void);
void CriAdxApiEnter(void);
void CriAdxApiLeave(void);

#endif
