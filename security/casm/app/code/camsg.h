/*****************************************************************************
*  Copyright (c) 2001  : NDS - News Digital Systems
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  CORE
*  Task/Module Name    :  CA Generic Interface
*  File Name           :  CaMsg.h
*  Author              :  Nicholas Howroyd
*  Originated          :  02 July 2001
*
*  Description         :  Message header for NDS Jupiter N3T009 based CA Module
*			           :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*	08.01.96 - v1.0		Initial version.
*
*  $Revision:   1.0  $$Author:   HOWROYDN  $$Date:   Nov 02 2001 16:48:50  $
*
******************************************************************************/

#ifndef CAMSG_H
#define CAMSG_H

/**************
*   Defines   *  
**************/

#define CA_MAX_OSD_SLOTS               (3)
#define OSD_SLOT_UNUSED                (0)
#define OSD_SLOT_USED                  (1)
#define CA_MSG_STD_TEXT_MAX_SIZE       (134)
#define CA_MSG_HEADER_LEGNTH           (7)

/**************
*  Typedefs   *  
**************/

typedef struct osd_message
{
  void *msg_text_mem_tag;
  ULONG msg_handle;
  ULONG msg_text_length;
  UBYTE state;
}OSD_MESSAGE;

/**************
* Prototypes  *  
**************/

void CaInitMessage(void);
GCA_STATUS CaMessageGetText(ULONG msg_handle, CA_DATA *msg_data);
GCA_STATUS CaMessageCancel(ULONG message_handle);
void CaMsgHandleDisplayMsg(ULONG payload_length, UBYTE *payload_ptr);
#ifdef ENABLE_VGC_CA_OSD_INFO
GCA_STATUS CaOsStoreAndSendVgcOsdMsgToApp(PL_CA_OSD_MSG *payload);
#endif
#endif
