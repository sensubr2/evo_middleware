/*****************************************************************************
*  Copyright (c) 2001  : NDS Ltd
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name         :  Media Gateway to IP client TMS message
*  Task/Module Name :  Notification services
*  File Name              :  mgw_tms.h
*  Author                  :  Abhay Kant
*  Originated             :
*
*  Description            :  To get/set notificatons from GW to IP client box
*
*                      :
*
******************************************************************************/

#ifndef MGW_TMS_H_
#define MGW_TMS_H_

#if defined(ENABLE_NOTIFICATION_SERVER_SUPPORT) && defined(ENABLE_MGW_IPC_SW_DLD_SERVER_SUPPORT)
void MGWTMS_SendXmppNotification(IPC_STB_SW_DOWNLOAD_INFO *sw_download_info);
#endif

#if defined(FEATURE_MGW_IPC_DB_DOWNLOAD_SUPPORT) && defined(ENABLE_NOTIFICATION_SERVER_SUPPORT)
SYSTEM_STATUS MGW_TMS_Init(void);
SYSTEM_STATUS MGW_TMS_Term(void);
#endif

#endif /* MGW_TMS_H_ */

