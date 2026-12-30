/* MSL printf core (format spec parser, integer and float conversion, formatter). */

typedef struct FmtSpec {
    unsigned char justify;   /* 0 left, 1 right, 2 right with zero fill */
    unsigned char sign;      /* 0 none, 1 '+', 2 ' ' */
    unsigned char prec_set;
    unsigned char alt;
    unsigned char len;       /* length modifier */
    unsigned char conv;      /* conversion char, 0xff if invalid */
    int width;
    int prec;
} FmtSpec;

typedef struct DecDigits {
    char sign;
    unsigned char unk1;
    short exp;
    unsigned char len;
    unsigned char text[35];
} DecDigits;

typedef struct DecForm {
    unsigned char mode;
    short ndigits;
} DecForm;

extern const unsigned short gCharTypeMap[];   /* character class table */
#define ISDIGIT(c) (((c) < 0 || (c) >= 128) ? 0 : (gCharTypeMap[c] & 8))

/* parse one conversion spec after '%'; returns the char after it */
const char *ParsePrintfSpec(const char *fmt, char **ap, FmtSpec *out) {
    FmtSpec fmtSpec;
    const char *p = fmt + 1;
    int c = fmt[1];
    int more;
    int w;
    fmtSpec.justify = 1;
    fmtSpec.sign = 0;
    fmtSpec.prec_set = 0;
    fmtSpec.alt = 0;
    fmtSpec.len = 0;
    fmtSpec.width = 0;
    fmtSpec.prec = 0;
    if (c == '%') {
        fmtSpec.conv = c;
        *out = fmtSpec;
        return p + 1;
    }
    do {
        more = 1;
        switch (c) {
            case '-':
                fmtSpec.justify = 0;
                break;
            case '+':
                fmtSpec.sign = 1;
                break;
            case ' ':
                if (fmtSpec.sign != 1) {
                    fmtSpec.sign = 2;
                }
                break;
            case '#':
                fmtSpec.alt = 1;
                break;
            case '0':
                if (fmtSpec.justify != 0) {
                    fmtSpec.justify = 2;
                }
                break;
            default:
                more = 0;
                break;
        }
        if (!more) {
            break;
        }
        c = *++p;
    } while (1);
    if (c == '*') {
        w = *(int *) ((*ap += 4) - 4);
        fmtSpec.width = w;
        if (w < 0) {
            fmtSpec.justify = 0;
            fmtSpec.width = -w;
        }
        c = *++p;
    } else {
        while (ISDIGIT(c)) {
            fmtSpec.width = fmtSpec.width * 10 + (c - '0');
            c = *++p;
        }
    }
    if (fmtSpec.width > 509) {
        fmtSpec.conv = 0xff;
        *out = fmtSpec;
        return p + 1;
    }
    if (c == '.') {
        c = *++p;
        fmtSpec.prec_set = 1;
        if (c == '*') {
            fmtSpec.prec = *(int *) ((*ap += 4) - 4);
            c = *++p;
            if (fmtSpec.prec < 0) {
                fmtSpec.prec_set = 0;
            }
        } else {
            while (ISDIGIT(c)) {
                fmtSpec.prec = fmtSpec.prec * 10 + (c - '0');
                c = *++p;
            }
        }
    }
    more = 1;
    switch (c) {
        case 'h':
            fmtSpec.len = 2;
            if (p[1] == 'h') {
                fmtSpec.len = 1;
                c = *++p;
            }
            break;
        case 'l':
            fmtSpec.len = 3;
            if (p[1] == 'l') {
                fmtSpec.len = 4;
                c = *++p;
            }
            break;
        case 'L':
            fmtSpec.len = 9;
            break;
        case 'j':
            fmtSpec.len = 6;
            break;
        case 't':
            fmtSpec.len = 8;
            break;
        case 'z':
            fmtSpec.len = 7;
            break;
        default:
            more = 0;
            break;
    }
    if (more) {
        c = *++p;
    }
    fmtSpec.conv = c;
    switch (c) {
        case 'd':
        case 'i':
        case 'o':
        case 'u':
        case 'x':
        case 'X':
            if (fmtSpec.len == 9) {
                fmtSpec.conv = 0xff;
            } else if (!fmtSpec.prec_set) {
                fmtSpec.prec = 1;
            } else if (fmtSpec.justify == 2) {
                fmtSpec.justify = 1;
            }
            break;
        case 'f':
        case 'F':
            if (fmtSpec.len == 2 || fmtSpec.len == 6 || fmtSpec.len == 7 || fmtSpec.len == 8 || fmtSpec.len == 4) {
                fmtSpec.conv = 0xff;
            } else if (!fmtSpec.prec_set) {
                fmtSpec.prec = 6;
            }
            break;
        case 'a':
        case 'A':
            if (!fmtSpec.prec_set) {
                fmtSpec.prec = 13;
            }
            if (fmtSpec.len == 2 || fmtSpec.len == 6 || fmtSpec.len == 7 || fmtSpec.len == 8 || fmtSpec.len == 4 ||
                fmtSpec.len == 1) {
                fmtSpec.conv = 0xff;
            }
            break;
        case 'g':
        case 'G':
            if (fmtSpec.prec == 0) {
                fmtSpec.prec = 1;
            }
        /* fall through */
        case 'e':
        case 'E':
            if (fmtSpec.len == 2 || fmtSpec.len == 6 || fmtSpec.len == 7 || fmtSpec.len == 8 || fmtSpec.len == 4 ||
                fmtSpec.len == 1) {
                fmtSpec.conv = 0xff;
            } else if (!fmtSpec.prec_set) {
                fmtSpec.prec = 6;
            }
            break;
        case 'p':
            fmtSpec.conv = 'x';
            fmtSpec.alt = 1;
            fmtSpec.len = 3;
            fmtSpec.prec = 8;
            break;
        case 'c':
            if (fmtSpec.len == 3) {
                fmtSpec.len = 5;
            } else if (fmtSpec.prec_set != 0 || fmtSpec.len != 0) {
                fmtSpec.conv = 0xff;
            }
            break;
        case 's':
            if (fmtSpec.len == 3) {
                fmtSpec.len = 5;
            } else if (fmtSpec.len != 0) {
                fmtSpec.conv = 0xff;
            }
            break;
        case 'n':
            if (fmtSpec.len == 9) {
                fmtSpec.conv = 0xff;
            }
            break;
        default:
            fmtSpec.conv = 0xff;
            break;
    }
    *out = fmtSpec;
    return p + 1;
}

/* integer to digits, written backwards from end; returns start (0 if too long) */
char *WriteIntDigits(int val, char *end, FmtSpec spec) {
    unsigned u, base;
    char *p;
    int digit, count;
    int neg = 0;
    u = val;
    neg = 0;
    p = end;
    *--p = 0;
    count = 0;
    if (val == 0 && spec.prec == 0 && !(spec.alt && spec.conv == 'o')) {
        return p;
    }
    switch (spec.conv) {
        case 'd':
        case 'i':
            base = 10;
            if (val < 0) {
                if (val != (int) 0x80000000) {
                    u = -val;
                }
                neg = 1;
            }
            break;
        case 'o':
            base = 8;
            spec.sign = 0;
            break;
        case 'u':
            base = 10;
            spec.sign = 0;
            break;
        case 'x':
        case 'X':
            base = 16;
            spec.sign = 0;
            break;
    }
    do {
        digit = u % base;
        u /= base;
        if (digit < 10) {
            digit += '0';
        } else {
            digit -= 10;
            if (spec.conv == 'x') {
                digit += 'a';
            } else {
                digit += 'A';
            }
        }
        *--p = digit;
        ++count;
    } while (u != 0);
    if (base == 8 && spec.alt && *p != '0') {
        *--p = '0';
        ++count;
    }
    if (spec.justify == 2) {
        spec.prec = spec.width;
        if (neg || spec.sign != 0) {
            --spec.prec;
        }
        if (base == 16 && spec.alt) {
            spec.prec -= 2;
        }
    }
    if (end - p + spec.prec > 509) {
        return 0;
    }
    while (count < spec.prec) {
        *--p = '0';
        ++count;
    }
    if (base == 16 && spec.alt) {
        *--p = spec.conv;
        *--p = '0';
    }
    if (neg) {
        *--p = '-';
    } else if (spec.sign == 1) {
        *--p = '+';
    } else if (spec.sign == 2) {
        *--p = ' ';
    }
    return p;
}

/* the same for 64-bit values */
char *WriteLongLongDigits(long long val, char *end, FmtSpec spec) {
    unsigned long long u, base;
    char *p;
    int digit, count;
    int neg = 0;
    u = val;
    neg = 0;
    p = end;
    *--p = 0;
    count = 0;
    if (val == 0 && spec.prec == 0 && !(spec.alt && spec.conv == 'o')) {
        return p;
    }
    switch (spec.conv) {
        case 'd':
        case 'i':
            base = 10;
            if (val < 0) {
                if (val != (long long) 0x8000000000000000ULL) {
                    u = -val;
                }
                neg = 1;
            }
            break;
        case 'o':
            base = 8;
            spec.sign = 0;
            break;
        case 'u':
            base = 10;
            spec.sign = 0;
            break;
        case 'x':
        case 'X':
            base = 16;
            spec.sign = 0;
            break;
    }
    do {
        digit = u % base;
        u /= base;
        if (digit < 10) {
            digit += '0';
        } else {
            digit -= 10;
            if (spec.conv == 'x') {
                digit += 'a';
            } else {
                digit += 'A';
            }
        }
        *--p = digit;
        ++count;
    } while (u != 0);
    if (base == 8 && spec.alt && *p != '0') {
        *--p = '0';
        ++count;
    }
    if (spec.justify == 2) {
        spec.prec = spec.width;
        if (neg || spec.sign != 0) {
            --spec.prec;
        }
        if (base == 16 && spec.alt) {
            spec.prec -= 2;
        }
    }
    if (end - p + spec.prec > 509) {
        return 0;
    }
    while (count < spec.prec) {
        *--p = '0';
        ++count;
    }
    if (base == 16 && spec.alt) {
        *--p = spec.conv;
        *--p = '0';
    }
    if (neg) {
        *--p = '-';
    } else if (spec.sign == 1) {
        *--p = '+';
    } else if (spec.sign == 2) {
        *--p = ' ';
    }
    return p;
}

extern void DoubleToAsciiDigits(DecForm *, double, DecDigits *);
extern double fabs(double);

/* double to "0x1.xxxp+e" (hex float), inf and nan; digits written backwards from end */
#define XB ((unsigned char *) &x)
char *WriteHexFloatDigits(double x, char *end, FmtSpec spec) {
    char *p = end;
    DecForm decForm;
    FmtSpec fmtSpec;
    DecDigits decDigits;
    unsigned char *xb;
    int i, n, bit, ex;
    double ld;
    unsigned snum;
    char *q;
    ld = x;
    if (spec.prec > 509) {
        return 0;
    }
    decForm.mode = 0;
    decForm.ndigits = 32;
    DoubleToAsciiDigits(&decForm, ld, &decDigits);
    if (0.0 == fabs(x)) {
        p = end - 6;
        __memcpy(p, "0x0p0", 6);
        return p;
    }
    if (decDigits.text[0] == 'I') {
        if (decDigits.sign) {
            p = end - 5;
            if (spec.conv == 'A') {
                __memcpy(p, "-INF", 5);
            } else {
                __memcpy(p, "-inf", 5);
            }
        } else {
            p = end - 4;
            if (spec.conv == 'A') {
                __memcpy(p, "INF", 4);
            } else {
                __memcpy(p, "inf", 4);
            }
        }
        return p;
    }
    if (decDigits.text[0] == 'N') {
        if (decDigits.sign) {
            p = end - 5;
            if (spec.conv == 'A') {
                __memcpy(p, "-NAN", 5);
            } else {
                __memcpy(p, "-nan", 5);
            }
        } else {
            p = end - 4;
            if (spec.conv == 'A') {
                __memcpy(p, "NAN", 4);
            } else {
                __memcpy(p, "nan", 4);
            }
        }
        return p;
    }
    fmtSpec.justify = 1;
    fmtSpec.sign = 1;
    fmtSpec.prec_set = 0;
    fmtSpec.alt = 0;
    fmtSpec.len = 0;
    fmtSpec.width = 0;
    fmtSpec.prec = 1;
    fmtSpec.conv = 'd';
    q = (char *) &x;
    for (i = 0; i < 4; i++) {
        char t = q[i];
        q[i] = q[7 - i];
        q[7 - i] = t;
    }
    snum = XB[0] << 25;
    snum |= XB[1] << 17;
    snum = (snum >> 21) & 0x7ff;
    ex = snum - 1023;
    p = WriteIntDigits(ex, p, fmtSpec);
    if (spec.conv == 'a') {
        *--p = 'p';
    } else {
        *--p = 'P';
    }
    xb = (unsigned char *) &x;
    bit = spec.prec * 4 + 11;
    for (n = spec.prec; n >= 1; n--) {
        unsigned char ch;
        if (bit < 64) {
            unsigned char v = xb[bit >> 3] >> (7 - (bit & 7));
            if ((bit & ~7) != ((bit - 4) & ~7)) {
                v = (v | (xb[(bit >> 3) - 1] << 8) >> (7 - (bit & 7))) & 0xff;
            }
            v &= 0xf;
            if (v < 10) {
                ch = v + '0';
            } else if (spec.conv == 'a') {
                ch = v + 'a' - 10;
            } else {
                ch = v + 'A' - 10;
            }
        } else {
            ch = '0';
        }
        *--p = ch;
        bit -= 4;
    }
    if (spec.prec != 0 || spec.alt != 0) {
        *--p = '.';
    }
    *--p = '1';
    if (spec.conv == 'a') {
        *--p = 'x';
    } else {
        *--p = 'X';
    }
    *--p = '0';
    if (decDigits.sign) {
        *--p = '-';
    } else if (spec.sign == 1) {
        *--p = '+';
    } else if (spec.sign == 2) {
        *--p = ' ';
    }
    return p;
}

/* round a decimal digit string to n digits (half to even) */
void RoundDecimalDigits(DecDigits *decDigits, int digitCount) {
    char *t;
    int len;
    char *p;
    int carry;
    int c;
    if (digitCount < 0) {
    zero:
        decDigits->exp = 0;
        decDigits->len = 1;
        decDigits->text[0] = '0';
        return;
    }
    len = decDigits->len;
    if (digitCount >= len) {
        return;
    }
    t = decDigits->text;
    p = t + digitCount + 1;
    c = (char) (*--p - '0');
    if (c == 5) {
        char *q = t + len;
        do {
            q--;
        } while (q > p && *q == '0');
        if (q == p) {
            carry = p[-1] & 1;
        } else {
            carry = 1;
        }
    } else {
        carry = c > 5;
    }
    while (digitCount != 0) {
        c = (char) (*--p - '0' + carry);
        carry = c > 9;
        if (carry != 0 || c == 0) {
            digitCount--;
        } else {
            *p = c + '0';
            break;
        }
    }
    if (carry) {
        decDigits->exp++;
        decDigits->len = 1;
        decDigits->text[0] = '1';
        return;
    }
    if (digitCount == 0) {
        goto zero;
    }
    decDigits->len = digitCount;
}

#define ISUPPER(c) (((c) < 0 || (c) >= 128) ? 0 : (gCharTypeMap[c] & 0x200))

char *FormatFloat(double x, char *end, FmtSpec spec) {
    int sign;
    int alt;
    int prec;
    int conv;
    char *p;
    char *q;
    DecForm decForm;
    DecDigits decDigits;
    int ex, n, i, k;
    char esign;
    int whole;   /* digits before the point (%f) */
    int frac;    /* digits after the point (%f) */
    alt = spec.alt;
    sign = spec.sign;
    prec = spec.prec;
    conv = spec.conv;
    if (prec > 509) {
        return 0;
    }
    decForm.mode = 0;
    decForm.ndigits = 32;
    DoubleToAsciiDigits(&decForm, x, &decDigits);
    q = decDigits.text + decDigits.len;
    while (decDigits.len > 1 && *--q == '0') {
        decDigits.len--;
        decDigits.exp++;
    }
    switch (decDigits.text[0]) {
        case '0':
            decDigits.exp = 0;
            break;
        case 'I':
            if (x < 0.0) {
                p = end - 5;
                if (ISUPPER(conv)) {
                    __memcpy(p, "-INF", 5);
                } else {
                    __memcpy(p, "-inf", 5);
                }
            } else {
                p = end - 4;
                if (ISUPPER(conv)) {
                    __memcpy(p, "INF", 4);
                } else {
                    __memcpy(p, "inf", 4);
                }
            }
            return p;
        case 'N':
            if (decDigits.sign) {
                p = end - 5;
                if (ISUPPER(conv)) {
                    __memcpy(p, "-NAN", 5);
                } else {
                    __memcpy(p, "-nan", 5);
                }
            } else {
                p = end - 4;
                if (ISUPPER(conv)) {
                    __memcpy(p, "NAN", 4);
                } else {
                    __memcpy(p, "nan", 4);
                }
            }
            return p;
    }
    p = end;
    decDigits.exp += decDigits.len - 1;
    *--p = 0;
    switch (conv) {
        case 'g':
        case 'G':
            if (decDigits.len > prec) {
                RoundDecimalDigits(&decDigits, prec);
            }
            if (decDigits.exp < -4 || decDigits.exp >= prec) {
                if (alt) {
                    prec--;
                } else {
                    prec = decDigits.len - 1;
                }
                if (spec.conv == 'g') {
                    spec.conv = 'e';
                } else {
                    spec.conv = 'E';
                }
                goto do_e;
            } else {
                if (alt) {
                    prec -= decDigits.exp + 1;
                } else {
                    prec = decDigits.len - (decDigits.exp + 1);
                    if (prec < 0) {
                        prec = 0;
                    }
                }
                goto do_f;
            }
        case 'e':
        case 'E':
        do_e:
            if (decDigits.len > prec + 1) {
                RoundDecimalDigits(&decDigits, prec + 1);
            }
            ex = decDigits.exp;
            esign = '+';
            n = 0;
            if (ex < 0) {
                ex = -ex;
                esign = '-';
            }
            while (ex != 0 || n < 2) {
                *--p = ex % 10 + '0';
                ex /= 10;
                n++;
            }
            *--p = esign;
            *--p = spec.conv;
            if ((end - p) + prec > 509) {
                return 0;
            }
            if (decDigits.len < prec + 1) {
                for (i = prec + 2 - decDigits.len; --i != 0;) {
                    *--p = '0';
                }
            }
            q = decDigits.text + decDigits.len;
            for (i = decDigits.len - 1; i != 0; i--) {
                *--p = *--q;
            }
            if (prec != 0 || alt != 0) {
                *--p = '.';
            }
            *--p = decDigits.text[0];
            if (decDigits.sign) {
                *--p = '-';
            } else if (sign == 1) {
                *--p = '+';
            } else if (sign == 2) {
                *--p = ' ';
            }
            break;
        case 'f':
        case 'F':
        do_f:
            frac = decDigits.len - decDigits.exp - 1;
            if (frac < 0) {
                frac = 0;
            }
            if (frac > prec) {
                RoundDecimalDigits(&decDigits, decDigits.len - (frac - prec));
                frac = decDigits.len - decDigits.exp - 1;
                if (frac < 0) {
                    frac = 0;
                }
            }
            whole = decDigits.exp + 1;
            if (whole < 0) {
                whole = 0;
            }
            if (whole + frac > 509) {
                return 0;
            }
            q = decDigits.text + decDigits.len;
            for (i = 0; i < prec - frac; i++) {
                *--p = '0';
            }
            for (i = 0; i < frac && i < decDigits.len; i++) {
                *--p = *--q;
            }
            for (; i < frac; i++) {
                *--p = '0';
            }
            if (prec != 0 || alt != 0) {
                *--p = '.';
            }
            if (whole != 0) {
                for (k = 0; k < whole - decDigits.len; k++) {
                    *--p = '0';
                }
                for (; k < whole; k++) {
                    *--p = *--q;
                }
            } else {
                *--p = '0';
            }
            if (decDigits.sign) {
                *--p = '-';
            } else if (sign == 1) {
                *--p = '+';
            } else if (sign == 2) {
                *--p = ' ';
            }
            break;
    }
    return p;
}

typedef unsigned int size_t_;
extern char *strchr(const char *, int);
extern size_t_ strlen(const char *);
extern void *memchr(const void *, int, size_t_);
extern int wcstombs(char *, const void *, size_t_);

// How this switch is built depends on the build host's floating-point precision; tools/build_wibo.sh pins it.
size_t_ FormatOutput(int (*cb)(void *, const char *, size_t_), void *arg, const char *fmt, char *ap) {
    int count, v, len, n;
    FmtSpec spec;
    long long ll;
    double d;
    char *s;
    const char *pct;
    char fill = ' ';
    char space;
    char buf[512];
    int total = 0;
    while (*fmt) {
        pct = strchr(fmt, '%');
        if (pct == 0) {
            n = strlen(fmt);
            total += n;
            if (n == 0) {
                break;
            }
            if (cb(arg, fmt, n)) {
                break;
            }
            return -1;
        }
        n = pct - fmt;
        total += n;
        if (n) {
            if (!cb(arg, fmt, n)) {
                return -1;
            }
        }
        fmt = ParsePrintfSpec(pct, &ap, &spec);
        switch (spec.conv) {
            case 'd':
            case 'i':
                if (spec.len == 3) {
                    v = *(int *) ((ap += 4) - 4);
                } else if (spec.len == 4) {
                    ll = *(long long *) ((ap += 8) - 8);
                } else if (spec.len == 6) {
                    ll = *(long long *) ((ap += 8) - 8);
                } else if (spec.len == 7) {
                    v = *(unsigned *) ((ap += 4) - 4);
                } else if (spec.len == 8) {
                    v = *(long *) ((ap += 4) - 4);
                } else {
                    v = *(int *) ((ap += 4) - 4);
                }
                if (spec.len == 2) {
                    v = (short) v;
                }
                if (spec.len == 1) {
                    v = (signed char) v;
                }
                if (spec.len == 4 || spec.len == 6) {
                    s = WriteLongLongDigits(ll, buf + 512, spec);
                    if (s == 0) {
                        goto bad;
                    }
                } else {
                    s = WriteIntDigits(v, buf + 512, spec);
                    if (s == 0) {
                        goto bad;
                    }
                }
                len = (buf + 511) - s;
                break;
            case 'o':
            case 'u':
            case 'x':
            case 'X':
                if (spec.len == 3) {
                    v = *(int *) ((ap += 4) - 4);
                } else if (spec.len == 4) {
                    ll = *(long long *) ((ap += 8) - 8);
                } else if (spec.len == 6) {
                    ll = *(long long *) ((ap += 8) - 8);
                } else if (spec.len == 7) {
                    v = *(unsigned *) ((ap += 4) - 4);
                } else if (spec.len == 8) {
                    v = *(long *) ((ap += 4) - 4);
                } else {
                    v = *(int *) ((ap += 4) - 4);
                }
                if (spec.len == 2) {
                    v = (unsigned short) v;
                }
                if (spec.len == 1) {
                    v = (unsigned char) v;
                }
                if (spec.len == 4 || spec.len == 6) {
                    s = WriteLongLongDigits(ll, buf + 512, spec);
                    if (s == 0) {
                        goto bad;
                    }
                } else {
                    s = WriteIntDigits(v, buf + 512, spec);
                    if (s == 0) {
                        goto bad;
                    }
                }
                len = (buf + 511) - s;
                break;
            case 'e':
            case 'E':
            case 'f':
            case 'F':
            case 'g':
            case 'G':
                if (spec.len == 9) {
                    ap += 8;
                    d = *(long double *) (ap - 8);
                } else {
                    ap += 8;
                    d = *(double *) (ap - 8);
                }
                s = FormatFloat(d, buf + 512, spec);
                if (s == 0) {
                    goto bad;
                }
                len = (buf + 511) - s;
                break;
            case 'a':
            case 'A':
                if (spec.len == 9) {
                    ap += 8;
                    d = *(long double *) (ap - 8);
                } else {
                    ap += 8;
                    d = *(double *) (ap - 8);
                }
                s = WriteHexFloatDigits(d, buf + 512, spec);
                if (s == 0) {
                    goto bad;
                }
                len = (buf + 511) - s;
                break;
            case 's':
                if (spec.len == 5) {
                    const void *w = *(const void **) ((ap += 4) - 4);
                    if (w == 0) {
                        w = L"";
                    }
                    if (wcstombs(buf, w, 512) < 0) {
                        goto bad;
                    }
                    s = buf;
                } else {
                    s = *(char **) ((ap += 4) - 4);
                }
                if (s == 0) {
                    s = "";
                }
                if (spec.alt) {
                    len = (unsigned char) *s++;
                    if (spec.prec_set) {
                        if (len > spec.prec) {
                            len = spec.prec;
                        }
                    }
                } else if (spec.prec_set) {
                    char *e;
                    len = spec.prec;
                    e = memchr(s, 0, len);
                    if (e) {
                        len = e - s;
                    }
                } else {
                    len = strlen(s);
                }
                break;
            case 'n': {
                void *p = *(void **) ((ap += 4) - 4);
                switch (spec.len) {
                    case 0:
                        *(int *) p = total;
                        break;
                    case 2:
                        *(short *) p = total;
                        break;
                    case 3:
                        *(int *) p = total;
                        break;
                    case 6:
                        *(long long *) p = total;
                        break;
                    case 7:
                        *(int *) p = total;
                        break;
                    case 8:
                        *(int *) p = total;
                        break;
                    case 4:
                        *(long long *) p = total;
                        break;
                }
                continue;
            }
            case 'c':
                s = buf;
                buf[0] = *(int *) ((ap += 4) - 4);
                len = 1;
                break;
            case '%':
                buf[0] = '%';
                s = buf;
                len = 1;
                break;
            case 0xff:
            default:
            bad:
                n = strlen(pct);
                if (n) {
                    if (!cb(arg, pct, n)) {
                        return -1;
                    }
                }
                return total + n;
        }
        count = len;
        if (spec.justify != 0) {
            fill = (spec.justify == 2) ? '0' : ' ';
            if ((*s == '+' || *s == '-' || *s == ' ') && fill == '0') {
                if (!cb(arg, s, 1)) {
                    return -1;
                }
                s++;
                len--;
            }
            if (count < spec.width) {
                do {
                    if (!cb(arg, &fill, 1)) {
                        return -1;
                    }
                } while (++count < spec.width);
            }
        }
        if (len) {
            if (!cb(arg, s, len)) {
                return -1;
            }
        }
        if (spec.justify == 0 && count < spec.width) {
            do {
                space = ' ';
                if (!cb(arg, &space, 1)) {
                    return -1;
                }
            } while (++count < spec.width);
        }
        total += count;
    }
    return total;
}

typedef struct StrWriteCtx {
    char *buf;
    size_t_ size;
    size_t_ pos;
} StrWriteCtx;

extern void *CopyBytes(void *, const void *, size_t_);

/* formatter output callback, appends to a bounded buffer */
int WriteToStrBuffer(void *arg, const char *src, size_t_ byteCount) {
    StrWriteCtx *c = arg;
    size_t_ pos = c->pos;
    size_t_ size = c->size;
    if (pos + byteCount > size) {
        byteCount = size - pos;
    }
    CopyBytes(c->buf + pos, src, byteCount);
    c->pos += byteCount;
    return 1;
}

size_t_ vsnprintf(char *buf, size_t_ size, const char *fmt, char *ap) {
    StrWriteCtx strWriteCtx;
    size_t_ n;
    strWriteCtx.buf = buf;
    strWriteCtx.size = size;
    strWriteCtx.pos = 0;
    n = FormatOutput(WriteToStrBuffer, &strWriteCtx, fmt, ap);
    if (buf == 0) {
        return n;
    }
    if (n < size) {
        buf[n] = 0;
        return n;
    }
    if (size) {
        (buf + size)[-1] = 0;
    }
    return n;
}

size_t_ vsprintf(char *buf, const char *fmt, char *ap) {
    return vsnprintf(buf, -1, fmt, ap);
}

int sprintf(char *buf, const char *fmt, ...) {
    char *ap = (char *) ((unsigned) &fmt & ~3) + 4;
    return vsnprintf(buf, -1, fmt, ap);
}
