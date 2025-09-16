/*****************************************************************************
*  Copyright (c) 2001  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Core 4.0
*  Task/Module Name    : OIG Client(OIGC)
*  File Name           : oqtpc.h
*  Author              : Prathima K.
*  Originated          :
*
*  Description         :OQTP Client interface defines and structures

******************************************************************************
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/
#ifndef _OQTPC_INCLUDE_H_
#define _OQTPC_INCLUDE_H_

typedef struct
{
    ULONG response_len;
    USHORT request_id;
    UBYTE *response;
    OIG_SERVER_REQUEST_STATUS status;
}OIG_RESPONSE_DATA;

typedef void (*OqtpResponseCBFuncPtr)(OIG_RESPONSE_DATA oig_response);

/* Sends oqtp requet to OIG server  */
STATUS OQTPSendRequest(UBYTE * request, USHORT request_len,
                       UBYTE * response, ULONG *response_len,
                       USHORT * request_id, OIG_SERVER_CONFIG_INFO *server,
                        BOOLEAN synch, OqtpResponseCBFuncPtr oqtpCBFuncPtr);

/* Cancels the oqtp request being made*/
STATUS OQTPCancelRequest(USHORT request_id);
void OqtpTask (void *pdata);


#endif /*_OQTPC_INCLUDE_H_*/

