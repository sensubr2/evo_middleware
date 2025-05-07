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
*  File Name           :mhsi_cc_disk.h
*  Author              :Shreyas R
*  Originated          :14/02/2012
*
*  Description         :Managing disk state.
*                       Notifying CC of disk state.
*                       Notifying clients of disk usage
*
******************************************************************************/

#ifndef __INC_DISK_INT_MHSI__
#define __INC_DISK_INT_MHSI__

#ifdef __cplusplus
extern "C" {
#endif

#include "apimhsi.h"
#include "mhsi_cfg.h"

/******************************************************************************
##############################################################
#                       Typedefs and Defines                 #
##############################################################
******************************************************************************/

/*!
 * \brief individual Partition info
 */
typedef struct MHSI_CC_PARTITION_INFO_TAG
{
    MHSI_API_PARTITION_STATE state;
    MHSI_API_PARTITION_USAGE usage;
    MHSI_API_STORAGE_PARTITION_TYPE type;
}MHSI_CC_PARTITION_INFO;


#define MHSI_CC_PARTITION_MAX_NUM_USAGE_LISTENERS    (5U)


/******************************************************************************
##############################################################
#                               Function prototypes.                          #
##############################################################
******************************************************************************/
/*! \ingroup mhsi_cc_disk_handler
 * @{
 */

bool MHSI_CC_PARTITION_IsPartitionAvailable(uint32_t indx);

void MHSI_CC_PARTITION_SetClearOnAvailable(uint32_t indx);

void MHSI_CC_PARTITION_SetUsageAndNotify(uint32_t indx,
                                         MHSI_API_PARTITION_USAGE   usage);

void MHSI_CC_PARTITION_GetNumPartitions(uint32_t *num_partitions);

MHSI_INT_STATUS MHSI_CC_PARTITION_GetPartitionInfo(uint32_t indx,
                                                   MHSI_CC_PARTITION_INFO *partition_info);

MHSI_INT_STATUS MHSI_CC_PARTITION_SetState(uint32_t indx,
                                           MHSI_API_PARTITION_STATE state);

MHSI_INT_STATUS MHSI_CC_PARTITION_UpdateInfo(uint32_t partition_indx,
                                             MHSI_API_PARTITION_STATE state);

MHSI_INT_STATUS MHSI_CC_PARTITION_AddUsageListener(MHSI_API_PARTITION_USAGE_LISTENER  listener);

MHSI_INT_STATUS MHSI_CC_PARTITION_RemoveUsageListener(MHSI_API_PARTITION_USAGE_LISTENER  listener);

MHSI_INT_STATUS MHSI_CC_PARTITION_SetPartitions(const MHSI_CONFIG_STORAGE *storage_partition_info);

void MHSI_CC_PARTITION_RequestAllPartitions(void);

void MHSI_CC_PARTITION_DynamicPartitionsFinished(bool only_forced);

void MHSI_CC_PARTITION_DumpDetails(void);

/*! @} */

#endif /* __INC_DISK_INT_MHSI__ */

