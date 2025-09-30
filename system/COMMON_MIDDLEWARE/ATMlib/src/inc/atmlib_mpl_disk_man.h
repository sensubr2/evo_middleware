/*****************************************************************************\
Copyright (c) NDS Limited 2005

P R O P R I E T A R Y & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
*/
/*****************************************************************************\
 \Purpose: 
\*****************************************************************************/

#ifndef _ATMLIB_MPL_DISK_MAN_H_
#define _ATMLIB_MPL_DISK_MAN_H_

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include "nds/xstd.h"
#include "system_common.h"

/* project include files */
#include "atmlib_api.h"
#include "atmlib_common.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/** @brief The API status defines */
#define ATMLIB_MPL_DISK_MAN_STATUS_OK			SYSTEM_MAKE_COMPONENT_STATUS(ATM_COMP_ID, E_ATMLIB_IF_INT_ID_MPL_DISK_MAN, SEVERITY_NONE, 0) 
												/*!< @brief Success status for ATMLIB_MPL_CAT_API */
#define ATMLIB_MPL_DISK_MAN_STATUS_ERROR		SYSTEM_MAKE_COMPONENT_STATUS(ATM_COMP_ID, E_ATMLIB_IF_INT_ID_MPL_DISK_MAN, SEVERITY_SEVERE, 3)
												/*!< @brief General error status for ATMLIB_MPL_CAT_API */
#define ATMLIB_MPL_DISK_MAN_STATUS_NOT_INIT		SYSTEM_MAKE_COMPONENT_STATUS(ATM_COMP_ID, E_ATMLIB_IF_INT_ID_MPL_DISK_MAN, SEVERITY_SEVERE, 5)
												/*!< @brief The ATMLIB_MPL_CAT is not initialized */
/** @brief The MPL internal disk states  */												
typedef enum ATMLIB_MPL_DISK_MAN_STATE_
{
    E_ATMLIB_MPL_DISK_MAN_STATE_NONE=0U,
    E_ATMLIB_MPL_DISK_MAN_STATE_ACTIVE,             /*!< @brief The file system is active */
    E_ATMLIB_MPL_DISK_MAN_STATE_IDLE,               /*!< @brief The file system is idle */
    E_ATMLIB_MPL_DISK_MAN_STATE_IDLE_PENDING,       /*!< @brief The file system is trying to transition to idle */
    E_ATMLIB_MPL_DISK_MAN_STATE_NOT_MOUNTED,        /*!< @brief The file system is not yet mounted */
    E_ATMLIB_MPL_DISK_MAN_STATE_FAILED,             /*!< @brief The file system has failed */
    E_ATMLIB_MPL_DISK_MAN_STATE_SUSPEND_DISK_ACCESS,/*!< @brief The file system has been requested to be suspended */
    E_ATMLIB_MPL_DISK_MAN_STATE_RELEASE_DISK_ACCESS,/*!< @brief The file system has been released */
    E_ATMLIB_MPL_DISK_MAN_STATE_LAST
} ATMLIB_MPL_DISK_MAN_STATE;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
/*===========================================================================*/
/** @brief Callback function used to notify registered client about change in disk state 
    @param[in] is_disk_active - is disk in active state or not
*/
typedef void (*DISK_MAN_DiskStateListener)(ATMLIB_MPL_DISK_MAN_STATE disk_state);
/*===========================================================================*/

SYSTEM_STATUS ATMLIB_MPL_DISK_MAN_FS_GetMountPoint( const uint8_t *partition, uint8_t *mountPoint, size_t bufferSize );

/*===========================================================================*/
/** @brief  
    @return ATMLIB_MPL_DISK_MAN_STATUS_OK if ok, ATMLIB_MPL_DISK_MAN_STATUS_ERROR otherwise
*/
SYSTEM_STATUS ATMLIB_MPL_DISK_MAN_Init(DISK_MAN_DiskStateListener listener_func);
/*===========================================================================*/

/*===========================================================================*/
/** @brief  
    @return ATMLIB_MPL_DISK_MAN_STATUS_OK if ok, ATMLIB_MPL_DISK_MAN_STATUS_ERROR otherwise
*/
SYSTEM_STATUS ATMLIB_MPL_DISK_MAN_Term(void);
/*===========================================================================*/

/*===========================================================================*/
/** @brief  Returns whether a dirty boot took place
    @return ATMLIB_MPL_DISK_MAN_STATUS_OK if ok, ATMLIB_MPL_DISK_MAN_STATUS_ERROR otherwise
*/

SYSTEM_STATUS ATMLIB_MPL_DISK_MAN_GetDirtyFlag(bool * is_dirty);
/*===========================================================================*/

/*===========================================================================*/
/** @brief  
    @param[in] requested True to start the forced request, false to end it.
    @return ATMLIB_MPL_DISK_MAN_STATUS_OK if ok, ATMLIB_MPL_DISK_MAN_STATUS_ERROR otherwise
*/
SYSTEM_STATUS ATMLIB_MPL_DISK_MAN_DiskRequest(bool requested);
/*===========================================================================*/

/*===========================================================================*/
/** @brief  
    @param[out] is_disk_active - is disk in active state or not
    @return ATMLIB_MPL_DISK_MAN_STATUS_OK if ok, ATMLIB_MPL_DISK_MAN_STATUS_ERROR otherwise
*/
SYSTEM_STATUS ATMLIB_MPL_DISK_MAN_IsDiskInActiveState(bool *is_disk_active);
/*===========================================================================*/

/*===========================================================================*/
/** @brief  to be called upon diks state handle completion
    @param[in] disk_state - the disk state was handled.
    @return ATMLIB_MPL_DISK_MAN_STATUS_OK if ok, ATMLIB_MPL_DISK_MAN_STATUS_ERROR otherwise
*/
SYSTEM_STATUS ATMLIB_MPL_DISK_MAN_DiskStateHandleComplete(ATMLIB_MPL_DISK_MAN_STATE disk_state);
/*===========================================================================*/

#endif /*_ATMLIB_MPL_DISK_MAN_H_*/

