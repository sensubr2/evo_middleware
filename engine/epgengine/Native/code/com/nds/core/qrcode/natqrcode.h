/******************************************************************************
*           Copyright (c) 2006       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  Generic QR code                                     *
*  Task/Module Name    :  Native part of CA Module                            *
*  File Name           :  natqrcode.h                                         *
*  Author              :  sachpath                                            *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  QR code generator using MW flow                     *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*                                                                             *
******************************************************************************/


#ifndef _NAT_QR_CODE_H_
#define _NAT_QR_CODE_H_


#define NATQRCODE_natRequestQRCode \
    Java_com_nds_core_util_QRCodeRequestProcessor_natRequestQRCode

#define NATQRCODE_natAddQRCodeListener \
    Java_com_nds_core_util_QRCodeRequestProcessor_natAddQRCodeListener

#define NATQRCODE_natGetNativeCanvasReference \
    Java_com_nds_core_util_QRCodeRequestProcessor_natGetNativeCanvasReference


#endif /* _NAT_QR_CODE_H_ */