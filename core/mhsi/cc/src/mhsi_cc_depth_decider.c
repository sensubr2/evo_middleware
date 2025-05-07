/*****************************************************************************
*  Copyright (c) 2010  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this code and related documentation together with
*  any other associated intellectual property rights are vested in
*  NDS Limited and may not be used except in accordance with the terms
* of the license that you have entered into with NDS Limited.
* Use of this material without an express license from NDS Limited
* shall be an infringement of copyright and any other intellectual
* property rights that may be incorporated with this material.
******************************************************************************
*
*  Project Name        : MHSI
*  Task/Module Name    : DD (Depth Decider)
*  File Name           : mhsi_cc_depth_decider.c
*  Author              : Sairam Guddenti
*  Originated          : 04/05/2010
*
*  Description         : This file contains functions related to depth decider
*                        which decides the list of files that can be stored in
*                        the memory area.
*
******************************************************************************/
/* ANSI includes */
/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830 -e72*/

#include <string.h>
#include <stdbool.h>

/*lint +e19 +e612 +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830 +e72*/

/* CMCF Includes */
#include "system_common.h"
#include "systemitc_common.h"
#include "systemutil_ctx.h"
#include "systemutil_thread.h"
#include "diag_log.h"
#include "systemstring.h"

/* API Includes */
#include "apimhsi.h"

/* Intermodule includes */
#include "mhsi_internal.h"
#include "mhsi_cfg.h"
#include "mhsi_cc_iftoqc.h"
#include "mhsi_cc_internal.h"

#include "mhsi_cc_utility.h"
#include "mhsi_cc_collection.h"
#include "mhsi_cc_fmgr_if.h"
#include "mhsi_cc_file_loader.h"
#include "mhsi_cc_depth_decider.h"
#include "mhsi_log.h"

/*! @brief The factor by which max compressed and uncompressed file sizes are multiplied
           to calculate reserved memory */
#define MHSI_CC_DEPTH_DECIDER_RESERVED_MEMORY_FACTOR     (2U)

#ifdef FEATURE_MHSI_DIAGNOSTICS_INFO
#define MHSI_CC_MEMORY_DIAG_BUFFER     (150)


static MHSI_CC_MNEMORY_DIAG_INFO g_MHSI_memory_diagnostics;
#endif

static MHSI_INT_STATUS MHSI_CC_DecideDepthForConfigA(
                                      MHSI_LIST_INFO* file_list_info,
                                      uint32_t        total_memory_size);

static MHSI_INT_STATUS MHSI_CC_DecideDepthForConfigB(
                                      MHSI_LIST_INFO* file_list_info,
                                      uint32_t        total_memory_size);

static MHSI_INT_STATUS MHSI_CC_DecideDepthForConfigAPlusMultiplePartitions(
                                             MHSI_LIST_INFO*            file_list_info,
                                             const MHSI_CONFIG_STORAGE* storage_partitions,
                                             uint32_t                   first_partition_size);

static MHSI_INT_STATUS MHSI_CC_DeleteFiles(
                                      MHSI_LIST_INFO*       file_list_info,
                                      MHSI_CC_FL_FILE_INFO* current_segment_ptr);

/*******************************************************************************
 *  Function Name : MHSI_CC_PrintStorageInfo
 ******************************************************************************/
 /*!
 *  \brief          Print usage statistics of the configured storage partitions.
 *
 *  \param[in/out]  storage_partitions   storage partition configuration.
 *
 ******************************************************************************/
static void MHSI_CC_PrintStorageInfo(const MHSI_CONFIG_STORAGE* storage_partitions)
{
    uint32_t ii;
    uint32_t used_memory;
    uint32_t free_memory;
    uint32_t total_memory_size;
    MHSI_CONFIG_STORAGE_INFO storage_info;

    MHSI_DECLARE_FUNCTION("MHSI_CC_PrintStorageInfo");
    MHSI_LOG_FN_ENTRY();
    for(ii = 0U; ii < storage_partitions->num_info; ii++)
    {

        used_memory = 0U;
        free_memory = 0U;
        total_memory_size = 0U;

        if(MHSI_INT_STATUS_OK != MHSI_CFG_RetrieveScheduleStorageInfo(ii, &storage_info))
        {
            MHSI_LOG_ERROR(("Failed to get usage config info for partition %d", ii));
        }
        else if(MHSI_INT_STATUS_OK != MHSI_CC_FM_GetFileSystemStatistics(ii,
                                                     storage_info.file_system,
                                                     &total_memory_size,
                                                     &used_memory,
                                                     &free_memory))
        {
            MHSI_LOG_ERROR(("Failed to get usage statistics for partition %d", ii));
        }
        else
        {
            MHSI_LOG_MIL(("Path: %s, size: %u, used: %u, free: %u",
                          storage_info.path,
                          total_memory_size,
                          used_memory,
                          free_memory));
        }
    }
}
/******************************************************************************
MHSI Configuration is decided according to the below matches
[N - NO, Y - YES, A, B - Configuration]

Dual_Memory  Rich_In_Memory  Config
    N              N            A   DecideDepthForConfigA
    N              N            B   DecideDepthForConfigB
    N              Y            A   DecideDepthForConfigAPlus
    Y              N            A   DecideDepthForConfigADualMemory
    Y              Y            A   DecideDepthForConfigAPlusDualMemory

    DecideDepthForConfigA - Reserving Memory for all compressed files for update
    DecideDepthForConfigB - Reserving Memory for string compressed files for update
    DecideDepthForConfigAPlus - Reserving Memory for compressed and decompressed
                                files for update
    DecideDepthForConfigADualMemory - Reserving Memory for compressed files for
                                      update in multiple memories
    DecideDepthForConfigAPlusDualMemory - Reserving Memory for compressed and
                                          decompressed files for update in
                                          multiple memories
******************************************************************************/
/******************************************************************************
List will be in the order of MinConfig first and then the rest of the files.
Ex: Given according to segments. Segments should be chronological order 0, 1, 2 etc.
Assuming that Service and BinXML are common and to be scheduled with high priority
before acquiring any of the files. And Group is always a single database file.

        Min Config:         Total File Sgements Present in Files List:
Event:      2                           3
String:     2                           3
Group:      1                           1
ExtEvt:     1                           3

The File will be List as below:

Event0   ----
String0      |
Event1       |  Minimum Depth Given according to Configuartion.
String1      |
Group0       |
ExtEvt0  ----
Event2
String2
ExtEvt1
ExtEvt2

Config A:   All files are kept decompressed. One max segment size is reserved
            for updates.

max_segment_size - This is to reserve maximum segment size. So that we will have
                    enough for updates
total_decompressed_db_size - this is the total memory allocated for decompressing
                    the files in Config A
reserved_memory - This will be zero in for Config A

additional_mem_available - this is the memory left after decompressing all the
                    files
Config B:   All the files other than Events and Ext Evt are kept decompressed &
            these files will be decompressed while retrieval.

 ******************************************************************************/
/*******************************************************************************
 *  Function Name : MHSI_CC_DecideDepth
 ******************************************************************************/
 /*!
 *  \brief          This Function takes the filelist given by collection
 *                  and decides how many files can be stored in the memory
 *                  and updates the file list with only the files that
 *                  can fit into memory.
 *
 *  \param[in/out]  file_list
 *
 *  \return         Returns the status of the request as MHSI_INT_STATUS.
 *                  Possible values are:
 *                      MHSI_INT_STATUS_OK      - Request executed successfully.
 *                      MHSI_INT_STATUS_NOT_OK  - Unknown error occurred.
 *                      MHSI_INT_STATUS_COULD_NOT_STORE_BASIC_FILES - Memory is
 *                              not availble to store the essesntial files even.
 *                      MHSI_CC_INT_FILE_TYPE_NOT_SUPPORTED -
 *                                                     file type is not suported
 *
 *  \pre          : File list should be acquired by Content Controller
 *
 *  \post         : File list will be updated bsed on the memory available
 *
 ******************************************************************************/
MHSI_INT_STATUS MHSI_CC_DecideDepth(MHSI_LIST_INFO* file_list_info)
{
    MHSI_CC_FL_FILE_INFO*       temp_file_node = (void *)(file_list_info->mhsi_file_list.head);
    MHSI_CFG_ALL_INFO           *cfg_info;
    MHSI_INT_STATUS             return_status = MHSI_INT_STATUS_OK;
    uint32_t                    total_memory_size = 0U;
    uint32_t                    reserved_search_result_memory = 0U;
    uint32_t                    used_memory = 0U;
    uint32_t                    free_memory = 0U;
    bool                        flag = false;
    MHSI_CONFIG_STORAGE_INFO    storage_info;

    MHSI_DECLARE_FUNCTION("MHSI_CC_DecideDepth");
    MHSI_LOG_FN_ENTRY();

    MHSI_CFG_RetrieveAllInfo(&cfg_info);

    MHSI_CC_PrintStorageInfo(&cfg_info->storage);


    /* Retrieve storage info for RAM BY default here as common and check for the
       rest in its own function: Because we will be reserving all the memories in
       RAM only */

    (void)MHSI_CFG_RetrieveScheduleStorageInfo(MHSI_CFG_STORAGE_INFO_INDX_RAM, &storage_info);

    (void)MHSI_CC_FM_GetFileSystemStatistics(
                                       MHSI_CFG_STORAGE_INFO_INDX_RAM,
                                       storage_info.file_system,
                                       &total_memory_size,
                                       &used_memory,
                                       &free_memory);

    MHSI_LOG_INFO1(("Cfg Mem %u FS Mem %u keep_decom %u used %u free %u",
                     storage_info.size,
                     total_memory_size,
                     cfg_info->keep_always_decompressed,
                     used_memory,
                     free_memory));
    do
    {
        if(temp_file_node == NULL)
        {
            MHSI_LOG_ERROR(("temp_file_node is NULL"));
            return_status = MHSI_INT_STATUS_INVALID_PARAMETER;
            break;
        }
        else
        {
            while(temp_file_node != NULL)
            {
                temp_file_node->storage_file_system = storage_info.file_system;
                temp_file_node->storage_partition_indx = MHSI_CFG_STORAGE_INFO_INDX_RAM ;
                temp_file_node->storage_partition_type = storage_info.partition_type;
                temp_file_node                      = temp_file_node->next;
            }
        }

        if(storage_info.size < total_memory_size)
        {
            total_memory_size = storage_info.size;
        }
        /*
         * Search memory for temp db should be considered as the number of
         * search results dos not directly reflecting in db size
         */
        reserved_search_result_memory = cfg_info->search_temp_db_size;
        /*
         * The Total memory size is considered after subtracting all the
         * reserved memories required.
         * Memory should be reserved for search results, Dir db Size
         */
         if(total_memory_size < (reserved_search_result_memory + MHSI_CC_DIRDB_RESERVED_MEMORY_SIZE))
         {
            MHSI_LOG_ERROR(("total_memory_size < (reserved_search_result_memory + MHSI_CC_DIRDB_RESERVED_MEMORY_SIZE) (%d < %d)",
                            total_memory_size,
                            (reserved_search_result_memory + MHSI_CC_DIRDB_RESERVED_MEMORY_SIZE)));
            return_status = MHSI_INT_STATUS_BASIC_MEMORY_UNAVAILABLE;
         }
         else
         {
            total_memory_size -= (reserved_search_result_memory +
                                  MHSI_CC_DIRDB_RESERVED_MEMORY_SIZE);
            if(cfg_info->storage.num_info > 1U)
            {
                if(cfg_info->is_multiple_memory)
                {
                    MHSI_LOG_INFO1(("Executing Config A Plus Multiple Partitions"));
                    return_status = MHSI_CC_DecideDepthForConfigAPlusMultiplePartitions(
                                                                file_list_info,
                                                                &cfg_info->storage,
                                                                total_memory_size);
                }
                else
                {
                    MHSI_LOG_ERROR(("MHSI is configured for multiple partitions but is not memory rich"));
                    return_status = MHSI_INT_STATUS_NOT_OK;
                }
            }
            else
            {
                /*!
                 * If the Config says that keep all files decompressed always, then
                 * we should just go on add files and decide how many files can be
                 * stored in the memory available.
                 */
                if(cfg_info->keep_always_decompressed)
                {
                    MHSI_LOG_INFO1(("Executing Config A"));
                    /* Config A: */
                    /*!
                     * Reserved Memory is not required for Config A as we keep all the
                     * Files Decompressed
                     */
                    return_status = MHSI_CC_DecideDepthForConfigA(file_list_info,
                                                                  total_memory_size);
                }
                else
                {
                    MHSI_LOG_INFO1(("Executing Config B"));
                    /* Config B: */
                    return_status = MHSI_CC_DecideDepthForConfigB(file_list_info,
                                                                  total_memory_size);
                }
            }
         }
    }while(flag);

    MHSI_LOG_FN_EXIT(return_status);
    return (return_status);
}


/*******************************************************************************
 *  Function Name : MHSI_CC_DecideDepthForConfigA
 ******************************************************************************/
 /*!
 *  \brief          This Function takes the filelist decides how many files can
 *                  be stored in the memory and updates the file list with only
 *                  the files that can fit into memory.
 *
 *  \param[in/out]  file_list_info
 *  \param[in]      total_memory_size
 *
 *  \return         Returns the status of the request as MHSI_INT_STATUS.
 *                  Possible values are:
 *                      MHSI_INT_STATUS_OK      - Request executed successfully.
 *                      MHSI_INT_STATUS_NOT_OK  - Unknown error occurred.
 *                      MHSI_CC_INT_FILE_TYPE_NOT_SUPPORTED -
 *                                                     file type is not suported
 *
 *  \post         : File list will be updated based on the memory available
 *
 ******************************************************************************/
static MHSI_INT_STATUS MHSI_CC_DecideDepthForConfigA(MHSI_LIST_INFO* file_list_info,
                                                     uint32_t        total_memory_size)
{
    MHSI_CC_FL_FILE_INFO*       temp_file_node = (void *)(file_list_info->mhsi_file_list.head);
    MHSI_CC_FL_FILE_INFO*       current_segment_ptr = NULL;
    MHSI_INT_STATUS             status = MHSI_INT_STATUS_OK;
    MHSI_INT_STATUS             return_status = MHSI_INT_STATUS_OK;
    uint32_t                    mem_required = 0U;
    uint32_t                    segment_end_date_time = 0U;
    uint32_t                    additional_mem_available = 0U;
    uint32_t                    total_decompressed_db_size = 0U;
    uint32_t                    current_cmp_segment_size = 0U;
    uint32_t                    current_decmp_segment_size = 0U;
    uint32_t                    max_segment_size = 0U;
    MHSI_CONFIG_STORAGE_INFO    storage_info;

    MHSI_DECLARE_FUNCTION("MHSI_CC_DecideDepthForConfigA");
    MHSI_LOG_FN_ENTRY();

    while((temp_file_node != NULL) && (status == MHSI_INT_STATUS_OK))
    {
        MHSI_LOG_INFO3(("file_type 0x%X decompressed_size %u total_files_size %u",
                         temp_file_node->file_type,
                         temp_file_node->decompressed_size,
                         total_decompressed_db_size));

        switch(temp_file_node->file_type)
        {
            case MHSI_INT_FILE_TYPE_EVENT_BINXML:
            case MHSI_INT_FILE_TYPE_GROUP_BINXML:
            case MHSI_INT_FILE_TYPE_CONTENT_EXTENSION_BINXML:
            case MHSI_INT_FILE_TYPE_STATIC_BINXML:
            case MHSI_INT_FILE_TYPE_CONTENT_BINXML:
            case MHSI_INT_FILE_TYPE_SERVICE_BINXML:
            case MHSI_INT_FILE_TYPE_SERVICE_GROUP_BINXML:
            case MHSI_INT_FILE_TYPE_SERVICE:
            case MHSI_INT_FILE_TYPE_GROUP:
            case MHSI_INT_FILE_TYPE_STRING_EXTENSION:
            case MHSI_INT_FILE_TYPE_STRINGS_STATIC:
            {
                current_segment_ptr = temp_file_node;
                current_cmp_segment_size = temp_file_node->compressed_size;
                current_decmp_segment_size = temp_file_node->decompressed_size;
                if(max_segment_size < current_cmp_segment_size)
                {
                    max_segment_size = current_cmp_segment_size;
                }
            }
            break;

            case MHSI_INT_FILE_TYPE_EVENT:
            case MHSI_INT_FILE_TYPE_STRING:
            case MHSI_INT_FILE_TYPE_RICH_META_DATA:
            case MHSI_INT_FILE_TYPE_RICH_META_DATA_STRING:
            {
                if(segment_end_date_time != temp_file_node->end_date_time)
                {
                    /* This is the First file in the segment */
                    current_cmp_segment_size = temp_file_node->compressed_size;
                    current_decmp_segment_size = temp_file_node->decompressed_size;
                    segment_end_date_time = temp_file_node->end_date_time;
                    current_segment_ptr   = temp_file_node;
                }
                else
                {
                    /* This is the Second file in the segment */
                    current_cmp_segment_size += temp_file_node->compressed_size;
                    current_decmp_segment_size += temp_file_node->decompressed_size;
                    if(max_segment_size < current_cmp_segment_size)
                    {
                        max_segment_size = current_cmp_segment_size;
                    }
                }
            }
            break;

            default:
            {
                MHSI_LOG_ERROR(("File type is currently not supported file_type 0x%X",
                                 temp_file_node->file_type));
                return_status = MHSI_CC_INT_FILE_TYPE_NOT_SUPPORTED;
            }
            break;
        }

        total_decompressed_db_size += temp_file_node->decompressed_size;
        MHSI_SET_STATUS(temp_file_node->file_decmp_strategy,
                                      MHSI_CC_FILE_DECOMPRESSION_INFO_KEEP_ALWAYS_DECOMPRESSED);

        MHSI_LOG_INFO2(("total_memory_size %u total_decompressed_db_size %u max_segment_size %u",
                         total_memory_size,
                         total_decompressed_db_size,
                         max_segment_size
                         ));
        /*!
         * If the Total Decompressed File size & max compressed segment
         * size which is reserved for updates is greather than the total
         * FS memory, then delete the nodes starting from the current
         * segment as we could not store from then onwards.
         */
        if(total_memory_size <
                    (total_decompressed_db_size + max_segment_size))
        {
            mem_required = total_decompressed_db_size - current_decmp_segment_size;
            additional_mem_available = total_memory_size - mem_required;
            status = MHSI_CC_DD_DELETE_FILES_FROM_THIS_SEGMENT;
            MHSI_LOG_WARN(("Delete Some Files as Memory is not enough "
                            "to keep all files Decompressed"));
            break;
        }

        /*!
         * The below are the final values will be used by Collection further
         */
        mem_required             = total_decompressed_db_size;
        additional_mem_available = total_memory_size - total_decompressed_db_size;

        temp_file_node->storage_partition_indx = 0U;
        temp_file_node->temp_storage_partition_indx = 0U;

        if(MHSI_INT_STATUS_OK != MHSI_CFG_RetrieveScheduleStorageInfo(0U,
                                                                      &storage_info))
        {
            MHSI_LOG_ERROR(("MHSI_CFG_RetrieveScheduleStorageInfo failed for index 0"));
        }
        else
        {
            temp_file_node->storage_file_system = storage_info.file_system;
            temp_file_node->storage_partition_type = storage_info.partition_type;

        }
        temp_file_node           = temp_file_node->next;
    }

    /* Removing the nodes from the current segment whic can not fit in memory */
    if(status == MHSI_CC_DD_DELETE_FILES_FROM_THIS_SEGMENT)
    {
        MHSI_LOG_MIL(("## NOTICE ## About to decrease schedule depth due to insufficient memory, total_mem: %u, total_decomp_db_size:%u, max_segment_size:%u",
                         total_memory_size,
                         total_decompressed_db_size,
                         max_segment_size));
        if(NULL != current_segment_ptr)
        {
            MHSI_LOG_INFO1(("\n Delete %s\n", current_segment_ptr->filename));
        }
        return_status = MHSI_CC_DeleteFiles(
                                                        file_list_info,
                                                        current_segment_ptr);
    }

    /* DD should update these variables to be used further */
    /*
     * file_storage_memory_allocated - Memory allocated for storing files. This
     *      includes the decompressed size of files, not the max segment size
     *      reserved to decompress.
     * reserved_memory - Memory that should be reserved if we are decompressing
     *      files at run time.
     * additional_memory - Memory that is left after storing all the files
     */
    file_list_info->partitions_list.partition_mem_info[0].file_storage_memory_allocated    = mem_required;
    file_list_info->partitions_list.partition_mem_info[0].reserved_memory        = 0U;
    file_list_info->partitions_list.partition_mem_info[0].additional_memory      = additional_mem_available;
    /* do not need to update max compressed size in case of CFG A as its by
     * default zero and we dont need to lock that memory in case of CFG A as CC
     * will not use that memory to decompress the files */
    file_list_info->keep_databases_decompressed = true;

    MHSI_LOG_INFO1(("\n total_memory_size %u file_storage_memory_allocated %u reserved_memory %u additional_memory %u\n",
            total_memory_size,
            mem_required,
            0,
            additional_mem_available));

    MHSI_LOG_INFO1(("total_memory_size %u file_storage_memory_allocated %u additional_memory %u",
                    total_memory_size,
                    mem_required,
                    additional_mem_available));

    MHSI_LOG_FN_EXIT(return_status);
    return (return_status);
}


/*******************************************************************************
 *  Function Name : MHSI_CC_DecideDepthForConfigB
 ******************************************************************************/
 /*!
 *  \brief          This Function takes the filelist decides how many files can
 *                  be stored in the memory and updates the file list with only
 *                  the files that can fit into memory.
 *
 *  \param[in/out]  file_list_info
 *  \param[in]      total_memory_size
 *
 *  \return         Returns the status of the request as MHSI_INT_STATUS.
 *                  Possible values are:
 *                      MHSI_INT_STATUS_OK      - Request executed successfully.
 *                      MHSI_INT_STATUS_NOT_OK  - Unknown error occurred.
 *                      MHSI_CC_INT_FILE_TYPE_NOT_SUPPORTED -
 *                                                     file type is not suported
 *
 *  \post         : File list will be updated based on the memory available
 *
 ******************************************************************************/
static MHSI_INT_STATUS MHSI_CC_DecideDepthForConfigB(MHSI_LIST_INFO* file_list_info,
                                                     uint32_t        total_memory_size)
{
    MHSI_CC_FL_FILE_INFO*       temp_file_node = (void *)(file_list_info->mhsi_file_list.head);
    MHSI_CC_FL_FILE_INFO*       current_segment_ptr = NULL;
    MHSI_INT_STATUS             status = MHSI_INT_STATUS_OK;
    MHSI_INT_STATUS             return_status = MHSI_INT_STATUS_OK;
    uint32_t                    first_max_evt_db_size = 0U;
    uint32_t                    second_max_evt_db_size = 0U;
    uint32_t                    max_ext_evt_db_decomp_size = 0U;
    uint32_t                    mem_required = 0U;
    uint32_t                    segment_end_date_time = 0U;
    uint32_t                    reserved_memory = 0U;
    uint32_t                    additional_mem_available = 0U;
    uint32_t                    total_decompressed_db_size = 0U;
    uint32_t                    total_db_size = 0U;
    uint32_t                    current_segment_db_size = 0U;
    uint32_t                    max_segment_size = 0U;
    uint32_t                    current_cmp_segment_size = 0U;
    uint32_t                    current_segment_evt_db_size = 0U;
    uint32_t                    removed_evt_db_size = 0U;
    bool                        try_for_decompressing_files = false;

    MHSI_DECLARE_FUNCTION("MHSI_CC_DecideDepthForConfigB");
    MHSI_LOG_FN_ENTRY();

    while(temp_file_node != NULL)
    {
        MHSI_LOG_INFO3(("File Type 0x%X\n", temp_file_node->file_type));
        switch(temp_file_node->file_type)
        {
            case MHSI_INT_FILE_TYPE_SERVICE:
            case MHSI_INT_FILE_TYPE_EVENT_BINXML:
            case MHSI_INT_FILE_TYPE_GROUP_BINXML:
            case MHSI_INT_FILE_TYPE_CONTENT_EXTENSION_BINXML:
            case MHSI_INT_FILE_TYPE_STATIC_BINXML:
            case MHSI_INT_FILE_TYPE_CONTENT_BINXML:
            case MHSI_INT_FILE_TYPE_SERVICE_BINXML:
            case MHSI_INT_FILE_TYPE_SERVICE_GROUP_BINXML:
            case MHSI_INT_FILE_TYPE_GROUP:
            case MHSI_INT_FILE_TYPE_STRINGS_STATIC:
            {
                current_segment_ptr = temp_file_node;
                total_db_size += temp_file_node->decompressed_size;
                current_segment_db_size = temp_file_node->decompressed_size;
                current_cmp_segment_size = temp_file_node->compressed_size;
                if(max_segment_size < current_cmp_segment_size)
                {
                    max_segment_size = current_cmp_segment_size;
                }
                MHSI_SET_STATUS(temp_file_node->file_decmp_strategy,
                                  MHSI_CC_FILE_DECOMPRESSION_INFO_KEEP_ALWAYS_DECOMPRESSED);
            }
            break;

            case MHSI_INT_FILE_TYPE_EVENT:
            case MHSI_INT_FILE_TYPE_STRING:
            {
                if(segment_end_date_time != temp_file_node->end_date_time)
                {
                    /* This is the First file in the segment */
                    segment_end_date_time       = temp_file_node->end_date_time;
                    current_cmp_segment_size    = temp_file_node->compressed_size;
                    current_segment_ptr         = temp_file_node;
                    current_segment_db_size     = 0U;
                    current_segment_evt_db_size = 0U;
                    removed_evt_db_size         = 0U;
                }
                else
                {
                    /* This is the Second file in the segment */
                    current_cmp_segment_size += temp_file_node->compressed_size;
                    if(max_segment_size < current_cmp_segment_size)
                    {
                        max_segment_size = current_cmp_segment_size;
                    }
                }
                if(temp_file_node->file_type == MHSI_INT_FILE_TYPE_STRING)
                {
                    total_db_size           += temp_file_node->decompressed_size;
                    current_segment_db_size += temp_file_node->decompressed_size;
                    MHSI_SET_STATUS(temp_file_node->file_decmp_strategy,
                                    MHSI_CC_FILE_DECOMPRESSION_INFO_KEEP_ALWAYS_DECOMPRESSED);
                }
                else
                {
                    total_db_size           += temp_file_node->compressed_size;
                    current_segment_db_size += temp_file_node->compressed_size;
                    current_segment_evt_db_size = temp_file_node->decompressed_size;
                    if(first_max_evt_db_size < temp_file_node->decompressed_size)
                    {
                        second_max_evt_db_size = first_max_evt_db_size;
                        first_max_evt_db_size  = temp_file_node->decompressed_size;
                        removed_evt_db_size    = second_max_evt_db_size;
                    }
                    else if(second_max_evt_db_size < temp_file_node->decompressed_size)
                    {
                        second_max_evt_db_size = temp_file_node->decompressed_size;
                        removed_evt_db_size    = second_max_evt_db_size;
                    }
                    else
                    {
                        /*to avoid misra warning*/
                    }
                }
            }
            break;

            case MHSI_INT_FILE_TYPE_STRING_EXTENSION:
            {
                /* This has to be enhanced when the requirement comes */
                total_db_size += temp_file_node->compressed_size;
                if(max_ext_evt_db_decomp_size < temp_file_node->decompressed_size)
                {
                    max_ext_evt_db_decomp_size = temp_file_node->decompressed_size;
                }
                current_segment_ptr = temp_file_node;
            }
            break;

            case MHSI_INT_FILE_TYPE_RICH_META_DATA_STRING:
            {
                total_db_size           += temp_file_node->decompressed_size;
                current_segment_db_size = temp_file_node->decompressed_size;
                current_cmp_segment_size = temp_file_node->compressed_size;

                MHSI_SET_STATUS(temp_file_node->file_decmp_strategy,
                                MHSI_CC_FILE_DECOMPRESSION_INFO_KEEP_ALWAYS_DECOMPRESSED);

                if(max_ext_evt_db_decomp_size < temp_file_node->decompressed_size)
                {
                    max_ext_evt_db_decomp_size = temp_file_node->decompressed_size;
                }
                current_segment_ptr = temp_file_node;
            }
            break;

            default:
            {
                MHSI_LOG_ERROR(("File type is currently not supported file_type 0x%X",
                                 temp_file_node->file_type));
            }
            break;
        }

        MHSI_LOG_INFO3(("total_decompressed_db_size %u",
                        total_decompressed_db_size));
        MHSI_LOG_INFO3(("Total_mem %u total_db %u first %u second %u max_segment_size %u",
                        total_memory_size,
                        total_db_size,
                        first_max_evt_db_size,
                        second_max_evt_db_size,
                        max_segment_size));

        /* This holds decompressed file sizes of all files */
        total_decompressed_db_size += temp_file_node->decompressed_size;
        if(total_memory_size < (total_db_size +
                                    first_max_evt_db_size +
                                    second_max_evt_db_size +
                                    max_ext_evt_db_decomp_size +
                                    max_segment_size))
        {
            MHSI_LOG_INFO3(("Could not store all files. So should Delete Files "
                             "or Need to check whether to decompress and keep it"));

            /* The below logic is to remove the newly added evt db size which is not required for calculation */
            if(current_segment_evt_db_size == first_max_evt_db_size)
            {
                first_max_evt_db_size = second_max_evt_db_size;
                second_max_evt_db_size = removed_evt_db_size;
            }
            else if(current_segment_evt_db_size == second_max_evt_db_size)
            {
                second_max_evt_db_size = removed_evt_db_size;
            }
            else
            {
                /* Misra */
            }

            reserved_memory          = first_max_evt_db_size +
                                       second_max_evt_db_size +
                                       max_ext_evt_db_decomp_size;
            /* This adds memory required for keeping compressed & decompressed files */
            mem_required             = total_db_size - current_segment_db_size;
            additional_mem_available = total_memory_size - (mem_required + reserved_memory);

            if(total_memory_size >= (total_decompressed_db_size + max_segment_size))
            {
                MHSI_LOG_INFO3(("Can Decompress Some more\n"));
                /*
                 * If this is successfull, then DD has to check for adding
                 * some more decompressed files & no more reserved memories
                 * required.
                 */
                try_for_decompressing_files = true;
            }
            else
            {
                MHSI_LOG_INFO3(("Should delete some files "));
                /*
                 * We dont have enough space to fit all the files with
                 * reserved and also we could not even decompress and fit.
                 * So, start deleting files from this segment.
                 */
                status = MHSI_CC_DD_DELETE_FILES_FROM_THIS_SEGMENT;
            }
            break;
        }
        else
        {
            /*
             * We have enough memory
             */
            MHSI_LOG_INFO3(("total_memory_size %u mem_required %u\n",
                             total_memory_size,
                             mem_required));
        }
        /*
         * Do the below operations only after checking for the condition
         * So that we get exact values when we exit the loop.
         */
        mem_required             = total_db_size;
        reserved_memory          = first_max_evt_db_size +
                                   second_max_evt_db_size +
                                   max_ext_evt_db_decomp_size;
        /*
         * The memory left from mem_required and reserved memory will be the
         * total additional memory available
         */
        additional_mem_available = total_memory_size - (mem_required + reserved_memory);
        temp_file_node           = temp_file_node->next;
    }

    MHSI_LOG_INFO3(("Try For Decompress %s", (try_for_decompressing_files)?"TRUE":"FALSE"));
    if(try_for_decompressing_files)
    {
        MHSI_LOG_INFO1(("\n Going To CFG A\n"));
        status = MHSI_CC_DecideDepthForConfigA(file_list_info,
                                               total_memory_size);
    }
    else
    {
        /* Removing the nodes from the current segment whic can not fit in memory */
        if(status == MHSI_CC_DD_DELETE_FILES_FROM_THIS_SEGMENT)
        {
            MHSI_LOG_MIL(("## NOTICE ## About to decrease schedule depth due to insufficient memory, total_mem: %u, total_decomp_db_size:%u, max_segment_size:%u",
                         total_memory_size,
                         total_decompressed_db_size,
                         max_segment_size));
            if(NULL != current_segment_ptr)
            {
                MHSI_LOG_INFO1(("\n Delete %s\n", current_segment_ptr->filename));
            }
            return_status = MHSI_CC_DeleteFiles(
                                                file_list_info,
                                                current_segment_ptr);
        }
        else
        {
            MHSI_LOG_INFO1(("\n Keeping all the segments\n"));
        }
        MHSI_LOG_INFO1(("\n total_memory_size %u file_storage_memory_allocated %u reserved_memory %u additional_memory %u\n",
                total_memory_size,
                mem_required,
                reserved_memory,
                additional_mem_available));

        /* DD should update these variables to be used further */
        file_list_info->partitions_list.partition_mem_info[0].file_storage_memory_allocated    = mem_required;
        file_list_info->partitions_list.partition_mem_info[0].reserved_memory        = reserved_memory;
        file_list_info->partitions_list.partition_mem_info[0].additional_memory      = additional_mem_available;
        file_list_info->partitions_list.partition_mem_info[0].max_cmp_segment_size   = max_segment_size;
        file_list_info->keep_databases_decompressed = false;
    }

    MHSI_LOG_INFO1(("total_memory %u file_storage_allocated %u reserved_memory %u additional_memory %u max_cmp %u",
                    total_memory_size,
                    file_list_info->partitions_list.partition_mem_info[0].file_storage_memory_allocated,
                    file_list_info->partitions_list.partition_mem_info[0].reserved_memory,
                    file_list_info->partitions_list.partition_mem_info[0].additional_memory,
                    file_list_info->partitions_list.partition_mem_info[0].max_cmp_segment_size));
#ifdef FEATURE_MHSI_DIAGNOSTICS_INFO
    g_MHSI_memory_diagnostics.total_memory_size = total_memory_size;
    g_MHSI_memory_diagnostics.partion_info.file_storage_memory_allocated = file_list_info->partitions_list.partition_mem_info[0].file_storage_memory_allocated;
    g_MHSI_memory_diagnostics.partion_info.reserved_memory = file_list_info->partitions_list.partition_mem_info[0].reserved_memory;
    g_MHSI_memory_diagnostics.partion_info.additional_memory = file_list_info->partitions_list.partition_mem_info[0].additional_memory;
    g_MHSI_memory_diagnostics.partion_info.max_cmp_segment_size = file_list_info->partitions_list.partition_mem_info[0].max_cmp_segment_size;
#endif

    MHSI_LOG_FN_EXIT(return_status);
    return (return_status);
}

#ifdef FEATURE_MHSI_DIAGNOSTICS_INFO
/*******************************************************************************
 *  Function Name : MHSI_CC_GetMemoryDiagnosticsBuffer
 ******************************************************************************/
 /*!
 *  \brief          This Function serialize and gives the memory diagnostics.
 *  \param[out]     mem_diag_buffer
 *
 *  \return         Returns the status of the request as MHSI_INT_STATUS.
 *                  Possible values are:
 *                      MHSI_INT_STATUS_OK      - Request executed successfully.
 *                      MHSI_INT_STATUS_NOT_OK  - Unknown error occurred.
 *
 ******************************************************************************/

MHSI_INT_STATUS MHSI_CC_GetMemoryDiagnosticsBuffer(UBYTE* mem_diag_buffer)
{

    MHSI_INT_STATUS             return_status = MHSI_INT_STATUS_NOT_OK;


    MHSI_DECLARE_FUNCTION("MHSI_CC_GetMemoryDiagnosticsBuffer");
    MHSI_LOG_FN_ENTRY();


    if(mem_diag_buffer != NULL){

        snprintf((char*) mem_diag_buffer,MHSI_CC_MEMORY_DIAG_BUFFER,"tot_mem %u KB file_storage_alloc %uKB res_mem %uKB \n add_memory %uKB max_cmp %uKB",\
                        g_MHSI_memory_diagnostics.total_memory_size/1024,\
                        g_MHSI_memory_diagnostics.partion_info.file_storage_memory_allocated/1024,\
                        g_MHSI_memory_diagnostics.partion_info.reserved_memory/1024,\
                        g_MHSI_memory_diagnostics.partion_info.additional_memory/1024,\
                        g_MHSI_memory_diagnostics.partion_info.max_cmp_segment_size/1024);

        return_status = MHSI_INT_STATUS_OK;
    }
    return return_status;
}
#endif

/*******************************************************************************
 *  Function Name : MHSI_CC_DecideDepthForConfigAPlusMultiplePartitions
 ******************************************************************************/
 /*!
 *  \brief          This Function takes the file list, decides how many files can
 *                  be stored in each partition, and updates the file list with only
 *                  the files that can fit into the available space.
 *
 *                  The reserved memory calculation is same for all partitions.
 *                  Reserved Memory = (max_compressed_file_size * 2) +
 *                                    (max_decompressed_file_size * 2);
 *
 *  \param[in/out]  file_list_info - List of files to be stored.
 *  \param[in]      storage_partitions - Information about the storage partitions to use
 *  \param[in]      first_partition_size - The size of the first partition.
 *                    This parameter overrides the value in the storage_info structure
 *                    to allow extra memory to be reserved in the first partition.
 *
 *  \return         Returns the status of the request as MHSI_INT_STATUS.
 *                  Possible values are:
 *                      MHSI_INT_STATUS_OK      - Request executed successfully.
 *                      MHSI_INT_STATUS_NOT_OK  - Unknown error occurred.
 *                      MHSI_CC_INT_FILE_TYPE_NOT_SUPPORTED -
 *                                                     file type is not suported
 *                      MHSI_INT_STATUS_BASIC_MEMORY_UNAVAILABLE -
 *                        Memory is not available for at least one segment in the
 *                        first partition.
 *
 *  \post           File list will be updated based on the space available.
 *
 ******************************************************************************/
static MHSI_INT_STATUS MHSI_CC_DecideDepthForConfigAPlusMultiplePartitions(
                                             MHSI_LIST_INFO*            file_list_info,
                                             const MHSI_CONFIG_STORAGE* storage_partitions,
                                             uint32_t                   first_partition_size)
{
    MHSI_CC_FL_FILE_INFO*       temp_file_node = (void *)(file_list_info->mhsi_file_list.head);
    MHSI_CC_FL_FILE_INFO*       prev_file_ptr = NULL;
    MHSI_CC_FL_FILE_INFO*       current_file_ptr = NULL;
    MHSI_CC_FL_FILE_INFO*       current_segment_ptr = NULL;
    const MHSI_CONFIG_STORAGE_INFO* storage_info;
    MHSI_INT_STATUS             status = MHSI_INT_STATUS_OK;
    MHSI_INT_STATUS             return_status = MHSI_INT_STATUS_OK;
    uint32_t                    mem_required = 0U;
    uint32_t                    segment_end_date_time = 0U;
    uint32_t                    additional_mem_available = 0U;
    uint32_t                    total_decompressed_db_size = 0U;
    uint32_t                    max_cmp_file_size = 0U;
    uint32_t                    max_dcmp_file_size = 0U;
    uint32_t                    current_dcmp_segment_size = 0U;
    uint8_t                     event_segment_cnt = 0U;
    uint32_t                    partition_indx = 0U;
    uint32_t                    total_memory_size = 0U;

    MHSI_DECLARE_FUNCTION("MHSI_CC_DecideDepthForConfigAPlusMultiplePartitions");
    MHSI_LOG_FN_ENTRY();

    for (partition_indx = 0u; partition_indx < storage_partitions->num_info; partition_indx++)
    {
        /* Initialise running totals for the current partition */
        event_segment_cnt = 0U;
        mem_required = 0U;
        segment_end_date_time = 0U;
        total_decompressed_db_size = 0U;
        storage_info = &storage_partitions->info[partition_indx];
        total_memory_size = (partition_indx == 0u) ? first_partition_size : storage_info->size;
        additional_mem_available = total_memory_size;

        if (temp_file_node != NULL)
        {
            MHSI_LOG_INFO1(("Assigning databases to partition %u (type %d)",
                            partition_indx, storage_info->partition_type));
        }

        while((temp_file_node != NULL) && (status == MHSI_INT_STATUS_OK))
        {
            MHSI_LOG_INFO3(("file_type 0x%X decompressed_size %u total_files_size %u",
                             temp_file_node->file_type,
                             temp_file_node->decompressed_size,
                             total_decompressed_db_size));

            switch(temp_file_node->file_type)
            {
                case MHSI_INT_FILE_TYPE_EVENT_BINXML:
                case MHSI_INT_FILE_TYPE_GROUP_BINXML:
                case MHSI_INT_FILE_TYPE_CONTENT_EXTENSION_BINXML:
                case MHSI_INT_FILE_TYPE_STATIC_BINXML:
                case MHSI_INT_FILE_TYPE_CONTENT_BINXML:
                case MHSI_INT_FILE_TYPE_SERVICE_BINXML:
                case MHSI_INT_FILE_TYPE_SERVICE_GROUP_BINXML:
                case MHSI_INT_FILE_TYPE_SERVICE:
                case MHSI_INT_FILE_TYPE_GROUP:
                case MHSI_INT_FILE_TYPE_STRING_EXTENSION:
                case MHSI_INT_FILE_TYPE_RICH_META_DATA_STRING:
                case MHSI_INT_FILE_TYPE_STRINGS_STATIC:
                {
                    current_segment_ptr = temp_file_node;
                    current_dcmp_segment_size = temp_file_node->decompressed_size;
                }
                break;

                case MHSI_INT_FILE_TYPE_EVENT:
                case MHSI_INT_FILE_TYPE_STRING:
                {
                    if(segment_end_date_time != temp_file_node->end_date_time)
                    {
                        MHSI_LOG_INFO2(("New segment"));
                        /* This is the First file in the segment */
                        event_segment_cnt++;
                        current_dcmp_segment_size = temp_file_node->decompressed_size;
                        segment_end_date_time = temp_file_node->end_date_time;
                        current_segment_ptr   = temp_file_node;
                    }
                    else
                    {
                        /* This is the Second file in the segment */
                        current_dcmp_segment_size += temp_file_node->decompressed_size;
                    }
                }
                break;

                default:
                {
                    MHSI_LOG_ERROR(("File type is currently not supported file_type 0x%X",
                                     temp_file_node->file_type));
                    return_status = MHSI_CC_INT_FILE_TYPE_NOT_SUPPORTED;
                }
                break;
            }

            if(max_cmp_file_size < temp_file_node->compressed_size)
            {
                max_cmp_file_size = temp_file_node->compressed_size;
            }
            if(max_dcmp_file_size < temp_file_node->decompressed_size)
            {
                max_dcmp_file_size = temp_file_node->decompressed_size;
            }

            total_decompressed_db_size += temp_file_node->decompressed_size;

            MHSI_LOG_INFO2(("total_memory_size %u total_decompressed_db_size %u",
                             total_memory_size,
                             total_decompressed_db_size                             ));
            MHSI_LOG_INFO2(("event_segment_cnt %u max_num_segments %u",
                            event_segment_cnt, storage_info->max_num_segments));

            /*!
             * If the Total Decompressed File size is greater than the total
             * FS memory, then delete the nodes starting from the current
             * segment as we could not store from then onwards.
             */

            /*
             * For projects which have more than one partition, ignore the reserved memory.
             * MHSI should be able to fit schedule in whatever memory is provided,
             * even if it means deleting files from the end (including first segment in RAM).
             * Failure occurs only in case memory is not enough to store at least one segment.
             */
            if((total_memory_size < total_decompressed_db_size) ||
               (event_segment_cnt > storage_info->max_num_segments))
            {
                mem_required = total_decompressed_db_size - current_dcmp_segment_size;
                additional_mem_available = total_memory_size - mem_required;
                /*
                 * For the first partition, if the memory is not enough for a segment only the
                 * error should be notified to client
                 * For the last partition, delete the files only when memory is not available:
                 * not expected to return OK
                 */

                if(((event_segment_cnt <= 1U) && (partition_indx == 0U)) ||
                   (partition_indx == (storage_partitions->num_info - 1U)))
                {
                    status = MHSI_CC_DD_DELETE_FILES_FROM_THIS_SEGMENT;
                    MHSI_LOG_WARN(("Delete remaining files from list as Memory is not enough"));
                }
                else
                {
                    status = MHSI_INT_STATUS_OK;
                }
                break;
            }
            else
            {
                temp_file_node->storage_partition_indx = partition_indx;
                temp_file_node->temp_storage_partition_indx = partition_indx;
                temp_file_node->storage_partition_type = storage_info->partition_type;
                temp_file_node->storage_file_system = storage_info->file_system;
            }

            /*!
             * The below are the final values will be used by Collection further
             */
            MHSI_SET_STATUS(temp_file_node->file_decmp_strategy,
                                          MHSI_CC_FILE_DECOMPRESSION_INFO_KEEP_ALWAYS_DECOMPRESSED);
            mem_required             = total_decompressed_db_size;
            additional_mem_available = total_memory_size - total_decompressed_db_size;

            current_file_ptr         = temp_file_node;
            temp_file_node           = temp_file_node->next;
            prev_file_ptr            = current_file_ptr;
            current_file_ptr         = temp_file_node;
        }

        /* Removing the nodes from the current segment which can not fit in memory */
        /* This can happen only atleast a segment does not fit in the first partition */
        if(status == MHSI_CC_DD_DELETE_FILES_FROM_THIS_SEGMENT)
        {
            /* dont get confused with below condition */
            /* if the event_segment_cnt is still 1 means we are not able to store atleast a segment */
            /* Never think of handling edge case as having only 1 DB in dir.db */
            /* Delete all the nodes if we could not fit at least a segment */

            if((event_segment_cnt <= 1U) && (partition_indx == 0U))
            {
                current_segment_ptr = (void *)(file_list_info->mhsi_file_list.head);
                MHSI_LOG_INFO1(("Deleting file %s\n", current_segment_ptr->filename));
            }
            return_status = MHSI_CC_DeleteFiles(
                                                file_list_info,
                                                current_segment_ptr);
            /* do not consider the return status of MHSI_CC_DeleteFiles() */
            /*
             * By this time the list is empty: Return to collection as memory is not
             * available at least for a segment to store in the first partition. So,
             * that MHSI could not proceed for collection
             * But, there is a case where MHSI will go to TOSS as Depth Decider
             * decides as memory is available to store update, but when update
             * comes it might be possible to fit in.
             * Ex: Current Dir.db sizes, cmp - 50 decmp - 100 and RAM size is 250
             * Reserved memory here is 150 for updates and 100 for current:
             * so we exactly fitted into memory now.
             * Update: cmp - 70 decmp - 90
             * So, reserved is 160 and for current decmp is 90. Here, DD passes
             * by saying as memory is available to store current update and for
             * future updates.
             * As it does not know the existing current has already occupied 100
             * and when collection acquires update it will not find memory to
             * move seamlessly as there is a memory mismatch [we have 150 in hand
             * but DD accepted 160 for future]. In this case collection has to
             * understand and go for deletion and replacement by locking which
             * may not be seamless movement.
             * This is The Edge Case Handling by Collection: which DD can not
             */
            if((event_segment_cnt <= 1U) && (partition_indx == 0U))
            {
                MHSI_LOG_ERROR(("Memory not enough to store basic files"));
                return_status = MHSI_INT_STATUS_BASIC_MEMORY_UNAVAILABLE;
                /* No more calculations */
                break;
            }
        }

        /* DD should update these variables to be used further */
        /*
         * file_storage_memory_allocated - Memory allocated for storing files. This
         *      includes the decompressed size of files, not the max segment size
         *      reserved to decompress.
         * reserved_memory - Memory that should be reserved if we are decompressing
         *      files at run time.
         * additional_memory - Memory that is left after storing all the files
         */
        file_list_info->partitions_list.partition_mem_info[partition_indx].file_storage_memory_allocated = mem_required;
        file_list_info->partitions_list.partition_mem_info[partition_indx].reserved_memory               = 0U;
        file_list_info->partitions_list.partition_mem_info[partition_indx].additional_memory             = additional_mem_available;

        /*
         * The below piece of code is to start the next partition's calculation
         * with the first file of a segment: It's possible that space calculations
         * might fail in the middle of a segment.
         */
        if((prev_file_ptr != NULL) && (current_file_ptr != NULL))
        {
            if(prev_file_ptr->start_date_time == current_file_ptr->start_date_time)
            {
                temp_file_node = prev_file_ptr;
            }
            else
            {
                temp_file_node = current_file_ptr;
            }
        }
        else
        {
            MHSI_LOG_INFO1(("Seems we have reached end of list Prev 0x%X Curr 0x%X",
                            prev_file_ptr,
                            current_file_ptr));
        }
    }

    /* do not need to update max compressed size in case of CFG A as its by
     * default zero and we dont need to lock that memory in case of CFG A as CC
     * will not use that memory to decompress the files */
    file_list_info->keep_databases_decompressed = true;

    MHSI_CC_Collection_MM_PrintListMemoryStatus(file_list_info);

    MHSI_LOG_FN_EXIT(return_status);
    return (return_status);
}


/*******************************************************************************
 *  Function Name : MHSI_CC_DeleteFiles
 ******************************************************************************/
 /*!
 *  \brief          This Function deletes the files not required starting from
 *                  the file node given.
 *
 *  \param[in/out]  file_list_info - file list which has all the list info
 *  \param[in]      current_segment_ptr - file node to start with
 *
 *  \return         Returns the status of the request as MHSI_INT_STATUS.
 *                  Possible values are:
 *                      MHSI_INT_STATUS_OK      - Request executed successfully.
 *                      MHSI_INT_STATUS_NOT_OK  - Unknown error occurred.
 *
 *  \post         : File list will be updated after deletion
 *
 ******************************************************************************/
static MHSI_INT_STATUS MHSI_CC_DeleteFiles(
                                      MHSI_LIST_INFO*       file_list_info,
                                      MHSI_CC_FL_FILE_INFO* current_segment_ptr)
{
    MHSI_LIST*            file_list = (MHSI_LIST*)&(file_list_info->mhsi_file_list);
    MHSI_CC_FL_FILE_INFO* temp_file_node;
    MHSI_INT_STATUS       return_status = MHSI_INT_STATUS_OK;

    MHSI_DECLARE_FUNCTION("MHSI_CC_DeleteFiles");
    MHSI_LOG_FN_ENTRY();

    current_segment_ptr = current_segment_ptr;

    while(current_segment_ptr != NULL)
    {
        MHSI_LOG_INFO1(("Removing node for File %s", current_segment_ptr->filename));
        temp_file_node = current_segment_ptr->next;
        return_status = file_list->RemoveGiven(file_list, (void*)current_segment_ptr);
        if(return_status == MHSI_INT_STATUS_OK)
        {
            (g_free_mhsi_file_collection_info.Push)
                        (&g_free_mhsi_file_collection_info, current_segment_ptr);
        }
        else
        {
            MHSI_LOG_ERROR(("RemoveGiven node failed 0x%X", return_status));
            return_status = MHSI_INT_STATUS_NOT_OK;
            break;
        }
        current_segment_ptr = temp_file_node;
    }

    MHSI_LOG_FN_EXIT(return_status);
    return (return_status);
}

