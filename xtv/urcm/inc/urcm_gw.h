#ifndef __URCM_GW_H__
#define __URCM_GW_H__

#ifdef __cplusplus
extern "C" {
#endif

#include "urcm_common.h"

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
URCM_STATUS URCM_GW_Init (void);
/*!<
  \Description: Initializes URCM GW module.
  \Returns: URCM_STATUS_OK or URCM_STATUS_ERROR
\*===========================================================================*/

/*===========================================================================*/
URCM_STATUS URCM_GW_Term (void);
/*!<
  \Description: Terminates URCM GW module.
  \Returns: URCM_STATUS_OK or URCM_STATUS_ERROR
\*===========================================================================*/
	
/*===========================================================================*/
void URCM_GW_HandleMsg (URCM_MSG* msg);
/*!<
  \Description: Handles URCM GW target specific messages.
  \Parameters: 
      \- msg : message to handle
\*===========================================================================*/

/*===========================================================================*/
URCM_STATUS URCM_GW_HandleCheckConflictRequest (URCM_REQUEST_INDEX reqIndex,ULONG *conflict_mask);
/*!<
  \Description: Handle check conflict request of GW
  \Parameters: 
      \- reqIndex : Index of the request array
 	\- conflict_mask : conflict mask 
  \Returns: URCM_STATUS_OK or URCM_STATUS_ERROR
\*===========================================================================*/

/*===========================================================================*/
URCM_STATUS URCM_GW_HandleGetConflictSetsRequest (URCM_REQUEST_INDEX reqIndex,URCM_INT_CONFLICTED_SET *sug_sets,USHORT *num_of_sets);
/*!<
  \Description: Handle get conflict sets request of GW
  \Parameters: 
      \- reqIndex : Index of the request array
      \- sug_sets : suggestion sets
	\- num_of_sets: number of sets
  \Returns: URCM_STATUS_OK or URCM_STATUS_ERROR
\*===========================================================================*/

/*===========================================================================*/
URCM_STATUS URCM_GW_HandleGetConflictItemsRequest (URCM_REQUEST_INDEX reqIndex,URCM_INT_CONFLICTED_ITEM *conf_items,USHORT *num_of_items);
/*!<
  \Description: Handle get conflict items request of GW
  \Parameters: 
	  \- reqIndex : Index of the request array
	  \- conf_items : conflict items
	  \- num_of_items: number of items
  \Returns: URCM_STATUS_OK or URCM_STATUS_ERROR
\*===========================================================================*/

/*===========================================================================*/
URCM_STATUS URCM_GW_HandleResolveConflictRequest (URCM_REQUEST_INDEX reqIndex,URCM_CONFLICT_STATUS *conf_status);
/*!<
  \Description: Handle resolve conflict request of GW
  \Parameters: 
	  \- reqIndex : Index of the request array
  	  \- conf_status : status of conflict
  \Returns: URCM_STATUS_OK or URCM_STATUS_ERROR
\*===========================================================================*/

#ifdef __cplusplus
}
#endif

#endif /* !__URCM_GW_H__ */




