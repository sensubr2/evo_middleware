/******************************************************************************
*           Copyright (c) 2012       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  System                                              *
*  Task/Module Name    :  engine task                                         *
*  File Name           :  engtask.h
*  Author              :   Frank                                              *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Header file  for engine task                        *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   1.00  $$Author:   Frank  $$Date:   May 31 2012 10:45:02  $    *
*                                                                             *
******************************************************************************/
#ifndef _ENGINE_TASK_H_
#define _ENGINE_TASK_H_

typedef enum _ENGINE_EVENT_ID
{
    ENGINE_EVENT_ID_RETRIEVE_SERVICE,
    ENGINE_EVENT_ID_RETRIEVE_SI_ACTUAL_NETWORK,
    ENGINE_EVENT_ID_RETRIEVE_SI_ACTUAL_TS,
    ENGINE_EVENT_ID_RETRIEVE_SI_ACTUAL_SERVICES,
    ENGINE_EVENT_ID_RETRIEVE_SI_SERVICE,
    ENGINE_EVENT_ID_RETRIEVE_SI_TIME,
    ENGINE_EVENT_ID_RETRIEVE_SI_EVENT,
    ENGINE_EVENT_ID_RETRIEVE_SI_EVENTS,
    ENGINE_EVENT_ID_GLOBAL_START_SEARCH,
    ENGINE_EVENT_ID_GLOBAL_SEARCH_RETRIEVE_PAGE,
    ENGINE_EVENT_ID_AUTOCOMPLETE_START_SEARCH,
    ENGINE_EVENT_ID_GLOBAL_SEARCH_DISPOSE,
    ENGINE_EVENT_ID_GLOBAL_STOP_SEARCH,
    //Add above this
    ENGINE_EVENT_ID_MAX
}ENGINE_EVENT_ID;

typedef void (*ENGINE_EVENT_Clbk)(void *payload);

/*******************************************************************************
 *                          Public Function Prototypes                         *
 ******************************************************************************/

/*! \brief Method for initalization of Engine Task
 *  Called during the start up
 */
void ENGTASK_Init(void);

/*! \brief Method to self post the event to the Engine task queue
 *  Note: For an given Event, the callback should be unique if called more than once.
 *
 *  \param[in] event - ENGINE_EVENT_ID value
 *  \param[in] callback - ENGINE_EVENT_Clbk function handler to be called
 *  \param[in] message - Message payload
 *  \param[in] message_len - Message payload length
 *
 * @retval #SYSTEMITC_OK
 * @retval #SYSTEMITC_ERR_PARAMETER
 * @retval #SYSTEMITC_NOT_OK
 */
SYSTEM_STATUS ENGTASK_SendAppEventToEngine(uint32_t event,
                                          ENGINE_EVENT_Clbk callback,
                                          void *message,
                                          USHORT message_len);

#endif

