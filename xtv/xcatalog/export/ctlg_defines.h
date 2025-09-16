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
 \Purpose: XTV Catalog internal ranges
\*****************************************************************************/

#ifndef _CTLG_DEFINES_H_
#define _CTLG_DEFINES_H_

#ifdef __cplusplus
extern "C" {
#endif

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */
#include "xtv1_037.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/*****************************************************************************/

/** Catalog properties internal range */

#ifndef XTVSER_FEATURE_EMD_SUPPORT
#define XCATALOG_PROP_MSP_RANGE_START		(XCATALOG_PROP_INTERNAL_START + 1)
	/*!< @brief begining of range for MSP properties */

#define XCATALOG_PROP_MSP_RANGE_END			(XCATALOG_PROP_MSP_RANGE_START + 20) 
	/*!< @brief end of range for MSP properties */

#define XCATALOG_PROP_IMPORT_RANGE_START	(XCATALOG_PROP_MSP_RANGE_END + 1) 
	/*!< @brief begining of range for Import properties */

#define XCATALOG_PROP_IMPORT_RANGE_END		(XCATALOG_PROP_IMPORT_RANGE_START + 30) 
	/*!< @brief end of range for Import properties */

#define XCATALOG_PROP_XTVSER_RANGE_START	(XCATALOG_PROP_IMPORT_RANGE_END + 1) 
	/*!< @brief begining of range for XTV services properties */

#define XCATALOG_PROP_XTVSER_RANGE_END		(XCATALOG_PROP_XTVSER_RANGE_START + 100)  
	/*!< @brief end of range for XTV services properties */

#define XCATALOG_PROP_CTLG_RANGE_START		(XCATALOG_PROP_XTVSER_RANGE_END + 1)   
	/*!< @brief begining of range for Catalog module internal properties */

#define XCATALOG_PROP_CTLG_RANGE_END		(XCATALOG_PROP_CTLG_RANGE_START + 20)  
	/*!< @brief end of range for Catalog module internal properties */
#endif

#ifdef __cplusplus
}
#endif

#endif      /* #ifndef _CTLG_DEFINES_H_ */

