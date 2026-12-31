#include <nitro/private/fs_dev.h>

int FSi_ReadMemoryCore(FSArchive *arc, void *dst, u32 pos, u32 len);
void FS_InitFile(FSFile *f);
int FS_OpenFileDirect(FSFile *f, FSArchive *arc, u32 a, u32 b, int c);

extern FSDirPos gCurrentDirPos;
static int fs_initialized;
FSArchive *FS_FindArchive(const char *name, int len);
BOOL FSi_SendCommand(FSFile *f, u32 cmd);
BOOL FSi_ExecuteSyncCommand(FSFile *f);
void FSi_InitRom(u32 a);
int FSi_ReadMemoryCore(FSArchive *arc, void *dst, u32 pos, u32 len);
BOOL FS_WaitAsync(FSFile *f);
BOOL FS_CloseFile(FSFile *f);
int FS_ReadFile(FSFile *f, void *buf, int len);
BOOL FS_OpenFileDirect(FSFile *f, FSArchive *arc, u32 start, u32 end, int id);
void FS_InitFile(FSFile *f);
void FS_Init(u32 a)
{
    if (fs_initialized) return;
    fs_initialized = 1;
    FSi_InitRom(a);
}

void FS_InitFile(FSFile *f)
{
    f->prev = NULL;
    f->next = NULL;
    f->queue.head = f->queue.tail = NULL;
    f->arc = NULL;
    f->command = 0xe;
    f->stat = 0;
}

BOOL FSi_FindPath(FSFile *f, const u8 *path, FSFileID *idout, FSDirPos *dirout)
{
    FSDirPos pos;
    int i;
    if (path[0] == '/' || path[0] == '\\') {
        pos.own_id = 0;
        pos.arc = gCurrentDirPos.arc;
        pos.pos = 0;
        pos.index = 0;
        path++;
    } else {
        pos = gCurrentDirPos;
        for (i = 0; i <= 3; i++) {
            u32 c = path[i];
            if (c == 0 || c == '/' || c == '\\') break;
            if (c == ':') {
                FSArchive *a = FS_FindArchive((const char *) path, i);
                if (a == NULL) return FALSE;
                if (!FS_ArcTest(a, 2)) return FALSE;
                pos.arc = a;
                pos.pos = 0;
                pos.index = 0;
                pos.own_id = 0;
                path += i + 1;
                if (*path == '/' || *path == '\\') path++;
                break;
            }
        }
    }
    f->arc = pos.arc;
    f->arg.findpath.path = path;
    f->arg.findpath.pos = pos;
    if (dirout != NULL) {
        f->arg.findpath.find_directory = 1;
        f->arg.findpath.result.dir = dirout;
    } else {
        f->arg.findpath.find_directory = 0;
        f->arg.findpath.result.file = idout;
    }
    return FSi_SendCommand(f, 4);
}

int FSi_ReadFileCore(FSFile *f, void *buf, int len, BOOL async)
{
    u32 pos = f->prop.file.pos;
    int remain = f->prop.file.bottom - pos;
    int org = len;
    f->arg.readfile.dst = buf;
    if (len > remain) len = remain;
    if (len < 0) len = 0;
    f->arg.readfile.len_org = org;
    f->arg.readfile.len = len;
    if (!async) f->stat |= 4;
    FSi_SendCommand(f, 0);
    if (!async) {
        if (FS_WaitAsync(f)) { len = f->prop.file.pos - pos; } else { len = -1; }
    }
    return len;
}

BOOL FS_ConvertPathToFileID(FSFileID *id, const char *path)
{
    FSFile f;
    FS_InitFile(&f);
    return FSi_FindPath(&f, (const u8 *) path, id, NULL) ? TRUE : FALSE;
}

BOOL FS_OpenFileDirect(FSFile *f, FSArchive *arc, u32 start, u32 end, int id)
{
    f->arc = arc;
    f->arg.openfiledirect.index = id;
    f->arg.openfiledirect.top = start;
    f->arg.openfiledirect.bottom = end;
    if (!FSi_SendCommand(f, 7)) return FALSE;
    f->stat = (f->stat | 0x10) & ~0x20;
    return TRUE;
}

BOOL FS_OpenFileFast(FSFile *f, volatile FSFileID id)
{
    FSArchive *arc = id.arc;
    if (arc == NULL) return FALSE;
    f->arc = arc;
    f->arg.openfilefast.id.arc = arc;
    f->arg.openfilefast.id.file_id = id.file_id;
    if (!FSi_SendCommand(f, 6)) return FALSE;
    f->stat = (f->stat | 0x10) & ~0x20;
    return TRUE;
}

BOOL FS_OpenFile(FSFile *f, const char *path)
{
    FSFileID id;
    if (FS_ConvertPathToFileID(&id, path) && FS_OpenFileFast(f, id)) return TRUE;
    return FALSE;
}

BOOL FS_CloseFile(FSFile *f)
{
    if (!FSi_SendCommand(f, 8)) return FALSE;
    f->arc = NULL;
    f->command = 0xe;
    f->stat &= ~0x30;
    return TRUE;
}

// A command not yet started is marked (stat 4) so the queue hands it back; it then runs here, in the calling
// thread, followed by the rest of the queue (FSi_ExecuteSyncCommand).
BOOL FS_WaitAsync(FSFile *f)
{
    BOOL sync = FALSE;
    u32 e = OS_DisableInterrupts();
    if (FS_FileTest(f, 1)) {
        sync = !(f->stat & 0x44);
        if (sync) {
            f->stat |= 4;
            do {
                OS_SleepThread(&f->queue);
            } while (!(f->stat & 0x40));
        } else {
            do {
                OS_SleepThread(&f->queue);
            } while (FS_FileTest(f, 1));
        }
    }
    OS_RestoreInterrupts(e);
    if (sync) return FSi_ExecuteSyncCommand(f);
    return f->error == 0;
}

// Only marks the file (stat 2, archive flag 0x20); the next queue step (FSi_NextCommand) finishes the marked files
// still in arc->list with result 3.
void FS_CancelFile(FSFile *f)
{
    u32 e = OS_DisableInterrupts();
    if (FS_FileTest(f, 1)) {
        f->stat |= 2;
        f->arc->flags |= 0x20;
    }
    OS_RestoreInterrupts(e);
}

int FS_ReadFile(FSFile *f, void *buf, int len);
BOOL FS_CloseFile(FSFile *f);
BOOL FS_WaitAsync(FSFile *f);
void FS_InitFile(FSFile *f);
void FS_InitFile(FSFile *f);

int FS_ReadFileAsync(FSFile *f, void *buf, int len)
{
    return FSi_ReadFileCore(f, buf, len, 1);
}

int FS_ReadFile(FSFile *f, void *buf, int len)
{
    return FSi_ReadFileCore(f, buf, len, 0);
}

BOOL FS_SeekFile(FSFile *f, int offset, int origin)
{
    switch (origin) {
        case 0:
            offset += f->prop.file.top;
            break;
        case 1: offset += f->prop.file.pos; break;
    case 2: offset += f->prop.file.bottom; break;
    default: return FALSE;
    }
    if (offset < (int) f->prop.file.top) {
        offset = f->prop.file.top;
    }
    if (offset > (int) f->prop.file.bottom) offset = f->prop.file.bottom;
    f->prop.file.pos = offset;
    return TRUE;
}

BOOL FS_ChangeDir(const char *path)
{
    FSFile tmp;
    FSDirPos pos;
    FS_InitFile(&tmp);
    if (!FSi_FindPath(&tmp, (const u8 *) path, NULL, &pos)) return FALSE;
    gCurrentDirPos = pos;
    return TRUE;
}
