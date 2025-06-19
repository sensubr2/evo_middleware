/*****************************************************************************
*  Copyright (c) 2013       : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Service Provider Referemce API implementation
*  Task/Module Name    : SP REF DEVICES
*  File Name           : ref_notifications.h
*  Author              : Aruna
*  Originated          : 27-July-2017
*
*  Description         : This file provides the interfaces to interact
*                        with the REF DEVICES module
*
******************************************************************************/

#ifndef __REF_DEVICES_H__
#define __REF_DEVICES_H__


#define JSON_RESP_BUFFER_SIZE   2048u   /* 1024u */

SYSTEM_STATUS Ref_Notification_FrameNotificationJSONResp(char *buffer);

#endif /* __REF_DEVICES_H__ */
