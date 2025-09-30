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

#include "systemutil_common.h"
#include "systemutil_thread.h"

#include "gsa_types.h"
#include "gsa.h"
#include "gsa_api.h"
#include "gsa_os_port.h"
#include "gsa_int.h"
#include "gsa_util.h"

extern SYSTEMUTIL_CTX_Context g_gsa_context;

GSA_BASIC_STATUS GSA_PORT_OsTaskPost ( const void *payload, uint8_t payload_size, const void *pevent,
                                       uint8_t source_id, uint8_t dest_id, uint32_t msg_ev )
{

    GSA_BASIC_STATUS status = GSA_STATUS_OK;
#if 0    /*Not using this just comment to remove warning.. may use in Evolution*/
    post_status = OSQEasyPost( payload, payload_size, pevent, source_id, dest_id, msg_ev );
    if(post_status == 0)
    {
        status = GSA_STATUS_OK;
    }
    else
    {
        status = GSA_STATUS_NOT_OK;
    }
#endif
    return status;
}

GSA_BASIC_STATUS GSA_PORT_CreateSyncSem ( SYSTEMUTIL_THR_Mutex_t *semaphore )
{
    GSA_BASIC_STATUS status = GSA_STATUS_OK;
    SYSTEM_STATUS sys_status;

    sys_status = SYSTEMUTIL_THR_MutexInit( semaphore,
                                               NULL,
                                               g_gsa_context );

    status = (sys_status == SYSTEMUTIL_STATUS_OK) ? GSA_STATUS_OK : GSA_STATUS_NOT_OK;

    return status;
}

GSA_BASIC_STATUS GSA_PORT_DestroySyncSem ( SYSTEMUTIL_THR_Mutex_t *semaphore )
{
    GSA_BASIC_STATUS status = GSA_STATUS_OK;
    SYSTEM_STATUS sys_status;

    sys_status = SYSTEMUTIL_THR_MutexDestroy(semaphore);

    status = (sys_status == SYSTEMUTIL_STATUS_OK) ? GSA_STATUS_OK : GSA_STATUS_NOT_OK;

    return status;
}

