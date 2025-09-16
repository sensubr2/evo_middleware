/*****************************************************************************
*  Copyright (c) 1996  : DMV - DigiMedia Vision
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in DigiMedia Vision Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : API Phase One
*  Task/Module Name    : SI Enquiry
*  File Name           : EnqUtils.h
*  Author              : Ian Parsons
*  Originated          : 24 Mar 96
*
*  Description         : 
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.9  $$Author:   natarajanb  $$Date:   Apr 24 2007 11:31:38  $
*
******************************************************************************/

#ifndef _ENDINLIN_H
#define _ENQUTILS_H


/* Usefull definitions */
#define STRING_TERMINATOR '\0'

#define BITS_IN_BCD						(4)
#define BITS_IN_BYTE					((USHORT)(8))
#define BITS_IN_SHORT					(16)
#define BITS_IN_LONG					(32)
#define BITS_IN_THREE_BYTES				(24)
#define BITS_IN_THREE_NIBBLES			(12)

#define BITS_TO_BYTES					(3)

#define BCD_SHIFT						(BITS_IN_BCD)
#define BYTE_SHIFT						(BITS_IN_BYTE)

#define BYTE_OFFSET						(256)
#define SHORT_OFFSET					(65536)
#define LONG_OFFSET						(16777216)

#define DEC_MULT						(10)
#define BITBYTE_MASK					(7)
#define BCD_MASK						(0xf)
#define BYTE_MASK						(0xff)
#define SHORT_MASK						(0xffff)

#define BCD_SEC							(1)
#define BCD_TENS_SEC					(10)
#define BCD_MIN							(60)
#define BCD_TENS_MIN					(600)
#define BCD_HOURS						(3600)
#define BCD_TENS_HOURS					(36000)


#define AND_OFFSET						(8)

#define SI_LOWER_NIBBLE_MASK			(0x0F)
#define SI_UPPER_NIBBLE_MASK			(0xF0)


#define TWO_BYTES_PER_WORD          (2)
#define UNICODE_TERMINATOR_LENGTH   (2)
#define STANDARD_TERMINATOR_LENGTH  (1)
#define MIN_UNICODE_BUFFER_LENGTH   (3) 
#define MIN_STANDARD_BUFFER_LENGTH  (1) 

#define SECTION_LENGTH_OFFSET           (1)
#define TABLE_ID_OFFSET                 (0)
#define TABLE_ID_EXTENSION_1_OFFSET     (3)
#define TABLE_ID_EXTENSION_2_OFFSET     (8)
#define TABLE_ID_EXTENSION_3_OFFSET     (10)
#define MIN_SECTION_LENGTH              (5)

#define SECTION_SYNTAX_INDICATOR_SET(a) (a >> 7 & 0x01)
#define LOWER_13_BIT_MASK               (0x1FFF)
#define _12_BIT_LENGTH_MASK             (0x0FFF)

#define OFFSET_TO_SECTION_LENGTH        (1)     /* depricated use SECTION_LENGTH_OFFSET */
#define OFFSET_TO_NONCE_FIELD           (8)     /* bytes */

#define OOB_CFG_NONCE_LENGTH            (40)    /* bits */
#define OOB_CFG_HMAC_LENGTH             (128)   /* bits */
#define OOB_CFG_CRC32_LENGTH            (32)    /* bits */
#define INVALID_PMT_VERSION (0xFF)


/* Arrays for Bit Manipulation */
extern const UBYTE BIT_VALUES[];
extern const UBYTE BIT_MASK[];


/* Function protoypes */
/*
UBYTE  RetrieveByteFromSection(UBYTE *inbytes, USHORT *bits_processed);
USHORT RetrieveThreeNibblesFromSection(UBYTE *inbytes, USHORT *bits_processed);
USHORT RetrieveShortFromSection(UBYTE *inbytes, USHORT *bits_processed);
ULONG  RetrieveThreeBytesFromSection(UBYTE *inbytes, USHORT *bits_processed);
ULONG  RetrieveLongFromSection(UBYTE *inbytes, USHORT *bits_processed);
UBYTE  RetrieveByteBitsFromSection(UBYTE *inbytes, USHORT *bits_processed, UBYTE bits_wanted);
USHORT RetrieveShortBitsFromSection(UBYTE *inbytes, USHORT *bits_processed, UBYTE bits_wanted);
ULONG  RetrieveLongBitsFromSection(UBYTE *inbytes, USHORT *bits_processed, UBYTE bits_wanted);

UBYTE CalcCopyLength(UBYTE length, UBYTE max_size);
ULONG BcdToBinary(ULONG bcd);
void BinaryToIso639(ULONG lang, ISO639 *language);
BOOLEAN LanguageMatch(ULONG lang, ISO639 *language);
BOOLEAN CountryMatch(ULONG country, COUNTRY_CODE *country_c);
ULONG BcdTimeToBinary(ULONG bcd);
UBYTE CopyDvbStringToBuffer(UBYTE *app_string, UBYTE *dvb_string, UBYTE dvb_length, UBYTE max_app_length);
void GetSubTableIdExtensionsFromSection(UBYTE *section, UBYTE *table_id, TID_EXTENSIONS *params);
void ReadMacAddressFromSection(UBYTE *section, USHORT *bits_processed, UBYTE *mac);
USHORT RetrieveAsciiHexShortFromSection(UBYTE *section, USHORT *bits_processed);
ULONG RetrieveAsciiHexLongFromSection(UBYTE *section, USHORT *bits_processed);*/

USHORT DBM_GetBouquetId(void);
//USHORT BinaryToBcdTime(ULONG time, UBYTE *p_outfile);
/*
void GetCurrencyCodeAlphaFromNumeric(USHORT numeric_code, UBYTE* alphabetic_code);

typedef struct  
{
	UBYTE currency_alphabetic_code[4];
	USHORT currency_numeric_code;
} currency_struct;

extern currency_struct iso_4217_currency_codes[183];
*/
#endif

