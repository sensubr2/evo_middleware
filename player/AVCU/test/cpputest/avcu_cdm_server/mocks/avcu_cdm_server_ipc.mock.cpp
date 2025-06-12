#include "CppUTestExt/MockSupport.h"
#include <stdint.h>
extern "C" {
#include "avcu_cdm_server_ipc.h"
}

SYSTEM_STATUS AVCU_CDM_SVR_SendInstanceNotification(AVCU_CDM_API_INSTANCE_HANDLE instanceHandle, AVCU_CDM_IPC_MESSAGE_TO_CLI_TYPE msg_type, AVCU_CDM_IPC_MESSAGE *msg, uint32_t msg_size)
{
	AVCU_CDM_INSTANCE_ERROR_NOTIFICATION *notification = &msg->payload.cdmInstanceErrorNotyfication;

    mock().actualCall("AVCU_CDM_SVR_SendInstanceNotification").withParameter("cdmInstanceHandle", notification->cdmInstanceHandle)
                                                              .withParameter("exception", notification->exception)
    														  .withParameter("isSystemObjectValid", notification->isSystemObjectValid);

    return mock().returnIntValueOrDefault(AVCU_CDM_API_STATUS_OK);
}
