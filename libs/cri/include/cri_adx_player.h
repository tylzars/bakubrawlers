#ifndef CRI_ADX_PLAYER_H
#define CRI_ADX_PLAYER_H

typedef struct CriObj CriObj;

int func_0203e06c(void);
void func_0203e07c(void);
CriObj *CriObjAlloc(int a, int b, int c, int d);
void CriObjDealloc(CriObj *o);
void func_0203e590(CriObj *o);
int func_0203e634(CriObj *o, unsigned char *p, int n);
void func_0203e67c(CriObj *o, int a, int b);
int func_0203e688(CriObj *o);
int func_0203e690(CriObj *o);
int func_0203e698(CriObj *o);
int func_0203e6a0(CriObj *o);
int func_0203e6c4(CriObj *o);
int func_0203e6cc(CriObj *o);
int func_0203e6d4(CriObj *o);
int func_0203e6dc(CriObj *o);
int func_0203e6e4(CriObj *o);
int func_0203e6ec(CriObj *o);
int func_0203e6f4(CriObj *o);
int func_0203e704(CriObj *o);
int func_0203e70c(CriObj *o);
int func_0203e714(CriObj *o);
int func_0203e71c(CriObj *o);
int func_0203e724(CriObj *o, int i);
void CriObjSaveSlotValues(CriObj *o);
void CriObjRestoreSlotValues(CriObj *o);
int CriObjGetState(CriObj *o);
void CriObjSetInput(CriObj *o, int a, int b);
void StartCriObj(CriObj *o);
void StopCriObj(CriObj *o);
void func_0203e918(CriObj *o);
int func_0203e944(CriObj *o);
int func_0203e94c(CriObj *o);

#endif
