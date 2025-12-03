/*****************************************************************************
*  Copyright (c) 2021  : SYNAMEDIA
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in SYNAMEDIA Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : dai-sdk
*  Task/Module Name    : dai-sdk-mpl-evolution/iris-mpl-ext-fs
*  File Name           : iris-mpl-ext-fs-internal.h
*  Author              :
*  Originated          :
*  Description         : Internal Defines for DAI-MPL-EXT-FS Evo MPL Layer
*
******************************************************************************/

#ifndef _IRIS_MPL_EXT_FS_INTERNAL_H_
#define _IRIS_MPL_EXT_FS_INTERNAL_H_


/******************************************************************************
 *  INCLUDES                                                                  *
 ******************************************************************************/
#include "iris-mpl-common-types.h"
#include "iris-impl-types.h"
#include "iris-mpl-ext-fs.h"

/* Add C Linkage if compiling with a C++ compiler */
#ifdef __cplusplus
extern "C" {
#endif

/******************************************************************************/

/**
 * @IRIS_MPL_EXT_FS_INTERNAL
 *
 *
 * @{
 */


/******************************************************************************
 *  TYPEDEFS AND MACROS                                                       *
 ******************************************************************************/

#define IRIS_FS_BASE_PATH_WITH_IRIS_BASE "iris"
#define IRIS_FS_BASE_PATH_WITH_SLASH "iris/"

/******************************************************************************
 *  Function Name : IRIS_MPL_EXT_FS_Init
 *****************************************************************************/
IRIS_MPL_STATUS IRIS_MPL_EXT_FS_Init (void);

/******************************************************************************
 *  Function Name : IRIS_MPL_EXT_FS_Term
 *****************************************************************************/
IRIS_MPL_STATUS IRIS_MPL_EXT_FS_Term (void);

/******************************************************************************
 *  Function Name : iris_flash_fs_UpdateStorageUsedSize
 *****************************************************************************/
IRIS_MPL_EXT_FS_STATUS iris_flash_fs_CheckAndCreateAllocationFiles (void);

/** @} IRIS_MPL_EXT_FS_INTERNAL */

#ifdef __cplusplus
}
#endif


#endif /* #ifndef _IRIS_MPL_EXT_FS_INTERNAL_H_ */

