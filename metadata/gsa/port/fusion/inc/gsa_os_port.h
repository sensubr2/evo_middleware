/*****************************************************************************
*  Copyright (c) 2009  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Global Search Aggregator
*  Task/Module Name    : API Implementation
*  File Name           :
*  Author              :
*  Originated          :
*
*  Description         :
*
*                      :
******************************************************************************
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/
#ifndef _GSA_OS_PORT_H_
#define _GSA_OS_PORT_H_

#define GSA_DIAG_SEGMENT_NAME           "GSA"
#define GSA_DIAG_SEGMENT_NAME_LEN       (3U)


GSA_BASIC_STATUS GSA_PORT_OsTaskPost ( const void *payload, uint8_t payload_size, const void *pevent,
                                       uint8_t source_id, uint8_t dest_id, uint32_t msg_ev );


GSA_BASIC_STATUS GSA_PORT_CreateSyncSem ( SYSTEMUTIL_THR_Mutex_t *semaphore );
GSA_BASIC_STATUS GSA_PORT_DestroySyncSem ( SYSTEMUTIL_THR_Mutex_t *semaphore );

#endif


