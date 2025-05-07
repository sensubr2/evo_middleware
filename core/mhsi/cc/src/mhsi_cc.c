/*****************************************************************************
*  Copyright (c) 2010       : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :MHSI
*  Task/Module Name    :CC
*  File Name           :mhsi_ccc
*  Author              :Pooja S
*  Originated          :21/04/2010
*
*  Description         :This file will handle all the internal functions of CC
*                       Managing SDAL calls
*                       Managing QC
*                       Managing Xconnections
*                       Starting , Stopping,Resuming and Suspending the CC when
*                       requested by Middleware
*
******************************************************************************/

/* ANSI Includes */
/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830 -e72*/

#include <string.h>
#include <stdbool.h>

/*lint +e19 +e612 +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830 +e72*/

/* CMCF Inc */
#include "memman.h"
#include "memman_api.h"
#include "system_common.h"
#include "systemitc_common.h"
#include "systemconfig.h"
#include "systemutil_ctx.h"
#include "systemutil_thread.h"
#include "diag_log.h"
#include "systemstring.h"
#if defined (MHSI_FS_POSIX_USED)
#include "apiofs.h"
#endif

/* MHSI API Includes  */
#include "apimhsi.h"

/* Inter Module */
#include "mhsi_internal.h"
#include "mhsi_cfg.h"
#include "mhsi_cc_iftoqc.h"
#include "mhsi_cc_internal.h"
#include "mhsi_cc_sdal_if.h"
#include "mhsi_cc_utility.h"
#include "mhsi_cc_collection.h"
#include "mhsi_cc_file_loader.h"
#include "mhsi_log.h"
#include "mhsi_cc_fmgr_if.h"
#include "mhsi_cc_partition.h"
#if defined(ENABLE_IBSI_SUPPORT) && defined(ENABLE_REF_API_SUPPORT)
#include "ibsi.h"
#elif defined(ENABLE_EXTENDED_MHSI_SUPPORT)
#include "mhsi_extended.h"
#endif

/*!
 * Schedule Update Listeners
 */
static MHSI_CC_SCHEDULE_UPDATE_LISTENER f_mhsi_sch_update_listener[MHSI_CC_INT_MAXIMUM_NUMBER_OF_SCHEDULE_UPDATE_LISTENERS];

/*!
 * Service Acquisition Listeners
 */
 static MHSI_API_SERVICE_ACQUISITION_LISTENER f_mhsi_svc_acquisition_listener[MHSI_CC_INT_MAXIMUM_NUMBER_OF_SERVICE_ACQUISITION_LISTENERS];
/*!
 * \brief  Current Connection
 */
static uint32_t f_mhsi_current_connection;

/*!
 * \brief  Log ID for MHSI Trace logs
 */
uint32_t g_mhsi_cc_logging_id;
uint32_t g_mhsi_qc_logging_id;

#define KILOBYTE                        (1024U)

static void MHSI_CC_StateChangeCallbackFromSDAL(
                               MHSI_CC_SOURCE_STATE         changed_cc_state,
                               MHSI_CC_SOURCE_STATUS_REASON state_chg_reason );

static void MHSI_CC_CollectionStatusCallbackFromSDAL(
                               uint32_t     file_collection_event,
                               const void*  file_collection_event_payload);
static void MHSI_CC_MountTempFileSystem(void);

#if defined(ENABLE_IBSI_SUPPORT) && defined(ENABLE_REF_API_SUPPORT)
static void MHSI_CC_IBSIDBScheduleStatusCallback(MHSI_API_SCHEDULE_INFO_NOTIFICATION schedule_info_notification);
#elif defined(ENABLE_EXTENDED_MHSI_SUPPORT)
static void MHSI_CC_DBScheduleStatusCallback(MHSI_API_SCHEDULE_INFO_NOTIFICATION schedule_info_notification);
#endif
/*****************************************************************************
 *  Function Name : MHSI_CC_MountTempFileSystem
 ****************************************************************************/
 /*!
 *  \brief       This function will create the directory and mount the TMPFS
 *                  based on the storage config, given in mhsi.cfg.
 *
 *  \param[in]      void
 *
 *  \return         void.
 *
 *****************************************************************************/
static void MHSI_CC_MountTempFileSystem(void)
{
#if defined (MHSI_FS_POSIX_USED)
    STATUS status = NOT_OK;
    STORAGE_PARTITIONS_INFO partition_info;
    FS_MOUNT_OPTIONS_INFO mount_data;
    MHSI_CONFIG_STORAGE_INFO storage_info;
    UBYTE dcmp_path[MHSI_MAX_FILE_PATH_LENGTH] = {0};
    UBYTE temp_path[MHSI_MAX_FILE_PATH_LENGTH] = {0};
    MHSI_INT_STATUS mhsi_status = MHSI_INT_STATUS_INFO_NOT_FOUND;
    ULONG mount_flag = FS_MOUNT_OPTION_NONE;
    uint32_t size = 0;

    MHSI_DECLARE_FUNCTION("MHSI_CC_MountTempFileSystem");
    MHSI_LOG_FN_ENTRY();

    (void)MHSI_CFG_RetrieveScheduleStorageInfo(MHSI_CFG_STORAGE_INFO_INDX_RAM, &storage_info);

    MHSI_LOG_INFO3(("storage_info.file_system %d", storage_info.file_system));

    if (storage_info.file_system == MHSI_API_STORAGE_FILE_SYSTEM_POSIX_INTERFACE)
    {
        /* Initialising all the local variables */
        memset(&partition_info, 0, sizeof(STORAGE_PARTITIONS_INFO));
        memset(&mount_data, 0, sizeof(FS_MOUNT_OPTIONS_INFO));

        partition_info.fs_type = OFS_STORAGE_TYPE_TMP_FS;   /* Storage type is TMPFS */
        mount_flag = FS_MOUNT_READ_WRITE;             /* Read and write flag for mount */

        /* size should be given in Mega Bytes */
        size = ((storage_info.total_memory/KILOBYTE)/KILOBYTE);/**/
        sprintf((char*)mount_data.size, "size=%dm", size);
        mount_data.options = FS_MOUNT_OPTION_MEM_SIZE;    /* As we are setting only size as option, so setting flag to mem size */

        status = APIMountStoragePartition(storage_info.path, &partition_info, mount_flag, &mount_data);

        if(OK == status)
        {
            sprintf((char*)dcmp_path, "%s%s", storage_info.path, storage_info.dcmp_path);

            if (MHSI_INT_STATUS_OK != (mhsi_status = MHSI_CC_FM_CreateNewDirectory((const char*)dcmp_path)))
            {
                MHSI_LOG_ERROR(("MHSI_CC_FM_CreateNewDirectory is failed with 0x%x",status));
            }

            if(strcmp((char*)storage_info.temp_path, "") != 0)
            {
                sprintf((char*)temp_path, "%s%s", storage_info.path, storage_info.temp_path);

                if (MHSI_INT_STATUS_OK != (mhsi_status = MHSI_CC_FM_CreateNewDirectory((const char*)temp_path)))
                {
                    MHSI_LOG_ERROR(("MHSI_CC_FM_CreateNewDirectory is failed with 0x%x",status));
                }
            }
        }
        else
        {
            MHSI_LOG_ERROR(("APIMountStoragePartition is failed with 0x%x",status));
        }

        MHSI_LOG_INFO3(("Mount path = [%s] : memory size = [%dm]", storage_info.path, size));
    }

    MHSI_LOG_FN_EXIT(status);

#endif /*MHSI_FS_POSIX_USED */
}


/*****************************************************************************
 *  Function Name : MHSI_CC_HandleRunLevel
 ****************************************************************************/
 /*!
 *  \brief          This function will handle the CC Run Level
 *                  MHSI_API_RUN_LEVEL_INITIALISE - Initialising Stack Variables
 *                  and file list to default values. Initialising File Loader
 *                  parameters for data collection. Task Creation
 *                  MHSI_API_RUN_LEVEL_SHUTDOWN - Resetting the internal structures
 *
 *  \param[in]      run_level - Run level
 *
 *  \return         Returns the status of the request as MHSI_INT_STATUS.
 *                  possible values are
 *                  MHSI_INT_STATUS_OK - Request executed successfully.
 *                  MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MHSI_INT_STATUS MHSI_CC_HandleRunLevel(MHSI_API_RUN_LEVEL run_level)
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_OK;
    MHSI_CFG_ALL_INFO* all_cfg_info;

    MHSI_DECLARE_FUNCTION("MHSI_CC_HandleRunLevel");
    MHSI_LOG_FN_ENTRY();

    switch (run_level)
    {
        case MHSI_API_RUN_LEVEL_INITIALISE:
        {

            /* Initialise the file structure */
            MHSI_CC_Collection_Initialise();

            MHSI_CC_fileloader_Reset();

            (void)MHSI_TaskInit();

            MHSI_CFG_RetrieveAllInfo(&all_cfg_info);
            MHSI_CC_PARTITION_SetPartitions(&(all_cfg_info->storage));
        }
        break;

        case MHSI_API_RUN_LEVEL_PREPARE:
        case MHSI_API_RUN_LEVEL_ACTIVE:
        case MHSI_API_RUN_LEVEL_PVR:
        case MHSI_API_RUN_LEVEL_STANDBY:
        {
            /* nothing to do */
        }
        break;
        case MHSI_API_RUN_LEVEL_SHUTDOWN:
        {
            /* terminate */
            MHSI_CC_fileloader_Reset();

            MHSI_CC_Collection_Terminate();
        }
        break;

        case MHSI_API_RUN_LEVEL_START:
        case MHSI_API_RUN_LEVEL_END:
        default:
        {
            MHSI_LOG_ERROR(("MHSI_CC_HandleRunLevel Invalid Runlevel 0x%X",run_level));
        }
        break;
    }

    status = MHSI_CC_SDAL_HandleRunLevel(run_level);

    if(MHSI_API_RUN_LEVEL_SHUTDOWN == run_level)
    {
        (void)MHSI_TaskTerm();
    }

    MHSI_LOG_FN_EXIT(status);

   return(status);
}

/*****************************************************************************
 *  Function Name : MHSI_CC_StateChangeCallbackFromSDAL
 ****************************************************************************/
 /*!
 *  \brief          This callback will be called by SDAL to inform CC
 *                  of the Source state change so that MHSI can update its
 *                  internal state accordingly
 *
 *  \param[in]      changed_cc_state - changed state
 *  \param[in]      state_chg_reason - reason for the changed state
 *
 *****************************************************************************/
static void MHSI_CC_StateChangeCallbackFromSDAL(
                               MHSI_CC_SOURCE_STATE         changed_cc_state,
                               MHSI_CC_SOURCE_STATUS_REASON state_chg_reason )
{
    MHSI_INT_STATUS         status = MHSI_INT_STATUS_NOT_OK;
    MHSI_CC_STATE_CHANGE_PL state_change_payload;

    MHSI_DECLARE_FUNCTION("MHSI_CC_StateChangeCallbackFromSDAL");
    MHSI_LOG_FN_ENTRY();

    status = status;

    state_change_payload.source_state      = changed_cc_state;
    state_change_payload.state_chng_reason= state_chg_reason;

    MHSI_LOG_INFO3(("Posting State Change Event to MHSI Task changed_cc_state %d"
                    "state_chg_reason %d ",
                     changed_cc_state,
                     state_chg_reason));
/*lint -e(550)*/
    /* Post the event to MHSI Task */
    status = MHSI_PostEventToMhsiTask(
                            MHSI_CC_EV_SDAL_STATE_STATUS,
                            &state_change_payload,
                            sizeof(MHSI_CC_STATE_CHANGE_PL));
/*lint -save -e(550)*/
    MHSI_LOG_FN_EXIT(status);
}

/*****************************************************************************
 *  Function Name : MHSI_CC_CollectionStatusCallbackFromSDAL
 ****************************************************************************/
 /*!
 *  \brief          This callback will be called by SDAL to inform CC
 *                  about the file collection status
 *
 *  \param[in]      file_collection_event - event for the callback
 *  \param[in]      file_collection_event_payload -
 *                          reason for the change in collection status
 *                          unique handle for the file
 *                          version of the file
 *
 *****************************************************************************/
static void MHSI_CC_CollectionStatusCallbackFromSDAL(
                                     uint32_t       file_collection_event,
                                     const void*    file_collection_event_payload)
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_NOT_OK;

    MHSI_DECLARE_FUNCTION("MHSI_CC_CollectionStatusCallbackFromSDAL");
    MHSI_LOG_FN_ENTRY();

    status = status;

    if(NULL != file_collection_event_payload)
    {
        MHSI_LOG_PARAMS(("handle 0x%X reason 0x%X version 0x%X",
           ((MHSI_CC_FILE_COLLECETD_PL*)(file_collection_event_payload))->file_handle,
           ((MHSI_CC_FILE_COLLECETD_PL*)(file_collection_event_payload))->reason,
           ((MHSI_CC_FILE_COLLECETD_PL*)(file_collection_event_payload))->version));

        MHSI_LOG_INFO3(("Posting File Collection event 0x%X to MHSI Task",
                                                        file_collection_event));
/*lint -e(550)*/
        /* Post the event to MHSI Task */
        status = MHSI_PostEventToMhsiTask(
                                file_collection_event,
                                file_collection_event_payload,
                                sizeof(MHSI_CC_FILE_COLLECTION_STATUS_PL));
/*lint -save -e(550)*/
    }
    else
    {
        MHSI_LOG_FATAL(("Payload is NULL"));
    }

    MHSI_LOG_FN_EXIT(status);
}

/*****************************************************************************
 *  Function Name : MHSI_CC_Init
 ****************************************************************************/
 /*!
 *  \brief          This will configure SDAL and QC
 *                  SDAL: CC notifies the SDAL about the Source type and
 *                        registers the callbacks for state change and file
 *                        collection status notification
 *
 *  \return         Returns the status of the request as MHSI_INT_STATUS.
 *                  possible values are
 *                  MHSI_INT_STATUS_OK - Request executed successfully.
 *                  MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *  \pre            MHSI was not initialized.
 *
 *  \post           MHSI is initialized and ready for use.
 *
 *****************************************************************************/
MHSI_INT_STATUS MHSI_CC_Init(void)
{
    MHSI_INT_STATUS           status = MHSI_INT_STATUS_NOT_OK;
    MHSI_CFG_INFO              cfg_info;
    uint8_t                   listener_index;

    MHSI_DECLARE_FUNCTION("MHSI_CC_Init");
    MHSI_LOG_FN_ENTRY();

    MHSI_CFG_RetrieveInfo(MHSI_CONFIG_GET_SOURCE_TO_BE_USED, &cfg_info);

    /* Initializing Schedule Update Listeners */
    for(listener_index = 0U;
        listener_index < MHSI_CC_INT_MAXIMUM_NUMBER_OF_SCHEDULE_UPDATE_LISTENERS;
        listener_index++)
    {
        f_mhsi_sch_update_listener[listener_index].schedule_info_listener =
                                                                       NULL;
        f_mhsi_sch_update_listener[listener_index].schedule_info_filter =
                                          MHSI_API_SCHEDULE_INFO_TYPE_START;
    }

    /* Initializing Service acquisition Listeners */
    for(listener_index = 0U;
        listener_index < MHSI_CC_INT_MAXIMUM_NUMBER_OF_SERVICE_ACQUISITION_LISTENERS;
        listener_index++)
    {
        f_mhsi_svc_acquisition_listener[listener_index] = NULL;
    }

    /* Configure SDAL */
    status = MHSI_CC_SDAL_Configure(
                                    cfg_info.source_type,
                                    MHSI_CC_StateChangeCallbackFromSDAL,
                                    MHSI_CC_CollectionStatusCallbackFromSDAL);
    if(status == MHSI_INT_STATUS_OK)
    {
        MHSI_CC_MountTempFileSystem();
    }

    MHSI_LOG_FN_EXIT(status);

    return(status);
}

/******************************************************************************
 *  Function Name : MHSI_CC_Term
 *****************************************************************************/
 /*!
 *  \brief          This interface will Terminate CC
 *
 *  \return         Returns the status of the request as MHSI_INT_STATUS.
 *                  possible values are
 *                  MHSI_INT_STATUS_OK - Request executed successfully.
 *                  MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *  \pre            MHSI was initialized and ready.
 *
 *  \post           MHSI will be un-initialized.
 *
 *****************************************************************************/
MHSI_INT_STATUS MHSI_CC_Term(void)
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_OK;
    uint8_t         listener_index;

    MHSI_DECLARE_FUNCTION("MHSI_CC_Term");
    MHSI_LOG_FN_ENTRY();


    /* Initializing Schedule Update Listeners */
    for(listener_index = 0U;
        listener_index < MHSI_CC_INT_MAXIMUM_NUMBER_OF_SCHEDULE_UPDATE_LISTENERS;
        listener_index++)
    {
        f_mhsi_sch_update_listener[listener_index].schedule_info_listener =
                                                                       NULL;
        f_mhsi_sch_update_listener[listener_index].schedule_info_filter =
                                          MHSI_API_SCHEDULE_INFO_TYPE_START;
    }

    /* Initializing Service Acquisition Listeners */
    for(listener_index = 0U;
        listener_index < MHSI_CC_INT_MAXIMUM_NUMBER_OF_SERVICE_ACQUISITION_LISTENERS;
        listener_index++)
    {
        f_mhsi_svc_acquisition_listener[listener_index] = NULL;
    }

    MHSI_LOG_FN_EXIT(status);

    return(status);
}

/******************************************************************************
 *  Function Name : MHSI_CC_UpdateConnection
 *****************************************************************************/
 /*!
 *  \brief          This interface will update the connection
 *
 *  \param[in]     connection - connection value
 *
 *****************************************************************************/
void MHSI_CC_UpdateConnection(uint32_t connection)
{
    MHSI_DECLARE_FUNCTION("MHSI_CC_UpdateConnection");
    MHSI_LOG_FN_ENTRY();

    f_mhsi_current_connection = connection;

    MHSI_LOG_FN_EXIT(MHSI_INT_STATUS_OK);
}

/******************************************************************************
 *  Function Name : MHSI_CC_Start
 *****************************************************************************/
 /*!
 *  \brief          This interface will initatial SDAL to start the data collection
 *
 *  \return         Returns the status of the request as MHSI_INT_STATUS.
 *                  possible values are
 *                  MHSI_INT_STATUS_OK - Request executed successfully.
 *                  MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *  \pre            MHSI was initialized and ready.
 *
 *  \post           MHSI interface start the MHSI collection.
 *****************************************************************************/
MHSI_INT_STATUS MHSI_CC_Start(void)
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_NOT_OK;

    MHSI_DECLARE_FUNCTION("MHSI_CC_Start");
    MHSI_LOG_FN_ENTRY();

    MHSI_LOG_INFO3(("MHSI_CC_Start f_mhsi_current_connection %d", f_mhsi_current_connection));

    status = MHSI_CC_SDAL_Start(f_mhsi_current_connection);

    MHSI_LOG_FN_EXIT(status);

    return(status);
}

/******************************************************************************
 *  Function Name : MHSI_CC_Stop
 *****************************************************************************/
 /*!
 *  \brief          This interface will request SDAL to stop the data collection
 *
 *  \return        Returns the status of the request as MHSI_INT_STATUS.
 *                 possible values are
 *                 MHSI_INT_STATUS_OK - Request executed successfully.
 *                 MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 *****************************************************************************/
MHSI_INT_STATUS MHSI_CC_Stop(void)
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_NOT_OK;

    MHSI_DECLARE_FUNCTION("MHSI_CC_Stop");
    MHSI_LOG_FN_ENTRY();

    MHSI_CC_UpdateInternalState(MHSI_CC_INT_STATE_STOPPING_SOURCE);

   status = MHSI_CC_SDAL_Stop();

    MHSI_LOG_FN_EXIT(status);

    return(status);
}

/******************************************************************************
 *  Function Name : MHSI_CC_AssignConnection
 *****************************************************************************/
 /*!
 *  \brief          This interface will inform the SDAL of the connection to be
 *                  used for file acquisition
 *
 *  \return         Returns the status of the request as MHSI_INT_STATUS.
 *                  possible values are
 *                  MHSI_INT_STATUS_OK - Request executed successfully.
 *                  MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *  \pre            MHSI was initialized and ready.
 *
 *  \post           MHSI interface start the MHSI activity.
 *****************************************************************************/
MHSI_INT_STATUS MHSI_CC_AssignConnection(void)
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_NOT_OK;

    MHSI_DECLARE_FUNCTION("MHSI_CC_AssignConnection");
    MHSI_LOG_FN_ENTRY();

    status = MHSI_CC_SDAL_AssignConnection(f_mhsi_current_connection);

    MHSI_LOG_FN_EXIT(status);

    return(status);
}

/******************************************************************************
 *  Function Name : MHSI_CC_Suspend
 *****************************************************************************/
 /*!
 *  \brief         This interface will request the SDAL to pause the data collection
 *
 *  \return        Returns the status of the request as MHSI_INT_STATUS.
 *                 possible values are
 *                 MHSI_INT_STATUS_OK - Request executed successfully.
 *                 MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *  \pre           MHSI was initialized and ready.
 *
 *  \post          MHSI is suspended.
 *
 *****************************************************************************/
MHSI_INT_STATUS MHSI_CC_Suspend(void)
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_NOT_OK;

    MHSI_DECLARE_FUNCTION("MHSI_CC_Suspend");
    MHSI_LOG_FN_ENTRY();

    status = MHSI_CC_SDAL_Suspend();

    MHSI_LOG_FN_EXIT(status);

    return(status);
}

/******************************************************************************
 *  Function Name : MHSI_CC_Resume
 *****************************************************************************/
 /*!
 *  \brief          This interface will resume the MHSI for data collection.
 *
 *  \return         Returns the status of the request as MHSI_INT_STATUS.
 *                  possible values are
 *                  MHSI_INT_STATUS_OK - Request executed successfully.
 *                  MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *  \pre            MHSI was suspended and the New connection has been assigned
 *
 *  \post           MHSI reumes the collection
 *
 *****************************************************************************/
MHSI_INT_STATUS MHSI_CC_Resume(void)
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_NOT_OK;

    MHSI_DECLARE_FUNCTION("MHSI_CC_Resume");
    MHSI_LOG_FN_ENTRY();

    status = MHSI_CC_SDAL_Resume();

    MHSI_LOG_FN_EXIT(status);

   return(status);
}


/******************************************************************************
 * Function Name : MHSI_CC_RegisterScheduleInfoListener
 *****************************************************************************/
/*!
 * \brief              This interface to register the schedule info listener.
 *                     listener will be called when the schedule info is getting
 *                     changed. client can take action based on the type of change.
 *                     maximum 5 listeners will be supported.
 *
 * \param[in]          schedule_info_listener - pointer to the schedule info listener
 *                          callback function
 *
 * \param[in]          schedule_info_filter - allows the client to get only
 *                     needed schedule change info. Notification will be sent
 *                     for the events for which the bit field is set e.g. for
 *                     getting notifications for event data changes and for
 *                     group info changes, set schedule_info_filter =
 *                     MHSI_API_SCHEDULE_INFO_TYPE_EVENT | MHSI_API_SCHEDULE_INFO_TYPE_GROUP
 *
 * \return             Returns the status of the request as MHSI_API_STATUS.
 *                          possible values are
 *                          MHSI_API_STATUS_OK - Request executed successfully.
 *                          MHSI_API_STATUS_EXCEEDING_MAX_NUMBER_OF_LISTENERS
 *
 * \pre                MHSI was initialized and ready.
 *
 * \post               MHSI interface will register the listener. The specified
 *                          listener function will be called when there is any
 *                          update as specified in the filter.
 *
 *****************************************************************************/
MHSI_API_STATUS MHSI_CC_RegisterScheduleInfoListener(
                         MHSI_API_SCHEDULE_INFO_LISTENER schedule_info_listener,
                         MHSI_API_SCHEDULE_INFO_TYPE     schedule_info_filter)
{
    MHSI_API_STATUS status = MHSI_API_STATUS_EXCEEDING_MAX_NUMBER_OF_LISTENERS;
    uint8_t         listener_index;

    MHSI_DECLARE_FUNCTION("MHSI_CC_RegisterScheduleInfoListener");
    MHSI_LOG_FN_ENTRY();

    for(listener_index = 0U;
        listener_index < MHSI_CC_INT_MAXIMUM_NUMBER_OF_SCHEDULE_UPDATE_LISTENERS;
        listener_index++)
    {
        if(f_mhsi_sch_update_listener[listener_index].schedule_info_listener == NULL)
        {
            f_mhsi_sch_update_listener[listener_index].schedule_info_listener =
                                                        schedule_info_listener;
            f_mhsi_sch_update_listener[listener_index].schedule_info_filter =
                                                         schedule_info_filter;
            status = MHSI_API_STATUS_OK;
            break;
        }
    }

    if(status != MHSI_API_STATUS_OK)
    {
        MHSI_LOG_ERROR(("Maximum Number of Listeners already Registered"));
    }

    MHSI_LOG_FN_EXIT(status);
    return (status);
}


/******************************************************************************
 * Function Name : MHSI_CC_UnRegisterScheduleInfoListener
 *****************************************************************************/
/*!
 * \brief              Interface to unregister the schedule info listener
 *
 * \param[in]          schedule_info_listener - schedule info listener function
 *                     ptr.
 *
 * \return             Returns the status of the request as MHSI_API_STATUS.
 *                          possible values are
 *                          MHSI_API_STATUS_OK - Request executed successfully.
 *                          MHSI_API_STATUS_LISTENER_IS_NOT_REGISTERED -
 *                              Listener is not registered
 *
 * \pre                MHSI was initialized and ready.
 *
 * \post               MHSI interface unregisters the listener.
 *
 *****************************************************************************/
MHSI_API_STATUS MHSI_CC_UnRegisterScheduleInfoListener(
                         MHSI_API_SCHEDULE_INFO_LISTENER schedule_info_listener)
{
    MHSI_API_STATUS status = MHSI_API_STATUS_LISTENER_IS_NOT_REGISTERED;
    uint8_t         listener_index;

    MHSI_DECLARE_FUNCTION("MHSI_API_UnRegisterScheduleInfoListener");
    MHSI_LOG_FN_ENTRY();

    for(listener_index = 0U;
        listener_index < MHSI_CC_INT_MAXIMUM_NUMBER_OF_SCHEDULE_UPDATE_LISTENERS;
        listener_index++)
    {
        if(f_mhsi_sch_update_listener[listener_index].schedule_info_listener ==
                                                         schedule_info_listener)
        {
            f_mhsi_sch_update_listener[listener_index].schedule_info_listener =
                                                                           NULL;
            f_mhsi_sch_update_listener[listener_index].schedule_info_filter =
                                              MHSI_API_SCHEDULE_INFO_TYPE_START;
            status = MHSI_API_STATUS_OK;
            break;
        }
    }

    if(status != MHSI_API_STATUS_OK)
    {
        MHSI_LOG_ERROR(("Listener is not registered"));
    }

    MHSI_LOG_FN_EXIT(status);
    return (status);
}


/******************************************************************************
 * Function Name : MHSI_CC_ScheduleUpdateToListenerOnSegmentUpdate
 *****************************************************************************/
/*!
 * \brief              Inform Listener about Segment Updates
 *
 * \param[in]          mhsi_file_type - file type
 * \param[in]          iso_lang_code - lang of the string DB
 * \param[in]          file_status - collected or deleted
 * \param[in]          event_segment - Segment Details
 * \param[in]          notify_listener - end date time
 *
 *  \return            Returns the status of the request as MHSI_INT_STATUS.
 *                     posssible values are
 *                     MHSI_INT_STATUS_OK - Request executed successfully.
 *
 * \pre                Registration should have been done already
 *
 * \post               Informs Listener on Segment Updates
 *
 *****************************************************************************/
void MHSI_CC_ScheduleUpdateToListenerOnSegmentUpdate(
                    MHSI_INT_FILE_TYPE                    mhsi_file_type,
                    const char*                           iso_lang_code,
                    MHSI_CC_FILE_STATUS                   file_status,
                    MHSI_API_SCHEDULE_INFO_EVENT_SEGMENT* event_segment,
                    bool                                  notify_listener)
{
    MHSI_API_SCHEDULE_INFO               sch_info;
    MHSI_API_SCHEDULE_INFO_NOTIFICATION  sch_notification = MHSI_API_SCHEDULE_INFO_NOTIFICATION_SEGMENT_START;
    uint32_t                             listener_index;

    MHSI_DECLARE_FUNCTION("MHSI_CC_ScheduleUpdateToListenerOnSegmentUpdate");
    MHSI_LOG_FN_ENTRY();

    MHSI_LOG_INFO1(("Inform Listener on Segment Update file_status:%u file_type:0x%X event_type 0x%X",
                     file_status,
                     mhsi_file_type,
                     event_segment->event_type));

    switch(file_status)
    {
        /*
         * Collected is currently not used. Kept for future  usage.
         * Only Update is used currently for sending updated or collected
         * notifications
         */
        case MHSI_CC_FILE_COLLECTION_STATUS_COLLECTED:
        case MHSI_CC_FILE_COLLECTION_STATUS_UPDATED:
        {
            sch_notification = MHSI_API_SCHEDULE_INFO_NOTIFICATION_SEGMENT_UPDATED;
        }
        break;

        case MHSI_CC_FILE_COLLECTION_STATUS_DELETED:
        {
            sch_notification = MHSI_API_SCHEDULE_INFO_NOTIFICATION_SEGMENT_DELETED;
        }
        break;

        case MHSI_CC_FILE_COLLECTION_STATUS_TIME_OUT:
        {
            sch_notification = MHSI_API_SCHEDULE_INFO_NOTIFICATION_FILE_COLLECTION_TIME_OUT;
        }
        break;

        default:
        {
            MHSI_LOG_INFO1(("This Case is not Handled, file_status: 0x%X, listener shall not be notified", file_status));
        }
        break;
    }

    /* Do NOT notify listener if there is no proper notification */
    if (MHSI_API_SCHEDULE_INFO_NOTIFICATION_SEGMENT_START != sch_notification)
    {
        for(listener_index = 0U;
            listener_index < MHSI_CC_INT_MAXIMUM_NUMBER_OF_SCHEDULE_UPDATE_LISTENERS;
            listener_index++)
        {
            if(f_mhsi_sch_update_listener[listener_index].schedule_info_listener != NULL)
            {
                switch(mhsi_file_type)
                {
                    case MHSI_INT_FILE_TYPE_EVENT:
                    case MHSI_INT_FILE_TYPE_STRING:
                    {
                        if(MHSI_IS_STATUS_SET(
                            f_mhsi_sch_update_listener[listener_index].schedule_info_filter,
                            MHSI_API_SCHEDULE_INFO_TYPE_EVENT))
                        {
                            sch_info.schedule_info_type = MHSI_API_SCHEDULE_INFO_TYPE_EVENT;

                            if(MHSI_IS_STATUS_SET(event_segment->event_type,
                                                  MHSI_API_SCHEDULE_INFO_EVENT_TYPE_STRING))
                            {
                                (void)memcpy(event_segment->iso_lang_code,
                                       iso_lang_code,
                                       MHSI_API_ISO_LANGUAGE_CODE_NUMBER_CHARS);
                            }
                            sch_info.schedule_info.evt_segment_info = event_segment;
                            notify_listener = true;
                        }
                        else
                        {
                            notify_listener = false;
                        }
                    }
                    break;

                    case MHSI_INT_FILE_TYPE_RICH_META_DATA:
                    case MHSI_INT_FILE_TYPE_RICH_META_DATA_STRING:
                    {
                        if(MHSI_IS_STATUS_SET(
                            f_mhsi_sch_update_listener[listener_index].schedule_info_filter,
                            MHSI_API_SCHEDULE_INFO_TYPE_EVENT))
                        {
                            sch_info.schedule_info_type = MHSI_API_SCHEDULE_INFO_TYPE_EVENT;

                            if(MHSI_IS_STATUS_SET(event_segment->event_type,
                                                  MHSI_API_SCHEDULE_INFO_EVENT_TYPE_RMD_STRING))
                            {
                                (void)memcpy(event_segment->iso_lang_code,
                                       iso_lang_code,
                                       MHSI_API_ISO_LANGUAGE_CODE_NUMBER_CHARS);
                            }
                            sch_info.schedule_info.evt_segment_info = event_segment;
                            notify_listener = true;
                        }
                        else
                        {
                            notify_listener = false;
                        }
                    }
                    break;

                    case MHSI_INT_FILE_TYPE_GROUP:
                    {
                        if(MHSI_IS_STATUS_SET(
                            f_mhsi_sch_update_listener[listener_index].schedule_info_filter,
                            MHSI_API_SCHEDULE_INFO_TYPE_GROUP))
                        {
                            sch_info.schedule_info_type = MHSI_API_SCHEDULE_INFO_TYPE_GROUP;
                            notify_listener = true;
                        }
                        else
                        {
                            notify_listener = false;
                        }
                    }
                    break;

                    default:
                    {
                        notify_listener = false;
                        MHSI_LOG_ERROR(("File Type is not handled 0x%X",
                                         mhsi_file_type));
                    }
                    break;
                }
                MHSI_LOG_INFO1(("Listener registered with File Type 0x%X",
                  f_mhsi_sch_update_listener[listener_index].schedule_info_filter));
                if(notify_listener)
                {
                    f_mhsi_sch_update_listener[listener_index].schedule_info_listener(
                                                               sch_notification,
                                                               &sch_info);
                }
            }
        }
    }

    MHSI_LOG_FN_EXIT(MHSI_API_STATUS_OK);
}
/*****************************************************************************
 *  Function Name : MHSI_CC_IBSIDBScheduleStatusCallback
 ****************************************************************************/
 /*!
 *  \brief           IBSI DB Schedule status propagated to the registered client
 *
 *  \param[in]      schedule_info_notification - schedule status
 *
 *****************************************************************************/
#if defined(ENABLE_IBSI_SUPPORT) && defined(ENABLE_REF_API_SUPPORT)
static void MHSI_CC_IBSIDBScheduleStatusCallback(MHSI_API_SCHEDULE_INFO_NOTIFICATION schedule_info_notification)
{
    IBSI_DB_SCHEDULE_STATUS DBScheduleStatus;
    bool                    notify_listener = true;

    MHSI_DECLARE_FUNCTION("MHSI_CC_IBSIDBScheduleStatusCallback");
    MHSI_LOG_FN_ENTRY();

    switch(schedule_info_notification)
    {
        case MHSI_API_SCHEDULE_INFO_NOTIFICATION_SCHEDULE_COMPLETED:
        {
            DBScheduleStatus = IBSI_DB_SCHEDULE_COMPLETED;
        }
        break;
        case MHSI_API_SCHEDULE_INFO_NOTIFICATION_SCHEDULE_FAILED:
        {
            DBScheduleStatus = IBSI_DB_SCHEDULE_FAILED;
        }
        break;
        default:
        {
            notify_listener =false;
            MHSI_LOG_ERROR(("Not supported %d",schedule_info_notification));
        }
    }

    if(notify_listener)
    {
        IBSI_NotifyDBScheduleStatusUpdate(DBScheduleStatus,IBSI_DIR_DB_BASIC);
    }

    MHSI_LOG_FN_EXIT(MHSI_API_STATUS_OK);
}
#elif defined(ENABLE_EXTENDED_MHSI_SUPPORT)
static void MHSI_CC_DBScheduleStatusCallback(MHSI_API_SCHEDULE_INFO_NOTIFICATION schedule_info_notification)
{
    MHSI_DB_SCHEDULE_STATUS DBScheduleStatus;
    bool                    notify_listener = true;

    MHSI_DECLARE_FUNCTION("MHSI_CC_DBScheduleStatusCallback");
    MHSI_LOG_FN_ENTRY();

    switch(schedule_info_notification)
    {
        case MHSI_API_SCHEDULE_INFO_NOTIFICATION_SCHEDULE_COMPLETED:
        {
            DBScheduleStatus = MHSI_DB_SCHEDULE_COMPLETED;
        }
        break;
        case MHSI_API_SCHEDULE_INFO_NOTIFICATION_SCHEDULE_FAILED:
        {
            DBScheduleStatus = MHSI_DB_SCHEDULE_FAILED;
        }
        break;
        default:
        {
            notify_listener =false;
            MHSI_LOG_ERROR(("Not supported %d",schedule_info_notification));
        }
    }

    if(notify_listener)
    {
        MHSI_NotifyDBScheduleStatusUpdate(DBScheduleStatus, MHSI_DIR_DB_BASIC);
    }

    MHSI_LOG_FN_EXIT(MHSI_API_STATUS_OK);
}
#endif

/******************************************************************************
 * Function Name : MHSI_CC_ScheduleUpdateToListenerOnCollectionStatusUpdate
 *****************************************************************************/
/*!
 * \brief              Inform Listener on Collection Complete or on failed
 *
 *  \param[in]         loading_status - current list loading status
 *
 * \pre                Registration should have been done already
 *
 * \post               Informs Listener on Segment list status for failure and
 *                      complete
 *
 *****************************************************************************/
void MHSI_CC_ScheduleUpdateToListenerOnCollectionStatusUpdate(
                MHSI_INT_FILE_LIST_STATUS current_list_status)
{
    MHSI_API_SCHEDULE_INFO_NOTIFICATION schedule_info_notification =
                              MHSI_API_SCHEDULE_INFO_NOTIFICATION_SEGMENT_START;
    uint8_t                             listener_index;

    MHSI_DECLARE_FUNCTION("MHSI_CC_ScheduleUpdateToListenerOnCollectionStatusUpdate");
    MHSI_LOG_FN_ENTRY();

    MHSI_LOG_INFO1(("Inform Listener on Segment Update current_list_status %u",
                     current_list_status));

    if(current_list_status == MHSI_INT_FILE_LIST_STATUS_COMPLETED)
    {
        schedule_info_notification =
                MHSI_API_SCHEDULE_INFO_NOTIFICATION_SCHEDULE_COMPLETED;
    }
    else if(current_list_status == MHSI_INT_FILE_LIST_STATUS_FAILED)
    {
        schedule_info_notification =
                MHSI_API_SCHEDULE_INFO_NOTIFICATION_SCHEDULE_FAILED;
    }
    else if(current_list_status ==
                    MHSI_INT_FILE_LIST_STATUS_BASIC_MEMORY_UNAVAILABLE)
    {
        schedule_info_notification =
           MHSI_API_SCHEDULE_INFO_NOTIFICATION_BASIC_MEMORY_UNAVAILABLE;
    }
    else if(current_list_status ==
                    MHSI_INT_FILE_LIST_STATUS_EXTENDED_INFO_AVAILABLE)
    {
        schedule_info_notification =
           MHSI_API_SCHEDULE_INFO_NOTIFICATION_EXTENDED_INFO_AVAILABLE;
    }
    else
    {
        /* To avoid Misra warning (Rule 14.10) */
    }

    for(listener_index = 0U;
        listener_index < MHSI_CC_INT_MAXIMUM_NUMBER_OF_SCHEDULE_UPDATE_LISTENERS;
        listener_index++)
    {
        if(f_mhsi_sch_update_listener[listener_index].schedule_info_listener != NULL)
        {
            f_mhsi_sch_update_listener[listener_index].schedule_info_listener(
                    schedule_info_notification,
                    NULL);
        }
    }

#if defined(ENABLE_IBSI_SUPPORT) && defined(ENABLE_REF_API_SUPPORT)
    MHSI_CC_IBSIDBScheduleStatusCallback(schedule_info_notification);
#elif defined(ENABLE_EXTENDED_MHSI_SUPPORT)
    MHSI_CC_DBScheduleStatusCallback(schedule_info_notification);
#endif
    MHSI_LOG_FN_EXIT(MHSI_INT_STATUS_OK);
}

/******************************************************************************
 * Function Name : MHSI_CC_ScheduleUpdateToListenerOnUpdateType
 *****************************************************************************/
/*!
 * \brief              Inform Listener on type of update (full/partial)
 *
 *  \param[in]         MHSI_API_NOTIFICATION_UPDATE_TYPE - type of update
 *
 * \pre                Registration should have been done already
 *
 * \post               Informs Listener on type of update(full/partial) which
 *                       is going to be acquired.
 *
 *****************************************************************************/
void MHSI_CC_ScheduleUpdateToListenerOnUpdateType(MHSI_API_NOTIFICATION_UPDATE_TYPE update_type)
{
    uint8_t                             listener_index;
    MHSI_API_SCHEDULE_INFO               sch_info;
    MHSI_API_SCHEDULE_INFO_NOTIFICATION  sch_notification = MHSI_API_SCHEDULE_INFO_NOTIFICATION_UPDATE_TYPE;

    MHSI_DECLARE_FUNCTION("MHSI_CC_ScheduleUpdateToListenerOnUpdateType");
    MHSI_LOG_FN_ENTRY();

    MHSI_LOG_INFO1(("Inform Listener on Type of update %u",
                     update_type));

    sch_info.schedule_info_type = MHSI_API_SCHEDULE_INFO_TYPE_UPDATE_TYPE;
    sch_info.schedule_info.update_type = update_type;

    for(listener_index = 0U;
        listener_index < MHSI_CC_INT_MAXIMUM_NUMBER_OF_SCHEDULE_UPDATE_LISTENERS;
        listener_index++)
    {
        if((f_mhsi_sch_update_listener[listener_index].schedule_info_listener != NULL) &&
            MHSI_IS_STATUS_SET(f_mhsi_sch_update_listener[listener_index].schedule_info_filter,
                               MHSI_API_SCHEDULE_INFO_TYPE_UPDATE_TYPE))
        {
            f_mhsi_sch_update_listener[listener_index].schedule_info_listener(
                    sch_notification,
                    &sch_info);
        }
    }

    MHSI_LOG_FN_EXIT(MHSI_INT_STATUS_OK);
}

/******************************************************************************
 * Function Name : MHSI_CC_RegisterServiceAcquisitionListener
 *****************************************************************************/
/*!
 * @brief              This interface will register the service acquisition listener.
 *                     listener will be called when there is a change in service DB.
 *                     maximum 5 listeners will be supported.
 *
 * @param[in]          schedule_info_listener - pointer to the service acquisition info
 *                     listener callback function.
 *
 *
 * @return             Returns the status of the request as MHSI_API_STATUS.
 *                          possible values are
 *                          MHSI_API_STATUS_OK - Request executed successfully.
 *                          MHSI_API_STATUS_NOT_OK - Error occurred.
 *                          MHSI_API_STATUS_EXCEEDING_MAX_NUMBER_OF_LISTENERS
 *
 * @pre                MHSI was initialized and ready.
 *


 * @post               MHSI interface will register the listener. The specified
 * 			listener function will be called when there is any service DB related
 * 			update.
 *
 *****************************************************************************/
MHSI_API_STATUS MHSI_CC_RegisterServiceAcquisitionListener(
                    MHSI_API_SERVICE_ACQUISITION_LISTENER service_acquisition_listener)
{
    MHSI_API_STATUS status = MHSI_API_STATUS_EXCEEDING_MAX_NUMBER_OF_LISTENERS;
    uint8_t         listener_index;

    MHSI_DECLARE_FUNCTION("MHSI_CC_RegisterServiceAcquisitionListener");
    MHSI_LOG_FN_ENTRY();

    for(listener_index = 0U;
        listener_index < MHSI_CC_INT_MAXIMUM_NUMBER_OF_SERVICE_ACQUISITION_LISTENERS;
        listener_index++)
    {
        if(f_mhsi_svc_acquisition_listener[listener_index] == NULL)
        {
            f_mhsi_svc_acquisition_listener[listener_index] = service_acquisition_listener;
            status = MHSI_API_STATUS_OK;
            break;
        }
    }

    if(status != MHSI_API_STATUS_OK)
    {
        MHSI_LOG_ERROR(("Maximum Number of Listeners already Registered"));
    }

    MHSI_LOG_FN_EXIT(status);
    return (status);
}


/******************************************************************************
 * Function Name : MHSI_CC_UnRegisterServiceAcquisitionListener
 *****************************************************************************/
/*!
 * @brief              Interface to unregister the service acquisition listener
 *
 * @param[in]          service_acquisition_listener - service acquisition listener
 *                     function ptr.
 *
 * @return             Returns the status of the request as MHSI_API_STATUS.
 *                          possible values are
 *                          MHSI_API_STATUS_OK - Request executed successfully.
 *                          MHSI_API_STATUS_LISTENER_IS_NOT_REGISTERED - if
 *                                              listener was not registered.
 *                          MHSI_API_STATUS_NOT_OK - Unknown error occurred.
 *
 * @pre                MHSI was initialized and ready.
 *                     The specified service acquisition listener has already
 *                     been registered.
 *
 * @post               MHSI interface unregisters the listener.
 *
 *****************************************************************************/
MHSI_API_STATUS MHSI_CC_UnRegisterServiceAcquisitionListener(
                    MHSI_API_SERVICE_ACQUISITION_LISTENER service_acquisition_listener)
{
    MHSI_API_STATUS status = MHSI_API_STATUS_LISTENER_IS_NOT_REGISTERED;
    uint8_t         listener_index;

    MHSI_DECLARE_FUNCTION("MHSI_CC_UnRegisterServiceAcquisitionListener");
    MHSI_LOG_FN_ENTRY();

    for(listener_index = 0U;
        listener_index < MHSI_CC_INT_MAXIMUM_NUMBER_OF_SERVICE_ACQUISITION_LISTENERS;
        listener_index++)
    {
        if(f_mhsi_svc_acquisition_listener[listener_index] == service_acquisition_listener)
        {
            f_mhsi_svc_acquisition_listener[listener_index] = NULL;
            status = MHSI_API_STATUS_OK;
            break;
        }
    }

    if(status != MHSI_API_STATUS_OK)
    {
        MHSI_LOG_ERROR(("Listener is not registered"));
    }

    MHSI_LOG_FN_EXIT(status);
    return (status);
}

/******************************************************************************
 * Function Name : MHSI_CC_ServiceAcquisitionNotifyListeners
 *****************************************************************************/
/*!
 * \brief              Send service acquisition notification to listeners.
 *
 * \param[in]          service_notification - Service acquisition notification to
 *                                            send to listeners.
 * \param[in]          p_service_acq_info - Service acquisition information to send.
 *
 * \pre                Registration should have been done already
 *
 * \post               Informs Listener on Service DB acquisition/updates.
 *
 *****************************************************************************/
void MHSI_CC_ServiceAcquisitionNotifyListeners(
                    MHSI_API_SERVICE_ACQUISITION_NOTIFICATION  service_notification,
                    MHSI_API_SERVICE_ACQUISITION_INFO         *p_service_acq_info)
{
    uint32_t    listener_index;

    MHSI_DECLARE_FUNCTION("MHSI_CC_ServiceAcquisitionNotifyListeners");
    MHSI_LOG_FN_ENTRY();

    p_service_acq_info = p_service_acq_info; /* MISRA */

    for (listener_index = 0U;
         listener_index < MHSI_CC_INT_MAXIMUM_NUMBER_OF_SERVICE_ACQUISITION_LISTENERS;
         listener_index++)
    {
        if (f_mhsi_svc_acquisition_listener[listener_index] != NULL)
        {
            f_mhsi_svc_acquisition_listener[listener_index](service_notification,
                                                            p_service_acq_info);
        }
    }

    MHSI_LOG_FN_EXIT(MHSI_API_STATUS_OK);
}

/******************************************************************************
 * Function Name : MHSI_CC_ServiceAcquisitionUpdateToListener
 *****************************************************************************/
/*!
 * \brief              Inform Listener about Service DB acquisition/updates
 *
 * \param[in]          file_status - collected or deleted
 * \param[in]          verson_number - Version number same as present in
 *                     Directory DB
 *
 * \pre                Registration should have been done already
 *
 * \post               Informs Listener on Service DB acquisition/updates.
 *
 *****************************************************************************/
void MHSI_CC_ServiceAcquisitionUpdateToListener(
                    MHSI_CC_FILE_STATUS  file_status,
                    uint32_t             version_number)
{
    MHSI_API_SERVICE_ACQUISITION_INFO          svc_acq_info     = {MHSI_INVALID_VERSION_NUMBER};
    MHSI_API_SERVICE_ACQUISITION_NOTIFICATION  svc_notification = MHSI_API_SERVICE_ACQUISITION_NOTIFICATION_START;

    MHSI_DECLARE_FUNCTION("MHSI_CC_ServiceAcquisitionUpdateToListener");
    MHSI_LOG_FN_ENTRY();

    MHSI_LOG_INFO1(("Inform Listener on Service acquisition file_status = %u", file_status));

    switch(file_status)
    {
        /*
         * Collected is currently not used. Kept for future  usage.
         * Only Update is used currently for sending updated or collected
         * notifications
         */
        case MHSI_CC_FILE_COLLECTION_STATUS_COLLECTED:
        case MHSI_CC_FILE_COLLECTION_STATUS_UPDATED:
        {
            svc_notification = MHSI_API_SERVICE_ACQUISITION_NOTIFICATION_UPDATED;
            svc_acq_info.version_number = version_number;
        }
        break;

        case MHSI_CC_FILE_COLLECTION_STATUS_DELETED:
        {
        	svc_notification = MHSI_API_SERVICE_ACQUISITION_NOTIFICATION_DELETED;
       	}
       	break;

        case MHSI_CC_FILE_COLLECTION_STATUS_TIME_OUT:
        {
        	svc_notification = MHSI_API_SERVICE_ACQUISITION_NOTIFICATION_TIME_OUT;
        }
        break;

        default:
        {
            svc_notification = MHSI_API_SERVICE_ACQUISITION_NOTIFICATION_FAILED;
        }
        break;

    }

    MHSI_CC_ServiceAcquisitionNotifyListeners(svc_notification, &svc_acq_info);

    MHSI_LOG_FN_EXIT(MHSI_API_STATUS_OK);
}

/******************************************************************************
 * Function Name : MHSI_CC_GetCurrentMediaConnection
 *****************************************************************************/
/*!
 * \brief              The function returns the current media connection.
 *
 * \return            current media connection.
 *
  *
 *****************************************************************************/
uint32_t MHSI_CC_GetCurrentMediaConnection(void)
{
    return f_mhsi_current_connection;
}

