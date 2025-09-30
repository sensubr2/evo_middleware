 /*
    Copyright (c) NDS Limited 2011

    P R O P R I E T A R Y & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
 */


/*Yat ToDo Need to convert all the globals into function using static */

#include <string.h>
#include <diag_log.h>
#include <memman.h>
#include <memman_api.h>
#include <systemstring.h>
#include <systemutil_ctx.h>
#include <systemutil_thread.h>

#include <http_api.h>

#include "cmdc_api.h"
#include "cmdc_api_pb.h"
#include "cmdc_internal.h"
#include "cmdc_common_struct_pb.h"
#include "cmdc_communication.h"

static uint32_t         cmdcInitCounter     = 0U;
static uint32_t         cmdcInitPbCounter   = 0U;

SYSTEMUTIL_THR_Mutex_t       cmdcInitMutex = SYSTEMUTIL_THR_MUTEX_INITIALIZER;
SYSTEMUTIL_THR_Mutex_t       cmdcRequestConfgMutex = SYSTEMUTIL_THR_MUTEX_INITIALIZER;
DIAG_LOG_uiSegmentId_t       cmdcDiagSegId = 0U;

static uint16_t                            f_network_id;
uint32_t                            g_struct_pb_value =  CMDC_INTERNAL_STRUCT_PB_DISABLED;
CMDC_API_MonitorErrorCallback       g_monitorErrCallback = NULL;
SYSTEMUTIL_THR_Mutex_t              cmdcMonitorErrMutex = SYSTEMUTIL_THR_MUTEX_INITIALIZER;

uint32_t                            g_randomize_min_val = 0U;
uint32_t                            g_randomize_max_val = 0U;
uint32_t                            g_cmdcInternalServerTimeout = 0U; /* Value given by client (CMDC_API_SetServerDetails) */
uint8_t                             g_cmdcInternalServerRetries = 0U; /* Value given by client (CMDC_API_SetServerDetails) */

SYSTEMUTIL_THR_Mutex_t              g_cmdcGlobalVariableMutex = SYSTEMUTIL_THR_MUTEX_INITIALIZER;

static CMDC_API_AvailabilityStatus_t f_CmdcCurrentState = CMDC_API_AVAILABLE;
#if defined (HEADEND_METADATA_CMDC_CMC) || defined (BSKYB_SUPPORT_HEP_WITH_OIG) 
extern SYSTEMITC_API_QUEUE          g_Cmdc_HttpResponseQueue;
#endif

bool                CMDC_IsInitialized(void);
void                CMDC_IncrementInitCounter(void);
SYSTEM_STATUS       CMDC_DecrementInitCounter( uint32_t *value );
bool                CMDC_IsPbInitialized(void);
void                CMDC_IncrementPbInitCounter(void);
SYSTEM_STATUS       CMDC_DecrementPbInitCounter( uint32_t *value );
uint32_t            CMDC_GetStructOrPropertyBagValue( void );
void                CMDC_SetStructOrPropertyBagValue( uint32_t value );

void CMDC_setCurrentState(CMDC_API_AvailabilityStatus_t value);
void CMDC_getCurrentState(CMDC_API_AvailabilityStatus_t *value);

void CMDC_setNetworkId(uint16_t value)
{

    CMDC_FN_ENTRY("CMDC_setNetworkId");

    if (SYSTEMUTIL_THR_MutexLock(&g_cmdcGlobalVariableMutex) != SYSTEMUTIL_STATUS_OK)
    {
        CMDC_LOG_ERROR(("Failed to lock g_cmdcGlobalVariableMutex"));
    }
    else
    {

        f_network_id =  value;

        if(SYSTEMUTIL_THR_MutexUnlock(&g_cmdcGlobalVariableMutex) != SYSTEMUTIL_STATUS_OK)
        {
            CMDC_LOG_ERROR(("Failed to Unlock mutex"));
        }
    }

   CMDC_FN_EXIT(0);

}

void CMDC_getNetworkId(uint16_t *value)
{

    CMDC_FN_ENTRY("CMDC_getNetworkId");

    if (SYSTEMUTIL_THR_MutexLock(&g_cmdcGlobalVariableMutex) != SYSTEMUTIL_STATUS_OK)
    {
        CMDC_LOG_ERROR(("Failed to lock g_cmdcGlobalVariableMutex"));
    }
    else
    {
        *value = f_network_id;

        if(SYSTEMUTIL_THR_MutexUnlock(&g_cmdcGlobalVariableMutex) != SYSTEMUTIL_STATUS_OK)
        {
            CMDC_LOG_ERROR(("Failed to Unlock mutex"));
        }
    }

   CMDC_FN_EXIT(0);

}

bool CMDC_IsInitialized(void)
{
    bool ret_val = false;

    CMDC_FN_ENTRY("CMDC_IsInitialized");

    if (SYSTEMUTIL_THR_MutexLock(&g_cmdcGlobalVariableMutex) != SYSTEMUTIL_STATUS_OK)
    {
        CMDC_LOG_ERROR(("Failed to lock g_cmdcGlobalVariableMutex"));
    }
    else
    {

        if(cmdcInitCounter > 0U)
        {
            ret_val = true;
        }
        else
        {
            ret_val = false;
        }

        if(SYSTEMUTIL_THR_MutexUnlock(&g_cmdcGlobalVariableMutex) != SYSTEMUTIL_STATUS_OK)
        {
            CMDC_LOG_ERROR(("Failed to Unlock mutex"));
        }
    }

    CMDC_FN_EXIT(ret_val);

    return ret_val;
}
#if !defined (HEADEND_METADATA_CMDC_CMC) && !defined (BSKYB_SUPPORT_HEP_WITH_OIG)
void CMDC_IncrementInitCounter(void)
{

    CMDC_FN_ENTRY("CMDC_IncrementInitCounter");

    if (SYSTEMUTIL_THR_MutexLock(&g_cmdcGlobalVariableMutex) != SYSTEMUTIL_STATUS_OK)
    {
        CMDC_LOG_ERROR(("Failed to lock g_cmdcGlobalVariableMutex"));
    }
    else
    {
        if( CMDC_MAX_INT > cmdcInitCounter)
        {
            cmdcInitCounter++;
        }

        if(SYSTEMUTIL_THR_MutexUnlock(&g_cmdcGlobalVariableMutex) != SYSTEMUTIL_STATUS_OK)
        {
            CMDC_LOG_ERROR(("Failed to Unlock mutex"));
        }
    }

    CMDC_FN_EXIT(0);
}

void CMDC_GetInitCounter(uint32_t *value)
{
    CMDC_FN_ENTRY("CMDC_GetInitCounter");

    if (SYSTEMUTIL_THR_MutexLock(&g_cmdcGlobalVariableMutex) != SYSTEMUTIL_STATUS_OK)
    {
        CMDC_LOG_ERROR(("Failed to lock g_cmdcGlobalVariableMutex"));
    }
    else
    {
        *value = cmdcInitCounter;

        if(SYSTEMUTIL_THR_MutexUnlock(&g_cmdcGlobalVariableMutex) != SYSTEMUTIL_STATUS_OK)
        {
            CMDC_LOG_ERROR(("Failed to Unlock mutex"));
        }
    }

    CMDC_FN_EXIT(0);
}

SYSTEM_STATUS CMDC_DecrementInitCounter( uint32_t *value )
{

    SYSTEM_STATUS lStatus = CMDC_API_STATUS_FAILED;

    CMDC_FN_ENTRY("CMDC_DecrementInitCounter");

    if (SYSTEMUTIL_THR_MutexLock(&g_cmdcGlobalVariableMutex) != SYSTEMUTIL_STATUS_OK)
    {
        CMDC_LOG_ERROR(("Failed to lock g_cmdcGlobalVariableMutex"));
    }
    else
    {
        if( cmdcInitCounter > 0 )
        {
            cmdcInitCounter--;
            lStatus = CMDC_API_STATUS_OK;
        }

        *value =  cmdcInitCounter;

        if(SYSTEMUTIL_THR_MutexUnlock(&g_cmdcGlobalVariableMutex) != SYSTEMUTIL_STATUS_OK)
        {
            CMDC_LOG_ERROR(("Failed to Unlock mutex"));
        }
    }

    CMDC_FN_EXIT(0);

    return lStatus;
}
#endif

bool CMDC_IsPbInitialized(void)
{
    bool ret_val = false;

    CMDC_FN_ENTRY("CMDC_IsPbInitialized");

    if (SYSTEMUTIL_THR_MutexLock(&g_cmdcGlobalVariableMutex) != SYSTEMUTIL_STATUS_OK)
    {
        CMDC_LOG_ERROR(("Failed to lock g_cmdcGlobalVariableMutex"));
    }
    else
    {

        if(cmdcInitPbCounter > 0U)
        {
            ret_val = true;
        }
        else
        {
            ret_val = false;
        }

        if(SYSTEMUTIL_THR_MutexUnlock(&g_cmdcGlobalVariableMutex) != SYSTEMUTIL_STATUS_OK)
        {
            CMDC_LOG_ERROR(("Failed to Unlock mutex"));
        }
    }

    CMDC_FN_EXIT(ret_val);

    return ret_val;
}

void CMDC_IncrementPbInitCounter(void)
{

    CMDC_FN_ENTRY("CMDC_IncrementInitCounter");

    if (SYSTEMUTIL_THR_MutexLock(&g_cmdcGlobalVariableMutex) != SYSTEMUTIL_STATUS_OK)
    {
        CMDC_LOG_ERROR(("Failed to lock g_cmdcGlobalVariableMutex"));
    }
    else
    {
        if( CMDC_MAX_INT > cmdcInitPbCounter )
        {
            cmdcInitPbCounter++;
        }

        if(SYSTEMUTIL_THR_MutexUnlock(&g_cmdcGlobalVariableMutex) != SYSTEMUTIL_STATUS_OK)
        {
            CMDC_LOG_ERROR(("Failed to Unlock mutex"));
        }
    }

    CMDC_FN_EXIT(0);
}

void CMDC_GetPbInitCounter(uint32_t *value)
{
    CMDC_FN_ENTRY("CMDC_GetPbInitCounter");

    if (SYSTEMUTIL_THR_MutexLock(&g_cmdcGlobalVariableMutex) != SYSTEMUTIL_STATUS_OK)
    {
        CMDC_LOG_ERROR(("Failed to lock g_cmdcGlobalVariableMutex"));
    }
    else
    {
        *value = cmdcInitPbCounter;

        if(SYSTEMUTIL_THR_MutexUnlock(&g_cmdcGlobalVariableMutex) != SYSTEMUTIL_STATUS_OK)
        {
            CMDC_LOG_ERROR(("Failed to Unlock mutex"));
        }
    }

    CMDC_FN_EXIT(0);
}

SYSTEM_STATUS CMDC_DecrementPbInitCounter(uint32_t *value)
{
    SYSTEM_STATUS lStatus = CMDC_API_STATUS_FAILED;

    CMDC_FN_ENTRY("CMDC_DecrementPbInitCounter");

    if (SYSTEMUTIL_THR_MutexLock(&g_cmdcGlobalVariableMutex) != SYSTEMUTIL_STATUS_OK)
    {
        CMDC_LOG_ERROR(("Failed to lock g_cmdcGlobalVariableMutex"));
    }
    else
    {

        if( cmdcInitPbCounter > 0 )
        {
            cmdcInitPbCounter--;
            lStatus = CMDC_API_STATUS_OK;
        }

        *value = cmdcInitPbCounter;

        if(SYSTEMUTIL_THR_MutexUnlock(&g_cmdcGlobalVariableMutex) != SYSTEMUTIL_STATUS_OK)
        {
            CMDC_LOG_ERROR(("Failed to Unlock mutex"));
        }
    }

    CMDC_FN_EXIT(lStatus);

    return lStatus;

}

SYSTEM_STATUS CMDC_API_SetErrorMonitorCallback(CMDC_API_MonitorErrorCallback monitorErrCallback)
{
    SYSTEM_STATUS lStatus = CMDC_API_STATUS_FAILED;
    bool retSB = false;
    bool retPB = false;

    CMDC_FN_ENTRY("CMDC_API_SetErrorMonitorCallback");

    retSB = CMDC_IsInitialized();
    retPB = CMDC_IsPbInitialized();

    if(monitorErrCallback == NULL)
    {
        CMDC_LOG_ERROR(("Invalid parameter passed"));
        lStatus = CMDC_API_STATUS_INVALID_PARAMETER;
    }
    else if((true == retSB) || (true == retPB))
    {
        if (SYSTEMUTIL_THR_MutexLock(&cmdcMonitorErrMutex) != SYSTEMUTIL_STATUS_OK)
        {
            CMDC_LOG_ERROR(("Failed to lock mutex"));
            lStatus = CMDC_API_STATUS_FAILED;
        }
        else
        {
            g_monitorErrCallback = monitorErrCallback;

            if (SYSTEMUTIL_THR_MutexUnlock(&cmdcMonitorErrMutex) != SYSTEMUTIL_STATUS_OK)
            {
                CMDC_LOG_ERROR(("Failed to unlock mutex"));
                lStatus = CMDC_API_STATUS_FAILED;
            }
            else
            {
                lStatus = CMDC_API_STATUS_OK;
            }
        }

        lStatus = CMDC_API_STATUS_OK;
    }
    else
    {
        CMDC_LOG_ERROR(("Not intialized Pb or SB"));
    }

   CMDC_FN_EXIT(lStatus);
   return lStatus;
}

SYSTEM_STATUS CMDC_API_UnsetErrorMonitorCallback(void)
{
    SYSTEM_STATUS lStatus = CMDC_API_STATUS_FAILED;
    bool retSB = false;
    bool retPB = false;

    CMDC_FN_ENTRY("CMDC_API_UnsetErrorMonitorCallback");

    retSB = CMDC_IsInitialized();
    retPB = CMDC_IsPbInitialized();

    /*Check for the intialization for either PB or SB*/

    if (g_monitorErrCallback == NULL)
    {
        CMDC_LOG_ERROR(("Error Callback not yet Set"));
    }
    else if((true == retSB) || (true == retPB))
    {
        if (SYSTEMUTIL_THR_MutexLock(&cmdcMonitorErrMutex) != SYSTEMUTIL_STATUS_OK)
        {
            CMDC_LOG_ERROR(("Failed to lock mutex"));
            lStatus = CMDC_API_STATUS_FAILED;
        }
        else
        {
            g_monitorErrCallback = NULL;

            if (SYSTEMUTIL_THR_MutexUnlock(&cmdcMonitorErrMutex) != SYSTEMUTIL_STATUS_OK)
            {
                CMDC_LOG_ERROR(("Failed to unlock mutex"));
                lStatus = CMDC_API_STATUS_FAILED;
            }
            else
            {
                lStatus = CMDC_API_STATUS_OK;
            }
        }
    }
    else
    {
        CMDC_LOG_ERROR(("Not intialized Pb or SB"));
    }
   CMDC_FN_EXIT(lStatus);
   return lStatus;
}

void CMDC_setCurrentState(CMDC_API_AvailabilityStatus_t value)
{
    CMDC_FN_ENTRY("CMDC_setCurrentState");

    if (SYSTEMUTIL_THR_MutexLock(&g_cmdcGlobalVariableMutex) != SYSTEMUTIL_STATUS_OK)
    {
        CMDC_LOG_ERROR(("Failed to lock g_cmdcGlobalVariableMutex"));
    }
    else
    {

        f_CmdcCurrentState = value;

        if(SYSTEMUTIL_THR_MutexUnlock(&g_cmdcGlobalVariableMutex) != SYSTEMUTIL_STATUS_OK)
        {
            CMDC_LOG_ERROR(("Failed to Unlock mutex"));
        }
    }

    CMDC_FN_EXIT(0);
}

void CMDC_getCurrentState(CMDC_API_AvailabilityStatus_t *value)
{
    CMDC_FN_ENTRY("CMDC_getCurrentState");

    if (SYSTEMUTIL_THR_MutexLock(&g_cmdcGlobalVariableMutex) != SYSTEMUTIL_STATUS_OK)
    {
        CMDC_LOG_ERROR(("Failed to lock g_cmdcGlobalVariableMutex"));
    }
    else
    {

        *value = f_CmdcCurrentState;

        if(SYSTEMUTIL_THR_MutexUnlock(&g_cmdcGlobalVariableMutex) != SYSTEMUTIL_STATUS_OK)
        {
            CMDC_LOG_ERROR(("Failed to Unlock mutex"));
        }
    }

    CMDC_FN_EXIT(0);
}

/** @cond PUBLIC_API */
/*!
 * @brief
 *  This API is used Enable/Disable the CMDC-C  at run-time.
 * Please note during Disbaling the CMDC-C, it is the clients responsibilty to clean up all the resources of the existing request and response.
 * @param[in]
 *  availableStatus : The Client can enable the CMDC-C by passing the enum CMDC_API_AVAILABLE  which will enable the CMDC-C , if the Client passes the enum #CMDC_API_UNAVAILABLE it will be disabled
 *  @retval CMDC_API_STATUS_OK     if CMDC_API_Enable is successful.
 *  @retval CMDC_API_STATUS_FAILED if CMDC_API_Enable is Failed

 */
SYSTEM_STATUS CMDC_API_SetAvailability(CMDC_API_AvailabilityStatus_t  availableStatus )
{
    SYSTEM_STATUS status = CMDC_API_STATUS_FAILED;
#if defined (HEADEND_METADATA_CMDC_CMC) || defined (BSKYB_SUPPORT_HEP_WITH_OIG) 
    CMDC_API_AvailabilityStatus_t lAvailableStatus = CMDC_API_UNDEF;
#endif
    CMDC_API_AvailabilityStatus_t lCmdcCurrentState = CMDC_API_UNDEF;

    CMDC_FN_ENTRY("CMDC_API_SetAvailability");

    CMDC_getCurrentState(&lCmdcCurrentState);

    if(CMDC_API_UNDEF == availableStatus)
    {
        CMDC_LOG_ERROR(("Invalid parameters passed"));
    }
    else if(lCmdcCurrentState == availableStatus)
    {
        CMDC_LOG_WARN(("CMDC current state is already %d", availableStatus));
        status = CMDC_API_STATUS_OK;
    }
    else
    {
        CMDC_setCurrentState((CMDC_API_AvailabilityStatus_t)availableStatus);
#if defined (HEADEND_METADATA_CMDC_CMC) || defined (BSKYB_SUPPORT_HEP_WITH_OIG) 
        lAvailableStatus = availableStatus;
        if (SYSTEMITC_API_PostEvent(&g_Cmdc_HttpResponseQueue,
                                CMDC_ITC_AVAILABILITY_STATUS_NOTIFICATION,
                                (void *)(&lAvailableStatus),
                                sizeof(CMDC_API_AvailabilityStatus_t)) != SYSTEMITC_OK)
        {
            CMDC_LOG_ERROR(("Failed to post AVAILABILITY_STATUS_NOTIFICATION event"));
        }
        else
        {
            CMDC_LOG_INFO(("AVAILABILITY STATUS NOTIFICATION event posted"));
            status = CMDC_API_STATUS_OK;
        }
#endif
    }

    CMDC_FN_EXIT(status);
    return status;

}
/** @endcond */

#if 0
uint32_t CMDC_GetStructOrPropertyBagValue( void )
{

    CMDC_FN_ENTRY("CMDC_GetStructOrPropertyBagValue");
    CMDC_LOG_INFO(("The  g_struct_pb_value in CMDC_GetStructOrPropertyBagValue -> %u\n",g_struct_pb_value));
    CMDC_FN_EXIT(g_struct_pb_value);
    return g_struct_pb_value;

}


void  CMDC_SetStructOrPropertyBagValue( uint32_t value )
{
    CMDC_FN_ENTRY("CMDC_SetStructOrPropertyBagValue");

    if((value == CMDC_INTERNAL_STRUCT_ENABLED) || (value == CMDC_INTERNAL_STRUCT_PB_DISABLED))
    {
        g_struct_pb_value |= value;
    }
    CMDC_LOG_INFO(("The  value in CMDC_SetStructOrPropertyBagValue -> %u\n",value));
}
#endif


