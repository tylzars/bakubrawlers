typedef struct Dec {
    char sign;
    unsigned char unk1;
    short exp;
    unsigned char len;
    unsigned char text[33];
} Dec;

typedef struct DecForm {
    unsigned char mode;
    short ndigits;
} DecForm;

extern int GetSignBit(double);
extern int ClassifyDouble(double);
extern double frexp(double, int *);
extern double scalbn(double, int);
extern unsigned long long _ll_ufrom_d(double);
extern int CountSetBits64(unsigned long long);
extern float data_020a5074;
extern double copysign(double, double);
extern double pow(double, double);

int GetRoundDirection(Dec *d, int n) {
    unsigned char *p = &d->text[n];
    unsigned char *end;
    if (d->text[n] > 5) {
        return 1;
    }
    if (d->text[n] < 5) {
        return -1;
    }
    p++;
    end = d->text + d->len;
    while (p < end) {
        if (*p != 0) {
            return 1;
        }
        p++;
    }
    return (d->text[n - 1] & 1) ? 1 : -1;
}

void RoundUpDigits(Dec *d, int n) {
    unsigned char *p = d->text + n;
    int carry = 0;
    p--;
    while (1) {
        if (*p < 9) {
            (*p)++;
            return;
        }
        if (p == d->text) {
            *p = 1;
            d->exp++;
            return;
        }
        *p-- = 0;
    }
}

/* Does nothing unless 0 < n < d->len. */
void RoundDec(Dec *d, int n) {
    if (n <= 0) {
        return;
    }
    if (n >= d->len) {
        return;
    }
    {
        int r = GetRoundDirection(d, n);
        d->len = n;
        if (r < 0) {
            return;
        }
        RoundUpDigits(d, n);
    }
}

/* sign is always 0; v == 0 gives len 0 and exp -1. */
void U64ToDec(Dec *d, unsigned long long v) {
    int i, j;
    d->sign = 0;
    d->len = 0;
    if (v != 0) {
        do {
            int k = d->len++;
            d->text[k] = (unsigned char) (v % 10);
            v = v / 10;
        } while (v != 0);
    }
    {
        unsigned char *a = d->text;
        unsigned char *b = a + d->len - 1;
        while (a < b) {
            unsigned char t = *b;
            unsigned char u = *a;
            *a++ = t;
            *b-- = u;
        }
    }
    d->exp = d->len - 1;
}

/* res->sign is set to 0: the signs are not multiplied. */
void MultiplyDec(Dec *res, const Dec *a, const Dec *b) {
    unsigned char buf[64];
    unsigned int sum = 0;
    int n = a->len + b->len - 1;
    unsigned char *p = buf + n + 1;
    unsigned char *end = p;
    int k;

    res->sign = 0;
    while (n > 0) {
        int i = b->len - 1;
        int j = n - i - 1;
        int cnt;
        const unsigned char *pa, *pb;
        if (j < 0) {
            j = 0;
            i = n - 1;
        }
        pa = &a->text[j];
        pb = &b->text[i];
        cnt = i + 1;
        if (cnt > a->len - j) {
            cnt = a->len - j;
        }
        while (cnt > 0) {
            sum += *pa * *pb;
            pa++;
            pb--;
            cnt--;
        }
        n--;
        *--p = sum % 10;
        sum /= 10;
    }
    res->exp = a->exp + b->exp;
    if (sum != 0) {
        *--p = sum;
        res->exp++;
    }
    for (k = 0; k < 32 && p < end; k++) {
        res->text[k] = *p;
        p++;
    }
    res->len = k;
    if (p >= end) {
        return;
    }
    if (*p < 5) {
        return;
    }
    if (*p == 5) {
        const unsigned char *q = p + 1;
        while (q < end) {
            if (*q != 0) {
                goto up;
            }
            q++;
        }
        if (!(p[-1] & 1)) {
            return;
        }
    }
up:
    RoundUpDigits(res, res->len);
}

/* sign is set to 0. The tail tests compare a character with 5, so any string longer than 32 digits rounds up. */
void StringToDec(Dec *d, const char *s, short exp) {
    int i;
    d->exp = exp;
    d->sign = 0;
    for (i = 0; i < 32 && *s != 0; i++) {
        d->text[i] = *s++ - '0';
    }
    d->len = i;
    if (*s == 0) {
        return;
    }
    if (*s < 5) {
        return;
    }
    if (*s <= 5) {
        const char *p = s + 1;
        for (; *p != 0; p++) {
            if (*p != '0') {
                goto up;
            }
        }
        if (!(d->text[i - 1] & 1)) {
            return;
        }
    }
up:
    RoundUpDigits(d, d->len);
}

void SetDigitsPow2(Dec *d, int n) {
    Dec b, a;
    switch (n) {
        case -64:
            StringToDec(d, "542101086242752217003726400434970855712890625", -20);
            return;
        case -53:
            StringToDec(d, "11102230246251565404236316680908203125", -16);
            return;
        case -32:
            StringToDec(d, "23283064365386962890625", -10);
            return;
        case -16:
            StringToDec(d, "152587890625", -5);
            return;
        case -8:
            StringToDec(d, "390625", -3);
            return;
        case -7:
            StringToDec(d, "78125", -3);
            return;
        case -6:
            StringToDec(d, "15625", -2);
            return;
        case -5:
            StringToDec(d, "3125", -2);
            return;
        case -4:
            StringToDec(d, "625", -2);
            return;
        case -3:
            StringToDec(d, "125", -1);
            return;
        case -2:
            StringToDec(d, "25", -1);
            return;
        case -1:
            StringToDec(d, "5", -1);
            return;
        case 0:
            StringToDec(d, "1", 0);
            return;
        case 1:
            StringToDec(d, "2", 0);
            return;
        case 2:
            StringToDec(d, "4", 0);
            return;
        case 3:
            StringToDec(d, "8", 0);
            return;
        case 4:
            StringToDec(d, "16", 1);
            return;
        case 5:
            StringToDec(d, "32", 1);
            return;
        case 6:
            StringToDec(d, "64", 1);
            return;
        case 7:
            StringToDec(d, "128", 2);
            return;
        case 8:
            StringToDec(d, "256", 2);
            return;
    }
    SetDigitsPow2(&b, (n + (int) ((n & 0x80000000) >> 31)) >> 1);
    MultiplyDec(d, &b, &b);
    if (n & 1) {
        a = *d;
        if (n > 0) {
            StringToDec(&b, "2", 0);
        } else {
            StringToDec(&b, "5", -1);
        }
        MultiplyDec(d, &a, &b);
    }
}

/* Compares magnitudes: the signs are not read. */
int IsDecEqual(const Dec *a, const Dec *b) {
    int i, m;
    int la;
    if (a->text[0] == 0) {
        return b->text[0] == 0;
    }
    if (b->text[0] == 0) {
        return a->text[0] == 0;
    }
    if (a->exp == b->exp) {
        la = a->len;
        m = la;
        if (la > b->len) {
            m = b->len;
        }
        for (i = 0; i < m; i++) {
            if (a->text[i] != b->text[i]) {
                return 0;
            }
        }
        if (m == la) {
            a = b;
        }
        for (; i < a->len; i++) {
            if (a->text[i] != 0) {
                return 0;
            }
        }
        return 1;
    }
    return 0;
}

/* 1 when |a| < |b|: the signs are not read. */
int IsDecLess(const Dec *a, const Dec *b) {
    int i, m;
    if (a->text[0] == 0) {
        return b->text[0] != 0;
    }
    if (b->text[0] == 0) {
        return 0;
    }
    if (a->exp == b->exp) {
        m = a->len;
        if (m > b->len) {
            m = b->len;
        }
        for (i = 0; i < m; i++) {
            if (a->text[i] < b->text[i]) {
                return 1;
            }
            if (b->text[i] < a->text[i]) {
                return 0;
            }
        }
        if (m == a->len && i < b->len) {
            for (; i < b->len; i++) {
                if (b->text[i] != 0) {
                    return 1;
                }
            }
        }
        return 0;
    }
    return a->exp < b->exp;
}

void func_0201caf8(Dec *res, const Dec *a, const Dec *b) {
    int e1, m, diff;
    unsigned char *base;
    const unsigned char *bbase;
    unsigned char *p;
    int lower, n1, la;
    const unsigned char *q;
    unsigned char *end;
    int t, lb;
    const unsigned char *q0;
    unsigned char *r;

    *res = *a;
    if (b->text[0] == 0) {
        return;
    }
    la = res->len;
    lb = b->len;
    e1 = res->exp;
    m = la;
    if (la < lb) {
        m = lb;
    }
    diff = e1 - b->exp;
    m += diff;
    if (m > 32) {
        m = 32;
    }
    while (la < m) {
        res->len++;
        res->text[la] = 0;
        la = res->len;
    }
    base = res->text;
    p = base + m;
    t = b->len + diff;
    if (t < m) {
        p = base + t;
    }
    bbase = b->text;
    q = bbase + (p - base - diff);
    q0 = q;
    while (p > base && q > bbase) {
        --p;
        --q;
        if (*p < *q) {
            r = p - 1;
            if (p[-1] == 0) {
                do {
                    --r;
                } while (*r == 0);
            }
            if (r != p) {
                do {
                    --*r;
                    ++r;
                    *r += 10;
                } while (r != p);
            }
        }
        *p = *p - *q;
    }
    lb = b->len;
    n1 = q0 - bbase;
    if (n1 < lb) {
        lower = 0;
        if (*q0 < 5) {
            lower = 1;
        } else if (*q0 == 5) {
            const unsigned char *send = b->text + lb;
            const unsigned char *s = q0 + 1;
            for (; s < send; s++) {
                if (*s != 0) {
                    goto fin;
                }
            }
            p = base + n1 + diff - 1;
            if (*p & 1) {
                lower = 1;
            }
        }
        if (lower) {
            if (*p < 1) {
                r = p - 1;
                if (p[-1] == 0) {
                    do {
                        --r;
                    } while (*r == 0);
                }
                if (r != p) {
                    do {
                        --*r;
                        ++r;
                        *r += 10;
                    } while (r != p);
                }
            }
            --*p;
        }
    }
fin:
    r = base;
    while (*r == 0) {
        r++;
    }
    if (r > base) {
        int cnt = (unsigned char) (r - base);
        res->exp -= cnt;
        end = base + res->len;
        if (r < end) {
            do {
                *base = *r;
                base++;
                r++;
            } while (r < end);
        }
        res->len -= cnt;
    }
    base = res->text;
    end = base + res->len;
    if (end > base) {
        do {
            --end;
            if (*end != 0) {
                break;
            }
        } while (end > base);
    }
    res->len = end - base + 1;
}

/* NaN and infinity come back as one character, 'N' or 'I', in text[0], not a digit value. */
void DoubleToDec(Dec *d, double x) {
    char sign = GetSignBit(x) != 0;
    Dec iv, p2;
    int e, n;
    double f, t;
    unsigned long long bits;

    if (x == 0.0) {
        d->sign = sign;
        d->exp = 0;
        d->len = 1;
        d->text[0] = 0;
        return;
    }
    if (ClassifyDouble(x) <= 2) {
        d->sign = sign;
        d->exp = 0;
        d->len = 1;
        d->text[0] = (ClassifyDouble(x) == 1) ? 'N' : 'I';
        return;
    }
    if (sign) {
        x = -x;
    }
    f = frexp(x, &e);
    t = f;
    bits = *(unsigned long long *) &t | 0x0010000000000000ULL;
    n = 53 - CountSetBits64((bits & -bits) - 1);
    SetDigitsPow2(&p2, e - n);
    U64ToDec(&iv, _ll_ufrom_d(scalbn(f, n)));
    MultiplyDec(d, &iv, &p2);
    d->sign = sign;
}

void DoubleToAsciiDigits(const DecForm *form, double x, Dec *d) {
    int digits = form->ndigits;
    int i;
    DoubleToDec(d, x);
    if (d->text[0] > 9) {
        return;
    }
    if (digits > 32) {
        digits = 32;
    }
    RoundDec(d, digits);
    while (d->len < digits) {
        d->text[d->len++] = 0;
    }
    d->exp -= d->len - 1;
    for (i = 0; i < d->len; i++) {
        d->text[i] += '0';
    }
}

double data_020a52e0[8] = {10.0, 100.0, 1000.0, 10000.0, 100000.0, 1000000.0, 10000000.0, 100000000.0};

double DecToDouble(Dec *d) {
    Dec dd, lim, cur, cur2, d1, d2;
    double r;
    double acc;
    double bits;
    unsigned long long *pb;
    unsigned char *p, *end, *q;
    int e, closer, down;
    double t, s;

    if (d->len == 0) {
        return copysign(0.0, d->sign == 0 ? 1.0 : -1.0);
    }
    switch (d->text[0]) {
        case '0':
            return copysign(0.0, d->sign == 0 ? 1.0 : -1.0);
        case 'I':
            return copysign((double) data_020a5074, d->sign == 0 ? 1.0 : -1.0);
        case 'N': {
            unsigned long long *q = (unsigned long long *) &r;
            *q = 0x7ff0000000000000ULL;
            if (d->sign) {
                *q |= 0x8000000000000000ULL;
            }
            *q |= 0x0008000000000000ULL;
            return r;
        }
    }
    dd = *d;
    q = dd.text;
    end = q + dd.len;
    while (q < end) {
        *q = *q - '0';
        q++;
    }
    dd.exp += dd.len - 1;
    e = dd.exp;
    StringToDec(&lim, "179769313486231580793728714053034151", 0x134);
    if (IsDecLess(&lim, &dd)) {
        return copysign((double) data_020a5074, d->sign == 0 ? 1.0 : -1.0);
    }
    q = dd.text;
    p = q + 1;
    acc = (double) *q;
    while (p < end) {
        int n, i;
        unsigned val = 0;
        n = (end - p) % 8;
        if (n == 0) {
            n = 8;
        }
        for (i = 0; i < n; i++) {
            val = val * 10 + *p++;
        }
        t = acc * data_020a52e0[n - 1];
        s = t + (double) val;
        if (val != 0 && t == s) {
            break;
        }
        acc = s;
        e -= n;
    }
    if (e < 0) {
        s = pow(5.0, (double) (-e));
        acc = acc / s;
    } else {
        s = pow(5.0, (double) e);
        acc = acc * s;
    }
    acc = scalbn(acc, e);
    if (ClassifyDouble(acc) == 2) {
        *(unsigned long long *) &acc = 0x7fefffffffffffffULL;
    }
    pb = (unsigned long long *) &bits;
    closer = 0;
    DoubleToDec(&cur, acc);
    if (IsDecEqual(&cur, &dd) == 0) {
        if (IsDecLess(&cur, &dd)) {
            closer = 1;
        }
        bits = acc;
        down = closer == 0;
        for (;;) {
            if (!down) {
                (*pb)++;
                if (ClassifyDouble(bits) == 2) {
                    goto done;
                }
            } else {
                (*pb)--;
            }
            DoubleToDec(&cur2, bits);
            if (closer) {
                if (IsDecLess(&cur2, &dd) == 0) {
                    goto bracket;
                }
            }
            if (!closer && IsDecLess(&dd, &cur2) == 0) {
                Dec *tmp = &d1;
                double tb;
                *tmp = cur;
                cur = cur2;
                cur2 = *tmp;
                tb = acc;
                acc = bits;
                bits = tb;
                goto bracket;
            }
            cur = cur2;
            acc = bits;
        }
    bracket:
        func_0201caf8(&d1, &dd, &cur);
        func_0201caf8(&d2, &cur2, &dd);
        if (IsDecEqual(&d1, &d2)) {
            if ((*(unsigned long long *) &acc & 1) != 0) {
                acc = bits;
            }
        } else if (IsDecLess(&d1, &d2) == 0) {
            acc = bits;
        }
    }
done:
    if (dd.sign) {
        acc = -acc;
    }
    return acc;
}
