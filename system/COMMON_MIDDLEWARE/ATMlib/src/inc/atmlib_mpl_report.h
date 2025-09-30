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
*  File Name           : atm_mpl_report.h
*  Author              : Sonia Starik
*  Originated          : 1/11/2011 
*  
*  Description         : 
*  
******************************************************************************
\*****************************************************************************/
#ifndef _ATMLIB_MPL_REPORT_H_
#define _ATMLIB_MPL_REPORT_H_


/*****************************************************************************\
  \Include files
\*****************************************************************************/

/* system include files */
#include "nds/xstd.h"
#include "system_common.h"

/* project include files */
#include "atm_common.h"
#include "atmlib_common.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/** @brief The API status defines */
#define ATMLIB_MPL_REPORT_STATUS_OK				SYSTEM_MAKE_COMPONENT_STATUS(ATM_COMP_ID, E_ATMLIB_IF_INT_ID_MPL_REPORT, SEVERITY_NONE, 0) 
												/*!< @brief Success status for ATMLIB_MPL_REPORT_API */												/*!< @brief Record not found */
#define ATMLIB_MPL_REPORT_STATUS_ERROR				SYSTEM_MAKE_COMPONENT_STATUS(ATM_COMP_ID, E_ATMLIB_IF_INT_ID_MPL_REPORT, SEVERITY_SEVERE, 3)
												/*!< @brief General error status for ATMLIB_MPL_REPORT_API */
#define ATMLIB_MPL_REPORT_STATUS_NOT_INIT			SYSTEM_MAKE_COMPONENT_STATUS(ATM_COMP_ID, E_ATMLIB_IF_INT_ID_MPL_REPORT, SEVERITY_SEVERE, 5)
												/*!< @brief The ATMLIB_MPL_CAT is not initialized */
#define ATMLIB_MPL_REPORT_STATUS_INVALID_PARAMS	SYSTEM_MAKE_COMPONENT_STATUS(ATM_COMP_ID, E_ATMLIB_IF_INT_ID_MPL_REPORT, SEVERITY_SEVERE, 6)
												/*!< @brief The supplied parameters are invalid */	

/** @brief Contains information about ad to report */
typedef struct _ATMLIB_MPL_REPORT_ASSET_INFO 
{
	ATM_COMMON_ASSET_TYPE			assetType;				/* SA / Main */
	ATM_COMMON_VIEWING_EVENT_TYPE	viewingEventType;		/* Start/Stop/"Speed Change" */
	ATM_COMMON_REPORT_SESSION_TYPE	reportSessionType;		/* Live / Playback */
	uint32_t						nAvailID; 				/*!< @brief Avail identifier */
	uint32_t						nAdInstanceID; 			/*!< @brief Ad instance identifier (UPID) */
	uint32_t						nCampaignID; 			/*!< @brief Campaign Id */
	uint32_t                                      nSourceLocator;     /* source locator of the event */
	uint16_t						nAssetStartOffset; 		/*!< @brief offset inside SA where playback started */
	int nSpeed;                                             /*!< @brief playback speed */
    uint16_t                        nOperatorSignaling;     /*!< @brief operator signaling of campain */
}ATMLIB_MPL_REPORT_ASSET_INFO;


/** @brief Contains information about session event reported to UAM */
typedef struct _ATMLIB_MPL_REPORT_SESSION_EVENT_INFO 
{
	ATM_COMMON_REPORT_SESSION_EVENT_TYPE	sessionEventType; /* Start/Stop Session */
	ATM_COMMON_REPORT_SESSION_TYPE			sessionType;	  /* Live/Playback */
	ATM_COMMON_SESSION_HANDLE				sessionHandle;    /* Session Handle passed from ASM */
}ATMLIB_MPL_REPORT_SESSION_EVENT_INFO;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
/*===========================================================================*/
/** @brief  
    @return SYSTEM_STATUS_OK if ok, SYSTEM_STATUS_NOT_OK otherwise
*/
SYSTEM_STATUS ATMLIB_MPL_REPORT_Init(void);
/*===========================================================================*/

/*===========================================================================*/
/** @brief  
    @return SYSTEM_STATUS_OK if ok, SYSTEM_STATUS_NOT_OK otherwise
*/
SYSTEM_STATUS ATMLIB_MPL_REPORT_Term(void);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Send viewing report to UAM 
    @return SYSTEM_STATUS_OK if ok, SYSTEM_STATUS_NOT_OK otherwise
*/
SYSTEM_STATUS ATMLIB_MPL_REPORT_NotifyAssetState(const ATMLIB_MPL_REPORT_ASSET_INFO* asset_info);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Send session report to UAM 
    @return SYSTEM_STATUS_OK if ok, SYSTEM_STATUS_NOT_OK otherwise
*/
SYSTEM_STATUS ATMLIB_MPL_REPORT_SessionEvent(const ATMLIB_MPL_REPORT_SESSION_EVENT_INFO* sessionReport);
/*===========================================================================*/


#endif /* _ATMLIB_MPL_REPORT_H_ */

