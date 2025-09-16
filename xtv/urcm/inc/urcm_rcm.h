#ifndef __URCM_RCM_H__
#define __URCM_RCM_H__

#ifdef __cplusplus
extern "C" {
#endif

#include "urcm_common.h"

/*! Definitions*/
#define DISK_MODE_MASK(mode)( 1 << mode)

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
URCM_STATUS URCM_RCM_Init (void);
/*!<
  \Description: Initializes URCM RCM module.
  \Returns: URCM_STATUS_OK or URCM_STATUS_ERROR
\*===========================================================================*/

/*===========================================================================*/
URCM_STATUS URCM_RCM_Term (void);
/*!<
  \Description: Terminates URCM RCM module.
  \Returns: URCM_STATUS_OK or URCM_STATUS_ERROR
\*===========================================================================*/
	
/*===========================================================================*/
void URCM_RCM_HandleMsg (URCM_MSG* msg);
/*!<
  \Description: Handles URCM RCM target specific messages.
  \Parameters: 
      \- msg : message to handle
\*===========================================================================*/

/*===========================================================================*/
URCM_STATUS URCM_RCM_HandleCheckConflictRequest (URCM_REQUEST_INDEX reqIndex,ULONG *conflict_mask);
/*!<
  \Description: Handle check conflict request using RCM
  \Parameters: 
      \- reqIndex : Index of the request array
 	\- conflict_mask : conflict mask 
  \Returns: URCM_STATUS_OK or URCM_STATUS_ERROR
\*===========================================================================*/

/*===========================================================================*/
URCM_STATUS URCM_RCM_HandleGetConflictSetsRequest (URCM_REQUEST_INDEX reqIndex,URCM_INT_CONFLICTED_SET *sug_sets,USHORT *num_of_sets);
/*!<
  \Description: Handle get conflict sets request using RCM
  \Parameters: 
      \- reqIndex : Index of the request array
      \- sug_sets : suggestion sets
	\- num_of_sets: number of sets
  \Returns: URCM_STATUS_OK or URCM_STATUS_ERROR
\*===========================================================================*/

/*===========================================================================*/
URCM_STATUS URCM_RCM_HandleGetConflictItemsRequest (URCM_REQUEST_INDEX reqIndex,URCM_INT_CONFLICTED_ITEM *conf_items,USHORT *num_of_items);
/*!<
  \Description: Handle get conflict items request using RCM
  \Parameters: 
	  \- reqIndex : Index of the request array
	  \- conf_items : conflict items
	  \- num_of_items: number of items
  \Returns: URCM_STATUS_OK or URCM_STATUS_ERROR
\*===========================================================================*/

/*===========================================================================*/
URCM_STATUS URCM_RCM_HandleResolveConflictRequest (URCM_REQUEST_INDEX reqIndex,URCM_CONFLICT_STATUS *conf_status);
/*!<
  \Description: Handle resolve conflict request using RCM
  \Parameters: 
	  \- reqIndex : Index of the request array
  	  \- conf_status : status of conflict
  \Returns: URCM_STATUS_OK or URCM_STATUS_ERROR
\*===========================================================================*/

#ifdef __cplusplus
}
#endif

#endif /* !__URCM_RCM_H__ */




