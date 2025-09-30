/* ================================================================================================
    Copyright © 2018-2019 by Synamedia. All rights reserved
   ================================================================================================

   Product Name:       Videoguard DRM
   Component Name:     DRM Agent

   @brief              Platform Abstraction Layer [PAL] header file for accessing Non Volatile Memory
   ============================================================================================= */

#ifndef PAL_NV_MEM_H
#define PAL_NV_MEM_H

#include <stdint.h>
#include "pal_common.h" /* for PAL_STATUS */

/**
* @mainpage external interface
*
*
* @version 1.0.1
*
*
* @file pal_nv_mem.h

* @brief Platform Abstraction Layer [PAL] header file for accessing Non Volatile Memory on the platform.

*
* This file contains the definitions and functions implemented by platform owners for the usage of the VideoGuard DRM Client when accessing the Non Volatile memory.
*
*/

/** @addtogroup PAL_NV_InterfaceControl INTERFACE CONTROL CLASS
*@{
*/
#ifdef __cplusplus
extern "C"
{
#endif

#define PAL_NV_PARTITION_TYPE_DRM_INFO  1  /*!< @brief Non Volatile Memory partition for storing DRM info */

/*===========================================================================*/
/** @brief initializes an non-volatile memory partition for the use of VGDRM.
*   @param[in] partition_size -  The size in bytes of the partition needed by VGDRM
*   @param[in] partition_type -  The type of the partition used by VGDRM Client.
*                                supported values:
*                                PAL_NV_PARTITION_TYPE_DRM_INFO
*   @param[in] partition_flags - A bitmap of flags used by VGDRM Client to specify attributes
*                                of the partition. Currently not used and should be set to zero
*   @param[out] p_partition_handle - Pointer to the handle number of the new partition
*   @retval #PAL_STATUS_OK if the operation completed successfully, or
*   @retval #PAL_STATUS_FAIL if the operation failed
*/
int32_t PAL_NV_OpenPartition(uint32_t      partition_size,
                             int32_t         partition_type,
                             uint32_t        partition_flags,
                             uint32_t        *p_partition_handle);

/*===========================================================================*/
/** @brief write data in an non-volatile memory partition.
*   @param[in] partition_handle - The handle number of the partition
*   @param[in] length - The length in bytes of the data to be written in the partition
*   @param[in] offset - The relative location (in bytes) in the partition at where the data is to be written
*   @param[in] p_data - Pointer to the data which is to be copied to the partition
*   @note Assumption: If the length of the requested data is more than the range between the
*         given offset and the partition total size then no data will be read.
*
*   @retval #PAL_STATUS_OK if the operation completed successfully, or
*   @retval #PAL_STATUS_FAIL if the operation failed or wrong handle
*   @retval #PAL_STATUS_INVALID_ARGUMENT if null p_data, length or offset or their combination is out of partition range
*/
int32_t PAL_NV_WriteData(uint32_t      partition_handle,
                         uint32_t        length,
                         uint32_t        offset,
                         uint8_t         *p_data);

/*===========================================================================*/
/** @brief read data from an non-volatile memory partition.
*   @param[in] partition_handle - The handle number of the partition
*   @param[in] length - The length of the data to be read from the partition
*   @param[in] offset - The relative location in the partition from where the data is to be read
*   @param[out] p_data - The address at which the data from the partition is to be copied to
*   @note Assumption: If the length of the requested data is more than the range between the
*         given offset and the partition total size then no data will be read.
*
*   @retval #PAL_STATUS_OK if the operation completed successfully, or
*   @retval #PAL_STATUS_FAIL if the operation failed or wrong handle
*   @retval #PAL_STATUS_INVALID_ARGUMENT if null p_data, length or offset or their combination is out of partition range
*/
int32_t PAL_NV_ReadData(uint32_t   partition_handle,
                        uint32_t    length,
                        uint32_t    offset,
                        uint8_t     *p_data);

/*===========================================================================*/
/** @brief unmount a non-volatile memory partition which was used by the VGDRM.
*   @param[in] partition_handle - The handle number of the partition
*   @retval #PAL_STATUS_OK if the operation completed successfully, or
*   @retval #PAL_STATUS_FAIL if the operation failed
*   @retval #PAL_STATUS_INVALID_ARGUMENT if the handle number is wrong
*/
int32_t PAL_NV_ClosePartition(uint32_t partition_handle);

#ifdef __cplusplus
}
#endif
/** @}
* End of PAL_NV_InterfaceControl group belonging
**/

#endif
