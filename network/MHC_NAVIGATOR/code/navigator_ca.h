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

#ifndef NAV_CA_H_INCLUDED
#define NAV_CA_H_INCLUDED


typedef enum _nav_ca_status
{
    NAV_CA_STATUS_NOT_OK,
    NAV_CA_STATUS_ASYNC,
    NAV_CA_STATUS_NOT_SUPPORTED,
    NAV_CA_STATUS_OK
} NAV_CA_STATUS;

typedef NAV_CA_STATUS (*NAV_CA_Cb) (NAV_AUTHENTICATION_STATUS auth_status,
                                    NAV_UBYTE *p_udn);

NAV_CA_STATUS NAV_CA_StartAuthentication(NAV_UBYTE *p_ip, NAV_USHORT port_no,
                                         NAV_UBYTE *p_udn, NAV_CA_Cb callback);

NAV_CA_STATUS NAV_CA_StopAuthentication(NAV_UBYTE *p_data);

NAV_BOOL NAV_CA_IsUpnpCaInitialized(void);

NAV_CA_STATUS NAV_CA_InitUpnpCa(void);

NAV_CA_STATUS NAV_CA_UnInitUpnpCa(void);

#endif /* NAV_CA_H_INCLUDED  */
