#ifndef WM_DEV_H
#define WM_DEV_H
typedef unsigned char u8; typedef unsigned short u16; typedef unsigned int u32;
typedef signed short s16; typedef signed int s32; typedef int BOOL;

#include <nitro/private/sdk.h>
#include <nitro/private/wm_work.h>

typedef struct { u16 mIdHalfword; u8 pad2[3]; struct { u8 mIsAgbCartridge : 1; u8 mDetectPullOut : 1; } b; u16 pad6; u32 mIdWord; } CtrdgInfo;

typedef struct { u8 pad[5]; u8 f0 : 1; u8 f1 : 1; } CtrdgBits;

extern void DC_InvalidateRange(void *p, u32 n);
extern void DC_StoreRange(void *p, u32 n);
extern void MI_CpuCopy8(const void *srcp, void *dstp, u32 size);
extern void MIi_CpuCopy16(const void *src, void *dst, u32 size);
extern void MIi_CpuCopy32(const void *s, void *d, u32 n);
extern void MI_CpuFill8(void *dstp, u8 data, u32 size);
extern void MIi_CpuClear16(u16 data, void *dest, u32 size);
extern void MIi_CpuClear32(u32 v, void *d, u32 n);
extern void MIi_CpuClearFast(u32 v, void *d, u32 n);
extern void CpuSet(void *src, void *dst, u32 ctl);
extern void OS_GetMacAddress(u8 *macAddress);
extern int WM_Finish(void);
extern WMWork *GetSystemWork(void);
extern int WMi_CheckInitialized(void);
extern int WMi_CheckIdle(void);
extern int WMi_CheckStateEx(int n, ...);
extern int WM_Init(void *buf, u32 dma);
extern void WMi_SetCallbackTable(u32 idx, WMCb cb);
extern int WMi_SendCommand(u32 cmd, u16 argc, ...);
extern int WMi_SendCommandDirect(void *src, u32 len);
extern unsigned CountSetBits(unsigned a);
extern void RTC_Init(void);
extern int RTC_GetTime(u32 *p);

extern void WmClearFifoRecvFlag(void);
extern u16 WM_GetAID(void);
extern u16 WM_GetConnectedAIDs(void);
extern int WM_SetPortCallback(u32 idx, WMCb cb, u32 arg);
extern int WM_GetMPSendBufferSize(void);
extern int WM_GetMPReceiveBufferSize(void);
extern void WmDataSharingSetDataCallback(u16 *m);
extern void WmDataSharingReceiveCallback_Parent(WMInd *m);
extern void WmDataSharingReceiveCallback_Child(WMInd *m);
extern int WM_SetMPDataToPortEx(WMCb cb, void *a, void *buf, u32 size, u16 x, u16 y, u16 z);
extern void WmDataSharingReceiveData(u8 *buf, u32 idx, void *src);
extern void WmDataSharingSendDataSet(u8 *buf, int flag);
extern u8 *WmGetSharedDataAddress(u8 *buf, u32 mask, u8 *base, u32 aid);
extern u8 *WM_GetSharedDataAddress(u8 *buf, u16 *dataSet, u32 aid);
extern int CTRDGi_IsAgbCartridgeAtInit(void);
extern int CTRDG_IsExisting(void);
extern int WmSetMpParameter(WMCb cb, void *param);
extern int WMi_StartMP(WMCb cb, u32 recvBuf, int recvBufSize, u32 sendBuf, u16 sendBufSize, void *param);
extern int WMi_StartParentEx(WMCb cb, int x);
extern int SendWmInitializeRequest(WMCb cb, int callback, int dmaNo, int flags);
#endif
