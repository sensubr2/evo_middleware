/******************************************************************************
*           Copyright (c) 2006       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  Statistic Engine                                    *
*  Task/Module Name    :  Statistic Engine Host Port (HP) Module			  *
*  File Name           :  setask.h										  *
*  Author              :  Dipankar Dey                                        *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface HP OS porting module					  *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*                                                                             *
*                                                                             *
*                                                                             *
*                                                                             *
*******************************************************************************/

#ifndef _SE_TASK_H
#define _SE_TASK_H


#define SEQ_SIZE            (20)
#define SESTACK_SIZE    (3000)
#define SE_TASK_PRIORITY (220)

typedef struct 
	_SE_EVENTHDL_
	{
	    SEULONG event;
	    SEULONG event_mask;
	    SESTATUS (*Handler) (SEULONG event, void *payload);
	} SEEVENTHDL;


/**************************************************
 *	  SE_OS_CreateProcess
 **************************************************
 * Is called to create process, queue and so on, as required 
 * by used OS.
 * 
 **************************************************
 *
 **************************************************
 *	Return values:
 *	SESTATUS_OK 		- if task was successfully created
 *	SESTATUS_ERROR	 - if task was not created for any reason.
 */
int SE_OS_CreateProcess(void);



SESTATUS 
	SEAPI_HandleSEEvent(SEULONG event, void *payload);

/****************************************************************************
 *
 *  Function Name : SEAPI_SetHandlerList 
 *  Description   : This funtion will sets the main event handler list
 *
 *
 *  Arguments In    : *h - event handler list
 *                  
 *                   
 *  Modifies      :
 *  Returns       : STATUS    
 *                  OK                  On successful 
 *                  NOT_OK              On failure
 *    
 ******************************************************************************/
SESTATUS 
	SEAPI_SetHandlerList(const SEEVENTHDL * h);

/****************************************************************************
 *
 *  Function Name : SEAPI_SendSelfEvent 
 *  Description   : This funtion will post an event to SE task
 *
 *
 *  Arguments In    : event
 *                  : *payload          Pointer to payload
 *                  : payload_length    Length of payload.
 *                  
 *                   
 *  Modifies      :
 *  Returns       : STATUS    
 *                  OK                  On successful 
 *                  ILLEGAL_PARAMETER   if payload is null or payload 
 *                                      length > OS_MAX_PAYLOAD_SIZE
 *                  NOT_OK              On failure
 *    
 ******************************************************************************/
SESTATUS 
	SEAPI_SendSelfEvent (SEULONG event, void *payload, SEUSHORT payload_length);

#endif
