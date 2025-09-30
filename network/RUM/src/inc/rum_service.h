/*****************************************************************************
*  Copyright (c) 2011  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Broadcast Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name         : Evolution
*  Task/Module Name     : RUM
*  File Name                : rum_api.h
*  Author                   : Sujit P
*  Originated               :
*
*  Description              :  Header file with data structures and API's
*
******************************************************************************/
#ifndef __INC_SERVICE_RUM__
#define __INC_SERVICE_RUM__

#include "rum_common.h"

#define RUM_NO_ERROR				0
#define RUM_ERROR_ACTION_FAILED 	501
#define RUM_ERROR_NO_MEM 			603

typedef struct RUM_URIList_tag{
    uint8_t     urilength;
    char        uriValue[MAX_LABEL_URI_FIELD_LEN];
}RUM_URIList;
/*! \file rum_service.c
 *  \brief  API header file for RUM component
 *      Calls to start service and handle service requests.
 */


/*--------------------------------------------
             RUM_HandleCreateService
--------------------------------------------*/
/*!
    \brief
         Call to create the remote ui service.
        Creates the Device
        Creates the service
        Registers callback for GetCompaitbleUis action
        Registers listener for upnp status change
        Enables the device

    \param[in] void
    \return RUM_API_STATUS_OK / RUM_API_STATUS_NOT_OK
*/
RUM_STATUS RUM_HandleCreateService(void);

/*--------------------------------------------
             RUM_HandleDestroyService
--------------------------------------------*/
/*!
    \brief
         Call to destroy the remote ui service.
        Disable the Device
        Destroy the service
        UnRegisters callback for GetCompaitbleUis action
        UnRegisters listener for upnp status change

    \param[in] void
    \return RUM_API_STATUS_OK / RUM_API_STATUS_NOT_OK
*/
RUM_STATUS RUM_HandleDestroyService(void);


/*--------------------------------------------
             RUM_GetCompatibleUIs
--------------------------------------------*/
/*!
    \brief
         generate response and send for GetCompatibleUIs ation

    \param[in] action_request received over UPnP
    \param[out] action_result XML to be sent over UPnP
    \param[in] cookie   - sent by UPnP. Just send it back
    \param[in] action name
    \return RUM_API_STATUS_OK / RUM_API_STATUS_NOT_OK
*/
RUM_STATUS RUM_GetCompatibleUIs(SYSTEMUTIL_XML_Node_t action_request,SYSTEMUTIL_XML_Node_t action_result, void* cookie, char *action_name);

/*--------------------------------------------
             RUM_AppendElementsToUIListing
--------------------------------------------*/
/*!
    \brief
         generate response and send for GetCompatibleUIs ation

    \param[in] pointer to node for ui listing under hich xml tags are added
    \return RUM_SERVICE_STATUS_OK / RUM_SERVICE_STATUS_NOT_OK
*/
RUM_STATUS RUM_AppendElementsToUIListing(SYSTEMUTIL_XML_Node_t l_ui_element);

/*--------------------------------------------
			 RUM_GetErrorStringFromErrorCode
--------------------------------------------*/
/*!
	\brief
		 Get error string from error code
	\param[in] 	error_code
	\return 		char *  error string
*/
char* RUM_GetErrorStringFromErrorCode(const int32_t error_code);

/*--------------------------------------------
             RUM_UPNP_UpdateStatus
--------------------------------------------*/
/*!
    \brief
         perform action based on upnp status

    \param[in] upnp_flag set/not set
    \return RUM_API_STATUS_OK / RUM_API_STATUS_NOT_OK
*/
RUM_STATUS RUM_UPNP_UpdateStatus(bool upnp_flag);


/* GET/ SEt functions for global/ static variables*/
RUM_STATUS RUM_GetServiceHandle(SSM_UPNP_ServiceHdl *servHandle);

RUM_STATUS RUM_GetListenerHandle(SSM_UPNP_ListenerHdl *listHandle);

RUM_STATUS RUM_ServiceSetWriteFD(int32_t wr_fd);

RUM_STATUS RUM_ServiceGetWriteFD(int32_t *wr_fd);

/*--------------------------------------------
             RUM_StartService
--------------------------------------------*/
/*!
    \brief
         RUM_StartService starts the RUI service by enabling the device

    \param None
    \return RUM_SERVICE_STATUS_OK / RUM_SERVICE_STATUS_NOT_OK
*/

RUM_STATUS RUM_StartService(void);

/*--------------------------------------------
             RUM_StopService
--------------------------------------------*/
/*!
    \brief
         RUM_StartService stops the RUI service by disabling the device

    \param None
    \return RUM_SERVICE_STATUS_OK / RUM_SERVICE_STATUS_NOT_OK
*/
RUM_STATUS RUM_StopService(void);

#endif /* __INC_SERVICE_RUM__ */



