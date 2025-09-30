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
*  File Name           : systemstring_conv.h
*  Author              : Sairam G
*  Originated          : 15/10/2012
*
*  Description         : System string convert prototype functions are realized in
*                        this file
*
******************************************************************************/

#ifndef SYSTEMSTRING_CONV_H_
#define SYSTEMSTRING_CONV_H_

#define SYSTEMSTRING_ERR_INVALID 0xffU
#define SYSTEMSTRING_ERR_NO_DATA 0xfeU

/** \addtogroup SYSTEMSTRING
* \{
*/

/** \defgroup SYSTEMSTRING_CONV SYSTEMSTRING_CONV

*/

/** \addtogroup SYSTEMSTRING_CONV
* \{
*/

#define SHEKEL_CURRENCY_CHARACTER 0x20aaU
#define DOLLAR_CURRENCY_CHARACTER 0x0024U

/*-----------------------------------Private Functions Declarations---------------------*/

/*-----------------------------------Conversion Functions-------------------------------*/
/*@brief ISO-6937-9 to unicode.*/
uint16_t SYSTEMSTRING_iso6937_9_touni( uint32_t *punc,const uint8_t *str,uint16_t n);

/*@brief UTF-8/UTF-16 to ISO-6937 .
      @param[out] dest The byte representation of the string after conversion.
      @param[in] src The byte representation of the string before conversion..
      @param[in] maxLength The maximum length in bytes where the byte representation is returned.
      @param[in] actualLength The existing number of bytes in src.
      @param[out] actualLength The actual length in bytes of the returned byte representation,
                 null terminator will not be included.
      @param[in] curenc The current encoding of the byteset.
      @retval true if conversion is successful
      @retval false in any other case
*/
bool SYSTEMSTRING_ConvertToiso6937(	uint8_t *dest,
									const uint8_t *src,
									uint16_t maxLength,
									uint16_t byteLen,
									uint32_t *actualLength,
									SYSTEMSTRING_Encoding curenc);

bool SYSTEMSTRING_GetBytesCountUTFtoiso( const uint8_t *str,SYSTEMSTRING_Encoding curenc, uint16_t
									                                          *byteLength);

#ifdef SYSTEMSTRING_ISO_10646_1_SUPPORT
/*@brief ISO 10646-1 to unicode.*/
uint16_t SYSTEMSTRING_iso10646_touni( uint32_t *punc,const uint8_t *str,uint16_t n);
#endif /* SYSTEMSTRING_ISO_10646_1_SUPPORT */

#ifdef SYSTEMSTRING_ISO_8859_SUPPORT
/*@brief ISO-8859-1 to unicode.*/
uint16_t SYSTEMSTRING_iso8859_1_touni( uint32_t *punc,const uint8_t *str,uint16_t n);
/*@brief ISO-8859-2 to unicode.*/
uint16_t SYSTEMSTRING_iso8859_2_touni( uint32_t *punc,const uint8_t *str,uint16_t n);
/*@brief ISO-8859-3 to unicode.*/
uint16_t SYSTEMSTRING_iso8859_3_touni( uint32_t *punc,const uint8_t *str,uint16_t n);
/*@brief ISO-8859-4 to unicode.*/
uint16_t SYSTEMSTRING_iso8859_4_touni( uint32_t *punc,const uint8_t *str,uint16_t n);

/*@brief UTF-8/UTF-16 to ISO-8859-4 .
      @param[out] dest The byte representation of the string after conversion.
      @param[in] src The byte representation of the string before conversion..
      @param[in] maxLength The maximum length in bytes where the byte representation is returned.
      @param[in] actualLength The existing number of bytes in src.
      @param[out] actualLength The actual length in bytes of the returned byte representation,
                 null terminator will not be included.
       @param[in] curenc The current encoding of the byteset.
       @retval true if conversion is successful
      @retval false in any other case
*/
bool SYSTEMSTRING_ConvertToiso8859_4(uint8_t *dest,
									const uint8_t *src,
									uint16_t maxLength,
									uint16_t byteLen,
									uint32_t *actualLength,
									SYSTEMSTRING_Encoding curenc
								);
/*@brief ISO-8859-5 to unicode.*/
uint16_t SYSTEMSTRING_iso8859_5_touni( uint32_t *punc,const uint8_t *str,uint16_t n);

/*@brief UTF-8/UTF-16 to ISO-8859-5 .
      @param[out] dest The byte representation of the string after conversion.
      @param[in] src The byte representation of the string before conversion..
      @param[in] maxLength The maximum length in bytes where the byte representation is returned.
      @param[in] actualLength The existing number of bytes in src.
      @param[out] actualLength The actual length in bytes of the returned byte representation,
                 null terminator will not be included.
      @param[in] curenc The current encoding of the byteset.
      @retval true if conversion is successful
      @retval false in any other case
*/
bool SYSTEMSTRING_ConvertToiso8859_5(uint8_t *dest,
									const uint8_t *src,
									uint16_t maxLength,
									uint16_t byteLen,
									uint32_t *actualLength,
									SYSTEMSTRING_Encoding curenc);
/*@brief ISO-8859-6 to unicode.*/
uint16_t SYSTEMSTRING_iso8859_6_touni( uint32_t *punc,const uint8_t *str,uint16_t n);

/*@brief UTF-8/UTF-16 to ISO-8859-6 .
      @param[out] dest The byte representation of the string after conversion.
      @param[in] src The byte representation of the string before conversion..
      @param[in] maxLength The maximum length in bytes where the byte representation is returned.
      @param[in] actualLength The existing number of bytes in src.
      @param[out] actualLength The actual length in bytes of the returned byte representation,
                 null terminator will not be included.
      @param[in] curenc The current encoding of the byteset.
      @retval true if conversion is successful
      @retval false in any other case
*/
bool SYSTEMSTRING_ConvertToiso8859_6(uint8_t *dest,
									const uint8_t *src,
									uint16_t maxLength,
									uint16_t byteLen,
									uint32_t *actualLength,
									SYSTEMSTRING_Encoding curenc);
/*@brief ISO-8859-7 to unicode.*/
uint16_t SYSTEMSTRING_iso8859_7_touni( uint32_t *punc,const uint8_t *str,uint16_t n);
/*@brief ISO-8859-8 to unicode.*/
uint16_t SYSTEMSTRING_iso8859_8_touni( uint32_t *punc,const uint8_t *str,uint16_t n);

/*@brief UTF-8/UTF-16 to ISO-8859-8.
      @param[out] dest The byte representation of the string after conversion.
      @param[in] src The byte representation of the string before conversion..
      @param[in] maxLength The maximum length in bytes where the byte representation is returned.
      @param[in] actualLength The existing number of bytes in src.
      @param[out] actualLength The actual length in bytes of the returned byte representation,
                 null terminator will not be included.
      @param[in] curenc The current encoding of the byteset.
      @retval true if conversion is successful
      @retval false in any other case
*/
bool SYSTEMSTRING_ConvertToiso8859_8(uint8_t *dest,
									const uint8_t *src,
									uint16_t maxLength,
									uint16_t byteLen,
									uint32_t *actualLength,
									SYSTEMSTRING_Encoding curenc);
/*@brief ISO-8859-9 to unicode.*/
uint16_t SYSTEMSTRING_iso8859_9_touni( uint32_t *punc,const uint8_t *str,uint16_t n);

/*@brief UTF-8/UTF-16 to ISO-8859-9
      @param[out] dest The byte representation of the string after conversion.
      @param[in] src The byte representation of the string before conversion..
      @param[in] maxLength The maximum length in bytes where the byte representation is returned.
      @param[in] actualLength The existing number of bytes in src.
      @param[out] actualLength The actual length in bytes of the returned byte representation,
                 null terminator will not be included.
      @param[in] curenc The current encoding of the byteset.
      @retval true if conversion is successful
      @retval false in any other case
*/
bool SYSTEMSTRING_ConvertToiso8859_9(uint8_t *dest,
									const uint8_t *src,
									uint16_t maxLength,
									uint16_t byteLen,
									uint32_t *actualLength,
									SYSTEMSTRING_Encoding curenc);
/*@brief ISO-8859-10 to unicode.*/
uint16_t SYSTEMSTRING_iso8859_10_touni( uint32_t *punc,const uint8_t *str,uint16_t n);
/*@brief ISO-8859-11 to unicode.*/
uint16_t SYSTEMSTRING_iso8859_11_touni( uint32_t *punc,const uint8_t *str,uint16_t n);
/*@brief ISO-8859-13 to unicode.*/
uint16_t SYSTEMSTRING_iso8859_13_touni( uint32_t *punc,const uint8_t *str,uint16_t n);
/*@brief ISO-8859-14 to unicode.*/
uint16_t SYSTEMSTRING_iso8859_14_touni( uint32_t *punc,const uint8_t *str,uint16_t n);
/*@brief ISO-8859-15 to unicode.*/
uint16_t SYSTEMSTRING_iso8859_15_touni( uint32_t *punc,const uint8_t *str,uint16_t n);
#endif /* SYSTEMSTRING_ISO_8859_SUPPORT */

#ifdef SYSTEMSTRING_KSC5601_1987_SUPPORT
/*@brief KSC5601_1987 to unicode.*/
uint16_t SYSTEMSTRING_ksc5601_touni( uint32_t *punc,const uint8_t *str,uint16_t n);
#endif

#ifdef SYSTEMSTRING_GB_2312_1980_SUPPORT
/*@brief GB2312_1980 to unicode.*/
uint16_t SYSTEMSTRING_gb2312_touni( uint32_t *punc,const uint8_t *str,uint16_t n);

/*@brief Convert from any encoding to GB2312_1980.*/
bool SYSTEMSTRING_ConvertToGB2312(uint8_t *dest,
                                  const uint8_t *src,
                                  uint16_t dest_buffer_length,
                                  uint16_t src_length,
                                  uint32_t *string_length,
                                  SYSTEMSTRING_Encoding src_encoding);

/*@brief Get Byte count to Convert from any encoding to GB2312_1980.*/
bool SYSTEMSTRING_GetBytesCountUTFtoGB2312(const uint8_t *src,
                                           SYSTEMSTRING_Encoding src_encoding,
                                           uint16_t *src_length);
#endif

#ifdef SYSTEMSTRING_BIG5_SUPPORT
/*@brief BIG5_10646_1 to unicode.*/
uint16_t SYSTEMSTRING_big5_touni( uint32_t *punc,const uint8_t *str,uint16_t n);
#endif

#ifdef SYSTEMSTRING_UTF8_SUPPORT
/*@brief UTF8 to unicode.*/
uint16_t SYSTEMSTRING_UTF8toUCS( uint32_t *punc,const uint8_t *str,uint16_t n);

/*@brief UCS to UTF8.*/
uint16_t SYSTEMSTRING_UCStoUTF8( uint8_t *punc,uint32_t wc,uint16_t n);

/*@brief Get byte count required to store UTF8 bytes of DVB encoded characters.*/
bool SYSTEMSTRING_GetBytesCountDVBtoUTF8( const uint8_t *str,SYSTEMSTRING_Encoding curenc, uint16_t
									                                          *byteLength);

bool SYSTEMSTRING_GetBytesCountUTF8toUCS(const uint8_t *pstr,uint16_t *byteLen);

/*@brief Wrapper function for conversion function.*/
bool SYSTEMSTRING_ConvertToUTF8( uint8_t *dest,const uint8_t *src,uint16_t maxLength,uint16_t
								                                      byteLen,uint32_t
																	  *actualLength,SYSTEMSTRING_Encoding
																	  curenc);

/*@brief function to convert UTF-8 encoded characters to ISO 8859-1(Latin1)characters.*/
bool SYSTEMSTRING_ConvertUTF8ToLatin1(	uint8_t *dest,
									const uint8_t *src,
									uint16_t maxLength,
									uint16_t byteLen,
									uint32_t *actualLength
									);

/*@brief UTF8 to Latin1 conversion count*/
bool SYSTEMSTRING_GetBytesCountUTF8ToLatin1(const uint8_t *pstr,uint32_t *byteLen);

#endif

#ifdef SYSTEMSTRING_UTF16_SUPPORT
/*@brief wrapper function for conversion function.*/
bool SYSTEMSTRING_ConvertToUTF16( uint8_t *dest,const uint8_t *src,uint16_t maxLength,uint16_t byteLen,
								  uint32_t *actualLength,SYSTEMSTRING_Encoding curenc);
/*@brief wrapper function for conversion of UTF16BE to  Unicode.*/
uint16_t SYSTEMSTRING_UTF16BE_touni(uint32_t * punc,const uint8_t * s,uint16_t n);

/*@brief wrapper function for conversion of UTF16LE to Unicode.*/
uint16_t SYSTEMSTRING_UTF16LE_touni(uint32_t * punc,const uint8_t * s,uint16_t n);


#endif

/**
* \}
*/
/**
* \}
*/

#endif /* SYSTEMSTRING_CONV_H_*/
