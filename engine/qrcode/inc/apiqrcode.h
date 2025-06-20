/*****************************************************************************
*  Copyright (c) 1995  : DMV - DigiMedia Vision
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in DigiMedia Vision Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :    QRCode
*  Task/Module Name    :    QR
*  File Name           :
*  Author              :    sajashok
*  Originated          :
*
*  Description         :  QR API Definitions
*                      :
*
******************************************************************************
*
*  Modification History
*  --------------------
*  Issue    Author   Date     Time     Comment
*
*
******************************************************************************/

#ifndef APIQRCODE_H
#define APIQRCODE_H


typedef enum qr_code_mw_req_type
{
    QR_CODE_MW_REQ_TYPE_UNDEFINED        = 0,
    QR_CODE_MW_REQ_TYPE_PURCHASE_HISTORY_IPPV,
    QR_CODE_MW_REQ_TYPE_PURCHASE_HISTORY_OPPV,
    QR_CODE_MW_REQ_TYPE_EPG_DATA,
    QR_CODE_MW_REQ_TYPE_EPG_CA_DATA,   /*  CA Request type for QR Code   */
    QR_CODE_MW_REQ_TYPE_EPG_SIGNAL_DATA,   /*  Signal Interrupt Request type for QR Code  */
    QR_CODE_MW_REQ_TYPE_EPG_HDCP_ERROR_DATA,   /*   HDCP error Request type for QR Code   */
    QR_CODE_MW_REQ_TYPE_EPG_HD_ALERT_DATA,      /*   HD Resolution Alert Request type for QR Code    */
    QR_CODE_MW_REQ_TYPE_MAX_VALUE
    /* New members can be added in future and it should be added before
     * QR_CODE_REQ_TYPE_MAX_VALUE
     */
} QR_CODE_MW_REQ_TYPE;

#define QR_CODE_BM_DATA_MAX_SIZE            (1024 * 8)
#define PALETTE_MIN_SIZE                    (2)

        /*!< Minimum size from APP for palette */


typedef struct pl_qr_code_msg
{
    UBYTE      *buffer;
    QR_CODE_MW_REQ_TYPE  req_type;
    USHORT             ret_status;
} PL_QR_CODE_MSG;

/*! @} */
#endif /* APIQRCODE_H */

