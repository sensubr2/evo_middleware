#include "avcu_cdm_client_ipc.c"

bool CallPrivate_AVCU_CDM_CLIENT_HandleMsg(uint8_t *msg, uint16_t msg_size)
{
    return AVCU_CDM_CLIENT_HandleMsg(msg, msg_size);
}
