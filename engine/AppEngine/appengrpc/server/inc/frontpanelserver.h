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
*  Project Name        :  AppEngine
*  Task/Module Name    :  Frontpanel Stub
*  File Name           :
*  Author              :  Ake  Chen
*  Originated          :
*
*  Description         :  I/f between the client(EPG/ITV/BROWSER/NF)
*                         and server for storage.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:     $$Author:     $$Date:     $
*
******************************************************************************/

#ifndef _FRONTPANEL_SERVER_H_
#define _FRONTPANEL_SERVER_H_

/*******************************************************************************
*  Function    : ENGAPIFrontPanel_SetAlignment_Stub
*  Description : Refer ENGAPIFrontPanel_SetAlignment
*
*  Parameters  :Handler arguments
*  Returns     : SYSTEM_STATUS
******************************************************************************/
SYSTEM_STATUS ENGAPIFrontPanel_SetAlignment_Stub(uint32_t msg_id, uint8_t *pl, uint32_t pl_sz, IPCUtil_Message *msg);


/*******************************************************************************
*  Function    : ENGAPIFrontPanel_SetFrontPanelIndicator_Stub
*  Description : Refer ENGAPIFrontPanel_SetFrontPanelIndicator
*
*  Parameters  :Handler arguments
*  Returns     : SYSTEM_STATUS
******************************************************************************/
SYSTEM_STATUS ENGAPIFrontPanel_SetFrontPanelIndicator_Stub(uint32_t msg_id, uint8_t *pl, uint32_t pl_sz, IPCUtil_Message *msg);


/*******************************************************************************
*  Function    : ENGAPIFrontPanel_DisplayCurrentTime_Stub
*  Description : Refer ENGAPIFrontPanel_DisplayCurrentTime
*
*  Parameters  :Handler arguments
*  Returns     : SYSTEM_STATUS
******************************************************************************/
SYSTEM_STATUS ENGAPIFrontPanel_DisplayCurrentTime_Stub(uint32_t msg_id, uint8_t *pl, uint32_t pl_sz, IPCUtil_Message *msg);


/*******************************************************************************
*  Function    : ENGAPIFrontPanel_DisplayBlank_Stub
*  Description : Refer ENGAPIFrontPanel_DisplayBlank
*
*  Parameters  :Handler arguments
*  Returns     : SYSTEM_STATUS
******************************************************************************/
SYSTEM_STATUS ENGAPIFrontPanel_DisplayBlank_Stub(uint32_t msg_id, uint8_t *pl, uint32_t pl_sz, IPCUtil_Message *msg);


/*******************************************************************************
*  Function    : ENGAPIFrontPanel_DisplayAlphaNumericString_Stub
*  Description : Refer ENGAPIFrontPanel_DisplayAlphaNumericString
*
*  Parameters  :Handler arguments
*  Returns     : SYSTEM_STATUS
******************************************************************************/
SYSTEM_STATUS ENGAPIFrontPanel_DisplayAlphaNumericString_Stub(uint32_t msg_id, uint8_t *pl, uint32_t pl_sz, IPCUtil_Message *msg);

#endif
