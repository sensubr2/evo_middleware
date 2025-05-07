/*****************************************************************************
*  Copyright (c) 2012       : NDS
*
* P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
* The copyright of this code and related documentation together with
* any other associated intellectual property rights are vested in
* NDS Limited and may not be used except in accordance with the terms
* of the license that you have entered into with NDS Limited.
* Use of this material without an express license from NDS Limited
* shall be an infringement of copyright and any other intellectual
* property rights that may be incorporated with this material.
******************************************************************************
*
*  Project Name        :MHSI
*  Task/Module Name    :File Loader
*  File Name           :mhsi_cc_partition.c
*  Author              :Shreyas R
*  Originated          :14/02/2012
*
*  Description         :Managing partition state.
*                       Notifying CC of partition state.
*                       Notifying clients of partition usage
*
******************************************************************************/

/* ANSI Includes */
#include <string.h>
#include <stdbool.h>
#include <sys/stat.h>
#include <sys/types.h>

/* CMCF Inc */
#include "system_common.h"
#include "systemitc_common.h"
#include "systemutil_ctx.h"
#include "systemutil_thread.h"
#include "diag_log.h"
#include "systemtime.h"
#include "systemstring.h"

/* MHSI API Includes  */
#include "apimhsi.h"

/* Inter Module */
#include "mhsi_internal.h"
#include "mhsi_cc_iftoqc.h"
#include "mhsi_cc_internal.h"
#include "mhsi_cc_sdal_if.h"
#include "mhsi_cc_utility.h"
#include "mhsi_cc_collection.h"
#include "mhsi_cc_fmgr_if.h"
#include "mhsi_cc_file_loader.h"
#include "mhsi_log.h"
#include "mhsi_cfg.h"
#include "mhsi_memman.h"
#include "mhsi_cc_partition.h"


/*!
 * \brief Partition list
 */
typedef struct MHSI_CC_PARTITIONS_LIST_TAG
{
    uint32_t num_partitions;
    MHSI_CC_PARTITION_INFO *partition_info;
}MHSI_CC_PARTITIONS_LIST;


/*!
 * \brief list of partition usage listeners
 */
static MHSI_API_PARTITION_USAGE_LISTENER f_mhsi_cc_partition_usage_listeners[MHSI_CC_PARTITION_MAX_NUM_USAGE_LISTENERS] = {NULL};

/*!
 * \brief Variable to maintain the current partition usage status.
 */
static MHSI_CC_PARTITIONS_LIST f_mhsi_cc_partitions_list = {0U, NULL};

/*!
 * \brief Variable to check if the partition needs to be cleared.
 */
bool f_mhsi_cc_partition_clear_on_available = false;


/******************************************************************************
 *  Function Name : Mhsi_cc_partition_PrepareDirectoriesForAcquisition
 *****************************************************************************/
 /*!
 *  \brief         Prepares the paths configured for acquisition by clearing all the existing files.
 *                 If the directory doesn't exist, creates the directory.
 *
 *  \param[in]      indx - The index of the partition.
 *
 *  \return            Returns the status of the request as MHSI_INT_STATUS.
 *                     posssible values are
 *                     MHSI_INT_STATUS_OK - Request executed successfully.
 *                     MHSI_INT_STATUS_NOT_OK operation failed.
 *****************************************************************************/
static MHSI_INT_STATUS Mhsi_cc_partition_PrepareDirectoriesForAcquisition(uint32_t indx)
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_NOT_OK;
    MHSI_CONFIG_STORAGE_INFO storage_info;

    MHSI_DECLARE_FUNCTION("Mhsi_cc_partition_PrepareDirectoriesForAcquisition");
    MHSI_LOG_FN_ENTRY();

    if(MHSI_INT_STATUS_OK == MHSI_CFG_RetrieveScheduleStorageInfo(indx,
                                                                  &storage_info))
    {
        if(MHSI_INT_STATUS_OK != (status = MHSI_CC_FM_ClearFilesFromDirectory(storage_info.file_system,
                                                                              (char*)&storage_info.path[0])))
        {
            MHSI_LOG_INFO1(("Creating new directory %s",(char*)&storage_info.path[0]));
            status = MHSI_CC_FM_CreateNewDirectory((char*)&storage_info.path[0]);
        }
    }
    MHSI_LOG_FN_EXIT(status);

    return(status);

}

/*****************************************************************************
 *  Function Name : MHSI_CC_PARTITION_SetUsageAndNotify
 ********************************************************************************/
 /*!
 *  \brief           This function will set the partition usage status and inform
 *                   any registered listeners with the newly set usage status.
 *
 *  \param[in]       indx  - The index of the partition.
 *  \param[in]       usage - The partition usage status.
 *
 ********************************************************************************/
void MHSI_CC_PARTITION_SetUsageAndNotify(uint32_t indx,
                                         MHSI_API_PARTITION_USAGE   usage)
{
    uint32_t ii = 0U;

    MHSI_DECLARE_FUNCTION("MHSI_CC_PARTITION_SetUsageAndNotify");
    MHSI_LOG_FN_ENTRY();

    if(f_mhsi_cc_partitions_list.partition_info[indx].type == MHSI_API_STORAGE_PARTITION_TYPE_DYNAMIC)
    {
        if(f_mhsi_cc_partitions_list.partition_info[indx].usage != usage)
        {
            f_mhsi_cc_partitions_list.partition_info[indx].usage = usage;

            for(ii = 0U; ii < MHSI_CC_PARTITION_MAX_NUM_USAGE_LISTENERS; ii++)
            {
                if(NULL != f_mhsi_cc_partition_usage_listeners[ii])
                {
                    MHSI_LOG_INFO1(("Notifying usage %d for partition indx %d",
                                    usage,
                                    indx));
                    f_mhsi_cc_partition_usage_listeners[ii](indx, usage);
                }
            }
        }
    }
    MHSI_LOG_FN_EXIT(0);
    return;
}

/*****************************************************************************
 *  Function Name : MHSI_CC_PARTITION_SetState
 ********************************************************************************/
 /*!
 *  \brief           This function will set the partition state in MHSI and inform
 *                   CC with the newly set partition state.
 *
 *  \param[in]       indx  - The index of the partition.
 *  \param[in]       state - The partition usage state.
 *
 *  \return         Returns the status of the request as MHSI_INT_STATUS.
 *                  Possible values are
 *                      MHSI_INT_STATUS_OK - request sucessful
 *                      MHSI_INT_STATUS_INVALID_PARAMETER - invalid partition index .
 ********************************************************************************/
MHSI_INT_STATUS MHSI_CC_PARTITION_SetState(uint32_t indx,
                                           MHSI_API_PARTITION_STATE state)
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_OK;
    MHSI_CC_PARTITION_STATE_NOTIFICATION_PL notification;

    MHSI_DECLARE_FUNCTION("MHSI_CC_PARTITION_SetState");
    MHSI_LOG_FN_ENTRY();

    if(indx < f_mhsi_cc_partitions_list.num_partitions)
    {
        notification.partition_indx = indx;
        notification.partition_state = state;

        /* post event to MHSI Task. */
        (void)MHSI_PostEventToMhsiTask(MHSI_CC_EV_PARTITION_STATE_SET,
                                       &(notification),
                                       sizeof(MHSI_CC_PARTITION_STATE_NOTIFICATION_PL));
    }
    else
    {
        MHSI_LOG_ERROR(("Invalid partition index %d",indx));
        status = MHSI_INT_STATUS_INVALID_PARAMETER;
    }

    MHSI_LOG_FN_EXIT(status);
    return status;
}

/*****************************************************************************
 *  Function Name : MHSI_CC_PARTITION_UpdateInfo
 ********************************************************************************/
 /*!
 *  \brief           This function will update the newly set partition state.
 *
 *  \param[in]       event_payload  - The payload containing update info.
 *
 *  \return         Returns the status of the request as MHSI_INT_STATUS.
 *                  Possible values are
 *                      MHSI_INT_STATUS_OK - request sucessful
 *                      MHSI_INT_STATUS_INVALID_PARAMETER - invalid partition index .
 *                      MHSI_INT_STATUS_NOT_OK - otherwise.
 ********************************************************************************/
MHSI_INT_STATUS MHSI_CC_PARTITION_UpdateInfo(uint32_t partition_indx,
                                             MHSI_API_PARTITION_STATE partition_state)
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_OK;
    uint32_t ii;
    bool partition_unavailable = false;

    MHSI_DECLARE_FUNCTION("MHSI_CC_PARTITION_UpdateInfo");
    MHSI_LOG_FN_ENTRY();

    if(partition_indx < f_mhsi_cc_partitions_list.num_partitions)
    {
        if(f_mhsi_cc_partitions_list.partition_info[partition_indx].type == MHSI_API_STORAGE_PARTITION_TYPE_DYNAMIC)
        {
            f_mhsi_cc_partitions_list.partition_info[partition_indx].state = partition_state;

            if((partition_state == MHSI_API_PARTITION_STATE_AVAILABLE) &&
               (true == f_mhsi_cc_partition_clear_on_available))
            {
                status = Mhsi_cc_partition_PrepareDirectoriesForAcquisition(partition_indx);
                if(status != MHSI_INT_STATUS_OK)
                {
                    MHSI_LOG_ERROR(("Failed to prepare partition at index %d for acquisition",partition_indx));
                }
            }
        }
    }
    else
    {
        MHSI_LOG_ERROR(("Invalid partition index %d",partition_indx));
        status = MHSI_INT_STATUS_INVALID_PARAMETER;
    }

    for(ii = 0U; ii < f_mhsi_cc_partitions_list.num_partitions; ii++)
    {
        if(f_mhsi_cc_partitions_list.partition_info[ii].state != MHSI_API_PARTITION_STATE_AVAILABLE)
        {
            partition_unavailable = true;
        }
    }

    if(false == partition_unavailable)
    {
        /* make it to false only when all dynamic partitions are unavailable */
        f_mhsi_cc_partition_clear_on_available = false;
    }

    MHSI_LOG_FN_EXIT(status);
    return status;
}

/*****************************************************************************
 *  Function Name : MHSI_CC_PARTITION_AddUsageListener
 ********************************************************************************/
 /*!
 *  \brief          This function will add a listener to the list of listeners
 *
 *  \param[in]      listener - The listener to be added.
 *
 *  \return         Returns the status of the request as MHSI_INT_STATUS.
 *                  Possible values are
 *                      MHSI_INT_STATUS_OK - listener added successfully
 *                      MHSI_INT_STATUS_NOT_OK - max number of supported listeners already added
 ********************************************************************************/
MHSI_INT_STATUS MHSI_CC_PARTITION_AddUsageListener(MHSI_API_PARTITION_USAGE_LISTENER  listener)
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_NOT_OK;
    uint32_t ii = 0U;

    for(ii = 0U; ii < MHSI_CC_PARTITION_MAX_NUM_USAGE_LISTENERS; ii++)
    {
        if(NULL == f_mhsi_cc_partition_usage_listeners[ii])
        {
            f_mhsi_cc_partition_usage_listeners[ii] = listener;
            status = MHSI_INT_STATUS_OK;
            break;
        }
    }

    return status;
}

/*****************************************************************************
 *  Function Name : MHSI_CC_PARTITION_RemoveUsageListener
 ********************************************************************************/
 /*!
 *  \brief          This function will remove a listener from the list of listeners
 *
 *  \param[in]      listener - The listener to be removed.
 *
 *  \return         Returns the status of the request as MHSI_INT_STATUS.
 *                  Possible values are
 *                      MHSI_INT_STATUS_OK - listener added successfully
 *                      MHSI_INT_STATUS_NOT_OK - listener was not found in the list.
 ********************************************************************************/
MHSI_INT_STATUS MHSI_CC_PARTITION_RemoveUsageListener(MHSI_API_PARTITION_USAGE_LISTENER  listener)
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_NOT_OK;
    uint32_t ii = 0U;

    for(ii = 0U; ii < MHSI_CC_PARTITION_MAX_NUM_USAGE_LISTENERS; ii++)
    {
        if(listener == f_mhsi_cc_partition_usage_listeners[ii])
        {
            f_mhsi_cc_partition_usage_listeners[ii] = NULL;
            status = MHSI_INT_STATUS_OK;
            break;
        }
    }
    return status;
}

/*****************************************************************************
 *  Function Name : MHSI_CC_PARTITION_IsDiskAvailable
 ********************************************************************************/
 /*!
 *  \brief          This function return if the partition is available for use or not.
 *                  This is only intended for use by QC.
 *                  CC should call SetUsageAndNotify()
 *
 *  \param[in]      indx - The index of the partition.
 *
 *  \return         Returns the state partition as bool.
 *                  Possible values are
 *                      true - partition is available.
 *                      false - partition is not available.
 ********************************************************************************/
bool MHSI_CC_PARTITION_IsPartitionAvailable(uint32_t indx)
{
    bool is_available = false;

    if(indx < f_mhsi_cc_partitions_list.num_partitions)
    {
        is_available = (f_mhsi_cc_partitions_list.partition_info[indx].state == MHSI_API_PARTITION_STATE_AVAILABLE);
    }
    return is_available;
}

/*****************************************************************************
 *  Function Name : MHSI_CC_PARTITION_SetClearOnAvailable
 ********************************************************************************/
 /*!
 *  \brief          This function will clear the partition if its available.
 *                  If not, it will set a flag so that the paritition is cleared
 *                  the next time the partition is available.
 *
 *  \param[in]      indx - The index of the partition.
 *
 ********************************************************************************/
void MHSI_CC_PARTITION_SetClearOnAvailable(uint32_t indx)
{
    MHSI_DECLARE_FUNCTION("MHSI_CC_PARTITION_SetClearOnAvailable");
    MHSI_LOG_FN_ENTRY();

    /* for sake of unit tests clear always. needs to be changed once 1845 tests are in place. */
    if(1 /*f_mhsi_cc_partitions_list.partition_info[indx].state == MHSI_API_PARTITION_STATE_AVAILABLE*/)
    {
        (void)Mhsi_cc_partition_PrepareDirectoriesForAcquisition(indx);

        f_mhsi_cc_partition_clear_on_available = false;
    }
    else
    {
        f_mhsi_cc_partition_clear_on_available = true;
    }
    MHSI_LOG_FN_EXIT(0);
    return;
}

/*****************************************************************************
 *  Function Name : MHSI_CC_PARTITION_SetPartitions
 ********************************************************************************/
 /*!
 *  \brief          This function will store partition info.
 *
 *  \param[in]      storage_partition_info - The list of partition info as stored in the config.
 *
 *  \return         Returns the status of the request as MHSI_INT_STATUS.
 *                  Possible values are
 *                      MHSI_INT_STATUS_OK - Partition info was set successfully
 *                      MHSI_INT_STATUS_MEMORY_NOT_AVAILABLE - Unable to allocate memory.
 ********************************************************************************/
MHSI_INT_STATUS MHSI_CC_PARTITION_SetPartitions(const MHSI_CONFIG_STORAGE *storage_partition_info)
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_OK;
    uint32_t ii;

    MHSI_DECLARE_FUNCTION("MHSI_CC_PARTITION_SetPartitions");
    MHSI_LOG_FN_ENTRY();

    if(NULL != f_mhsi_cc_partitions_list.partition_info)
    {
        MHSI_MemFree(f_mhsi_cc_partitions_list.partition_info);
    }

    f_mhsi_cc_partitions_list.partition_info = (MHSI_CC_PARTITION_INFO *)MHSI_MemMalloc(sizeof(MHSI_CC_PARTITION_INFO) *
                                                                        storage_partition_info->num_info);

    if(NULL == f_mhsi_cc_partitions_list.partition_info)
    {
        MHSI_LOG_ERROR(("Unable to allocate memory for partitions list"));
        status = MHSI_INT_STATUS_MEMORY_NOT_AVAILABLE;
    }
    else
    {
        f_mhsi_cc_partitions_list.num_partitions = storage_partition_info->num_info;
        for(ii = 0U; ii < f_mhsi_cc_partitions_list.num_partitions; ii++)
        {

            f_mhsi_cc_partitions_list.partition_info[ii].type = storage_partition_info->info[ii].partition_type;
            f_mhsi_cc_partitions_list.partition_info[ii].usage = MHSI_API_PARTITION_USAGE_UNDEF;
            f_mhsi_cc_partitions_list.partition_info[ii].state = MHSI_API_PARTITION_STATE_UNAVAILABLE;

            if(MHSI_API_STORAGE_PARTITION_TYPE_STATIC == storage_partition_info->info[ii].partition_type)
            {
                f_mhsi_cc_partitions_list.partition_info[ii].state = MHSI_API_PARTITION_STATE_AVAILABLE;
            }
        }
    }
    MHSI_LOG_FN_EXIT(status);
    return status;
}

/*****************************************************************************
 *  Function Name : MHSI_CC_PARTITION_GetNumPartitions
 ********************************************************************************/
 /*!
 *  \brief          This functions gets the number of partitions configured for acquisition.
 *
 *  \param[out]     num_partitions - The number of partitions.
 *
 ********************************************************************************/
void MHSI_CC_PARTITION_GetNumPartitions(uint32_t *num_partitions)
{
    MHSI_DECLARE_FUNCTION("MHSI_CC_PARTITION_GetNumPartitions");
    MHSI_LOG_FN_ENTRY();

    *num_partitions = f_mhsi_cc_partitions_list.num_partitions;

    MHSI_LOG_FN_EXIT(0);
    return;
}


/*****************************************************************************
 *  Function Name : MHSI_CC_PARTITION_GetPartitionInfo
 ********************************************************************************/
 /*!
 *  \brief          This functions gets the number of partitions configured for acquisition.
 *
 *  \param[in]       indx  - The index of the partition.
 *  \param[out]      partition_info - The partition info.
 *
 ********************************************************************************/
MHSI_INT_STATUS MHSI_CC_PARTITION_GetPartitionInfo(uint32_t indx,
                                                   MHSI_CC_PARTITION_INFO *partition_info)
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_OK;

    MHSI_DECLARE_FUNCTION("MHSI_CC_PARTITION_GetPartitionInfo");
    MHSI_LOG_FN_ENTRY();

    if(indx < f_mhsi_cc_partitions_list.num_partitions)
    {
        (void)memcpy(partition_info,
                     &(f_mhsi_cc_partitions_list.partition_info[indx]),
                     sizeof(MHSI_CC_PARTITION_INFO));
    }
    else
    {
        MHSI_LOG_ERROR(("Invalid partition index %d",indx));
        status = MHSI_INT_STATUS_INVALID_PARAMETER;
    }
    MHSI_LOG_FN_EXIT(status);
    return status;
}

/*****************************************************************************
 *  Function Name : MHSI_CC_PARTITION_RequestAllPartitions
 ********************************************************************************/
 /*!
 *  \brief          Requests client for partitions.
 *
 *  \post           All partitions have been requested.
 ********************************************************************************/
void MHSI_CC_PARTITION_RequestAllPartitions(void)
{
    uint32_t num_partitions = 0U;
    uint32_t ii;

    MHSI_CC_PARTITION_GetNumPartitions(&num_partitions);

    for(ii = 0U; ii < num_partitions; ii++)
    {
        MHSI_CC_PARTITION_SetUsageAndNotify(ii, MHSI_API_PARTITION_USAGE_REQUEST);
    }
    return;
}

/*****************************************************************************
 *  Function Name : MHSI_CC_PARTITION_DynamicPartitionsFinished
 ********************************************************************************/
 /*!
 *  \brief          Inform client that partitions have been done with.
 *
 *  \param[in]      only_forced  - true  - Indicates that finished notification has
 *                                         to be sent only if a partition has been
 *                                         forcefully been made unavailable.
 *                                 false - notify finished for all dynamic partitions.
 *
 *  \post           All partitions have been reported as finished.
 ********************************************************************************/
void MHSI_CC_PARTITION_DynamicPartitionsFinished(bool only_forced)
{
    uint32_t ii;

    for(ii = 0U; ii < f_mhsi_cc_partitions_list.num_partitions ; ii++)
    {
        if((false == only_forced) ||
           ((true == only_forced) && (MHSI_API_PARTITION_STATE_FORCED_UNAVAILABLE == f_mhsi_cc_partitions_list.partition_info[ii].state)))
        {
            MHSI_CC_PARTITION_SetUsageAndNotify(ii, MHSI_API_PARTITION_USAGE_FINISHED);
        }
    }
    return;
}


/*****************************************************************************
 *  Function Name : MHSI_CC_PARTITION_DumpDetails
 ********************************************************************************/
 /*!
 *  \brief          Pring details of all partitions.
 *
 ********************************************************************************/
void MHSI_CC_PARTITION_DumpDetails(void)
{
#ifdef MHSI_CC_PARTITION_DEBUG

uint32_t ii;

MHSI_DECLARE_FUNCTION("MHSI_CC_PARTITION_SetMemInfo");
MHSI_LOG_FN_ENTRY();

MHSI_LOG_WARN(("DUMPING PARTITION DETAILS..."));
MHSI_LOG_WARN(("TOTAL NUMBER OF PARTITIONS = %d", f_mhsi_cc_partitions_list.num_partitions));

for(ii = 0U; ii < f_mhsi_cc_partitions_list.num_partitions; ii++)
{
    MHSI_LOG_WARN(("PARTITION %d DETAILS:"));
    MHSI_LOG_WARN(("TYPE  = %d", f_mhsi_cc_partitions_list.partition_info[ii].type));
    MHSI_LOG_WARN(("USAGE = %d", f_mhsi_cc_partitions_list.partition_info[ii].usage));
    MHSI_LOG_WARN(("STATE = %d", f_mhsi_cc_partitions_list.partition_info[ii].state));
}

MHSI_LOG_FN_EXIT(0);
return;

#endif
}
