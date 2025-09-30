/*****************************************************************************
*  Copyright (c) 2015  : CISCO
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in CISCO. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name         : Evolution
*  Task/Module Name     : VWSD
*  File Name            : vwsd_api.h
*  Author               : Senthil Nathan D
*  Originated           :
*
*  Description          :  Header file with data structures and API's
*
******************************************************************************/
#ifndef __VWSD_SERVICE_H__
#define __VWSD_SERVICE_H__


/*! \file vwsd_service.c
 *  \brief  API header file for VWSD component
 *      Calls to start service and handle service requests.
 */


/*--------------------------------------------
             VWSD_HandleCreateService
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
    \return VWSD_API_STATUS_OK / VWSD_API_STATUS_NOT_OK
*/
VWSD_STATUS VWSD_HandleCreateService(void);

/*--------------------------------------------
             VWSD_HandleDestroyService
--------------------------------------------*/
/*!
    \brief
         Call to destroy the remote ui service.
        Disable the Device
        Destroy the service
        UnRegisters callback for GetCompaitbleUis action
        UnRegisters listener for upnp status change

    \param[in] void
    \return VWSD_API_STATUS_OK / VWSD_API_STATUS_NOT_OK
*/
VWSD_STATUS VWSD_HandleDestroyService(void);


/*--------------------------------------------
             VWSD_StartService
--------------------------------------------*/
/*!
    \brief
         VWSD_StartService starts the RUI service by enabling the device

    \param None
    \return VWSD_SERVICE_STATUS_OK / VWSD_SERVICE_STATUS_NOT_OK
*/

VWSD_STATUS VWSD_StartService(void);

/*--------------------------------------------
             VWSD_StopService
--------------------------------------------*/
/*!
    \brief
         VWSD_StartService stops the RUI service by disabling the device

    \param None
    \return VWSD_SERVICE_STATUS_OK / VWSD_SERVICE_STATUS_NOT_OK
*/
VWSD_STATUS VWSD_StopService(void);

#endif /* __VWSD_SERVICE_H__ */



