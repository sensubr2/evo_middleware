/******************************************************************************
*           Copyright (c) 2006       : NDS                                    *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  AppEngine                                           *
*  Task/Module Name    :  ITV Event Handling.                                 *
*  File Name           :  itvevent.h                                          *
*  Author              :  Franklin Suvi Jesudhas                              *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  This file contails all the event handling functions *
*                         prototype related to interactive module.            *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   1.0  $$Author:   FranklinJ  $$Date:   July 07 2011 10:57:12   *
*                                                                             *
******************************************************************************/

#ifndef _ITVEVENT_H_
#define _ITVEVENT_H_

/*****************************************************************************
*
* Function Name :   ITVEVENT_IVGHandler
* Description   :   Handler for IVG events that may cause iTV to
*                   be unloaded. The status of iVG is checked.
*
* Parameters    :   event       the event fired
*                   payload     the event payload
* Changes       :
* Returns       :   OK
*
*****************************************************************************/
#ifndef DISABLE_INTERACTIVE_HANDLING
STATUS
    ITVEVENT_IVGHandler(ULONG event, void *payload);
#endif

/*****************************************************************************
*
* Function Name :   ITVEVENT_OnApplicationExit
* Description   :   Handler for ITV exit event
*
* Parameters    :   None
*
* Changes       :
* Returns       :   OK
*
*****************************************************************************/

STATUS
    ITVEVENT_OnApplicationExit(void);

#endif

