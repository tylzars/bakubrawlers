#include <nitro/private/rtcdev.h>

typedef struct RTCDate {
    s32 year, month, day, week;
} RTCDate;
typedef struct RTCTime {
    s32 hour, minute, second;
} RTCTime;
typedef struct RTCDateTime {
    RTCDate date;
    RTCTime time;
} RTCDateTime;
typedef void (*RTCCallback)(u32 result, void *arg);

typedef struct RTCWork {
    u16 init;        // 0x00
    u16 pad;
    u32 f04, f08;
    u32 busy;        // 0x0c
    RTCCallback cb;  // 0x10
    void *mBuffer;        // 0x14 date/time out
    void *mTimeBuffer;        // 0x18 time out (date+time commands)
    void *arg;       // 0x1c
    u32 command;     // 0x20
    u32 index;       // 0x24
    void (*alarmCb)(void); // 0x28
    u32 result;      // 0x2c
} RTCWork;

extern RTCWork gClockRequest;
extern vu32 gClockRequestBusy;
typedef struct {
    u32 year : 8;
    u32 month : 5;
    u32 : 3;
    u32 day : 6;
    u32 : 10;
} RTCRawDate;
typedef struct {
    u32 hour : 6;
    u32 : 2;
    u32 minute : 7;
    u32 : 1;
    u32 second : 7;
    u32 : 9;
} RTCRawTime;
typedef struct {
    u16 mode : 4;
    u16 : 2;
    u16 flag : 1;
    u16 : 9;
} RTCRawStat;
typedef struct {
    u32 week : 3;
    u32 : 4;
    u32 mWeekFlag : 1;
    u32 hour : 6;
    u32 : 1;
    u32 mHourFlag : 1;
    u32 minute : 7;
    u32 mMinuteFlag : 1;
    u32 : 8;
} RTCRawAlarm;
#define RAW_DATE ((RTCRawDate *) 0x027ffde8)
#define RAW_TIME ((RTCRawTime *) 0x027ffdec)
#define RAW_STAT ((RTCRawStat *) 0x027ffdea)
#define RAW_ALARM ((RTCRawAlarm *) 0x027ffdec)

u32 BcdToInt(u32 bcd);
u32 RTC_GetDayOfWeek(RTCDate *date);
BOOL RTCi_ReadRawTimeAsync(void);
BOOL RTCi_WriteRawStatus2Async(void);
void RtcStoreResult(u32 result, void *arg);
void RtcWaitNotBusy(void);
void RtcFifoReceive(int tag, u32 data, BOOL err);
extern int PM_GetLCDPower(void);
extern int PM_SetLCDPower(int a);

void PrepareLcdForPowerOff(void) {
    OS_SpinWait(0x360000);
    if (PM_GetLCDPower() == 1) {
        return;
    }
    while (PM_SetBackLight(2, 0)) {
        OS_SpinWait(0xa3a47);
    }
    while (!PM_SetLCDPower(1)) {
        OS_SpinWait(10);
    }
}

void RTC_Init(void) {
    if (gClockRequest.init != 0) {
        return;
    }
    gClockRequest.init = 1;
    gClockRequest.busy = 0;
    gClockRequest.cb = 0;
    gClockRequest.alarmCb = 0;
    gClockRequest.mBuffer = 0;
    gClockRequest.mTimeBuffer = 0;
    PXI_Init();
    while (!PXI_IsCallbackReady(5, 1)) {
    }
    PXI_SetFifoRecvCallback(5, RtcFifoReceive);
}

int RTC_GetTimeAsync(RTCTime *time, RTCCallback cb, void *arg) {
    u32 e = OS_DisableInterrupts();
    if (gClockRequest.busy) {
        OS_RestoreInterrupts(e);
        return 1;
    }
    gClockRequest.busy = 1;
    OS_RestoreInterrupts(e);
    gClockRequest.command = 1;
    gClockRequest.index = 0;
    gClockRequest.mBuffer = time;
    gClockRequest.cb = cb;
    gClockRequest.arg = arg;
    return RTCi_ReadRawTimeAsync() ? 0 : 3;
}

u32 RTC_GetTime(RTCTime *time) {
    u32 r = RTC_GetTimeAsync(time, (RTCCallback) RtcStoreResult, 0);
    gClockRequest.result = r;
    if (r == 0) {
        RtcWaitNotBusy();
    }
    return gClockRequest.result;
}

void RtcFifoReceive(int tag, u32 data, BOOL err) {
    u32 res;
    u8 cmd;
    u32 e2;
    if (err) {
        if (gClockRequest.index) {
            gClockRequest.index = 0;
        }
        if (gClockRequest.busy) {
            gClockRequest.busy = 0;
        }
        if (gClockRequest.cb) {
            RTCCallback cb = gClockRequest.cb;
            gClockRequest.cb = 0;
            cb(6, gClockRequest.arg);
        }
        return;
    }
    cmd = (data & 0x7f00) >> 8;
    err = data & 0xff;
    if (cmd == 0x30) {
        if (gClockRequest.alarmCb) {
            gClockRequest.alarmCb();
        }
        return;
    }
    if (err == 0) {
        res = 0;
        switch (gClockRequest.command) {
            case 0: {
                RTCDate *d = (RTCDate *) gClockRequest.mBuffer;
                d->year = BcdToInt(RAW_DATE->year);
                d->month = BcdToInt(RAW_DATE->month);
                d->day = BcdToInt(RAW_DATE->day);
                d->week = RTC_GetDayOfWeek(d);
                break;
            }
            case 1: {
                RTCTime *t = (RTCTime *) gClockRequest.mBuffer;
                t->hour = BcdToInt(RAW_TIME->hour);
                t->minute = BcdToInt(RAW_TIME->minute);
                t->second = BcdToInt(RAW_TIME->second);
                break;
            }
            case 2: {
                RTCDate *d = (RTCDate *) gClockRequest.mBuffer;
                RTCTime *t;
                d->year = BcdToInt((u8) * (vu32 *) 0x027ffde8);
                d->month = BcdToInt(RAW_DATE->month);
                d->day = BcdToInt(RAW_DATE->day);
                d->week = RTC_GetDayOfWeek(d);
                t = (RTCTime *) gClockRequest.mTimeBuffer;
                t->hour = BcdToInt(RAW_TIME->hour);
                t->minute = BcdToInt(RAW_TIME->minute);
                t->second = BcdToInt(RAW_TIME->second);
                break;
            }
            case 6: {
                s32 *p = (s32 *) gClockRequest.mBuffer;
                switch (RAW_STAT->mode) {
                    case 4:
                        *p = 1;
                        break;
                    default:
                        *p = res;
                        break;
                }
                break;
            }
            case 7: {
                s32 *p = (s32 *) gClockRequest.mBuffer;
                if (RAW_STAT->flag) {
                    *p = 1;
                } else {
                    *p = res;
                }
                break;
            }
            case 8: {
                s32 *p = (s32 *) gClockRequest.mBuffer;
                p[0] = RAW_ALARM->week;
                p[1] = BcdToInt(RAW_ALARM->hour);
                p[2] = BcdToInt(RAW_ALARM->minute);
                p[3] = res;
                if (RAW_ALARM->mWeekFlag) {
                    p[3] += 1;
                }
                if (RAW_ALARM->mHourFlag) {
                    p[3] += 2;
                }
                if (RAW_ALARM->mMinuteFlag) {
                    p[3] += 4;
                }
                break;
            }
            case 9: {
                u32 i = gClockRequest.index;
                if (i == 0) {
                    if (*(s32 *) gClockRequest.mBuffer == 1) {
                        if (RAW_STAT->mode == 4) {
                            break;
                        }
                        gClockRequest.index = i + 1;
                        RAW_STAT->mode = 4;
                        if (!RTCi_WriteRawStatus2Async()) {
                            gClockRequest.index = 0;
                            res = 3;
                        }
                    } else {
                        if (RAW_STAT->mode == 0) {
                            break;
                        }
                        gClockRequest.index = i + 1;
                        RAW_STAT->mode = 0;
                        if (!RTCi_WriteRawStatus2Async()) {
                            gClockRequest.index = 0;
                            res = 3;
                        }
                    }
                } else {
                    gClockRequest.index = 0;
                }
                break;
            }
            case 10: {
                u32 i = gClockRequest.index;
                if (i == 0) {
                    if (*(s32 *) gClockRequest.mBuffer == 1) {
                        if (RAW_STAT->flag) {
                            break;
                        }
                        gClockRequest.index = i + 1;
                        RAW_STAT->flag = 1;
                        if (!RTCi_WriteRawStatus2Async()) {
                            gClockRequest.index = 0;
                            res = 3;
                        }
                    } else {
                        if (!RAW_STAT->flag) {
                            break;
                        }
                        gClockRequest.index = i + 1;
                        RAW_STAT->flag = 0;
                        if (!RTCi_WriteRawStatus2Async()) {
                            gClockRequest.index = 0;
                            res = 3;
                        }
                    }
                } else {
                    gClockRequest.index = 0;
                }
                break;
            }
            case 3:
            case 4:
            case 5:
            case 11:
            case 12:
            case 13:
            case 14:
            case 15:
                break;
            default:
                gClockRequest.index = 0;
                res = 4;
                break;
        }
    } else {
        gClockRequest.index = 0;
        switch (err) {
            case 1:
                res = 4;
                break;
            case 2:
                res = 5;
                break;
            case 3:
                res = 1;
                break;
            case 0:
            case 4:
            default:
                res = 6;
                break;
        }
    }
    if (gClockRequest.index == 0) {
        if (gClockRequest.busy) {
            gClockRequest.busy = 0;
        }
        if (gClockRequest.cb) {
            RTCCallback cb = gClockRequest.cb;
            gClockRequest.cb = 0;
            cb(res, gClockRequest.arg);
        }
    }
}

/* 0 when any 4-bit digit is 10-15. */
u32 BcdToInt(u32 bcd) {
    int i;
    u32 r = 0;
    u32 m;
    for (i = 0; i < 8; i++) {
        if (((bcd >> (i * 4)) & 0xf) >= 10) {
            return 0;
        }
    }
    m = 1;
    for (i = 0; i < 8; i++) {
        r += m * ((bcd >> (i * 4)) & 0xf);
        m *= 10;
    }
    return r;
}

void RtcStoreResult(u32 result, void *arg) {
    gClockRequest.result = result;
}

// Not compiled: keeps the flag's address in ip and the loaded value in r0 while r1-r3 stay unused. No compiled
// function in this build that makes no call or tail jump uses ip without also using r3, and every form tried takes
// r0-r3 first: a plain while loop loads the address into r0 and the value into r1; a do/while through a pointer local
// and `register` locals give r1 and r0. Only with three arguments live across the loop did ip appear (value in ip,
// address in r3); with four, the address took ip and the value lr, which then has to be saved.
// clang-format off
asm void RtcWaitNotBusy(void) {
    ldr ip, =gClockRequestBusy
loop:
    ldr r0, [ip, #0]
    cmp r0, #1
    beq loop
    bx lr
}// clang-format on

BOOL RTCi_ReadRawTimeAsync(void) {
    return RtcFifoSend(0x12);
}
BOOL RTCi_WriteRawStatus2Async(void) {
    return RtcFifoSend(0x27);
}

BOOL RtcFifoSend(u32 cmd) {
    return PXI_SendWordByFifo(5, (cmd << 8) & 0x7f00, 0) >= 0;
}

/* 0..6: t % 7, a position in a 7-day cycle. */
u32 RTC_GetDayOfWeek(RTCDate *date) {
    s32 m;
    s32 y;
    s32 c;
    s32 yy;
    s32 t;
    s32 d;
    d = date->day;
    y = date->year + 2000;
    m = date->month - 2;
    if (m < 1) {
        y -= 1;
        m += 12;
    }
    c = y / 100;
    yy = y % 100;
    t = yy + (d + (m * 26 - 2) / 10) + yy / 4 + c / 4 + c * 5;
    return t % 7;
}

RTCWork gClockRequest;
