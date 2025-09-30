/*  ================================================================================================
	Copyright © 2014-2017 by Cisco Systems, Inc. All rights reserved
    ================================================================================================
    Product Name:       Videoguard DRM
    Component Name:     DRM Agent

    @brief              Platform Abstraction Layer [PAL] header file for initializing the access of
	                    VGDRM to File system
	============================================================================================= */

#ifndef H_PAL_FS
#define H_PAL_FS

#include <stdint.h>
#include "pal_common.h" /* for PAL_STATUS */

/**
* @mainpage external interface
*
* @version 1.0.1
*
* @file pal_fs.h 
*
* @brief Platform Abstraction Layer [PAL] header file for handling File System access.
*
* This file contains the definitions and functions implemented by platform owners for the usage of the VideoGuard
* DRM Client when accessing the file system.
*/

/** @addtogroup PAL_FS_InterfaceControl INTERFACE CONTROL CLASS
*@{
*/
#ifdef __cplusplus
extern "C"
{
#endif

/*===========================================================================*/
/**  @brief returns a partition name path and size for the use of VGDRM.
*     VGDRM may call this API multiple times for the same partition during running
*     Assumption The partition in this context does not necessarily mean that the disk
*     is partitioned and is used to distinguish VGDRM data storage from other data
*
*   @param[in] partition_name - Pointer to an ASCIIZ string that is the name of the partition. For VGDRM, this will be “DRM_DATA” 
*   @param[in] path_size - The size of the callers buffer for the path output parameter
*
*   @param[out] path - Pointer to a buffer for the ASCIIZ string that is the root path for files in the partition
*
*   @retval #PAL_STATUS_OK if the operation completed successfully, or
*   @retval #PAL_STATUS_FAIL if the operation failed
*/
/*------------------------------------------------------------------------------------*/
int32_t PAL_FS_GetPartitionPath (const char *partition_name, char *path, size_t path_size);

#ifdef __cplusplus
}
#endif
/** @}
* End of PAL_FS_InterfaceControl group belonging
**/

#endif /* H_PAL_FS */
