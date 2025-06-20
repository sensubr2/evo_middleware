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
*  Task/Module Name    :  AppEngine RPC Server
*  File Name           :
*  Author              :  Rajendrak
*  Originated          :
*
*  Description         :  Generic interface between the client(EPG/ITV/BROWSER/NF)
*                         and server
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:     $$Author:     $$Date:   May 06 2013 16:26:10  $
*
******************************************************************************/

#ifndef _HIDEF_SERVER_H_
#define _HIDEF_SERVER_H_


/******************************************************************************
Function    :  ENGAPIHIDEFGetSupportedResolution_Stub

Description :  Refer ENGAPIHIDEFGetSupportedResolution

Parameters  :  Default IPC arguments

Returns     :  SYSTEM_STATUS_OK on success, Other STATUS value if an sending failed
*******************************************************************************/
SYSTEM_STATUS ENGAPIHIDEFGetSupportedResolution_Stub(uint32_t msg_id,
                                                     uint8_t *pl,
                                                     uint32_t pl_sz,
                                                     IPCUtil_Message *msg);


/******************************************************************************
Function    :  ENGAPIHIDEFSetActiveResolution_Stub

Description :  Refer ENGAPIHIDEFSetActiveResolution

Parameters  :  Default IPC arguments

Returns     :  SYSTEM_STATUS_OK on success, Other STATUS value if an sending failed
*******************************************************************************/
SYSTEM_STATUS ENGAPIHIDEFSetActiveResolution_Stub(uint32_t msg_id,
                                                  uint8_t *pl,
                                                  uint32_t pl_sz,
                                                  IPCUtil_Message *msg);


/******************************************************************************
Function    :  ENGAPIHIDEFGetActiveResolution_Stub

Description :  Refer ENGAPIHIDEFGetActiveResolution

Parameters  :  Default IPC arguments

Returns     :  SYSTEM_STATUS_OK on success, Other STATUS value if an sending failed
*******************************************************************************/
SYSTEM_STATUS ENGAPIHIDEFGetActiveResolution_Stub(uint32_t msg_id,
                                                  uint8_t *pl,
                                                  uint32_t pl_sz,
                                                  IPCUtil_Message *msg);


/******************************************************************************
Function    :  ENGAPIHIDEFGetPortStatus_Stub

Description :  Refer ENGAPIHIDEFGetPortStatus

Parameters  :  Default IPC arguments

Returns     :  SYSTEM_STATUS_OK on success, Other STATUS value if an sending failed
*******************************************************************************/
SYSTEM_STATUS ENGAPIHIDEFGetPortStatus_Stub(uint32_t msg_id,
                                            uint8_t *pl,
                                            uint32_t pl_sz,
                                            IPCUtil_Message *msg);


/******************************************************************************
Function    :  ENGAPIHIDEFGetNumAVPortVideoModes_Stub

Description :  Refer ENGAPIHIDEFGetNumAVPortVideoModes

Parameters  :  Default IPC arguments

Returns     :  SYSTEM_STATUS_OK on success, Other STATUS value if an sending failed
*******************************************************************************/
SYSTEM_STATUS ENGAPIHIDEFGetNumAVPortVideoModes_Stub(uint32_t msg_id,
                                                     uint8_t *pl,
                                                     uint32_t pl_sz,
                                                     IPCUtil_Message *msg);

/******************************************************************************
Function    :  ENGAPIHIDEFGetNumAVPortVideoModes_Stub

Description :  Refer ENGAPIHIDEFGetNumAVPortVideoModes

Parameters  :  Default IPC arguments

Returns     :  SYSTEM_STATUS_OK on success, Other STATUS value if an sending failed
*******************************************************************************/
SYSTEM_STATUS ENGAPIHIDEFGetHDPortList_Stub(uint32_t msg_id,
                                                     uint8_t *pl,
                                                     uint32_t pl_sz,
                                                     IPCUtil_Message *msg);

/******************************************************************************
Function    :  ENGAPIHIDEFGetNumAVPortVideoModes_Stub

Description :  Refer ENGAPIHIDEFGetNumAVPortVideoModes

Parameters  :  Default IPC arguments

Returns     :  SYSTEM_STATUS_OK on success, Other STATUS value if an sending failed
*******************************************************************************/
SYSTEM_STATUS ENGAPIHIDEFSetEnable_Stub(uint32_t msg_id,
                                                     uint8_t *pl,
                                                     uint32_t pl_sz,
                                                     IPCUtil_Message *msg);

/******************************************************************************
 * Function    :  ENGAPIHIDEFGetAVPortEDID_Stub
 *
 * Description :  Refer ENGAPIHIDEFGetNumAVPortVideoModes
 *
 * Parameters  :  Default IPC arguments
 *
 * Returns     :  SYSTEM_STATUS_OK on success, Other STATUS value if an sending failed
 * *******************************************************************************/
SYSTEM_STATUS ENGAPIHIDEFGetAVPortEDID_Stub(uint32_t msg_id,
                                                     uint8_t *pl,
                                                     uint32_t pl_sz,
                                                     IPCUtil_Message *msg);
#endif /* _HIDEF_SERVER_H_ */

