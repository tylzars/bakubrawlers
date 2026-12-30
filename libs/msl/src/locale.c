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

extern int MbtowcSingleByte(wchar_t_ *, const char *, size_t_);
extern int wctomb(char *, wchar_t_);
extern u16_ sCharSortWeights[96];

CharConv sEncodingTable = {MbtowcSingleByte, wctomb};
LocaleCollate sLocaleCollate = {32, 110, 0, sCharSortWeights};
LocaleTime sLocaleTime = {"AM|PM",
                          "%a %b %e %T %Y",
                          "%I:%M:%S %p",
                          "%m/%d/%y",
                          "%T",
                          "Sun|Sunday|Mon|Monday|Tue|Tuesday|Wed|Wednesday|Thu|Thursday|Fri|Friday|Sat|Saturday",
                          "Jan|January|Feb|February|Mar|March|Apr|April|May|May|Jun|June|Jul|July|Aug|August|Sep|"
                          "September|Oct|October|Nov|November|Dec|December",
                          ""};

Locale sLocale = {&sLocaleTime, &sLocaleCollate, &sEncodingTable};
