#include "types.h"

// A pointer to member function: its code and the offset that is added to `this`.
typedef struct {
    /* 0 */ void (*mFunction)(void);
    /* 4 */ s32 mThisOffset;
} MemberFunctionPointer;

// The null pointer to member function.
const MemberFunctionPointer __ptmf_null = {NULL, 0};
