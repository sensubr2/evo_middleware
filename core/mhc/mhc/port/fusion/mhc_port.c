/*****************************************************************************
*  Copyright (c) 2001       : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : MH Core
*  Task/Module Name    : MHC Porting header file
*  File Name           : mhc_port.c
*  Author              : Ramesh Babu P
*  Originated          : 31/10/2008
*
*  Description         : All MHC porting related functions are added here
*                        So to port MHC to any middle ware this file
*                        and mhc_port.h have to be changed
*
******************************************************************************/
/* ANSI includes */
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <assert.h>
#include <stdarg.h>

/* posix file operations */
#ifdef MHC_FS_POSIX_SUPPORTED
#include <unistd.h>
#include <fcntl.h>
#endif

/* Intermodule includes */
#include "diag.h"
#include "diag_log.h"
#include "systemtime.h"
#include "systemalarm.h"
#include "systemconfig_common.h"
#include "systemconfig.h"
#include "systemutil_thread.h"
#include "systemitc_api.h"
#include "memman_api.h"
#include "sfm_api_session.h"
#include "sfm_api_mpeg.h"
#include "sfm_api.h"
#include "apimhc.h"
#include "mhc_port.h"
#include "mhc_internal.h"
#include "mhc_port_internal.h"

#define MHC_DIAG_ID     (g_mhc_logging_id)
#define XTVFS_EOF_SEEK 1

/******************************************************************************
###############################################################################
#                  Local Defines                                            #
###############################################################################
******************************************************************************/

#ifdef XTVFS_EOF_SEEK
 /* Workaround */
#define PADDING_BLOCK_SIZE 512
#endif

/* This structure is passed as a user tag while requesting for a section*/
typedef struct _MHCP_SFM_REQUEST_
{
    SFM_API_SESSION_HANDLE      session_handle;      /*Session handle received on creation*/
    SFM_API_REQUEST_HANDLE      request_handle;      /*Request handle on request of a section collection*/
    MHC_API_HANDLE              module_handle;       /*Module handle for which the request is made*/
    void *                      filter_mem_ptr;      /* the filter params for that section*/
    MHCX_SECTION_CALLBACK       section_callback_fnc;/*Callback fruntion to be called on section acquire*/
} MHCP_SFM_REQUEST;

/*This function shallbe called when the section is acquired by SFM*/
static void MHCX_SFM_API_SESSION_Section_Listener (
                SFM_API_REQUEST_HANDLE request_handle,
                SYSTEM_STATUS status,
                uint32_t usertag,
                SFM_API_SECTION_HANDLE section_handle);

/******************************************************************************
###############################################################################
#                  Local Variables                                            #
###############################################################################
******************************************************************************/
static uint32_t f_mhc_port_module_cycle_multiplier = MHC_PORT_INTERNAL_DEFAULT_MODULE_CYCLE_MULTIPLIER;

/******************************************************************************
###############################################################################
#                 Functions                                                   #
###############################################################################
******************************************************************************/
/******************************************************************************
*  Function Name : MHCX_SFM_API_SESSION_Section_Listener
*****************************************************************************/
/*!
*  \brief            This function shallbe called when the section is acquired by SFM
*
*  \param[in]    SFM_API_REQUEST_HANDLE request_handle
*  \param[in]    SYSTEM_STATUS status
*  \param[in]    uint32_t usertag
*  \param[in]    SFM_API_SECTION_HANDLE section_handle
*
*  \return        mem_handle pointing a block.
*  \pre            memory pool is created
*
*****************************************************************************/
static void MHCX_SFM_API_SESSION_Section_Listener (
                SFM_API_REQUEST_HANDLE request_handle,
                SYSTEM_STATUS status,
                uint32_t usertag,
                SFM_API_SECTION_HANDLE section_handle)
{
    MHC_API_STATUS                    return_status = MHC_API_STATUS_NOT_OK;
    MHC_PL_SECTION_ACQUIRE            section_data;
    MHCP_SFM_REQUEST *                temp_sf_req = NULL;
    MHC_PL_MODULE_SECTION_TIMED_OUT   pl_section_timed_out;
    MHC_PL_SECTION_REQ_CANCEL_SUCCESS pl_section_req_cancelled;

    MHC_LOG_FN_ENTRY("MHCX_SFM_API_SESSION_Section_Listener");

    MHC_LOG_INFO(("status: 0x%08X req_handle: 0x%08X usertag: 0x%08X",
                  status, request_handle, usertag));
    do
    {
        /* ULive00773654 */
        if (NULL == (void *)usertag)
        {
            MHC_LOG_ERROR(("usertag is NULL"));
            return_status = MHC_API_STATUS_INVALID_PARAMETER;
            break;
        }

        temp_sf_req = (MHCP_SFM_REQUEST*)usertag;

        if (request_handle == temp_sf_req->request_handle )
        {
            switch (status)
            {
                case SFM_API_STATUS_OK:
                {
                    /* Post event to MHC que, as we cannot call SMF from callback */
                    section_data.section_handle = (uint32_t)section_handle;
                    section_data.user_tag = usertag;
                    return_status = MHC_PostEventToMHC(
                                        MHC_INT_EV_SECTION_ACQUIRE,
                                        &section_data,
                                       sizeof(MHC_PL_SECTION_ACQUIRE));
                    break;
                }

                /* CQ: 855001 */
                case SFM_API_STATUS_TIMEOUT:
                {
                    /* Handling timeout event send by SFM for particular module */
                    pl_section_timed_out.alarm_handle = MHC_API_INVALID_HANDLE;
                    pl_section_timed_out.mhc_sfm_req_handle = temp_sf_req->module_handle;

                    return_status = MHC_PostEventToMHC(
                                        MHC_INT_EV_MODULE_SECTION_TIMED_OUT,
                                        &pl_section_timed_out,
                                        sizeof(MHC_PL_MODULE_SECTION_TIMED_OUT) );
                    break;
                }

                case SFM_API_STATUS_CANCEL_SUCCESSFUL:
                {
                    /* CQ 1005497  - post a new event to MHC so that
                     * we can release the memory in MHC context.
                     * data type MHCP_SFM_REQUEST is not open to all MHC files
                     * so void pointer is used in event payload
                     */
                    pl_section_req_cancelled.sfm_req = (void*)temp_sf_req;

                    return_status = MHC_PostEventToMHC(
                                        MHC_INT_EV_SECTION_REQ_CANCEL_SUCCESS,
                                        &pl_section_req_cancelled,
                                        sizeof(MHC_PL_SECTION_REQ_CANCEL_SUCCESS) );
                    break;
                }

                case SFM_API_STATUS_VERSION_CHANGED:
                case SFM_API_STATUS_TABLE_COMPLETE:
                default:
                   MHC_LOG_INFO(("Not a valid status:0x%08X",status));
                    break;
            }
        }
        else
        {
            MHC_LOG_ERROR(("Request_handle: 0x%08X vs request handle(not desired): 0x%08X",
                           ((MHCP_SFM_REQUEST*)usertag)->request_handle,
                           request_handle));
        }
    } while(false);

    MHC_LOG_FN_EXITV();
}

/******************************************************************************
*  Function Name : MHCP_MODULE_ActionSectionAcquired
*****************************************************************************/
/*!
*  \brief            This function shall be called after receiving the section from SFM to process further.
*
*  \param[in]     MHC_PL_SECTION_ACQUIRE * section_details
*
*  \return        mem_handle pointing a block.
*  \pre            memory pool is created
*
*****************************************************************************/
MHC_API_STATUS MHCP_MODULE_ActionSectionAcquired (
                    MHC_PL_SECTION_ACQUIRE * section_details )
{
    MHC_API_STATUS          return_status = MHC_API_STATUS_NOT_OK;
    SYSTEM_STATUS           system_status;
    uint32_t                section_length;
    uint8_t *               section_data;
    MHCP_SFM_REQUEST *      sfm_request;

    MHC_LOG_FN_ENTRY("MHCP_MODULE_ActionSectionAcquired");

    do
    {
        if(NULL == section_details)
        {
            MHC_LOG_FATAL(("section_details is NULL"));
            break;
        }
        /* Get section data, if fails then ignore */
        system_status = SFM_API_MPEG_GetSection(
                            section_details->section_handle,
                            &section_length,
                            &section_data);
        if (SFM_API_STATUS_OK == system_status)
        {
            MHC_LOG_INFO(("system_status: 0x%08X section_length: %u user_tag: 0x%08X",
                          system_status,
                          section_length,
                          section_details->user_tag));
            /* call the callback function */

            sfm_request = (MHCP_SFM_REQUEST*)section_details->user_tag;
            return_status = sfm_request->section_callback_fnc(
                                            (MHC_API_TAG)(section_details->user_tag),
                                            sfm_request->module_handle,
                                            MHC_SECTION_STATE_ACQUIRED,
                                            (MHC_API_TAG)(section_details->section_handle),
                                            section_data,
                                            (uint16_t)section_length);
            if (MHC_API_STATUS_OK != return_status)
            {
                MHC_LOG_WARN(("section call back failed"));
            }
        }
        else
        {
            MHC_LOG_ERROR(("get section failed sys_status: 0x%08X", system_status));
            return_status = MHC_API_STATUS_OK;
        }
     } while(false);

    MHC_LOG_FN_EXITX(return_status);

    return(return_status);
}
/******************************************************************************
*  Function Name : MHCX_SFM_API_SESSION_State_Listener
*****************************************************************************/
/*!
*  \brief         SFM session state listener which gives acknowledgement for
*                 session suspended, destroyed, etc.
*                 Its very much important to pass this confirmation to
*                 fusion middleware, particularly when it handles at the time
*                 of mediaconnection stop notification
*
*  \param[in]     SFM_API_SESSION_HANDLE session_handle,
*  \param[in]     SYSTEM_STATUS status
*
*  \return        void
*  \pre
*
*****************************************************************************/
static void MHCX_SFM_API_SESSION_State_Listener (
                SFM_API_SESSION_HANDLE session_handle,
                SYSTEM_STATUS status)
{
    MHC_PL_SESSION_SFM_DESTROYED pl_sfm_session_destroyed;

    MHC_LOG_FN_ENTRY("MHCX_SFM_API_SESSION_State_Listener");

    MHC_LOG_PARAMS(("status: 0x%08X session_handle: 0x%08X",
                    status, session_handle));

    switch(status)
    {
        case SFM_API_STATUS_CANCEL_ALL:
            break;

        case SFM_API_STATUS_SESSION_SUSPENDED:
            break;

        case SFM_API_STATUS_SESSION_DESTROYED:
            pl_sfm_session_destroyed.sfm_session_handle = session_handle;
            (void)MHC_PostEventToMHC(MHC_INT_EV_SESSION_SFM_DESTROY_SUCCESS,
                                     &pl_sfm_session_destroyed,
                                     sizeof(MHC_PL_SESSION_SFM_DESTROYED));
            break;

        default:
            MHC_LOG_WARN(("Unknown SFM status[0x%08X] received for Session: 0x%08X",
                          status, session_handle));
            break;
    }

    MHC_LOG_FN_EXITV();
}

/* CQ: 855001 */
/******************************************************************************
*  Function Name : MHCP_Section_RequestAcquisition
*****************************************************************************/
/*!
*  \brief          This function shall place a request to acquire the MHC
*                  section with the given parameter. Middleware shall filter
*                  the section based on the given pid, table_id, app_id,
*                  module_id and version number using given media connection.
*                  There is callback function that needs to be called by
*                  middleware on receipt of requested section data.
*                  Once the request is successfully registered, middleware shall
*                  return a valid request handle that will be used for further
*                  communications.
*                  If duplicate request found, then MHC check that whether previous
*                  duplicate module is in monitoring state.
*                  Means: Acquired & Module state is Scheduled/Updating State.
*                  If so, due to limitation of the CDI, MHC can't request same
*                  module again. So, need to request with particular version, (whatever
*                  acquired) & with mode=0(Section +ve request). So that, MHC
*                  can get particular Version from the filter.
*                  This is a synchronous call.
*
*  \param[out]     request_handle   - Once the request is successfully register
*                  by middleware, it shall return a valid handle to MHC.
*                  This will be used by MHC for future communication.
*                  This shall be an unique handle to each request.
*  \param[in]      sfm_req_module_handle - This is module handle (user data) that
*                  shall be provided to the MHC through callback function.
*  \param[in]      session_info - Pointer to the MHC Internal session
*                        structure
*  \param[in]      module_info  - Pointer to the MHC Internal module
*                        structure
*                                     is made.
*  \param[in]      table_id       - Table ID of MHC, it is fixed to be 0x9E as
*                                   per MHC  specification.
*  \param[in]      version_number - Version number of the section that is
*                  requested. If the value of this parameter is
*                  "MHC_INVALID_SECTION_VERSION_NUMBER" then middleware is
*                  expected to get any version data.
*  \param[in]      create_session - flag for creating SFM session
*  \param[in]      section_callback_fnc - Callback function to be called by
*                  middleware on acquisition of requested section.
*  \param[in]      positive_version_number - Specific Module version need to request
*                       for the duplicate module request, if previous duplicate module
*                       request for monitoring.
*
*  \return         Returns the status of the request as MHC_API_STATUS.
*                  Possible values are
*                    MHC_API_STATUS_OK - Request executed successfully.
*                    MHC_API_STATUS_NOT_OK - Unknown error occurred
*
*  \pre            None.
*
*  \post           Given section request will be registered with the middleware.
*
*****************************************************************************/
MHC_API_STATUS MHCP_Section_RequestAcquisition (
                    MHC_API_TAG *               request_handle,
                    MHC_API_HANDLE              sfm_req_module_handle,
                    MHC_INT_SESSION_INFO *      session_info,
                    MHC_INT_MODULE_INFO *       module_info,
                    uint8_t                     table_id,
                    uint8_t                     version_number,
                    MHCX_SECTION_CALLBACK       section_callback_fnc,
                    uint8_t                     positive_version_number)
{
    MHC_API_STATUS                          return_status = MHC_API_STATUS_NOT_OK;
    SYSTEM_STATUS                           system_status;
    uint32_t                                priority_index = 0;
    uint32_t                                sfm_module_priority = 0;
    MHCP_SFM_REQUEST *                      sfm_request = NULL;
    SFM_API_MPEG_UserDefinedSectionFilter * filter_params = NULL;
    void *                                  mem_ptr = NULL;
    void *                                  filter_mem_ptr = NULL;
    SFM_API_SESSION_HANDLE                  session_handle = MHC_API_INVALID_HANDLE;
    uint32_t                                timeout = 0;

    MHC_LOG_FN_ENTRY("MHCP_Section_RequestAcquisition");

    MHC_LOG_PARAMS(("sfm_req_module_hdl: 0x%08X hMC=0x%08X pid: 0x%08X Table_ID: 0x%08X App_ID: 0x%08X module_id: 0x%08X Version: %u +ve_version: %u",
                    sfm_req_module_handle,
                    session_info->info.media_connection,
                    session_info->info.app_pid,
                    table_id,
                    session_info->info.app_id,
                    module_info->info.module_id,
                    version_number,
                    positive_version_number));
    do
    {
        return_status =
            MHC_MEM_POOL_AllocateMemory(
                    sizeof(SFM_API_MPEG_UserDefinedSectionFilter),
                    (void **)&filter_mem_ptr);
        if (MHC_API_STATUS_OK != return_status)
        {
            MHC_LOG_FATAL(("Memory allocation for sfm_request filter_mem_ptr: 0x%08X", filter_mem_ptr));
            break;
        }
        filter_params = (SFM_API_MPEG_UserDefinedSectionFilter*)filter_mem_ptr;

        /* Allocate required memory */
        return_status =  MHC_MEM_POOL_AllocateMemory(
                            sizeof(MHCP_SFM_REQUEST),
                            (void **)&mem_ptr);

        if (MHC_API_STATUS_OK != return_status)
        {
            MHC_LOG_FATAL(("Memory allocation for sfm_request failed"));
            break;
        }

        sfm_request = (MHCP_SFM_REQUEST*)mem_ptr;

        memset(sfm_request,0,sizeof(MHCP_SFM_REQUEST));
        sfm_request->module_handle         = sfm_req_module_handle;
        sfm_request->section_callback_fnc  = section_callback_fnc;
        sfm_request->filter_mem_ptr = filter_mem_ptr;


        MHC_LOG_PARAMS(("create session filter_mem_ptr: 0x%08X",sfm_request->filter_mem_ptr ));

        /* get & update SFM session handle */
        return_status = MHC_SFM_GetSFMSessionHandle(
                            session_info->info.media_connection,
                            (uint32_t *)&session_handle);
        if (MHC_API_STATUS_OK != return_status)
        {
            MHC_LOG_FATAL(("MHC_SFM_GetSFMSessionHandle failed for hMC=0x%08X module_handle: 0x%08X",
                           session_info->info.media_connection,
                           sfm_req_module_handle));
            break;
        }
        sfm_request->session_handle = session_handle;

        return_status = MHC_INIT_Get_Module_Priority(&priority_index);
        if(MHC_API_STATUS_OK != return_status)
        {
            MHC_LOG_FATAL(("MHC_INIT_Get_Module_Priority() failed to get priority_index"));
            break;
        }

        switch (priority_index)
        {
            case 1:
                sfm_module_priority = SFM_API_MPEG_COMMON_CONTROL_PRIORITY_SYSTEM;
                break;
            case 2:
                sfm_module_priority = SFM_API_MPEG_COMMON_CONTROL_PRIORITY_HIGH;
                break;
            case 3:
                sfm_module_priority = SFM_API_MPEG_COMMON_CONTROL_PRIORITY_MED;
                break;
            case 4:
                sfm_module_priority = SFM_API_MPEG_COMMON_CONTROL_PRIORITY_LOW;
                break;
            default:
                sfm_module_priority = 0;
                break;
        }

        if(0 == sfm_module_priority)
        {
            return_status = MHC_API_STATUS_NOT_OK;
            MHC_LOG_FATAL(("Invalid priority_index"));
            break;
        }

        if (MHC_SECTION_INVALID_VERSION == version_number)
        {
            /*
             * Calculating SFM timeout for module
             *  timeout = (f_mhc_port_module_cycle_multiplier * module timeout) + (3 * section Timeout)
             * Multiplier shall be set from configuration value.
             */
            if((!MHC_IS_FLAG_SET(session_info->info.flags, (uint32_t)MHC_API_SESSION_FLAG_OPEN_FILTER))||
               (0 == module_info->info.module_id))
            {
                if (module_info->info.total_timeout_in_ms != 0)
                {
                    timeout = (module_info->info.total_timeout_in_ms * f_mhc_port_module_cycle_multiplier) +
                                (module_info->info.section_timeout_in_ms * 3);
                }
            }
        }

        MHC_LOG_INFO(("Timeout requested to SFM: timeout %u",timeout));

        /* Create mode, mask and value */
        memset(filter_params,0,sizeof(SFM_API_MPEG_UserDefinedSectionFilter));
        filter_params->tpid = session_info->info.app_pid;

        /*
         * Don't set one shot filtering, since the same filter shared across for
         * duplicate module requests
         */
        filter_params->control = sfm_module_priority;
        filter_params->timeout = timeout;
        filter_params->usertag = (uint32_t)mem_ptr;

        /* CQ: 888673 */
        filter_params->value[0] = table_id;
        filter_params->mask[0] = 0xFF;

        if((!MHC_IS_FLAG_SET(session_info->info.flags, (uint32_t)MHC_API_SESSION_FLAG_OPEN_FILTER))||
           (0 == module_info->info.module_id))
        {
            filter_params->value[1] = module_info->info.module_id >> 8;
            filter_params->value[2] = module_info->info.module_id & 0xFF;
            filter_params->mask[1] = 0xFF;
            filter_params->mask[2] = 0xFF;

            /* CQ 1109432 */ /* Section Positive Request: Request SFM for particular version */
            if((MHC_IS_FLAG_SET(module_info->flag, MHC_MODULE_FLAG_POSITIVE_VERSION_REQ)) &&
               (0xFF != positive_version_number))
            {
                filter_params->value[3] = (positive_version_number & 0x1F) << 1;
                filter_params->mask[3] = 0x3E;
                filter_params->mode[3] = 0x00;
                MHC_RESET_FLAG(module_info->flag, MHC_MODULE_FLAG_POSITIVE_VERSION_REQ);
            }
            else
            {
                if (MHC_SECTION_INVALID_VERSION != version_number)
                {
                    /* Negative filtering and enable mode */
                    filter_params->value[3] = (version_number & 0x1F) << 1;
                    filter_params->mask[3] = 0x3E;
                    filter_params->mode[3] = 0x3E;
                    filter_params->control |= SFM_API_MPEG_CONTROL_VERSION_FILTER_NEG;
                }
            }
        }
        else
        {
            /*
             * For Set Open filter with mask for module_id 0,
             * to acquire sections with module_id != 0
             */
            filter_params->value[1] = 0x00;
            filter_params->value[2] = 0x00;

            filter_params->mode[1] = 0xFF;
            filter_params->mode[2] = 0xFF;

            filter_params->mask[1] = 0xFF;
            filter_params->mask[2] = 0xFF;
        }

        filter_params->value[6] = session_info->info.app_id;
        filter_params->mask[6] = 0xFF;

        system_status = SFM_API_MPEG_UserDefinedSectionRequestEx(
                            session_handle,
                            filter_params,
                            true,
                            &sfm_request->request_handle);
        if (SFM_API_STATUS_OK != system_status)
        {
            return_status = MHC_API_STATUS_NOT_OK;
            MHC_LOG_FATAL(("SFM_API_MPEG_UserDefinedSectionRequestEx failed status: 0x%08X", system_status));
        }
        else
        {
            return_status = MHC_API_STATUS_OK;
            *request_handle = (MHC_API_TAG)mem_ptr;

            MHC_LOG_INFO(("create req: 0x%08X status: 0x%08X mhc_req: 0x%08X sfm_hdl:0x%08X",
                          sfm_request->request_handle,
                          system_status,
                          *request_handle,
                          session_handle));
        }
    } while(false);

    if (MHC_API_STATUS_OK != return_status)
    {
        if(NULL != filter_mem_ptr)
        {
            MHC_MEM_POOL_FreeMemory((void *)filter_mem_ptr);
            filter_mem_ptr = NULL;
        }
        if(NULL != mem_ptr)
        {
            MHC_MEM_POOL_FreeMemory((void *)mem_ptr);
            mem_ptr = NULL;
        }
    }

    MHC_LOG_FN_EXITX(return_status);
    return (return_status);
}

/* CQ: 855001 */
/******************************************************************************
*  Function Name : MHCP_Section_CancelAquisition
*****************************************************************************/
/*!
*  \brief          This function shall cancel the previous section request made
*                  by MHC. It shall provide request handle, module handle and
*                  media connection to middleware to identify the particular
*                  request. Once the cancel request is successfully executed,
*                  middleware shall not make any calls to using callback
*                  function registered during the section request.
*                  This is a synchronous call.
*
*  \param[in]      request_handle   - This a unique request handle returned from
*                  middleware during section acquisition.
*  \param[in]      module_handle    - This is module handle (user data) that is
*                  provided by MHC.
*  \param[in]      media_connection - Media connection for which the section
*                  request was made.
*  \param[in]      destroy_session - flag to destroy the session
*
*  \return         Returns the status of the request as MHC_API_STATUS.
*                  Possible values are
*                    MHC_API_STATUS_OK - Request executed successfully.
*                    MHC_API_STATUS_NOT_OK - Unknown error occurred
*
*  \pre            None.
*
*  \post           Given section request will be cancelled by the middleware.
*
*****************************************************************************/
MHC_API_STATUS MHCP_Section_CancelAquisition (
                    MHC_API_TAG                  request_handle,
                    MHC_API_HANDLE               module_handle,
                    MHC_API_MEDIA_CONNECTION     media_connection)
{
    MHC_API_STATUS  return_status = MHC_API_STATUS_OK;
    SYSTEM_STATUS   system_status;
    MHCP_SFM_REQUEST *temp_sfm_req;

   /*
     * NOTE: module_handle parameter is not used presently,can be used
     *       later if required.
     */
    MHC_LOG_FN_ENTRY("MHCP_Section_CancelAquisition");
    MHC_LOG_PARAMS(("hMC=0x%08X request_handle= 0x%08X module_handle: 0x%08X",
                    media_connection, request_handle, module_handle));

    /* To Avoid PC Lint Warning */
    module_handle    = module_handle;
    media_connection = media_connection;

    temp_sfm_req = (MHCP_SFM_REQUEST *)request_handle;

    MHC_LOG_INFO(("filter_mem_ptr: 0x%08X SFM session_hdl: 0x%08X",
                  temp_sfm_req->filter_mem_ptr,
                  temp_sfm_req->session_handle));

    system_status = SFM_API_MPEG_CancelRequest(temp_sfm_req->request_handle);
    if (SFM_API_STATUS_OK != system_status)
    {
        MHC_LOG_FATAL(("SFM_API_MPEG_CancelRequest failed status: 0x%08X",system_status));
        return_status = MHC_API_STATUS_NOT_OK;
    }

    MHC_LOG_FN_EXITX(return_status);
    return (return_status);
}

/******************************************************************************
*  Function Name : MHCP_Section_RequestCancelSuccess
*****************************************************************************/
/*!
*  \brief          This function shall free both memories ( filter memory pointer
*                   and the MHCP_SFM_REQUEST pointer) which were allocated previously.
*
*  \param[in]      sfm_req - pointer to MHCP_SFM_REQUEST which need to be freed
*
*  \return         Returns the status of the request as MHC_API_STATUS.
*                  Possible values are
*                    MHC_API_STATUS_OK - Request executed successfully.
*                    MHC_API_STATUS_NOT_OK - if given pointer is NULL
*
*  \pre            MHC have already allocated memory for this pointer.
*
*  \post           NIL.
*
*****************************************************************************/
/* CQ 1005497 */
MHC_API_STATUS MHCP_Section_RequestCancelSuccess ( void * sfm_req)
{
    MHCP_SFM_REQUEST *  sfm_request;

    /*
     * FYI - WATCHOUT
     * The data type MHCP_SFM_REQUEST is not open to full
     * MHC module. so, void pointer is passed via event and
     * casted back to actual data type here in port layer.
     */
    sfm_request = (MHCP_SFM_REQUEST*)sfm_req;

    /* release sfm req memory  */
    MHC_MEM_POOL_FreeMemory((void *)(sfm_request->filter_mem_ptr));
    sfm_request->filter_mem_ptr = NULL;

    MHC_MEM_POOL_FreeMemory((void *)sfm_request);

    /* set NULL to actual pointer */
    sfm_req = NULL;

    return MHC_API_STATUS_OK;
}

/******************************************************************************
 *  Function Name : MHCP_SFM_CreateSession
 *****************************************************************************/
 /*!
 *   \brief         This function creates a new SFM session for given media
 *                  connection handle.
 *
 *  \param[in]      media_connection - handle of mediaconnection to which sfm
 *                                     sesstion to be created
 *
 *  \return         Returns the status of the request as MHC_API_STATUS.
 *                  Possible values are
 *                     MHC_API_STATUS_OK - Request executed successfully.
 *                     MHC_API_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MHC_API_STATUS MHCP_SFM_CreateSession (uint32_t media_connection)
{
    SFM_API_SESSION_HANDLE sfm_session_handle = SFM_API_SESSION_HANDLE_INVALID;
    MHC_API_STATUS    return_status           = MHC_API_STATUS_NOT_OK;
    SYSTEM_STATUS     system_status;
    uint32_t          sfm_session_size        = 0;

    MHC_LOG_FN_ENTRY("MHCP_SFM_CreateSession");

    do
    {
        MHC_INIT_Get_Session_Size(&sfm_session_size);

        /* Create a session for every request */
        system_status = SFM_API_SESSION_CreateSession(
                            sfm_session_size,
                            &sfm_session_handle,
                            MHCX_SFM_API_SESSION_Section_Listener,
                            MHCX_SFM_API_SESSION_State_Listener );
        if (SFM_API_STATUS_OK != system_status)
        {
            MHC_LOG_ERROR(("SFM_API_SESSION_CreateSession failed status: 0x%08X", system_status));
            break;
        }

        /* Assign media connection */
        system_status = SFM_API_SESSION_AssignConnection (
                            sfm_session_handle,
                            (MCM_MEDIACONN_HANDLE)media_connection,
                            SFM_API_SESSION_FlowMediumRateLargeSections);

        if (SFM_API_STATUS_OK != system_status)
        {
            MHC_LOG_ERROR(("SFM_API_SESSION_AssignConnection failed status: 0x%08X", system_status));
            break;
        }
        /* set MHC to remind this handle & MC */
        (void) MHC_SFM_SetSFMSessionHandle(
                    (uint32_t)media_connection,
                    (uint32_t)sfm_session_handle);

        /* SFM session successfully created. */
        return_status = MHC_API_STATUS_OK;
    }while(false);

    MHC_LOG_FN_EXITX(return_status);
    return return_status;
}

/******************************************************************************
 *  Function Name : MHCP_SFM_DestroySession
 *****************************************************************************/
 /*!
 *   \brief         This function destroys SFM session.
 *
 *  \param[in]      sfm_session_handle - handle to the sfm session
 *                              that needs to be deleted
 *
 *  \return         Returns the status of the request as MHC_API_STATUS.
 *                  Possible values are
 *                     MHC_API_STATUS_OK - Request executed successfully.
 *                     MHC_API_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MHC_API_STATUS MHCP_SFM_DestroySession (uint32_t sfm_session_handle)
{
    MHC_API_STATUS return_status = MHC_API_STATUS_OK;
    SYSTEM_STATUS  system_status;

    MHC_LOG_FN_ENTRY("MHCP_SFM_DestroySession");

    MHC_LOG_INFO(("calling SFM_API_SESSION_DestroySession for session handle: 0x%08X", sfm_session_handle));

    /* Destroy session, it will take care of deleting request */
    system_status = SFM_API_SESSION_DestroySession(
                            (SFM_API_SESSION_HANDLE)sfm_session_handle);
    if (SFM_API_STATUS_OK != system_status)
    {
        return_status = MHC_API_STATUS_NOT_OK;
        MHC_LOG_ERROR(("destroy session failed status: 0x%08X", system_status));
    }

    MHC_LOG_FN_EXITX(return_status);
    return return_status;
}

/******************************************************************************
*  Function Name : MHCP_FreeSectionMemory
*****************************************************************************/
/*!
*  \brief          This function shall free the memory held by the given section
*                  handle. This section is provided by the middleware via
*                  section acquired callback function (provided during section
*                  acquisition request).Upon this call middleware can free the
*                  section memory. This call is made by MHC to indicate that the
*                  section data is stored in the respective storage location
*                  and is no longer required by MHC.
*                  This is a synchronous call.
*
*  \param[in]      section_handle - This a unique section handle returned from
*                  middleware via section callback.
*
*  \return         Returns the status of the request as MHC_API_STATUS.
*                  Possible values are
*                    MHC_API_STATUS_OK - Request executed successfully.
*                    MHC_API_STATUS_NOT_OK - Unknown error occurred
*
*  \pre            MHC has processed the section data.
*
*  \post           Middleware will free the memory held by the given section
*                  handle.
*
*****************************************************************************/
MHC_API_STATUS MHCP_FreeSectionMemory (
                    MHC_API_TAG section_handle )
{
    MHC_API_STATUS return_status = MHC_API_STATUS_NOT_OK;
    SYSTEM_STATUS   system_status;

    MHC_LOG_FN_ENTRY("MHCP_FreeSectionMemory");

    system_status = SFM_API_MPEG_DeleteSection(
                        (SFM_API_SECTION_HANDLE)section_handle );
    if (SFM_API_STATUS_OK != system_status)
    {
        return_status = MHC_API_STATUS_NOT_OK;
        MHC_LOG_FATAL(("delete section conn failed status: 0x%08X", system_status));
    }
    else
    {
        return_status = MHC_API_STATUS_OK;
    }

    MHC_LOG_FN_EXITX(return_status);
    return (return_status);
}

/******************************************************************************
*  Function Name : MHCP_Assert
*****************************************************************************/
/*!
*  \brief          This function with will be used by MHC to assert when MHC
*                  reaches an expected and non-recoverable condition. It has
*                  variable parameter list (just like printf in c) to specify
*                  the reason for assert along with data (if any).
*                  This is a synchronous call.
*
*                  Note:
*                  Middleware shall log/print the reason before killing
*                      or asserting the system.
*
*  \param[in]      reason - Pointer to format string specifying the reason
*                  followed by the data.
*
*  \return         Returns the status of the request as MHC_API_STATUS.
*                  Possible values are
*                     MHC_API_STATUS_OK - Request executed successfully.
*                     MHC_API_STATUS_NOT_OK - Unknown error occurred
*
*  \pre            Unexpected and non-recoverable error occurred in MHC.
*
*  \post           System (STB) should halt..
*
*****************************************************************************/
MHC_API_STATUS MHCP_Assert (char *reason, ...)
{
    MHC_API_STATUS return_status = MHC_API_STATUS_NOT_OK;
    char          error_buffer[256];
    va_list        argptr;

    MHC_LOG_FN_ENTRY("MHCP_Assert");

    /* Error message */
    va_start(argptr, reason);
    vsprintf(error_buffer, reason, argptr);
    va_end(argptr);

    MHC_LOG_FATAL(("ASSERT REASON: %s",error_buffer));

    /*OSTimeDly(20);*/
    assert(0);

    /*Should return not_ok if assert fails.*/
    MHC_LOG_FN_EXITX(return_status);
    return (return_status);
}


/******************************************************************************
*  Function Name : MHCP_File_Open
*****************************************************************************/
/*!
*  \brief          This function shall be used by MHC to open the file with the
*                  given name and size. This provides the type of storage based
*                  on which middleware can make call to respective component to
*                  open a file. On success it shall return a valid file_handle
*                  for future operation on this file.
*                  This is a synchronous call.
*
*                  Note:
*                  Middleware shall take care of supporting all file based
*                      on storage type.
*
*  \param[in]      storage_type - Type of storage as per
*                  "MHC_API_MODULE_STORAGE_TYPE" enum.
*  \param[in]      file_name - Null terminating string containing file
*                  name to be opened.
*  \param[in]      file_size - Maximum size of a file.
*  \param[out]     file_handle - An unique handle to the opened file.
*                  This will set on success.
*  \param[in]      extra_data - Reserved for future.
*
*  \return         Returns the status of the request as MHC_API_STATUS.
*                  Possible values are
*                     MHC_API_STATUS_OK - Request executed successfully.
*                     MHC_API_STATUS_NOT_OK - Unknown error occurred.
*
*  \pre            None.
*
*  \post           Requested file shall be opened.
*
*****************************************************************************/
MHC_API_STATUS MHCP_File_Open (
                    MHC_API_MODULE_STORAGE_TYPE     type,
                    uint8_t *                       file_name,
                    MHC_API_MODULE_SIZE             file_size,
                    MHC_API_TAG *                   handle,
                    MHC_API_TAG                     extra_data )
{
    MHC_API_STATUS return_status = MHC_API_STATUS_NOT_OK;
#ifdef MHC_FS_POSIX_SUPPORTED
    int posix_fp_handle;
#endif

    MHC_LOG_FN_ENTRY("MHCP_File_Open");
    MHC_LOG_INFO(("Open file %s of size msb: %u lsb: %u",
                  file_name,
                  file_size.msb,
                  file_size.lsb));

    /* To Avoid PC Lint Warning */
    file_size   = file_size;
    extra_data  = extra_data;

#ifndef MHC_FS_POSIX_SUPPORTED
    /* Avoid compiler warning if MHC_FS_POSIX_SUPPORTED is not defined */
    handle = handle;
    file_name = file_name;
#endif

    /* Check for file type */
    switch (type)
    {
        case MHC_API_MODULE_STORAGE_TYPE_HDD:
        {
            return_status = MHC_API_STATUS_NOT_OK;
        }
        break;

        case MHC_API_MODULE_STORAGE_TYPE_BFS:
        {
            return_status = MHC_API_STATUS_NOT_OK;
        }
        break;

#ifdef MHC_FS_POSIX_SUPPORTED
        case MHC_API_MODULE_STORAGE_TYPE_POSIX:
        {
            /* CQ 1362635 - added third param for system call - open()
             * The reason is to be compliant with following NASC requirement
             * REQ-SW-EOSLNXUSR-1145. Please refer CQ for more details
             */
            posix_fp_handle = open(
                                (const char *)file_name,
                                (int)((uint32_t)O_RDWR | (uint32_t)O_CREAT),
                                (S_IWUSR|S_IRUSR));
            if(posix_fp_handle < 0)
            {
                MHC_LOG_FATAL(("open failed return status: %d", posix_fp_handle));
                return_status = MHC_API_STATUS_NOT_OK;
            }
            else
            {
                *handle = (MHC_API_TAG)posix_fp_handle;
                return_status = MHC_API_STATUS_OK;
            }
        }
        break;
#endif
        default:
            MHC_LOG_FATAL(("Module storage type %u not supported",type));
            return_status = MHC_API_STATUS_INVALID_PARAMETER;
            break;
    }

    MHC_LOG_FN_EXITX(return_status);
    return (return_status);
}

/******************************************************************************
*  Function Name : MHCP_File_Close
*****************************************************************************/
/*!
*  \brief          This function shall be used by MHC to close the opened the
*                  file with the given file handle. This will be called by MHC
*                  once all the data is written to the file.
*                  This is a synchronous call.
*
*  \param[in]      storage_type - Type of storage as per
*                  "MHC_API_MODULE_STORAGE_TYPE" enum.
*  \param[in]      file_handle - An unique handle to the opened file.
*
*  \return         Returns the status of the request as MHC_API_STATUS.
*                  Possible values are
*                     MHC_API_STATUS_OK - Request executed successfully.
*                     MHC_API_STATUS_NOT_OK - Unknown error occurred.
*
*  \pre            Requested file was opened.
*
*  \post           Requested file shall be closed.
*
*****************************************************************************/
MHC_API_STATUS MHCP_File_Close (
                    MHC_API_MODULE_STORAGE_TYPE     type,
                    MHC_API_TAG                     handle )
{
    MHC_API_STATUS return_status = MHC_API_STATUS_NOT_OK;
#ifdef MHC_FS_POSIX_SUPPORTED
    int posix_return_status;
#endif

    MHC_LOG_FN_ENTRY("MHCP_File_Close");

    MHC_LOG_PARAMS(("Close file 0x%08X of type %u",
                    handle,
                    type));

#ifndef MHC_FS_POSIX_SUPPORTED
        /* Avoid compiler warning if MHC_FS_POSIX_SUPPORTED is not defined */
        handle = handle;
#endif

    switch(type)
    {
        case MHC_API_MODULE_STORAGE_TYPE_HDD:
        {
                return_status = MHC_API_STATUS_NOT_OK;
        }
        break;
        case MHC_API_MODULE_STORAGE_TYPE_BFS:
        {
                return_status = MHC_API_STATUS_NOT_OK;
        }
        break;
#ifdef MHC_FS_POSIX_SUPPORTED
        case MHC_API_MODULE_STORAGE_TYPE_POSIX:
        {
            posix_return_status = close((int)handle);
            if(posix_return_status == 0)
            {
                return_status = MHC_API_STATUS_OK;
            }
            else
            {
                MHC_LOG_FATAL(("BFS_API_Close failed status %d", posix_return_status));
                return_status = MHC_API_STATUS_NOT_OK;
            }
        }
        break;
#endif
        default:
            MHC_LOG_FATAL(("Module storage type %u not supported", type));
            return_status = MHC_API_STATUS_INVALID_PARAMETER;
            break;
    }

    MHC_LOG_FN_EXITX(return_status);
    return (return_status);
}

/******************************************************************************
*  Function Name : MHCP_File_Seek
*****************************************************************************/
/*!
*  \brief          This function shall be used by MHC to seek with in the opened
*                  file at the required location. This is a synchronous call.
*
*                  Note:
*                  MHC shall take care not to seek beyond the file size
*                      specified during the open call.
*                  Offset shall always be from beginning of the file.
*
*  \param[in]     storage_type - Type of storage as per
*                 "MHC_API_MODULE_STORAGE_TYPE" enum.
*  \param[in]     file_handle - An unique handle to the opened file.
*  \param[in]     offset - An offset within the file starting from the
*                 beginning of the file
*
*  \return         Returns the status of the request as MHC_API_STATUS.
*                  Possible values are
*                     MHC_API_STATUS_OK - Request executed successfully.
*                     MHC_API_STATUS_NOT_OK - Unknown error occurred.
*
*  \pre            Requested file was opened..
*
*  \post           None.
*
*****************************************************************************/
MHC_API_STATUS MHCP_File_Seek (
                    MHC_API_MODULE_STORAGE_TYPE     type,
                    MHC_API_TAG                     handle,
                    MHC_API_MODULE_SIZE             offset )
{
    MHC_API_STATUS  return_status = MHC_API_STATUS_NOT_OK;
#ifdef MHC_FS_POSIX_SUPPORTED
    int             posix_return_status;
#endif

    MHC_LOG_FN_ENTRY("MHCP_File_Seek");
    MHC_LOG_INFO(("seek file 0x%08X of type %u offset.lsb %u offset.msb %u",
                  handle, type, offset.lsb, offset.msb));

#ifndef MHC_FS_POSIX_SUPPORTED
    /* Avoid compiler warning if MHC_FS_POSIX_SUPPORTED is not defined */
    handle = handle;
    offset = offset;
#endif

    switch(type)
    {
        case MHC_API_MODULE_STORAGE_TYPE_HDD:
        {
                return_status = MHC_API_STATUS_NOT_OK;
        }
        break;
        case MHC_API_MODULE_STORAGE_TYPE_BFS:
        {
               return_status = MHC_API_STATUS_NOT_OK;
        }
        break;
#ifdef MHC_FS_POSIX_SUPPORTED
        case MHC_API_MODULE_STORAGE_TYPE_POSIX:
        {
            posix_return_status = (int)lseek(
                                    (int)handle,
                                    (off_t)offset.lsb,
                                    SEEK_SET);
            if(posix_return_status < 0)
            {
                MHC_LOG_FATAL(("POSIX File seek failed return_status %d", posix_return_status));
            }
           else
           {
               return_status = MHC_API_STATUS_OK;
           }

        }
        break;
#endif
        default:
            MHC_LOG_FATAL(("Module storage type %u not supported",type));
            return_status = MHC_API_STATUS_INVALID_PARAMETER;
            break;
    }

    MHC_LOG_FN_EXITX(return_status);
    return (return_status);
}

/******************************************************************************
*  Function Name : MHCP_File_Write
*****************************************************************************/
/*!
*  \brief          This function shall be used by MHC to write the required
*                  data to the opened file. This is a synchronous call.
*
*                  Note:
*                  This call shall write the data from current position
*                      in the file.
*
*  \param[in]      storage_type - Type of storage as per
*                  "MHC_API_MODULE_STORAGE_TYPE" enum.
*  \param[in]      file_handle - An unique handle to the opened file.
*  \param[in]      buffer - Buffer containing the data to be written.
*  \param[in]      number_of_bytes - Number of bytes to be written.
*  \param[in]      extra_data - Reserved for future.
*
*  \return         Returns the status of the request as MHC_API_STATUS.
*                  Possible values are
*                     MHC_API_STATUS_OK - Request executed successfully.
*                     MHC_API_STATUS_NOT_OK - Unknown error occurred.
*
*  \pre            Requested file was opened.
*
*  \post           None.
*
*****************************************************************************/
MHC_API_STATUS MHCP_File_Write (
                    MHC_API_MODULE_STORAGE_TYPE     type,
                    MHC_API_TAG                     handle,
                    uint8_t *                       buffer,
                    uint32_t                        number_of_bytes,
                    MHC_API_TAG                     extra_data )
{
    MHC_API_STATUS return_status = MHC_API_STATUS_NOT_OK;
#ifdef MHC_FS_POSIX_SUPPORTED
    uint32_t       num_bytes_written;
#endif

    MHC_LOG_FN_ENTRY("MHCP_File_Write");
    MHC_LOG_INFO(("Write file 0x%08X of type %u num of bytes %u",
                  handle,type,number_of_bytes));

    /* To Avoid PC Lint Warning */
    extra_data = extra_data;

    /* To avoid compiler warning if MHC_FS_POSIX_SUPPORTED is not defined */
#ifndef MHC_FS_POSIX_SUPPORTED
    handle = handle;
    buffer = buffer;
    number_of_bytes = number_of_bytes;
#endif

    switch(type)
    {
        case MHC_API_MODULE_STORAGE_TYPE_HDD:
        {
                return_status = MHC_API_STATUS_NOT_OK;
        }
        break;
        case MHC_API_MODULE_STORAGE_TYPE_BFS:
        {
                 return_status = MHC_API_STATUS_NOT_OK;
        }
        break;
#ifdef MHC_FS_POSIX_SUPPORTED
        case MHC_API_MODULE_STORAGE_TYPE_POSIX:
        {
             num_bytes_written = write((int)handle, (uint8_t *) buffer,
                                               (size_t)number_of_bytes);
             if(num_bytes_written != 0 && num_bytes_written == number_of_bytes)
             {
                 return_status = MHC_API_STATUS_OK;
             }
             else
             {
                 MHC_LOG_FATAL(("Writing to file failed num_bytes_written: %u", num_bytes_written));
                 return_status = MHC_API_STATUS_NOT_OK;
             }
        }
        break;
#endif
        default:
            MHC_LOG_FATAL(("Module storage type %u not supported",type));
            return_status = MHC_API_STATUS_INVALID_PARAMETER;
            break;
    }

    MHC_LOG_FN_EXITX(return_status);
    return (return_status);
}

/* CQ: 888673 */
/******************************************************************************
 *  Function Name : MHCP_SetModuleTimer
 *****************************************************************************/
 /*!
 *   \brief         This function set the timeout only for Open filter modules.
 *
 *                  This function check the timeout value which need to be set.
 *                  If module timeout & section timeout is Zero, mhc wont set any
 *                  timeout.
 *
 *  \param[in]      module_info - Pointer to the MHC Internal module
 *                        structure which holds the information of the module request
 *                        handle with which alarm handle as to set.
 *  \param[in]      session_flag - External Session flag used to check whether
 *                                 Open filter flag set/reset.
 *
 *  \return
 *
 *****************************************************************************/
MHC_API_STATUS MHCP_SetModuleTimer (
                    MHC_INT_MODULE_INFO *   module_info,
                    uint32_t                session_flag)
{
    MHC_API_STATUS  return_status = MHC_API_STATUS_OK;
    uint32_t        time_out = 0;

    MHC_LOG_FN_ENTRY("MHCP_SetModuleTimer");

    do
    {
        if((MHC_IS_FLAG_SET(session_flag, (uint32_t)MHC_API_SESSION_FLAG_OPEN_FILTER))&&
           (0 != module_info->info.module_id))
        {
            /* ULive01139852 */
            /*
            * Sometimes for monitoring module MHC_MODULE_FLAG_ACQUIRED flag gets
            * reset result in timeout. Scenario as follows,
            *  1. When module get acquired, module flags set to the MHC_MODULE_FLAG_ACQUIRED
            *  2. Then after for Monitoring purpose MHC won't set any timer.
            *  3. If after version change of the module, when MHC gets sections
            *     MHC reset the flag MHC_MODULE_FLAG_ACQUIRED.
            *  4. While acquiring the module if MC loss/signal loss,
            *      MHC suspend the session with modules.
            *  5. When MHC get proper MC mhc resume the module, but before resume
            *     HE do one more update for that particular module, MHC get timeout.
            */
            if (!((MHC_IS_FLAG_SET(module_info->flag, MHC_MODULE_FLAG_ACQUIRED)) ||
                  (MHC_IS_FLAG_SET(module_info->flag, MHC_MODULE_FLAG_MONITOR_ALWAYS)) ||
                  (MHC_IS_FLAG_SET(module_info->flag, MHC_MODULE_FLAG_MONITOR_ONCE)) ||
                  (MHC_IS_FLAG_SET(module_info->flag, MHC_MODULE_FLAG_MONITOR_BY_AC)) ||
                  (MHC_IS_FLAG_SET(module_info->flag, MHC_MODULE_FLAG_MONITOR_BY_ACQUIRE))))
            {
                if (module_info->info.total_timeout_in_ms != 0)
                {
                    time_out = (module_info->info.total_timeout_in_ms * f_mhc_port_module_cycle_multiplier) +
                                (module_info->info.section_timeout_in_ms * 3);
                }
                else
                {
                    MHC_LOG_WARN(("Infinite timeout is set for this module handle 0x%08X", module_info->handle));
                    break;
                }

                /* set alarm for the given module*/
                return_status = MHC_SFM_SYSTEMALARM_set(module_info,time_out);

                if(MHC_API_STATUS_OK == return_status)
                {
                    MHC_LOG_INFO(("Output: time_out: %u alarm handle: 0x%08X",
                                  time_out,
                                  module_info->alarm_handle));
                }
                /* here the failure case leads to assert and hence no debug log here */
            }
        }
    } while (false);

    MHC_LOG_FN_EXITX(return_status);
    return (return_status);
}

/** @link MHCP_SetModuleCycleMultiplier() MHCP_SetModuleCycleMultiplier() @endlink */
void MHCP_SetModuleCycleMultiplier(uint32_t module_cycle_multiplier)
{
    MHC_LOG_FN_ENTRY("MHCP_SetModuleCycleMultiplier");

    MHC_LOG_INFO(("Module cycle multiplier: %u", module_cycle_multiplier));
    f_mhc_port_module_cycle_multiplier = module_cycle_multiplier;

    MHC_LOG_FN_EXITV();
}

/** @link MHCP_IsMediaConnectionValid() MHCP_IsMediaConnectionValid() @endlink */
bool MHCP_IsMediaConnectionValid(MHC_API_MEDIA_CONNECTION h_mc)
{
    bool           mc_valid = false;
    MHC_MC_INFO    *p_mc_info;

    MHC_LOG_FN_ENTRY("MHCP_IsMediaConnectionValid");

    if (MHC_API_STATUS_OK == MHC_TRIGGER_McGetInfo(h_mc, &p_mc_info))
    {
        if (NULL != p_mc_info)
        {
            mc_valid = true;
        }
    }

    MHC_LOG_FN_EXITB(mc_valid);
    return mc_valid;
}

/******************************************************************************
*  Function Name : MHCP_RequestAllModules
*****************************************************************************/
/*!
*  \brief          This function shall place a request to acquire the MHC
*                  section with the given parameter. Middleware shall filter
*                  the section based on the given pid, table_id, app_id,
*                  using given media connection.
*                  Once the request is successfully registered, middleware shall
*                  return a valid request handle that will be used for further
*                  communications.
*                  This is a synchronous call.
*
*  \param[out]     request_handle   - Once the request is successfully register
*                  by middleware, it shall return a valid handle to MHC.
*                  This will be used by MHC for future communication.
*                  This shall be an unique handle to each request.
*  \param[in]      sfm_req_module_handle - This is module handle (user data) that
*                  shall be provided to the MHC through callback function.
*  \param[in]      session_info - Pointer to the MHC Internal session
*                        structure
*  \param[in]      table_id       - Table ID of MHC, it is fixed to be 0x9E as
*                                   per MHC  specification.
*  \param[in]      section_callback_fnc - Callback function to be called by
*                  middleware on acquisition of requested section.
*
*  \return         Returns the status of the request as MHC_API_STATUS.
*                  Possible values are
*                    MHC_API_STATUS_OK - Request executed successfully.
*                    MHC_API_STATUS_NOT_OK - Unknown error occurred
*
*  \pre            None.
*
*  \post           Given section request will be registered with the middleware.
*
*****************************************************************************/
MHC_API_STATUS MHCP_RequestAllModules (
                    MHC_API_TAG *               request_handle,
                    MHC_API_HANDLE              sfm_req_module_handle,
                    MHC_INT_SESSION_INFO *      session_info,
                    UBYTE                       table_id,
                    MHCX_SECTION_CALLBACK       section_callback_fnc)
{
        return MHC_API_STATUS_NOT_OK;
}

