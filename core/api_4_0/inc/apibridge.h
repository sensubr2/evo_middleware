/*****************************************************************************
*  Copyright (c) 2001  : NDS
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : XTV - API 4
*  Task/Module Name    : Miscellaneous Section API
*  File Name           :
*  Author              : Sanjeev Murthy
*  Originated          :
*
*  Description         : Header file for BRIDGE API
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.3  $$Author:   CERQUEIA  $$Date:   Feb 14 2002 11:25:48  $
*
******************************************************************************/

#ifndef _APIBRIDGE_H
#define _APIBRIDGE_H

/* These interface names need to taken from project config if bridge is made of different interface 
    or there is a need to have bridge with differnt interface combination */
#define BRIDGE_INTERFACE_NAME               "br0"
#define BRIDGE_INTERFACE_NAME_LEN           (3U)
#define MOCA_INTERFACE_NAME_LEN             (4U)
#define MOCA_INTERFACE_NAME                 "eth1"
#define ETHERNET_INTERFACE_NAME             "eth0"
#define ETHERNET_INTERFACE_NAME_LEN         (4U)

void BridgeOpenInitilization(UBYTE *bridge_iface, UBYTE *bridged_iface_one, UBYTE *bridged_iface_two);

#endif /* #ifndef _APIBRIDGE_H */

