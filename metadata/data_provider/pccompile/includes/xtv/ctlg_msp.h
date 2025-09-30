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
 \Purpose: XTV Catalog interface for MSP component
\*****************************************************************************/

#ifndef _CTLG_MSP_H_
#define _CTLG_MSP_H_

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

/** Catalog MSP properties */

#define 	E_XCATALOG_PROP_MSP_SESSION_CONFIG_OPTIONS ((XCATALOG_PROP)(XCATALOG_PROP_MSP_RANGE_START+0))		
	/*!< @brief @MSP Session Config Options.
			@prop_type numeric, size: #XULONG */

#define 	E_XCATALOG_PROP_MSP_LIST_POSITION ((XCATALOG_PROP)(XCATALOG_PROP_MSP_RANGE_START+1))		
	/*!< @brief @MSP MSP List position.
			@prop_type numeric, size: #XULONG */

#define 	E_XCATALOG_PROP_MSP_SESSION_TYPE ((XCATALOG_PROP)(XCATALOG_PROP_MSP_RANGE_START+2))		
	/*!< @brief @MSP Session type (download, upload etc.).
			@prop_type numeric, size: #XUCHAR */

#define 	E_XCATALOG_PROP_MSP_IS_SESSION_TO_BE_RESUMED ((XCATALOG_PROP)(XCATALOG_PROP_MSP_RANGE_START+3))   
	/*!< @brief @MSP used for reboot handling, MSP disabling & enabling etc.
			@prop_type #XBOOL */

#define		E_XCATALOG_PROP_MSP_SESSION_SUSPEND_REASON ((XCATALOG_PROP)(XCATALOG_PROP_MSP_RANGE_START+4))   
	/*!< @brief @MSP Stores reason code as to why a session was suspended such as N/W error, Paused by user etc.
			@prop_type #XULONG */

#define     E_XCATALOG_PROP_MSP_SESSION_RESUME_ORDER  ((XCATALOG_PROP)(XCATALOG_PROP_MSP_RANGE_START+5))          
    /*!< @brief @MSP used for reboot handling, MSP disabling & enabling etc.
            @prop_type #XULONG */

#define     E_XCATALOG_PROP_MSP_IS_SESSION_TO_BE_STARTED ((XCATALOG_PROP)(XCATALOG_PROP_MSP_RANGE_START+6))        
    /*!< @brief @MSP Marks a session as to be started. Used for reboot handling etc.
            @prop_type #XBOOL */

#define     E_XCATALOG_PROP_MSP_SESSION_LAST_ERROR  ((XCATALOG_PROP)(XCATALOG_PROP_MSP_RANGE_START+7))             
    /*!< @brief @MSP The last error / exception that occurred is stored here.
            @prop_type #XULONG */
 #define     E_XCATALOG_PROP_MSP_SESSION_STATE	((XCATALOG_PROP)(XCATALOG_PROP_MSP_RANGE_START+8))


#define     E_XCATALOG_PROP_MSP_LAST (XCATALOG_PROP_MSP_RANGE_START+9)
	/*!< @brief Last range of MSP properties.Used for the next range check.
	Ranges are defined according ctlg_defines.h */

#ifdef XTVSER_FEATURE_DB_OVER_SQLITE
#define XCATALOG_MSP_LAST_IN_ARRAY  E_XCATALOG_MOR_SPECIFC_PROP_LAST+9
#endif 

#if (E_XCATALOG_PROP_MSP_LAST > XCATALOG_PROP_MSP_RANGE_END)
	#error "MSP properties exceed the allowed range"
#endif 

#ifdef __cplusplus
}
#endif

#endif      /* #ifndef _CTLG_MSP_H_ */

