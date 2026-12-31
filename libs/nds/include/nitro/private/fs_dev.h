#pragma once
#include "types.h"
#include <nitro/fs.h>
#include <nitro/private/os_types.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct FSFile FSFile;

// A directory being read: its id, the id of the next file in it and the read position in the name table.
typedef struct { FSArchive *arc; u16 own_id; u16 index; u32 pos; } FSDirPos;
typedef struct { FSArchive *arc; u32 pos; } FSTablePos;

typedef int (*FSReadFunc)(FSArchive *arc, void *dst, u32 pos, u32 len);

struct FSArchive {
    u32 name;               // 0x00
    FSArchive *next;        // 0x04
    FSArchive *prev;        // 0x08
    OSThreadQueue mSyncQueue;              // 0x0c
    OSThreadQueue q1;              // 0x14
    volatile u32 flags;     // 0x1c
    u32 list_prev;          // 0x20
    FSFile *list;           // 0x24
    u32 base;               // 0x28
    u32 fat;                // 0x2c
    u32 fat_size;           // 0x30
    u32 fnt;                // 0x34
    u32 fnt_size;           // 0x38
    u32 fat_bak;            // 0x3c
    u32 fnt_bak;            // 0x40
    u32 load_mem;           // 0x44
    FSReadFunc read_func;   // 0x48
    FSReadFunc write_func;  // 0x4c
    FSReadFunc read_cur;    // 0x50
    void (*proc)(void *, int); // 0x54
    u32 proc_mask;          // 0x58
};

typedef struct {
    union {
        FSFileID file_id;
        FSDirPos dir_id;
    } id;                  // 0x00
    u32 is_dir;            // 0x0c
    u32 name_len;          // 0x10
    char name[0x80];       // 0x14
} FSDirEntry;

struct FSFile {
    FSFile *prev;   // 0x00
    FSFile *next;   // 0x04
    FSArchive *arc; // 0x08
    volatile u32 stat;      // 0x0c
    u32 command;    // 0x10
    u32 error;      // 0x14
    OSThreadQueue queue;   // 0x18
    // What the open file or the directory is positioned at.
    union {
        struct { u32 own_id, top, bottom, pos; } file;
        struct { FSDirPos pos; u32 parent; } dir;
    } prop;                 // 0x20
    // Arguments of the command being run.
    union {
        struct { void *dst; u32 len_org, len; } readfile;
        struct { void *src; u32 len_org, len; } writefile;
        struct { FSDirPos pos; } seekdir;
        struct { FSDirEntry *entry; u32 skip_string; } readdir;
        struct {
            FSDirPos pos;
            const u8 *path;
            u32 find_directory;
            union { FSFileID *file; FSDirPos *dir; } result;
        } findpath;
        struct { u8 *buf; u32 buf_len; u16 total_len, dir_id; } getpath;
        struct { FSFileID id; } openfilefast;
        struct { u32 top, bottom, index; } openfiledirect;
    } arg;                  // 0x30
};
void FS_InitFile(FSFile *f);
BOOL FS_OpenFileFast(FSFile *f, volatile FSFileID id);
BOOL FS_CloseFile(FSFile *f);
int FS_ReadFile(FSFile *f, void *buf, int len);
BOOL FS_SeekFile(FSFile *f, int offset, int origin);

static inline BOOL FS_ArcTest(FSArchive *a, u32 m) { return (a->flags & m) != 0; }
static inline BOOL FS_FileTest(FSFile *f, u32 m) { return (f->stat & m) != 0; }

void MI_CpuCopy8(const void *src, void *dst, u32 size);
void MI_CpuFill8(void *dst, u8 data, u32 size);

#ifdef __cplusplus
}
#endif
