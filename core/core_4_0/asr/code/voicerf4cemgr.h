/*****************************************************************************
*  Copyright (c) 1996-1999  : NDS Ltd.
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  CORE
*  Task/Module Name    :  ASR
*  File Name           :  voicerf4cemgr.h
*  Author              :  Vasundhara Kamat
*  Originated          :  Mar 17, 2017
*
*  Description         :  Header file for all Events and interfaces
*                           that enter the voice recognition task
*
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*  $Revision:   1.0  $$Author:   vasundhara  $$Date:   Mar 17 2017 11:41:34  $
*
******************************************************************************/

#ifndef VOICERF4CEMGR_HEADER
#define VOICERF4CEMGR_HEADER

/*******************************************************************************
 *  Function Name : ProcessRf4CEGenericRWDataCb
 *  Description   : registered callback for processing generic RW
 *  Parameters    : [IN] event : event
 *                  [IN] *payload : pointer to payload
 *                  [IN] *payload :size of payload
 *  Returns       : NONE
 ******************************************************************************/
void ProcessRf4CEGenericRWDataCb(USHORT event, void *payload, USHORT payload_size);

/*******************************************************************************
 *  Function Name : GetPayloadMemory
 *  Description   : Copying the payload buffer to allocated buffer
 *  Parameters    : [IN] *payload : pointer to payload
 *                  [IN] payload_size :size of payload
 *  Returns       : returns pointer to allocated buffer
 ******************************************************************************/
MEMORY_TAG GetPayloadMemory(void *payload, USHORT payload_size);

/*******************************************************************************
 *  Function Name : HandleRF4CEEvents
 *  Description   : Handler for processing RF4CE related events
 *  Parameters    : [IN] event : event
 *                  [IN] *payload : pointer to payload
 *
 *  Returns       : NONE
 ******************************************************************************/
STATUS HandleRF4CEEvents(ULONG event, void *payload);

#endif /* #ifndef VOICERF4CEMGR_HEADER */

