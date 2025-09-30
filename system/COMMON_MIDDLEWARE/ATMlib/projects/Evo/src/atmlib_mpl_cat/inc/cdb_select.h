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
#ifndef _CDB_SELECT_H_
#define _CDB_SELECT_H_

/*****************************************************************************\
  \Include files
\*****************************************************************************/

/* system include files */
#include "nds/xstd.h"

/* project include files */
#include "cdb_common.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
/** @brief Initialize the CDB select module.
    @return ATMLIB_MPL_CAT_STATUS_OK if ok, ATMLIB_MPL_CAT_STATUS_ERROR otherwise
*/
SYSTEM_STATUS CDB_SELECT_Init(void);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Termenite the CDB select module.
    @return ATMLIB_MPL_CAT_STATUS_OK if ok, ATMLIB_MPL_CAT_STATUS_ERROR otherwise
*/
SYSTEM_STATUS CDB_SELECT_Term(void);
/*===========================================================================*/


#endif /* _CDB_SELECT_H_ */

