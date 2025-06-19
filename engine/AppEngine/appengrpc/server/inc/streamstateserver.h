/******************************************************************************
*           Copyright (c) 2012       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  AppEngine                                           *
*  Task/Module Name    :  Stream State stub Module                             *
*  File Name           :  selector_api_stub.h                                 *
*  Author              :  Mitritius J                                       *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Stream State stub Header File                      *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   1.00  $$Author:   mitritiusj  $$Date:  Aug 03 2012 12:59:54 $ *
*                                                                             *
******************************************************************************/

#ifndef _STREAMSTATE_SERVER_H_
#define _STREAMSTATE_SERVER_H_

/******************************************************************************
Function    :   ENGAPIStreamStateLiveTune_Stub

Description :   Tune Live

Parameters  :

Returns     :  SYSTEM_STATUS_OK on success, Other IPCUTIL_STATUS value if an error occurred
*******************************************************************************/
SYSTEM_STATUS ENGAPIStreamStateLiveTune_Stub(uint32_t msg_id,
                                             uint8_t *pl,
                                             uint32_t pl_sz,
                                             IPCUtil_Message *msg);


/******************************************************************************
Function    :   ENGAPIStreamStateStopDecoder_Stub

Description :   Stop Decoder

Parameters  :

Returns     :  SYSTEM_STATUS_OK on success, Other IPCUTIL_STATUS value if an error occurred
*******************************************************************************/
SYSTEM_STATUS ENGAPIStreamStateStopDecoder_Stub(uint32_t msg_id,
                                                uint8_t *pl,
                                                uint32_t pl_sz,
                                                IPCUtil_Message *msg);


/*******************************************************************************
 *  Function    : ENGAPIStreamStateRegisterStreamStateHandler_Stub
 *  Description : To register callback
 *
 *  Parameters  : _in_ register/deregister, callback
 *  Returns     :  SYSTEM_STATUS_OK on success, Other IPCUTIL_STATUS value if an error occurred
 ******************************************************************************/
SYSTEM_STATUS ENGAPIStreamStateRegisterStreamStateHandler_Stub(BOOLEAN reg,
                                                               uint8_t *pl,
                                                               uint32_t pl_sz,
                                                               IPCUtil_Message *msg);

/******************************************************************************
Function    :  ENGAPIStreamStateGetCurrentDecoderLocator_Stub

Description :  Get Current decoder

Parameters  :
Returns     :  SYSTEM_STATUS_OK on success, Other IPCUTIL_STATUS value if an error occurred
*******************************************************************************/
SYSTEM_STATUS ENGAPIStreamStateGetCurrentDecoderLocator_Stub(uint32_t msg_id,
                                                             uint8_t *pl,
                                                             uint32_t pl_sz,
                                                             IPCUtil_Message *msg);


/******************************************************************************
Function    :  ENGAPIStreamStateSetVideoStopMode_Stub

Description :  Setting on whether display I frame or black screen when stop

Parameters  :
Returns     :  SYSTEM_STATUS_OK on success, Other IPCUTIL_STATUS value if an error occurred
*******************************************************************************/
SYSTEM_STATUS ENGAPIStreamStateSetVideoStopMode_Stub(uint32_t msg_id,
                                                             uint8_t *pl,
                                                             uint32_t pl_sz,
                                                             IPCUtil_Message *msg);

/******************************************************************************
Function    :  ENGAPIStreamStateGetCurrentDecoderInfoEx_Stub

Description :  Refer ENGAPIStreamStateGetCurrentDecoderInfoEx

Parameters  :
Returns     :  SYSTEM_STATUS_OK on success, Other IPCUTIL_STATUS value if an error occurred
*******************************************************************************/
SYSTEM_STATUS ENGAPIStreamStateGetCurrentDecoderInfoEx_Stub(uint32_t msg_id,
                                                            uint8_t *pl,
                                                            uint32_t pl_sz,
                                                            IPCUtil_Message *msg);

/******************************************************************************
Function    :  ENGAPIStreamStateGetServiceLocator_Stub

Description :  Refer ENGAPIStreamStateGetServiceLocator

Parameters  :
Returns     :  SYSTEM_STATUS_OK on success, Other IPCUTIL_STATUS value if an error occurred
*******************************************************************************/
SYSTEM_STATUS ENGAPIStreamStateGetServiceLocator_Stub(uint32_t msg_id,
                                                             uint8_t *pl,
                                                             uint32_t pl_sz,
                                                             IPCUtil_Message *msg);


#endif /* _STREAMSTATE_SERVER_H_ */

