#include "cri_obj_b.h"

#include "cri_state.h"
#include "cri_adx_err.h"
#include "cri_misc_tail.h"
#include "cri_err.h"

typedef struct CriErrCb {
    void (*fn)(int, char *);
    int arg;
} CriErrCb;
extern CriErrCb gCriErrCallback;       /* error callback + user arg */
extern char gCriErrMessage[0x100];    /* message buffer */
extern char gCriDigitBuf[];         /* scratch digits */

extern void *memset(void *, int, int);
extern int strlen(const char *);

char gCriErrMessage[0x100];
char gCriDigitBuf[32];
CriErrCb gCriErrCallback;

/* Same body as CriErrExit. */
void CriErrInit(void) {
    memset(gCriErrMessage, 0, 0x100);
    gCriErrCallback.fn = 0;
    gCriErrCallback.arg = 0;
}

/* Same body as CriErrInit. */
void CriErrExit(void) {
    memset(gCriErrMessage, 0, 0x100);
    gCriErrCallback.fn = 0;
    gCriErrCallback.arg = 0;
}

void SendErr(const char *msg) {
    if (msg == 0) {
        CriSendFormattedText("Error");
        return;
    }
    CriCopyStringN(gCriErrMessage, 0x100, msg, 0xff);
    if (gCriErrCallback.fn != 0) {
        gCriErrCallback.fn(gCriErrCallback.arg, gCriErrMessage);
    }
    CriSendFormattedText(gCriErrMessage);
}

void SendErrConcat(const char *prefix, const char *detail) {
    if (prefix == 0 || detail == 0) {
        CriSendFormattedText("Error");
        return;
    }
    CriCopyStringN(gCriErrMessage, 0x100, prefix, 0xff);
    CriAppendStringN(gCriErrMessage, 0x100, detail, 0xff);
    if (gCriErrCallback.fn != 0) {
        gCriErrCallback.fn(gCriErrCallback.arg, gCriErrMessage);
    }
    CriSendFormattedText(gCriErrMessage);
}

void CriIntToString(int value, char *buf, int size) {
    int i = 0;
    int length, pos;
    do {
        buf[i] = value % 10;
        value = value / 10;
        if (value == 0) {
            buf[i] = 0;
            break;
        }
        i++;
    } while (i < 0x20);
    length = strlen(gCriDigitBuf);
    if (length >= size - 1) {
        length = size - 1;
    }
    pos = 0;
    if (length > 0) {
        do {
            buf[pos] = gCriDigitBuf[length - 1 - pos];
            pos++;
        } while (pos < length);
    }
    buf[pos] = 0;
}

void CriIntPairToString(int first, int second, char *buf, int size) {
    int length;
    CriIntToString(first, buf, size);
    CriAppendStringN(buf, size, " ", size - strlen(buf) - 1);
    length = strlen(buf);
    CriIntToString(second, buf + length, 4 - strlen(buf));
}

int data_020aca40 = 1;
