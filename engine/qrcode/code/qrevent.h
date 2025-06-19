/*****************************************************************************
*  Copyright (c) 1995  : DMV - DigiMedia Vision
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in DigiMedia Vision Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  QR-Code
*  Task/Module Name    :  QR Code Generator
*  File Name           :  qrevent.c
*  Author              :  
*  Originated          :  
*
*  Description         : The QR module
*                      :
*
******************************************************************************
*
******************************************************************************/
    
#ifndef _QREVENT_H
#define _QREVENT_H

#define QC_CODE_INT_OFFSET                            0x45000000UL

#define QR_API_WAIT_TICKS      (5)
#define QR_API_TRY_TIMES       (3)

#define EV_GENERATE_QR_CODE_BITMAP         (QC_CODE_INT_OFFSET + 0x68)

/*  */
typedef struct qr_pl_qr_code_msg
{
    QR_CODE_MW_REQ_TYPE req_type;
    ULONG               data_size;
    UBYTE               *buffer;
    UBYTE               palette_size;
    void*               payload_tag;
    ULONG               payload_length;
    STATUS              ret_status;
} QR_PL_QR_CODE_MSG;


void ActionCreateQRCodeBitmap(void *payload);
    


#endif /* _QREVENT_H */

