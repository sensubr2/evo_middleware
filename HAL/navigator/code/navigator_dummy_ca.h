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

#ifndef NAV_DUMMY_CA_H_INCLUDED
#define NAV_DUMMY_CA_H_INCLUDED

typedef enum _nav_dummy_ca_status
{
    NAV_DUMMY_CA_STATUS_NOT_OK,
    NAV_DUMMY_CA_STATUS_ASYNC,
    NAV_DUMMY_CA_STATUS_OK,
    NAV_DUMMY_CA_STATUS_LAST
} NAV_DUMMY_CA_STATUS;

typedef NAV_DUMMY_CA_STATUS
    (*NAV_DUMMY_CA_Cb) (NAV_AUTHENTICATION_STATUS auth_status, NAV_UBYTE *p_udn, NAV_ULONG cookie);

NAV_DUMMY_CA_STATUS NAV_DUMMY_CA_StartDummyAuthentication(NAV_UBYTE *p_ip_address, NAV_USHORT port_num,
                                                          NAV_UBYTE *p_udn, NAV_ULONG cookie,
                                                          NAV_DUMMY_CA_Cb nav_dummy_ca_cb);

NAV_DUMMY_CA_STATUS
        NAV_DUMMY_CA_StopDummyAuthentication(NAV_UBYTE *p_udn);

#endif /* NAV_DUMMY_CA_H_INCLUDED */

