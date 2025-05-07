/*****************************************************************************
*  Copyright (c) 2001  : NDS
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name         :  MHC
*  Task/Module Name     :  sfm
*  File Name            :  mhc_sfm.c
*  Author               :  Mahind P G
*  Originated           :  22 Dec 2010
*
*  Description          :  All SFM interface defined here.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.10  $$Author:   mahindpg  $$Date:   Dec 22 2010 12:10:42  $
*
******************************************************************************/
/* ANSI includes */
#include <string.h>
#include <stdint.h>
#include <stdbool.h>
#include <pthread.h>

/* intermodule includes */
#include "system_common.h"
#include "diag.h"
#include "diag_log.h"
#include "systemtime.h"
#include "systemalarm.h"
#include "systemconfig_common.h"
#include "systemconfig.h"
#include "systemutil_thread.h"
#include "systemitc_api.h"
#include "memman_api.h"

/* intramodule includes */
#include "apimhc.h"
#include "mhc_port.h"
#include "mhc_internal.h"
#include "mhc_port_internal.h"
#include "mhc_free_list.h"
#include "mhc_utils.h"

#define MHC_DIAG_ID             (g_mhc_logging_id)

/* Utilities for mutex lock unlock */
#define MHC_SFM_MOD_REQ_MUTEX_LOCK()	if (SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_THR_MutexLock(&f_mhc_int_sfm_module_req_mutex)) \
                                        { \
                                            MHC_LOG_ERROR(("Failed to lock f_mhc_int_sfm_module_req_mutex")); \
                                        }

#define MHC_SFM_MOD_REQ_MUTEX_UNLOCK()	if (SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_THR_MutexUnlock(&f_mhc_int_sfm_module_req_mutex)) \
                                        { \
                                            MHC_LOG_ERROR(("Failed to lock f_mhc_int_sfm_module_req_mutex")); \
                                        }


/* MHC sfm Module Requested details */
typedef struct _MHC_INT_SFM_REQ_INFO_
{
    uint16_t                       module_id;                  /* module id */
    uint8_t                        appl_id;                    /* application id */
    uint16_t                       pid;                        /* PID value */
    uint32_t                       media_connection;           /* Media Connection */
    MHC_API_HANDLE                 sfm_req_module_handle;      /* Requested MHC module Handle */
    MHC_API_TAG                    request_handle;             /* Request handle given by the SFM */
    uint8_t                        duplicate_mod_count;        /* No of Duplicate modules */
    bool                           open_filter_flag;           /* Open filter flag for Software Filtering */
    MHC_API_HANDLE                 session_handle;             /* If Open filter flag is set,session handle is stored */
    MHC_SFM_MODULE_HANDLE_LIST *   mhc_sfm_module_handle_list; /* Sfm Module Handle list */
    MHC_SFM_MODULE_HANDLE_LIST *   open_filter_mod_hdl_list;   /* Sfm Open filter Module Handle list*/
} MHC_INT_SFM_REQ_INFO;

typedef struct _MHC_INT_SFM_SESSION_INFO_
{
    uint32_t    media_connection;       /* Media Connection */
    uint32_t    sfm_session_handle;     /* SFM session handle */
} MHC_INT_SFM_SESSION_INFO;

/* File static variables */
/* sfm module request infomation structure instance */
static MHC_INT_SFM_REQ_INFO *       f_mhc_int_sfm_module_req_info;

static SYSTEMUTIL_THR_Mutex_t       f_mhc_int_sfm_module_req_mutex; /**< Mutex to protect SFM module request list @a f_mhc_int_sfm_module_req_info. */

static MHC_INT_SFM_SESSION_INFO *   f_mhc_int_sfm_session_info;

static MHC_FREE_LIST                f_sfm_mod_free_handle_list = { NULL, 0 };

static uint16_t                     f_mhc_max_sfm_request_module;

static uint16_t                     f_mhc_max_sfm_session;

/* static functions prototypes */

static MHC_API_STATUS MHC_SFM_FindDuplicateModuleRequest(
                        MHC_INT_MODULE_INFO        *module_info,
                        const MHC_INT_SESSION_INFO *session_info,
                        uint8_t *                  duplicate_mod_index,
                        uint8_t *                  positive_version_number);

static MHC_API_STATUS MHC_SFM_StoreRequestModuleInfo(
                        MHC_API_HANDLE             req_module_handle,
                        MHC_INT_MODULE_INFO        *module_info,
                        const MHC_INT_SESSION_INFO *session_info,
                        uint8_t                    duplicate_mod_index,
                        bool                       is_duplicate_module);

static MHC_API_STATUS MHC_SFM_ResetRequestModule (
                        uint8_t         sfm_array_index,
                        MHC_API_HANDLE  module_handle);

static MHC_API_STATUS MHC_SFM_Add_ModuleNode(
                        MHC_SFM_MODULE_HANDLE_LIST **  module_handle_list,
                        MHC_SFM_MODULE_HANDLE_LIST *   new_module_handle_list);

static MHC_API_STATUS MHC_SFM_Remove_ModuleNode(
                        MHC_SFM_MODULE_HANDLE_LIST **   module_handle_list,
                        MHC_API_HANDLE                  module_handle);

static MHC_API_HANDLE MHC_SFM_GetSFMReqHandle(
                        MHC_API_HANDLE module_handle);

static MHC_API_STATUS MHC_SFM_AcquireSFMSessionRequestinfo(
                        uint32_t                    media_connection,
                        MHC_INT_SFM_SESSION_INFO ** sfm_session_info);

static MHC_API_HANDLE MHC_SFM_GetOpenFilterModHandleByModuleID(
                MHC_SFM_MODULE_HANDLE_LIST * open_filter_mod_hdl_list,
                uint16_t                     module_id);

static MHC_API_STATUS MHC_SFM_SessionCreate(
                MHC_API_MEDIA_CONNECTION media_connection);

/*****************************************************************************
 *  Function Name : MHC_SFM_MaxModuleRequestSetAndAllocate
 ****************************************************************************/
 /*!
 *  \brief        Sets and Allocates the memory for max SFM Module Requests .
 *                This function is used to initalise all the SFM request
 *                module info along with max module list.
 *                Max module request & max module list count is
 *                f_mhc_max_sfm_request_module
 *
 *  \param[in]    max_module - value read from config file
 *
 *  \return       Returns the status of the request as MHC_API_STATUS.
 *                Possible values are
 *                MHC_API_STATUS_OK - Request executed successfully.
 *                MHC_API_STATUS_NOT_OK - Unknown error occurred
 *
 *  \pre          config file has read the value
 *
 *  \post         mhc intilizes maximum module request structure(MHC_INT_SFM_REQ_INFO)
 *
 *****************************************************************************/
MHC_API_STATUS MHC_SFM_MaxModuleRequestSetAndAllocate(
                                                uint16_t max_module)
{
    MHC_API_STATUS                  return_status = MHC_API_STATUS_OK;
    void *                          temp_mem_ptr;
    MHC_SFM_MODULE_HANDLE_LIST *    module_handle_list = NULL;
    uint16_t                        index_element;
    uint8_t                         index_loop;

    MHC_LOG_FN_ENTRY("MHC_SFM_MaxModuleRequestSetAndAllocate");

    MHC_SFM_MOD_REQ_MUTEX_LOCK();

    /* Allocate memory for sfm request module information structure */
    return_status = MHC_MEM_POOL_AllocateMemory(
                        max_module * sizeof(MHC_INT_SFM_REQ_INFO),
                        &temp_mem_ptr);

    if (MHC_API_STATUS_OK == return_status)
    {
        if(NULL != temp_mem_ptr)
        {
            f_mhc_max_sfm_request_module = max_module;

            f_mhc_int_sfm_module_req_info = (MHC_INT_SFM_REQ_INFO *)temp_mem_ptr;

            memset(f_mhc_int_sfm_module_req_info,
                    0,
                    max_module * sizeof(MHC_INT_SFM_REQ_INFO));

            for( index_element = 0;
                 index_element < f_mhc_max_sfm_request_module;
                 index_element++)
            {
                f_mhc_int_sfm_module_req_info[index_element].sfm_req_module_handle =
                                        MHC_API_INVALID_HANDLE;

            }

            /* Allocate a memory for module list structure */
            return_status = MHC_MEM_POOL_AllocateMemory(
                                 max_module * sizeof(MHC_SFM_MODULE_HANDLE_LIST),
                                 &temp_mem_ptr);
            if (MHC_API_STATUS_OK == return_status)
            {
                if(NULL != temp_mem_ptr)
                {
                    module_handle_list = (MHC_SFM_MODULE_HANDLE_LIST *)temp_mem_ptr;

                    for( index_loop = 0;
                         index_loop < max_module;
                         index_loop++)
                    {
                        MHC_FREE_LIST_Push(
                             &f_sfm_mod_free_handle_list,
                             (void *)&(module_handle_list[index_loop]),
                             sizeof(MHC_SFM_MODULE_HANDLE_LIST));
                    }
                }
            }
            else
            {
                MHC_LOG_FATAL(("Allocation for module list failed temp_mem_ptr:NULL"));
                return_status= MHC_API_STATUS_NOT_OK;
            }
        }
        else
        {
            MHC_LOG_FATAL(("Allocation for module array failed temp_mem_ptr:NULL"));
            return_status= MHC_API_STATUS_NOT_OK;
        }
    }

    MHC_SFM_MOD_REQ_MUTEX_UNLOCK();

    MHC_LOG_FN_EXITX(return_status);
    return(return_status);
}

/* CQ: 865910 */
/*****************************************************************************
 *  Function Name : MHC_SFM_MaxSFMSessionInfoSetAndAllocate
 ****************************************************************************/
 /*!
 *  \brief        Sets and Allocates the memory for max SFM session info requests .
 *                This function is used to initalise all the SFM session request info.
 *                Total slots will be equal to max number of media connections. Thus
 *                one slot will be used for one media connection.
 *
 *  \param[in]    mhc_max_media_conn - value read from config file
 *
 *  \return       Returns the status of the request as MHC_API_STATUS.
 *                Possible values are
 *                MHC_API_STATUS_OK - Request executed successfully.
 *                MHC_API_STATUS_NOT_OK - Unknown error occurred
 *
 *  \pre          config file has read the value
 *
 *  \post         mhc intilizes maximum session info request structure(MHC_INT_SFM_SESSION_INFO)
 *
 *****************************************************************************/
MHC_API_STATUS MHC_SFM_MaxSFMSessionInfoSetAndAllocate(
                                                uint16_t mhc_max_media_conn)
{
    MHC_API_STATUS  return_status = MHC_API_STATUS_OK;
    void *          temp_mem_ptr = NULL;
    uint16_t        index_element = 0;

    MHC_LOG_FN_ENTRY("MHC_SFM_MaxSFMSessionInfoSetAndAllocate");

    f_mhc_max_sfm_session = mhc_max_media_conn;

    /* Allocate memory for sfm request module infomation structre */
    return_status = MHC_MEM_POOL_AllocateMemory(
                        mhc_max_media_conn * sizeof(MHC_INT_SFM_SESSION_INFO),
                        (void **)&temp_mem_ptr);

    if (MHC_API_STATUS_OK == return_status)
    {
        if(NULL != temp_mem_ptr)
        {
            f_mhc_int_sfm_session_info = (MHC_INT_SFM_SESSION_INFO *)temp_mem_ptr;
            memset(f_mhc_int_sfm_session_info,
                    0,
                    mhc_max_media_conn * sizeof(MHC_INT_SFM_SESSION_INFO));
            for( index_element = 0;
                 index_element < mhc_max_media_conn;
                 index_element++)
            {
                f_mhc_int_sfm_session_info[index_element].media_connection =
                                        MHC_API_INVALID_MEDIA_CONNECTION;
            }
        }
        else
        {
            MHC_LOG_FATAL(("Allocation for mhc session info array failed temp_mem_ptr:NULL"));
            return_status= MHC_API_STATUS_NOT_OK;
        }
    }

    MHC_LOG_FN_EXITX(return_status);
    return(return_status);
}

/*****************************************************************************
 *  Function Name : MHC_SFM_GetSFMSessionHandle
 ****************************************************************************/
 /*!
 *  \brief         This function will find the sfm session handle of the given
 *                 media connection
 *
 *                 If there are no slots available, then it returns invalid handle
 *
 *  \param[in]     media_connection - requested new media_connection
 *  \param[out]    session_handle - pointer to sfm session handle
 *
 *  \return        Returns the status of the request as MHC_API_STATUS.
 *                 Possible values are
 *                 MHC_API_STATUS_OK - if session handle found
 *                 MHC_API_STATUS_NOT_OK - if session handle not found
 *
 *****************************************************************************/
MHC_API_STATUS MHC_SFM_GetSFMSessionHandle(
                        uint32_t    media_connection,
                        uint32_t *  session_handle)
{
    MHC_API_STATUS  return_status = MHC_API_STATUS_NOT_OK;
    uint16_t        session_index = 0;

    MHC_LOG_FN_ENTRY("MHC_SFM_GetSFMSessionHandle");

    MHC_LOG_PARAMS(("Input Params: hMC=0x%08X", media_connection));

    *session_handle = MHC_API_INVALID_HANDLE;
    for (session_index = 0; session_index < f_mhc_max_sfm_session; session_index++)
    {
        if (f_mhc_int_sfm_session_info[session_index].media_connection == media_connection)
        {
            *session_handle = f_mhc_int_sfm_session_info[session_index].sfm_session_handle;
            return_status = MHC_API_STATUS_OK;
            break;
        }
    }

    MHC_LOG_FN_EXITX(return_status);
    return (return_status);
}

/*****************************************************************************
 *  Function Name : MHC_SFM_SetSFMSessionHandle
 ****************************************************************************/
 /*!
 *  \brief         This function will set the sfm session handle to the slot
 *                 of corresponding media connection
 *
 *  \param[in]     media_connection - requested new media_connection
 *  \param[in]     session_handle - sfm session handle
 *
 *  \return        Returns the status of the request as MHC_API_STATUS.
 *                 Possible values are
 *                 MHC_API_STATUS_OK - if slot found
 *                 MHC_API_STATUS_NOT_OK - if slot not found
 *
 *****************************************************************************/
MHC_API_STATUS MHC_SFM_SetSFMSessionHandle(
                        uint32_t    media_connection,
                        uint32_t    session_handle)
{
    MHC_API_STATUS  return_status = MHC_API_STATUS_NOT_OK;
    uint8_t         session_index = 0;

    MHC_LOG_FN_ENTRY("MHC_SFM_SetSFMSessionHandle");

    MHC_LOG_PARAMS(("Input Params: hMC=0x%08X session_hdl: 0x%08X",
                    media_connection,
                    session_handle));

    for (session_index = 0; session_index < f_mhc_max_sfm_session; session_index++)
    {
        if (f_mhc_int_sfm_session_info[session_index].media_connection == media_connection)
        {
            f_mhc_int_sfm_session_info[session_index].sfm_session_handle = session_handle;
            return_status = MHC_API_STATUS_OK;
            break;
        }
    }

    MHC_LOG_FN_EXITX(return_status);
    return (return_status);
}

/*****************************************************************************
 *  Function Name : MHC_SFM_GetMediaConnectionHandle
 ****************************************************************************/
 /*!
 *  \brief         This function will find the media connection for the given
 *                 SFM session handle
 *
 *                 If there are no slots available, then it returns invalid handle
 *
 *  \param[out]    media_connection - pointer to media_connection
 *  \param[in]     session_handle - sfm session handle
 *
 *  \return        Returns the status of the request as MHC_API_STATUS.
 *                 Possible values are
 *                 MHC_API_STATUS_OK - if session handle found
 *                 MHC_API_STATUS_NOT_OK - if session handle not found
 *
 *****************************************************************************/
MHC_API_STATUS MHC_SFM_GetMediaConnectionHandle(
                        uint32_t    session_handle,
                        uint32_t *  media_connection)
{
    MHC_API_STATUS  return_status = MHC_API_STATUS_NOT_OK;
    uint8_t         session_index = 0;

    MHC_LOG_FN_ENTRY("MHC_SFM_GetMediaConnectionHandle");

    MHC_LOG_PARAMS(("Input Params: session_hdl: 0x%08X", session_handle));

    *media_connection = MHC_API_INVALID_MEDIA_CONNECTION;

    for (session_index = 0; session_index < f_mhc_max_sfm_session; session_index++)
    {
        if (f_mhc_int_sfm_session_info[session_index].sfm_session_handle == session_handle)
        {
            *media_connection = f_mhc_int_sfm_session_info[session_index].media_connection;
            return_status = MHC_API_STATUS_OK;
            break;
        }
    }

    MHC_LOG_FN_EXITX(return_status);
    return (return_status);
}

/*****************************************************************************
 *  Function Name : MHC_SFM_AcquireSFMSessionRequestinfo
 ****************************************************************************/
 /*!
 *  \brief         This function will find the sfm session info of the given
 *                 media connection, if not found it acquires sfm session info
 *                 slot and returns the pointer to the slot
 *
 *                 If there are no slots available, then it returns NULL
 *
 *  \param[in]     media_connection -requested new media_connection
 *  \param[out]    sfm_session_info -pointer to sfm session info slot if found
 *                 else NULL
 *
 *  \return        Returns the status of the request as MHC_API_STATUS.
 *                 Possible values are
 *                 MHC_API_STATUS_OK - if slot found
 *                 MHC_API_STATUS_NOT_OK - if slot not found
 *
 *****************************************************************************/
static MHC_API_STATUS MHC_SFM_AcquireSFMSessionRequestinfo(
                        uint32_t                    media_connection,
                        MHC_INT_SFM_SESSION_INFO ** sfm_session_info)
{
    MHC_API_STATUS  return_status = MHC_API_STATUS_NOT_OK;
    uint8_t         session_index = 0;

    MHC_LOG_FN_ENTRY("MHC_SFM_AcquireSFMSessionRequestinfo");

    *sfm_session_info = NULL;
    for (session_index = 0; session_index < f_mhc_max_sfm_session; session_index++)
    {
        if (f_mhc_int_sfm_session_info[session_index].media_connection == media_connection)
        {
            *sfm_session_info = &f_mhc_int_sfm_session_info[session_index];
            return_status = MHC_API_STATUS_OK;
            break;
        }
    }

    /* if no match found then find a free node */
    if (session_index == f_mhc_max_sfm_session)
    {
        for (session_index = 0; session_index < f_mhc_max_sfm_session; session_index++)
        {
            if (f_mhc_int_sfm_session_info[session_index].media_connection ==
                                                            MHC_API_INVALID_MEDIA_CONNECTION)
            {
                f_mhc_int_sfm_session_info[session_index].media_connection = media_connection;
                *sfm_session_info = &f_mhc_int_sfm_session_info[session_index];

                return_status = MHC_API_STATUS_OK;
                break;
            }
        }
    }

    MHC_LOG_FN_EXITX(return_status);
    return (return_status);
}

/*****************************************************************************
 *  Function Name : MHC_SFM_FreeSFMSessionRequestinfo
 ****************************************************************************/
 /*!
 *  \brief         This function will find the sfm session info of the given
 *                 media connection and decrement the request count by one.
 *                 Updated request count will be returned
 *
 *  \param[in]     media_connection -requested new media_connection
 *
 *  \return        Returns the status of the request as MHC_API_STATUS.
 *                 Possible values are
 *                 MHC_API_STATUS_OK - if slot found
 *                 MHC_API_STATUS_NOT_OK - if slot not found
 *
 *****************************************************************************/
static MHC_API_STATUS MHC_SFM_FreeSFMSessionRequestinfo(
                        uint32_t    media_connection)
{
    MHC_API_STATUS  return_status = MHC_API_STATUS_NOT_OK;
    uint8_t         session_index = 0;

    MHC_LOG_FN_ENTRY("MHC_SFM_FreeSFMSessionRequestinfo");

    MHC_LOG_PARAMS(("Input Params: hMC=0x%08X", media_connection));

    for (session_index = 0; session_index < f_mhc_max_sfm_session; session_index++)
    {
        if (f_mhc_int_sfm_session_info[session_index].media_connection == media_connection)
        {
            f_mhc_int_sfm_session_info[session_index].media_connection = MHC_API_INVALID_MEDIA_CONNECTION;
            f_mhc_int_sfm_session_info[session_index].sfm_session_handle = MHC_API_INVALID_HANDLE;

            return_status = MHC_API_STATUS_OK;
            break;
        }
    }

    MHC_LOG_FN_EXITX(return_status);
    return (return_status);
}

/*****************************************************************************
 *  Function Name : MHC_SFM_FindDuplicateModuleRequest
 ****************************************************************************/
 /*!
 *  \brief         This function is used to find any duplicate request already
 *                 done to the DBM/SFM.If is already requested then returning
 *                 the module index of  previously request same module info.
 *
 *                  If duplicate request found, then MHC check that whether previous
 *                  duplicate module is in monitoring state.
 *                  Means: Acquired & Module state is Scheduled/Updating State.
 *                  If so, due to limitation of the CDI, MHC can't request same
 *                  module again. So, need to request with particular version, (whatever
 *                  acquired) & with mode=0(Section +ve request). So that, MHC
 *                  can get particular Version from the filter.
 *
 *                  This function check the duplicate request by comparing
 *                  module_id, app_id &Media connection.
 *
 *  \param[in]      module_info - Pointer to the MHC Internal module
 *                        structure.
 *  \param[in]      session_info - Pointer to the MHC Internal session
 *                        structure.
 *  \param[out]     duplicate_mod_index - index of the previously request same module
 *  \param[out]     positive_version_number - This will get the version of the module
 *                          which is already acquired & put it for monitoring.
 *
 *  \return        Returns the status of the request as MHC_API_STATUS.
 *                 Possible values are
 *                 MHC_API_STATUS_OK - if duplicate module request not found.
 *                 MHC_API_STATUS_NOT_OK - if duplicate module request found
 *
 *****************************************************************************/
static MHC_API_STATUS MHC_SFM_FindDuplicateModuleRequest(
                            MHC_INT_MODULE_INFO *       module_info,
                            const MHC_INT_SESSION_INFO *session_info,
                            uint8_t *                   duplicate_mod_index,
                            uint8_t *                   positive_version_number)
{
    MHC_API_STATUS                  return_status = MHC_API_STATUS_OK;
    uint16_t                        index_element;
    MHC_INT_MODULE_INFO *           duplicate_module_info = NULL;

    MHC_LOG_FN_ENTRY("MHC_SFM_FindDuplicateModuleRequest");

    MHC_LOG_PARAMS(("Input Params: module_id: 0x%X, app_id: 0x%X, hMC=0x%08X duplicate_mod_index=%u",
                    module_info->info.module_id,
                    session_info->info.app_id,
                    session_info->info.media_connection,
                    *duplicate_mod_index));

    MHC_SFM_MOD_REQ_MUTEX_LOCK();

    do
    {
        /* reseting the index */
        *duplicate_mod_index = MHC_INVALID_INDEX;

        for( index_element = 0;
             index_element < f_mhc_max_sfm_request_module;
             index_element++)
        {
            /* CQ 791834 */ /* Duplicate Module Request need to be handled
            for Multiple Roots for same MC.*/
            if((!MHC_IS_FLAG_SET(session_info->info.flags, (uint32_t)MHC_API_SESSION_FLAG_OPEN_FILTER)) &&
                (module_info->info.module_id == f_mhc_int_sfm_module_req_info[index_element].module_id) &&
               (session_info->info.app_id == f_mhc_int_sfm_module_req_info[index_element].appl_id) &&
               (session_info->info.app_pid == f_mhc_int_sfm_module_req_info[index_element].pid) &&
               (session_info->info.media_connection == f_mhc_int_sfm_module_req_info[index_element].media_connection))
            {
                /* CQ 1109432 */ /* If duplicate request found, then need to check, whether pervious
                duplicate module is acquired & put for monitoring. If so, get the acquired version from that module
                for doing +ve section request */
                duplicate_module_info = MHC_MODULE_GetModuleInfo(
                                f_mhc_int_sfm_module_req_info[index_element].mhc_sfm_module_handle_list->module_handle);

                if((NULL != duplicate_module_info) &&
                   (MHC_IS_FLAG_SET(duplicate_module_info->flag, MHC_MODULE_FLAG_ACQUIRED)) &&
                   (!MHC_IS_FLAG_SET(module_info->flag, MHC_MODULE_FLAG_ACQUIRED)) &&
                   ((MHC_MODULE_STATE_SCHEDULED == duplicate_module_info->state) ||
                   (MHC_MODULE_STATE_UPDATING == duplicate_module_info->state)))
                {
                    MHC_LOG_INFO(("Duplicate Module With Positive Version Number: [%u]", duplicate_module_info->version));

                    MHC_SET_FLAG(module_info->flag, MHC_MODULE_FLAG_POSITIVE_VERSION_REQ);
                    *positive_version_number = duplicate_module_info->version;
                    break;
                }

                MHC_LOG_INFO(("Duplicate Module Request Found"));

                *duplicate_mod_index = (uint8_t)index_element;
                return_status = MHC_API_STATUS_NOT_OK;
                break;
            }
        }
     } while (false);

    MHC_SFM_MOD_REQ_MUTEX_UNLOCK();

    MHC_LOG_FN_EXITX(return_status);
    return(return_status);
}

/*****************************************************************************
 *  Function Name : MHC_SFM_StoreRequestModuleInfo
 ****************************************************************************/
 /*!
 *  \brief         This function stores the info of the module which is
 *                 requested to the DBM.
 *
 *                  Two types of info is getting stored into the MHC_INT_SFM_REQ_INFO.
 *                  1. For new Module request:
 *                              Stores new requested module handle, module id,
 *                              app id, media connection reseting
 *                              duplicate_mod_count to default(1).
 *                  2. For Duplicate Module Request:
 *                              If is_duplicate_module flag is set, then  new module
 *                              handle is getting stored into the module list
 *                              of sfm request module info by using duplicate_mod_index.
 *
 *  \param[in]      req_module_handle - This is mhc dummy module request handle.
                                      1. New request module handnle OR
 *                                     2. MHC_API_INVALID_HANDLE for duplicate request
 *  \param[in]      module_info - Pointer to the MHC Internal module
 *                        structure.
 *  \param[in]      session_info - Pointer to the MHC Internal session
 *                        structure.
 *  \param[in]      duplicate_mod_index -1. Index of the previously request
 *                                          same module if duplicate
 *                                       2. MHC_INVALID_INDEX for new request.
 *  \param[in]      is_duplicate_module -   1. True, if request for storing
 *                                              duplicate module
 *                                          2. False,if new module request.
 *
 *  \return         Returns the status of the request as MHC_API_STATUS.
 *                  Possible values are
 *                  MHC_API_STATUS_OK - Request executed successfully.
 *                  MHC_API_STATUS_NOT_OK - Unknown error occurred
 *                  MHC_API_STATUS_INVALID_PARAMETER - Invalid Parameters.
 *

 *****************************************************************************/
static MHC_API_STATUS MHC_SFM_StoreRequestModuleInfo(
                            MHC_API_HANDLE             req_module_handle,
                            MHC_INT_MODULE_INFO        *module_info,
                            const MHC_INT_SESSION_INFO *session_info,
                            uint8_t                    duplicate_mod_index,
                            bool                       is_duplicate_module)
{
    MHC_API_STATUS                  return_status = MHC_API_STATUS_NOT_OK;
    uint16_t                        index_element;
    MHC_SFM_MODULE_HANDLE_LIST *    module_handle_list = NULL;
    MHC_SFM_MODULE_HANDLE_LIST *    open_filer_mod_hdl_list = NULL;

    MHC_LOG_FN_ENTRY("MHC_SFM_StoreRequestModuleInfo");

    /* CQ 791834 */ /* Duplicate Module Request need to be handled
    for Multiple Roots for same MC.*/
    MHC_LOG_PARAMS(("Input Params: req_module_hdl: 0x%X, module_hdl: 0x%X module_id: 0x%X, \
                    app_id :0x%X pid: 0x%X hMC=0x%08X dup_mod_index: 0x%X \
                    is_dup_module: %d",
                    req_module_handle,
                    module_info->handle,
                    module_info->info.module_id,
                    session_info->info.app_id,
                    session_info->info.app_pid,
                    session_info->info.media_connection,
                    duplicate_mod_index,
                    is_duplicate_module));

    MHC_SFM_MOD_REQ_MUTEX_LOCK();

    do
    {
        if(MHC_API_INVALID_HANDLE == module_info->handle)
        {
            MHC_LOG_ERROR(("module_handle is Invalid"));
            return_status = MHC_API_STATUS_INVALID_PARAMETER;
           break;
        }

        if(!is_duplicate_module)
        {
            /* CQ: 888673 */ /* support for software section filtering */
            /* Already Openfilter modoule requested */
            if((MHC_API_INVALID_HANDLE == req_module_handle) &&
               (MHC_IS_FLAG_SET(session_info->info.flags, (uint32_t)MHC_API_SESSION_FLAG_OPEN_FILTER)) &&
               (0 != module_info->info.module_id))
            {
                for( index_element = 0;
                     index_element < f_mhc_max_sfm_request_module;
                     index_element++)
                {
                    if((MHC_API_INVALID_HANDLE !=
                            f_mhc_int_sfm_module_req_info[index_element].sfm_req_module_handle ) &&
                       (session_info->handle == f_mhc_int_sfm_module_req_info[index_element].session_handle))
                    {
                        /* Assign request_handle for duplicate module with original request_handle */
                        module_info->request_handle = f_mhc_int_sfm_module_req_info[index_element].request_handle;

                        /* get free module list Node */
                        open_filer_mod_hdl_list =
                            (MHC_SFM_MODULE_HANDLE_LIST *)MHC_FREE_LIST_Pop(&f_sfm_mod_free_handle_list);
                        if(NULL == open_filer_mod_hdl_list)
                        {
                            MHC_LOG_ERROR(("open_filer_mod_hdl_list is NULL"));
                            return_status = MHC_API_STATUS_NOT_OK;
                            break;
                        }

                        open_filer_mod_hdl_list->module_handle = module_info->handle;
                        open_filer_mod_hdl_list->module_id     = module_info->info.module_id;
                        open_filer_mod_hdl_list->next          = NULL;

                        return_status = MHC_SFM_Add_ModuleNode(
                                        &f_mhc_int_sfm_module_req_info[index_element].open_filter_mod_hdl_list,
                                        open_filer_mod_hdl_list);
                        if(MHC_API_STATUS_OK != return_status)
                        {
                            MHC_LOG_ERROR(("MHC_SFM_Add_ModuleNode()=0x%08X failed", return_status));
                        }
                        break;
                    }
                }
            }
            /* First time request for module acquisition
            for Open filter as well as normal modules */
            else
            {
                for( index_element = 0;
                     index_element < f_mhc_max_sfm_request_module;
                     index_element++)
                {
                    if(MHC_API_INVALID_HANDLE ==
                            f_mhc_int_sfm_module_req_info[index_element].sfm_req_module_handle)
                    {
                        /* store new module id, app_id, media_connection & req_module_handle */
                        if((MHC_IS_FLAG_SET(session_info->info.flags, (uint32_t)MHC_API_SESSION_FLAG_OPEN_FILTER)) &&
                            (0 != module_info->info.module_id))
                        {
                            f_mhc_int_sfm_module_req_info[index_element].module_id        =
                                                                                        0xFFFFU; /* Need to add proper Macro */
                            f_mhc_int_sfm_module_req_info[index_element].open_filter_flag =
                                                                                        true;
                            f_mhc_int_sfm_module_req_info[index_element].session_handle=
                                                                                        session_info->handle; /* Need to add proper Macro */
                        }
                        else
                        {
                            f_mhc_int_sfm_module_req_info[index_element].module_id          =
                                                                                        module_info->info.module_id;
                            f_mhc_int_sfm_module_req_info[index_element].open_filter_flag  =
                                                                                        false;
                            f_mhc_int_sfm_module_req_info[index_element].session_handle=
                                                                                        MHC_API_INVALID_HANDLE; /* Need to add proper Macro */
                        }
                        f_mhc_int_sfm_module_req_info[index_element].appl_id                =
                                                                                    session_info->info.app_id;
                        f_mhc_int_sfm_module_req_info[index_element].pid                    =
                                                                                    session_info->info.app_pid;
                        f_mhc_int_sfm_module_req_info[index_element].media_connection       =
                                                                                    session_info->info.media_connection;
                        f_mhc_int_sfm_module_req_info[index_element].sfm_req_module_handle  =
                                                                                    req_module_handle;
                        f_mhc_int_sfm_module_req_info[index_element].duplicate_mod_count    =
                                                                                    1;
                        f_mhc_int_sfm_module_req_info[index_element].request_handle         =
                                                                                    module_info->request_handle;

                        if((MHC_IS_FLAG_SET(session_info->info.flags, (uint32_t)MHC_API_SESSION_FLAG_OPEN_FILTER)) &&
                            (0 != module_info->info.module_id))
                        {
                            /* get free module list Node */
                            open_filer_mod_hdl_list =
                                (MHC_SFM_MODULE_HANDLE_LIST *)MHC_FREE_LIST_Pop(&f_sfm_mod_free_handle_list);
                            if(NULL == open_filer_mod_hdl_list)
                            {
                                MHC_LOG_ERROR(("open_filer_mod_hdl_list is NULL"));
                                return_status = MHC_API_STATUS_NOT_OK;
                                break;
                            }

                            open_filer_mod_hdl_list->module_handle = module_info->handle;
                            open_filer_mod_hdl_list->module_id     = module_info->info.module_id;
                            open_filer_mod_hdl_list->next          = NULL;

                            return_status = MHC_SFM_Add_ModuleNode(
                                            &f_mhc_int_sfm_module_req_info[index_element].open_filter_mod_hdl_list,
                                            open_filer_mod_hdl_list);
                            if(MHC_API_STATUS_OK != return_status)
                            {
                                MHC_LOG_ERROR(("MHC_SFM_Add_ModuleNode()=0x%08X failed", return_status));
                            }
                        }
                        else
                        {
                            /* get free module list Node */
                            module_handle_list =
                                (MHC_SFM_MODULE_HANDLE_LIST *)MHC_FREE_LIST_Pop(&f_sfm_mod_free_handle_list);
                            if(NULL == module_handle_list)
                            {
                                MHC_LOG_ERROR(("module_handle_list is NULL"));
                                return_status = MHC_API_STATUS_NOT_OK;
                                break;
                            }

                            module_handle_list->module_handle = module_info->handle;
                            module_handle_list->module_id     = 0xFFFFU;
                            module_handle_list->next          = NULL;

                            return_status = MHC_SFM_Add_ModuleNode(
                                            &f_mhc_int_sfm_module_req_info[index_element].mhc_sfm_module_handle_list,
                                            module_handle_list);
                            if(MHC_API_STATUS_OK != return_status)
                            {
                                MHC_LOG_ERROR(("MHC_SFM_Add_ModuleNode()=0x%08X failed", return_status));
                            }
                        }
                        break;
                    }
                }
            }
        }
        else
        {
            /* get free module list Node */
            module_handle_list =
                (MHC_SFM_MODULE_HANDLE_LIST *)MHC_FREE_LIST_Pop(&f_sfm_mod_free_handle_list);
            if(NULL == module_handle_list)
            {
                MHC_LOG_ERROR(("module_handle_list is NULL"));
                return_status = MHC_API_STATUS_NOT_OK;
                break;
            }

            module_handle_list->module_handle = module_info->handle;
            module_handle_list->module_id     = 0xFFFFU;
            module_handle_list->next          = NULL;

            return_status = MHC_SFM_Add_ModuleNode(
                            &f_mhc_int_sfm_module_req_info[duplicate_mod_index].mhc_sfm_module_handle_list,
                            module_handle_list);
            if(MHC_API_STATUS_OK != return_status)
            {
                MHC_LOG_ERROR(("MHC_SFM_Add_ModuleNode()=0x%08X failed", return_status));
                break;
            }
            f_mhc_int_sfm_module_req_info[duplicate_mod_index].duplicate_mod_count++;

            /* Assign request_handle for duplicate module with original request_handle */
            module_info->request_handle = f_mhc_int_sfm_module_req_info[duplicate_mod_index].request_handle;

            MHC_LOG_INFO(("duplicate_mod_count is : %u",
                          f_mhc_int_sfm_module_req_info[duplicate_mod_index].duplicate_mod_count));
        }
    }while (false);
    MHC_SFM_MOD_REQ_MUTEX_UNLOCK();

    MHC_LOG_FN_EXITX(return_status);
    return(return_status);
}

/******************************************************************************
 *  Function Name : MHC_SFM_GetSFMReqHandle
 *****************************************************************************/
 /*!
 *  \brief         : This function gets the sfm req module handle by
 *                  using actual module handle.
 *
 *  \param[in]     : module_handle - Unique media connection.
 *
 *  \return        : MHC_API_HANDLE-
 *                      If proper module handle is getting matched in
 *                      module handle list, then returns proper
 *                      sfm_module_handle.
 *
 *****************************************************************************/
static MHC_API_HANDLE MHC_SFM_GetSFMReqHandle(
                                    MHC_API_HANDLE module_handle)
{
    MHC_API_STATUS                  return_status = MHC_API_STATUS_NOT_OK;
    MHC_API_HANDLE                  sfm_module_handle = MHC_API_INVALID_HANDLE;
    uint16_t                        index_element;
    MHC_SFM_MODULE_HANDLE_LIST *    module_handle_list = NULL;

    MHC_LOG_FN_ENTRY("MHC_SFM_GetSFM_ReqHandlebyModuleHandle");

    MHC_SFM_MOD_REQ_MUTEX_LOCK();

    do
    {
        if (MHC_API_INVALID_HANDLE == module_handle)
        {
            MHC_LOG_ERROR(("module_handle is Invalid"));
            return_status = MHC_API_STATUS_INVALID_PARAMETER;
           break;
        }

        for( index_element = 0;
             index_element < f_mhc_max_sfm_request_module;
             index_element++)
        {
            if((f_mhc_int_sfm_module_req_info[index_element].open_filter_flag) &&
               (MHC_API_INVALID_HANDLE != f_mhc_int_sfm_module_req_info[index_element].session_handle))
            {
                /* Get Open filter module handle list */
                module_handle_list =
                    f_mhc_int_sfm_module_req_info[index_element].open_filter_mod_hdl_list;
            }
            else
            {
                /* Get non-open filter module handle list */
                module_handle_list =
                        f_mhc_int_sfm_module_req_info[index_element].mhc_sfm_module_handle_list;
            }

            while(NULL != module_handle_list)
            {
                if(module_handle == module_handle_list->module_handle)
                {
                    sfm_module_handle = f_mhc_int_sfm_module_req_info[index_element].sfm_req_module_handle;
                    return_status = MHC_API_STATUS_OK;
                    break;
                }
                module_handle_list = module_handle_list->next;
            }

            /* If sfm module handle got found,
             break out-of the loop */
            if(MHC_API_STATUS_OK == return_status)
            {
                break;
            }
        }
    } while(false);

    MHC_SFM_MOD_REQ_MUTEX_UNLOCK();

     /*lint -e550*/ /* To avoid PC Lint for return_status */
    MHC_LOG_FN_EXITX(return_status);
    return(sfm_module_handle);
}
/*lint +e550*/

/******************************************************************************
 *  Function Name : MHC_SFM_Module_GetUniqueHandle
 *****************************************************************************/
 /*!
 *  \brief          This function generates the unique sfm request handle
 *                  by using free index, which will be given to the SFM.
 *
 *  \param          None
 *
 *  \return         MHC_API_HANDLE.
 *
 *****************************************************************************/
static MHC_API_HANDLE MHC_SFM_Module_GetUniqueHandle(void)
{
    uint16_t        index_element;
    MHC_API_HANDLE  sfm_module_handle = MHC_API_INVALID_HANDLE;

    MHC_LOG_FN_ENTRY("MHC_SFM_Module_GetUniqueHandle");

    MHC_SFM_MOD_REQ_MUTEX_LOCK();

    for( index_element = 0;
         index_element < f_mhc_max_sfm_request_module;
         index_element++)
    {
        if(MHC_API_INVALID_HANDLE ==
                f_mhc_int_sfm_module_req_info[index_element].sfm_req_module_handle)
        {
            /* Generate sfm module handle from index */
            sfm_module_handle = MHC_SFM_CREATE_MODULE_HANDLE(
                                            index_element);
           break;
        }
    }

    MHC_SFM_MOD_REQ_MUTEX_UNLOCK();

    MHC_LOG_FN_EXITX(sfm_module_handle);

    return(sfm_module_handle);
}

/******************************************************************************
 *  Function Name : MHC_SFM_Add_ModuleNode
 *****************************************************************************/
 /*!
 *  \brief        : This function adds the the given new module handle list into
 *                  the mhc_sfm_module_handle_list
 *
 *  \param[in]     : module_handle_list - Head of the module list node.
 *  \param[in]     : new_module_handle_list     - new module info/list which
 *                                          needs to be added.
 *
 *  \return       Returns the status of the request as MHC_API_STATUS.
 *                Possible values are
 *                MHC_API_STATUS_OK - Request executed successfully.
 *                MHC_API_STATUS_NOT_OK - Unknown error occurred
 *                MHC_API_STATUS_INVALID_PARAMETER - Invalid Parameters.
 *
 *****************************************************************************/
static MHC_API_STATUS MHC_SFM_Add_ModuleNode(
                    MHC_SFM_MODULE_HANDLE_LIST **  module_handle_list,
                    MHC_SFM_MODULE_HANDLE_LIST *   new_module_handle_list)
{
    MHC_API_STATUS    return_status = MHC_API_STATUS_NOT_OK;

    MHC_LOG_FN_ENTRY("MHC_SFM_Add_ModuleNode");

    do
    {
        if(NULL == module_handle_list || NULL == new_module_handle_list)
        {
            MHC_LOG_ERROR(("One of the parameter is NULL module_handle_list: 0x%08X, new_module_handle_list: 0x%08X",
                           module_handle_list,
                           new_module_handle_list));
            return_status = MHC_API_STATUS_INVALID_PARAMETER;
            break;
        }

        if(NULL == *module_handle_list)
        {
            *module_handle_list = new_module_handle_list;
        }
        else
        {
            new_module_handle_list->next  = *module_handle_list;
            *module_handle_list           = new_module_handle_list;
        }
        return_status = MHC_API_STATUS_OK;
    } while(false);

    MHC_LOG_FN_EXITX(return_status);
    return(return_status);
}

/*lint -e613*/ /* To avoid Possible use of null pointer warning which is not valids*/
/******************************************************************************
 *  Function Name : MHC_SFM_Remove_ModuleNode
 *****************************************************************************/
 /*!
 *  \brief        : This function remove the module handle from the given
 *                  mhc sfm module handle list.
 *
 *  \param[in]    : module_handle_list - Head of the module list node.
 *  \param[in]    : module_handle        -  module_handle which need to removed.
 *
 *  \return       : Returns the status of the request as MHC_API_STATUS.
 *                  Possible values are
 *                  MHC_API_STATUS_OK - Request executed successfully.
 *                  MHC_API_STATUS_NOT_OK - Unknown error occurred
 *                  MHC_API_STATUS_INVALID_PARAMETER - Invalid Parameters.
 *
 *****************************************************************************/
 static MHC_API_STATUS MHC_SFM_Remove_ModuleNode(
                    MHC_SFM_MODULE_HANDLE_LIST **   module_handle_list,
                    MHC_API_HANDLE                  module_handle)
{
    MHC_API_STATUS                  return_status = MHC_API_STATUS_NOT_OK;
    MHC_SFM_MODULE_HANDLE_LIST *    module_handle_list_curr = NULL;
    MHC_SFM_MODULE_HANDLE_LIST *    module_handle_list_prev = NULL;

    MHC_LOG_FN_ENTRY("MHC_SFM_Remove_ModuleNode");

    do
    {
        if(NULL == module_handle_list || MHC_API_INVALID_HANDLE == module_handle)
        {
            MHC_LOG_ERROR(("One of the parameter is Invalid, module_handle_list: 0x%08X, module_handle: 0x%08X",
                           module_handle_list,
                           module_handle));
            return_status = MHC_API_STATUS_INVALID_PARAMETER;
            break;
        }

        module_handle_list_curr = *module_handle_list;

        while(NULL != module_handle_list_curr)
        {
            if(module_handle == module_handle_list_curr->module_handle)
            {
                if(module_handle_list_curr == *module_handle_list)
                {
                    *module_handle_list = module_handle_list_curr->next;
                    MHC_FREE_LIST_Push(
                            &f_sfm_mod_free_handle_list,
                            module_handle_list_curr,
                            sizeof(MHC_SFM_MODULE_HANDLE_LIST));
                     return_status = MHC_API_STATUS_OK;
                     break;
                }
                else
                {
                    module_handle_list_prev->next = module_handle_list_curr->next;
                    /* Push the module list node */
                    MHC_FREE_LIST_Push(
                            &f_sfm_mod_free_handle_list,
                            module_handle_list_curr,
                            sizeof(MHC_SFM_MODULE_HANDLE_LIST));
                     return_status = MHC_API_STATUS_OK;
                     break;
                }
            }
            else
            {
                module_handle_list_prev = module_handle_list_curr;
                module_handle_list_curr = module_handle_list_curr->next;
            }
        }
    } while(false);

    MHC_LOG_FN_EXITX(return_status);
    return(return_status);
}
/*lint +e613*/

/******************************************************************************
 *  Function Name : MHC_SFM_GetReqModuleInfobyRequestHandle
 *****************************************************************************/
 /*!
 *  \brief         : Gives duplicate request module count along with module
 *                   list head node.
 *
 *                   This Function takes sfm request module handle as a
 *                   reference/input param & returns back the duplicate
 *                   modules info, i.e., count & list head node.
 *
 *  \param[in]     : sfm_module_handle - Unique media connection.
 *  \param[out]    : duplicate_mod_count - no of duplicate module requested
 *  \param[out]    : module_handle_list - Pointer to head of module list.
 *
 *  \return        : Returns the status of the request as MHC_API_STATUS.
 *                  Possible values are
 *                  MHC_API_STATUS_OK - Request executed successfully.
 *                  MHC_API_STATUS_NOT_OK - Unknown error occurred
 *                  MHC_API_STATUS_INVALID_PARAMETER - Invalid Parameters.

 *
 *****************************************************************************/
MHC_API_STATUS MHC_SFM_GetReqModuleInfobyRequestHandle(
                        uint32_t                       sfm_module_handle,
                        uint8_t *                      duplicate_mod_count,
                        MHC_SFM_MODULE_HANDLE_LIST **  module_handle_list)
{
    MHC_API_STATUS      return_status = MHC_API_STATUS_NOT_OK;
    uint8_t             sfm_module_index = MHC_INVALID_INDEX;

    MHC_LOG_FN_ENTRY("MHC_SFM_GetReqModuleInfobyRequestHandle");

    MHC_SFM_MOD_REQ_MUTEX_LOCK();

    do
    {
        if(NULL == module_handle_list || MHC_API_INVALID_HANDLE == sfm_module_handle)
        {
            MHC_LOG_ERROR(("One or more parameters are invalid module_handle_list: 0x%08X, sfm_module_handle: 0x%08X",
                           module_handle_list,
                           sfm_module_handle));
            return_status = MHC_API_STATUS_INVALID_PARAMETER;
            break;
        }

        sfm_module_index = MHC_SFM_GET_MODULE_ARRAY_INDEX(sfm_module_handle);
        if(MHC_INVALID_INDEX == sfm_module_index)
        {
            MHC_LOG_ERROR(("Invalid sfm_module_index"));
            break;
        }

        MHC_LOG_INFO(("sfm_module_index: %u",sfm_module_index));

        *duplicate_mod_count =
                    f_mhc_int_sfm_module_req_info[sfm_module_index].duplicate_mod_count;
        *module_handle_list =
                    f_mhc_int_sfm_module_req_info[sfm_module_index].mhc_sfm_module_handle_list;

        MHC_LOG_INFO(("duplicate_mod_count: %u", *duplicate_mod_count));

        return_status = MHC_API_STATUS_OK;
    } while(false);

    MHC_SFM_MOD_REQ_MUTEX_UNLOCK();

    MHC_LOG_FN_EXITX(return_status);
    return(return_status);
}

/******************************************************************************
 *  Function Name : MHCX_Section_Callback
 *****************************************************************************/
 /*!
 *  \brief        : This function called by middleware when a requested MHC
 *                  section is acquired.
 *
 *  \param[in]    : request_handle - Unique handle to identify the request.
 *  \param[in]    : module_handle - Module handle to identify the module.
 *  \param[in]    : section_state - Section state like new version, timeout,
 *                  not version change.
 *  \param[in]    : section_handle - Unique section handle.
 *  \param[in]    : section_date - Pointer to section data.
 *  \param[in]    : section_length - Section data length.
 *
 *  \return       : Returns the status of the request as MHC_API_STATUS.
 *                  Possible values are
 *                  MHC_API_STATUS_OK - Request executed successfully.
 *                  MHC_API_STATUS_NOT_OK - Unknown error occurred
 *
 *****************************************************************************/
MHC_API_STATUS MHCX_Section_Callback (
                    MHC_API_TAG         request_handle,
                    MHC_API_HANDLE      module_handle,
                    MHC_SECTION_STATE   section_state,
                    MHC_API_TAG         section_handle,
                    uint8_t *           section_data,
                    uint16_t            section_length )
{
    MHC_API_STATUS                  return_status       = MHC_API_STATUS_OK;
    MHC_PL_MODULE_SECTION_ACQUIRED  pl_section_acquired;
    uint8_t                         duplicate_mod_count = 0;
    MHC_SFM_MODULE_HANDLE_LIST *    module_handle_list  = NULL;
    MHC_API_HANDLE                  mhc_module_handle   = MHC_API_INVALID_HANDLE;
    uint16_t                        module_id;
    uint8_t                         sfm_module_index    = MHC_INVALID_INDEX;
    bool                            free_mem_flag       = false;

    MHC_LOG_FN_ENTRY("MHCX_Section_Callback");

    MHC_LOG_PARAMS(("Input params request_hdl= 0x%08X module_hdl= 0x%08X \
                    section_hdl= 0x%08X section_state= %u" ,
                    request_handle,
                    module_handle,
                    section_handle,
                    section_state));

    MHC_SFM_MOD_REQ_MUTEX_LOCK();

    do
    {
        /* To Avoid PC Lint Warning */
        request_handle = request_handle;

        if (MHC_SECTION_STATE_ACQUIRED == section_state)
        {
            memset(&pl_section_acquired, 0, sizeof(MHC_PL_MODULE_SECTION_ACQUIRED));

            pl_section_acquired.section_data    = section_data;
            pl_section_acquired.section_handle  = section_handle;
            pl_section_acquired.section_length  = section_length;
            pl_section_acquired.module_handle = MHC_API_INVALID_HANDLE;

            MHC_LOG_INFO(("MHC_SEC Section Data 0x%02X %02X %02X %02X %02X %02X %02X %02X %02X %02X %02X %02X",
                          *section_data,
                          *(section_data+1),
                          *(section_data+2),
                          *(section_data+3),
                          *(section_data+4),
                          *(section_data+5),
                          *(section_data+6),
                          *(section_data+7),
                          *(section_data+8),
                          *(section_data+9),
                          *(section_data+10),
                          *(section_data+11)));

            /* CQ: 888673 */ /* support for software section filtering */
            module_id = ((((uint16_t)(*(section_data+3))) << 8) | ((uint16_t)(*(section_data+4))));

            MHC_LOG_INFO(("module_id: 0x%08X",module_id));

            sfm_module_index = MHC_SFM_GET_MODULE_ARRAY_INDEX(module_handle);
            if(MHC_INVALID_INDEX == sfm_module_index)
            {
                free_mem_flag = true;
                return_status = MHC_API_STATUS_NOT_OK;
                MHC_LOG_ERROR(("Invalid sfm_module_index"));
                break;
            }

            pl_section_acquired.total_dupl_mod_req_count =
                      f_mhc_int_sfm_module_req_info[sfm_module_index].duplicate_mod_count;

            /* To handle Open Filter Request */
            if((f_mhc_int_sfm_module_req_info[sfm_module_index].open_filter_flag) &&
               (MHC_API_INVALID_HANDLE != f_mhc_int_sfm_module_req_info[sfm_module_index].session_handle))
            {
                 mhc_module_handle =
                    MHC_SFM_GetOpenFilterModHandleByModuleID(
                        f_mhc_int_sfm_module_req_info[sfm_module_index].open_filter_mod_hdl_list,
                        module_id);

                 MHC_LOG_INFO(("mhc_module_handle: 0x%08X",mhc_module_handle));

                 if(MHC_API_INVALID_HANDLE != mhc_module_handle)
                 {

                    pl_section_acquired.module_handle = mhc_module_handle;

                    if (MHC_API_STATUS_OK != MHC_PostEventToMHC (
                         MHC_INT_EV_MODULE_SECTION_ACQUIRED,
                         &pl_section_acquired,
                         sizeof(MHC_PL_MODULE_SECTION_ACQUIRED) ) )
                    {
                        free_mem_flag = true;
                        return_status = MHC_API_STATUS_NOT_OK;
                    }
                 }
                 else
                 {
                    /* Module is not present in mhc module request list */
                     free_mem_flag = true;
                 }
            }
            /* For handle normal module acquisition along with duplicate request */
            else
            {
                module_handle_list =
                           f_mhc_int_sfm_module_req_info[sfm_module_index].mhc_sfm_module_handle_list;

                for(duplicate_mod_count = f_mhc_int_sfm_module_req_info[sfm_module_index].duplicate_mod_count;
                    duplicate_mod_count > 0;
                    duplicate_mod_count--)
                {
                    if(NULL != module_handle_list)
                    {
                        pl_section_acquired.module_handle = module_handle_list->module_handle;

                        pl_section_acquired.total_dupl_mod_req_count = duplicate_mod_count;

                        MHC_LOG_INFO(("mhc_module_handle: 0x%08X duplicate_mod_count= %u",
                                      pl_section_acquired.module_handle,
                                      duplicate_mod_count));

                        if (MHC_API_STATUS_OK != MHC_PostEventToMHC (
                               MHC_INT_EV_MODULE_SECTION_ACQUIRED,
                               &pl_section_acquired,
                               sizeof(MHC_PL_MODULE_SECTION_ACQUIRED) ) )
                        {
                            break;
                        }
                        module_handle_list = module_handle_list->next;
                    }
                    else
                    {
                        free_mem_flag = true;
                        return_status = MHC_API_STATUS_NOT_OK;
                        MHC_LOG_ERROR(("Mismatch in duplicate_mod_count & module_handle_list"));
                    }
                }

                /* For duplicate module handling, if one of the request is
                 * geting passed, then not to free the section memory
                 * Or else if total count & duplicate_mod_count is same then need to free
                 */
                if(pl_section_acquired.total_dupl_mod_req_count == duplicate_mod_count)
                {
                    free_mem_flag = true;
                    return_status = MHC_API_STATUS_NOT_OK;
                }
            }
        }
        else
        {
            free_mem_flag = true;
        }
    } while(false);

    MHC_SFM_MOD_REQ_MUTEX_UNLOCK();

    /* Free section memory for failure cases */
    if(free_mem_flag)
    {
        MHC_SFM_FreeSectionMemory(&pl_section_acquired);
    }

    MHC_LOG_FN_EXITX(return_status);
    return (return_status);
}

/******************************************************************************
 *  Function Name : MHCX_AlarmCallback
 *****************************************************************************/
 /*!
 *  \brief          MHC timer expired - post event to the expired module section
 *                  request
 *
 *  \param[in]      handle
 *
 *  \return         none
 *
 *****************************************************************************/
MHC_API_STATUS MHCX_AlarmCallback (
                    SYSTEMALARM_ALARM_HANDLE    handle,
                    uint32_t                    user_data_handle )
{
    MHC_API_STATUS                  return_status;
    MHC_PL_MODULE_SECTION_TIMED_OUT pl_section_timed_out;

    MHC_LOG_FN_ENTRY("MHCX_AlarmCallback");

    MHC_LOG_PARAMS(("Alarm handle: 0x%08X", handle));

    /* To Avoid PC Lint Warning */
    user_data_handle = user_data_handle;

    pl_section_timed_out.alarm_handle  = handle;

    return_status = MHC_PostEventToMHC(
                        MHC_INT_EV_MODULE_SECTION_TIMED_OUT,
                        &pl_section_timed_out,
                        sizeof(MHC_PL_MODULE_SECTION_TIMED_OUT) );

    MHC_LOG_FN_EXITX(return_status);
    return(return_status);
}

/* CQ: 865910 */
/******************************************************************************
 *  Function Name : MHC_SFM_Section_RequestAcquisition
 *****************************************************************************/
 /*!
 *  \brief          To request the aquistion of sections on the request handle,
 *                    and sets the relevant alarm handle.
 *
 *  \param[out]     request_handle   - Once the request is successfully register
 *                          by middleware, it shall return a valid handle to MHC.
 *                          This will be used by MHC for future communication.
 *                          This shall be an unique handle to each request.
 *  \param[in]      module_info - Pointer to the MHC Internal module
 *                        structure
 *  \param[in]      session_info - Pointer to the MHC Internal session
 *                        structure
 *  \param[in]      version_number - Version number of the section that is
 *                  requested. If the value of this parameter is
 *                  "MHC_INVALID_SECTION_VERSION_NUMBER" then middleware is
 *                  expected to get any version data.
 *
 *  \return         MHC_API_STATUS
 *
 *****************************************************************************/
 MHC_API_STATUS  MHC_SFM_Section_RequestAcquisition(
                    MHC_API_TAG *               request_handle,
                    MHC_INT_SESSION_INFO *      session_info,
                    MHC_INT_MODULE_INFO *       module_info,
                    uint8_t                     version_number)
{
    MHC_INT_SFM_SESSION_INFO *  sfm_session_info        = NULL;
    MHC_API_STATUS              return_status           = MHC_API_STATUS_NOT_OK;
    uint32_t                    sfm_req_module_handle   = MHC_API_INVALID_HANDLE;
    bool                        is_duplicate_module     = false;
    uint8_t                     duplicate_mod_index     = MHC_INVALID_INDEX;
    uint8_t                     positive_version_number = 0xFF;

    MHC_LOG_FN_ENTRY("MHC_SFM_Section_RequestAcquisition");

    do
    {
        if((NULL != module_info) && (NULL != session_info))
        {
            MHC_LOG_PARAMS(("module_handle: 0x%08X hMC=0x%08X pid: 0x%08X appid: 0x%08X module_id: 0x%08X version_number: %u",
                            module_info->handle,
                            session_info->info.media_connection,
                            session_info->info.app_pid,
                            session_info->info.app_id,
                            module_info->info.module_id,
                            version_number));

            /* find module info to avoid duplication request */
            return_status = MHC_SFM_FindDuplicateModuleRequest(
                                            module_info,
                                            session_info,
                                            &duplicate_mod_index,
                                            &positive_version_number);

            if((MHC_API_STATUS_OK == return_status) &&
               (MHC_INVALID_INDEX == duplicate_mod_index))
            {
                return_status = MHC_SFM_AcquireSFMSessionRequestinfo(
                                        session_info->info.media_connection,
                                        &sfm_session_info);
                if (sfm_session_info == NULL)
                {
                    MHC_LOG_ERROR(("SUSPICIOUS!!! f_mhc_int_sfm_session_info dried out"));
                    return_status = MHC_API_STATUS_NOT_OK;
                    break;
                }

                /* sfm session handle will be invalid only first time on this MC */
                if(MHC_API_INVALID_HANDLE == sfm_session_info->sfm_session_handle)
                {
                    return_status = MHC_SFM_SessionCreate(session_info->info.media_connection);

                    if(MHC_API_STATUS_OK!= return_status)
                    {
                        MHC_RESET_FLAG(session_info->flag, MHC_SESSION_FLAG_SUSPEND_APPL_NOT_FOUND);
                        MHC_RESET_FLAG(session_info->flag, MHC_SESSION_FLAG_SUSPEND_XCONN_LOST);
                        MHC_RESET_FLAG(session_info->flag, MHC_SESSION_FLAG_SUSPEND_APP_ID_OR_PID_INVALID);

                        /* For any SFM failure, reason would be same XCON_INVALID */
                        MHC_SET_FLAG(session_info->flag, MHC_SESSION_FLAG_SUSPEND_XCON_INVALID);
                        MHC_SESSION_SuspendSession(session_info, true, false);

                        MHC_LOG_ERROR(("MHC_SFM_SessionCreate()=0x%08X failed", return_status));
                        break;
                    }
                }

                /* CQ: 888673 */
                /* Request has to be done for:
                 1. Normal module request(without open filter session flag)
                 2. open filter is not scheduled to particular session
                 3. for AC & root container
                 . */
                if ((!MHC_IS_FLAG_SET(session_info->flag, MHC_SESSION_FLAG_OPEN_FILTER_SCHEDULED)) ||
                    (0 == module_info->info.module_id))
                {
                    sfm_req_module_handle = MHC_SFM_Module_GetUniqueHandle();
                    if(MHC_API_INVALID_HANDLE == sfm_req_module_handle)
                    {
                        MHC_LOG_ERROR(("MHC already reached max modules limit"));
                        return_status = MHC_API_STATUS_NOT_OK;
                        break;
                    }

                    MHC_LOG_INFO(("New sfm_req_module_handle: 0x%08X", sfm_req_module_handle));

                    return_status = MHCP_Section_RequestAcquisition (
                                            request_handle,
                                            sfm_req_module_handle,
                                            session_info,
                                            module_info,
                                            MHC_TABLE_ID,
                                            version_number,
                                            MHCX_Section_Callback,
                                            positive_version_number);
                    if (MHC_API_STATUS_OK != return_status)
                    {
                        MHC_LOG_FATAL(("RequestAcquisition failed for module_handle: 0x%X "
                                       "req handle 0x%X",
                                       module_info->handle,
                                       *request_handle));
                        break;
                    }
                    module_info->request_handle = *request_handle;

                    /* Set the internal session flag for 1st open filter module request */
                    if((MHC_IS_FLAG_SET(session_info->info.flags,(uint32_t)MHC_API_SESSION_FLAG_OPEN_FILTER)) &&
                       (0 != module_info->info.module_id))
                    {
                        MHC_SET_FLAG(session_info->flag,
                                     MHC_SESSION_FLAG_OPEN_FILTER_SCHEDULED);
                    }
                }

                /* Store the requested module info*/
                return_status = MHC_SFM_StoreRequestModuleInfo(
                                    sfm_req_module_handle,
                                    module_info,
                                    session_info,
                                    MHC_INVALID_INDEX,
                                    is_duplicate_module);
                if(MHC_API_STATUS_OK != return_status)
                {
                    MHC_LOG_ERROR(("MHC_SFM_StoreRequestModuleInfo()=0x%08X failed", return_status));
                }
            }
            else
            {
                is_duplicate_module = true;

                /* Store the requested module info*/
                return_status = MHC_SFM_StoreRequestModuleInfo(
                                    MHC_API_INVALID_HANDLE,
                                    module_info,
                                    session_info,
                                    duplicate_mod_index,
                                    is_duplicate_module);
                if(MHC_API_STATUS_OK != return_status)
                {
                    MHC_LOG_ERROR(("MHC_SFM_StoreRequestModuleInfo()=0x%08X failed", return_status));
                }
            }
        }
        else
        {
            MHC_LOG_ERROR(("One or more params invalid: module_info=0x%08X, session_info: 0x%08X",
                           module_info,
                           session_info));
            return_status = MHC_API_STATUS_INVALID_PARAMETER;
        }
    } while(false);

    MHC_LOG_FN_EXITX(return_status);
    return (return_status);
}

/******************************************************************************
 *  Function Name : MHC_SFM_SYSTEMALARM_set
 *****************************************************************************/
 /*!
 *  \brief          This function sets the alarm for module handle with given timeout.
 *
 *  \param[in]      module_info - Pointer to the MHC Internal module
 *                        structure which holds the information of the module request
 *                        handle with which alarm handle as to set.
 *  \param[in]      timeout - time out for that given module handle.
 *
 *  \return         Returns the status of the request as MHC_API_STATUS.
 *                  Possible values are
 *                  MHC_API_STATUS_OK - Request executed successfully.
 *                  MHC_API_STATUS_NOT_OK - Unknown error occurred
 *
 *****************************************************************************/
MHC_API_STATUS MHC_SFM_SYSTEMALARM_set(
                            MHC_INT_MODULE_INFO*  module_info,
                            uint32_t              timeout)
{
    MHC_API_STATUS               return_status = MHC_API_STATUS_OK;
    SYSTEMALARM_ALARM_INFO       info;
    SYSTEM_STATUS                system_status;

    info.is_absolute = false;
    info.alarm_data.rel_info.callback = (SYSTEMALARM_Callback)MHCX_AlarmCallback;
    info.alarm_data.rel_info.timeout = timeout;
    info.alarm_data.rel_info.is_repeating = false;
    info.alarm_data.rel_info.user_data = module_info->handle;

    system_status = SYSTEMALARM_Set (
                        &info,
                        &module_info->alarm_handle);
    if (SYSTEMALARM_STATUS_OK != system_status)
    {
        /* No free Timer */
        MHCP_Assert("MHC_MODULE_ResetTimeout() --> status [0x%X]", system_status);
        return_status = MHC_API_STATUS_NOT_OK;
    }

    return (return_status);
}

/******************************************************************************
*  Function Name : MHC_SFM_Section_CancelAquisition
*****************************************************************************/
/*!
*  \brief        This function shall cancel the previous section request
*                made by MHC. Before canceling the acquisition, checking
*                any duplicate request is done with the same module.
*                If so, canceling wont happen.
*                If duplicate request count is one, then taking actual
*                sfm request handle to cancel the module acquisition.
*                At last we are reseting the mhc internal sfm structure
*                for given module handle.
*                This is a synchronous call.
*
*  \param[in]    module_info - Pointer to the MHC Internal module
*                      structure which holds the information of the module handle.
*  \param[in]    media_connection - Media connection for which the section
*                request was made.
*
*  \return       Returns the status of the request as MHC_API_STATUS.
*                Possible values are
*                  MHC_API_STATUS_OK - Request executed successfully.
*                  MHC_API_STATUS_NOT_OK - Unknown error occurred
*
*****************************************************************************/
MHC_API_STATUS MHC_SFM_Section_CancelAquisition (
                          MHC_INT_MODULE_INFO *     module_info,
                          MHC_API_MEDIA_CONNECTION  media_connection )
{
    MHC_API_STATUS  return_status                 = MHC_API_STATUS_NOT_OK;
    uint32_t        sfm_module_handle             = MHC_API_INVALID_HANDLE;
    uint8_t         sfm_array_index               = MHC_INVALID_INDEX;
    uint8_t         duplicate_mod_count           = 0;

    MHC_LOG_FN_ENTRY("MHC_SFM_Section_CancelAquisition");

    MHC_SFM_MOD_REQ_MUTEX_LOCK();

    do
    {
        if ((NULL == module_info) || (MHC_API_INVALID_HANDLE == module_info->request_handle))
        {
            MHC_LOG_ERROR(("Invalid params module info: 0x%08X Req. hdl: 0x%08X",
                           module_info,
                           ((module_info != NULL) ? module_info->request_handle : 0)));
            break;
        }

        MHC_LOG_PARAMS(("module_handle: 0x%08X module_state: %u hMC=0x%08X",
                        module_info->handle,
                        module_info->state,
                        media_connection));

        sfm_module_handle = MHC_SFM_GetSFMReqHandle(module_info->handle);

        if (MHC_API_INVALID_HANDLE == sfm_module_handle)
        {
            MHC_LOG_ERROR(("Invalid sfm_module_handle"));
            return_status = MHC_API_STATUS_NOT_OK;
            break;
        }

        sfm_array_index =
                MHC_SFM_GET_MODULE_ARRAY_INDEX(sfm_module_handle);

        duplicate_mod_count =
                f_mhc_int_sfm_module_req_info[sfm_array_index].duplicate_mod_count;

        /* CQ: 865910 */
        return_status = MHC_SFM_ResetRequestModule (
                                            sfm_array_index,
                                            module_info->handle);
        if (MHC_API_STATUS_OK != return_status)
        {
            MHC_LOG_ERROR(("MHC_SFM_ResetRequestModule() failed for module handle: 0x%08X",
                           module_info->handle));
            break;
        }

        /* there is no duplicate request exist. so cancel it */
        /* Cancel the acqusition while open filter module list is NULL */
        if( (!(--duplicate_mod_count)) &&
            (NULL == f_mhc_int_sfm_module_req_info[sfm_array_index].open_filter_mod_hdl_list))
        {
            return_status = MHCP_Section_CancelAquisition(
                                module_info->request_handle,
                                sfm_module_handle,
                                media_connection);
            if (MHC_API_STATUS_OK != return_status)
            {
                MHC_LOG_ERROR(("MHCP_Section_CancelAquisition() failed for sfm_module_handle: 0x%08X",
                               sfm_module_handle));
                return_status = MHC_API_STATUS_NOT_OK;
            }
        }
    } while(false);

    MHC_SFM_MOD_REQ_MUTEX_UNLOCK();

    MHC_LOG_FN_EXITX(return_status);
    return (return_status);
}

/******************************************************************************
*  Function Name : MHC_SFM_FreeSectionMemory
*****************************************************************************/
/*!
*  \brief        This function will free the memory held by the section handle.
*                This section is provided by the middleware via
*                section acquired callback function (provided during section
*                acquisition request).Upon this call middleware can free the
*                section memory. This call is made by MHC to indicate that the
*                section data is stored in the respective storage location
*                and is no longer required by MHC.
*
*                Before freeing the section memory, checking any duplicate
                 request is done with the same module. If so, free wont happen.
*                If duplicate request count is one, then free section function
*                is getting called.
*                This is a synchronous call.
*
*  \param[in]    section_info - Pointer to the playload module section acquried structure.
*
*  \return       Returns the status of the request as MHC_API_STATUS.
*                Possible values are
*                MHC_API_STATUS_OK - Request executed successfully.
*                MHC_API_STATUS_NOT_OK - Unknown error occurred
*                MHC_API_STATUS_INVALID_PARAMETER - Invalid Parameters.
*
*  \pre          MHC has processed the section data.
*
*  \post         Middleware will free the memory held by the given section
*                handle.
*
*****************************************************************************/
MHC_API_STATUS MHC_SFM_FreeSectionMemory (
                    MHC_PL_MODULE_SECTION_ACQUIRED * section_info )
{
    MHC_API_STATUS          return_status = MHC_API_STATUS_NOT_OK;

    MHC_LOG_FN_ENTRY("MHC_SFM_FreeSectionMemory");

    do
    {
        if(NULL == section_info)
        {
            MHC_LOG_ERROR(("section_info is NULL"));
            return_status = MHC_API_STATUS_INVALID_PARAMETER;
            break;
        }
        MHC_LOG_PARAMS(("section_handle: 0x%08X", section_info->section_handle));

        if(NULL != section_info->section_handle)
        {
            if(!(--section_info->total_dupl_mod_req_count) ||
                (MHC_API_INVALID_HANDLE == section_info->module_handle))
            {
                MHCP_FreeSectionMemory(section_info->section_handle);
            }
            else
            {
                MHC_LOG_INFO(("Duplicate module count is more than one: %u", section_info->total_dupl_mod_req_count));
            }
            return_status = MHC_API_STATUS_OK;
        }
    } while(false);

    MHC_LOG_FN_EXITX(return_status);
    return (return_status);
}

/*****************************************************************************
 *  Function Name : MHC_SFM_ResetRequestModule
 ****************************************************************************/
 /*!
 *  \brief        This function remove the module handle from
 *                structure(MHC_INT_SFM_REQ_INFO) by using given array index.
 *
 *  \param[in]    sfm_array_index -array index of the mhc internal sfm structure
 *                 from which given module handle information getting removed..
 *  \param[in]    module_handle - module_handle need to be removed.
 *
 *  \return       Returns the status of the request as MHC_API_STATUS.
 *                Possible values are
 *                MHC_API_STATUS_OK - Request executed successfully.
 *                MHC_API_STATUS_NOT_OK - Unknown error occurred
 *                MHC_API_STATUS_INVALID_PARAMETER - Invalid Parameters.
 *
 *  \pre          mhc intiliazes maximum module request structure(MHC_INT_SFM_REQ_INFO)
 *
 *****************************************************************************/
static MHC_API_STATUS MHC_SFM_ResetRequestModule (
                        uint8_t         sfm_array_index,
                        MHC_API_HANDLE  module_handle)
{
    MHC_API_STATUS          return_status = MHC_API_STATUS_NOT_OK;
    MHC_INT_SESSION_INFO *  session_info  = NULL;

    MHC_LOG_FN_ENTRY("MHC_SFM_ResetRequestModule");

    MHC_LOG_PARAMS(("Input Params: sfm_array_index: %u module_hdl: 0x%08X",
                    sfm_array_index,
                    module_handle));

    MHC_SFM_MOD_REQ_MUTEX_LOCK();

    do
    {
        if (MHC_API_INVALID_HANDLE == module_handle)
        {
            MHC_LOG_ERROR(("Invalid module Handle"));
            return_status = MHC_API_STATUS_INVALID_PARAMETER;
            break;
        }

        /* CQ: 888673 */
        /* Remove the module handle from Open filter module handle list */
        if((f_mhc_int_sfm_module_req_info[sfm_array_index].open_filter_flag) &&
           (MHC_API_INVALID_HANDLE != f_mhc_int_sfm_module_req_info[sfm_array_index].session_handle))
        {
            /* Remove the module handle */
            return_status = MHC_SFM_Remove_ModuleNode(
                            &f_mhc_int_sfm_module_req_info[sfm_array_index].open_filter_mod_hdl_list,
                            module_handle);

            if(MHC_API_STATUS_OK != return_status)
            {
                MHC_LOG_ERROR(("MHC_SFM_Remove_ModuleNode()=0x%08X failed", return_status));
            }

            if(NULL == f_mhc_int_sfm_module_req_info[sfm_array_index].open_filter_mod_hdl_list)
            {
                /* Reset the sfm module info structure for perticular index */
                memset(&f_mhc_int_sfm_module_req_info[sfm_array_index],
                            0,
                            sizeof(MHC_INT_SFM_REQ_INFO));

                f_mhc_int_sfm_module_req_info[sfm_array_index].sfm_req_module_handle =
                                                        MHC_API_INVALID_HANDLE;
                f_mhc_int_sfm_module_req_info[sfm_array_index].session_handle        =
                                                        MHC_API_INVALID_HANDLE;

                session_info = MHC_SESSION_GetSessionInfoFromModuleHandle(
                                  module_handle);

                MHC_RESET_FLAG(session_info->flag, MHC_SESSION_FLAG_OPEN_FILTER_SCHEDULED);
            }
        }
        /* Remove the module handle
        from Non-Open filter module handle list */
        else
        {
            return_status = MHC_SFM_Remove_ModuleNode(
                            &f_mhc_int_sfm_module_req_info[sfm_array_index].mhc_sfm_module_handle_list,
                            module_handle);

            if(MHC_API_STATUS_OK != return_status)
            {
                MHC_LOG_ERROR(("MHC_SFM_Remove_ModuleNode() failed"));
                break;
            }

            if(NULL == f_mhc_int_sfm_module_req_info[sfm_array_index].mhc_sfm_module_handle_list)
            {
                /* Reset the sfm module info structure for perticular index */
                memset(&f_mhc_int_sfm_module_req_info[sfm_array_index],
                            0,
                            sizeof(MHC_INT_SFM_REQ_INFO));

                f_mhc_int_sfm_module_req_info[sfm_array_index].sfm_req_module_handle =
                                                        MHC_API_INVALID_HANDLE;
                f_mhc_int_sfm_module_req_info[sfm_array_index].session_handle        =
                                                        MHC_API_INVALID_HANDLE;
            }
            else
            {
                /* Decrement the Duplicate sfm request count */
                f_mhc_int_sfm_module_req_info[sfm_array_index].duplicate_mod_count--;

                MHC_LOG_INFO(("Duplicate module count : %u",
                              f_mhc_int_sfm_module_req_info[sfm_array_index].duplicate_mod_count));
            }
        }
    } while(false);

    MHC_SFM_MOD_REQ_MUTEX_UNLOCK();

    MHC_LOG_FN_EXITX(return_status);
    return (return_status);
}

/******************************************************************************
 *  Function Name : MHC_SFM_AlarmCancel
 *****************************************************************************/
 /*!
 *  \brief        To cancel the alarm for the given handle
 *
 *
 *  \param[in]    module_info - Pointer to the MHC Internal module
 *                structure which holds the information of the module
 *                alarm handle to be deleted and invalidated the handle.
 *
 *  \return       Returns the status of the request as MHC_API_STATUS.
 *                Possible values are
 *                MHC_API_STATUS_OK - Request executed successfully.
 *                MHC_API_STATUS_NOT_OK - Unknown error occurred
 *
 *****************************************************************************/
MHC_API_STATUS MHC_SFM_AlarmCancel(
                                MHC_INT_MODULE_INFO *module_info)
{
    MHC_API_STATUS    return_status = MHC_API_STATUS_OK;
    SYSTEM_STATUS     system_ret_status;

    MHC_LOG_FN_ENTRY("MHC_SFM_AlarmCancel");

    MHC_LOG_PARAMS(("Input Params: module_hdl: 0x%08X module_state: %u alram hdl: 0x%08X",
                    module_info->handle,
                    module_info->state,
                    module_info->alarm_handle));

    if (NULL != (void *)(module_info->alarm_handle))
    {
        system_ret_status = SYSTEMALARM_Cancel(module_info->alarm_handle);

        if (SYSTEMALARM_STATUS_OK != system_ret_status)
        {
            /* Not a valid case, need to be handled properly in CMCF */
            MHC_LOG_WARN(("Alarm Cancel not done for handle: 0x%08X", module_info->alarm_handle));
        }
        module_info->alarm_handle = MHC_API_INVALID_HANDLE;
    }

    MHC_LOG_FN_EXITX(return_status);
    return return_status;
}

/* CQ: 888673 */ /* support for software section filtering */
/******************************************************************************
 *  Function Name : MHC_SFM_GetOpenFilterModHandleByModuleID
 *****************************************************************************/
 /*!
 *  \brief        This Function gets the modules handle from the open filter
 *                module list by using module_id.
 *
 *  \param[in]    open_filter_mod_hdl_list - Pointer to the open filter module
 *                                      handle list.
 *  \param[in]    module_id - Module id
 *
 *  \return       MHC_API_HANDLE -
 *                  1. Proper module handle found from the open filter
 *                      module handle list
 *                  2. MHC_API_INVALID_HANDLE, if module id get matched.
 *
 *****************************************************************************/
static MHC_API_HANDLE MHC_SFM_GetOpenFilterModHandleByModuleID(
                MHC_SFM_MODULE_HANDLE_LIST * open_filter_mod_hdl_list,
                uint16_t                     module_id)
{
    MHC_API_HANDLE                  module_handle = MHC_API_INVALID_HANDLE;
    MHC_SFM_MODULE_HANDLE_LIST *    open_filter_mod_hdl_list_temp = NULL;

    MHC_LOG_FN_ENTRY("MHC_SFM_GetOpenFilterModHandleByModuleID");

    do
    {
        if(NULL == open_filter_mod_hdl_list)
        {
            MHC_LOG_ERROR(("open_filter_mod_hdl_list is NULL"));
            break;
        }

        open_filter_mod_hdl_list_temp = open_filter_mod_hdl_list;

        while(NULL != open_filter_mod_hdl_list_temp)
        {
            if(module_id == open_filter_mod_hdl_list_temp->module_id)
            {
                module_handle = open_filter_mod_hdl_list_temp->module_handle;
                break;
            }
            open_filter_mod_hdl_list_temp = open_filter_mod_hdl_list_temp->next;
        }
    } while(false);

    MHC_LOG_FN_EXITX(module_handle);
    return module_handle;
}


/******************************************************************************
 *  Function Name : MHC_SFM_SessionCreate
 *****************************************************************************/
 /*!
 *  \brief        For a given mediaconnection it creates a SFM session if
 *                there is no valid SFM session handle exists. Otherwise
 *                it will just resume the sfm session for the existing
 *                valid SFM handle.
 *                It ensures that SFM session is ready to make section requests
 *
 *
 *  \param[in]    media_connection - handle to mediaconnection to which
 *                    sfm session need to be taken care
 *
 *  \return       MHC_API_STATUS -
 *                     MHC_API_STATUS_OK - Request executed successfully.
 *                     MHC_API_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/

static MHC_API_STATUS MHC_SFM_SessionCreate(
                        MHC_API_MEDIA_CONNECTION media_connection)
{
    MHC_API_STATUS    return_status = MHC_API_STATUS_OK;

    MHC_LOG_FN_ENTRY("MHC_SFM_SessionCreate");

    /* usually it happen on first time on this mediaconnection */
    return_status = MHCP_SFM_CreateSession((uint32_t)media_connection);

    MHC_LOG_FN_EXITX(return_status);
    return return_status;
}

/******************************************************************************
 *  Function Name : MHC_SFM_SessionDestroy
 *****************************************************************************/
 /*!
 *  \brief       this function will call sfm API to destroy the SFM session
 *               belongs to given mediaconnection. the only reason of this call
 *               could be when the mediaconnection goes down.
 *
 *  \param[in]   media_connection - handle of mediaconnection to which the
 *                                  relevant SFM session to be destroyed
 *
 *  \return       MHC_API_STATUS -
 *                  MHC_API_STATUS_OK - on successful case
 *
 *
 *****************************************************************************/
MHC_API_STATUS MHC_SFM_SessionDestroy( uint32_t media_connection)
{
    uint32_t sfm_session_handle = MHC_API_INVALID_HANDLE;
    MHC_API_STATUS    return_status = MHC_API_STATUS_OK;

    MHC_LOG_FN_ENTRY("MHC_SFM_SessionDestroy");

    MHC_SFM_GetSFMSessionHandle(
                 media_connection,
                 &sfm_session_handle);

    if (MHC_API_INVALID_HANDLE != sfm_session_handle)
    {
        /*
         * Here upon this call, asyncronously middleware will be notified
         * later by using SFM event
         */

        return_status = MHCP_SFM_DestroySession(sfm_session_handle);
    }
    else
    {
        /*
         * no SFM session exists here to destroy. But here MHC needs to notify
         * the middleware/FDM, with relevant system event in sync.
         * i.e. inform middleware though there is no cleanup acitivity.
         */
        MHC_NotifyMiddlewareSystemEvents(
                media_connection,
                MHC_API_SYSTEM_EVT_MEDIA_CONN_STOPPED_OK,
                NULL,0);
    }
    MHC_LOG_FN_EXITX(return_status);
    return return_status;
}
/******************************************************************************
 *  Function Name : MHC_SFM_SessionDestroyedSuccess
 *****************************************************************************/
 /*!
 *  \brief        This Function will be called when SFM send event
 *                "SFM_API_STATUS_SESSION_DESTROYED". MHC should use this
 *                async listener to do internal cleanup and importantly
 *                to notify the system event to middleware.
 *
 *  \param[in]    payload - notification payload structure
 *
 *  \return       MHC_API_HANDLE -
 *                  MHC_API_STATUS_OK - on successful case
 *                  MHC_API_STATUS_NOT_OK - otherwise
 *
 *****************************************************************************/
MHC_API_STATUS MHC_SFM_SessionDestroyedSuccess(
                     const MHC_PL_SESSION_SFM_DESTROYED * payload)
{
    MHC_API_STATUS    return_status = MHC_API_STATUS_NOT_OK;
    uint32_t media_connection;

    MHC_LOG_FN_ENTRY("MHC_SFM_SessionDestroyedSuccess");

    return_status = MHC_SFM_GetMediaConnectionHandle(
                            payload->sfm_session_handle,
                            &media_connection);

    if( MHC_API_STATUS_OK == return_status)
    {
        /* 1. MHC internal cleanup for this SFM session */
        MHC_SFM_FreeSFMSessionRequestinfo(media_connection);

        /* 2. notify middleware, if registered */
        MHC_NotifyMiddlewareSystemEvents(
                media_connection,
                MHC_API_SYSTEM_EVT_MEDIA_CONN_STOPPED_OK,
                NULL,0);
    }
    else
    {
        MHC_LOG_WARN(("MC not found for destroyed SFM session 0x%08X", payload->sfm_session_handle));
    }

    MHC_LOG_FN_EXITX(return_status);
    return return_status;
}

/**
 * @brief Initialise resources in MHC SFM.
 *
 * @retval  #MHC_API_STATUS_OK      In case of success.
 * @retval  #MHC_API_STATUS_NOT_OK  In case of failure.
 */
MHC_API_STATUS MHC_SFM_Init(void)
{
    MHC_API_STATUS  status;

    MHC_LOG_FN_ENTRY("MHC_SFM_Init");

    status = MHC_UTILS_MutexCreate(PTHREAD_MUTEX_RECURSIVE,
                                   &f_mhc_int_sfm_module_req_mutex);
    if (MHC_API_STATUS_OK != status)
    {
        MHC_LOG_ERROR(("Failed to create mutex for protecting module request list"));
    }

    MHC_LOG_FN_EXITX(status);
    return status;
}

/**
 * @brief Cleanup resources used in MHC SFM.
 *
 * @retval  #MHC_API_STATUS_OK      In case of success.
 * @retval  #MHC_API_STATUS_NOT_OK  In case of failure.
 */
MHC_API_STATUS MHC_SFM_Term(void)
{
    MHC_API_STATUS  status;

    MHC_LOG_FN_ENTRY("MHC_SFM_Term");

    status = MHC_UTILS_MutexDestroy(&f_mhc_int_sfm_module_req_mutex);
    if (MHC_API_STATUS_OK != status)
    {
        MHC_LOG_ERROR(("Failed to destroy mutex"));
    }

    MHC_LOG_FN_EXITX(status);
    return status;
}

/*lint -e553*/ /* To block following mock code */
#if MHC_MOCK_ENABLED

bool MHC_SFM_TEST_CheckForSFMSessionSlot(void)
{
    uint8_t           session_index = 0U;
    bool              b_flag = false;

    MHC_LOG_FN_ENTRY("MHC_SFM_TEST_CheckForSFMSessionSlot");

    for (session_index = 0U; session_index < f_mhc_max_sfm_session; session_index++)
    {
        if (f_mhc_int_sfm_session_info[session_index].sfm_session_handle == MHC_API_INVALID_HANDLE)
        {
            b_flag = true;
            break;
        }
    }

    MHC_LOG_INFO(("SFM Free Slot Flag: 0x%08X max MC:%u index:%u",
                  b_flag,
                  f_mhc_max_sfm_session,
                  session_index));

    MHC_LOG_FN_EXITX(MHC_API_STATUS_OK);
    return b_flag;
}

#endif
/*lint +e553*/ /* To block following mock code */


