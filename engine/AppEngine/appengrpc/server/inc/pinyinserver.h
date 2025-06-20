/*****************************************************************************
*  Copyright (c) 2013  : NDS Ltd
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  AppEngine
*  Task/Module Name    :  PINYIN RPC Server Include
*  File Name           :
*  Author              :  Murali M
*  Originated          :
*
*  Description         :  Generic interface between the client(EPG/ITV/BROWSER/NF)
*                         and server for pinyin.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:     $$Author:     $$Date:   May 06 2013 16:26:10  $
*
******************************************************************************/

#ifndef _PINYIN_SERVER_H_
#define _PINYIN_SERVER_H_

/*******************************************************************************
 *  Function    : ENGAPIPinyinIMEInitPinyin_Stub
 *  Description : Refer ENGAPIPinyinIMEInitPinyin
 *
 *  Parameters  : Handler arguments
 *  Returns     : PINYIN_IME_STATUS
 ******************************************************************************/
PINYIN_API PINYIN_IME_STATUS ENGAPIPinyinIMEInitPinyin_Stub(uint32_t msg_id,
                                                            uint8_t *pl,
                                                            uint32_t pl_sz,
                                                            IPCUtil_Message *msg);

/*******************************************************************************
 *  Function    : ENGAPIPinyinIMEGetInformation_Stub
 *  Description : Refer ENGAPIPinyinIMEGetInformation
 *
 *  Parameters  : Handler arguments
 *  Returns     : PINYIN_IME_STATUS
 ******************************************************************************/
PINYIN_API PINYIN_IME_STATUS ENGAPIPinyinIMEGetInformation_Stub(uint32_t msg_id,
                                                                uint8_t *pl,
                                                                uint32_t pl_sz,
                                                                IPCUtil_Message *msg);

/*******************************************************************************
 *  Function    : ENGAPIPinyinIMEInputNumber_Stub
 *  Description : Refer ENGAPIPinyinIMEInputNumber
 *
 *  Parameters  : Handler arguments
 *  Returns     : PINYIN_IME_STATUS
 ******************************************************************************/
PINYIN_API PINYIN_IME_STATUS ENGAPIPinyinIMEInputNumber_Stub(uint32_t msg_id,
                                                             uint8_t *pl,
                                                             uint32_t pl_sz,
                                                             IPCUtil_Message *msg);

/*******************************************************************************
 *  Function    : ENGAPIPinyinIMEInputPinyin_Stub
 *  Description : Refer ENGAPIPinyinIMEInputPinyin
 *
 *  Parameters  : Handler arguments
 *  Returns     : PINYIN_IME_STATUS
 ******************************************************************************/
PINYIN_API PINYIN_IME_STATUS ENGAPIPinyinIMEInputPinyin_Stub(uint32_t msg_id,
                                                             uint8_t *pl,
                                                             uint32_t pl_sz,
                                                             IPCUtil_Message *msg);

/*******************************************************************************
 *  Function    : ENGAPIPinyinIMEDestroyPinyin_Stub
 *  Description : Refer ENGAPIPinyinIMEDestroyPinyin
 *
 *  Parameters  : Handler arguments
 *  Returns     : PINYIN_IME_STATUS
 ******************************************************************************/
PINYIN_API PINYIN_IME_STATUS ENGAPIPinyinIMEDestroyPinyin_Stub(uint32_t msg_id,
                                                               uint8_t *pl,
                                                               uint32_t pl_sz,
                                                               IPCUtil_Message *msg);

#endif /* _PINYIN_SERVER_H_ */

