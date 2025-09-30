/*
Copyright (c) Cisco Systems, Inc. 2013

P R O P R I E T A R Y & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
Cisco and may not be used except in accordance with the terms
of the licence that you have entered into with Cisco.
Use of this material without an express licence from Cisco
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
*/

#ifndef VWS_ASN1_H_
#define VWS_ASN1_H_

#include "vws_platform.h"


/**************/
/* PROTOTYPES */
/**************/

/** Create ASN1 Message Header
 *
 * @param[in/out] a_pMsg  -  ASN1 message buffer start position
 * @param[in] a_MaxMessageLength  -  Maximum ASN1 message buffer size
 *
 * @retval #VWS_STATUS_OK
 */
SYSTEM_STATUS VWSS_Create_ASN1_Header(uint8_t *a_Msg, uint32_t a_MaxMessageLength);


/** ADD ASN1 message with a String parameter in UTF8 Format
 *
 * @param[in/out] a_pMsg  -  ASN1 message buffer start position
 * @param[in] a_ParameterStr  -  Added parameter string
 * @param[in] a_MaxMessageLength  -  Maximum ASN1 message buffer size
 *
 * @retval #VWS_STATUS_OK
 */
SYSTEM_STATUS VWSS_Add_ASN1_UTF8_String_Parameter(uint8_t *a_Msg, char *a_ParameterStr, uint32_t a_MaxMessageLength);


/** Get ASN1 message Size
 *
 * @param[in] a_pMsg  -  ASN1 message buffer start position
 *
 * @retval ASN1 Message Size
 */
uint32_t VWSS_GET_ASN1_Message_Size(uint8_t *a_pMsg);


#endif /*VWS_ASN1_H_*/
