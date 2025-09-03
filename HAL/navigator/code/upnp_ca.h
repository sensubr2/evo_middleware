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
*  Description         :  Prototypes of the api for MH Core Navigator module
*
*****************************************************************************/

#ifndef UPNP_CA_H_INCLUDED
#define UPNP_CA_H_INCLUDED

typedef enum _upnp_ca_status
{
    UPNP_CA_STATUS_NOT_OK,
    UPNP_CA_STATUS_NOT_INITIALISED,
    UPNP_CA_STATUS_INVALID_PARAM,
    UPNP_CA_STATUS_OK
} UPNP_CA_STATUS;

typedef enum _upnp_ca_auth_status
{
    UPNP_CA_AUTH_SUCCESS,
    UPNP_CA_AUTH_ERROR,
    UPNP_CA_AUTH_USER_CREDENTIALS_ERROR,
    UPNP_CA_AUTH_COMMUNICATION_ERROR,
    UPNP_CA_AUTH_INVALID_CREDENTIALS_ERROR,
    UPNP_CA_AUTH_SEC_DEVICE_ERROR,
    UPNP_CA_AUTH_DEVICE_PROBLEM_ERROR,
    UPNP_CA_AUTH_NUM_OF_DEVICES_EXCEED_ERROR,
    UPNP_CA_AUTH_SECURITY_ERROR,
    UPNP_CA_AUTH_TIMEOUT_ERROR,
    UPNP_CA_AUTH_SERVER_ERROR,
    UPNP_CA_AUTH_OUT_OF_RESOURCE,
    UPNP_CA_AUTH_SERVER_BUSY,
    UPNP_CA_AUTH_UNKNOWN_ERROR        
    
} UPNP_CA_AUTH_STATUS;

typedef struct _upnp_ca_auth_status_cb_pld
{
    UPNP_CA_AUTH_STATUS auth_status;
    NAV_ULONG session_handle;
} UPNP_CA_AUTH_STATUS_CB_PLD;

typedef UPNP_CA_STATUS (*UPNP_CA_AUTH_Cb)(UPNP_CA_AUTH_STATUS auth_status,
                                         NAV_UBYTE *p_unique_data, void *p_cookie);

typedef struct upnp_ca_cookie
{
    void *data;
    NAV_ULONG data_size;
} UPNP_CA_COOKIE;

UPNP_CA_STATUS UPNP_CA_StartAuthentication(NAV_UBYTE *p_unique_id,
               NAV_UBYTE *p_ip_address, NAV_USHORT port_no, 
               UPNP_CA_AUTH_Cb callback, UPNP_CA_COOKIE *cookie);

UPNP_CA_STATUS UPNP_CA_StopAuthentication(NAV_UBYTE *p_unique_id);

UPNP_CA_STATUS UPNP_CA_UnInitUpnpCa(void);

UPNP_CA_STATUS UPNP_CA_InitUpnpCa(void);

NAV_BOOL UPNP_CA_IsInitialized(void);

/* CQ2090153 */

UPNP_CA_STATUS UPNP_GetSacSessionIdFromUDN(NAV_ULONG *sac_session_id,NAV_UBYTE *p_unique_id);


#endif /* UPNP_CA_H_INCLUDED */
