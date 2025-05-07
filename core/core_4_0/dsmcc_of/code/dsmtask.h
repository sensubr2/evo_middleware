/*****************************************************************************
*  Copyright (c) 1995 - 1999  : NDS - News Digital Systems
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :    Core 3
*  Task/Module Name    :    DSMCC 
*  File Name           :    dsmtask.h
*  Author              :    Nick Howroyd
*
*  Description         :    DSMCC Task Internal Header
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  
*
******************************************************************************/

#ifndef DSMTASK_INCLUDED
#define DSMTASK_INCLUDED

/******* Defines *********/

#define DSI_TABLE_ID_EXT_0              (0)
#define DSI_TABLE_ID_EXT_1              (1)
#define MAX_RECOVERY_ATTEMPTS           (3)
#define MAX_STRING_LENGTH               (100)

/******* Prototypes ******/

void ResetRecoveryAttempts(void);
void PostMsgToOfs(ULONG msg_ev, void *payload, UBYTE payload_size);

#endif /*DSMTASK_INCLUDED*/
