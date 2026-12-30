#include "System/FileSystem.hpp"
#include <nitro/private/fs_dev.h>

// the file of the loaders in FileSystem.cpp
FSFile gFsFile;
// text copy of the directory last passed to ChangeDir
char gCurrentDir[0x80];
