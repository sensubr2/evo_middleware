/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details:

  ===========================================================================
  VSS file:    $Workfile: Middleware.h $    $Revision:  $
  VSS last change:    $Author: $    $Date: 18/01/05 6:10p $    $Modtime:  $

\*****************************************************************************/

#ifndef _MIDDLEWARE_H_
#define _MIDDLEWARE_H_

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */

#ifdef XTVSER_CONFIG_PROJECT_DIRECTV
	#include "core_api.h"
#endif
#include "xtvtypes.h"
//JU@NDS fix for bug NDSqc00137683
#include "tv_core.h"



/*****************************************************************************\
  \Definitions
\*****************************************************************************/
#ifdef XTVSER_CONFIG_PROJECT_DIRECTV
	#define MAX_SERVICE_NAME		   30
#else
#define MAX_SERVICE_NAME	       MAX_DVB_SERVICE_NAME
#endif
#define MAX_EVENT_NAME		MW_MAX_EVENT_NAME
#define MAX_TIME_STRING		50
#define MAX_EVENT_SYNOPSIS 	MW_MAX_EVENT_SYNOPSIS
#define MAX_EVENT_EXT_SYNOPSIS MW_MAX_EVENT_EXT_SYNOPSIS

#define XAPP_DEBUG(X)		printf(X)


/* Time structure */
typedef struct _MWARE_TIME {
	XULONG time ;
	XULONG milli ;
} MWARE_TIME ;


typedef enum _MWARE_PF {
	E_MWARE_PF_PRESENT ,
	E_MWARE_PF_FOLLOWING
} MWARE_PF ;

/* Service Reference structure */
typedef struct _MWARE_SERVICE_REF {
	XUSHORT	network_id ;
	XUSHORT	transport_id ;
	XUSHORT	service_id ;
    XUSHORT	channel_key ;

} MWARE_SERVICE_REF ;

/* Event Info structure */
typedef struct _MWARE_EVENT_INFO {
	MWARE_TIME	startTime ;
	XUCHAR		startTimeStr[MAX_TIME_STRING] ;
	XULONG		duration ;
    XUSHORT		eventId ;
	XUCHAR		eventName[MAX_EVENT_NAME] ;
} MWARE_EVENT_INFO ;


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/****************************/
/* Service List operations	*/
/****************************/

/*---------------------------------------------------------------------------*/
XSTATUS MWARE_Init ( void );
/*!<
  \Description: 
  \Parameters: None
  \Returns: X_OK if all calls returned X_OK, X_ERROR otherwise
\*---------------------------------------------------------------------------*/

/*===========================================================================*/
XSTATUS MWARE_GetNumberOfServices	( _out_	XUSHORT	 * num_of_services ) ;
/*!<
  \Description: 
  \Parameters: 
      \- num_of_services : 
  \Returns: 
\*===========================================================================*/


/*===========================================================================*/
XSTATUS MWARE_GetServiceRef			( _in_	XUSHORT				 channel , 
									  _out_	MWARE_SERVICE_REF  * service_ref ) ;
/*!<
  \Description: 
  \Parameters: 
      \- channel : 
      \- service_ref : 
  \Returns: 
\*===========================================================================*/

/*===========================================================================*/
XSTATUS MWARE_GetServiceName		( _in_	MWARE_SERVICE_REF	* service_ref ,
									  _out_	XUCHAR				* service_name ) ;
/*!<
  \Description: 
  \Parameters: 
      \- service_ref : 
      \- service_name : 
  \Returns: 
\*===========================================================================*/

/*===========================================================================*/
XSTATUS MWARE_GetServiceType		( _in_	MWARE_SERVICE_REF	* service_ref ,
									  _out_	XUSHORT				* service_type ) ;
/*!<
  \Description: 
  \Parameters: 
      \- service_ref : 
      \- service_Type : 
  \Returns: 
\*===========================================================================*/

/*===========================================================================*/
XSTATUS MWARE_GetFirstService     ( _out_ MWARE_SERVICE_REF	 * service_ref	 ) ;
/*!<
  \Description: 
  \Parameters: 
      \- service_ref : 
  \Returns: 
\*===========================================================================*/

/*===========================================================================*/
XSTATUS MWARE_GetNextService   ( _out_ MWARE_SERVICE_REF	 * service_ref	 ) ;
/*!<
  \Description: 
  \Parameters: 
      \- service_ref : 
  \Returns: 
\*===========================================================================*/


/*===========================================================================*/
XSTATUS MWARE_GetChannelByIndex   ( _in_  int					index ,
								    _out_ MWARE_SERVICE_REF	 *  service_ref )  ; 
/*!<
  \Description:
  \Parameters: 
      \- index : 
	  \- service_ref : 
  \Returns: 
\*===========================================================================*/

/*===========================================================================*/
XSTATUS MWARE_ServiceToChannel  ( _in_  MWARE_SERVICE_REF	 * service_ref ,
                                  _out_ XUSHORT	             * channel_key ) ;
/*!<
  \Description: 
  \Parameters: 
      \- service_ref : 
      \- channel_key : 
  \Returns: 
\*===========================================================================*/

/****************************/
/* Event info operations	*/
/****************************/

/*===========================================================================*/
XSTATUS MWARE_GetEventInfo			( _in_	MWARE_SERVICE_REF	* service_ref ,
									  _in_	MWARE_TIME			* time_to_get ,
									  _in_	MWARE_PF			  present_following ,
									  _out_	MWARE_EVENT_INFO	* event_info ) ;
/*!<
  \Description: 
  \Parameters: 
      \- service_ref : 
      \- time_to_get : 
      \- present_following : 
      \- event_info : 
  \Returns: 
\*===========================================================================*/

/****************************/
/* Utility operations		*/
/****************************/


/*===========================================================================*/
XSTATUS MWARE_GetCurrentTime		( _out_	MWARE_TIME		* curren_time ) ;
/*!<
  \Description: 
  \Parameters: 
      \- current_time : 
  \Returns: 
\*===========================================================================*/

/*===========================================================================*/
XSTATUS MWARE_ConvertMwTimeToAnsiTimeGMT ( _in_ MWARE_TIME * mw_time,
									    _out_ struct tm * ansi_time ) ;
/*!<
  \Description: This function converts a given MWARE_TIME struct to the standard ansi gmt time.
  \Parameters: 
      \- mw_time : in - the MWARE_TIME to convert
      \- ansi_time : out - the converted ansi time
  \Returns: X_OK if all calls returned X_OK, X_ERROR otherwise
\*===========================================================================*/
/*===========================================================================*/
XSTATUS MWARE_ConvertMwTimeToAnsiTimeLocal(_in_ MWARE_TIME *mw_time,struct tm *ansi_time);
/*!<
  \Description: This function converts a given MWARE_TIME struct to the standard ansi local time.
  \Parameters: 			   
	  \- mw_time : in - the MWARE_TIME to convert
      \- ansi_time : out - the converted ansi time
  \Returns: X_OK if all calls returned X_OK, X_ERROR otherwise
\*===========================================================================*/

/*===========================================================================*/
XSTATUS MWARE_GetLogicalChannelId  ( _in_	MWARE_SERVICE_REF  * service_ref ,
								     _out_	int				   * logical_channel_id ) ;
/*!<
  \Description: returns the logical channel id of the given service
  \Parameters: 
      \- service_ref : MWARE_SERVICE_REF	of the service to find its' logical channel id
      \- logical_channel_id : 
  \Returns: 
	  \- XSTATUS_OK if everything succeed
	  \- XSTATUS_ERROR otherwise

\*===========================================================================*/

/*===========================================================================*/
XSTATUS MWARE_IsEventPPV (  _in_	MWARE_SERVICE_REF	* service_ref ,
						    _in_	MWARE_TIME			* time_to_get ,
						    _in_	MWARE_PF			  present_following ,
						    _out_	XBOOL				* is_ppv ) ;
/*!<
  \Description: This function returns true if the event is PPV 
  \- serviceRef : in - the service ref of the event to get its' information 
	  \- timeToGet : in - the event's time 
	  \- presentFollowing : in - indicates wether to get the present event or the following
	  \- isPPV :   out - indicates wether the event is PPV or not
  \Returns: X_OK if all calls returned X_OK, X_ERROR otherwise

\*===========================================================================*/

/*===========================================================================*/
XSTATUS MWARE_GetEpgService ( _out_ XUSHORT	* channel_key ) ;
/*!<
  \Description: 
  \Parameters: 
		\- channel_key
  \Returns: X_OK if all calls returned X_OK, X_ERROR otherwise
\*===========================================================================*/

/*JU@NDS in MOR project this function returns pseudo channel key*/
/*===========================================================================*/
XSTATUS MWARE_GetLiveService ( _out_ XUSHORT	* service_id ) ;
/*!<
  \Description: Retrieves the service id which the live is currently on
  \Parameters: 
		\- service_id
  \Returns: X_OK if all calls returned X_OK, X_ERROR otherwise
\*===========================================================================*/

/*===========================================================================*/
 XSTATUS MWARE_Close ( void ) ;
/*!<
  \Description: Closes and frees all resources taken by the test tool 
                that are related to the middleware
  \Parameters: 
      \- None
  \Returns: 
	  \- XSTATUS_OK if everything succeed
	  \- XSTATUS_ERROR otherwise

\*===========================================================================*/

#if defined (XTVSER_CONFIG_PROJECT_MOR)
// XSTATUS MWARE_FinishSITableEnquiry (TABLE_TYPE table);
// XSTATUS MWARE_CommenceSITableEnquiry ( TABLE_TYPE table);
XSTATUS MWARE_ConvertAnsiTimetoNDStime ( _in_ unsigned long  int  mw_time,
									    _out_ struct tm * ansi_time ) ;
 XSTATUS MWARE_UpdateServiceList (int * max_services) ; 
#endif 
#endif  /* _MIDDLEWARE_H_ */
