/*****************************************************************************
*  Copyright (c) 2000  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  Netfront Browser
*  Task/Module Name    :  Event Handler
*  File Name           :  netfronteventhandler.h
*  Author              :  Manmohan D
*
*  Description         :
*
******************************************************************************/

#ifndef NETFRONT_EVENTHANDLER_H_
#define NETFRONT_EVENTHANDLER_H_

/*******************************************************************************
* Function Name :   CaInfo_CAStatusChange
* Description   :   Notifies the occurance of the event from Core
*                   to listener registered by java script application
*
* Parameters    :   IN: event - Event Received from Core
*                   IN: payload - Payload Data Receieved from Core
*
* Returns       :   STATUS
*******************************************************************************/
STATUS CaInfo_CAStatusChange(_in_ ULONG event, _in_ void* payload);

/*******************************************************************************
* Function Name :   IPConfig_NetworkStatusHandler
* Description   :   Notifies the occurance of the event from Core
*                   to listener registered by java script application
*
* Parameters    :   IN: event - Event Received from Core
*                   IN: payload - Payload Data Receieved from Core
*
* Returns       :   STATUS
*******************************************************************************/
#ifdef ENABLE_PLUGIN_IP_SUPPORT
STATUS IPConfig_NetworkStatusHandler(_in_ ULONG event, _in_ void *payload);
#endif
/*******************************************************************************
* Function Name :   CableVODEventHandler
* Description   :   Notifies the occurance of the event from Core
*                   to listener registered by java script application
*
* Parameters    :   IN: event - Event Received from Core
*                   IN: payload - Payload Data Receieved from Core
*
* Returns       :   STATUS
*******************************************************************************/
#ifdef NFP_SERVICE_GROUP_ACQUISITION_ASYNC
STATUS CableVODEventHandler (ULONG event, void *payload);
#endif

#endif

