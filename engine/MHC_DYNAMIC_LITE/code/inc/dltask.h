/******************************************************************************
*           Copyright (c) 2011       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  Dynamic Lite                                        *
*  Task/Module Name    :  DL Task                                             *
*  File Name           :  dltask.h                                            *
*  Author              :  Ashish Gupta                                        *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Dynamic lite Task creation and handling events      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   1.40  $$Author:   ashishg   $$Date:   apr 25 2011 15:57:44  $ *
*                                                                             *
******************************************************************************/

#ifndef _DL_TASK_H_
#define _DL_TASK_H_

#define DLQ_SIZE          (32)
#define DLSTACK_SIZE    (8192)
#define DL_TASK_PRIORITY (204)

/*********************************************************************/
/* Function: DLTASK_CreateOSTask                                     */
/*                                                                   */
/* Description:Function to create DL Task                            */
/*                                                                   */
/* Parameters: void                                                  */
/*                                                                   */
/* Returns:    void                                                  */
/*********************************************************************/
void DLTASK_CreateOSTask(void);

/*********************************************************************/
/* Function: DLTASK_SetHandlerList                                   */
/*                                                                   */
/* Description:Function to set the handler list for DL Task.         */
/*                                                                   */
/* Parameters: IN - pointer to EVENTHDL                              */
/*                                                                   */
/* Returns:    void                                                  */
/*********************************************************************/
void DLTASK_SetHandlerList(_in_ const EVENTHDL *h);

/*********************************************************************/
/* Function: DLTASK_HandleEvent                                      */
/*                                                                   */
/* Description:Function to handle events for DL Task                 */
/*             Core will call this event from task rutine            */
/*                                                                   */
/* Parameters: IN - Event                                            */
/*             IN - void * to event Payload                          */
/*                                                                   */
/* Returns: DL_OK - Sucess                                           */
/*          DL_ERROR - Failure                                       */
/*********************************************************************/
DL_STATUS DLTASK_HandleEvent(_in_ ULONG event, _in_ void *payload);

/*********************************************************************/
/* Function: DLTASK_SendSelfEvent                                    */
/*                                                                   */
/* Description:Function to send self events to DL Task               */
/*                                                                   */
/* Parameters: IN - Event                                            */
/*             IN - void * to event Payload                          */
/*             IN - Payload Length                                   */
/*                                                                   */
/* Returns: DL_OK - Sucess                                           */
/*          DL_ERROR - Failure                                       */
/*********************************************************************/
DL_STATUS DLTASK_SendSelfEvent(_in_ ULONG event, _in_ void *payload,
                                _in_ USHORT payload_length);


#endif /* _DL_TASK_H_ */


