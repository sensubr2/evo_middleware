/****************************************************
 *  vws_mock_qlite.c
 *  Created on: 12-Aug-2014 3:22:54 PM
 *  Implementation of the sqlite apis mock
 *  Original author: selvakumarv
 ****************************************************/
#include "urcm.h"

URCM_STATUS URCM_Init (void)
{
    return URCM_STATUS_OK;
}


URCM_STATUS URCM_RegisterImmConflictListener(
                     URCM_RESOLVER_ID                           *resolver_id,
                     ULONG                                       notify_mask,
                     URCM_IMM_CONFLICT_NOTIFY_LISTENER           notification_listener )
{
    return URCM_STATUS_OK;
}

URCM_STATUS URCM_GetConflictItems(
                     URCM_CONFLICT_INITIATOR      *initiator,
                     ULONG                         conflict_mask,
                     URCM_CONFLICT_ITEMS_CALLBACK  callback,
                     URCM_USER_TAG                 user_tag       )
{
    return URCM_STATUS_OK;
}

