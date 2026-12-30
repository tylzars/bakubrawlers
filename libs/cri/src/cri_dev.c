/* CRI middleware, device/path layer */

/* device driver vtable: function pointer slots indexed by offset/4 */
#include "cri_state.h"
#include "cri_dev.h"
#include "cri_misc_tail.h"
#include "cri_err.h"
#include "cri_adx_err.h"

/* open handle: 8-byte slot */

typedef struct CriDevEntry {
    int mDev;
    char name[12];
} CriDevEntry;

char gCriDevDefaultName[12];
char gCriDevNameBuf[300];
CriDevHandle gCriDevHandles[10];
CriDevEntry gCriDevTable[32];
extern int gCriDevErrCallback[3];

extern int strlen(const char *);
extern void *CopyBytes(void *, const void *, int);
extern int strncmp(const char *, const char *, int);

extern int CriDevTableHasName(char *, int);
extern char *CriDevGetDefaultName(void);
extern CriDev *CriDevTableFindOrDefault(char *, char *, char *);
extern CriDevHandle *CriDevFindFreeHandle(void);
extern void CriDevClearHandle(CriDevHandle *);
extern void CriDevSplitPath(char *, char *, char *);
extern void CriDevCopyDefaultName(char *);
extern int CriDevShouldPrefixName(char *);
extern void CriDevAddNamePrefix(char *, char *);

void CriDevSetDefaultName(char *path) {
    int len;
    if (path == 0) {
        CriDevSendText("cvFsSetDefDev #1:illegal device name");
        return;
    }
    len = strlen(path);
    if (len == 0) {
        gCriDevDefaultName[0] = 0;
        return;
    }
    CriStrToUpper(path);
    if (CriDevTableHasName(path, len) == 1) {
        CopyBytes(gCriDevDefaultName, path, len + 1);
        return;
    }
    CriDevSendText("cvFsSetDefDev #2:unknown device name");
}

int CriDevTableHasName(char *path, int len) {
    int i;
    CriDevEntry *entry = gCriDevTable;
    for (i = 0; i < 32; i++, entry++) {
        if (strncmp(path, entry->name, len) == 0) {
            return 1;
        }
    }
    return 0;
}

char *CriDevGetDefaultName(void) {
    return gCriDevDefaultName;
}

CriDev *CriDevTableFindOrDefault(char *devName, char *fileName, char *path) {
    CriDev *dev;
    if (devName[0] == 0) {
        CriDevCopyDefaultName(devName);
        if (devName[0] == 0) {
            return 0;
        }
    }
    CriDevAddNamePrefix(devName, fileName);
    dev = CriDevTableFind(devName);
    if (dev == 0) {
        CriDevCopyDefaultName(devName);
        dev = CriDevTableFind(devName);
        if (dev == 0) {
            return 0;
        }
        CriCopyString(fileName, 0x129, path);
    }
    return dev;
}

/* The device's mOpen (slot 0x10) makes the object; without it, or when it returns 0, the handle is cleared and 0
   returned. */
CriDevHandle *CriDevAllocHandle(char *path, int openArg, int readWrite) {
    char devName[0x12a];
    char name[0x12a];
    CriDevHandle *devHandle;
    if (path == 0) {
        CriDevSendText("cvFsOpen #1:illegal file name");
        return 0;
    }
    CriDevSplitPath(devName, name, path);
    if (name[0] == 0) {
        CriDevSendText("cvFsOpen #1:illegal file name");
        return 0;
    }
    devHandle = CriDevFindFreeHandle();
    if (devHandle == 0) {
        CriDevSendText("cvFsOpen #3:can not allocate handle");
        return 0;
    }
    devHandle->dev = CriDevTableFindOrDefault(devName, name, path);
    if (devHandle->dev == 0) {
        CriDevClearHandle(devHandle);
        CriDevSendText("cvFsOpen #4:device not found");
        return 0;
    }
    if (devHandle->dev->mOpen != 0) {
        devHandle->obj = (void *) devHandle->dev->mOpen(name, openArg, readWrite);
    } else {
        CriDevClearHandle(devHandle);
        CriDevSendText("cvFsOpen #5:vtbl error");
        return 0;
    }
    if (devHandle->obj == 0) {
        CriDevClearHandle(devHandle);
        CriDevSendText("cvFsOpen #6:can not open file");
        return 0;
    }
    return devHandle;
}

CriDevHandle *CriDevFindFreeHandle(void) {
    int i;
    for (i = 0; i < 10; i++) {
        if (gCriDevHandles[i].obj == 0) {
            break;
        }
    }
    if (i == 10) {
        return 0;
    }
    return &gCriDevHandles[i];
}

void CriDevClearHandle(CriDevHandle *handle) {
    handle->obj = 0;
    handle->dev = 0;
}

void CriDevSplitPath(char *out, char *rest, char *src) {
    int i, j, k;
    if (src == 0) {
        return;
    }
    for (i = 0; i < 0x129; i++) {
        char chr = src[i];
        if (chr == ':' || chr == 0) {
            break;
        }
        out[i] = chr;
    }
    if (src[i] == 0) {
        out[i] = 0;
        CopyBytes(rest, out, strlen(out) + 1);
        out[0] = 0;
        return;
    }
    out[i] = 0;
    i++;
    if (i == 2) {
        i = 0;
        out[0] = 0;
    }
    k = i;
    for (; k < 0x129; k++) {
        char chr = src[k];
        if (chr == 0) {
            break;
        }
        rest[k - i] = chr;
    }
    rest[k - i] = 0;
    CriStrToUpper(out);
}

void CriDevCopyDefaultName(char *dst) {
    int len = strlen(gCriDevDefaultName);
    if (gCriDevDefaultName[0] == 0) {
        dst[0] = 0;
        return;
    }
    CopyBytes(dst, gCriDevDefaultName, len + 1);
}

/* Without the device's mClose (slot 0x14) only a text is sent: the handle is kept. */
void CriDevDeallocHandle(CriDevHandle *devHandle) {
    if (devHandle == 0) {
        CriDevSendText("cvFsClose #1:handle error");
        return;
    }
    if (devHandle->dev->mClose != 0) {
        devHandle->dev->mClose(devHandle->obj);
        CriDevClearHandle(devHandle);
    } else {
        CriDevSendText("cvFsClose #2:vtbl error");
    }
}

int CriDevGetPos(CriDevHandle *devHandle) {
    int pos;
    if (devHandle == 0) {
        CriDevSendText("cvFsTell #1:handle error");
        return 0;
    }
    if (devHandle->dev->mGetPos != 0) {
        pos = devHandle->dev->mGetPos(devHandle->obj);
    } else {
        pos = 0;
        CriDevSendText("cvFsTell #2:vtbl error");
    }
    return pos;
}

int CriDevSetPos(CriDevHandle *devHandle, int offset, int whence) {
    int result;
    if (devHandle == 0) {
        CriDevSendText("cvFsSeek #1:handle error");
        return 0;
    }
    if (devHandle->dev->mSetPos != 0) {
        result = devHandle->dev->mSetPos(devHandle->obj, offset, whence);
    } else {
        result = 0;
        CriDevSendText("cvFsSeek #2:vtbl error");
    }
    return result;
}

int CriDevRead(CriDevHandle *devHandle, int sectorCount, void *buf) {
    int result;
    if (devHandle == 0) {
        CriDevSendText("cvFsReqRd #1:handle error");
        return 0;
    }
    if (devHandle->dev->mRead != 0) {
        result = devHandle->dev->mRead(devHandle->obj, sectorCount, buf);
    } else {
        result = 0;
        CriDevSendText("cvFsReqRd #2:vtbl error");
    }
    return result;
}

void CriDevAdvanceAll(void) {
    int i;
    for (i = 0; i < 32; i++) {
        CriDev *dev = (CriDev *) gCriDevTable[i].mDev;
        if (dev != 0 && dev->mAdvance != 0) {
            dev->mAdvance();
        }
    }
}

int CriDevGetState(CriDevHandle *devHandle) {
    int state = 3;
    if (devHandle == 0) {
        CriDevSendText("cvFsGetStat #1:handle error");
        return state;
    }
    if (devHandle->dev->mGetState != 0) {
        state = devHandle->dev->mGetState(devHandle->obj);
    } else {
        CriDevSendText("cvFsGetStat #2:vtbl error");
    }
    return state;
}

int CriDevGetSizeByPath(char *path) {
    char devName[0x129];
    char name[0x129];
    CriDev *dev;
    if (path == 0) {
        CriDevSendText("cvFsGetFileSize #1:illegal file name");
        return 0;
    }
    CriDevSplitPath(devName, name, path);
    if (name[0] == 0) {
        CriDevSendText("cvFsGetFileSize #1:illegal file name");
        return 0;
    }
    dev = CriDevTableFindOrDefault(devName, name, path);
    if (dev == 0) {
        CriDevSendText("cvFsGetFileSize #3:device not found");
    }
    if (dev->mGetSizeByPath != 0) {
        return dev->mGetSizeByPath(name);
    }
    CriDevSendText("cvFsGetFileSize #4:vtbl error");
    return 0;
}

int CriDevGetSize(CriDevHandle *devHandle) {
    int size;
    if (devHandle == 0) {
        CriDevSendText("cvFsGetFileSizeByHndl #1:illegal file handle");
        return -1;
    }
    size = 0x7fffffff;
    if (devHandle->dev->mControl != 0) {
        size = devHandle->dev->mControl(devHandle->obj, 0x12c, 0, 0);
    }
    return size;
}

void CriDevSetCallback(int callback, int arg) {
    if (callback != 0) {
        gCriDevErrCallback[1] = callback;
        gCriDevErrCallback[2] = arg;
    } else {
        gCriDevErrCallback[1] = 0;
        gCriDevErrCallback[2] = 0;
    }
}

int CriDevShouldPrefixName(char *path) {
    CriDev *dev = CriDevTableFind(path);
    if (dev == 0) {
        return 0;
    }
    if (dev->mControl == 0) {
        return 0;
    }
    return dev->mControl(0, 0x64, 0, 0);
}

void CriDevAddNamePrefix(char *path, char *name) {
    if (path == 0) {
        path = CriDevGetDefaultName();
    }
    if (CriDevShouldPrefixName(path) == 1) {
        CriCopyString(gCriDevNameBuf, 0x129, name);
        CriFormatString(name, 0x129, "%s:%s", path, gCriDevNameBuf);
    }
}

int CriDevIsAvailableRetry(CriDevHandle *devHandle) {
    if (devHandle == 0) {
        CriDevSendText("cvFsIsAvailableRetry #1:illegal file handle");
        return 0;
    }
    if (devHandle->dev->mControl == 0) {
        return 1;
    }
    return devHandle->dev->mControl(devHandle->obj, 0x190, 0, 0);
}

void CriDevErrCallback(int arg, int msg) {
    SendErr((const char *) msg);
}
