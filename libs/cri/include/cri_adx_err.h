#ifndef CRI_ADX_ERR_H
#define CRI_ADX_ERR_H

#include "cri_adx_player.h"
#include "cri_state.h"

void func_02040110(void);
void func_02040140(void);
void SendErr(const char *msg);
void SendErrConcat(const char *a, const char *b);
void func_020402f0(int a, int b, char *buf, int size);

#endif
