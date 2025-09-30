/*****************************************************************************
*  Copyright (c) 2010       : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name         : Evolution Metadata (EMD)
*  Task/Module Name     : EMD
*  File Name            : db_client_internal.h
*  Author               : D.G.Patel
*  Originated           : 11-Nov-2013
*
*  Description          : Internal header file for clients

*******************************************************************************/
#ifndef _CLIENT_API_H_
#define _CLIENT_API_H_

#include "db_client_api.h"

/******************************************************************************
 *  Function Name : DBC_NotifyClient
 *****************************************************************************/
 /*!
 *  \brief            Notifies the client about an event.
 *
 *  \param[in]        client_handle - Client handle.
 *  \param[in]        event - Event to be posted.
 *  \param[in]        payload - Payload associated with event.
 *
 *  \return           Returns the status of the request as SYSTEM_STATUS.
 *                    Possible values are
 *                    DP_API_STATUS_OK - Request executed successfully.
 *                    DP_API_STATUS_XXX - For respective error / warning.
 *
 *****************************************************************************/
SYSTEM_STATUS DBC_NotifyClient(
                    DBC_CLIENT_HANDLE       client_handle,
                    uint32_t                event,
                    void *                  payload);

#endif /* _CLIENT_API_H_ */

