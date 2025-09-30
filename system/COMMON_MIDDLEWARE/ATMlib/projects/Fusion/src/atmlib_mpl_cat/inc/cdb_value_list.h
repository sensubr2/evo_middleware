/*****************************************************************************
*  Copyright (c) 2005  : NDS - News Digital Systems
*  
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*  
*  The copyright of this document is vested in News Digital Systems Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*  
*  Project Name        : Dynamic 
*  Task/Module Name    : 
*  File Name           : dpe_api.h
*  Author              : Aharon mazor
*  Originated          : 2/06/2009 
*  
*  Description         : 
*  
******************************************************************************
\*****************************************************************************/
#ifndef _CDB_VALUE_LIST_H_
#define _CDB_VALUE_LIST_H_


/*****************************************************************************\
  \Include files
\*****************************************************************************/

/* system include files */
#include "nds/xstd.h"

/* project include files */
#include "cdb_common.h"
#include "atmlib_mpl_cat.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

#define CDB_VLIST_MAX_PROPS			20U

#if ( ((CDB_VLIST_MAX_PROPS + ATMLIB_MPL_CAT_PROP_RANGE_START_CAMPAIGN_TBL) < E_ATMLIB_MPL_CAT_PROP_CMP_LAST) ||	\
	  ((CDB_VLIST_MAX_PROPS + ATMLIB_MPL_CAT_PROP_RANGE_START_ADS_TBL)		< E_ATMLIB_MPL_CAT_PROP_ADS_LAST) ||	\
	  ((CDB_VLIST_MAX_PROPS + ATMLIB_MPL_CAT_PROP_RANGE_START_INSTANCE_TBL) < E_ATMLIB_MPL_CAT_PROP_INST_LAST) ||	\
	  ((CDB_VLIST_MAX_PROPS + ATMLIB_MPL_CAT_PROP_RANGE_START_CAI_TBL)		< E_ATMLIB_MPL_CAT_PROP_CAI_LAST) )
#error CDB_VLIST_MAX_PROPS
#endif

#define CDB_VLIST_PROP_TYPE_UNDEF			(0x00U)
#define CDB_VLIST_PROP_TYPE_BIT_MASK		(0x0fU)
#define CDB_VLIST_PROP_OPERAND_BIT_MASK		(0xf0U)
#define CDB_VLIST_PROP_TYPE_CHAR			(0x01U)
#define CDB_VLIST_PROP_TYPE_SHORT			(0x02U)
#define CDB_VLIST_PROP_TYPE_LONG			(0x03U)
#define CDB_VLIST_PROP_OPERAND_NONE			(0x00U)
#define CDB_VLIST_PROP_OPERAND_INCREMENT	(0x10U)
#define CDB_VLIST_PROP_OPERAND_DECREMENT	(0x20U)

typedef struct _CDB_VLIST
{
	uint32_t					handle;
	ATMLIB_MPL_CAT_OBJECT_TYPE	object_type;
	ATMLIB_MPL_CAT_PROP			object_first_prop;
	uint32_t					values_array[CDB_VLIST_MAX_PROPS];
	uint8_t						values_type_array[CDB_VLIST_MAX_PROPS];
}CDB_VLIST;


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
/** @brief Initialize the CDB value list module.
    @return ATMLIB_MPL_CAT_STATUS_OK if ok, ATMLIB_MPL_CAT_STATUS_ERROR otherwise
*/
SYSTEM_STATUS CDB_VLIST_Init(void);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Termenite the CDB value list module.
    @return ATMLIB_MPL_CAT_STATUS_OK if ok, ATMLIB_MPL_CAT_STATUS_ERROR otherwise
*/
SYSTEM_STATUS CDB_VLIST_Term(void);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Termenite the CDB value list module.
    @param[in] handle		A handle for a value list object 
    @return pointer to a valid value list, or NULL if the handle is invalid
*/
CDB_VLIST*	CDB_VLIST_GetVlistFromHandle(ATMLIB_MPL_CAT_VIEW_VALUE_LIST	handle);
/*===========================================================================*/


#endif /* _CDB_VALUE_LIST_H_ */

