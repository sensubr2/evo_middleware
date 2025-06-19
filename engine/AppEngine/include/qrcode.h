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
*  Project Name        :  AppEngine                                           *
*  Task/Module Name    :  QR code Module                                      *
*  File Name           :  qrcode.h                                            *
*  Author              :                                                      *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with QR Module                    *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*                                                                             *
*                                                                             *
******************************************************************************/

#ifndef _QRCODE_H_
#define _QRCODE_H_


#ifndef _in_
#define _in_
#endif

#ifndef _out_
#define _out_
#endif

#ifndef _in_out_
#define _in_out_
#endif

#define MAX_NUM_QR_CODE_TYPES 8
#define QR_CODE_REQ_TYPE_UNDEFINED 0
#ifdef FEATURE_OPEN_APP_SUPPORT

/* This Struct will hold the QR Code param infomration */
typedef struct _QRCODE_REQUEST_PARAM
{
    USHORT request_type;
    UBYTE* data_payload;
    USHORT data_length;
    USHORT image_width;
    USHORT image_height;
} QRCODE_REQUEST_PARAM;

typedef void (*QRCodeBmpTMSResponseHandler)(_in_ USHORT ret_status, _in_ USHORT req_type, _in_ UBYTE *bmp_file_uri);

#endif /* _EPGE_QR_CODE_REQUEST_PARAM*/

typedef void (*QRCodeBMResponseHandler)(USHORT ret_status, USHORT type, ULONG native_canvas_handler);

/*********************************************************************/
/* Function: ENGAPIRegisterQRCodeBMResponseHandler                   */
/*                                                                   */
/* Description: Notification Handler for QR code BM response         */
/*                                                                   */
/* Returns:                                                          */
/*    void                                                           */
/* Parameters: handler : Function pointer to handler.                */
/*           requestType   : QRcode Request Type                      */
/*********************************************************************/
void ENGAPIRegisterQRCodeBMResponseHandler(_in_ QRCodeBMResponseHandler handler,USHORT requestType);

/*********************************************************************/
/* Function: ENGAPIdRegisterQRCodeBMResponseHandler                  */
/*                                                                   */
/* Description: Notification Handler deregister for QR code          */
/*              BM response                                          */
/*                                                                   */
/* Returns:                                                          */
/*    void                                                           */
/* Parameters: handler : Function pointer to handler.                */
/*           requestType   : QRcode Request Type                       */
/*********************************************************************/
void ENGAPIdRegisterQRCodeBMResponseHandler(_in_ QRCodeBMResponseHandler handler,USHORT requestType);

/*********************************************************************/
/* Function: ENGAPIRequestQRCode                                     */
/*                                                                   */
/* Description: QR code generate function                            */
/*                                                                   */
/* Returns: STATUS. OK in success case and ERROR in failure          */
/*                                                                   */
/* Parameters: request_type : Generate QR code request type          */
/*             option_tag   : Option tag                             */
/*             evt_ref      : event reference                        */
/*********************************************************************/
STATUS ENGAPIRequestQRCode(_in_ USHORT request_type, _in_ UBYTE* data, _in_ USHORT data_length);

#ifdef FEATURE_OPEN_APP_SUPPORT
/*********************************************************************/
/* Function: ENGAPIRegisterQRCodeBmpTMSResponseHandler               */
/*                                                                   */
/* Description: TMS Notification Handler register function           */
/*              for QR code Bmp response                             */
/* Returns:                                                          */
/*    void                                                           */
/* Parameters: handler : Function pointer to handler.                */
/*           request_type   : QRcode Request Type                    */
/*********************************************************************/
void ENGAPIRegisterQRCodeBmpTMSResponseHandler(_in_ QRCodeBmpTMSResponseHandler handler,_in_ USHORT request_type);

/*********************************************************************/
/* Function: ENGAPIDeRegisterQRCodeBmpTMSResponseHandler             */
/*                                                                   */
/* Description: TMS Notification Handler deregister for QR code      */
/*              Bmp response                                         */
/*                                                                   */
/* Returns:                                                          */
/*    void                                                           */
/* Parameters: handler : Function pointer to handler.                */
/*             request_type   : QRcode Request Type                  */
/*********************************************************************/
void ENGAPIDeRegisterQRCodeBmpTMSResponseHandler(_in_ QRCodeBmpTMSResponseHandler handler,_in_ USHORT request_type);

/*********************************************************************/
/* Function: ENGAPIDeleteQRCode                                      */
/*                                                                   */
/* Description: This function will allow caller to delete the QR     */
/*              image which was generated                            */
/*                                                                   */
/* Returns:                                                          */
/*    void                                                           */
/* Parameters: qr_file_name   : name of the file to be deleted       */
/*             qr_file_name_length : Length of the file name         */
/*********************************************************************/
STATUS ENGAPIDeleteQRCode(_in_ UBYTE* qr_file_name, _in_ USHORT qr_file_name_length);

/*********************************************************************/
/* Function: ENGAPIRequestQRCodeEx                                   */
/*                                                                   */
/* Description: Extended QR code generate function                   */
/*                                                                   */
/* Returns: STATUS. OK in success case and ERROR in failure          */
/*                                                                   */
/* Parameters: qr_code_req_param : pointer to the structure          */
/*              QRCODE_REQUEST_PARAM which holds request type        */
/*             QR-data, QR-Data Lenght Image width and height        */
/*********************************************************************/
STATUS ENGAPIRequestQRCodeEx(_in_ QRCODE_REQUEST_PARAM *qr_code_req_param);

#endif /*EATURE_OPEN_APP_SUPPORT*/

#endif /* _QRCODE_H_ */

