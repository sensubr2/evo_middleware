/*****************************************************************************
*  Copyright (c) 1995  : DMV - DigiMedia Vision
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in DigiMedia Vision Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :      Phase One API
*  Task/Module Name    :      APPLICATION ENGINE
*  File Name           :
*  Author              :      Peter Rogers
*  Originated          :
*
*  Description         :
*                      :
*
******************************************************************************
*
*  Modification History
*  --------------------
*  Issue    Author   Date     Time     Comment
*
*  $Revision:   1.1  $$Author:   DUPLOCKP  $$Date:   12 Mar 2001 14:33:28  $
*
******************************************************************************/
#ifndef _ENGINE_H_
#define _ENGINE_H_

#ifdef ENABLE_MULTI_PROCESS_FRAMEWORK
STATUS SendCoreEventToApplication(ULONG event, void *payload, USHORT payload_len);
#else
STATUS SendCoreEventToApplication(ULONG event, void *payload);
#endif

#endif /* _ENGINE_H_ */
