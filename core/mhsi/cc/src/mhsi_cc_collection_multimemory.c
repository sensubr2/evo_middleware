/*****************************************************************************
* Copyright (c) 2012  : NDS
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
*  Project Name        : MHSI
*  Task/Module Name    : MHSI Collection, Updates and Partitions Handler
*  File Name           : mhsi_cc_collection_multimemory.c
*  Author              : Shreyas R
*  Originated          : 13/03/2012
*
*  Description         : Handles the MHSI collection and updates - especially related
*                        to multiple partitions.
*
******************************************************************************/

/* ANSI Includes */
#include <string.h>
#include <stdbool.h>
#include <assert.h>

/* CMCF Includes */
#include "system_common.h"
#include "systemitc_common.h"
#include "systemutil_ctx.h"
#include "systemutil_thread.h"
#include "diag_log.h"
#include "systemstring.h"

/* API Includes */
#include "apimhsi.h"

/* Inter Module */
#include "mhsi_internal.h"
#include "mhsi_cfg.h"
#include "mhsi_cc_iftoqc.h"
#include "mhsi_cc_internal.h"

#include "mhsi_qc_iftocc.h"
#include "mhsi_cc_utility.h"
#include "mhsi_cc_collection.h"
#include "mhsi_cc_fmgr_if.h"
#include "mhsi_cc_file_loader.h"
#include "mhsi_cc_directory_db.h"
#include "mhsi_cc_depth_decider.h"
#include "mhsi_log.h"
#include "mhsi_cc_partition.h"
#include "mhsi_memman.h"
#if defined(ENABLE_IBSI_SUPPORT) && defined(ENABLE_REF_API_SUPPORT)
#include "ibsi.h"
#endif

/********************************************************************
*                     FILE PRIVATE FUNCTIONS
********************************************************************/

/******************************************************************************
 *  Function Name : MHSI_cc_collection_mm_FU_DecideOrUpdateFilesForCollection
 *****************************************************************************/
 /*!
 *  \brief         Decide the files to be collected in the updation list based on the
 *                 available memory.
 *                 This will be called only if there's not enough memory in the update partition.
 *
 *  \param[in]     updation_list - MHSI updation file list.
 *  \param[in]     partition_indx - the partition for which files have to be selected to acquire.
 *  \param[in]     move_files - if files have to be moved from temp partition to actual partition.
 *                              will be true only once updation files have been collected.
 *
 *  \return        Returns the status of the request as MHSI_INT_STATUS.
 *                 posssible values are
 *                 MHSI_INT_STATUS_OK - Min-depth files can be collected/moved decompressed.
 *                 MHSI_INT_STATUS_NOT_OK - Some of the min depth files couldn't be collected/moved
 *                                          in decompressed.
 *                 MHSI_INT_STATUS_BASIC_MEMORY_UNAVAILABLE - memory not available for basic files.
 *
 *****************************************************************************/
static MHSI_INT_STATUS MHSI_cc_collection_mm_FU_DecideOrUpdateFilesForCollection(
                                                const MHSI_LIST_INFO*   updation_list,
                                                uint32_t partition_indx,
                                                uint32_t available_memory,
                                                bool move_files)
{
    MHSI_CC_FL_FILE_INFO *file_node = NULL;
    MHSI_CC_FL_FILE_INFO *prev_file_node = NULL;
    MHSI_INT_STATUS status = MHSI_INT_STATUS_NOT_OK;
    uint32_t memory_required = 0U;
    uint32_t max_compressed_file_size = 0U;
    MHSI_CC_PARTITION_INFO partition_info;
    bool  mem_not_available = false;
    MHSI_CC_PARTITION_MEMORY_INFO *temp_mem_info;
    MHSI_CC_PARTITION_MEMORY_INFO *mem_info;

    MHSI_DECLARE_FUNCTION("MHSI_cc_collection_mm_FU_DecideOrUpdateFilesForCollection");
    MHSI_LOG_FN_ENTRY();

    (void)MHSI_CC_PARTITION_GetPartitionInfo(partition_indx,
                                             &partition_info);

    MHSI_LOG_INFO1(("Available memory = %d in partition %d for updates",available_memory,partition_indx));

    file_node = (void *)updation_list->mhsi_file_list.head;

    /* for files that belong to this partition, and are not collected. */
    while(NULL != file_node)
    {
        if((file_node != NULL) &&
           (file_node->storage_partition_indx == partition_indx) &&
           (( (move_files) && (file_node->file_strategy != MHSI_CC_FILE_STRATEGY_USE_CURRENT_LIST_FILE)) ||
            ( (!move_files) &&
              (file_node->file_strategy == MHSI_CC_FILE_STRATEGY_TO_BE_COLLECTED) &&
              (!MHSI_IS_STATUS_SET(file_node->file_collection_status,
                                   MHSI_CC_INT_FILE_COLLECTED))
             )
           )
          )
        {
            /*if they are a high priority file */
            if(file_node->file_priority > MHSI_INT_FILE_PRIORITY_LEVEL1_LOW)
            {
                max_compressed_file_size =
                (max_compressed_file_size > file_node->compressed_size)?max_compressed_file_size:file_node->compressed_size;

                /* check if you can store non segment or min depth segment files as decompressed. */
                if(file_node->file_priority >= MHSI_INT_FILE_PRIORITY_LEVEL1_MEDIUM)
                {
                    memory_required += file_node->decompressed_size;
                }
                else
                {
                    memory_required += file_node->compressed_size;
                }

                if(available_memory >= (memory_required + max_compressed_file_size))
                {
                    /* Go ahead You have memory to keep this file decompressed */
                    prev_file_node = file_node;
                    file_node->file_strategy = MHSI_CC_FILE_STRATEGY_COLLECT_NOW;
                    if(file_node->file_priority >= MHSI_INT_FILE_PRIORITY_LEVEL1_MEDIUM)
                    {
                        /* if its a segment file, compress it after collection */
                        if(!(MHSI_IS_STATUS_SET(file_node->file_decmp_strategy,
                                                MHSI_CC_FILE_DECOMPRESSION_INFO_TRANSMISSION_NOT_COMPRESSED)))
                        {
                            MHSI_SET_STATUS(file_node->file_decmp_strategy,
                                            MHSI_CC_FILE_DECOMPRESSION_INFO_DECOMPRESS_AFTER_COLLECTION);
                        }
                    }
                    /*
                     * Set temp storage type as the type decided by depth decider.
                     * Since this won't need moving.
                     * if we're trying to move files, this will be updated after the move.
                     */
                    if(false == move_files)
                    {
                        file_node->temp_storage_partition_type = partition_info.type;
                        file_node->temp_storage_partition_indx = partition_indx;
                    }
                    else
                    {
                        MHSI_SET_STATUS(file_node->file_decmp_strategy,
                                        MHSI_CC_FILE_DECOMPRESSION_INFO_MOVE_DECOMPRESSED);
                    }

                    MHSI_LOG_INFO3(("Node info : name %s, "
                            "partition_type %d, temp_partition_type %d, "
                            "partition_indx %d, temp_partition_indx %d, "
                            "strategy = %d, priority %d",
                            file_node->filename,
                            file_node->storage_partition_type,file_node->temp_storage_partition_type,
                            file_node->storage_partition_indx,file_node->temp_storage_partition_indx,
                            file_node->file_strategy, file_node->file_priority));

                }
                else
                {
                    mem_not_available = true;
                    if(file_node->file_priority >= MHSI_INT_FILE_PRIORITY_LEVEL1_MEDIUM)
                    {
                        MHSI_LOG_ERROR(("Memory not available for non-segment files for update in partition %d",partition_indx));
                    }

                    if(file_node->file_priority >= MHSI_INT_FILE_PRIORITY_LEVEL1_MEDIUM)
                    {
                        memory_required -= file_node->decompressed_size;
                    }
                    else
                    {
                         memory_required -= file_node->compressed_size;
                    }

                    /*
                     * one of the file in the same segment could not be acquired and
                     * decompressed before hand
                     */
                    if((prev_file_node != NULL) &&
                       (prev_file_node->end_date_time == file_node->end_date_time))
                    {
                        prev_file_node->file_strategy = MHSI_CC_FILE_STRATEGY_COLLECT_AFTER_UPDATION;
                    }
                    break;
                }
            }
            else
            {
                status = MHSI_INT_STATUS_OK;
                file_node->file_strategy = MHSI_CC_FILE_STRATEGY_COLLECT_AFTER_UPDATION;
            }
        }
        file_node = file_node->next;
    }

    /* if all the files belonging to the partition could be set to COLLECT_NOW,
       proceed with collecting updation files. */
    if(false == mem_not_available)
    {
        MHSI_LOG_INFO1(("All files belonging to partition %d can be collected", partition_indx));
        status = MHSI_INT_STATUS_OK;


    }

    /* At this point all the min depth files that could be kept decompressed in the partition as decided by depth decider,
       i.e the files actual destination, will have been selected */
    /*  Now enough of the files are set with collect now... now set
     * to replace list */


    file_node = (void *)updation_list->mhsi_file_list.head;

    if(MHSI_INT_STATUS_OK != status)
    {
        /* if atleast one of the medium priority segment files couldn't be kept decompressed in its actual destination(partition),
           try and acquire all compressed versions if possible. */

        memory_required = 0U;

        while((file_node != NULL) &&
              (file_node->storage_partition_indx == partition_indx) &&
              (((move_files) && (file_node->file_strategy != MHSI_CC_FILE_STRATEGY_USE_CURRENT_LIST_FILE)) ||
               ((!move_files) && (!MHSI_IS_STATUS_SET(file_node->file_collection_status,
                                   MHSI_CC_INT_FILE_COLLECTED))
                )
               )
              )
        {
            if(file_node->file_priority >= MHSI_INT_FILE_PRIORITY_LEVEL1_LOW)
            {
                max_compressed_file_size =
                (max_compressed_file_size > file_node->compressed_size)?max_compressed_file_size:file_node->compressed_size;

                memory_required += file_node->compressed_size;

                if(available_memory >= (memory_required + max_compressed_file_size))
                {
                    file_node->file_strategy = MHSI_CC_FILE_STRATEGY_COLLECT_NOW;

                    /* set the decompression status */
                    MHSI_SET_STATUS(file_node->file_decmp_strategy,
                                    MHSI_CC_FILE_DECOMPRESSION_INFO_DECOMPRESS_AFTER_COLLECTION);

                    /* if we're trying to move files, this wil be updated after the move.
                    */
                    if(false == move_files)
                    {
                        file_node->temp_storage_partition_type = partition_info.type;
                        file_node->temp_storage_partition_indx = partition_indx;
                    }
                    else
                    {
                        MHSI_SET_STATUS(file_node->file_decmp_strategy,
                                        MHSI_CC_FILE_DECOMPRESSION_INFO_MOVE_COMPRESSED);
                    }
                }
                else
                {
                    file_node->file_strategy = MHSI_CC_FILE_STRATEGY_COLLECT_AFTER_UPDATION;
                }
            }
            else
            {
                file_node->file_strategy = MHSI_CC_FILE_STRATEGY_COLLECT_AFTER_UPDATION;
            }

            MHSI_LOG_INFO3(("Node info : name %s, "
                        "partition_type %d, temp_partition_type %d, "
                        "partition_indx %d, temp_partition_indx %d, "
                        "strategy = %d",
                        file_node->filename,
                        file_node->storage_partition_type,file_node->temp_storage_partition_type,
                        file_node->storage_partition_indx,file_node->temp_storage_partition_indx,
                        file_node->file_strategy));

            file_node = file_node->next;
        }

        /* By now all non-segment files' decompressed and atleast first segment's compressed version(if any)
           will have been selected to go into directly their final destination
           for eg: if services.db, binxml.nsa and segment0 were supposed to go into partition-0
                   services.db, binxml.nsa and atleast compressed segment0 will go there.
        */
    }
    else
    {
        /* try to keep remaining files also decompressed */
        /* i.e. files that were decided to be stored as compressed */
        while(file_node != NULL)
        {

            if((file_node->storage_partition_indx == partition_indx)&&
               (file_node->file_strategy == MHSI_CC_FILE_STRATEGY_COLLECT_NOW) &&
               (!MHSI_IS_STATUS_SET(file_node->file_decmp_strategy,
                                MHSI_CC_FILE_DECOMPRESSION_INFO_DECOMPRESS_AFTER_COLLECTION)) &&
               (file_node->file_priority < MHSI_INT_FILE_PRIORITY_LEVEL1_MEDIUM))
            {
                max_compressed_file_size =
                (max_compressed_file_size > file_node->compressed_size)?max_compressed_file_size:file_node->compressed_size;

                memory_required += file_node->decompressed_size;
                memory_required -= file_node->compressed_size;
                if(available_memory >= (memory_required + max_compressed_file_size))
                {
                    /* we can store decompressed file*/
                    MHSI_SET_STATUS(file_node->file_decmp_strategy,
                                MHSI_CC_FILE_DECOMPRESSION_INFO_DECOMPRESS_AFTER_COLLECTION);

                    if(false == move_files)
                    {
                        file_node->temp_storage_partition_type = partition_info.type;
                        file_node->temp_storage_partition_indx = partition_indx;
                    }
                    else
                    {
                        MHSI_SET_STATUS(file_node->file_decmp_strategy,
                                        MHSI_CC_FILE_DECOMPRESSION_INFO_MOVE_DECOMPRESSED);
                    }
                }
                else
                {
                    break;
                }
                MHSI_LOG_INFO3(("Node info : name %s, "
                            "partition_type %d, temp_partition_type %d, "
                            "partition_indx %d, temp_partition_indx %d, "
                            "strategy = %d",
                            file_node->filename,
                            file_node->storage_partition_type,file_node->temp_storage_partition_type,
                            file_node->storage_partition_indx,file_node->temp_storage_partition_indx,
                            file_node->file_strategy));
            }
            else
            {
                if((file_node->storage_partition_indx == partition_indx)&&
                   (file_node->file_strategy == MHSI_CC_FILE_STRATEGY_COLLECT_NOW))
                {
                    MHSI_SET_STATUS(file_node->file_decmp_strategy,
                                MHSI_CC_FILE_DECOMPRESSION_INFO_DECOMPRESS_AFTER_COLLECTION);
                }
            }
            file_node = file_node->next;
        }
    }

    MHSI_LOG_INFO1(("To store updated files: memory required = %d in partition %d", memory_required, partition_indx));

    /* move files will be required only when we're trying to put files collected in the
       updated partition into their final partitions. Only happenswhen  update has already
       begun and some files have been collected. */
    if(move_files)
    {
        file_node = (void *)updation_list->mhsi_file_list.head;

        MHSI_LOG_INFO1(("Moving collected files from temp_partition to actual partition"));
        status = MHSI_INT_STATUS_OK;
        while(file_node != NULL)
        {
            MHSI_LOG_WARN(("strat = 0x%x, sto_indx = %d, temp_indx = %d",
                            file_node->file_strategy,
                            file_node->storage_partition_indx,
                            file_node->temp_storage_partition_indx));

            if((file_node->file_strategy == MHSI_CC_FILE_STRATEGY_COLLECT_NOW) &&
                (file_node->storage_partition_indx == partition_indx) &&
                (file_node->temp_storage_partition_indx != partition_indx))
            {
                if(MHSI_IS_STATUS_SET(file_node->file_collection_status,
                                      MHSI_CC_INT_FILE_COLLECTED))
                {
                    temp_mem_info = MHSI_CC_GET_PARTITION_MEM_INFO(
                                                updation_list,
                                                file_node->temp_storage_partition_indx);

                    mem_info = MHSI_CC_GET_PARTITION_MEM_INFO(
                                                updation_list,
                                                file_node->storage_partition_indx);

                    status = MHSI_CC_Collection_MoveFile(file_node,
                                                         temp_mem_info,
                                                         mem_info);
                    if(MHSI_INT_STATUS_OK != status)
                    {
                        MHSI_LOG_ERROR(("Failed moving file %s to %d",
                                        file_node->filename,
                                        file_node->storage_partition_indx));
                    }
                }
            }
            file_node = file_node->next;
            /* else is possible for other files: first time colleciton takes care */
        }
    }
    return (status);
}

/******************************************************************************
 *  Function Name : MHSI_cc_collection_mm_PU_DecideOrUpdateFilesForCollection
 *****************************************************************************/
 /*!
 *  \brief         Decide the files to be collected in the updation list based on the
 *                 available memory.
 *                 This will be called only if there's not enough memory in the update partition.
 *
 *  \param[in]     updation_list - MHSI updation file list.
 *  \param[in]     partition_indx - the partition for which files have to be selected to acquire.
 *  \param[in]     move_files - if files have to be moved from temp partition to actual partition.
 *                              will be true only once updation files have been collected.
 *
 *  \return        Returns the status of the request as MHSI_INT_STATUS.
 *                 posssible values are
 *                 MHSI_INT_STATUS_OK - Min-depth files can be collected/moved decompressed.
 *                 MHSI_INT_STATUS_NOT_OK - Some of the min depth files couldn't be collected/moved
 *                                          in decompressed.
 *
 *****************************************************************************/
static MHSI_INT_STATUS MHSI_cc_collection_mm_PU_DecideOrUpdateFilesForCollection(
                                                const MHSI_LIST_INFO*   updation_list,
                                                uint32_t partition_indx,
                                                uint32_t available_memory,
                                                bool move_files)
{
    MHSI_CC_FL_FILE_INFO *file_node = NULL;
    MHSI_CC_FL_FILE_INFO *prev_file_node = NULL;
    MHSI_INT_STATUS status = MHSI_INT_STATUS_NOT_OK;
    uint32_t memory_required = 0U;
    MHSI_CC_PARTITION_INFO partition_info;
    bool  mem_not_available = false;
    MHSI_CC_PARTITION_MEMORY_INFO *temp_mem_info;
    MHSI_CC_PARTITION_MEMORY_INFO *mem_info;
    uint32_t max_compressed_file_size = 0;

    MHSI_DECLARE_FUNCTION("MHSI_cc_collection_mm_PU_DecideOrUpdateFilesForCollection");
    MHSI_LOG_FN_ENTRY();

    (void)MHSI_CC_PARTITION_GetPartitionInfo(partition_indx,
                                             &partition_info);

    MHSI_LOG_INFO1(("Available memory = %d in partition %d for updates",available_memory,partition_indx));

    file_node = (void *)updation_list->mhsi_file_list.head;

    /* for files that belong to this partition, and are not collected. */
    while(NULL != file_node)
    {
        MHSI_LOG_WARN(("%s, %d, 0x%x", file_node->filename, file_node->file_strategy, file_node->file_collection_status));
        if((file_node != NULL) &&
           (file_node->storage_partition_indx == partition_indx) &&
           (( (move_files) && (file_node->file_strategy != MHSI_CC_FILE_STRATEGY_USE_CURRENT_LIST_FILE)) ||
            ( (!move_files) &&
              ((file_node->file_strategy == MHSI_CC_FILE_STRATEGY_TO_BE_COLLECTED) ||
               (file_node->file_strategy == MHSI_CC_FILE_STRATEGY_COLLECT_NOW)) &&
              (!MHSI_IS_STATUS_SET(file_node->file_collection_status,
                                   MHSI_CC_INT_FILE_COLLECTED))
             )
           )
          )
        {
            max_compressed_file_size =
                (max_compressed_file_size > file_node->compressed_size)?max_compressed_file_size:file_node->compressed_size;

            memory_required += file_node->decompressed_size + max_compressed_file_size;

            /*
            * for updates over updates, strategy may be COLLECT_NOW,
            * in that case, do not do all this since it has already been done
            */
            if(file_node->file_strategy == MHSI_CC_FILE_STRATEGY_TO_BE_COLLECTED)
            {
                if(available_memory >= memory_required)
                {
                    /* Go ahead You have memory to keep this file decompressed */
                    prev_file_node = file_node;
                    file_node->file_strategy = MHSI_CC_FILE_STRATEGY_COLLECT_NOW;
                }
                else
                {
                    mem_not_available = true;
                    memory_required -= file_node->decompressed_size;

                    MHSI_LOG_ERROR(("Memory not available for for update in partition %d",partition_indx));
                    status = MHSI_INT_STATUS_MEMORY_NOT_AVAILABLE;
                    break;
                }
            }

            if(file_node->file_strategy == MHSI_CC_FILE_STRATEGY_COLLECT_NOW)
            {
                /* if its a segment file, compress it after collection */
                if(!(MHSI_IS_STATUS_SET(file_node->file_decmp_strategy,
                                        MHSI_CC_FILE_DECOMPRESSION_INFO_TRANSMISSION_NOT_COMPRESSED)))
                {
                    MHSI_SET_STATUS(file_node->file_decmp_strategy,
                                    MHSI_CC_FILE_DECOMPRESSION_INFO_DECOMPRESS_AFTER_COLLECTION);
                }

                /*
                 * Set temp storage type as the type decided by depth decider.
                 * Since this won't need moving.
                 * if we're trying to move files, this will be updated after the move.
                 */
                if(false == move_files)
                {
                    file_node->temp_storage_partition_type = partition_info.type;
                    file_node->temp_storage_partition_indx = partition_indx;
                }
                else
                {
                    MHSI_SET_STATUS(file_node->file_decmp_strategy,
                                    MHSI_CC_FILE_DECOMPRESSION_INFO_MOVE_DECOMPRESSED);
                }

                MHSI_LOG_INFO3(("Node info : name %s, "
                        "partition_type %d, temp_partition_type %d, "
                        "partition_indx %d, temp_partition_indx %d, "
                        "strategy = %d, priority %d",
                        file_node->filename,
                        file_node->storage_partition_type,file_node->temp_storage_partition_type,
                        file_node->storage_partition_indx,file_node->temp_storage_partition_indx,
                        file_node->file_strategy, file_node->file_priority));

            }
        }
        file_node = file_node->next;
    }

    /* if all the files belonging to the partition could be set to COLLECT_NOW,
       proceed with collecting updation files. */
    if(false == mem_not_available)
    {
        MHSI_LOG_INFO1(("To store updated files: memory required = %d", memory_required));
        MHSI_LOG_INFO1(("All files belonging to partition %d can be collected", partition_indx));
        status = MHSI_INT_STATUS_OK;
    }

    /* move files will be required only when we're trying to put files collected in the
       updated partition into their final partitions. Only happenswhen  update has already
       begun and some files have been collected. */
    if(move_files)
    {
        file_node = (void *)updation_list->mhsi_file_list.head;

        MHSI_LOG_INFO1(("Moving collected files from temp_partition to actual partition"));
        status = MHSI_INT_STATUS_OK;
        while(file_node != NULL)
        {
            MHSI_LOG_WARN(("strat = 0x%x, sto_indx = %d, temp_indx = %d",
                            file_node->file_strategy,
                            file_node->storage_partition_indx,
                            file_node->temp_storage_partition_indx));

            /* for Partial update only move files which are not replaced yet */
            if((file_node->file_strategy == MHSI_CC_FILE_STRATEGY_COLLECTED_AND_NOT_REPLACED) &&
                (file_node->storage_partition_indx == partition_indx) &&
                (file_node->temp_storage_partition_indx != partition_indx))
            {
                if(MHSI_IS_STATUS_SET(file_node->file_collection_status,
                                      MHSI_CC_INT_FILE_COLLECTED))
                {
                    temp_mem_info = MHSI_CC_GET_PARTITION_MEM_INFO(
                                                updation_list,
                                                file_node->temp_storage_partition_indx);

                    mem_info = MHSI_CC_GET_PARTITION_MEM_INFO(
                                                updation_list,
                                                file_node->storage_partition_indx);

                    MHSI_RESET_STATUS(file_node->file_decmp_strategy,
                                  MHSI_CC_FILE_DECOMPRESSION_INFO_MOVE_DECOMPRESSED);
                    MHSI_SET_STATUS(file_node->file_decmp_strategy,
                                    MHSI_CC_FILE_DECOMPRESSION_INFO_MOVE_COMPRESSED);

                    status = MHSI_CC_Collection_MoveFile(file_node,
                                                         temp_mem_info,
                                                         mem_info);
                    if(MHSI_INT_STATUS_OK != status)
                    {
                        MHSI_LOG_ERROR(("Failed moving file %s to %d",
                                        file_node->filename,
                                        file_node->storage_partition_indx));
                    }
                }
            }
            file_node = file_node->next;
            /* else is possible for other files: first time colleciton takes care */
        }
    }
    return (status);
}

/******************************************************************************
 *  Function Name : MHSI_cc_collection_mm_DecideFilesToStartCurrentListCollection
 *****************************************************************************/
 /*!
 *  \brief         Decide the files to be collected in the current list based on the
 *                 available partitions.
 *
 *  \param[in]     current_list - MHSI current file list.
 *
 *  \return        Returns the status of the request as MHSI_INT_STATUS.
 *                 posssible values are
 *                 MHSI_INT_STATUS_OK - Altleast one file was scheduled for collection.
 *                 MHSI_INT_STATUS_NOT_OK - Otherwise
 *****************************************************************************/
static MHSI_INT_STATUS MHSI_cc_collection_mm_DecideFilesToStartCurrentListCollection(
                                          MHSI_LIST_INFO *current_list)
{
    MHSI_CC_FL_FILE_INFO* file_node = NULL;
    MHSI_INT_STATUS       status = MHSI_INT_STATUS_OK;
    bool                  not_collected = false;
    bool                  atleast_one_scheduled = false;

    MHSI_DECLARE_FUNCTION("MHSI_cc_collection_mm_DecideFilesToStartCurrentListCollection");
    MHSI_LOG_FN_ENTRY();

    if(MHSI_CC_LIST_COLLECTION_STATE_COMPLETE == current_list->file_list_collection_state)
    {
        status = MHSI_INT_STATUS_FILE_NOT_FOUND;
        MHSI_LOG_INFO3((" All files in list have been collected already"));
    }
    else
    {
        file_node = (void*)current_list->mhsi_file_list.head;

        while(file_node != NULL)
        {
            /* Collection state would already have been set by Updation as Collecting_Files */
            if(!MHSI_IS_STATUS_SET(file_node->file_collection_status, MHSI_CC_INT_FILE_COLLECTED))
            {
                not_collected = true;
                /* if partition is available, schedule file */
                if(MHSI_CC_PARTITION_IsPartitionAvailable(file_node->storage_partition_indx))
                {
                    atleast_one_scheduled = true;
                    file_node->file_strategy = MHSI_CC_FILE_STRATEGY_COLLECT_NOW;
                    file_node->temp_storage_partition_indx = file_node->storage_partition_indx;

                    MHSI_LOG_INFO3(("Scheduling file %s for partition %d",
                                    file_node->filename,
                                    file_node->temp_storage_partition_indx));
                }
                else
                {
                    /* if not, schedule later */
                    MHSI_LOG_WARN(("Unable to schedule file = %s due to non availability of partition %d",
                                    file_node->filename, file_node->storage_partition_indx));
                    file_node->file_strategy = MHSI_CC_FILE_STRATEGY_TO_BE_COLLECTED;
                }
            }

            file_node = file_node->next;
        }

        if(false == not_collected)
        {   /* means all files have been collected */
            MHSI_LOG_INFO1((" All files in list have been collected already but the file_list_status isn't updated!"));
            current_list->file_list_collection_state = MHSI_CC_LIST_COLLECTION_STATE_COMPLETE;
            status = MHSI_INT_STATUS_FILE_NOT_FOUND;
        }
        else
        {
            if(false == atleast_one_scheduled)
            {
                status = MHSI_INT_STATUS_NOT_OK;
                MHSI_CC_PARTITION_DumpDetails();
            }
        }
    }

    MHSI_LOG_FN_EXIT(status);
    return(status);
}

/******************************************************************************
 *  Function Name : MHSI_cc_collection_mm_DeleteFilesInPartitionFromList
 *****************************************************************************/
 /*!
 *  \brief         Delete files in the list belonging to partition.
 *
 *  \param[in]     mhsi_file_list - MHSI file list.
 *
 *  \param[in]     partition_index - The paritition index.
 *
 *  \post          Files belonging to the partition have been deleted and
 *                 removed from the list
 *****************************************************************************/
static void MHSI_cc_collection_mm_DeleteFilesInPartitionFromList(MHSI_LIST_INFO* mhsi_file_list,
                                                                 uint32_t partition_index)
{
    MHSI_CC_FL_FILE_INFO*  file_node = NULL;
    MHSI_CC_FL_FILE_INFO*  temp_file_node = NULL;
    MHSI_INT_STATUS        status = MHSI_INT_STATUS_OK;

    MHSI_DECLARE_FUNCTION("MHSI_cc_collection_mm_DeleteFilesInPartitionFromList");
    MHSI_LOG_FN_ENTRY();

    file_node = (void *)(mhsi_file_list->mhsi_file_list.head);

    while(file_node != NULL)
    {
        temp_file_node = file_node->next;

        MHSI_LOG_INFO3(("Deleting file %s from partition %d", file_node->filename,
                                                              partition_index));

        status = MHSI_CC_Collection_DeleteCollectedFileBasedOnDecompStrategy(file_node,
                                                                             true,
                                                                             false);

        if(status != MHSI_INT_STATUS_OK)
        {
            MHSI_LOG_ERROR(("Deletion of file FAILED. Never expected"));
        }
        else
        {
            MHSI_CC_Collection_RemoveFileFromList(&(mhsi_file_list->mhsi_file_list),
                                                  file_node);
        }

        file_node = temp_file_node;
    }

    MHSI_LOG_FN_EXIT(0);
    return;
}


/******************************************************************************
 *  Function Name : MHSI_cc_collection_mm_DecideStorageAndDecompressFile
 *****************************************************************************/
 /*!
 *  \brief         Decide if file can be decompressed based on the partiton memory.
 *
 *  \param[in]     file_list - MHSI file list.
 *
 *  \param[in]     file_collection_ptr - The file to be decompressed.
 *
 *  \return        Returns the status of the request as MHSI_INT_STATUS.
 *                 posssible values are
 *                 MHSI_INT_STATUS_OK - File was decompressed.
 *                 MHSI_INT_STATUS_NOT_OK - Otherwise.
 *****************************************************************************/
static MHSI_INT_STATUS MHSI_cc_collection_mm_DecideStorageAndDecompressFile(
                                        const MHSI_LIST_INFO* file_list,
                                        MHSI_CC_FL_FILE_INFO* file_collection_ptr)
{
    MHSI_INT_STATUS       status = MHSI_INT_STATUS_NOT_OK;

    MHSI_DECLARE_FUNCTION("MHSI_cc_collection_mm_DecideStorageAndDecompressFile");
    MHSI_LOG_FN_ENTRY();

    if(MHSI_CC_PARTITION_IsPartitionAvailable(file_collection_ptr->temp_storage_partition_indx))
    {
        status = MHSI_CC_Collection_MM_DecompressBasedOnDecompStrategy(file_collection_ptr);
    }
    else
    {
        MHSI_LOG_WARN(("Partition %d not available for decompression",
                        file_collection_ptr->temp_storage_partition_indx));
    }

    MHSI_LOG_FN_EXIT(status);
    return(status);
}

/********************************************************************
*                         EXTERN FUNCTIONS
********************************************************************/

/******************************************************************************
 *  Function Name : MHSI_CC_Collection_MM_FU_DecideUpdateListLoadingWithFreeMemory
 *****************************************************************************/
 /*!
 *  \brief         Decide if update files can be colected based on available free memory.
 *
 *  \param[in]     current_list - MHSI current file list.
 *
 *  \param[in]     updation_list - MHSI update file list.
 *
 *  \return        Returns the status of the request as MHSI_INT_STATUS.
 *                 posssible values are
 *                 MHSI_INT_STATUS_OK - Files can be collected in update/final partition.
 *                 MHSI_INT_STATUS_NOT_OK - Not enough memory is available. need to delete files.
 *****************************************************************************/
MHSI_INT_STATUS MHSI_CC_Collection_MM_FU_DecideUpdateListLoadingWithFreeMemory(
                                                const MHSI_LIST_INFO*   current_list,
                                                const MHSI_LIST_INFO*   updation_list)
{
    MHSI_CC_FL_FILE_INFO *file_node = NULL;
    MHSI_INT_STATUS status = MHSI_INT_STATUS_NOT_OK;
    uint32_t available_memory = 0U;
    uint32_t additional_mem_used = 0U;
    uint32_t memory_required = 0U;
    uint32_t max_compressed_file_size = 0U;
    uint32_t memory_used_by_updation_list = 0U;
    bool move_files = false;
    uint32_t num_partitions = 0U;
    MHSI_CC_PARTITION_INFO partition_info;
    uint32_t ii;

    MHSI_DECLARE_FUNCTION("MHSI_CC_Collection_MM_FU_DecideUpdateListLoadingWithFreeMemory");
    MHSI_LOG_FN_ENTRY();

    file_node = (void *)updation_list->mhsi_file_list.head;

    MHSI_CC_PARTITION_GetNumPartitions(&num_partitions);

    (void)MHSI_CC_PARTITION_GetPartitionInfo(num_partitions - 1U,
                                             &partition_info);

    if(MHSI_CC_PARTITION_IsPartitionAvailable(num_partitions - 1U))
    {
        /* last partition is the update partition */
        status = MHSI_CC_Collection_MM_GetPartitionAvaliableMemoryInList(
                                                    current_list,
                                                    current_list->partitions_list.num_partitions - 1U,
                                                    &available_memory,
                                                    &additional_mem_used);

        /*
         * The memory used for collecting the updated files(from the additional free memory)
         * should not be considered as free memory.
         * Files which are already considered for acquisition before stopping qc should be
         * taken as memory used up by updation
         */
        file_node = (void *)updation_list->mhsi_file_list.head;
        while(file_node != NULL)
        {
            if((MHSI_IS_STATUS_SET(file_node->file_collection_status,
                                  MHSI_CC_INT_FILE_COLLECTED)) ||
               (MHSI_IS_STATUS_SET(file_node->file_collection_status,
                                  MHSI_CC_INT_FILE_NOT_ENABLED) &&
               (file_node->file_strategy == MHSI_CC_FILE_STRATEGY_COLLECT_NOW)))
            {
                memory_used_by_updation_list += file_node->compressed_size;
            }
            file_node = file_node->next;
        }

        available_memory -= memory_used_by_updation_list;

        /*
         * Disk is avallable: go ahead in collecting files in HDD:
         * Always the second path is the secondary memory which is Infinite:
         * The updates should always go into last partition if available
         * But, we should not blindly assume to acquire in a DYNAMIC partition as
         * secondary memory can be anything tomorrow
         * Set MHSI_CC_FILE_STRATEGY_COLLECT_NOW to all the files and
         * also set replace current list to true as we are going to
         * acquire the complete list
         */
        file_node = (void *)updation_list->mhsi_file_list.head;

        while(file_node != NULL)
        {
            if(file_node->file_strategy == MHSI_CC_FILE_STRATEGY_TO_BE_COLLECTED)
            {
                file_node->file_strategy = MHSI_CC_FILE_STRATEGY_COLLECT_AFTER_UPDATION;

                if(file_node->file_priority >= MHSI_INT_FILE_PRIORITY_LEVEL1_LOW)
                {
                    /*
                     * This means min depth files can be acquired with
                     * available free memory. so after entire file
                     * collection is completed, the updation list can be
                     * replaced to the current list and the acquisition
                     * can continue from the current list
                     */
                    if(file_node->storage_partition_indx != (num_partitions - 1U))
                    {
                        memory_required += (file_node->decompressed_size + file_node->compressed_size);
                    }
                    else
                    {
                        memory_required += file_node->decompressed_size;
                    }

                    if(max_compressed_file_size < file_node->compressed_size)
                    {
                        max_compressed_file_size = file_node->compressed_size;
                    }

                    if((memory_required + max_compressed_file_size )<= available_memory)
                    {
                        MHSI_SET_STATUS(file_node->file_decmp_strategy,
                                        MHSI_CC_FILE_DECOMPRESSION_INFO_DECOMPRESS_AFTER_COLLECTION);
                        if(file_node->storage_partition_indx != (num_partitions - 1U))
                        {
                            if(!(MHSI_IS_STATUS_SET(file_node->file_decmp_strategy,
                                            MHSI_CC_FILE_DECOMPRESSION_INFO_TRANSMISSION_NOT_COMPRESSED)))
                            {
                                MHSI_SET_STATUS(file_node->file_decmp_strategy,
                                            MHSI_CC_FILE_DECOMPRESSION_INFO_MOVE_DECOMPRESSED);
                            }
                            else
                            {
                                MHSI_SET_STATUS(file_node->file_decmp_strategy,
                                            MHSI_CC_FILE_DECOMPRESSION_INFO_MOVE_COMPRESSED);
                            }
                        }
                        file_node->file_strategy = MHSI_CC_FILE_STRATEGY_COLLECT_NOW;

                        file_node->temp_storage_partition_type = partition_info.type;
                        file_node->temp_storage_partition_indx = num_partitions - 1U;
                    }
                    else
                    {
                        file_node->file_strategy = MHSI_CC_FILE_STRATEGY_TO_BE_COLLECTED;
                        MHSI_LOG_INFO3(("Not enough space for updates in last partition. Delete files from end."));
                        /* Memory is not available to acquire min depth in update: So, delete files from End: The return status triggers it */
                        status = MHSI_INT_STATUS_NOT_OK;
                    }
                }
                else
                {
                    /* Acquire the max depth files later */
                    file_node->file_strategy = MHSI_CC_FILE_STRATEGY_COLLECT_AFTER_UPDATION;
                    status = MHSI_INT_STATUS_OK;
                }

                MHSI_LOG_INFO3(("Node info : name %s, "
                            "partition_type %d, temp_partition_type %d, "
                            "partition_indx %d, temp_partition_indx %d, "
                            "strategy = %d",
                            file_node->filename,
                            file_node->storage_partition_type,file_node->temp_storage_partition_type,
                            file_node->storage_partition_indx,file_node->temp_storage_partition_indx,
                            file_node->file_strategy));
            }
            file_node = file_node->next;
        }
    }
    else
    {
        MHSI_CC_PARTITION_DumpDetails();

        status = MHSI_INT_STATUS_OK;

        /* last partition not available for updates.
           check if updates can go into partitions as decided by depth decider */
        MHSI_LOG_WARN(("Preferred partition for updates is still not available."));
        for(ii = 0U; ii < num_partitions; ii++)
        {
            if(MHSI_CC_PARTITION_IsPartitionAvailable(ii))
            {
                MHSI_CC_Collection_MM_GetPartitionAvaliableMemoryInList(
                                            current_list,
                                            ii,
                                            &available_memory,
                                            &additional_mem_used);

                status |= MHSI_cc_collection_mm_FU_DecideOrUpdateFilesForCollection(updation_list,
                                                                                    ii,
                                                                                    available_memory,
                                                                                    move_files);
            }
            else
            {
                MHSI_LOG_WARN(("Partition %d not available for update",ii));
            }
        }
    }

    if(MHSI_INT_STATUS_OK == status)
    {
        MHSI_LOG_INFO1(("Proceed to replace list after update files collection"));
        /* replace list at any cost... as its decided already */
        f_mhsi_cc_updates_handler.replace_current_list = true;
    }

    MHSI_LOG_FN_EXIT(status);

    return(status);
}

/********************************************************************
*                         EXTERN FUNCTIONS
********************************************************************/

/******************************************************************************
 *  Function Name : MHSI_CC_Collection_MM_PU_DecideUpdateListLoadingWithFreeMemory
 *****************************************************************************/
 /*!
 *  \brief         Decide if update files can be colected based on available free memory.
 *                 if update partition is available, acquire all files in it.
 *                 else acquire files in their respective final partitions.
 *
 *  \param[in]     current_list - MHSI current file list.
 *
 *  \param[in]     updation_list - MHSI update file list.
 *
 *  \return        Returns the status of the request as MHSI_INT_STATUS.
 *                 posssible values are
 *                 MHSI_INT_STATUS_OK - Files can be collected in update/final partition.
 *                 MHSI_INT_STATUS_NOT_OK - Not enough memory is available. need to delete files.
 *****************************************************************************/
MHSI_INT_STATUS MHSI_CC_Collection_MM_PU_DecideUpdateListLoadingWithFreeMemory(
                                            const MHSI_LIST_INFO*   current_list,
                                            const MHSI_LIST_INFO*   updation_list)
{
    MHSI_INT_STATUS         status = MHSI_INT_STATUS_NOT_OK;
    MHSI_CC_FL_FILE_INFO*   update_file_node;
    MHSI_LIST_COMPARISION_INFO  comparsion_info;
    uint32_t                memory_required_todo_updation = 0U;
    uint32_t                available_memory_for_updation = 0U;
    uint32_t                memory_used_by_updation_list = 0U;
    uint32_t                additional_memory_used = 0U;
    uint32_t                prev_node_end_time                      = 0U;
    uint32_t                update_file_size                        = 0U;
    uint32_t                num_partitions                          = 0U;
    MHSI_CC_PARTITION_INFO  partition_info;
    uint32_t                ii;
    MHSI_INT_FILE_PRIORITY  prev_file_priority                      = MHSI_INT_FILE_PRIORITY_START;
    bool                    update_list_comparison = true;
    bool                    collect_now = false;

    MHSI_DECLARE_FUNCTION("MHSI_CC_Collection_MM_PU_DecideUpdateListLoadingWithFreeMemory");
    MHSI_LOG_FN_ENTRY();

    /*
     * If enough mem not available even for acquiring one segment the current file
     * acquisition is stopped. Once the file loading is stopped, the file list
     * needs to be compared for the actual change because there might be a case,
     * some of the files having the file strategy MHSI_CC_FILE_STRATEGY_USE_CURRENT_LIST_FILE
     * because they were being acquired have to be changed now to
     * MHSI_CC_FILE_STRATEGY_TO_BE_COLLECTED because the file acquisition has been stopped.
     *
     */
    if(MHSI_CC_LIST_LOADING_STATUS_LOADING_STOPPED == current_list->loading_status)
    {
        MHSI_LOG_ERROR(("update_list_comparison = %d",update_list_comparison));
        MHSI_CC_Collection_CompareLists(
                                        current_list,
                                        updation_list,
                                        update_list_comparison,
                                        &comparsion_info);
    }

    MHSI_CC_PARTITION_GetNumPartitions(&num_partitions);

    (void)MHSI_CC_PARTITION_GetPartitionInfo(num_partitions - 1U,
                                             &partition_info);


    if(MHSI_CC_PARTITION_IsPartitionAvailable(num_partitions - 1U))
    {

        (void)MHSI_CC_Collection_MM_GetPartitionAvaliableMemoryInList(
                                                            current_list,
                                                            (num_partitions - 1U),
                                                            &available_memory_for_updation,
                                                            &additional_memory_used);

       /*
         * Partial Update: The files in the updation list which are collected but not replaced
         *                 cannot be considered as free memory from updation list
         */
        update_file_node = (void *)updation_list->mhsi_file_list.head;
        while(update_file_node != NULL)
        {
            if(update_file_node->file_strategy == MHSI_CC_FILE_STRATEGY_COLLECTED_AND_NOT_REPLACED)
            {
                memory_used_by_updation_list += update_file_node->compressed_size;
            }
            update_file_node = update_file_node->next;
        }

        MHSI_LOG_INFO1(("PU Free Memory:"));
        MHSI_CC_Collection_MM_PrintListMemoryStatus(f_mhsi_cc_updates_handler.current_list);

        available_memory_for_updation -= memory_used_by_updation_list;

        /*
         * Decide the files to be collected in the updation list based on the
         * available memory
         * Check, if atleast one segment can be scheduled with the available memory
         * If not delete the collected files from the current list to gain the memory
         * for collecting atleast one segmant
         */
        update_file_node = (void *)updation_list->mhsi_file_list.head;
        while(update_file_node != NULL)
        {
            MHSI_LOG_INFO1(("PU Fn %s stra %u coll_sta 0x%X com_si %u",
                            update_file_node->filename,
                            update_file_node->file_strategy,
                            update_file_node->file_collection_status,
                            update_file_node->compressed_size));
            if(update_file_node->file_strategy == MHSI_CC_FILE_STRATEGY_TO_BE_COLLECTED)
            {
                /*
                 * Priority is considerd along with end time because to differentiate
                 * between the segments as there might be a case where though the end
                 * time of the file is same but the priority is different.
                 * Example: Extended DB can have the same end Time as of Event and String File
                 * but it cannot be considered as part of the segment for collection
                 */
                if((prev_node_end_time != 0U) &&
                   (prev_file_priority != MHSI_INT_FILE_PRIORITY_START) &&
                    ((prev_node_end_time != update_file_node->end_date_time) ||
                     (prev_file_priority != update_file_node->file_priority)))
                {
                    break;
                }
                memory_required_todo_updation += update_file_node->decompressed_size;
                prev_file_priority = update_file_node->file_priority;
                prev_node_end_time = update_file_node->end_date_time;

                update_file_node->temp_storage_partition_type = partition_info.type;
                update_file_node->temp_storage_partition_indx = num_partitions - 1U;

                MHSI_LOG_INFO1(("Collect now"));
                update_file_node->file_strategy = MHSI_CC_FILE_STRATEGY_COLLECT_NOW;
                MHSI_SET_STATUS(update_file_node->file_decmp_strategy,
                                MHSI_CC_FILE_DECOMPRESSION_INFO_DECOMPRESS_AFTER_COLLECTION);
            }
            update_file_node = update_file_node->next;
        }

        MHSI_LOG_INFO1(("PU Mem_req %u Avail_mem %u",
                            memory_required_todo_updation,
                            available_memory_for_updation));
        if(memory_required_todo_updation > available_memory_for_updation)
        {
            MHSI_LOG_INFO2(("enough memory not available for updation for even one segment"));

            /*
             * if the additional memory is used to decompress the files,
             * request QC to release the same so that some files
             */
            if((additional_memory_used > 0U) && (additional_memory_used >= memory_required_todo_updation))
            {
                status = MHSI_INT_STATUS_STOP_QC_ACCESS_FOR_MEM_GAIN;
            }
            else
            {
                /*
                 * If enough mem not available even for acquiring one segment -
                 * and if Fileloader is not stopped, stop the same so that some memory can be gained
                 *
                 */
                 MHSI_LOG_INFO3(("Current File Loader state %u",current_list->loading_status));

                if(
                    (MHSI_CC_LIST_LOADING_STATUS_LOADING_STOPPED == current_list->loading_status) ||
                    ((MHSI_CC_LIST_LOADING_STATUS_LOADING_COMPLETED == current_list->loading_status)))
                {
                    if(additional_memory_used > 0U)
                    {
                        status = MHSI_INT_STATUS_STOP_QC_ACCESS_FOR_MEM_GAIN;
                    }
                    else
                    {
                        MHSI_LOG_INFO3(("Some of the files needs to be deleted from the current list to gain memory "));
                        status = MHSI_INT_STATUS_NOT_OK;
                    }
                }
                else
                {
                    MHSI_LOG_INFO3(("File loader needs to be stopped"));

                    status = MHSI_INT_STATUS_ASYNC;
                }
            }
        }
        else
        {
            MHSI_LOG_INFO1(("Enough memory available for acquiring atleast one segment"));

            /*
             * Now check if more than 1 segment can be acquired with free memory
             * mark the same as "Collect Now"
             */
            while(update_file_node != NULL)
            {
                MHSI_LOG_INFO2(("file name %s strategy 0x%X",
                            update_file_node->filename,
                            update_file_node->file_strategy));
                if(update_file_node->file_strategy == MHSI_CC_FILE_STRATEGY_TO_BE_COLLECTED)
                {
                    update_file_size += update_file_node->decompressed_size;
                    if(update_file_size > (available_memory_for_updation - memory_required_todo_updation))
                    {
                        break;
                    }

                    update_file_node->temp_storage_partition_type = partition_info.type;
                    update_file_node->temp_storage_partition_indx = num_partitions - 1U;
                    update_file_node->file_strategy = MHSI_CC_FILE_STRATEGY_COLLECT_NOW;
                    MHSI_SET_STATUS(update_file_node->file_decmp_strategy,
                                    MHSI_CC_FILE_DECOMPRESSION_INFO_DECOMPRESS_AFTER_COLLECTION);
                }
                update_file_node = update_file_node->next;
            }

            /* Mark the remaining files as "Collect after updation" */
            MHSI_LOG_INFO2(("For rest of the files mark as collect after updation"));
            while(update_file_node != NULL)
            {
                MHSI_LOG_INFO2(("file name %s strategy 0x%X",
                                update_file_node->filename,
                                update_file_node->file_strategy
                                ));
                /* Mark the rest of the nodes as "MHSI_CC_FILE_STRATEGY_COLLECT_AFTER_UPDATION" */
                if(update_file_node->file_strategy == MHSI_CC_FILE_STRATEGY_TO_BE_COLLECTED)
                {
                    MHSI_LOG_INFO2(("update file name %s set as after updation", update_file_node->filename));
                    update_file_node->file_strategy = MHSI_CC_FILE_STRATEGY_COLLECT_AFTER_UPDATION;
                    MHSI_SET_STATUS(update_file_node->file_decmp_strategy,
                                    MHSI_CC_FILE_DECOMPRESSION_INFO_DECOMPRESS_AFTER_COLLECTION);
                }
                update_file_node = update_file_node->next;
            }
            status = MHSI_INT_STATUS_OK;
        }

    }
    else
    {
        MHSI_CC_PARTITION_DumpDetails();

        status = MHSI_INT_STATUS_OK;

        /* last partition not available for updates.
           check if updates can go into partitions as decided by depth decider */
        MHSI_LOG_WARN(("Preferred partition for updates is still not available."));
        for(ii = 0U; ii < num_partitions; ii++)
        {
            if(MHSI_CC_PARTITION_IsPartitionAvailable(ii))
            {
                MHSI_CC_Collection_MM_GetPartitionAvaliableMemoryInList(
                                            current_list,
                                            ii,
                                            &available_memory_for_updation,
                                            &additional_memory_used);

                status = MHSI_cc_collection_mm_PU_DecideOrUpdateFilesForCollection(updation_list,
                                                                                    ii,
                                                                                    available_memory_for_updation,
                                                                                    false);
                if(MHSI_INT_STATUS_OK != status)
                {
                    break;
                }
            }
            else
            {
                MHSI_LOG_WARN(("Partition %d not available for update",ii));

                /* For files belonging to this partition, make sure they are not set to collect now */
                update_file_node = (void *)updation_list->mhsi_file_list.head;
                while(update_file_node != NULL)
                {
                    if((update_file_node->temp_storage_partition_indx == ii) &&
                       (update_file_node->file_strategy == MHSI_CC_FILE_STRATEGY_COLLECT_NOW))
                    {
                        update_file_node->file_strategy = MHSI_CC_FILE_STRATEGY_TO_BE_COLLECTED;
                    }
                    update_file_node = update_file_node->next;
                }
            }
        }

        /* check if atleast one file has been scheduled for now */
        update_file_node = (void *)updation_list->mhsi_file_list.head;
        while(update_file_node != NULL)
        {
            if(update_file_node->file_strategy == MHSI_CC_FILE_STRATEGY_COLLECT_NOW)
            {
                collect_now = true;
                break;
            }
            update_file_node = update_file_node->next;
        }

        status = (true == collect_now)?
                    status: MHSI_INT_STATUS_PARTITION_UNAVAILABLE_NONE_SCHEDULED;
    }

    MHSI_LOG_FN_EXIT(status);

    return (status);
}

/******************************************************************************
 *  Function Name : MHSI_CC_Collection_PU_UpdateUpdatedFilesToCurrentList
 *****************************************************************************/
 /*!
 *  \brief         The collected updated files will be updated to the current list.
 *                 File will be moved to final partition if needed.
 *
 *  \param[in]     current_list - Current MHSI file information
 *  \param[in]     updation_list - Update MHSI file information
 *
 *  \return        Returns the status of the request as MHSI_INT_STATUS.
 *                 posssible values are
 *                 MHSI_INT_STATUS_OK - Request executed successfully.
 *                 MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MHSI_INT_STATUS MHSI_CC_Collection_MM_PU_UpdateUpdatedFilesToCurrentList(
                                                const MHSI_LIST_INFO *current_list,
                                                const MHSI_LIST_INFO *updation_list)
{
    MHSI_CC_FL_FILE_INFO*   updation_file_info;
    MHSI_CC_FL_FILE_INFO*   current_file_info;
    MHSI_CFG_ALL_INFO       *cfg_info;
    MHSI_INT_STATUS         status = MHSI_INT_STATUS_OK;
    uint32_t                available_mem = 0U;
    uint32_t                add_mem_used = 0U;
    MHSI_CC_PARTITION_MEMORY_INFO *current_partition_mem_info; /* This is for current list */
    MHSI_CC_PARTITION_MEMORY_INFO *update_partition_mem_info; /* This is for update list */
    MHSI_CC_PARTITION_MEMORY_INFO *temp_mem_info;
    MHSI_CC_PARTITION_MEMORY_INFO *partition_mem_info;

    MHSI_DECLARE_FUNCTION("MHSI_CC_Collection_MM_PU_UpdateUpdatedFilesToCurrentList");
    MHSI_LOG_FN_ENTRY();

    updation_file_info = (void *)updation_list->mhsi_file_list.head;

        MHSI_LOG_INFO1(("Memory Config for Current List Before PU Replace: "));
        MHSI_CC_Collection_MM_PrintListMemoryStatus(current_list);
        MHSI_LOG_INFO1(("Memory Config for Updation List Before PU Replace: "));
        MHSI_CC_Collection_MM_PrintListMemoryStatus(updation_list);

    /* If enough memory is available to update the updated file to the current list
     * and the current list file is deleted, then update the updated file to the current list
     */
    while(updation_file_info != NULL)
    {
        MHSI_LOG_INFO1(("file name %s file strategy 0x%X file_type 0x%X file_comp %d coll status:%d",
                        updation_file_info->filename,
                        updation_file_info->file_strategy,
                        updation_file_info->file_type,
                        updation_file_info->file_comparison,
                        updation_file_info->file_collection_status));

        if(updation_file_info->file_strategy == MHSI_CC_FILE_STRATEGY_COLLECTED_AND_TO_BE_REPLACED)
        {
            current_file_info = (void *)current_list->mhsi_file_list.head;

            while(current_file_info != NULL)
            {
            /*
                MHSI_LOG_INFO3(("file name %s cdcmps %d coll_sta 0x%X ucol 0x%X udcmps %d ufs %d file_comp %d",
                                current_file_info->filename,
                                current_file_info->file_decmp_strategy,
                                current_file_info->file_collection_status,
                                updation_file_info->file_collection_status,
                                updation_file_info->file_decmp_strategy,
                                updation_file_info->file_strategy,
                                updation_file_info->file_comparison));
*/
                /* This will be problem when movement is supported */
                current_partition_mem_info =
&(f_mhsi_cc_updates_handler.current_list->partitions_list.partition_mem_info[updation_file_info->storage_partition_indx]);
                update_partition_mem_info =
&(f_mhsi_cc_updates_handler.updation_list->partitions_list.partition_mem_info[updation_file_info->temp_storage_partition_indx]);

                MHSI_LOG_INFO1((" Current file name %s file strategy 0x%X file_type 0x%X file_end %d updation file_end %d",
                                current_file_info->filename,
                                current_file_info->file_strategy,
                                current_file_info->file_type,
                                current_file_info->end_date_time,
                                updation_file_info->end_date_time));


                /* Check to Find the file uniquely */
                if((current_file_info->file_type == updation_file_info->file_type) &&
                    (current_file_info->end_date_time == updation_file_info->end_date_time))
                {
                    /*
                     * Update the updated file to current list, if the related file
                     * from the current list is deleted or if the updated file is a
                     * new file to be added in the current list(increase in schedule depth)
                     */
                    if(
                        (!MHSI_IS_STATUS_SET(
                                            current_file_info->file_collection_status,
                                             MHSI_CC_INT_FILE_COLLECTED))||
                        (MHSI_IS_STATUS_SET(
                                    current_file_info->file_collection_status,
                                    MHSI_CC_INT_FILE_DELETED)))
                    {
                        switch(current_file_info->file_type)
                        {
                            case MHSI_INT_FILE_TYPE_STRING:
                            case MHSI_INT_FILE_TYPE_STRING_EXTENSION:
                            case MHSI_INT_FILE_TYPE_STRINGS_STATIC:
                            case MHSI_INT_FILE_TYPE_RICH_META_DATA:
                            case MHSI_INT_FILE_TYPE_RICH_META_DATA_STRING:
                            /* continue to below cases */
                            /*lint -fallthrough*/
                            case MHSI_INT_FILE_TYPE_SERVICE:
                            case MHSI_INT_FILE_TYPE_EVENT:
                            case MHSI_INT_FILE_TYPE_GROUP:
                            case MHSI_INT_FILE_TYPE_CONTENT_EXTENSION:
                            case MHSI_INT_FILE_TYPE_STATIC:
                            case MHSI_INT_FILE_TYPE_EVENT_BINXML:
                            case MHSI_INT_FILE_TYPE_GROUP_BINXML:
                            case MHSI_INT_FILE_TYPE_CONTENT_EXTENSION_BINXML:
                            case MHSI_INT_FILE_TYPE_STATIC_BINXML:
                            case MHSI_INT_FILE_TYPE_CONTENT_BINXML:
                            case MHSI_INT_FILE_TYPE_SERVICE_BINXML:
                            case MHSI_INT_FILE_TYPE_SERVICE_GROUP_BINXML:
                            default:
                            {

                                MHSI_LOG_INFO3(("file name %s cdcmps %d udfilename %s udcmps %d ufs %d",
                                                current_file_info->cmp_storage_filename,
                                                current_file_info->file_decmp_strategy,
                                                updation_file_info->filename,
                                                updation_file_info->file_decmp_strategy,
                                                updation_file_info->file_strategy));

                                MHSI_LOG_INFO1(("Decompress file if needed."));
                                if(MHSI_IS_STATUS_SET(
                                            updation_file_info->file_decmp_strategy,
                                            MHSI_CC_FILE_DECOMPRESSION_INFO_KEEP_ALWAYS_DECOMPRESSED))
                                {
                                MHSI_SET_STATUS(updation_file_info->file_decmp_strategy,
                                                MHSI_CC_FILE_DECOMPRESSION_INFO_DECOMPRESS_AFTER_COLLECTION);

                                    status = MHSI_cc_collection_mm_DecideStorageAndDecompressFile(
                                                                updation_list,
                                                                updation_file_info);
                                    if(status == MHSI_INT_STATUS_OK)
                                    {
                                        update_partition_mem_info->file_storage_memory_used -=
                                                                    updation_file_info->compressed_size;

                                        update_partition_mem_info->file_storage_memory_used +=
                                                                    updation_file_info->decompressed_size;
                                    }
                                    else
                                    {
                                        MHSI_LOG_ERROR(("FAILED to decompress file %s", updation_file_info->filename));
                                    }
                                }

                                if((status == MHSI_INT_STATUS_OK) &&
                                    (updation_file_info->temp_storage_partition_indx != updation_file_info->storage_partition_indx))
                                {
                                    MHSI_LOG_INFO1(("Memory Config for Current List After Updation: "));
                                    MHSI_CC_Collection_MM_PrintListMemoryStatus(f_mhsi_cc_updates_handler.current_list);

                                    /* check if enough memory is available to move decompressed file */
                                    MHSI_CC_Collection_MM_GetPartitionAvaliableMemoryInList(current_list,
                                                                                            updation_file_info->storage_partition_indx,
                                                                                            &available_mem,
                                                                                            &add_mem_used);
                                    if(available_mem >= updation_file_info->compressed_size)
                                    {
                                        MHSI_SET_STATUS(updation_file_info->file_decmp_strategy,
                                        MHSI_CC_FILE_DECOMPRESSION_INFO_MOVE_COMPRESSED);

                                        if(false == MHSI_IS_STATUS_SET(updation_file_info->file_decmp_strategy,
                                            MHSI_CC_FILE_DECOMPRESSION_INFO_TRANSMISSION_NOT_COMPRESSED))
                                        {
                                        if(available_mem >= updation_file_info->decompressed_size)
                                        {
                                            MHSI_SET_STATUS(updation_file_info->file_decmp_strategy,
                                            MHSI_CC_FILE_DECOMPRESSION_INFO_MOVE_DECOMPRESSED);

                                            MHSI_RESET_STATUS(updation_file_info->file_decmp_strategy,
                                                              MHSI_CC_FILE_DECOMPRESSION_INFO_MOVE_COMPRESSED);
                                        }
                                    }
                                    else
                                    {
                                            MHSI_LOG_INFO1(("File %s not compressed, move as is.", updation_file_info->filename));
                                        }
                                    }
                                    else
                                    {
                                        MHSI_LOG_ERROR(("Memory not enough to move file. Aval %d, needed %d",
                                                        available_mem, updation_file_info->compressed_size));
                                    }

                                    MHSI_LOG_INFO1(("Moving file %s from partition %d to %d", updation_file_info->filename,
                                                                                              updation_file_info->temp_storage_partition_indx,
                                                                                              updation_file_info->storage_partition_indx));
                                    /* Move the file to actual partition */

                                    temp_mem_info = MHSI_CC_GET_PARTITION_MEM_INFO(updation_list,
                                                                                   updation_file_info->temp_storage_partition_indx);

                                    partition_mem_info = MHSI_CC_GET_PARTITION_MEM_INFO(
                                                                        updation_list,
                                                                        updation_file_info->storage_partition_indx);

                                    status = MHSI_CC_Collection_MoveFile(updation_file_info,
                                                                         temp_mem_info,
                                                                         partition_mem_info);

                                    if(MHSI_INT_STATUS_OK != status)
                                    {
                                        MHSI_LOG_ERROR(("Failed moving file %s to partition %d",
                                                        updation_file_info->filename,
                                                        updation_file_info->storage_partition_indx));
                                    }
                                }
                                else
                                {
                                    MHSI_LOG_INFO1(("No need to move file."));
                                }

                                if(status == MHSI_INT_STATUS_OK)
                                {
                                    /* Updation List - Once the updated file is updated
                                     * to the current list compressed file size
                                     * needs to be subtracted
                                     */

                                    if(MHSI_IS_STATUS_SET(
                                                 updation_file_info->file_decmp_strategy,
                                                 MHSI_CC_FILE_DECOMPRESSION_INFO_MOVE_COMPRESSED))
                                    {
                                        /*
                                         * Updating Current list variables -
                                         * file_storage_memory_allocated -> decrementing by the decompressed size
                                         *                                  of the file to be replaced in current list
                                         *                               -> incrementing by the decomp size of the
                                         *                                  file replaced
                                        */

                                        current_partition_mem_info->file_storage_memory_allocated -=
                                                                        current_file_info->decompressed_size;

                                        current_partition_mem_info->file_storage_memory_allocated +=
                                                                        updation_file_info->compressed_size;

                                        current_partition_mem_info->file_storage_memory_used +=
                                                                        updation_file_info->compressed_size;
                                    }
                                    else if(MHSI_IS_STATUS_SET(
                                                 updation_file_info->file_decmp_strategy,
                                                 MHSI_CC_FILE_DECOMPRESSION_INFO_MOVE_DECOMPRESSED))
                                    {
                                        current_partition_mem_info->file_storage_memory_allocated -=
                                                                        current_file_info->decompressed_size;

                                        current_partition_mem_info->file_storage_memory_allocated +=
                                                                        updation_file_info->decompressed_size;

                                        current_partition_mem_info->file_storage_memory_used +=
                                                                        updation_file_info->decompressed_size;
                                    }
                                    else
                                    {
                                        MHSI_LOG_INFO1(("File %s not moved.", updation_file_info->filename));

                                        /*
                                         * Updating Current list variables -
                                         * file_storage_memory_allocated -> depending on the startegy
                                         *                                  of the list the memory allocated
                                         *                                  is updated.
                                         *
                                         * file may not have been moved due to two reasons:
                                         * 1) no space or partition not available - do nothing
                                         * 2) file was collected in final destination - compensate memory
                                        */

                                        if(MHSI_IS_STATUS_SET(
                                                current_file_info->file_decmp_strategy,
                                                MHSI_CC_FILE_DECOMPRESSION_INFO_FILE_DECOMPRESSED))
                                        {
                                            if(MHSI_IS_STATUS_SET(
                                                    current_file_info->file_decmp_strategy,
                                                    MHSI_CC_FILE_DECOMPRESSION_INFO_KEEP_ALWAYS_DECOMPRESSED))
                                            {
                                                current_partition_mem_info->file_storage_memory_allocated -=
                                                                            current_file_info->decompressed_size;
                                            }
                                            else
                                            {
                                                current_partition_mem_info->file_storage_memory_allocated -=
                                                                            current_file_info->compressed_size;
                                            }

                                            if(MHSI_IS_STATUS_SET(
                                                    updation_file_info->file_decmp_strategy,
                                                    MHSI_CC_FILE_DECOMPRESSION_INFO_KEEP_ALWAYS_DECOMPRESSED))
                                            {
                                                current_partition_mem_info->file_storage_memory_allocated +=
                                                                            updation_file_info->decompressed_size;
                                                current_partition_mem_info->file_storage_memory_used +=
                                                                            updation_file_info->decompressed_size;

                                            }
                                            else
                                            {
                                                current_partition_mem_info->file_storage_memory_allocated +=
                                                                            updation_file_info->compressed_size;
                                                current_partition_mem_info->file_storage_memory_used +=
                                                                            updation_file_info->compressed_size;
                                            }
                                        }
                                    }


                                    /* If the additonal memory was used for updation,
                                     * the same should be restored back after the replacement is done
                                     */
                                    MHSI_LOG_INFO1(("PU CUrrent list stats"));
                                    MHSI_CC_Collection_MM_PrintListMemoryStatus(f_mhsi_cc_updates_handler.current_list);

                                    /*
                                     * is_memry_used_from_fs_for_updates -> Set if
                                     * the memory is taken from file storage allocated
                                     * is_memry_used_from_add_for_updates - > Set if
                                     * the memory is taken from additional memory
                                     * the priority should always be given to file
                                     * storage memory and then only to additional
                                     * memory when reducing the memory: And also it
                                     * should be considered that it can have a
                                     * problem on the otherside: so WARNED.
                                     */
                                    if(current_partition_mem_info->is_memry_used_from_fs_for_updates)
                                    {
                                        if((current_partition_mem_info->file_storage_memory_allocated -
                                                current_partition_mem_info->file_storage_memory_used) <
                                                    updation_file_info->compressed_size)
                                        {
                                            if(current_partition_mem_info->is_memry_used_from_add_for_updates)
                                            {
                                                current_partition_mem_info->memory_taken_from_additional -=
                                                        (updation_file_info->compressed_size -
                                                            (current_partition_mem_info->file_storage_memory_allocated -
                                                                current_partition_mem_info->file_storage_memory_used));
                                            }
                                            else
                                            {
                                                MHSI_LOG_WARN(("Partial Update exception - memory is neither taken from FS allocated nor from additional memory"));
                                            }
                                        }

                                    }
                                    else
                                    {
                                        current_partition_mem_info->memory_taken_from_additional -=
                                                                updation_file_info->compressed_size;
                                    }

                                    current_file_info->version = updation_file_info->version;

                                    current_file_info->decompressed_size = updation_file_info->decompressed_size;
                                    current_file_info->compressed_size = updation_file_info->compressed_size;

    #ifdef MODULE_TEST_CODE
                                    current_file_info->actual_decompressed_size = updation_file_info->actual_decompressed_size;
                                    current_file_info->actual_compressed_size = updation_file_info->actual_compressed_size;
    #endif
                                    /*
                                     * On Partial Update the segment is re-generated
                                     * hence the start_date_time is modified to the time
                                     * when it is re-generated
                                     */
                                    current_file_info->start_date_time =  updation_file_info->start_date_time;

                                    current_file_info->key_start=  updation_file_info->key_start;
                                    current_file_info->key_end = updation_file_info->key_end;

                                    current_file_info->schema_version=  updation_file_info->schema_version;

                                    current_file_info->char_set = updation_file_info->char_set;

                                    /* copy stored file name to updation list file info */
                                    strcpy(current_file_info->filename,updation_file_info->filename);
                                    strcpy(current_file_info->cmp_storage_filename,updation_file_info->cmp_storage_filename);
                                    strcpy(current_file_info->lang,updation_file_info->lang);

                                    current_file_info->file_handle = updation_file_info->file_handle;

                                    current_file_info->source_type = updation_file_info->source_type;
                                    current_file_info->storage_partition_type = updation_file_info->storage_partition_type;
                                    current_file_info->storage_partition_indx = updation_file_info->storage_partition_indx;
                                    current_file_info->storage_file_system = updation_file_info->storage_file_system;
                                    current_file_info->file_priority = updation_file_info->file_priority;

                                    current_file_info->file_collection_status = updation_file_info->file_collection_status;

                                    current_file_info->file_strategy = MHSI_CC_FILE_STRATEGY_COLLECT_NOW;
                                    current_file_info->file_comparison = MHSI_CC_FILE_COMPARISON_NONE;
                                    current_file_info->qc_access_info = MHSI_CC_QC_FILE_ACCESS_INFO_START;
                                    current_file_info->file_decmp_strategy = updation_file_info->file_decmp_strategy;


                                    updation_file_info->file_strategy =
                                                                        MHSI_CC_FILE_STRATEGY_COLLECTED_AND_REPLACED;

                                    /*
                                     * Once the updated file is replaced, the additional memory should
                                     * be restored back to its original value
                                     * 1. If the updated file size is more than than the current, then
                                     *    the additional memory is used for the collection/replacement, so
                                     *    this should be restored back once the file is updated and replaced
                                     * 2. If the updated file size is lessthan the current, then the
                                     *    additional memory should be updated since the file allocated
                                     *    memory will be reduced by the updated file size
                                     */
                                    MHSI_LOG_INFO3(("Additinal Mem:"
                                                 "additional_mem %u  current_file_size %u updated_file_size %u",
                                                 current_partition_mem_info->additional_memory,
                                                 updation_file_info->decompressed_size,
                                                 current_file_info->decompressed_size));

                                    MHSI_CFG_RetrieveAllInfo(&cfg_info);

                                    /*
                                     * When all the files are kept decompressed, the entire additional
                                     * memory can be considered as free
                                     */
                                    if(current_list->keep_databases_decompressed)
                                    {
                                        if(MHSI_IS_STATUS_SET(
                                                updation_file_info->file_decmp_strategy,
                                                MHSI_CC_FILE_DECOMPRESSION_INFO_KEEP_ALWAYS_DECOMPRESSED))
                                        {
                                            if(updation_file_info->decompressed_size > current_file_info->decompressed_size)
                                            {
                                                current_partition_mem_info->additional_memory -=
                                                                        (updation_file_info->decompressed_size - current_file_info->decompressed_size);
                                            }
                                            else
                                            {
                                                current_partition_mem_info->additional_memory +=
                                                                        (current_file_info->decompressed_size - updation_file_info->decompressed_size);
                                            }
                                        }
                                    }
                                    else
                                    {
                                        /*
                                         * For the config where some of the databases are decompressed on the fly
                                         * as and when required, the reserved memory is considered as maximum of
                                         * two decompressed databases which are kept as compressed
                                         * If there is any change in the decompressed size of the updated database,
                                         * the reserved memory should be re-calculated as the previous databse may have been
                                         * considered for the reserved memory calculation
                                         */
                                        MHSI_CC_Collection_PU_UpdateRecalculateMemoryInCurrentList(
                                                            f_mhsi_cc_updates_handler.current_list);
                                    }

                                    MHSI_LOG_INFO1(("Memory Config for Current List After PU Replace: "));
                                    MHSI_CC_Collection_MM_PrintListMemoryStatus(current_list);
                                    MHSI_LOG_INFO1(("Memory Config for Updation List After PU Replace: "));
                                    MHSI_CC_Collection_MM_PrintListMemoryStatus(updation_list);

                                    MHSI_CC_UpdateFileStatusToClients(current_file_info,
                                                                      MHSI_CC_FILE_COLLECTION_STATUS_COLLECTED);

                                    MHSI_LOG_INFO1(("File %s is replaced in the current",
                                                        current_file_info->filename));

                                    status = MHSI_INT_STATUS_OK;
                                }
                            }
                            break;
                        }
                    }
                    else
                    {
                        MHSI_LOG_INFO3(("The file in the current list is not yet deleted"));
                        status = MHSI_INT_STATUS_NOT_OK;
                    }
                    /* break the loop as file is found */
                    break;
                }
                current_file_info = current_file_info->next;
            }
        }
        updation_file_info = updation_file_info->next;
    }

    MHSI_LOG_FN_EXIT(status);

    return(status);
}


/******************************************************************************
 *  Function Name : MHSI_CC_Collection_MM_GetPartitionAvaliableMemoryInList
 *****************************************************************************/
 /*!
 *  \brief         This function will get the available memory in the partition for the list.
 *
 *  \param[in]     file_list - MHSI file list.
 *  \param[in]     partition_index - The paritition index.
 *  \param[out]    available_memory - available memory
 *  \param[out]    additional_memory_used - additional memory used for decompressing
 *                 the files(the files which are to be kept compressed)
 *
 *  \return        Returns the status of the request as MHSI_INT_STATUS.
 *                 posssible values are
 *                 MHSI_INT_STATUS_OK - Request executed successfully.
 *                 MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *  \pre           directory database version changed, need to collect updated
 *                 files depending on the update type
 *
 *  \post          If enough memory available for collecting some files then
 *                 continue with the acquisition
*****************************************************************************/
MHSI_INT_STATUS MHSI_CC_Collection_MM_GetPartitionAvaliableMemoryInList(
                                                const MHSI_LIST_INFO *file_list,
                                                uint32_t        partition_index,
                                                uint32_t       *available_memory,
                                                uint32_t       *additional_memory_used)
{
    MHSI_INT_STATUS         status                          = MHSI_INT_STATUS_NOT_OK;
    uint32_t                unused_file_storage_memory      = 0U;
    uint32_t                additional_mem_used             = 0U;
    uint32_t                available_free_memory           = 0U;
    MHSI_CC_PARTITION_MEMORY_INFO *partition_mem_info;

    MHSI_DECLARE_FUNCTION("MHSI_CC_Collection_MM_GetPartitionAvaliableMemoryInList");
    MHSI_LOG_FN_ENTRY();

    MHSI_CC_Collection_MM_PrintListMemoryStatus(file_list);

    *additional_memory_used = 0U;
    *available_memory = 0U;

    if(partition_index >= file_list->partitions_list.num_partitions)
    {
        MHSI_LOG_ERROR(("partition_index = %d >= num_partitions %d",
                        partition_index, file_list->partitions_list.num_partitions));
    }
    else
    {
        partition_mem_info = &(file_list->partitions_list.partition_mem_info[partition_index]);

        unused_file_storage_memory =
                ((partition_mem_info->file_storage_memory_allocated) -
                 (partition_mem_info->file_storage_memory_used));

        /*
         * The unused additional memory can be considered avaailable for updation
         * For Config A - the entire additional memory is available
         * For Config B - Some of the addtional memory is available
         */
        (void)SYSTEMUTIL_THR_MutexLock(&g_mhsi_cc_mem_calc_mutex);
        if(partition_mem_info->reserv_addi_mem_used >=
           partition_mem_info->reserved_memory)
        {
            additional_mem_used +=
                ((partition_mem_info->reserv_addi_mem_used) - (partition_mem_info->reserved_memory));
        }
        MHSI_LOG_INFO3(("addi %u addi_used %u res %u res_used %u",
                            partition_mem_info->additional_memory,
                            additional_mem_used,
                            partition_mem_info->reserved_memory,
                            partition_mem_info->reserv_addi_mem_used));

        if(additional_mem_used > 0U)
        {
            available_free_memory = (partition_mem_info->additional_memory - additional_mem_used);

            partition_mem_info->memory_taken_from_additional = available_free_memory;
        }
        else
        {
            available_free_memory = partition_mem_info->additional_memory;
            partition_mem_info->memory_taken_from_additional = available_free_memory;
        }
        (void)SYSTEMUTIL_THR_MutexUnlock(&g_mhsi_cc_mem_calc_mutex);

        MHSI_LOG_INFO3(("unused_file_storage_memory %u additional_mem_used %u available_free_memory %u",
                            unused_file_storage_memory,
                            additional_mem_used,
                            available_free_memory));

        /* if memory is taken from file storage make it as true, so that memory
         * considration will be done for fs first */
        if(unused_file_storage_memory)
        {
            partition_mem_info->is_memry_used_from_fs_for_updates = true;
        }
        else
        {
            partition_mem_info->is_memry_used_from_fs_for_updates = false;
        }

        /* Make memory atken from additional as true, if memory is left in additional */
        if(available_free_memory)
        {
            partition_mem_info->is_memry_used_from_add_for_updates = true;
        }
        else
        {
            partition_mem_info->is_memry_used_from_add_for_updates = false;
        }

        available_free_memory = available_free_memory + unused_file_storage_memory;

        *additional_memory_used = additional_mem_used;

        MHSI_LOG_INFO3(("Total Available free Memory %u additional_mem_used %u",
                            available_free_memory,
                            *additional_memory_used));
    }

    if(available_free_memory > 0U)
    {
        *available_memory = available_free_memory;
        status = MHSI_INT_STATUS_OK;
    }

    MHSI_LOG_FN_EXIT(status);

    return(status);
}

/******************************************************************************
 *  Function Name : MHSI_CC_Collection_MM_FileCollectionCallback
 *****************************************************************************/
 /*!
 *  \brief         This callback will be initiated when a file is collected and
 *                 when multiple partitions are configured.
 *                 Current List : If the strategy is "always keep decompressed",
 *                                decompress the same and delete the compressed
 *                                file. Otherwise retain the file as compressed
 *                                Notify QC that the file is acquired.
 *                                Notify the registered listener
 *                 Update :       Partial Update: Once all the related segments are
 *                                collected , check
 *                              1. if by deleting the same segments(to be replaced) from the
 *                                 acquired, check current list ,will gain enough
 *                                 memory to replace the decompressed segments from the updation list
 *                                 to the current list, then delete the segment from the current list
 *                                 and move the segment from the updation list to the current list
 *                                 if the file from the current ist is not locked by QC.
 *                                 If the current list file is locked by QC, request for releasing the
 *                                 same and move the segment from the updation list to current once released.
 *                              2. if by deleting the same segments(to be replaced) from the current list
 *                                 will not gain enough memory to replace the decompressed segments from the
 *                                 updation list, then check if some files from the current list
 *                                 can be deleted to gain the meory for the replacement
 *
 *  \param[in]     mhsi_list_info - list details from which file is acquired
 *  \param[in]     file_collection_ptr - file details of the acquired file
 *
 *  \pre           MHSI file collection is started and file is collected
 *
 *  \post          file collection status is notified to QC
 *                 In case of update, the next sequence will be decided
 *****************************************************************************/
void MHSI_CC_Collection_MM_FileCollectionCallback(
                    const MHSI_LIST_INFO*       mhsi_list_info,
                    MHSI_CC_FL_FILE_INFO* file_collection_ptr)
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_OK;
    MHSI_CC_PARTITION_MEMORY_INFO *partition_mem_info;

    MHSI_DECLARE_FUNCTION("MHSI_CC_Collection_MM_FileCollectionCallback");
    MHSI_LOG_FN_ENTRY();

    if(file_collection_ptr!= NULL)
    {
        MHSI_LOG_INFO1(("File collection callback arrived for %s", file_collection_ptr->cmp_storage_filename));

        partition_mem_info =
            &(mhsi_list_info->partitions_list.partition_mem_info[file_collection_ptr->temp_storage_partition_indx]);

        if(MHSI_IS_STATUS_SET(file_collection_ptr->file_collection_status,
                              MHSI_CC_INT_FILE_COLLECTED))
        {
            if(!(MHSI_IS_STATUS_SET(file_collection_ptr->file_decmp_strategy,
                            MHSI_CC_FILE_DECOMPRESSION_INFO_TRANSMISSION_NOT_COMPRESSED)))
            {
                MHSI_SET_STATUS(file_collection_ptr->file_decmp_strategy,
                               MHSI_CC_FILE_DECOMPRESSION_INFO_FILE_COMPRESSED);
            }
            /* Notify file collection status only if it is current list */
            if(mhsi_list_info == &f_mhsi_current_file_list_info)
            {
                partition_mem_info->file_storage_memory_used += file_collection_ptr->decompressed_size;

                MHSI_SET_STATUS(file_collection_ptr->file_decmp_strategy,
                    MHSI_CC_FILE_DECOMPRESSION_INFO_DECOMPRESS_AFTER_COLLECTION);
                /* the initial colleciton is by path wise: so you can decompress as it is */
                MHSI_CC_Collection_MM_DecompressBasedOnDecompStrategy(file_collection_ptr);

                MHSI_CC_UpdateFileStatusToClients(file_collection_ptr, MHSI_CC_FILE_COLLECTION_STATUS_COLLECTED);
            }
            else if(mhsi_list_info == &f_mhsi_updates_file_list_info)
            {
                /* Once the updated file is collected, the compressed
                 * size needs to be added to the File Storage Memory Used
                 */

                partition_mem_info->file_storage_memory_used += file_collection_ptr->compressed_size;

                /* for Partial Update: Once all the related segments are acquired, check
                 * 1. if by deleting the same segments(to be replaced) from the current list ,
                 *     will gain enough memory to replace the decompressed segments from the
                 *    updation list to the current list, then delete the segment from the current list
                 *    and move the segment from the updation list to the current list
                 *    if the file from the current ist is not locked by QC.
                 *    If the current list file is locked by QC, request for releasing the
                 *     same and move the segment from the updation list to current once released.
                 * 2. if by deleting the same segments(to be replaced) from the current list
                 *    will not gain enough memory to replace the decompressed segments from the
                 *    updation list, then check if some files from the current list
                 *    can be deleted to gain the meory for the replacement
                 */
                if(MHSI_CC_UPDATION_TYPE_PARTIAL_SCHEDULE_UPDATE ==
                                    f_mhsi_cc_updates_handler.updation_type)
                {
                    MHSI_LOG_INFO1(("File acquired for update list"));

                    /* the calculation has been updated above so no need below statement here */
                    /* partition_mem_info->file_storage_memory_used += file_collection_ptr->compressed_size; */

                    /* for Partial Update: Once all the related segments are acquired, check
                     * 1. if by deleting the same segments(to be replaced) from the current list ,
                     *     will gain enough memory to replace the decompressed segments from the
                     *    updation list to the current list, then delete the segment from the current list
                     *    and move the segment from the updation list to the current list
                     *    if the file from the current ist is not locked by QC.
                     *    If the current list file is locked by QC, request for releasing the
                     *     same and move the segment from the updation list to current once released.
                     * 2. if by deleting the same segments(to be replaced) from the current list
                     *    will not gain enough memory to replace the decompressed segments from the
                     *    updation list, then check if some files from the current list
                     *    can be deleted to gain the meory for the replacement
                     */
                    if(f_mhsi_cc_updates_handler.sequence_index ==
                                        MHSI_CC_UPDATION_STATE_LOADING_UPDATION_LIST)
                    {
                        MHSI_LOG_INFO3(("Updated File collected %s status 0x%X 0x%X",
                                        file_collection_ptr->cmp_storage_filename,
                                        file_collection_ptr->file_collection_status,
                                        &file_collection_ptr->file_collection_status));

                        /* check if the related segments for the file collected, are
                         * already collected or not
                         */
                        status = MHSI_CC_Collection_PU_DecideFilesToBeUpdatedToCurrentList(
                                                f_mhsi_cc_updates_handler.current_list,
                                                f_mhsi_cc_updates_handler.updation_list,
                                                file_collection_ptr);

                        if(status == MHSI_INT_STATUS_OK)
                        {
                            MHSI_LOG_INFO1(("PU Go For Replace"));
                            status = MHSI_CC_Collection_PU_ReplaceUpdatedFilesToCurrentList(
                                                f_mhsi_cc_updates_handler.current_list,
                                                f_mhsi_cc_updates_handler.updation_list);
                        }
                        else if(status == MHSI_INT_STATUS_CURRENT_FILE_LIST_ACQUISITION_NOT_STOPPED)
                        {
                            MHSI_LOG_INFO3(("File Replacement not possible As Current List "
                                            "acquisition has not stopped"));
                        }
                        else
                        {
                            /* Entire segment not yet updated so no action till completed */
                        }
                    }
                }
                else
                {
                    MHSI_LOG_INFO1(("Full schedule update in progress"));

                    status = MHSI_cc_collection_mm_DecideStorageAndDecompressFile(
                                                mhsi_list_info,
                                                file_collection_ptr);
                    if(status == MHSI_INT_STATUS_OK)
                    {
                        partition_mem_info->file_storage_memory_used -=
                                                    file_collection_ptr->compressed_size;

                        partition_mem_info->file_storage_memory_used +=
                                                    file_collection_ptr->decompressed_size;
                    }
                    else
                    {
                        MHSI_LOG_ERROR(("FAILED to decompress file %s", file_collection_ptr->filename));
                    }
                }
            }
            else
            {
                /* To avoid Misra warning (Rule 14.10) */
            }
        }
        else if(MHSI_IS_STATUS_SET(file_collection_ptr->file_collection_status,
                              MHSI_CC_INT_FILE_COLLECTION_FAILED))
        {
            MHSI_LOG_ERROR(("Collection FAILED for %s",file_collection_ptr->filename));
            if(mhsi_list_info == &f_mhsi_current_file_list_info)
            {
                /* Inform the Listener the file collection status as failed only for the current list */
                MHSI_CC_Collection_ScheduleUpdateToListener(
                                  file_collection_ptr,
                                  MHSI_CC_FILE_COLLECTION_STATUS_TIME_OUT,
                                  NULL);
            }
        }
        else
        {
            /* Entire segment not yet updated so no action till completed */
        }
    }

    MHSI_LOG_FN_EXIT(MHSI_INT_STATUS_OK);
}

/******************************************************************************
 *  Function Name : MHSI_CC_Collection_MM_DecompressBasedOnDecompStrategy
 *****************************************************************************/
 /*!
 *  \brief         Decide if file has to be decompressed and decompress if necessary.
 *
 *  \param[in]     file_collection_ptr - The file to be decompressed.
 *
 *  \return        Returns the status of the request as MHSI_INT_STATUS.
 *                 posssible values are
 *                 MHSI_INT_STATUS_OK - File was decompressed if necessary.
 *                 MHSI_INT_STATUS_NOT_OK - Otherwise.
 *****************************************************************************/
MHSI_INT_STATUS MHSI_CC_Collection_MM_DecompressBasedOnDecompStrategy(MHSI_CC_FL_FILE_INFO* file_collection_ptr)

{
    char               decompressed_file_name[MHSI_MAX_FILE_NAME_LENGTH];
    MHSI_INT_STATUS    status = MHSI_INT_STATUS_OK;
    bool               is_decompress_file = true;
    bool               is_storage_file = false;
#if defined(ENABLE_IBSI_SUPPORT) && defined(ENABLE_REF_API_SUPPORT)
    MHSI_CONFIG_STORAGE_INFO storage_cfg_info;
    static char input_file[MHSI_MAX_FILE_NAME_LENGTH];
    static char output_file[MHSI_MAX_FILE_NAME_LENGTH];
#endif
    MHSI_CFG_INFO                   config_info;

    MHSI_DECLARE_FUNCTION("MHSI_CC_Collection_MM_DecompressBasedOnDecompStrategy");
    MHSI_LOG_FN_ENTRY();

    MHSI_LOG_INFO1(("Attempting to De-compress file %s", file_collection_ptr->cmp_storage_filename));

    if((MHSI_IS_STATUS_SET(file_collection_ptr->file_decmp_strategy,
                MHSI_CC_FILE_DECOMPRESSION_INFO_KEEP_ALWAYS_DECOMPRESSED)) &&
       (!MHSI_IS_STATUS_SET(file_collection_ptr->file_decmp_strategy,
                MHSI_CC_FILE_DECOMPRESSION_INFO_FILE_DECOMPRESSED)))
    {
        /*If the file is transmitted by the headend as compressed, then
        * get the decompressed filename, decompress the file and delete the
        * compressed file.
        * If it is not compressed then there is no need to decompress
        */

        MHSI_LOG_INFO1(("Decompression strategy = 0X%X",file_collection_ptr->file_decmp_strategy));

        if(!(MHSI_IS_STATUS_SET(file_collection_ptr->file_decmp_strategy,
                    MHSI_CC_FILE_DECOMPRESSION_INFO_TRANSMISSION_NOT_COMPRESSED)) &&
             (MHSI_IS_STATUS_SET(file_collection_ptr->file_decmp_strategy,
                    MHSI_CC_FILE_DECOMPRESSION_INFO_DECOMPRESS_AFTER_COLLECTION)))
        {
            MHSI_LOG_MIL(("Decompressing File %s, comp_size:%u, dcmp_size:%u",
                            file_collection_ptr->cmp_storage_filename,
                            file_collection_ptr->compressed_size,
                            file_collection_ptr->decompressed_size));
            /* get the decompressed file name  */
            status = MHSI_GetFileName(
                         file_collection_ptr->cmp_storage_filename,
                         file_collection_ptr->temp_storage_partition_indx,
                         decompressed_file_name,
                         is_decompress_file,
                         is_storage_file);

            MHSI_SET_STATUS(file_collection_ptr->file_decmp_strategy,
                  MHSI_CC_FILE_DECOMPRESSION_INFO_FILE_DECOMPRESSING);
            /* File Access Mutex: This Mutex protects the CC
             * collection and QC requests.
             * This should be locked here during first time
             * collection to avoid multilpe requests to zlib
             */
            (void)MHSI_LockFileAcessMutex();

	        MHSI_CFG_RetrieveInfo( MHSI_CONFIG_GET_MHSI_FILE_TYPE ,&config_info);

            /* Decompress the file */
            status = MHSI_CC_FM_DecompressFile(
                       config_info.file_type,
                       file_collection_ptr->storage_file_system,
                       file_collection_ptr->cmp_storage_filename,
                       decompressed_file_name);

#ifdef MODULE_TEST_CODE
            {
                int test_file_size;
                BFS_API_GetFileSize(decompressed_file_name, &test_file_size);
                if(file_collection_ptr->actual_decompressed_size != test_file_size)
                {
                    MHSI_LOG_WARN(("%s Difference in decomp file size: Org %u bfs %u",
                                   decompressed_file_name,
                                   file_collection_ptr->actual_decompressed_size,
                                   test_file_size));
                }
                else
                {
                    MHSI_LOG_INFO1(("%s Sizes are same Org %u BFS %u",
                        decompressed_file_name,
                        file_collection_ptr->actual_decompressed_size,
                        test_file_size));
                }
            }
#endif


            (void)MHSI_UnlockFileAcessMutex();

            MHSI_RESET_STATUS(file_collection_ptr->file_decmp_strategy,
                              MHSI_CC_FILE_DECOMPRESSION_INFO_FILE_DECOMPRESSING);

            if(status!= MHSI_INT_STATUS_OK)
            {
                /* Delete the compressed file */
                MHSI_CC_FM_DeleteFile(file_collection_ptr->storage_file_system,
                                      file_collection_ptr->cmp_storage_filename);
                MHSI_LOG_ERROR(("Decompression failed comp file name %s decomp_status 0x%X\n",
                       file_collection_ptr->cmp_storage_filename,
                       status));
            }
            else
            {
                MHSI_LOG_MIL(("Decompression successful. File %s, comp_size:%u, dcmp_size:%u",
                            file_collection_ptr->cmp_storage_filename,
                            file_collection_ptr->compressed_size,
                            file_collection_ptr->decompressed_size));
                /* if file is collected in its final partition - delete comperssed version*/
                if(file_collection_ptr->temp_storage_partition_indx == file_collection_ptr->storage_partition_indx)
                {
                    /* Delete the compressed file */
                    status = MHSI_CC_FM_DeleteFile(
                           file_collection_ptr->storage_file_system,
                           file_collection_ptr->cmp_storage_filename);

                    MHSI_RESET_STATUS(file_collection_ptr->file_decmp_strategy,
                                      MHSI_CC_FILE_DECOMPRESSION_INFO_FILE_COMPRESSED);
                }
                MHSI_SET_STATUS(file_collection_ptr->file_decmp_strategy,
                                MHSI_CC_FILE_DECOMPRESSION_INFO_FILE_DECOMPRESSED);
            }
        }
        else
        {
            if(MHSI_IS_STATUS_SET(file_collection_ptr->file_decmp_strategy,
                    MHSI_CC_FILE_DECOMPRESSION_INFO_TRANSMISSION_NOT_COMPRESSED))
            {
                MHSI_SET_STATUS(file_collection_ptr->file_decmp_strategy,
                                MHSI_CC_FILE_DECOMPRESSION_INFO_FILE_DECOMPRESSED);
#if defined(ENABLE_IBSI_SUPPORT) && defined(ENABLE_REF_API_SUPPORT)
                (void)MHSI_CFG_RetrieveScheduleStorageInfo(MHSI_CFG_STORAGE_INFO_INDX_RAM,
                                                                               &storage_cfg_info);
                strcpy(input_file, storage_cfg_info.path);
                strcat(input_file,file_collection_ptr->filename);

                strcpy(output_file, storage_cfg_info.path);
                strcat(output_file, storage_cfg_info.dcmp_path);
                strcat(output_file,file_collection_ptr->filename);

               status = MHSI_CC_FM_CopyFile(MHSI_API_STORAGE_FILE_SYSTEM_POSIX_INTERFACE,
                                                          (uint8_t *)input_file, (uint8_t *)output_file,
                                                          MHSI_CC_FILE_SIZE_NOT_AVAILABLE);
#endif
            }
            MHSI_LOG_INFO1(("No need to decompress file now"));
        }

    }
    else if (MHSI_IS_STATUS_SET(file_collection_ptr->file_decmp_strategy,
                MHSI_CC_FILE_DECOMPRESSION_INFO_FILE_DECOMPRESSED))
    {
        MHSI_LOG_INFO1(("File already de-compressed"));
    }
    else
    {
        MHSI_LOG_WARN(("File [%s] meant to be kept compressed",file_collection_ptr->cmp_storage_filename));
    }

    MHSI_LOG_FN_EXIT(status);

    return(status);
}

/******************************************************************************
 *  Function Name : MHSI_CC_Collection_MM_ScheduleRemainingFiles
 *****************************************************************************/
 /*!
 *  \brief         Try and schedule files not yet collected in the list.
 *
 *  \param[in]     file_list - The file list.
 *
 *  \return        Returns the status of the request as MHSI_INT_STATUS.
 *                 posssible values are
 *                 MHSI_INT_STATUS_OK - Atleast one file scheduled.
 *                 MHSI_INT_STATUS_NOT_OK - Otherwise.
 *****************************************************************************/
MHSI_INT_STATUS MHSI_CC_Collection_MM_ScheduleRemainingFiles(MHSI_LIST_INFO *file_list)
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_NOT_OK;

    MHSI_DECLARE_FUNCTION("MHSI_CC_Collection_MM_ScheduleRemainingFiles");
    MHSI_LOG_FN_ENTRY();

    if(MHSI_INT_STATUS_OK ==
            MHSI_cc_collection_mm_DecideFilesToStartCurrentListCollection(
                    file_list))
    {
        MHSI_LOG_INFO3(("Scheduling Remaining Files for collection"));
        status = MHSI_CC_Collection_HandleFirstTimeCollection(file_list);
    }
    else if(MHSI_INT_STATUS_NOT_OK == status)
    {
        MHSI_LOG_WARN(("No pending files to be scheduled for collection"));
    }
    else
    {
        status = MHSI_INT_STATUS_OK;
        MHSI_CC_PARTITION_DynamicPartitionsFinished(false);
    }

    MHSI_LOG_FN_EXIT(status);
    return(status);
}

/******************************************************************************
 *  Function Name : MHSI_CC_Collection_MM_CheckListAndScheduleFiles
 *****************************************************************************/
 /*!
 *  \brief         Try and schedule files not yet collected in the list if already
 *                 scheduled files have been collected.
 *
 *  \param[in]     file_list - The file list.
 *
 *  \return        Returns the status of the request as MHSI_INT_STATUS.
 *                 posssible values are
 *                 MHSI_INT_STATUS_OK - Atleast one file not yet scheduled, was scheduled.
 *                 MHSI_INT_STATUS_NOT_OK - Otherwise.
 *****************************************************************************/
MHSI_INT_STATUS MHSI_CC_Collection_MM_CheckListAndScheduleFiles(MHSI_LIST_INFO *file_list_info)
{
    MHSI_INT_STATUS status= MHSI_INT_STATUS_OK;

    MHSI_DECLARE_FUNCTION("MHSI_CC_Collection_MM_CheckListAndScheduleFiles");
    MHSI_LOG_FN_ENTRY();

    /* if all the currently scheduled files are collected,
       try and schedule remaining files. */
    if((MHSI_CC_LIST_COLLECTION_STATE_COLLECTING == file_list_info->file_list_collection_state) &&
       ((MHSI_CC_LIST_LOADING_STATUS_LOADING_STOPPED == file_list_info->loading_status) ||
        (MHSI_CC_LIST_LOADING_STATUS_LOADING_COMPLETED == file_list_info->loading_status) ||
        (MHSI_CC_LIST_LOADING_STATUS_LOADING_DIRECTORY_DB_COMPLETED == file_list_info->loading_status)))
    {
        status = MHSI_CC_Collection_MM_ScheduleRemainingFiles(file_list_info);
    }
    else
    {
        MHSI_LOG_WARN(("loading status = %d, file_list state = %d",
                       file_list_info->loading_status, file_list_info->file_list_collection_state));
        MHSI_LOG_INFO3(("Not the right time to schedule. Still collecting already scheduled files "));
    }

    MHSI_LOG_FN_EXIT(status);
    return status;
}

/******************************************************************************
 *  Function Name : MHSI_CC_Collection_MM_IsReplaceListRequired
 *****************************************************************************/
 /*!
 *  \brief       Handle partition stopped when updation list is loading
 *
 *  \post        Appropriate action has been taken to stop updation list files collection.
 *****************************************************************************/
MHSI_INT_STATUS MHSI_CC_Collection_MM_IsReplaceListRequired(void)
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_OK;
    uint32_t num_partitions = 0U;
    uint32_t ii;
    MHSI_CC_FL_FILE_INFO *file_node = NULL;
    uint32_t available_memory = 0U;
    uint32_t additional_mem_used = 0U;

    MHSI_DECLARE_FUNCTION("MHSI_CC_Collection_MM_IsReplaceListRequired");
    MHSI_LOG_FN_ENTRY();

    /* move collected files to their final destination.
       if the minimum depth files have been collected ,
       or if the files supposed to go into static partition are colected,
       then go ahead and replace current list.
       else ask QC to stop acces to files to files for partitions that are not available. */

    MHSI_CC_PARTITION_GetNumPartitions(&num_partitions);

    file_node = (void *)f_mhsi_cc_updates_handler.updation_list->mhsi_file_list.head;

    /* for FU:
     * check if all files that are in min depth and in the first partition are collected
     * For PU: check any scheduled files
     */
    while((file_node != NULL))
    {
        MHSI_LOG_WARN(("File %s coll stat 0x%x", file_node->filename,file_node->file_collection_status));

        if(((f_mhsi_cc_updates_handler.updation_type == MHSI_CC_UPDATION_TYPE_FULL_SCHEDULE_UPDATE) &&
            (file_node->file_priority > MHSI_INT_FILE_PRIORITY_LEVEL1_LOW)) ||
           (f_mhsi_cc_updates_handler.updation_type == MHSI_CC_UPDATION_TYPE_PARTIAL_SCHEDULE_UPDATE))
        {
            if((!MHSI_IS_STATUS_SET(file_node->file_collection_status, MHSI_CC_INT_FILE_COLLECTED))&&
               (file_node->file_strategy != MHSI_CC_FILE_STRATEGY_USE_CURRENT_LIST_FILE))
            {
                if((num_partitions - 1U) != file_node->storage_partition_indx)
                {
                    /* if atleast one of the files in other partitions is not collected, can't replace list */
                    status = MHSI_INT_STATUS_NOT_OK;
                    break;
                }
            }
        }
        file_node = file_node->next;
    }

    if(MHSI_INT_STATUS_OK == status)
    {
        MHSI_LOG_WARN(("All files in partition non-update partition collected. Proceed to replace list"));
    }
    else
    {
        MHSI_LOG_WARN(("All files in non-update partition not collected yet... try to move files to final destination"));
        /* Can't replace list. But atleast try to move files to their final destinations. */
        for(ii = 0U; ii < num_partitions; ii++)
        {
            if(MHSI_CC_PARTITION_IsPartitionAvailable(ii))
            {
                MHSI_CC_Collection_MM_GetPartitionAvaliableMemoryInList(
                                                f_mhsi_cc_updates_handler.current_list,
                                                ii,
                                                &available_memory,
                                                &additional_mem_used);

                if(f_mhsi_cc_updates_handler.updation_type == MHSI_CC_UPDATION_TYPE_FULL_SCHEDULE_UPDATE)
                {
                    /* move files to respective partitions as decided by DepthDecider */
                    (void)MHSI_cc_collection_mm_FU_DecideOrUpdateFilesForCollection(
                                                f_mhsi_cc_updates_handler.updation_list,
                                                ii,
                                                available_memory,
                                                true);
                }
                else
                {
                    /* move files to respective partitions as decided by DepthDecider */
                    (void)MHSI_cc_collection_mm_PU_DecideOrUpdateFilesForCollection(
                                                f_mhsi_cc_updates_handler.updation_list,
                                                ii,
                                                available_memory,
                                                true);
                }
            }
            else
            {
                MHSI_LOG_WARN(("Partition %d not available for update",ii));
            }
        }
    }

    MHSI_LOG_FN_EXIT(status);
    return status;
}


/******************************************************************************
 *  Function Name : MHSI_CC_Collection_MM_AddNodeToDeleteFileList
 *****************************************************************************/
 /*!
 *  \brief       Add nodes to deletion list to be deleted later when partition becomes available.
 *
 *  \param[in]   delete_file_list - The file list.
 *  \param[in]   delete_file_node - The file node to be added to the list.
 *
 *  \post        FIle node has been added to the list.
 *****************************************************************************/
void MHSI_CC_Collection_MM_AddNodeToDeleteFileList(MHSI_LIST_INFO       *delete_file_list,
                                                   const MHSI_CC_FL_FILE_INFO *delete_file_node)
{
    MHSI_CC_FL_FILE_INFO* new_file = NULL;
    bool                  add_node_infront = true;

    MHSI_DECLARE_FUNCTION("MHSI_CC_Collection_MM_AddNodeToDeleteFileList");
    MHSI_LOG_FN_ENTRY();

    delete_file_list = delete_file_list;

    if(delete_file_node != NULL)
    {
        MHSI_LOG_INFO1(("pop a node"));
        /* Pop a new node from free file collection list */
        new_file =
            (g_free_mhsi_file_collection_info.Pop)(&g_free_mhsi_file_collection_info);

        if(new_file != NULL)
        {
            strcpy(new_file->filename,delete_file_node->filename);
            strcpy(new_file->lang,delete_file_node->lang);
            strcpy(new_file->cmp_storage_filename, delete_file_node->cmp_storage_filename);
            new_file->version = delete_file_node->version;
            new_file->decompressed_size = delete_file_node->decompressed_size;
            new_file->compressed_size = delete_file_node->compressed_size;
            new_file->model_id = delete_file_node->model_id;
            new_file->file_type = delete_file_node->file_type;
            new_file->key_start = delete_file_node->key_start;
            new_file->key_end = delete_file_node->key_end;
            new_file->schema_version = delete_file_node->schema_version;
            new_file->char_set = delete_file_node->char_set;
            new_file->file_handle = delete_file_node->file_handle;
            new_file->file_collection_status = delete_file_node->file_collection_status;
            new_file->file_comparison = delete_file_node->file_comparison;
            new_file->qc_access_info = delete_file_node->qc_access_info;
            new_file->start_date_time = delete_file_node->start_date_time;
            new_file->end_date_time = delete_file_node->end_date_time;
            new_file->file_strategy = delete_file_node->file_strategy;
            new_file->file_priority = delete_file_node->file_priority;
            new_file->source_type = delete_file_node->source_type;
            new_file->storage_partition_type = delete_file_node->storage_partition_type;
            new_file->temp_storage_partition_indx = delete_file_node->temp_storage_partition_indx;
            new_file->storage_partition_indx = delete_file_node->storage_partition_indx;
            new_file->storage_file_system = delete_file_node->storage_file_system;
            new_file->file_decmp_strategy = delete_file_node->file_decmp_strategy;

            MHSI_LOG_INFO1(("pop a node"));

            delete_file_list->mhsi_file_list.Add(&(delete_file_list->mhsi_file_list), (void*)new_file, add_node_infront);

            MHSI_LOG_INFO1(("Added File %s to Delete File list", delete_file_node->filename));
        }
    }

#ifdef TEST_CODE
    printfileloaderlist(delete_file_list);
#endif /* TEST_CODE */
    MHSI_LOG_FN_EXIT(MHSI_INT_STATUS_OK);
}

/******************************************************************************
 *  Function Name : MHSI_CC_Collection_MM_HandlePartitionForcedUnavailable
 *****************************************************************************/
 /*!
 *  \brief       Handle partition forced un-available.
 *
 *  \post        Appropriate action has been taken.
 *****************************************************************************/
void MHSI_CC_Collection_MM_HandlePartitionForcedUnavailable(uint32_t partition_index)
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_NOT_OK;
    MHSI_CC_FL_FILE_INFO*   collection_file_pointer;
    bool                    is_collection_stop = false;

    MHSI_DECLARE_FUNCTION("MHSI_CC_Collection_MM_HandlePartitionForcedUnavailable");
    MHSI_LOG_FN_ENTRY();

    if(f_mhsi_cc_updates_handler.updates_during_updates_list != NULL)
    {
        MHSI_LOG_INFO1(("Updates during Updates in progress. Nothing to do"));
    }
    else
    {
        if(f_mhsi_current_file_list_info.loading_status == MHSI_CC_LIST_LOADING_STATUS_LOADING_FILES)
        {
            MHSI_LOG_WARN(("Current list is loading. Attempting to stop for partition %d",partition_index));
            collection_file_pointer = (void *)(f_mhsi_current_file_list_info.mhsi_file_list.head);

            while(collection_file_pointer != NULL)
            {
                if((collection_file_pointer->temp_storage_partition_indx == partition_index) &&
                   (collection_file_pointer->file_strategy == MHSI_CC_FILE_STRATEGY_COLLECT_NOW))
                {
                    is_collection_stop = true;
                    /* if atleaset one file is supposed to go into this partition, stop all files acquisition.
                       for partitions that are still available, files will be scheduled when
                       FILE_LOADER_STOPPED arrives*/
                    status = MHSI_CC_fileloader_StopFilesAcquisition(&f_mhsi_current_file_list_info,
                                                                     false);
                    break;
                }
                collection_file_pointer = collection_file_pointer->next;
            }

            if((true == is_collection_stop) &&
               (MHSI_INT_STATUS_NOT_OK == status))
            {
                MHSI_LOG_ERROR(("Failed to stop collection for current list files on partition %d", partition_index));
            }
        }

        if(f_mhsi_updates_file_list_info.loading_status == MHSI_CC_LIST_LOADING_STATUS_LOADING_FILES)
        {
            MHSI_LOG_WARN(("Update list is loading. Attempting to stop for partition %d",partition_index));

            collection_file_pointer = (void *)(f_mhsi_updates_file_list_info.mhsi_file_list.head);

            while(collection_file_pointer != NULL)
            {
                if((collection_file_pointer->temp_storage_partition_indx == partition_index) &&
                   (collection_file_pointer->file_strategy == MHSI_CC_FILE_STRATEGY_COLLECT_NOW))
                {
                    is_collection_stop = true;
                    /* if atleaset one file is supposed to go into this partition, stop all files acquisition.
                       for partitions that are still available, files will be scheduled when
                       FILE_LOADER_STOPPED arrives*/
                    status = MHSI_CC_fileloader_StopFilesAcquisition(&f_mhsi_updates_file_list_info,
                                                                     false);
                    break;
                }
                collection_file_pointer = collection_file_pointer->next;
            }

            if((true == is_collection_stop) &&
               (MHSI_INT_STATUS_NOT_OK == status))
            {
                MHSI_LOG_ERROR(("Failed to stop collection for update list files on partition %d", partition_index));
            }
        }

        /* if no files were scheduled in the partition or if the all collection was stopped,
           we can notify from here.
           if file loader will reply async, it will be handled there*/
        if((false == is_collection_stop) ||
           (MHSI_INT_STATUS_OK == status))
        {
            status = MHSI_INT_STATUS_OK;
            MHSI_CC_PARTITION_DynamicPartitionsFinished(true);
        }
    }
    MHSI_LOG_FN_EXIT(0);
}

/******************************************************************************
 *  Function Name : MHSI_CC_Collection_MM_HandlePartitionAvailable
 *****************************************************************************/
 /*!
 *  \brief       Handle partition un-available.
 *
 *  \post        Appropriate action has been taken.
 *****************************************************************************/
void MHSI_CC_Collection_MM_HandlePartitionAvailable(uint32_t partition_index)
{
    MHSI_DECLARE_FUNCTION("MHSI_CC_Collection_MM_HandlePartitionAvailable");
    MHSI_LOG_FN_ENTRY();

    /* Delete all files in the deletion list that belong to this partition. */
    (void)MHSI_cc_collection_mm_DeleteFilesInPartitionFromList(&f_mhsi_cc_delete_file_list_info,
                                                               partition_index);
    /*
    * if no updates is in progress - Schedule eny remaining files in the current list if necessary.
    * We are sure full updates will be completed before we notify disk finished in case a partition
    * was made unavailable during updation.
    */
    if((f_mhsi_cc_updates_handler.sequence_index == MHSI_CC_UPDATION_STATE_INITIAL) ||
        (f_mhsi_cc_updates_handler.sequence_index == MHSI_CC_UPDATION_STATE_END))
    {
        MHSI_CC_Collection_MM_CheckListAndScheduleFiles(&f_mhsi_current_file_list_info);
    }
    else
    {
       /* This can happen only if all files to be stored in 'Update partition(dusk)'
        * during a partial update have not been acquired yet due to the partition
        * not being available.
        */
        MHSI_LOG_WARN(("f_mhsi_cc_updates_handler.sequence_index = %d",f_mhsi_cc_updates_handler.sequence_index));
        if((f_mhsi_cc_updates_handler.sequence_index == MHSI_CC_UPDATION_STATE_WAITING_FOR_PARTITION_AVAILABLE) &&
           (f_mhsi_cc_updates_handler.partial_update_sub_sequence_index ==
                          MHSI_CC_UPDATION_STATE_INITIAL))
        {
            f_mhsi_cc_updates_handler.sequence_index =
                                    MHSI_CC_UPDATION_STATE_DECIDE_UPDATE_LIST_LOADING_WITH_FREE_MEMORY;
            MHSI_CC_Collection_HandleUpdationSequences();
        }
    }
    MHSI_LOG_FN_EXIT(0);
}

/******************************************************************************
 *  Function Name : MHSI_CC_Collection_MM_HandlePartitionUnavailable
 *****************************************************************************/
 /*!
 *  \brief       Handle partition available.
 *
 *  \post        Appropriate action has been taken.
 *****************************************************************************/
void MHSI_CC_Collection_MM_HandlePartitionUnavailable(uint32_t partition_index)
{
    MHSI_DECLARE_FUNCTION("MHSI_CC_Collection_MM_HandlePartitionUnavailable");
    MHSI_LOG_FN_ENTRY();

    MHSI_LOG_FN_EXIT(0);
}


/******************************************************************************
 *  Function Name : MHSI_CC_Collection_MoveFile
 *****************************************************************************/
 /*!
 *  \brief       Move file from temp partition to final storage partition.
 *
 *  \param[in]     file_info - The file info.
 *
 *  \return        Returns the status of the request as MHSI_INT_STATUS.
 *                 posssible values are
 *                 MHSI_INT_STATUS_OK - FIle was moved
 *                 MHSI_INT_STATUS_NOT_OK - Otherwise.
 *****************************************************************************/
MHSI_INT_STATUS MHSI_CC_Collection_MoveFile(MHSI_CC_FL_FILE_INFO *file_info,
                                            MHSI_CC_PARTITION_MEMORY_INFO *temp_storage_partition,
                                            MHSI_CC_PARTITION_MEMORY_INFO *storage_partition)
{
    bool is_decompressed = false;
    bool delete_decompressed = false;
    char src_file_name[MHSI_MAX_FILE_NAME_LENGTH];
    char dst_file_name[MHSI_MAX_FILE_NAME_LENGTH];
    char other_file_to_delete[MHSI_MAX_FILE_NAME_LENGTH];
    char temp_storage_file[MHSI_MAX_FILE_NAME_LENGTH];
    uint32_t file_size = 0U;
    uint32_t old_partition_indx = 0U;
    MHSI_INT_STATUS status = MHSI_INT_STATUS_OK;

    MHSI_DECLARE_FUNCTION("MHSI_CC_Collection_MoveFile");
    MHSI_LOG_FN_ENTRY();


    if(((MHSI_IS_STATUS_SET(file_info->file_decmp_strategy,
                          MHSI_CC_FILE_DECOMPRESSION_INFO_MOVE_DECOMPRESSED))||
       (MHSI_IS_STATUS_SET(file_info->file_decmp_strategy,
                          MHSI_CC_FILE_DECOMPRESSION_INFO_MOVE_COMPRESSED))) &&
       (file_info->temp_storage_partition_indx != file_info->storage_partition_indx))
    {
        /* if file was already decompressed after collection
           move the decompressed version if possible, else move compressed*/
        if(MHSI_IS_STATUS_SET(file_info->file_decmp_strategy,
                              MHSI_CC_FILE_DECOMPRESSION_INFO_FILE_DECOMPRESSED))
        {
            if(MHSI_IS_STATUS_SET(file_info->file_decmp_strategy,
                                  MHSI_CC_FILE_DECOMPRESSION_INFO_MOVE_DECOMPRESSED))
            {
                MHSI_LOG_INFO3((" Moving decompresed version of %s", file_info->filename));

                is_decompressed = true;

                MHSI_RESET_STATUS(file_info->file_decmp_strategy,
                                  MHSI_CC_FILE_DECOMPRESSION_INFO_FILE_COMPRESSED);

            }
        }

        if(MHSI_IS_STATUS_SET(file_info->file_decmp_strategy,
                              MHSI_CC_FILE_DECOMPRESSION_INFO_MOVE_COMPRESSED))
        {
            MHSI_LOG_INFO3((" Moving compresed version of %s", file_info->filename));

            delete_decompressed = true;

            /* move compressed file */
            is_decompressed = false;

            MHSI_RESET_STATUS(file_info->file_decmp_strategy,
                              MHSI_CC_FILE_DECOMPRESSION_INFO_FILE_DECOMPRESSED);

        }


        if(is_decompressed)
        {
            file_size = file_info->decompressed_size;
        }
        else
        {
            file_size = file_info->compressed_size;
        }


        /* destination storage filename may have a different path than the src path.
           Hence always generate it*/

        MHSI_GetFileName(file_info->filename,
                         file_info->storage_partition_indx,
                         temp_storage_file,
                         false,
                         true);

        MHSI_GetFileName(temp_storage_file,
                         file_info->storage_partition_indx,
                         dst_file_name,
                         is_decompressed,
                         false);

        if(is_decompressed)
        {
            /* moving decompressed file - generate decompreessed filename .*/
            MHSI_GetFileName(file_info->cmp_storage_filename,
                             file_info->temp_storage_partition_indx,
                             src_file_name,
                             is_decompressed,
                             false);
        }
        else
        {
            /* movng compressed - no need to generate */
            strncpy(src_file_name,file_info->cmp_storage_filename,sizeof(src_file_name));
        }

        MHSI_LOG_INFO1(("Moving file from %s to %s", src_file_name, dst_file_name));

        status = MHSI_CC_FM_CopyFile(file_info->storage_file_system,
                                     (uint8_t *)src_file_name,
                                     (uint8_t *)dst_file_name,
                                     file_size);

        if(status != MHSI_INT_STATUS_OK)
        {
            MHSI_LOG_ERROR(("MHSI_CC_FM_CopyFile FAILED"));
        }
        else
        {
            /* since the file has been moved to its final destination,
               make both of its storage indexes the same. */
            old_partition_indx = file_info->temp_storage_partition_indx;
            file_info->temp_storage_partition_indx = file_info->storage_partition_indx;

            /* delete the source file. */
            status = MHSI_CC_FM_DeleteFile(file_info->storage_file_system, src_file_name);

            strncpy(other_file_to_delete,file_info->cmp_storage_filename,sizeof(other_file_to_delete));

            /* update the compressed storage file name. */
            strncpy(file_info->cmp_storage_filename, temp_storage_file, sizeof(temp_storage_file));

            strncpy(temp_storage_file,other_file_to_delete,sizeof(other_file_to_delete));
        }

        /* if compressed version of the file was moved */
        if(MHSI_INT_STATUS_OK == status)
        {
            MHSI_LOG_INFO3(("Deleting de-compressed/compressed version of file %s, partition %d, delete_decmp %d",
                            file_info->filename,
                            old_partition_indx,
                            delete_decompressed));

            MHSI_GetFileName(temp_storage_file,
                             old_partition_indx,
                             other_file_to_delete,
                             delete_decompressed,
                             false);

            if(MHSI_INT_STATUS_OK  != MHSI_CC_FM_DeleteFile(file_info->storage_file_system, temp_storage_file))
            {
                MHSI_LOG_WARN(("Failed to delete %s",temp_storage_file));
            }

            temp_storage_partition->file_storage_memory_used -= file_info->decompressed_size;
            temp_storage_partition->file_storage_memory_used -= file_info->compressed_size;

            if(is_decompressed)
            {
                storage_partition->file_storage_memory_used += file_info->decompressed_size;
            }
            else
            {
                storage_partition->file_storage_memory_used += file_info->compressed_size;
            }
        }

        MHSI_LOG_MIL(("Moved file from %s to %s", src_file_name, dst_file_name));
    }
    else
    {
        MHSI_LOG_INFO1(("No need to move."));
    }

    MHSI_LOG_FN_EXIT(status);
    return(status);
}

/******************************************************************************
 *  Function Name : MHSI_CC_Collection_MM_PrintListMemoryStatus
 *****************************************************************************/
 /*!
 *  \brief       Printf memory status of list in all partitions
 *****************************************************************************/
void MHSI_CC_Collection_MM_PrintListMemoryStatus(const MHSI_LIST_INFO *file_list)
{
    uint32_t ii;

    MHSI_DECLARE_FUNCTION("MHSI_CC_Collection_MM_PrintListMemoryStatus");
    MHSI_LOG_FN_ENTRY();

    for(ii = 0U; ii < file_list->partitions_list.num_partitions; ii++)
    {
        MHSI_LOG_INFO3(("PARTITION %d MEMORY STATS:", ii));
        MHSI_LOG_INFO3(("file_storage_memory_allocated = %d, file_storage_memory_used = %d, reserved_memory = %d",
                        file_list->partitions_list.partition_mem_info[ii].file_storage_memory_allocated,
                        file_list->partitions_list.partition_mem_info[ii].file_storage_memory_used,
                        file_list->partitions_list.partition_mem_info[ii].reserved_memory));

        MHSI_LOG_INFO3(("additional_memory = %d, reserv_addi_mem_used = %d, memory_taken_from_additional = %d",
                        file_list->partitions_list.partition_mem_info[ii].additional_memory,
                        file_list->partitions_list.partition_mem_info[ii].reserv_addi_mem_used,
                        file_list->partitions_list.partition_mem_info[ii].memory_taken_from_additional));

         MHSI_LOG_INFO3(("max_cmp_segment_size = %d, is_memry_used_from_add_for_updates = %d, is_memry_used_from_fs_for_updates = %d",
                        file_list->partitions_list.partition_mem_info[ii].max_cmp_segment_size,
                        file_list->partitions_list.partition_mem_info[ii].is_memry_used_from_add_for_updates,
                        file_list->partitions_list.partition_mem_info[ii].is_memry_used_from_fs_for_updates));
    }

    MHSI_LOG_FN_EXIT(0);
}
