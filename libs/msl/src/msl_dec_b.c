typedef struct Dec {
    char sign;
    unsigned char unk1;
    short exp;
    unsigned char len;
    unsigned char text[33];
} Dec;

extern void StringToDec(Dec *, const char *, short);
extern void MultiplyDec(Dec *, const Dec *, const Dec *);

void func_0201c5b4(Dec *d, int n) {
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
    func_0201c5b4(&b, (n + (int) ((n & 0x80000000) >> 31)) >> 1);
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
