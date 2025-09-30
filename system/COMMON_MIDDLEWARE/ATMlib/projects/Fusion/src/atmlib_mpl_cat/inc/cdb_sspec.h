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
#ifndef _CDB_SSPEC_H_
#define _CDB_SSPEC_H_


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

#define CDB_SSPEC_MAX_PROPS			6U

typedef struct _CDB_SELECT_SPEC
{
	ATMLIB_MPL_CAT_SELECT_TYPE	select_type;
	ATMLIB_MPL_CAT_PROP			props_array[CDB_SSPEC_MAX_PROPS];
	ATMLIB_MPL_CAT_COMPARISON	comparisons_array[CDB_SSPEC_MAX_PROPS];
	uint32_t					values_array[CDB_SSPEC_MAX_PROPS];
}CDB_SELECT_SPEC;


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
/** @brief Initialize the CDB value list module.
    @return ATMLIB_MPL_CAT_STATUS_OK if ok, ATMLIB_MPL_CAT_STATUS_ERROR otherwise
*/
SYSTEM_STATUS CDB_SSPEC_Init(void);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Termenite the CDB value list module.
    @return ATMLIB_MPL_CAT_STATUS_OK if ok, ATMLIB_MPL_CAT_STATUS_ERROR otherwise
*/
SYSTEM_STATUS CDB_SSPEC_Term(void);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Termenite the CDB value list module.
    @param[in] handle		A handle for a value list object 
    @return pointer to a valid value list, or NULL if the handle is invalid
*/
CDB_SELECT_SPEC*	CDB_SSPEC_GetSspecFromHandle(ATMLIB_MPL_CAT_SELECT_SPEC_HANDLE	handle);
/*===========================================================================*/

/*===========================================================================*/
/** @brief 
    @param[in] sspec		pointer to select spec object 
    @return 
*/
bool	CDB_SSPEC_IsAllMandatorySet(ATMLIB_MPL_CAT_SELECT_SPEC_HANDLE	handle);
/*===========================================================================*/

#endif /* _CDB_SSPEC_H_ */

