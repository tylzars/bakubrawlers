#ifndef CRI_FS_H
#define CRI_FS_H

#include "cri_file_obj.h"
#include "cri_state.h"

int CriGetThread0Done(void);
void CriSetThread0Done(void);
void CriClearThread0Done(void);
int func_02047810(int unused);
void func_02047884(void);
void func_020478a8(void);
void func_020478cc(void);
void func_020478d8(void);
void func_020478e4(void (*fn)(int, char *), int arg);
Ch *func_020478f0(CriVObj **srcs, int n, char *a2);
void func_020478fc(Ch *a);
void func_02047914(Ch *c, int m);
void func_02047920(Ch *c, int v);
int func_0204792c(Ch *c);
int func_02047938(Ch *c);
int func_02047944(Ch *c);
void func_02047950(void);
void func_0204795c(Ch *c, int v);
void func_02047968(Ch *c, int rate);
void func_02047974(Ch *c, int v);
void func_02047980(Ch *c, int idx, int v);
void func_0204798c(Ch *c, int v);
void func_02047998(Ch *c);
int func_020479a4(Ch *c);
void func_020479b0(Ch *c, int v);
void func_020479bc(Ch *c, int v);
int func_020479c0(Ch *c, void *v);
void FObjCallCallback(int code, const char *msg);
const char *func_020479f0(void);
void func_020479fc(void);
void FObjBuildPath(char *dst, char *src);
int func_02047d00(char *path, FSFile **a, int *b, int *c);

#endif
