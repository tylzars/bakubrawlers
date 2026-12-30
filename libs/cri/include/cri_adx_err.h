#ifndef CRI_ADX_ERR_H
#define CRI_ADX_ERR_H

#include "cri_adx_player.h"
#include "cri_state.h"

void CriErrInit(void);
void CriErrExit(void);
void SendErr(const char *msg);
void SendErrConcat(const char *prefix, const char *detail);
void CriIntPairToString(int first, int second, char *buf, int size);

#endif
