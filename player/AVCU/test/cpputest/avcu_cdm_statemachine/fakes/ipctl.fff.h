#include "fff.h"
#include "ipc_tl_server.h"

FAKE_VALUE_FUNCTION5(SYSTEM_STATUS, IPC_TL_SERVER_Send, IPC_TL_Handle,
                                 uint8_t        ,
                                 uint32_t       ,
                                 uint8_t        *,
                                 uint16_t       );
