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
*  Task/Module Name    :  Auto-Standby Stub
*  File Name           :
*  Author              :  Jayadev H R
*  Originated          :
*
*  Description         :  I/f between the client(EPG/ITV/BROWSER/NF/QT)
*                         and server for Auto-Standby settings.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:     $$Author: Jayadev H R     $$Date:   May 25 2018
*
******************************************************************************/

#ifndef _AUTOSTANDBY_SERVER_H_
#define _AUTOSTANDBY_SERVER_H_
/*******************************************************************************
 *  Function    : ENGAPIAutoStandbySetAutoStandbyControl_Stub
 *  Description : Set the Auto standby settings from NVRAM Stub
 *
 *  Parameters  : Handler Arguments
 *  Returns     : SYSTEM_STATUS_OK on success, Other STATUS value if an sending failed
 ******************************************************************************/
SYSTEM_STATUS ENGAPIAutoStandbySetAutoStandbyControl_Stub(uint32_t msg_id,
                                          uint8_t *pl,
                                          uint32_t pl_sz,
                                          IPCUtil_Message *msg);

/*******************************************************************************
 *  Function    : ENGAPIAutoStandbyGetAutoStandbyControl_Stub
 *  Description : Get the Auto standby settings from NVRAM Stub
 *
 *  Parameters  : Handler arguments
 *  Returns     : SYSTEM_STATUS_OK on success, Other STATUS value if an sending failed
 ******************************************************************************/
SYSTEM_STATUS ENGAPIAutoStandbyGetAutoStandbyControl_Stub(uint32_t msg_id,
                                               uint8_t *pl,
                                               uint32_t pl_sz,
                                               IPCUtil_Message *msg);

#endif /* _AUTOSTANDBY_SERVER_H_ */
