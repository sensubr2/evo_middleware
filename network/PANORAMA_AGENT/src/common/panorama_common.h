#ifndef PANORAMA_COMMON_H_
#define PANORAMA_COMMON_H_
#include <ipc_common.h>

#define PAN_COMPONENT_NAME "PANORAMA"

#define PANORAMA_INTERFACE_NAME "PANORAMA_IPC"

#define CLIENT_TO_SERVER(x) ((IPC_MessageId)(((uint32_t)100U)+((uint32_t)(x))))
#define SERVER_TO_CLIENT(x) ((IPC_MessageId)(((uint32_t)200U)+((uint32_t)(x))))

/* Messages form the client to the server */
#define Epg_Version CLIENT_TO_SERVER(2U)
#define HE_Failure  CLIENT_TO_SERVER(1U)
#define RFRCU_LastKey CLIENT_TO_SERVER(3U)
#define CMDC_Failure CLIENT_TO_SERVER(4U)
#define HEP_Failure CLIENT_TO_SERVER(5U)
/* Messages form the server to the client */

#endif /* PANORAMA_COMMON_H_*/

