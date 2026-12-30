#include "types.h"

// The communication buffer of the battle and list messages (NetMessage and its layouts).
// Declared here by its size only: the NetMessage declaration is longer, for the code that writes it.
struct SendBuffer {
    u8 mBytes[0x20];
};

SendBuffer gSendMessage;
