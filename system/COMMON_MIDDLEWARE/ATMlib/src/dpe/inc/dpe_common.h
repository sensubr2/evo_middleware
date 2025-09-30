/*****************************************************************************\
  Copyright (C) 2007  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Purpose: 

  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $
  
\*****************************************************************************/

#ifndef DPE_COMMON_H
#define DPE_COMMON_H

/*****************************************************************************\
  \Include files
\*****************************************************************************/
extern "C" {
/* system include files */
#include "nds/xstd.h"
#include "system_common.h"
#include "systemconfig.h"

/* project include files */
#include "atm_debug.h"
#include "atm_common.h"
#include "atmlib_common.h"
#include "atmlib_os_wl.h"
}
#include "dpe_api.h"


/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/*! Private purpose DPE_STATUS values */
/* DPE_STATUS_OK defined in dpe_api.h - */
#define DPE_STATUS_NOT_SUPPORTED			SYSTEM_MAKE_COMPONENT_STATUS(ATM_COMP_ID, E_ATMLIB_IF_INT_ID_DPE, SEVERITY_SEVERE, 11) 	/**< The parameter is legal but not support */
#define DPE_STATUS_DB_NOT_READY				SYSTEM_MAKE_COMPONENT_STATUS(ATM_COMP_ID, E_ATMLIB_IF_INT_ID_DPE, SEVERITY_SEVERE, 12) 	/**< The DB is not ready yet */
/*TBD: change severity*/
#define DPE_STATUS_ATTRIBUTE_NOT_FOUND		SYSTEM_MAKE_COMPONENT_STATUS(ATM_COMP_ID, E_ATMLIB_IF_INT_ID_DPE, SEVERITY_SEVERE, 14) 	/**< The attribute is not in the DB (ADT) */
#define DPE_STATUS_WRONG_INIT				SYSTEM_MAKE_COMPONENT_STATUS(ATM_COMP_ID, E_ATMLIB_IF_INT_ID_DPE, SEVERITY_SEVERE, 15) 	/**< The Class is not initialized correctly */
#define DPE_STATUS_DATA_NOT_AVAILABLE		SYSTEM_MAKE_COMPONENT_STATUS(ATM_COMP_ID, E_ATMLIB_IF_INT_ID_DPE, SEVERITY_SEVERE, 16) 	/**< Data is not available */
#define DPE_STATUS_TABLE_FULL				SYSTEM_MAKE_COMPONENT_STATUS(ATM_COMP_ID, E_ATMLIB_IF_INT_ID_DPE, SEVERITY_SEVERE, 18) 	/**< The table (ADT or TPT) is full */

#define E_DPE_MSG_CLASS_INVALID		0
#define	E_DPE_MSG_CLASS_RUN_LEVEL	1
#define	E_DPE_MSG_CLASS_PAM_MANAGER	2
#define	E_DPE_MSG_CLASS_TPM_PARSER	3
#define	E_DPE_MSG_CLASS_MHC_LOADER	4
#define	E_DPE_MSG_CLASS_MANAGER		5
#define	E_DPE_MSG_CLASS_RESOURCES	6
#define	E_DPE_MSG_CLASS_TERMINATION	10
#define	E_DPE_MSG_CLASS_BENCHMARK	20

#define	DPE_TABLE_ILLEGAL_VERSION	(0xffffffff) /* Tables version is uint32_t */

typedef enum _DPE_ATTRIBUTE_TYPE 
{
  E_DPE_ATTRIBUTE_TYPE_ILLEGAL = 0,
  E_DPE_ATTRIBUTE_TYPE_NOT_EXIST,
  E_DPE_ATTRIBUTE_TYPE_UCHAR,
  E_DPE_ATTRIBUTE_TYPE_USHORT,
  E_DPE_ATTRIBUTE_TYPE_ULONG,
  E_DPE_ATTRIBUTE_TYPE_BOOL,
  E_DPE_ATTRIBUTE_TYPE_CA_SERVICE_ID,
  E_DPE_ATTRIBUTE_TYPE_LAST
} DPE_ATTRIBUTE_TYPE;

typedef enum _DPE_INTERNAL_EVENT_TYPE
{
	E_DPE_INTERNAL_EVENT_TYPE_NEW_TPM = 0,
	E_DPE_INTERNAL_EVENT_TYPE_NEW_PAM,
	E_DPE_INTERNAL_EVENT_TYPE_CA_REGION_BITS_CHANGED,
	E_DPE_INTERNAL_EVENT_TYPE_CA_SERVICE_ID_CHANGED,
    E_DPE_INTERNAL_EVENT_TYPE_TPM_PARSE_TPT_DESCRIPTORS,
    E_DPE_INTERNAL_EVENT_TYPE_LAST,
} DPE_INTERNAL_EVENT_TYPE;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
extern "C" {
/*===========================================================================*/
/** @brief  
    @param[in] msg  
    @return DPE_STATUS_OK if ok, DPE_STATUS_ERROR otherwise 
*/
SYSTEM_STATUS DPE_SendMsg(const ATMLIB_MSG *msg);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Notify that a certain event happened
    @param[in] event_type	The event that occurred
    @return None
*/
void DPE_NotifyEvent(DPE_INTERNAL_EVENT_TYPE event_type);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Initialize the state manager module
    @param[in] event_type	The event that occurred
    @return None
*/
SYSTEM_STATUS DPE_MGR_Init(void);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Terminate the state_machine manager module
    @param[in] event_type	The event that occurred
    @return None
*/
SYSTEM_STATUS DPE_MGR_Term(void);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Notify state manager message
    @param[in] event_type	The event that occurred
    @return None
*/
void DPE_MGR_HandleMessage(const ATMLIB_MSG *msg);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Handle disable state
    @param[in] event_type	The event that occurred
    @return None
*/
SYSTEM_STATUS DPE_MGR_HandleDynamicDisable(void);
/*===========================================================================*/

/*===========================================================================*/
/**	@brief Initialize Profile Update callback information and inform RNC
	 that ATM is ready for it to register for profile updates.
*/
void DPE_InitProfileUpdateCallbackService(void);
/*===========================================================================*/

/*===========================================================================*/
/**	@brief Get TMP parser interval delay.
*/
uint32_t DPE_GetTpmParserIntervalDelay(void);
/*===========================================================================*/

}
#endif /* DPE_COMMON_H */

