#include <nitro/private/os_types.h>

typedef struct FSArchiveLike FSArchiveLike;
typedef struct FSFileLike FSFileLike;

struct FSArchiveLike {
    u8 pad0[0x0c];
    OSThreadQueue queue;     // 0x0c
    u8 pad1[0x08];
    u32 flag;                // 0x1c
    u8 pad2[0x34];
    int (*func)(FSFileLike *, int);   // 0x54
    u32 mask;                // 0x58
};

struct FSFileLike {
    FSFileLike *prev;        // 0x00
    FSFileLike *next;        // 0x04
    FSArchiveLike *archive;  // 0x08
    volatile u32 flag;       // 0x0c
    u32 pad10;
    int result;              // 0x14
    OSThreadQueue queue;     // 0x18
};

extern int FSi_ReadFileCommand(FSFileLike *file);
extern int FSi_WriteFileCommand(FSFileLike *file);
extern int FSi_SeekDirCommand(FSFileLike *file);
extern int FSi_ReadDirCommand(FSFileLike *file);
extern int FSi_FindPathCommand(FSFileLike *file);
extern int FSi_GetPathCommand(FSFileLike *file);
extern int FSi_OpenFileFastCommand(FSFileLike *file);
extern int FSi_OpenFileDirectCommand(FSFileLike *file);
extern int FSi_CloseFileCommand(FSFileLike *file);

// built-in handler of each command number
extern int (*const fsCommandTable[])(FSFileLike *) = {
    FSi_ReadFileCommand,     FSi_WriteFileCommand,   FSi_SeekDirCommand,      FSi_ReadDirCommand,  FSi_FindPathCommand,
    FSi_GetPathCommand,  FSi_OpenFileFastCommand, FSi_OpenFileDirectCommand, FSi_CloseFileCommand,
};
extern void FSi_ReleaseCommand(FSFileLike *file, int result);

void FSi_ReleaseCommand(FSFileLike *file, int result) {
    OSIntrMode e = OS_DisableInterrupts();
    FSFileLike *prev = file->prev;
    FSFileLike *next = file->next;
    if (prev != NULL) {
        prev->next = next;
    }
    if (next != NULL) {
        next->prev = prev;
    }
    file->prev = NULL;
    file->next = NULL;
    file->flag &= ~0x4f;
    file->result = result;
    OS_WakeupThread(&file->queue);
    OS_RestoreInterrupts(e);
}

int FSi_TranslateCommand(FSFileLike *file, int cmd) {
    int result;
    FSArchiveLike *ar = file->archive;
    u32 bit = 1 << cmd;
    if (((file->flag & 4) ? TRUE : FALSE) != 0) {
        ar->flag |= 0x200;
    } else {
        ar->flag |= 0x100;
    }
    if (ar->mask & bit) {
        result = ar->func(file, cmd);
        switch (result) {
        case 0:
        case 1:
        case 4:
            file->result = result;
            break;
        case 8:
            ar->mask &= ~bit;
            result = 7;
            break;
        default:
            break;
        }
    } else {
        result = 7;
    }
    if (result == 7) {
        result = fsCommandTable[cmd](file);
    }
    if (result == 6) {
        if (((file->flag & 4) ? TRUE : FALSE) != 0) {
            OSIntrMode e = OS_DisableInterrupts();
            if (((ar->flag & 0x200) ? TRUE : FALSE) != 0) {
                do {
                    OS_SleepThread(&ar->queue);
                } while (((ar->flag & 0x200) ? TRUE : FALSE) != 0);
            }
            result = file->result;
            OS_RestoreInterrupts(e);
        }
    } else {
        if (((file->flag & 4) ? TRUE : FALSE) == 0) {
            ar->flag &= ~0x100;
            FSi_ReleaseCommand(file, result);
        } else {
            ar->flag &= ~0x200;
            file->result = result;
        }
    }
    return result;
}
