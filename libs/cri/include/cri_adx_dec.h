#ifndef CRI_ADX_DEC_H
#define CRI_ADX_DEC_H

#include "cri_adx_player.h"

int CriAdxDecodeMono(unsigned char *src, int numBlocks, short *out, short *hist, short coef1, short coef2,
                     short *keySeed, short keyMul, short keyAdd);
int CriAdxDecodeStereo(unsigned char *src, int numBlocks, short *outL, short *histL, short *outR, short *histR,
                       short coef1, short coef2, short *keySeed, short keyMul, short keyAdd);

#endif
