/*
Copyright (c) NDS Limited 2008-2009

P R O P R I E T A R Y & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
*/

#include <ncm.h>
#include <ncm_ipc.h>
#include <ncm_server_util.h>
#include <ncm_server_session.h>


void ncm_server_net_conf_free_get_set_session(
        ncm_server_net_conf_session_t * session)
{
    NCM_LOG_FN_ENTRY("ncm_server_net_conf_free_get_set_session");

    switch (session->type)
    {
        case ROUTES_GET_ENTRY:
        case IF_GET_ADDRESS:
        {
#if 0 /* SMA: TODO: Active the code when filter are implemented */
						SYSTEM_STATUS l_status = NCM_STATUS_FAILURE;
            l_status = SYSTEMUTIL_DLIST_DestroyNodes(session->data.list);
            if (!SYSTEM_STATUS_IS_OK(l_status))
            {
                NCM_LOG_ERROR(("Failed to destroy the node."));
            }
#endif /* 0 */
            break;
        }
        case DNS_SET_SERVER:
        {
            break;
        }
        default:
        {
            NCM_LOG_ERROR(("UNKNOWN Set/Get session type."));
        }
    }
#ifdef DEBUG
    memset(session, 0, sizeof(*session));
#endif /* DEBUG */
    NCM_SERVER_FREE(session);

    NCM_LOG_FN_EXIT(NCM_STATUS_OK);
    return ;
}


