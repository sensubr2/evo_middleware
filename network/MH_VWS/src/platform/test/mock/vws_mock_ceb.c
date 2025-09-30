#include <stdio.h>
#include <stdbool.h>

#include "ceb_api.h"

CEB_API_STATUS CEB_API_CreateSnapshot (_in_ CEB_PLAYER_SESSION_HANDLE handle, 
                                       _in_ CEB_IN_PARAM *p_in_params, 
                                       _in_ uint8_t num_params, 
                                       _out_ uint8_t *p_local_uri, 
                                       _in_out_ uint8_t *p_local_uri_len)
{
    if((p_local_uri != NULL) && (p_local_uri_len != NULL))
    {
        strcpy(p_local_uri,"bfs://b://34.bmp");
        *p_local_uri_len= strlen("bfs://b://34.bmp");
        return CEB_API_STATUS_OK;
    }

    return CEB_API_STATUS_ERROR;
}

CEB_API_STATUS CEB_API_GenerateRemoteUri (_in_ uint8_t *p_uri, _in_ CEB_REMOTE_URI_TYPE remote_uri_type,
                                         _out_ uint8_t *p_remote_uri,
                                         _in_out_ uint8_t *p_remote_uri_len)
{
    if((p_remote_uri != NULL) && (p_remote_uri_len != NULL))
    {
        strcpy(p_remote_uri,"/RCE/snapshot/bfscoslslbcoslsl34.bmp");
        *p_remote_uri_len = strlen("/RCE/snapshot/bfscoslslbcoslsl34.bmp");
        return CEB_API_STATUS_OK;
    }   

    return CEB_API_STATUS_ERROR;
    
}

CEB_API_STATUS CEB_API_DeleteSnapshot(_in_ uint8_t *p_snapshot_uri)
{
    return CEB_API_STATUS_OK;
}

