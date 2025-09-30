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

/* macro's */
#define MSB_ONLY(a) ((UBYTE)(((a) & 0xff00) >> 8))
#define LSB_ONLY(a) ((UBYTE) ((a) & 0x00ff))

/* general bit manipulation defines */
#define LOWER_1_BIT                     (0x01)
#define LOWER_2_BITS                    (0x03)
#define LOWER_3_BITS                    (0x07)
#define LOWER_4_BITS                    (0x0F)
#define LOWER_5_BITS                    (0x1f)
#define LOWER_6_BITS                    (0x3f)
#define LOWER_7_BITS                    (0x7f)

#define MS_1_BITS_OF_BYTE               (0x80)
#define MS_2_BITS_OF_BYTE               (0xC0)
#define MS_3_BITS_OF_BYTE               (0xE0)
#define MS_5_BITS_OF_BYTE               (0xF8)

#define MSB_2ND_BIT_OF_BYTE             (0x40)

#define BITS_IN_BCD						(4)
#define BITS_IN_BYTE					((USHORT)(8))
#define BITS_IN_SINGLE_BIT              (1)
#define BITS_IN_TWO_BITS                (2)
#define BITS_IN_THREE_BITS              (3)
#define BITS_IN_SINGLE_NIBBLE           (4)
#define BITS_IN_FIVE_BITS               (5)
#define BITS_IN_SIX_BITS                (6)
#define BITS_IN_ELEVEN_BITS             (11)
#define BITS_IN_THREE_NIBBLES			(12)
#define BITS_IN_SHORT					(16)
#define BITS_IN_THREE_BYTES				(24)
#define BITS_IN_LONG					(32)

#define BITS_TO_BYTES					(3)
#define BYTES_TO_BITS                   (3)

#define BCD_SHIFT						(BITS_IN_BCD)
#define BYTE_SHIFT						(BITS_IN_BYTE)
#define SHIFT_2BITS                     (2)
#define SHIFT_4BITS                     (4)
#define SHIFT_6BITS                     (6)
#define SHIFT_7BITS                     (7)

#define SHIFT_TWO_NIBBLE                (8)
#define SHIFT_FOUR_NIBBLE               (16)
#define SHIFT_SIX_NIBBLE                (24)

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

#define SECTION_NUMBER_OFFSET           (6)
#define LAST_SECTION_NUMBER_OFFSET      (7)
#define SECTION_LENGTH_OFFSET           (1)
#define VERSION_NUMBER_OFFSET           (5)
#define TABLE_ID_OFFSET                 (0)
#define TABLE_ID_EXTENSION_1_OFFSET     (3)
#define TABLE_ID_EXTENSION_2_OFFSET     (8)
#define TABLE_ID_EXTENSION_3_OFFSET     (10)
#define MIN_SECTION_LENGTH              (5)

#define SECTION_SYNTAX_INDICATOR_SET(a) (a >> 7 & 0x01)
#define LOWER_13_BIT_MASK               (0x1FFF)
#define _12_BIT_LENGTH_MASK             (0x0FFF)
#define  LOWER_BIT_MASK                 (0x01)

#define OFFSET_TO_SECTION_LENGTH        (1)     /* depricated use SECTION_LENGTH_OFFSET */
#define OFFSET_TO_NONCE_FIELD           (8)     /* bytes */

#define OOB_CFG_NONCE_LENGTH            (40)    /* bits */
#define OOB_CFG_HMAC_LENGTH             (128)   /* bits */
#define OOB_CFG_CRC32_LENGTH            (32)    /* bits */
#define INVALID_PMT_VERSION (0xFF)
#define GET_SECTION_LENGTH( section ) \
                  ( ( ( section[SECTION_LENGTH_OFFSET] & SI_LOWER_NIBBLE_MASK ) << BYTE_SHIFT ) \
                  | ( section[SECTION_LENGTH_OFFSET + 1 ]  ) )

#define EIT_SECTION_HEADER_SIZE   ( ( BITS_TABLE_ID + BITS_SECTION_SYNTAX_IND + BITS_RESERVED_3 +              \
                                      BITS_SECTION_LENGTH + BITS_SERVICE_ID + BITS_RESERVED_2 +                \
                                      BITS_VERSION_NUMBER + BITS_CURRENT_NEXT + BITS_SECTION_NUMBER +          \
                                      BITS_LAST_SECTION_NUM +BITS_TS_ID + BITS_ON_ID + BITS_LAST_SECTION_NUM + \
                                      BITS_TABLE_ID ) >> BITS_TO_BYTES )

#define EIT_EVENT_HEADER_SIZE   ( ( BITS_EVENT_ID + BITS_EVT_START_TIME + BITS_EVT_DURATION + \
                                    BITS_EVT_RUNNING_STATUS + BITS_EVT_CA_MODE +           \
                                    BITS_DESC_LOOP_LENGTH ) >> BITS_TO_BYTES )

#define GET_VERSION_NUMBER( section )      ( ( section[VERSION_NUMBER_OFFSET] & LOWER_6_BITS ) >> 1 )
#define GET_SECTION_NUMBER( section )      ( section[SECTION_NUMBER_OFFSET] )
#define GET_LAST_SECTION_NUMBER( section ) ( section[LAST_SECTION_NUMBER_OFFSET] )
#define GET_TID_EXTENSION_1( section )     \
        ( ( section[TABLE_ID_EXTENSION_1_OFFSET] << SHIFT_TWO_NIBBLE ) |  \
          ( section[TABLE_ID_EXTENSION_1_OFFSET + 1] ) );


/* Arrays for Bit Manipulation */
extern const UBYTE BIT_VALUES[];
extern const UBYTE BIT_MASK[];


/* Function protoypes */
UBYTE  RetrieveByteFromSection(UBYTE *inbytes, USHORT *bits_processed);
USHORT RetrieveThreeNibblesFromSection(UBYTE *inbytes, USHORT *bits_processed);
USHORT RetrieveShortFromSection(UBYTE *inbytes, USHORT *bits_processed);
ULONG  RetrieveThreeBytesFromSection(UBYTE *inbytes, USHORT *bits_processed);
ULONG  RetrieveLongFromSection(UBYTE *inbytes, USHORT *bits_processed);
UBYTE  RetrieveByteBitsFromSection(UBYTE *inbytes, USHORT *bits_processed, UBYTE bits_wanted);
USHORT RetrieveShortBitsFromSection(UBYTE *inbytes, USHORT *bits_processed, UBYTE bits_wanted);
ULONG  RetrieveLongBitsFromSection(UBYTE *inbytes, USHORT *bits_processed, UBYTE bits_wanted);
ULONG RetrieveCountryCodeFromSection(UBYTE *inbytes, USHORT *bits_processed);

UBYTE CalcCopyLength(UBYTE length, UBYTE max_size);
ULONG BcdToBinary(ULONG bcd);
void BinaryToIso639(ULONG lang, ISO639 *language);
void Iso639ToBinary(ISO639 language, ULONG *req_lang);
BOOLEAN LanguageMatch(ULONG lang, ISO639 *language);
BOOLEAN CountryMatch(ULONG country, COUNTRY_CODE *country_c);
ULONG BcdTimeToBinary(ULONG bcd);
USHORT CopyDvbStringToBuffer(UBYTE *app_string, UBYTE *dvb_string, USHORT dvb_length, USHORT max_app_length);
USHORT CopyDvbStringToBufferWithoutPrefix(UBYTE *app_string, UBYTE *dvb_string, USHORT dvb_length, USHORT max_app_length);
USHORT CopyDvbUnicodeString(UBYTE *app_string, UBYTE *dvb_string, USHORT dvb_length, USHORT max_app_length);
USHORT CopyDvbNonUnicodeStringWithPrefix(UBYTE *app_string, UBYTE *dvb_string, USHORT dvb_length, USHORT max_app_length);
USHORT CopyDvbNonUnicodeStringWithoutPrefix(UBYTE *app_string, UBYTE *dvb_string, USHORT dvb_length, USHORT max_app_length);
void GetSubTableIdExtensionsFromSection(UBYTE *section, UBYTE *table_id, TID_EXTENSIONS *params);
void ReadMacAddressFromSection(UBYTE *section, USHORT *bits_processed, UBYTE *mac);
USHORT RetrieveAsciiHexShortFromSection(UBYTE *section, USHORT *bits_processed);
ULONG RetrieveAsciiHexLongFromSection(UBYTE *section, USHORT *bits_processed);

USHORT DBM_GetBouquetId(void);
USHORT BinaryToBcdTime(ULONG binary_time, UBYTE *p_outfile);
void GetCurrencyCodeAlphaFromNumeric(USHORT numeric_code, UBYTE* alphabetic_code);

STATUS DvbStringLength(const UBYTE *string, USHORT *length);

UBYTE AsciiToByte(UBYTE *ascii_string, UBYTE *data);

UBYTE AsciiPackNumber (UBYTE *ascii_string, UBYTE *data, UBYTE length);

ULONG ConvertToMutc(UBYTE *time_ptr);

USHORT ConvertToMjd(UBYTE *date_ptr);
USHORT MimeEncodeStringLength(USHORT in_string_len);
void MimeEncodeString(UBYTE *p_in_string, USHORT in_string_len, UBYTE *p_out_string);
STATUS GetEthernetIPAddress(UBYTE *ipaddr_str);
BOOLEAN AddCrcToBuffer(UBYTE *p_buffer);
void Iso639ToLower( ISO639 *plang);
void BinaryToLower ( ULONG *lang );

typedef struct  
{
	UBYTE currency_alphabetic_code[4];
	USHORT currency_numeric_code;
} currency_struct;

extern currency_struct iso_4217_currency_codes[183];

#endif

