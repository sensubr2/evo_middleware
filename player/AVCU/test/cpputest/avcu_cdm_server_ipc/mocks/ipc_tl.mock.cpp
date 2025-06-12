#include "CppUTestExt/MockSupport.h"
#include <stdint.h>
extern "C" {
#include "ipc_tl_server.h"
}

SYSTEM_STATUS IPC_TL_SERVER_Init(void)
{
	return IPC_TL_STATUS_OK;
}

SYSTEM_STATUS IPC_TL_SERVER_Term(void)
{
	return IPC_TL_STATUS_OK;
}

SYSTEM_STATUS IPC_TL_SERVER_Create(uint8_t const            *componentName,
                                   IPC_TL_Handle            *serverHandle,
                                   SYSTEMUTIL_CTX_Context   serverContext,
                                   uint8_t const            *componentConfig,
                                   int                      *fd)
{
	return IPC_TL_STATUS_OK;
}

SYSTEM_STATUS IPC_TL_SERVER_SendToSelf(IPC_TL_Handle    serverHandle,
                                       uint32_t         eventId,
                                       uint8_t          *message,
                                       uint16_t         messageLen)
{
	return IPC_TL_STATUS_OK;
}


SYSTEM_STATUS IPC_TL_SERVER_Terminate(IPC_TL_Handle serverHandle)
{
	return IPC_TL_STATUS_OK;
}

SYSTEM_STATUS IPC_TL_SERVER_Send(IPC_TL_Handle  serverHandle,
                                 uint8_t        clientNumber,
                                 uint32_t       eventId,
                                 uint8_t        *message,
                                 uint16_t       messageLen)
{
    mock().actualCall("IPC_TL_SERVER_Send").withParameter("clientNumber", clientNumber);

    return mock().returnIntValueOrDefault(IPC_TL_STATUS_OK);
}
