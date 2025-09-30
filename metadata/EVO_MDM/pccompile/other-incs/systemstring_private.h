/*
 Copyright (c) NDS Limited 2005-2008

 P R O P R I E T A R Y  & C O N F I D E N T I A L
 
 The copyright of this code and related documentation together with
 any other associated intellectual property rights are vested in
 NDS Limited and may not be used except in accordance with the terms
 of the licence that you have entered into with NDS Limited.
 Use of this material without an express licence from NDS Limited
 shall be an infringement of copyright and any other intellectual
 property rights that may be incorporated with this material.
 */

#ifndef SYSTEMSTRING_PRIVATE_H_
#define SYSTEMSTRING_PRIVATE_H_

#include <stdint.h>
#include <stdbool.h>
#include "systemstring.h"
#include "systemstring_conv.h"

/*@brief Pointer to Multibyte to wchar conversion functions*/
typedef uint16_t (*pConvFunc)(uint32_t *pwc,const uint8_t *str,uint16_t n);

/*----------------------------- *Defines *--------------------------------------------------*/

	
#ifndef SYSTEMSTRING_REMOVE_ISO_8859_1_SUPPORT 
	#define FNPTR_8859_1_TOWC SYSTEMSTRING_iso8859_1_touni
	#define SUPPORT_8859_1 1
#else 
	#define FNPTR_8859_1_TOWC NULL
	#define SUPPORT_8859_1 0
#endif 

#ifndef SYSTEMSTRING_REMOVE_ISO_8859_2_SUPPORT 
	#define FNPTR_8859_2_TOWC SYSTEMSTRING_iso8859_2_touni
	#define SUPPORT_8859_2 1
#else
	#define FNPTR_8859_2_TOWC NULL
	#define SUPPORT_8859_2 0
#endif

#ifndef SYSTEMSTRING_REMOVE_ISO_8859_3_SUPPORT 
	#define FNPTR_8859_3_TOWC SYSTEMSTRING_iso8859_3_touni
	#define SUPPORT_8859_3 1
#else
	#define FNPTR_8859_3_TOWC NULL
	#define SUPPORT_8859_3 0
#endif

#ifndef SYSTEMSTRING_REMOVE_ISO_8859_4_SUPPORT 
	#define FNPTR_8859_4_TOWC SYSTEMSTRING_iso8859_4_touni
	#define SUPPORT_8859_4 1
#else
	#define FNPTR_8859_4_TOWC NULL
	#define SUPPORT_8859_4 0
#endif

#ifndef SYSTEMSTRING_REMOVE_ISO_8859_5_SUPPORT 
	#define FNPTR_8859_5_TOWC SYSTEMSTRING_iso8859_5_touni
	#define SUPPORT_8859_5 1
#else
	#define FNPTR_8859_5_TOWC NULL
	#define SUPPORT_8859_5 0
#endif

#ifndef SYSTEMSTRING_REMOVE_ISO_8859_6_SUPPORT 
	#define FNPTR_8859_6_TOWC SYSTEMSTRING_iso8859_6_touni
	#define SUPPORT_8859_6 1
#else
	#define FNPTR_8859_6_TOWC NULL
	#define SUPPORT_8859_6 0
#endif

#ifndef SYSTEMSTRING_REMOVE_ISO_8859_7_SUPPORT 
	#define FNPTR_8859_7_TOWC SYSTEMSTRING_iso8859_7_touni
	#define SUPPORT_8859_7 1
#else
	#define FNPTR_8859_7_TOWC NULL
	#define SUPPORT_8859_7 0
#endif

#ifndef SYSTEMSTRING_REMOVE_ISO_8859_8_SUPPORT 
	#define FNPTR_8859_8_TOWC SYSTEMSTRING_iso8859_8_touni
	#define SUPPORT_8859_8 1
#else
	#define FNPTR_8859_8_TOWC NULL
	#define SUPPORT_8859_8 0
#endif

#ifndef SYSTEMSTRING_REMOVE_ISO_8859_9_SUPPORT 
	#define FNPTR_8859_9_TOWC SYSTEMSTRING_iso8859_9_touni
	#define SUPPORT_8859_9 1
#else
	#define FNPTR_8859_9_TOWC NULL
	#define SUPPORT_8859_9 0
#endif

#ifndef SYSTEMSTRING_REMOVE_ISO_8859_10_SUPPORT 
	#define FNPTR_8859_10_TOWC SYSTEMSTRING_iso8859_10_touni
	#define SUPPORT_8859_10 1
#else
	#define FNPTR_8859_10_TOWC NULL
	#define SUPPORT_8859_10 0
#endif

#ifndef SYSTEMSTRING_REMOVE_ISO_8859_11_SUPPORT 
	#define FNPTR_8859_11_TOWC SYSTEMSTRING_iso8859_11_touni
	#define SUPPORT_8859_11 1
#else
	#define FNPTR_8859_11_TOWC NULL
	#define SUPPORT_8859_11 0
#endif

#ifndef SYSTEMSTRING_REMOVE_ISO_8859_13_SUPPORT 
	#define FNPTR_8859_13_TOWC SYSTEMSTRING_iso8859_13_touni
	#define SUPPORT_8859_13 1
#else
	#define FNPTR_8859_13_TOWC NULL
	#define SUPPORT_8859_13 0
#endif

#ifndef SYSTEMSTRING_REMOVE_ISO_8859_14_SUPPORT 
	#define FNPTR_8859_14_TOWC SYSTEMSTRING_iso8859_14_touni
	#define SUPPORT_8859_14 1
#else
	#define FNPTR_8859_14_TOWC NULL
	#define SUPPORT_8859_14 0
#endif

#ifndef SYSTEMSTRING_REMOVE_ISO_8859_15_SUPPORT 
	#define FNPTR_8859_15_TOWC SYSTEMSTRING_iso8859_15_touni
	#define SUPPORT_8859_15 1
#else
	#define FNPTR_8859_15_TOWC NULL
	#define SUPPORT_8859_15 0
#endif

#ifndef SYSTEMSTRING_REMOVE_BIG5_10646_1_SUPPORT 
	#define FNPTR_BIG5_TOWC SYSTEMSTRING_big5_touni
	#define SUPPORT_BIG5 1
#else
	#define FNPTR_BIG5_TOWC NULL
	#define SUPPORT_BIG5 0
#endif

#ifndef SYSTEMSTRING_REMOVE_ISO_10646_1_SUPPORT 
	#define FNPTR_ISO10646_TOWC SYSTEMSTRING_iso10646_touni
	#define SUPPORT_ISO10646 1
#else
	#define FNPTR_ISO10646_TOWC NULL
	#define SUPPORT_ISO10646 0
#endif

#ifndef SYSTEMSTRING_REMOVE_KSC5601_1987_SUPPORT 
	#define FNPTR_KSC5601_TOWC SYSTEMSTRING_ksc5601_touni
	#define SUPPORT_KSC5601 1
#else
	#define FNPTR_KSC5601_TOWC NULL
	#define SUPPORT_KSC5601 0
#endif

#ifndef SYSTEMSTRING_REMOVE_GB_2312_1980_SUPPORT 
	#define FNPTR_GB52312_TOWC SYSTEMSTRING_gb2312_touni
	#define SUPPORT_GB52312 1
#else
	#define FNPTR_GB52312_TOWC NULL
	#define SUPPORT_GB52312 0
#endif

#if !defined(SYSTEMSTRING_REMOVE_UTF8_10646_1_SUPPORT) && !defined(SYSTEMSTRING_REMOVE_UTF8_SUPPORT)
	#define FNPTR_UTF8_TOWC SYSTEMSTRING_UTF8toUCS
	#define SUPPORT_UTF8 1 
#else
	#define FNPTR_UTF8_TOWC NULL
	#define SUPPORT_UTF8 0
#endif

#ifndef SYSTEMSTRING_REMOVE_UTF16_SUPPORT
	
	#define SUPPORT_UTF16 1 
#else
	
	#define SUPPORT_UTF16 0
#endif

#ifndef SYSTEMSTRING_REMOVE_UTF16_SUPPORT
	#define FNPTR_UTF16BE_TOWC SYSTEMSTRING_UTF16BE_touni
	#define SUPPORT_UTF16BE 1 
#else
	#define FNPTR_UTF16BE_TOWC NULL
	#define SUPPORT_UTF16BE 0
#endif

#ifndef SYSTEMSTRING_REMOVE_UTF16_SUPPORT
	#define FNPTR_UTF16LE_TOWC SYSTEMSTRING_UTF16LE_touni
	#define SUPPORT_UTF16LE 1 
#else
	#define FNPTR_UTF16LE_TOWC NULL
	#define SUPPORT_UTF16LE 0
#endif



/*------------------------------------------*structures*-------------------------------------*/

/*!<@brief stream type*/
typedef enum SYSTEMSTRING_StringTypeTag
{
        SYSTEMSTRING_UTF8_STRING = 1, /*stream is UTF8 encoded */
        SYSTEMSTRING_MB_CHAR_STRING,  /*multibytes char stream*/
        SYSTEMSTRING_SB_CHAR_STRING  /* singlebyte char stream*/
}SYSTEMSTRING_StringType;

/*!<@brief Control code type*/
typedef enum SYSTEMSTRING_ControlTypeTag
{
        SYSTEMSTRING_CON = 1U,
        SYSTEMSTRING_COFF = 2U
}SYSTEMSTRING_ControlType;

/**
 * @struct SYSTEMSTRING_Header
 */
struct SYSTEMSTRING_Header
{
    uint16_t byteLength; /*!<@brief byteLength*/
    uint8_t nbIndexbytes;/*!<@brief Index bytes*/
    uint8_t encoding;	 /*!<@brief encoding*/
    uint8_t clonable;	 /*!<@brief clonable*/
};


/**
 * @struct SYSTEMSTRING_CtrlCodePtsTag
 */
typedef struct SYSTEMSTRING_CtrlCodePair_t
{
        uint16_t i_con;
        uint16_t i_coff;
}SYSTEMSTRING_CtrlCodePair;

/**
 * @struct SYSTEMSTRING_HandleTag
 */
typedef struct SYSTEMSTRING_HandleTag
{
    struct SYSTEMSTRING_Header header;
    SYSTEMLANG_ISO639 language;
    uint8_t object[1];
}SYSTEMSTRING_Handle_t;

/**
 * @struct SYSTEMSTRING_CtrlSearchResult
 */
struct SYSTEMSTRING_CtrlSearchResult
{
        uint16_t index;         /*index where control data found*/
        uint16_t ctrlType;      /* Control type ON or OFF*/
        uint16_t nbbytes;       /* number of bytes need for control data*/
};

/**
 * @struct SYSTEMSTRING_GetBytesInput
 */
struct SYSTEMSTRING_GetBytesInput
{
	uint8_t *src;
	uint8_t *dest;
	uint16_t srcLength;
	uint16_t maxLength;
	SYSTEMSTRING_Encoding curenc;
	SYSTEMSTRING_Encoding reqenc;
};

/**
 * @struct SYSTEMSTRING_MapConfigEncoding
 */
struct SYSTEMSTRING_MapConfigEncoding
{
	SYSTEMSTRING_Encoding encoding;
	char defaultTableName[20];
};

/*------------------------------------------Functions Declarations----------------------------------*/

bool SYSTEMSTRING_GetEncodingFromString(const uint8_t *str ,SYSTEMSTRING_Encoding *plocalencoding);

void SYSTEMSTRING_getmbtowcFuncPointer( pConvFunc  *pfuncptr,SYSTEMSTRING_Encoding enc);

bool SYSTEMSTRING_GetConvBytes(
									const struct SYSTEMSTRING_GetBytesInput *ptGbInput,
									uint32_t *actualLength
								);

bool SYSTEMSTRING_GetStringWithOutControlCodes(		uint8_t *encodedString,\
													uint8_t **pstr,\
													uint16_t *pbyteLength,\
													SYSTEMSTRING_StringType stringtype,\
													SYSTEMSTRING_CtrlCodePair **pCtrlPts,
													uint16_t *nbCodepts);

bool SYSTEMSTRING_GetBytesCount(	const uint8_t *str,
									SYSTEMSTRING_Encoding curenc,
									SYSTEMSTRING_Encoding reqenc,
									uint16_t byteLen,
									uint32_t *actualLen);
											
bool SYSTEMSTRING_CheckEncodingSupport(SYSTEMSTRING_Encoding enc);
bool     SYSTEMSTRING_GetCharCount( 
										const uint8_t *str,
										uint16_t byteLength,
										uint32_t *charLength,
										SYSTEMSTRING_Encoding enc
									);
bool SYSTEMSTRING_GetEndiannessFromString( const uint8_t *str ,SYSTEMSTRING_Encoding *plocalencoding,uint8_t *bom_count);

														  
SYSTEMSTRING_StringType SYSTEMSTRING_getstringtype(SYSTEMSTRING_Encoding encoding);

#endif /*SYSTEMSTRING_PRIVATE_H_ */

