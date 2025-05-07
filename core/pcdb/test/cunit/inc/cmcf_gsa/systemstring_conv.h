/*
 *  Copyright (c) NDS Limited 2005-2008
 *
 *   P R O P R I E T A R Y  & C O N F I D E N T I A L
 *
 *    The copyright of this code and related documentation together with
 *     any other associated intellectual property rights are vested in
 *      NDS Limited and may not be used except in accordance with the terms
 *       of the licence that you have entered into with NDS Limited.
 *        Use of this material without an express licence from NDS Limited
 *         shall be an infringement of copyright and any other intellectual
 *          property rights that may be incorporated with this material.
 *           */


#ifndef SYSTEMSTRING_CONV_H_
#define SYSTEMSTRING_CONV_H_

#include <stdint.h>
#include <stdbool.h>
#include "systemstring.h"


#define SYSTEMSTRING_ERR_INVALID 0xffU
#define SYSTEMSTRING_ERR_NO_DATA 0xfeU



/*-----------------------------------Private Functions Declarations---------------------*/

/*-----------------------------------Conversion Functions-------------------------------*/
/*@brief ISO-6937-9 to unicode.*/
uint16_t SYSTEMSTRING_iso6937_9_touni( uint32_t *punc,const uint8_t *str,uint16_t n);

#ifndef SYSTEMSTRING_REMOVE_ISO_10646_1_SUPPORT
/*@brief ISO 10646-1 to unicode.*/
uint16_t SYSTEMSTRING_iso10646_touni( uint32_t *punc,const uint8_t *str,uint16_t n);
#endif

#ifndef SYSTEMSTRING_REMOVE__ISO_8859_1_SUPPORT
/*@brief ISO-8859-1 to unicode.*/
uint16_t SYSTEMSTRING_iso8859_1_touni( uint32_t *punc,const uint8_t *str,uint16_t n);
#endif

#ifndef SYSTEMSTRING_REMOVE_ISO_8859_2_SUPPORT
/*@brief ISO-8859-2 to unicode.*/
uint16_t SYSTEMSTRING_iso8859_2_touni( uint32_t *punc,const uint8_t *str,uint16_t n);
#endif

#ifndef SYSTEMSTRING_REMOVE_ISO_8859_3_SUPPORT
/*@brief ISO-8859-3 to unicode.*/
uint16_t SYSTEMSTRING_iso8859_3_touni( uint32_t *punc,const uint8_t *str,uint16_t n);
#endif

#ifndef SYSTEMSTRING_REMOVE_ISO_8859_4_SUPPORT
/*@brief ISO-8859-4 to unicode.*/
uint16_t SYSTEMSTRING_iso8859_4_touni( uint32_t *punc,const uint8_t *str,uint16_t n);
#endif

#ifndef SYSTEMSTRING_REMOVE_ISO_8859_5_SUPPORT
/*@brief ISO-8859-5 to unicode.*/
uint16_t SYSTEMSTRING_iso8859_5_touni( uint32_t *punc,const uint8_t *str,uint16_t n);
#endif

#ifndef SYSTEMSTRING_REMOVE_ISO_8859_6_SUPPORT
/*@brief ISO-8859-6 to unicode.*/
uint16_t SYSTEMSTRING_iso8859_6_touni( uint32_t *punc,const uint8_t *str,uint16_t n);
#endif

#ifndef SYSTEMSTRING_REMOVE_ISO_8859_7_SUPPORT
/*@brief ISO-8859-7 to unicode.*/
uint16_t SYSTEMSTRING_iso8859_7_touni( uint32_t *punc,const uint8_t *str,uint16_t n);
#endif

#ifndef SYSTEMSTRING_REMOVE_ISO_8859_8_SUPPORT
/*@brief ISO-8859-8 to unicode.*/
uint16_t SYSTEMSTRING_iso8859_8_touni( uint32_t *punc,const uint8_t *str,uint16_t n);
#endif

#ifndef SYSTEMSTRING_REMOVE_ISO_8859_9_SUPPORT
/*@brief ISO-8859-9 to unicode.*/
uint16_t SYSTEMSTRING_iso8859_9_touni( uint32_t *punc,const uint8_t *str,uint16_t n);
#endif

#ifndef SYSTEMSTRING_REMOVE_ISO_8859_10_SUPPORT
/*@brief ISO-8859-10 to unicode.*/
uint16_t SYSTEMSTRING_iso8859_10_touni( uint32_t *punc,const uint8_t *str,uint16_t n);
#endif

#ifndef SYSTEMSTRING_REMOVE_ISO_8859_11_SUPPORT
/*@brief ISO-8859-11 to unicode.*/
uint16_t SYSTEMSTRING_iso8859_11_touni( uint32_t *punc,const uint8_t *str,uint16_t n);
#endif

#ifndef SYSTEMSTRING_REMOVE_ISO_8859_13_SUPPORT
/*@brief ISO-8859-13 to unicode.*/
uint16_t SYSTEMSTRING_iso8859_13_touni( uint32_t *punc,const uint8_t *str,uint16_t n);
#endif

#ifndef SYSTEMSTRING_REMOVE_ISO_8859_14_SUPPORT
/*@brief ISO-8859-14 to unicode.*/
uint16_t SYSTEMSTRING_iso8859_14_touni( uint32_t *punc,const uint8_t *str,uint16_t n);
#endif

#ifndef SYSTEMSTRING_REMOVE_ISO_8859_15_SUPPORT
/*@brief ISO-8859-15 to unicode.*/
uint16_t SYSTEMSTRING_iso8859_15_touni( uint32_t *punc,const uint8_t *str,uint16_t n);
#endif

#ifndef SYSTEMSTRING_REMOVE_KSC5601_1987_SUPPORT
/*@brief KSC5601_1987 to unicode.*/
uint16_t SYSTEMSTRING_ksc5601_touni( uint32_t *punc,const uint8_t *str,uint16_t n);
#endif

#ifndef SYSTEMSTRING_REMOVE_GB2312_1980_SUPPORT
/*@brief GB2312_1980 to unicode.*/
uint16_t SYSTEMSTRING_gb2312_touni( uint32_t *punc,const uint8_t *str,uint16_t n);
#endif

#ifndef SYSTEMSTRING_REMOVE_ISO_BIG5_10646_1_SUPPORT
/*@brief BIG5_10646_1 to unicode.*/
uint16_t SYSTEMSTRING_big5_touni( uint32_t *punc,const uint8_t *str,uint16_t n);
#endif

#if !defined(SYSTEMSTRING_REMOVE_UTF8_SUPPORT)||!defined(SYSTEMSTRING_REMOVE_UTF8_10646_1_SUPPORT)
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
#endif

#ifndef SYSTEMSTRING_REMOVE_UTF16_SUPPORT
/*@brief wrapper function for conversion function.*/
bool SYSTEMSTRING_ConvertToUTF16( uint8_t *dest,const uint8_t *src,uint16_t maxLength,uint16_t byteLen,
								  uint32_t *actualLength,SYSTEMSTRING_Encoding curenc);
#endif


#endif /* SYSTEMSTRING_CONV_H_*/
