/*****************************************************************************
*  Copyright (c) 2001  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in DigiMedia Vision Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :    CORE
*  Task/Module Name    :    CASM
*  File Name           :    capurchase.h
*  Author              :    Vasundhara Kamat
*  Originated          :    26 September 2013
*
*  Description         :     Implements the apis for purchase
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:   vasundharak  $$Date:   Sep 26 2013 15:39:58  $
*
******************************************************************************/


#ifndef CAPURCHASE_H
#define CAPURCHASE_H

/**************
*   Defines   *
**************/


#define     PARAM_TYPE_NONE                     0x00000000
#define     AUTH_PARAM_TYPE_DEVICE_INFO         0x00000001
#define     AUTH_PARAM_TYPE_OFFERID_LIST        0x00000002
#define     PARAM_TYPE_INVALID                  0xFFFFFFFF


#define     PURCHASE_PARAM_TYPE_DEVICE_INFO                   0x00000001
#define     PURCHASE_PARAM_TYPE_HOUSEHOLD_ID                  0x00000002
#define     PURCHASE_PARAM_TYPE_OFFER_ID                      0x00000004
#define     PURCHASE_PARAM_TYPE_HEP_METADATA_TAG_VALUE        0x00000008
#define     PURCHASE_PARAM_TYPE_PAYMENT_TYPE                  0x00000010


#ifndef _in_
#define _in_
#endif

#ifndef _out_
#define _out_
#endif

#ifndef _in_out_
#define _in_out_
#endif

void GenerateRequestID(ULONG *request_id);
CASM_API_MAKE_PURCHASE_RESPONSE_LISTENER GetPurchasecallback(void);

#endif /*CAPURCHASE_H*/

