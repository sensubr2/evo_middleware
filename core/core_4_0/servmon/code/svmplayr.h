/*****************************************************************************
*  Copyright (c) 1995  : DMV - DigiMedia Vision
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in DigiMedia Vision Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :
*  Task/Module Name    :  VOD Over IP
*  File Name           :  vodovrip.h
*  Author              :  Umesh NS
*  Originated          :  01/Aug/2005
*
*  Description         :
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:   aravindan  $$Date:   Feb 02 2007 21:11:26  $
*
******************************************************************************/
#ifndef SVMPLAYR_H
#define SVMPLAYR_H

STATUS ActionSVMPlayerStop(void *payload);
STATUS ActionSVMPlayerSetSpeed(void *payload);
STATUS ActionSVMPlayerSetPosition(void *payload);
STATUS ActionSVMPlayerPlay(void *pload);
STATUS ActionSVMPlayerDecoderControl(void *pload);
STATUS ActionSVMPlayerRunXconn(void * payload);
STATUS ActionSVMPlayerNotifyStreamEdge( void* payload);

STATUS VOD_CONN_Configure(SERVICE_REF service, XCONNECTION *xconn);
STATUS VOD_CONN_Run(XCONNECTION xconn);
STATUS VOD_CONN_Stop(XCONNECTION xconn);
STATUS VOD_CONN_Free(XCONNECTION xconn);

#if (defined IP_VOD_PLAYER_USED || defined ENABLE_HTTP_PLAYER)
#if defined(CDI)
extern void VodServmonCallback(XCONNECTION xconnection,
                               SHIM_IP_EVENT_TYPE event,
                               void *payload,
                               UBYTE payload_size);
#endif
#endif

#endif /*!SVMPLAYR_H*/



