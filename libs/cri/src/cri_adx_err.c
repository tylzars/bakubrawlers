#include "cri_obj_b.h"

#include "cri_state.h"

typedef struct CriErrCb {
    void (*fn)(int, char *);
    int arg;
} CriErrCb;
extern CriErrCb data_02215c7c;       /* error callback + user arg */
extern char data_02215ca4[0x100];    /* message buffer */
extern char data_02215c84[];         /* scratch digits */

extern void *memset(void *, int, int);
extern int func_02015a50(const char *);
extern void CriSendFormattedText(const char *);
extern void CriCopyStringN(char *, int, const char *, int);
extern void CriAppendStringN(char *, int, const char *, int);

char data_02215ca4[0x100];
char data_02215c84[32];
CriErrCb data_02215c7c;

/* Same body as func_02040140. */
void func_02040110(void) {
    memset(data_02215ca4, 0, 0x100);
    data_02215c7c.fn = 0;
    data_02215c7c.arg = 0;
}

/* Same body as func_02040110. */
void func_02040140(void) {
    memset(data_02215ca4, 0, 0x100);
    data_02215c7c.fn = 0;
    data_02215c7c.arg = 0;
}

void SendErr(const char *msg) {
    if (msg == 0) {
        CriSendFormattedText("Error");
        return;
    }
    CriCopyStringN(data_02215ca4, 0x100, msg, 0xff);
    if (data_02215c7c.fn != 0) {
        data_02215c7c.fn(data_02215c7c.arg, data_02215ca4);
    }
    CriSendFormattedText(data_02215ca4);
}

void SendErrConcat(const char *a, const char *b) {
    if (a == 0 || b == 0) {
        CriSendFormattedText("Error");
        return;
    }
    CriCopyStringN(data_02215ca4, 0x100, a, 0xff);
    CriAppendStringN(data_02215ca4, 0x100, b, 0xff);
    if (data_02215c7c.fn != 0) {
        data_02215c7c.fn(data_02215c7c.arg, data_02215ca4);
    }
    CriSendFormattedText(data_02215ca4);
}

void func_02040244(int val, char *buf, int size) {
    int i = 0;
    int n, k;
    do {
        buf[i] = val % 10;
        val = val / 10;
        if (val == 0) {
            buf[i] = 0;
            break;
        }
        i++;
    } while (i < 0x20);
    n = func_02015a50(data_02215c84);
    if (n >= size - 1) {
        n = size - 1;
    }
    k = 0;
    if (n > 0) {
        do {
            buf[k] = data_02215c84[n - 1 - k];
            k++;
        } while (k < n);
    }
    buf[k] = 0;
}

void func_020402f0(int a, int b, char *buf, int size) {
    int n;
    func_02040244(a, buf, size);
    CriAppendStringN(buf, size, " ", size - func_02015a50(buf) - 1);
    n = func_02015a50(buf);
    func_02040244(b, buf + n, 4 - func_02015a50(buf));
}

int data_020aca40 = 1;
