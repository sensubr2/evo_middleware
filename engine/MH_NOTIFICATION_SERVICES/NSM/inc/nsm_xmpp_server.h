/*****************************************************************************
*  Copyright (c) 2014 : Cisco Video Technologies India Pvt Ltd
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in Cisco Video Technologies India Pvt Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Cisco NSM(Notification server Manager) Component
*  Task/Module Name    : NSM Component
*  File Name           : nsm_xmpp_server.h
*  Author              : Abhay/Surendra
*  Originated          :
*
*  Description         :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:Surendra/Abhay     $$Date:   Aug 03 2015 $
*
******************************************************************************/

#ifndef NSM_XMPP_SERVER_H_
#define NSM_XMPP_SERVER_H_

#ifdef __cplusplus
extern "C"
{
#endif

NSM_STATUS NSM_XMPP_SERVER_CreateXMPPAccount(XMPP_ACCOUNT_INFO *account_info, TMS_CLIENT_DEVICE_TYPE device_type);
NSM_STATUS NSM_XMPP_SERVER_DeleteXMPPAccount(XMPP_ACCOUNT_INFO *account_info);
NSM_STATUS NSM_XMPP_SERVER_UpdateDomainInfo(uint8_t *ip_str);

#ifdef __cplusplus
};
#endif

#endif /* NSM_XMPP_SERVER_H_ */
