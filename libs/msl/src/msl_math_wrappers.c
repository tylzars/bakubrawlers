extern double __ieee754_acos(double);
extern double __ieee754_asin(double);
extern double __ieee754_log10(double);
extern double __ieee754_pow(double, double);
double acos(double x) { return __ieee754_acos(x); }
double asin(double x) { return __ieee754_asin(x); }
double log10(double x) { return __ieee754_log10(x); }
double pow(double x, double y) { return __ieee754_pow(x, y); }
