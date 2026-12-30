#ifndef CRI_ADX_FINISH_H
#define CRI_ADX_FINISH_H

#include "cri_state.h"

void CriExecFsServer(void);
void CriForwardRnaErr(int unused, char *msg);
void CriForwardErr(int unused, const char *msg);
int AdxExecMainThrdCallback(void);

#endif
