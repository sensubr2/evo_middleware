/*****************************************************************************
* Copyright (c) 2010  : NDS
*
* P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
* The copyright of this code and related documentation together with
* any other associated intellectual property rights are vested in
* NDS Limited and may not be used except in accordance with the terms
* of the license that you have entered into with NDS Limited.
* Use of this material without an express license from NDS Limited
* shall be an infringement of copyright and any other intellectual
* property rights that may be incorporated with this material.
******************************************************************************
*
*  Project Name        : SystemString
*  Task/Module Name    : CMCF
*  File Name           : cmcf_systemstring_private.h
*  Author              : Sairam G
*  Originated          : 15/10/2012
*
*  Description         : System string internal function prototypes and defines
*
******************************************************************************/

#ifndef SYSTEMSTRING_PRIVATE_H_
#define SYSTEMSTRING_PRIVATE_H_

/*@brief Pointer to Multibyte to wchar conversion functions*/
typedef uint16_t (*pConvFunc)(uint32_t *pwc,const uint8_t *str,uint16_t n);

/*----------------------------- *Defines *--------------------------------------------------*/

#ifdef SYSTEMSTRING_ISO_8859_SUPPORT

#define FNPTR_8859_1_TOWC SYSTEMSTRING_iso8859_1_touni
#define SUPPORT_8859_1 1

#define FNPTR_8859_2_TOWC SYSTEMSTRING_iso8859_2_touni
#define SUPPORT_8859_2 1

#define FNPTR_8859_3_TOWC SYSTEMSTRING_iso8859_3_touni
#define SUPPORT_8859_3 1

#define FNPTR_8859_4_TOWC SYSTEMSTRING_iso8859_4_touni
#define SUPPORT_8859_4 1

#define FNPTR_8859_5_TOWC SYSTEMSTRING_iso8859_5_touni
#define SUPPORT_8859_5 1

#define FNPTR_8859_6_TOWC SYSTEMSTRING_iso8859_6_touni
#define SUPPORT_8859_6 1

#define FNPTR_8859_7_TOWC SYSTEMSTRING_iso8859_7_touni
#define SUPPORT_8859_7 1

#define FNPTR_8859_8_TOWC SYSTEMSTRING_iso8859_8_touni
#define SUPPORT_8859_8 1

#define FNPTR_8859_9_TOWC SYSTEMSTRING_iso8859_9_touni
#define SUPPORT_8859_9 1

#define FNPTR_8859_10_TOWC SYSTEMSTRING_iso8859_10_touni
#define SUPPORT_8859_10 1

#define FNPTR_8859_11_TOWC SYSTEMSTRING_iso8859_11_touni
#define SUPPORT_8859_11 1

#define FNPTR_8859_13_TOWC SYSTEMSTRING_iso8859_13_touni
#define SUPPORT_8859_13 1

#define FNPTR_8859_14_TOWC SYSTEMSTRING_iso8859_14_touni
#define SUPPORT_8859_14 1

#define FNPTR_8859_15_TOWC SYSTEMSTRING_iso8859_15_touni
#define SUPPORT_8859_15 1

#else

#define FNPTR_8859_1_TOWC NULL
#define SUPPORT_8859_1 0

#define FNPTR_8859_2_TOWC NULL
#define SUPPORT_8859_2 0

#define FNPTR_8859_3_TOWC NULL
#define SUPPORT_8859_3 0

#define FNPTR_8859_4_TOWC NULL
#define SUPPORT_8859_4 0

#define FNPTR_8859_5_TOWC NULL
#define SUPPORT_8859_5 0

#define FNPTR_8859_6_TOWC NULL
#define SUPPORT_8859_6 0

#define FNPTR_8859_7_TOWC NULL
#define SUPPORT_8859_7 0

#define FNPTR_8859_8_TOWC NULL
#define SUPPORT_8859_8 0

#define FNPTR_8859_9_TOWC NULL
#define SUPPORT_8859_9 0

#define FNPTR_8859_10_TOWC NULL
#define SUPPORT_8859_10 0

#define FNPTR_8859_11_TOWC NULL
#define SUPPORT_8859_11 0

#define FNPTR_8859_13_TOWC NULL
#define SUPPORT_8859_13 0

#define FNPTR_8859_14_TOWC NULL
#define SUPPORT_8859_14 0

#define FNPTR_8859_15_TOWC NULL
#define SUPPORT_8859_15 0

#endif /* SYSTEMSTRING_ISO_8859_SUPPORT */

#ifdef SYSTEMSTRING_BIG5_SUPPORT
    #define FNPTR_BIG5_TOWC SYSTEMSTRING_big5_touni
    #define SUPPORT_BIG5 1
#else
    #define FNPTR_BIG5_TOWC NULL
    #define SUPPORT_BIG5 0
#endif /* SYSTEMSTRING_BIG5_SUPPORT */

#ifdef SYSTEMSTRING_ISO_10646_1_SUPPORT
    #define FNPTR_ISO10646_TOWC SYSTEMSTRING_iso10646_touni
    #define SUPPORT_ISO10646 1
#else
    #define FNPTR_ISO10646_TOWC NULL
    #define SUPPORT_ISO10646 0
#endif /* SYSTEMSTRING_ISO_10646_1_SUPPORT */

#ifdef SYSTEMSTRING_KSC5601_1987_SUPPORT
    #define FNPTR_KSC5601_TOWC SYSTEMSTRING_ksc5601_touni
    #define SUPPORT_KSC5601 1
#else
    #define FNPTR_KSC5601_TOWC NULL
    #define SUPPORT_KSC5601 0
#endif

#ifdef SYSTEMSTRING_GB_2312_1980_SUPPORT
    #define FNPTR_GB52312_TOWC SYSTEMSTRING_gb2312_touni
    #define SUPPORT_GB52312 1
#else
    #define FNPTR_GB52312_TOWC NULL
    #define SUPPORT_GB52312 0
#endif

#ifdef SYSTEMSTRING_UTF8_SUPPORT
    #define FNPTR_UTF8_TOWC SYSTEMSTRING_UTF8toUCS
    #define SUPPORT_UTF8 1
#else
    #define FNPTR_UTF8_TOWC NULL
    #define SUPPORT_UTF8 0
#endif

#ifdef SYSTEMSTRING_UTF16_SUPPORT

    #define FNPTR_UTF16BE_TOWC SYSTEMSTRING_UTF16BE_touni
    #define FNPTR_UTF16LE_TOWC SYSTEMSTRING_UTF16LE_touni
    #define SUPPORT_UTF16BE 1
    #define SUPPORT_UTF16LE 1
    #define SUPPORT_UTF16   1

#else

    #define FNPTR_UTF16BE_TOWC NULL
    #define FNPTR_UTF16LE_TOWC NULL
    #define SUPPORT_UTF16BE 0
    #define SUPPORT_UTF16LE 0
    #define SUPPORT_UTF16   0
#endif /* SYSTEMSTRING_UTF16_SUPPORT */

/*------------------------------------------*structures*-------------------------------------*/

/*!<@brief stream type*/
typedef enum _SYSTEMSTRING_TYPE_
{
    SYSTEMSTRING_TYPE_UTF8_STRING = 1, /*stream is UTF8 encoded */
    SYSTEMSTRING_TYPE_MB_CHAR_STRING,  /*multibytes char stream*/
    SYSTEMSTRING_TYPE_SB_CHAR_STRING  /* singlebyte char stream*/
}SYSTEMSTRING_TYPE;

typedef struct _SYSTEMSTRING_INFO_
{
    SYSTEMSTRING_Encoding encoding;
    SYSTEMLANG_ISO639 language;
    uint16_t string_length;
    uint8_t prefix_length;
    uint8_t clone_count;
    uint8_t string[1];
}SYSTEMSTRING_INFO;

/**
 * @struct SYSTEMSTRING_HandleTag
 */
typedef struct _SYSTEMSTRING_HANDLE_INFO_
{
    SYSTEMSTRING_INFO *system_string_info;
}SYSTEMSTRING_HANDLE_INFO;

/**
 * @struct System String Input for Get Bytes
 */
typedef struct _SYSTEMSTRING_GET_BYTES_
{
    uint8_t *source_string;
    uint8_t *destination_buffer;
    uint16_t source_string_length;
    uint16_t destination_buffer_length;
    SYSTEMSTRING_Encoding source_encoding;
    SYSTEMSTRING_Encoding request_encoding;
}SYSTEMSTRING_GET_BYTES;

/**
 * @struct System String Encoding Mapper
 */
typedef struct _SYSTEMSTRING_MAP_CONFIG_ENCODING_
{
    SYSTEMSTRING_Encoding encoding;
    char default_table_name[20];
}SYSTEMSTRING_MAP_CONFIG_ENCODING;

/******************************************************************
 **********************Functions Declarations**********************
 *****************************************************************/

bool SYSTEMSTRING_GetEncodingFromString(const uint8_t         *string,
                                         SYSTEMSTRING_Encoding *encoding,
                                         uint8_t *prefix_length);

void SYSTEMSTRING_getmbtowcFuncPointer(pConvFunc              *function_pointer,
                                       SYSTEMSTRING_Encoding    encoding);

bool SYSTEMSTRING_GetConvBytes(const SYSTEMSTRING_GET_BYTES *get_bytes,
                                uint32_t *req_encoding_string_lengthgth);

bool SYSTEMSTRING_GetBytesCount(const uint8_t            *string,
                                    SYSTEMSTRING_Encoding current_encoding,
                                    SYSTEMSTRING_Encoding request_encoding,
                                    uint16_t              string_length,
                                    uint32_t             *req_encoding_string_length);

bool SYSTEMSTRING_CheckEncodingSupport(SYSTEMSTRING_Encoding encoding);

SYSTEMSTRING_TYPE SYSTEMSTRING_GetStringType(SYSTEMSTRING_Encoding current_encoding);

void SYSTEMSTRING_GetCharCount(const uint8_t *string,
                               uint16_t string_length,
                               SYSTEMSTRING_Encoding encoding,
                               uint32_t *character_length);

#endif /*SYSTEMSTRING_PRIVATE_H_ */

