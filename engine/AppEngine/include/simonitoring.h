/***********************************************************************************************
*   
*   Copyright (c) 2006       : NDS - News Digital Systems                       
*                                                                               
*   P R O P R I E T A R Y       C O N F I D E N T I A L                         
*                                                                               
*   The copyright of this document is vested in News Digital Systems Ltd.without 
*   whose prior written permission its contents must not be published,adapted 
*   or reproduced in any form or disclosed or issued to any third party.  
*
************************************************************************************************
*                                                                               
*   Project Name        :  AppEngine
*   Task/Module Name    :  simonitoring                                 
*   File Name           :  simonitoring.h                                      
*   Author              :  RavichandranR
  
*   
*   Description         :  Interface to deal with SIMonitoring Module     
*     
************************************************************************************************
*                                                                               
*   Modification History 
*   ---------------------
*
*   $Revision:               $$Author:                       $$Date:                 $                  
*                                                                               
***********************************************************************************************/


#ifndef _SIMONITORING_H
#define _SIMONITORING_H

/* Structure is used to define SIMonitoring configure data*/
typedef struct _SIMONITORING_CONFIG_PARAMS
{
	USHORT	operating_start_time;
	USHORT	operating_end_time;
	USHORT	simonitoring_target_time;
	UBYTE 	simonitoring_current_state;
	
}SIMONITORING_CONFIG_PARAMS;

/* SIMonitoring states are defined */
typedef enum 
	_SI_MONITORING_STATE
	{
		SI_MONITORING_INIT_STATE					=	0, 	/* SIMonitoring Initial state */ 			
		SI_MONITORING_RUNNING_STATE					=	1,	/* In this State SI Monitoring Timer is stopped */ 
		SI_MONITORING_STOPPED_STATE					=	2,  /* In this State SI Monitoring Timer is running */ 
		SI_MONITORING_EXPIRED_STATE					=	3,  /* In this state Timer is expired and status will be notified to application*/ 
		SI_MONITORING_MAX_STATE						=	4   /* this is undefined (or) MAX state of SI Monitoring */		
	}SI_MONITORING_STATE;

#ifdef FEATURE_SI_MONITORING

/* Function pointer is used to notify the SIMonitoring status to EPGENativelayer*/   
typedef STATUS (*SI_MONITORING_CALLBACK)(UBYTE status);

/****************Function Exposed from AppEngine Module****************************************/

/**********************************************************************************************
*
* Function Name		:	ENGAPISIMonitoringRegisterHandler(SIMONITORING_CALLBACK)
*
* Description 		:   This function is used to Register/Deregister the SIMonitoring Status
*						notification. 
*
* Arguments			:	SIMONITORING_CALLBACK -This callback function is used to notify native-layer with status.
*						
* Returns			:   void- Returns none. 
*
***********************************************************************************************/
void
	ENGAPISIMonitoringRegisterHandler(SI_MONITORING_CALLBACK callback_handler);

/**********************************************************************************************
*
* Function Name		:	ENGAPISIMonitoringSetMode
*
* Description 		:   This function is used to Enable/Disable the SIMonitoring Feature
*						By default the feature is enabled on bootup.
*
* Arguments			:	_in_ BOOLEAN enable - This can have two possible values TRUE/FALSE
*						to enable/disable the feature.
*
* Returns			:   void - Returns none.
*
***********************************************************************************************/
void 
	ENGAPISIMonitoringSetMode(_in_ BOOLEAN enable);

/****************Functions Internal To AppEngine Module****************************************/

/***********************************************************************************************
*
*Function Name		:   SIMONITORING_Init
*
*Description 		:   This function is used to initialises the simonitoring module. 
*
*Arguments  		:   None.
*
*Returns     		:	STATUS_OK on success, Other STATUS value if an error occurred.
*
************************************************************************************************/
STATUS
    SIMONITORING_Init(void);

/************************************************************************************************
*
*Function Name    	:   SIMONITORING_Handler
*
*Description 		:   Handles notification of event recieved from core and 
*						simonitoring state transition.
*
*Arguments			:   _in_ ULONG  event  - EV_HOME_TS_MONITORING_STATUS-Event is received 
*								from core whenever there is a change in Home TS monitoring.
*
*                		_in_ void *payload - Payload has status of Home TS monitoring as below 
*
*						HOME_TS_MONITORING_STARTED-	This Payload data is notified from core 
*								whenever the STB is able to receive SI&EMM Table.	
*										(OR)
*						HOME_TS_MONITORING_STOPPED-	This Payload data is notified from core 
*								whenever the STB is not able to receive SI&EMM Table.		
*
*Returns     		:   STATUS_OK on success, Other STATUS value if an error occurred.
*
************************************************************************************************/
STATUS
    SIMONITORING_Handler(_in_ ULONG  event,_in_ void *payload);

#endif/* End of _SIMONITORING_H*/

#endif/* FEATURE_SI_MONITORING */

