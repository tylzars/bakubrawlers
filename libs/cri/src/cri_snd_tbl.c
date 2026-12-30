/* CRI audio: sound-library init counter, noise table generator */
#include "cri_snd_tbl.h"
#include "cri_mpa_synth.h"
#include "cri_types.h"

extern QEnt (*data_02218d08)[16];
SndGlob data_02218d0c;
extern const s16 gCriPrimeTable[];
extern signed char data_020ae2c8[];

signed char data_020ae2c8[] = "CRI-MW";
QEnt (*data_02218d08)[16];

void func_0204ab10(QEnt (*v)[16]) {
    data_02218d08 = v;
}

int func_0204ab20(int unused, QEnt (**out)[16]) {
    *out = data_02218d08;
    return 30;
}

int func_0204ab38(void) {
    data_02218d0c.cnt++;
    return 0;
}

int func_0204ab54(signed char *p, int n, s16 *o1, s16 *o2, s16 *o3) {
    s16 v2;
    s16 v1;
    s16 v3;
    int i;
    if (data_02218d0c.cnt == 0) {
        func_0204ab38();
    }
    *o1 = 0;
    *o2 = 0;
    *o3 = 0;
    if (p == 0 && n <= 0) {
        return 0;
    }
    v1 = gCriPrimeTable[256];
    for (i = 0; i < n; i++) {
        v1 = gCriPrimeTable[(v1 * gCriPrimeTable[128 + p[i]]) % 1024];
    }
    v2 = gCriPrimeTable[512];
    for (i = 0; i < n; i++) {
        v2 = gCriPrimeTable[(v2 * gCriPrimeTable[128 + p[i]]) % 1024];
    }
    v3 = gCriPrimeTable[768];
    for (i = 0; i < n; i++) {
        v3 = gCriPrimeTable[(v3 * gCriPrimeTable[128 + p[i]]) % 1024];
    }
    *o1 = v1;
    *o2 = v2;
    *o3 = v3;
    return 0;
}

int func_0204acac(s16 *a, s16 *b, s16 *c) {
    if (data_02218d0c.cnt == 0) {
        func_0204ab38();
    }
    func_0204ab54(data_020ae2c8, 6, a, b, c);
    return 0;
}

void func_0204ad00(QEnt (*v)[16]) {
    func_0204ab10(v);
}

void func_0204ad0c(int *v, int size) {
    data_02218d0c.i0c = v;
}

void func_0204ad1c(char *p, int size) {
    func_0204d814(p);
}

void func_0204ad28(char *p, int size) {
    func_0204d824(p);
}

void func_0204ad34(void) {
    if (data_02218d0c.users == 0) {
        func_0204d834();
    }
    data_02218d0c.users++;
}

void func_0204ad64(void) {
    if (--data_02218d0c.users == 0) {
        func_0204d8e4();
    }
}
