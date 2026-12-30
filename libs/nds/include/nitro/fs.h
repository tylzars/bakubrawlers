#pragma once

#include "types.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct FSArchive FSArchive;

typedef struct FSFileID {
    FSArchive *arc;
    u32 file_id;
} FSFileID;

BOOL FS_ConvertPathToFileID(FSFileID *p_fileid, const char *path);

#ifdef __cplusplus
}
#endif
