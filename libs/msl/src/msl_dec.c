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
extern float gFloatInfinity;
extern double copysign(double, double);
extern double pow(double, double);

int GetRoundDirection(Dec *dec, int digitCount) {
    unsigned char *p = &dec->text[digitCount];
    unsigned char *end;
    if (dec->text[digitCount] > 5) {
        return 1;
    }
    if (dec->text[digitCount] < 5) {
        return -1;
    }
    p++;
    end = dec->text + dec->len;
    while (p < end) {
        if (*p != 0) {
            return 1;
        }
        p++;
    }
    return (dec->text[digitCount - 1] & 1) ? 1 : -1;
}

void RoundUpDigits(Dec *dec, int digitCount) {
    unsigned char *p = dec->text + digitCount;
    int carry = 0;
    p--;
    while (1) {
        if (*p < 9) {
            (*p)++;
            return;
        }
        if (p == dec->text) {
            *p = 1;
            dec->exp++;
            return;
        }
        *p-- = 0;
    }
}

/* Does nothing unless 0 < n < d->len. */
void RoundDec(Dec *dec, int digitCount) {
    if (digitCount <= 0) {
        return;
    }
    if (digitCount >= dec->len) {
        return;
    }
    {
        int roundDirection = GetRoundDirection(dec, digitCount);
        dec->len = digitCount;
        if (roundDirection < 0) {
            return;
        }
        RoundUpDigits(dec, digitCount);
    }
}

/* sign is always 0; v == 0 gives len 0 and exp -1. */
void U64ToDec(Dec *dec, unsigned long long value) {
    int i, j;
    dec->sign = 0;
    dec->len = 0;
    if (value != 0) {
        do {
            int k = dec->len++;
            dec->text[k] = (unsigned char) (value % 10);
            value = value / 10;
        } while (value != 0);
    }
    {
        unsigned char *a = dec->text;
        unsigned char *b = a + dec->len - 1;
        while (a < b) {
            unsigned char t = *b;
            unsigned char u = *a;
            *a++ = t;
            *b-- = u;
        }
    }
    dec->exp = dec->len - 1;
}

/* res->sign is set to 0: the signs are not multiplied. */
void MultiplyDec(Dec *res, const Dec *lhs, const Dec *rhs) {
    unsigned char buf[64];
    unsigned int sum = 0;
    int n = lhs->len + rhs->len - 1;
    unsigned char *p = buf + n + 1;
    unsigned char *end = p;
    int k;

    res->sign = 0;
    while (n > 0) {
        int i = rhs->len - 1;
        int j = n - i - 1;
        int cnt;
        const unsigned char *pa, *pb;
        if (j < 0) {
            j = 0;
            i = n - 1;
        }
        pa = &lhs->text[j];
        pb = &rhs->text[i];
        cnt = i + 1;
        if (cnt > lhs->len - j) {
            cnt = lhs->len - j;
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
    res->exp = lhs->exp + rhs->exp;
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
void StringToDec(Dec *dec, const char *digitString, short exp) {
    int i;
    dec->exp = exp;
    dec->sign = 0;
    for (i = 0; i < 32 && *digitString != 0; i++) {
        dec->text[i] = *digitString++ - '0';
    }
    dec->len = i;
    if (*digitString == 0) {
        return;
    }
    if (*digitString < 5) {
        return;
    }
    if (*digitString <= 5) {
        const char *p = digitString + 1;
        for (; *p != 0; p++) {
            if (*p != '0') {
                goto up;
            }
        }
        if (!(dec->text[i - 1] & 1)) {
            return;
        }
    }
up:
    RoundUpDigits(dec, dec->len);
}

void SetDigitsPow2(Dec *dec, int power) {
    Dec b, a;
    switch (power) {
        case -64:
            StringToDec(dec, "542101086242752217003726400434970855712890625", -20);
            return;
        case -53:
            StringToDec(dec, "11102230246251565404236316680908203125", -16);
            return;
        case -32:
            StringToDec(dec, "23283064365386962890625", -10);
            return;
        case -16:
            StringToDec(dec, "152587890625", -5);
            return;
        case -8:
            StringToDec(dec, "390625", -3);
            return;
        case -7:
            StringToDec(dec, "78125", -3);
            return;
        case -6:
            StringToDec(dec, "15625", -2);
            return;
        case -5:
            StringToDec(dec, "3125", -2);
            return;
        case -4:
            StringToDec(dec, "625", -2);
            return;
        case -3:
            StringToDec(dec, "125", -1);
            return;
        case -2:
            StringToDec(dec, "25", -1);
            return;
        case -1:
            StringToDec(dec, "5", -1);
            return;
        case 0:
            StringToDec(dec, "1", 0);
            return;
        case 1:
            StringToDec(dec, "2", 0);
            return;
        case 2:
            StringToDec(dec, "4", 0);
            return;
        case 3:
            StringToDec(dec, "8", 0);
            return;
        case 4:
            StringToDec(dec, "16", 1);
            return;
        case 5:
            StringToDec(dec, "32", 1);
            return;
        case 6:
            StringToDec(dec, "64", 1);
            return;
        case 7:
            StringToDec(dec, "128", 2);
            return;
        case 8:
            StringToDec(dec, "256", 2);
            return;
    }
    SetDigitsPow2(&b, (power + (int) ((power & 0x80000000) >> 31)) >> 1);
    MultiplyDec(dec, &b, &b);
    if (power & 1) {
        a = *dec;
        if (power > 0) {
            StringToDec(&b, "2", 0);
        } else {
            StringToDec(&b, "5", -1);
        }
        MultiplyDec(dec, &a, &b);
    }
}

/* Compares magnitudes: the signs are not read. */
int IsDecEqual(const Dec *dec, const Dec *other) {
    int i, m;
    int la;
    if (dec->text[0] == 0) {
        return other->text[0] == 0;
    }
    if (other->text[0] == 0) {
        return dec->text[0] == 0;
    }
    if (dec->exp == other->exp) {
        la = dec->len;
        m = la;
        if (la > other->len) {
            m = other->len;
        }
        for (i = 0; i < m; i++) {
            if (dec->text[i] != other->text[i]) {
                return 0;
            }
        }
        if (m == la) {
            dec = other;
        }
        for (; i < dec->len; i++) {
            if (dec->text[i] != 0) {
                return 0;
            }
        }
        return 1;
    }
    return 0;
}

/* 1 when |a| < |b|: the signs are not read. */
int IsDecLess(const Dec *lhs, const Dec *rhs) {
    int i, m;
    if (lhs->text[0] == 0) {
        return rhs->text[0] != 0;
    }
    if (rhs->text[0] == 0) {
        return 0;
    }
    if (lhs->exp == rhs->exp) {
        m = lhs->len;
        if (m > rhs->len) {
            m = rhs->len;
        }
        for (i = 0; i < m; i++) {
            if (lhs->text[i] < rhs->text[i]) {
                return 1;
            }
            if (rhs->text[i] < lhs->text[i]) {
                return 0;
            }
        }
        if (m == lhs->len && i < rhs->len) {
            for (; i < rhs->len; i++) {
                if (rhs->text[i] != 0) {
                    return 1;
                }
            }
        }
        return 0;
    }
    return lhs->exp < rhs->exp;
}

void SubtractDec(Dec *res, const Dec *minuend, const Dec *subtrahend) {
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

    *res = *minuend;
    if (subtrahend->text[0] == 0) {
        return;
    }
    la = res->len;
    lb = subtrahend->len;
    e1 = res->exp;
    m = la;
    if (la < lb) {
        m = lb;
    }
    diff = e1 - subtrahend->exp;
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
    t = subtrahend->len + diff;
    if (t < m) {
        p = base + t;
    }
    bbase = subtrahend->text;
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
    lb = subtrahend->len;
    n1 = q0 - bbase;
    if (n1 < lb) {
        lower = 0;
        if (*q0 < 5) {
            lower = 1;
        } else if (*q0 == 5) {
            const unsigned char *send = subtrahend->text + lb;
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
void DoubleToDec(Dec *dec, double x) {
    char sign = GetSignBit(x) != 0;
    Dec iv, p2;
    int e, n;
    double f, t;
    unsigned long long bits;

    if (x == 0.0) {
        dec->sign = sign;
        dec->exp = 0;
        dec->len = 1;
        dec->text[0] = 0;
        return;
    }
    if (ClassifyDouble(x) <= 2) {
        dec->sign = sign;
        dec->exp = 0;
        dec->len = 1;
        dec->text[0] = (ClassifyDouble(x) == 1) ? 'N' : 'I';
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
    MultiplyDec(dec, &iv, &p2);
    dec->sign = sign;
}

void DoubleToAsciiDigits(const DecForm *form, double x, Dec *dec) {
    int digits = form->ndigits;
    int i;
    DoubleToDec(dec, x);
    if (dec->text[0] > 9) {
        return;
    }
    if (digits > 32) {
        digits = 32;
    }
    RoundDec(dec, digits);
    while (dec->len < digits) {
        dec->text[dec->len++] = 0;
    }
    dec->exp -= dec->len - 1;
    for (i = 0; i < dec->len; i++) {
        dec->text[i] += '0';
    }
}

double gPowersOfTen[8] = {10.0, 100.0, 1000.0, 10000.0, 100000.0, 1000000.0, 10000000.0, 100000000.0};

double DecToDouble(Dec *dec) {
    Dec dd, lim, cur, cur2, d1, d2;
    double r;
    double acc;
    double bits;
    unsigned long long *pb;
    unsigned char *p, *end, *q;
    int e, closer, down;
    double t, s;

    if (dec->len == 0) {
        return copysign(0.0, dec->sign == 0 ? 1.0 : -1.0);
    }
    switch (dec->text[0]) {
        case '0':
            return copysign(0.0, dec->sign == 0 ? 1.0 : -1.0);
        case 'I':
            return copysign((double) gFloatInfinity, dec->sign == 0 ? 1.0 : -1.0);
        case 'N': {
            unsigned long long *q = (unsigned long long *) &r;
            *q = 0x7ff0000000000000ULL;
            if (dec->sign) {
                *q |= 0x8000000000000000ULL;
            }
            *q |= 0x0008000000000000ULL;
            return r;
        }
    }
    dd = *dec;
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
        return copysign((double) gFloatInfinity, dec->sign == 0 ? 1.0 : -1.0);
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
        t = acc * gPowersOfTen[n - 1];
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
        SubtractDec(&d1, &dd, &cur);
        SubtractDec(&d2, &cur2, &dd);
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
