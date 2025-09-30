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
*  Project Name        : Service Provider Context and Control Services
*  Task/Module Name    : SP CCS
*  File Name           : vwss_sp_ccs_notification.h
*  Author              : naval
*  Originated          : 03-March-2016
*
*  Description         : This file provides the interfaces to interact
*                        with the CCS module
*
******************************************************************************/
#ifndef __VWSS_SP_CCS_NOTIFICATION_H__
#define __VWSS_SP_CCS_NOTIFICATION_H__






STATUS VWSS_CCS_SP_NotifyCAViewingStatus(ULONG viewing_problem);
STATUS VWSS_CCS_SP_NotifyStreamState    (ULONG notification,STREAM_TYPE stream_type,LOCATOR *loc,ULONG speed, ULONG pos,UBYTE delivery_type,UBYTE delivery_sub_type);
STATUS VWSS_CCS_SP_UpdatePinStatus(ULONG status_reason);
void VWSS_CCS_SP_NotifySignalState(TUNING_STATUS current_tuning_status);
STATUS VWSS_CCS_SP_NotifyMuteChange(BOOLEAN mute_update);



#endif /* __VWSS_SP_CCS_H__ */

