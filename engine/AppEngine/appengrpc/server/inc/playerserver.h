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
*  Task/Module Name    :  server player Stub
*  File Name           :
*  Author              :  karthiramanr
*  Originated          :
*
*  Description         :  I/f between the client(EPG/ITV/BROWSER/NF)
*                         and server for player.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:     $$Author:     $$Date:   May 06 2013 16:26:10  $
*
******************************************************************************/

#ifndef _PLAYER_SERVER_H_
#define _PLAYER_SERVER_H_

/*******************************************************************************
 *  Function    : ENGAPIPlayerStop_Stub
 *  Description : stop the player
 *
 * Parameters    :   _in_ uint32_t msg_id
                 :   _in_ uint8_t *pl
                 :   _in_ uint32_t pl_sz
                 :   _in_ IPCUtil_Message *msg
 * Changes       :
 *  Returns     : STATUS
 ******************************************************************************/
SYSTEM_STATUS ENGAPIPlayerStop_Stub(uint32_t msg_id,uint8_t *pl,uint32_t pl_sz,IPCUtil_Message *msg);

/*****************************************************************************
*
* Function Name :   ENGAPIPlayerDestroy_Stub
* Description   :   destory the player instance
*
* Parameters    :   _in_ uint32_t msg_id
                :   _in_ uint8_t *pl
                :   _in_ uint32_t pl_sz
                :   _in_ IPCUtil_Message *msg
* Changes       :
* Returns       :   STATUS
*
*****************************************************************************/
SYSTEM_STATUS ENGAPIPlayerDestroy_Stub(uint32_t msg_id, uint8_t *pl, uint32_t pl_sz, IPCUtil_Message *msg);

/*****************************************************************************
*
* Function Name :   ENGAPIPlayerCreateInstance_Stub
* Description   :   create player instance
*
* Parameters    :   _in_ uint32_t msg_id
                :   _in_ uint8_t *pl
                :   _in_ uint32_t pl_sz
                :   _in_ IPCUtil_Message *msg
* Changes       :
* Returns       :   STATUS
*
*****************************************************************************/
SYSTEM_STATUS ENGAPIPlayerCreateInstance_Stub(uint32_t msg_id, uint8_t *pl, uint32_t pl_sz, IPCUtil_Message *msg);

/*****************************************************************************
*
* Function Name :   ENGAPIPlayerGetUserData_Stub
* Description   :   get user data
*
* Parameters    :   _in_ uint32_t msg_id
                :   _in_ uint8_t *pl
                :   _in_ uint32_t pl_sz
                :   _in_ IPCUtil_Message *msg
* Changes       :
* Returns       :   STATUS
*
*****************************************************************************/
SYSTEM_STATUS ENGAPIPlayerGetUserData_Stub(uint32_t msg_id, uint8_t *pl, uint32_t pl_sz, IPCUtil_Message *msg);

/*****************************************************************************
*
* Function Name :   ENGAPIPlayerSetSource_Stub
* Description   :   set the source url
*
* Parameters    :   _in_ uint32_t msg_id
                :   _in_ uint8_t *pl
                :   _in_ uint32_t pl_sz
                :   _in_ IPCUtil_Message *msg
* Changes       :
* Returns       :   STATUS
*
*****************************************************************************/
SYSTEM_STATUS ENGAPIPlayerSetSource_Stub(uint32_t msg_id, uint8_t *pl, uint32_t pl_sz, IPCUtil_Message *msg);

/*****************************************************************************
*
* Function Name :   ENGAPIPlayerPlay_Stub
* Description   :   start to play
*
* Parameters    :   _in_ uint32_t msg_id
                :   _in_ uint8_t *pl
                :   _in_ uint32_t pl_sz
                :   _in_ IPCUtil_Message *msg
* Changes       :
* Returns       :   STATUS
*
*****************************************************************************/
SYSTEM_STATUS ENGAPIPlayerPlay_Stub(uint32_t msg_id, uint8_t *pl, uint32_t pl_sz, IPCUtil_Message *msg);

/*****************************************************************************
*
* Function Name :   ENGAPIPlayerSeek_Stub
* Description   :   seek the position
*
* Parameters    :   _in_ uint32_t msg_id
                :   _in_ uint8_t *pl
                :   _in_ uint32_t pl_sz
                :   _in_ IPCUtil_Message *msg
* Changes       :
* Returns       :   STATUS
*
*****************************************************************************/
SYSTEM_STATUS ENGAPIPlayerSeek_Stub(uint32_t msg_id, uint8_t *pl, uint32_t pl_sz, IPCUtil_Message *msg);

/*****************************************************************************
*
* Function Name :   ENGAPIPlayerGetDuration_Stub
* Description   :   get duration
*
* Parameters    :   _in_ uint32_t msg_id
                :   _in_ uint8_t *pl
                :   _in_ uint32_t pl_sz
                :   _in_ IPCUtil_Message *msg
* Changes       :
* Returns       :   STATUS
*
*****************************************************************************/
SYSTEM_STATUS ENGAPIPlayerGetDuration_Stub(uint32_t msg_id, uint8_t *pl, uint32_t pl_sz, IPCUtil_Message *msg);

/*****************************************************************************
*
* Function Name :   ENGAPIPlayerGetPosition_Stub
* Description   :   get position
*
* Parameters    :   _in_ uint32_t msg_id
                :   _in_ uint8_t *pl
                :   _in_ uint32_t pl_sz
                :   _in_ IPCUtil_Message *msg
* Changes       :
* Returns       :   STATUS
*
*****************************************************************************/
SYSTEM_STATUS ENGAPIPlayerGetPosition_Stub(uint32_t msg_id, uint8_t *pl, uint32_t pl_sz, IPCUtil_Message *msg);

/*****************************************************************************
*
* Function Name :   ENGAPIPlayerGetState_Stub
* Description   :   get player states
*
* Parameters    :   _in_ uint32_t msg_id
                :   _in_ uint8_t *pl
                :   _in_ uint32_t pl_sz
                :   _in_ IPCUtil_Message *msg
* Changes       :
* Returns       :   STATUS
*
*****************************************************************************/
SYSTEM_STATUS ENGAPIPlayerGetState_Stub(uint32_t msg_id, uint8_t *pl, uint32_t pl_sz, IPCUtil_Message *msg);

/*****************************************************************************
*
* Function Name :   ENGAPIPlayerGetError_Stub
* Description   :   get player error
*
* Parameters    :   _in_ uint32_t msg_id
                :   _in_ uint8_t *pl
                :   _in_ uint32_t pl_sz
                :   _in_ IPCUtil_Message *msg
* Changes       :
* Returns       :   STATUS
*
*****************************************************************************/
SYSTEM_STATUS ENGAPIPlayerGetError_Stub(uint32_t msg_id, uint8_t *pl, uint32_t pl_sz, IPCUtil_Message *msg);

/*****************************************************************************
*
* Function Name :   ENGAPIPlayerServerRegistercallback_Stub
* Description   :   register player call back
*
* Parameters    :   _in_ uint32_t msg_id
                :   _in_ uint8_t *pl
                :   _in_ uint32_t pl_sz
                :   _in_ IPCUtil_Message *msg
* Changes       :
* Returns       :   STATUS
*
*****************************************************************************/
SYSTEM_STATUS ENGAPIPlayerServerRegistercallback_Stub(uint32_t msg_id,
                                                      uint8_t *pl,
                                                      uint32_t pl_sz,
                                                      IPCUtil_Message *msg);

#endif /* _PLAYER_SERVER_H_ */

