/*****************************************************************************
*  Copyright (c) 2001  : NDS - Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  XTV
*  Task/Module Name    :  Service Monitor (Core) (Servmon)
*  File Name           :  res_mang.h
*  Author              :  David White
*  Originated          :  18/12/2000
*
*  Description         :  These are all the reporting functions that the core needs
*                        for the purpose of allocation of hardware to xconnections.
*
*                      :  Note. Common XTV types are defined in xtype.h
******************************************************************************
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.36  $$Author:   dharmendrap  $$Date:   Jul 06 2007 15:47:28  $
******************************************************************************/


#ifndef TRAN_CONS_H_INCLUDED
#define TRAN_CONS_H_INCLUDED

typedef struct
{
    XC_CONSUMER     cons;
    XC_DECODER_CONSUMER *dec_cons;
    ULONG   last_error;
}XC_TRANSCODER_CONSUMER;

extern STATUS XCGetAvailableTranscoder(DEVICE_NO *transcoder);
extern STATUS XCLinkTranscoderToDecoder(DEVICE_NO transcoder, XC_DECODER_CONSUMER *dec_cons);
extern STATUS XCSetTranscoderConsumerDevType(DEVICE_NO transcoder, ULONG dev_type);
extern XC_CONSUMER  *XCGetTranscoderCons(DEVICE_NO decoder_no);
extern void XCSetTranscodingError(XC_CONSUMER *pcons, ULONG error_code);
XC_DECODER_CONSUMER *XCGetDecoderConsumerbyTranscoder(DEVICE_NO transcoder);
void XCGetTranscodingError(XC_CONSUMER *pcons, ULONG *error_code);
void XCSetTranscodingError(XC_CONSUMER *pcons, ULONG error_code);
#endif /* !TRAN_CONS_H_INCLUDED*/

