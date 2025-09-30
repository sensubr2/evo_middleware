/*****************************************************************************\
Copyright (c) NDS Limited 2007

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
 \Purpose: XTV Catalog interface for Import components
\*****************************************************************************/

#ifndef _CTLG_IMPORT_H_
#define _CTLG_IMPORT_H_

#ifdef __cplusplus
extern "C" {
#endif

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */
#include "ctlg_defines.h" 

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/*****************************************************************************/
/** Catalog ImpExp properties */

#define 	E_XCATALOG_PROP_IMPEXP_STATE_MD ((XCATALOG_PROP)(XCATALOG_PROP_IMPORT_RANGE_START+0))		
	/*!< @brief @IMPEXP Import meta-data state machine, from #IMPEXP_MD_STATE enum.
			@prop_type numeric, size: #XUCHAR */
#define 	E_XCATALOG_PROP_IMPEXP_STATE_CONT ((XCATALOG_PROP)(XCATALOG_PROP_IMPORT_RANGE_START+1))		
	/*!< @brief @IMPEXP Import content state machine, from #IMPEXP_CONT_STATE enum.
			@prop_type numeric, size: #XUCHAR */

#define		E_XCATALOG_PROP_IMPEXP_LAST (XCATALOG_PROP_IMPORT_RANGE_START+2)   
	/*!< @brief Last range of IMPEXP properties. Used for the next range check.
	Ranges are defined according ctlg_defines.h */

#if (E_XCATALOG_PROP_IMPEXP_LAST > XCATALOG_PROP_IMPORT_RANGE_END)
#error "IMPEXP properties exceed the allowed range"
#endif 

#ifdef XTVSER_FEATURE_DB_OVER_SQLITE
#define E_XCATALOG_PROP_IMPEXP_LAST_IN_ARRAY XCATALOG_MSP_LAST_IN_ARRAY+2
#endif 

#ifdef __cplusplus
}
#endif

#endif      /* #ifndef _CTLG_IMPORT_H_ */

