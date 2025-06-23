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
*  Task/Module Name    :  Onsim Stub
*  File Name           :
*  Author              :  Rajendrak
*  Originated          :
*
*  Description         :  I/f between the client(EPG/ITV/BROWSER/NF)
*                         and server for storage.
*
******************************************************************************/
#ifndef _SWDOWNLOAD_SERVER_H_
#define _SWDOWNLOAD_SERVER_H_

/*******************************************************************************
 *  Function    : ENGAPISWDownloadSetSoftwareDownloadState_Stub
 *  Description : Stub
 *
 *  Parameters  :
 *  Returns     : SYSTEM_STATUS_OK on success, Other STATUS value if an sending failed
 ******************************************************************************/
SYSTEM_STATUS ENGAPISWDownloadSetSoftwareDownloadState_Stub(uint32_t msg_id,
                                                      uint8_t *pl,
                                                      uint32_t pl_sz,
                                                      IPCUtil_Message *msg);

#endif /* _SWDOWNLOAD_SERVER_H_*/

