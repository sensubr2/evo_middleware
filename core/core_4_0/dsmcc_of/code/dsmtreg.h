/*****************************************************************************
*  Copyright (c) 2001  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS . without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :    Core 3
*  Task/Module Name    :    DSMCC
*  File Name           :    dsmtreg.h
*  Author              :    Chris Power
*  Originated          :
*
*  Description         :    Header file for dsmtreg.c
*
******************************************************************************
*
*  Modification History
*  --------------------
*  Issue    Author   Date     Time     Comment
*
******************************************************************************/

#ifndef DSMTREG_INCLUDED
#define DSMTREG_INCLUDED

#define TRIGGER_TABLE_ID_EXT            (0)
#define PID_NOT_PRESENT                 (0xFFFF)

typedef enum trigger_state
{
  TRG_SLEEPING,
  TRG_START_UP_AWAITING_TT,
  TRG_RUNNING
}TRIGGER_STATE;

/*DsmTask.c Interface*/
extern void TRGEnableAtvefTriggers(DSM_PL_ENABLE_TRIGGER_HANDLER *payload);
extern void TRGDisableAtvefTriggers(void);
extern void TRGNdsTriggerTableAcquired(DSM_PL_NEW_DSMCC_MSG *payload);

/*DsmOfs.c Interface*/
extern STATUS TRGReadAtvefTriggerPayload(ULONG trigger_id, UBYTE *ptr, UBYTE ptr_len);

#endif
