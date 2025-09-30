/*
 * Copyright (c) NDS Limited 2012
 *
 * P R O P R I E T A R Y & C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in NDS
 * Limited and may not be used except in accordance with the terms of
 * the licence that you have entered into with NDS Limited.  Use of
 * this material without an express licence from NDS Limited shall be
 * an infringement of copyright and any other intellectual property
 * rights that may be incorporated with this material.
 */

#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>

#include "system_common.h"
#include "systemstring.h"
#include "vws_asn1.h"



/***********/
/* DEFINES */
/***********/

#define VWS_ASN1_SEQUENCE_TAG        0x30U
#define VWS_ASN1_UTF8STRING_TAG      0x0CU
#define VWS_ASN1_HEADERSIZE			 3
#define VWS_ASN1_MAX_BYTES_PARAMETER_SIZE 256


/********************/
/* Global Variables */
/********************/
static uint8_t g_ParameterBytes[VWS_ASN1_MAX_BYTES_PARAMETER_SIZE];

/*****************
 * Local types   *
 *****************/


/*******************/
/* Local Functions */
/*******************/




/**********************/
/* Exported Functions */
/**********************/


SYSTEM_STATUS VWSS_Create_ASN1_Header(uint8_t *a_pMsg, uint32_t a_MaxMessageLength)
{
	SYSTEM_STATUS l_Status = VWS_STATUS_FAILED;

	if (a_MaxMessageLength >= VWS_ASN1_HEADERSIZE)
	{
		a_pMsg[0] = VWS_ASN1_HEADERSIZE-1;   /* Totals Message Length */
		a_pMsg[1] = VWS_ASN1_SEQUENCE_TAG;   /* Sequence Tag */
		a_pMsg[2] = 0;					    /* Sequence LEngth */
		l_Status = VWS_STATUS_OK;
	}

	return l_Status;
}



SYSTEM_STATUS VWSS_Add_ASN1_UTF8_String_Parameter(uint8_t *a_pMsg, char *a_ParameterStr, uint32_t a_MaxMessageLength)
{
	SYSTEM_STATUS l_Status = VWS_STATUS_FAILED;
	SYSTEMSTRING_Handle l_AsciiSysStringHandle;
	uint32_t l_AsciiSysStringLen = 0;
	uint32_t l_Utf8StrLen = 0;
	uint8_t *l_CurMsgPosition = a_pMsg + a_pMsg[0] + 1;

	l_AsciiSysStringLen = strlen(a_ParameterStr);

	SYSTEMSTRING_Create( (uint8_t *)a_ParameterStr, strlen(a_ParameterStr), SYSTEMSTRING_ENCODING_ASCII,
                                      SYSTEMLANG_ISO639_english, true, &l_AsciiSysStringHandle);
	SYSTEMSTRING_GetByteLength(l_AsciiSysStringHandle, SYSTEMSTRING_ENCODING_ASCII, &l_AsciiSysStringLen);
	SYSTEMSTRING_GetBytes(l_AsciiSysStringHandle, SYSTEMSTRING_ENCODING_UTF8, l_AsciiSysStringLen, &l_Utf8StrLen, g_ParameterBytes);
	SYSTEMSTRING_Destroy(l_AsciiSysStringHandle);

	/* Previous Message Size + New Tag + New Size + Parameter Size + 1 */
	if ( (a_pMsg[0] + 3 + l_Utf8StrLen) <= a_MaxMessageLength)
	{
		l_CurMsgPosition[0] = VWS_ASN1_UTF8STRING_TAG;
		l_CurMsgPosition[1] = (uint8_t)l_Utf8StrLen;
		a_pMsg[0] += (2+l_Utf8StrLen); 
		a_pMsg[2] += (2+l_Utf8StrLen); 
		memcpy(&l_CurMsgPosition[2], g_ParameterBytes, l_Utf8StrLen);
		l_Status = VWS_STATUS_OK;
	}

	return l_Status;
}

uint32_t VWSS_GET_ASN1_Message_Size(uint8_t *a_pMsg)
{
	return ((uint32_t)(*a_pMsg) + 1);
}
