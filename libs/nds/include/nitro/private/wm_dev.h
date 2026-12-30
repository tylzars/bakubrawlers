#ifndef WM_DEV_H
#define WM_DEV_H
typedef unsigned char u8; typedef unsigned short u16; typedef unsigned int u32;
typedef signed short s16; typedef signed int s32; typedef int BOOL;

#include <nitro/private/wm_work.h>

typedef struct { u16 h0; u8 pad2[3]; struct { u8 f0 : 1; u8 f1 : 1; } b; u16 pad6; u32 w8; } CtrdgInfo;

typedef struct { u8 pad[5]; u8 f0 : 1; u8 f1 : 1; } CtrdgBits;

extern void DC_InvalidateRange(void *p, u32 n);
extern void DC_StoreRange(void *p, u32 n);
extern void MI_CpuCopy8(const void *s, void *d, u32 n);
extern void MIi_CpuCopy16(const void *s, void *d, u32 n);
extern void MIi_CpuCopy32(const void *s, void *d, u32 n);
extern void MI_CpuFill8(void *d, u8 v, u32 n);
extern void MIi_CpuClear16(u16 v, void *d, u32 n);
extern void MIi_CpuClear32(u32 v, void *d, u32 n);
extern void MIi_CpuClearFast(u32 v, void *d, u32 n);
extern u32 OS_DisableInterrupts(void);
extern void OS_RestoreInterrupts(u32 e);
extern void CpuSet(void *src, void *dst, u32 ctl);
extern void OS_Terminate(void);
extern void OS_GetMacAddress(void *p);
extern u16 OS_GetLockID(void);
extern void func_0200faf8(void);
extern WMWork *func_0200fcf4(void);
extern int func_0200fd04(void);
extern int func_0200fd20(void);
extern int func_0200fd68(int n, ...);
extern int func_0200f8e8(int a, int b);
extern void func_0200fb68(int cmd, WMCb cb);
extern int func_0200fbd8(int cmd, int n, ...);
extern int func_0200fc84(void *p, u32 n);
extern u32 CountSetBits(u32 a);
extern int RTC_Init(void);
extern int RTC_GetDate(u32 *p);
extern void func_02011c34(void *p);
extern void LockCtrdg(u16 a, void *p);
extern void func_02011c7c(void *p);
extern void UnlockCtrdg(u16 a, void *p);

extern void func_020101a8(void);
extern u16 func_020101c4(void);
extern u16 func_020101f4(void);
extern int func_02010224(u32 idx, WMCb cb, u32 arg);
extern int func_020102fc(void);
extern int func_02010368(void);
extern void func_02011450(u16 *m);
extern void func_02011528(WMInd *m);
extern void func_02011654(WMInd *m);
extern int func_02010d3c(WMCb cb, void *a, void *b, u32 size, u16 x, u16 y, u16 z);
extern void func_02011748(u8 *buf, u32 idx, void *src);
extern void func_02011814(u8 *buf, int flag);
extern u8 *func_020119bc(u8 *buf, u32 mask, u8 *base, u32 n);
extern u8 *func_02011968(u8 *buf, u16 *p, u32 n);
extern int func_02011b10(void);
extern int func_02011b28(void);
extern int func_02010c84(WMCb cb, void *p);
extern int func_02010aac(WMCb cb, u32 a, int b, u32 c, u16 e, void *f);
extern int func_02010888(WMCb cb, int x);
extern int func_02010684(WMCb cb, int b, int c, int d);
extern u8 data_020c1184[];
#endif
