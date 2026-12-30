/* MSL string / mem / wchar helpers */

typedef unsigned short wchar_t_;
typedef unsigned int size_t_;
typedef unsigned short u16_;

typedef struct CharConv {
    int (*mbtowc)(wchar_t_ *, const char *, size_t_);
    int (*wctomb)(char *, wchar_t_);
} CharConv;

typedef struct LocaleTime {
    char *ampm;
    char *dateTime;
    char *time12;
    char *date;
    char *time;
    char *days;
    char *months;
    char *zone;
} LocaleTime;

typedef struct LocaleCollate {
    int first;
    int count;
    int unk08;
    u16_ *weights;
} LocaleCollate;

typedef struct Locale {
    LocaleTime *mTime;
    LocaleCollate *mSort;
    CharConv *conv;
} Locale;

extern float gFloatNan;
extern Locale sLocale;

extern void strncpy(char *, const char *, size_t_);
extern void FillBytes(void *, int, size_t_);

/* population count */
unsigned CountSetBits(unsigned x) {
    x = x - ((x >> 1) & 0x55555555);
    x = (x & 0x33333333) + ((x >> 2) & 0x33333333);
    x = (x + (x >> 4)) & 0x0f0f0f0f;
    x = x + (x >> 8);
    x = x + (x >> 16);
    return x & 0xff;
}

/* strcpy */
char *CopyString(char *dst, const char *src) {
    char *ret = dst;
    while (*src) {
        *dst++ = *src++;
    }
    *dst = 0;
    return ret;
}

/* strlen */
int GetStringLength(const char *str) {
    int n = 0;
    while (str[n]) {
        n++;
    }
    return n;
}

/* the quiet NaN constant as a double; the NAN(...) text argument is ignored */
double nan(const char *tag) {
    return gFloatNan;
}

int mbtowc(wchar_t_ *pwc, const char *src, size_t_ size) {
    return sLocale.conv->mbtowc(pwc, src, size);
}

/* mbtowc */
int MbtowcSingleByte(wchar_t_ *pwc, const char *src, size_t_ size) {
    if (src == 0) {
        return 0;
    }
    if (size == 0) {
        return -1;
    }
    if (pwc) {
        *pwc = *(unsigned char *) src;
    }
    if (*src == 0) {
        return 0;
    }
    return 1;
}

int wctomb(char *dst, wchar_t_ wc) {
    if (dst == 0) {
        return 0;
    }
    *dst = wc;
    return 1;
}

int WcToMbLocale(char *dst, wchar_t_ wc) {
    return sLocale.conv->wctomb(dst, wc);
}

/* converts the wide string src into dst through the locale's wctomb (wctomb here: the low byte,
   one byte per character), stopping before a character that would pass n bytes. At the wide NUL it writes
   dst[len] = 0 even when len == n (one byte past n). Returns the byte count, 0 for a null dst or src, never an
   error. */
size_t_ wcstombs(char *dst, const wchar_t_ *src, size_t_ size) {
    char tmp[4];
    size_t_ len = 0;
    size_t_ cl;
    if (dst == 0 || src == 0) {
        return 0;
    }
    while (1) {
        if (*src == 0) {
            dst[len] = 0;
            break;
        }
        cl = WcToMbLocale(tmp, *src++);
        if (len + cl > size) {
            break;
        }
        strncpy(dst + len, tmp, cl);
        len += cl;
        if (len > size) {
            break;
        }
    }
    return len;
}

/* forward byte copy */
void *CopyBytes(void *dst, const char *src, size_t_ size) {
    char *d = dst;
    if (size) {
        do {
            *d++ = *src++;
        } while (--size);
    }
    return dst;
}

void *memset(void *dst, int value, size_t_ size) {
    FillBytes(dst, value, size);
    return dst;
}

void *memchr(const void *src, int value, size_t_ size) {
    const unsigned char *s = src;
    unsigned char ch = value;
    if (size) {
        do {
            if (*s++ == ch) {
                return (void *) (s - 1);
            }
        } while (--size);
    }
    return 0;
}

int memcmp(const void *lhs, const void *rhs, size_t_ size) {
    const unsigned char *p = lhs, *q = rhs;
    if (size) {
        do {
            if (*p++ != *q++) {
                return (p[-1] < q[-1]) ? -1 : 1;
            }
        } while (--size);
    }
    return 0;
}

/* fill memory with a byte */
void FillBytes(void *dst, int val, size_t_ size) {
    unsigned char *p = dst;
    unsigned v = (unsigned char) val;
    if (size >= 32) {
        unsigned a = -(unsigned) p & 3;
        if (a) {
            size -= a;
            do {
                *p++ = (unsigned char) v;
            } while (--a);
        }
        if (v) {
            v = (v << 24) | (v << 16) | (v << 8) | v;
        }
        {
            unsigned blocks = size >> 5;
            unsigned *wp = (unsigned *) p;
            if (blocks) {
                do {
                    wp[0] = v;
                    wp[1] = v;
                    wp[2] = v;
                    wp[3] = v;
                    wp[4] = v;
                    wp[5] = v;
                    wp[6] = v;
                    wp[7] = v;
                    wp += 8;
                } while (--blocks);
            }
            blocks = (size & 0x1f) >> 2;
            if (blocks) {
                do {
                    *wp++ = v;
                } while (--blocks);
            }
            p = (unsigned char *) wp;
        }
        size &= 3;
    }
    if (size == 0) {
        return;
    }
    do {
        *p++ = (unsigned char) v;
    } while (--size);
}
