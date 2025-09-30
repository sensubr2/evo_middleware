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
*  Project Name        : Global Search Engine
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

/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830*/

#include "systemutil_thread.h"

#include "ucos.h"
#include "gsa_types.h"
#include "gsa_api.h"
#include "gsa_os_port.h"

/*lint +e19 +e612* +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830*/

GSA_BASIC_STATUS GSA_PORT_OsTaskPost ( void *payload, uint8_t payload_size, void *pevent,
                                       uint8_t source_id, uint8_t dest_id, uint32_t msg_ev )
{
    int post_status;
    GSA_BASIC_STATUS status;
    post_status = OSQEasyPost( payload, payload_size, pevent, source_id, dest_id, msg_ev );
    if(post_status == 0)
    {
        status = GSA_STATUS_OK;
    }
    else
    {
        status = GSA_STATUS_NOT_OK;
    }
    return status;
}

GSA_BASIC_STATUS GSA_PORT_CreateSyncSem ( SYSTEMUTIL_THR_Mutex_t *semaphore )
{
    GSA_BASIC_STATUS status;
    SYSTEM_STATUS sys_status;

    sys_status = SYSTEMUTIL_THR_MutexInit( semaphore,
                                               NULL,
                                               NULL );

    status = (sys_status == SYSTEMUTIL_STATUS_OK) ? GSA_STATUS_OK : GSA_STATUS_NOT_OK;

    return status;
}

GSA_BASIC_STATUS GSA_PORT_DestroySyncSem ( SYSTEMUTIL_THR_Mutex_t *semaphore )
{
    GSA_BASIC_STATUS status = GSA_STATUS_NOT_OK;
    SYSTEM_STATUS sys_status;

    sys_status = SYSTEMUTIL_THR_MutexDestroy(semaphore);

    status = (sys_status == SYSTEMUTIL_STATUS_OK) ? GSA_STATUS_OK : GSA_STATUS_NOT_OK;

    return status;
}

