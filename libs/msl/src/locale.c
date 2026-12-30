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
    LocaleTime *unk0;
    LocaleCollate *unk4;
    CharConv *conv;
} Locale;

extern int func_02012384(wchar_t_ *, const char *, size_t_);
extern int func_020123bc(char *, wchar_t_);
extern u16_ data_020a51e0[96];

CharConv data_020a5094 = {func_02012384, func_020123bc};
LocaleCollate data_020a509c = {32, 110, 0, data_020a51e0};
LocaleTime data_020a50ac = {"AM|PM",
                            "%a %b %e %T %Y",
                            "%I:%M:%S %p",
                            "%m/%d/%y",
                            "%T",
                            "Sun|Sunday|Mon|Monday|Tue|Tuesday|Wed|Wednesday|Thu|Thursday|Fri|Friday|Sat|Saturday",
                            "Jan|January|Feb|February|Mar|March|Apr|April|May|May|Jun|June|Jul|July|Aug|August|Sep|"
                            "September|Oct|October|Nov|November|Dec|December",
                            ""};

Locale data_020a50d8 = {&data_020a50ac, &data_020a509c, &data_020a5094};
