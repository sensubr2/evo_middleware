/*****************************************************************************
*  Copyright (c) 2001  : NDS
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  MH Core Service Layer
*  Task/Module Name    :  NAVIGATOR
*  File Name           :  navigator_ca.c
*  Author              :  Ajith J
*  Originated          :  26/4/2013
*
*  Description         :  Contains wrapper functions through which navigator 
*                         module will communicate to UPNP CA.
*
*****************************************************************************/

/* Includes */
#include "type.h"
#include "parambagtypes.h"
#include "parambagapi.h"
#include "navitypes.h"
#include "naviapi.h"
#include "navigator_ca.h"
#include "upnp_ca.h"
#include "navigator_port.h"
#include "navigator_internal.h"


/* Callback function prototype */
UPNP_CA_STATUS NAV_AUTHMGR_AUTHCallBack(UPNP_CA_AUTH_STATUS auth_status,
                                        NAV_UBYTE *p_udn, void *p_cookie);

static NAV_AUTHENTICATION_STATUS NAV_CA_GetNavAuthStatusFromUpnpAuthStatus(
                                        UPNP_CA_AUTH_STATUS upnp_auth_status);

static NAV_AUTHENTICATION_STATUS NAV_CA_ConvertUpnpCaAuthToNavigatorAuthStatus(
                    UPNP_CA_AUTH_STATUS upnp_auth_status);

/**************************************************/
/*        API's exposed to external modules       */
/**************************************************/

/******************************************************************************
 *
 *  Function Name : NAV_CA_StartAuthentication
 *
 ******************************************************************************/
/*!
 *  \brief: Wrapper fuinction which calls UPNP api to start the SAC
 *          authentication.
 *
 *  \return NAV_CA_STATUS
 *
 ******************************************************************************/
NAV_CA_STATUS NAV_CA_StartAuthentication(NAV_UBYTE *p_ip, NAV_USHORT port_no,
                                    NAV_UBYTE *p_udn, NAV_CA_Cb callback)
{
    NAV_CA_STATUS nav_ca_status = NAV_CA_STATUS_NOT_OK;
    UPNP_CA_COOKIE cookie = {0};

    NAV_LOG_DECLARE_FUNCTION("NAV_CA_StartAuthentication");
    NAV_LOG_HIGH_REPORT((NAV_TRACE_INFO_HIGH_REPORT,"p_udn[%s]", p_udn));

    cookie.data = (void*)callback;

    if (UPNP_CA_STATUS_OK == UPNP_CA_StartAuthentication(p_udn, p_ip, port_no,
                    NAV_AUTHMGR_AUTHCallBack, &cookie))
    {
        nav_ca_status = NAV_CA_STATUS_OK;
    }

    NAV_LOG_HIGH_REPORT((NAV_TRACE_INFO_HIGH_REPORT,"nav_ca_status[%d]", nav_ca_status));

    return nav_ca_status;
}

/******************************************************************************
 *
 *  Function Name : NAV_CA_StopAuthentication
 *
 ******************************************************************************/
/*!
 *  \brief: Wrapper fuinction which calls UPNP api to stop the SAC
 *          authentication.
 *
 *  \return NAV_CA_STATUS
 *
 ******************************************************************************/
NAV_CA_STATUS NAV_CA_StopAuthentication(NAV_UBYTE *p_udn)
{
    NAV_CA_STATUS nav_ca_status = NAV_CA_STATUS_NOT_OK;

    NAV_LOG_DECLARE_FUNCTION("NAV_CA_StopAuthentication");
    NAV_LOG_HIGH_REPORT((NAV_TRACE_INFO_HIGH_REPORT,"p_udn[%s]", p_udn));

    if(UPNP_CA_STATUS_OK == UPNP_CA_StopAuthentication(p_udn))
    {
        nav_ca_status = NAV_CA_STATUS_OK;
    }

    NAV_LOG_HIGH_REPORT((NAV_TRACE_INFO_HIGH_REPORT,"nav_ca_status[%d]", nav_ca_status));

    return nav_ca_status;
}

/******************************************************************************
 *
 *  Function Name : NAV_AUTHMGR_AUTHCallBack
 *
 ******************************************************************************/
/*!
 *  \brief: Callback function which will be triggered by UPNP CA module on
 *          receiving the SAC authentication status.
 *
 *  \return NAV_CA_STATUS
 *
 ******************************************************************************/
UPNP_CA_STATUS NAV_AUTHMGR_AUTHCallBack(UPNP_CA_AUTH_STATUS auth_status,
                                        NAV_UBYTE *p_udn, void *p_cookie)
{
    UPNP_CA_STATUS upnp_ca_status = UPNP_CA_STATUS_NOT_OK;
    UPNP_CA_COOKIE *p_nav_cookie = (UPNP_CA_COOKIE*)p_cookie;
    NAV_CA_STATUS nav_ca_status = NAV_CA_STATUS_NOT_OK;
    NAV_AUTHENTICATION_STATUS nav_auth_status = NAV_AUTHENTICATION_FAILED;

    NAV_LOG_DECLARE_FUNCTION("NAV_AUTHMGR_AUTHCallBack");

    if (p_nav_cookie != NULL && p_nav_cookie->data != NULL)
    {
        nav_auth_status = NAV_CA_GetNavAuthStatusFromUpnpAuthStatus(auth_status);
        nav_ca_status = ((NAV_CA_Cb)p_nav_cookie->data)(nav_auth_status, p_udn);
    }

    if ((NAV_CA_STATUS_OK == nav_ca_status) ||
        (NAV_CA_STATUS_ASYNC == nav_ca_status))
    {
        upnp_ca_status = UPNP_CA_STATUS_OK;
    }

    NAV_LOG_HIGH_REPORT((NAV_TRACE_INFO_HIGH_REPORT,"nav_ca_status[%d]", upnp_ca_status));

    return upnp_ca_status;
}

/******************************************************************************
 *
 *  Function Name : NAV_CA_GetNavAuthStatusFromUpnpAuthStatus
 *
 ******************************************************************************/
/*!
 *  \brief: Function used to map the UPNP_CA_AUTH_STATUS to NAV_AUTHENTICATION_STATUS.
 *
 *  \return NAV_AUTHENTICATION_STATUS
 *
 ******************************************************************************/
static NAV_AUTHENTICATION_STATUS NAV_CA_GetNavAuthStatusFromUpnpAuthStatus(
                                        UPNP_CA_AUTH_STATUS upnp_auth_status)
{
    NAV_AUTHENTICATION_STATUS nav_auth_status = NAV_AUTHENTICATION_FAILED;

    nav_auth_status = NAV_CA_ConvertUpnpCaAuthToNavigatorAuthStatus(upnp_auth_status);

    return nav_auth_status;
}

/******************************************************************************
 *
 *  Function Name : NAV_CA_UnInitUpnpCa
 *
 ******************************************************************************/
/*!
 *  \brief: Function used to uninitialize the device authentication module.
 *
 *  \return NAV_CA_STATUS_OK: If uninit is successfull
 *          NAV_CA_STATUS_NOT_OK: else
 ******************************************************************************/
NAV_CA_STATUS NAV_CA_UnInitUpnpCa(void)
{
    NAV_CA_STATUS status = NAV_CA_STATUS_OK;

    if (UPNP_CA_STATUS_OK != UPNP_CA_UnInitUpnpCa())
    {
        status = NAV_CA_STATUS_NOT_OK;
    }

    return status;
}

/******************************************************************************
 *
 *  Function Name : NAV_CA_InitUpnpCa
 *
 ******************************************************************************/
/*!
 *  \brief: Function used to initialize the device authentication module.
 *
 *  \return NAV_CA_STATUS_OK: If uninit is successfull
 *          NAV_CA_STATUS_NOT_OK: else
 ******************************************************************************/
NAV_CA_STATUS NAV_CA_InitUpnpCa(void)
{
    NAV_CA_STATUS status = NAV_CA_STATUS_OK;

    if (UPNP_CA_STATUS_OK != UPNP_CA_InitUpnpCa())
    {
        status = NAV_CA_STATUS_NOT_OK;
    }

    return status;
}

/******************************************************************************
 *
 *  Function Name : NAV_CA_IsUpnpCaInitialized
 *
 ******************************************************************************/
/*!
 *  \brief: Function used to find whether the device authentication module
 *          is initialised or not.
 *
 *  \return NAV_TRUE: If device authentication module is initialised
 *          NAV_FALSE: else
 ******************************************************************************/
NAV_BOOL NAV_CA_IsUpnpCaInitialized(void)
{
    return UPNP_CA_IsInitialized();
}

/******************************************************************************
 *
 *  Function Name : NAV_CA_ConvertUpnpCaAuthToNavigatorAuthStatus
 *
 ******************************************************************************/
/*!
 *  \brief: Function used to convert upnp ca status to navigator auth status
 *
 *  \return NAV_AUTHENTICATION_STATUS: If device authentication success or failure
 ******************************************************************************/
static NAV_AUTHENTICATION_STATUS NAV_CA_ConvertUpnpCaAuthToNavigatorAuthStatus(
                    UPNP_CA_AUTH_STATUS upnp_auth_status)
{
    NAV_AUTHENTICATION_STATUS nav_auth_status = NAV_AUTHENTICATION_FAILED;
    
    switch(upnp_auth_status)
    {
        case UPNP_CA_AUTH_SUCCESS:
            nav_auth_status = NAV_AUTHENTICATION_SUCCESS;
        break;

        case UPNP_CA_AUTH_ERROR:
            nav_auth_status = NAV_AUTHENTICATION_ERROR;
        break;

        case UPNP_CA_AUTH_USER_CREDENTIALS_ERROR:
            nav_auth_status = NAV_AUTHENTICATION_USER_CREDENTIALS_ERROR;
        break;

        case UPNP_CA_AUTH_COMMUNICATION_ERROR:
            nav_auth_status = NAV_AUTHENTICATION_COMMUNICATION_ERROR;
        break;

        case UPNP_CA_AUTH_INVALID_CREDENTIALS_ERROR:
            nav_auth_status = NAV_AUTHENTICATION_INVALID_CREDENTIALS_ERROR;
        break;

        case UPNP_CA_AUTH_SEC_DEVICE_ERROR:
            nav_auth_status = NAV_AUTHENTICATION_SEC_DEVICE_ERROR;
        break;

        case UPNP_CA_AUTH_DEVICE_PROBLEM_ERROR:
            nav_auth_status = NAV_AUTHENTICATION_DEVICE_PROBLEM_ERROR;
        break;

        case UPNP_CA_AUTH_NUM_OF_DEVICES_EXCEED_ERROR:
            nav_auth_status = NAV_AUTHENTICATION_NUM_OF_DEVICES_EXCEED_ERROR;
        break;

        case UPNP_CA_AUTH_SECURITY_ERROR:
            nav_auth_status = NAV_AUTHENTICATION_SECURITY_ERROR;
        break;

        case UPNP_CA_AUTH_TIMEOUT_ERROR:
            nav_auth_status = NAV_AUTHENTICATION_TIMEOUT_ERROR;
        break;

        case UPNP_CA_AUTH_SERVER_ERROR:
            nav_auth_status = NAV_AUTHENTICATION_SERVER_ERROR;
        break;

        case UPNP_CA_AUTH_OUT_OF_RESOURCE:
            nav_auth_status = NAV_AUTHENTICATION_OUT_OF_RESOURCE;
        break;

        case UPNP_CA_AUTH_SERVER_BUSY:
            nav_auth_status = NAV_AUTHENTICATION_SERVER_BUSY;
        break;  

        case UPNP_CA_AUTH_UNKNOWN_ERROR:
        default:
            nav_auth_status = NAV_AUTHENTICATION_UNKNOWN_ERROR;
        break;          

    }
    return nav_auth_status;
    
}


