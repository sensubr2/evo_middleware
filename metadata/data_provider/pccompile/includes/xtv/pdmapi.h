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
*  Project Name        : Orchid
*  Task/Module Name    : 
*  File Name           : pdmapi.h
*  Author              : Nitzachon Azani
*  Originated          : 2/13/2007 9:21:08 AM
*  
*  Description         : Internal definition for PDM
*                      : 
*                      : 
*  
******************************************************************************
\*****************************************************************************/
#ifndef _PDMAPI_H_
#define _PDMAPI_H_

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include "xtvtypes.h"


/*****************************************************************************\
  \Definitions
\*****************************************************************************/
#define XSTATUS_DISK_IS_NOT_AVAILABLE 15

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

PUBFUNC XSTATUS PDM_Init(void);
PUBFUNC XSTATUS PDM_SVLReady(void);
//PUBFUNC XSTATUS PDM_XSINotification(/*enum ...*/);
/*PUBFUNC PDM* PDM_GetCurrentObject(void);*/

/*===========================================================================*/
PUBFUNC XSTATUS PDM_GetSeriesId(_in_  XUSHORT service_key ,		
	                            _in_  XUSHORT event_id ,			
	                            _in_  XUSHORT start_date ,
								_out_ XUSHORT 		*series_id);
/*!<
  \Description: Get the SeriesId for a certain event
  \Parameters: 
      \- service_key : The service key  
      \- event_id : The event type 
      \- start_date : The event start date in mjd
      \- series_id : the SeriesId
  \Returns: 
        XSTATUS_OK    if succeed!
        XSTATUS_NOT_AVAILABLE  if this information is not available!
        XSTATUS_DISK_IS_NOT_AVAILABLE the disk is not available
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS PDM_GetMarketingMsg(_in_  XUSHORT service_key ,		
	                                _in_  XUSHORT event_id ,			
	                                _in_  XUSHORT start_date ,
								    _out_ char *marketing_msg);
/*!<
  \Description: Get the Marketing Message for a certain event
  \Parameters: 
      \- service_key : The service key  
      \- event_id : The event type 
      \- start_date : The event start date in mjd
      \- marketing_msg : the marketing message
  \Returns: 
        XSTATUS_OK    if succeed!
        XSTATUS_NOT_AVAILABLE  if this information is not available!
        XSTATUS_DISK_IS_NOT_AVAILABLE the disk is not available
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS PDM_GetSynopsis(_in_  XUSHORT service_key ,		
	                            _in_  XUSHORT event_id ,			
	                            _in_  XUSHORT start_date ,
								_out_ char *synopsis);
/*!<
  \Description: Get the Synopsis for a certain event
  \Parameters: 
      \- service_key : The service key  
      \- event_id : The event type 
      \- start_date : The event start date in mjd
      \- synopsis : the synopsis
  \Returns: 
        XSTATUS_OK    if succeed!
        XSTATUS_NOT_AVAILABLE  if this information is not available!
        XSTATUS_DISK_IS_NOT_AVAILABLE the disk is not available
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC void PDM_DeleteDBAfterTerm(void);
/*!<
  \Description: Mark PDB to delete the database after reboot.
  \Parameters: 
  \Returns: 
        XSTATUS_OK    if succeed!
        XSTATUS_ERROR  if the request did not complete successfully
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS PDM_Term(void);
/*!<
  \Description: Terminate the PDM DB functionality
  \Parameters: 
  \Returns: 
        XSTATUS_OK    if succeed!
        XSTATUS_ERROR  if the termination did not completed successfully
\*===========================================================================*/

#ifdef PDM_CONFIG_DEBUG_ON
    PUBFUNC void PDM_UnitTest(_in_ XULONG key);
    PUBFUNC void PDLM_Dump(_in_ int key);
    PUBFUNC void PDB_Dump(_in_ int key);
#endif /*PDM_CONFIG_DEBUG_ON*/

#endif /* _PDMAPI_H_ */

