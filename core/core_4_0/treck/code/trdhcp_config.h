/*****************************************************************************
*  Copyright (c) 1997-99  : NDS - News Digital Systems
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Broadcast Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name     : CORE
*  Task/Module Name : TRECK DHCP
*  File Name        : trdhcp_config.h
*  Author           : Divya K.V.
*  Originated       : 31/12/2012
*
*  Description      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:     $$Author:     $$Date:     $
*
******************************************************************************/


#ifndef _TRDHCP_CONFIG_H
#define _TRDHCP_CONFIG_H

#ifndef CORE_IP_TRECK_DHCP_TIMEOUT
#define CORE_IP_TRECK_DHCP_TIMEOUT (300)
#endif /* CORE_IP_TRECK_DHCP_TIMEOUT */

/* Projects can define CORE_IP_DHCP_VENDOR_CLASS_ID in project_defines.mk */
#ifndef CORE_IP_DHCP_VENDOR_CLASS_ID
#define CORE_IP_DHCP_VENDOR_CLASS_ID    "NDS:METRO:STB"
#endif /* !CORE_IP_DHCP_VENDOR_CLASS_ID */

#define MAX_LEN_DHCP_OPTION60_STRING        64
#define MAX_NUM_COEXISTING_NW_INTERFACES    2

BOOLEAN IsOfferValidationRequired(void);
UBYTE *GetConfig_DhcpOption60InReq(void);
UBYTE *GetConfig_DhcpOption60InOffer(void);

#ifdef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT
void SetConfig_DhcpOption60InReqBasedOnIfaceName(UBYTE *dhcp_vendor_class_id, UBYTE *iface_name);
UBYTE *GetConfig_DhcpOption60InReqBasedOnIfaceName(UBYTE *iface_name);
#endif/*ENABLE_MULTI_IF_COEXISTENCE_SUPPORT*/

#endif

