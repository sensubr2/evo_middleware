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
*  Description         :  Contains dummy functions for CA authentication.
*                         This function will be called when no authentication
*                         is required.
*
*****************************************************************************/

/* Includes */
#include "parambagtypes.h"
#include "parambagapi.h"
#include "navitypes.h"
#include "naviapi.h"
#include "navigator_dummy_ca.h"
#include "navigator_port.h"
#include "navigator_internal.h"

/* Callback function prototype */
static NAV_DUMMY_CA_STATUS NAV_DUMMY_CA_CallClientCallback(NAV_AUTHENTICATION_STATUS auth_status,
                                                           NAV_UBYTE *p_udn,
                                                           NAV_ULONG cookie,
                                                           NAV_DUMMY_CA_Cb nav_ca_cb);

/******************************************************************************
 *
 *  Function Name :NAV_DUMMY_CA_StartDummyAuthentication
 *
 ******************************************************************************/
/*!
 *  \brief: Starts the dummy SAC authentication. This acts as a pass through
 *          and sent the success notification to the caller module
 *
 *  \return NAV_DUMMY_CA_STATUS
 *
 ******************************************************************************/
NAV_DUMMY_CA_STATUS NAV_DUMMY_CA_StartDummyAuthentication(
                       NAV_UBYTE *p_ip_address, NAV_USHORT port_num,
                       NAV_UBYTE *p_udn, NAV_ULONG cookie,
                       NAV_DUMMY_CA_Cb nav_dummy_ca_cb)
{
    NAV_DUMMY_CA_STATUS status = NAV_DUMMY_CA_STATUS_NOT_OK;

    NAV_LOG_DECLARE_FUNCTION("NAV_DUMMY_CA_StartDummyAuthentication");

    status = NAV_DUMMY_CA_CallClientCallback(NAV_AUTHENTICATION_DUMMY,
                                            p_udn, cookie, nav_dummy_ca_cb);

    NAV_LOG_HIGH_REPORT((NAV_TRACE_INFO_HIGH_REPORT,"status:%d", status));

    return status;
}

/******************************************************************************
 *
 *  Function Name : NAV_DUMMY_CA_StopDummyAuthentication
 *
 ******************************************************************************/
/*!
 *  \brief: Stops the dummy SAC authentication. This acts as a pass through
 *          and sent the success notification to the caller module
 *
 *  \return NAV_DUMMY_CA_STATUS
 *
 ******************************************************************************/
NAV_DUMMY_CA_STATUS NAV_DUMMY_CA_StopDummyAuthentication(NAV_UBYTE *p_udn)
{
    NAV_LOG_DECLARE_FUNCTION("NAV_DUMMY_CA_StopAuthentication");

    NAV_LOG_HIGH_REPORT((NAV_TRACE_INFO_HIGH_REPORT,"Returning OK"));

    return NAV_DUMMY_CA_STATUS_OK;
}

/******************************************************************************
 *
 *  Function Name : NAV_DUMMY_CA_CallClientCallback
 *
 ******************************************************************************/
/*!
 *  \brief: This function will call the callback that the client registerd
 *          when requested for dummy authentication.
 *
 *  \return NAV_DUMMY_CA_STATUS
 *
 ******************************************************************************/
static NAV_DUMMY_CA_STATUS NAV_DUMMY_CA_CallClientCallback(NAV_AUTHENTICATION_STATUS auth_status,
                                                           NAV_UBYTE *p_udn,
                                                           NAV_ULONG cookie,
                                                           NAV_DUMMY_CA_Cb nav_ca_cb)
{
    NAV_DUMMY_CA_STATUS status = NAV_DUMMY_CA_STATUS_NOT_OK;

    NAV_LOG_DECLARE_FUNCTION("NAV_DUMMY_CA_CallClientCallback");

    status = nav_ca_cb(auth_status, p_udn, cookie);

    NAV_LOG_HIGH_REPORT((NAV_TRACE_INFO_HIGH_REPORT,"status:%d", status));

    return status;
}

