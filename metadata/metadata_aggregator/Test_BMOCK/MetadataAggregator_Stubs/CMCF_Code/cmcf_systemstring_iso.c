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
*  File Name           : cmcf_systemstring_iso.c
*  Author              : Sairam G
*  Originated          : 15/10/2012
*
*  Description         : System string iso convert functions are realized in
*                        this file
*
******************************************************************************/

/* ANSI Includes */
/*lint -e129 -e745 -e578 -e10 -e101 -e132 */
#include <stdint.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>
/*lint +e129 +e745 +e578 +e10 +e101 +e132 */

/* Inter Module Includes */
#include "systemstring.h"
#include "systemconfig.h"
#include "diag_log.h"
#include "systemlang.h"
#include "systemstring_conv.h"

/* Intra Module Includes */
#include "systemstring_private.h"

#define INVALID_BYTE_VALUE 0xfffdU

/*-----------------------------DVB Encoding to Unicode LooK UP Tables---------------------*/
#ifdef SYSTEMSTRING_ISO_8859_SUPPORT

/*
 *@brief ISO-8859-4 to UNICODES LookUp Table.
 */

static const uint16_t systemstring_8859_4_table[96] =
{

  0x00a0U, 0x0104U, 0x0138U, 0x0156U, 0x00a4U, 0x0128U, 0x013bU, 0x00a7U,
  0x00a8U, 0x0160U, 0x0112U, 0x0122U, 0x0166U, 0x00adU, 0x017dU, 0x00afU,
  0x00b0U, 0x0105U, 0x02dbU, 0x0157U, 0x00b4U, 0x0129U, 0x013cU, 0x02c7U,
  0x00b8U, 0x0161U, 0x0113U, 0x0123U, 0x0167U, 0x014aU, 0x017eU, 0x014bU,
  0x0100U, 0x00c1U, 0x00c2U, 0x00c3U, 0x00c4U, 0x00c5U, 0x00c6U, 0x012eU,
  0x010cU, 0x00c9U, 0x0118U, 0x00cbU, 0x0116U, 0x00cdU, 0x00ceU, 0x012aU,
  0x0110U, 0x0145U, 0x014cU, 0x0136U, 0x00d4U, 0x00d5U, 0x00d6U, 0x00d7U,
  0x00d8U, 0x0172U, 0x00daU, 0x00dbU, 0x00dcU, 0x0168U, 0x016aU, 0x00dfU,
  0x0101U, 0x00e1U, 0x00e2U, 0x00e3U, 0x00e4U, 0x00e5U, 0x00e6U, 0x012fU,
  0x010dU, 0x00e9U, 0x0119U, 0x00ebU, 0x0117U, 0x00edU, 0x00eeU, 0x012bU,
  0x0111U, 0x0146U, 0x014dU, 0x0137U, 0x00f4U, 0x00f5U, 0x00f6U, 0x00f7U,
  0x00f8U, 0x0173U, 0x00faU, 0x00fbU, 0x00fcU, 0x0169U, 0x016bU, 0x02d9U,
};

/*
 * @brief ISO-8859-6 to UNICODES LookUp Table.
 */

 static const uint16_t systemstring_8859_6_table[96] =
{
  0x00a0U, 0xfffdU, 0xfffdU, 0xfffdU, 0x00a4U, 0xfffdU, 0xfffdU, 0xfffdU,
  0xfffdU, 0xfffdU, 0xfffdU, 0xfffdU, 0x060cU, 0x00adU, 0xfffdU, 0xfffdU,
  0xfffdU, 0xfffdU, 0xfffdU, 0xfffdU, 0xfffdU, 0xfffdU, 0xfffdU, 0xfffdU,
  0xfffdU, 0xfffdU, 0xfffdU, 0x061bU, 0xfffdU, 0xfffdU, 0xfffdU, 0x061fU,
  0xfffdU, 0x0621U, 0x0622U, 0x0623U, 0x0624U, 0x0625U, 0x0626U, 0x0627U,
  0x0628U, 0x0629U, 0x062aU, 0x062bU, 0x062cU, 0x062dU, 0x062eU, 0x062fU,
  0x0630U, 0x0631U, 0x0632U, 0x0633U, 0x0634U, 0x0635U, 0x0636U, 0x0637U,
  0x0638U, 0x0639U, 0x063aU, 0xfffdU, 0xfffdU, 0xfffdU, 0xfffdU, 0xfffdU,
  0x0640U, 0x0641U, 0x0642U, 0x0643U, 0x0644U, 0x0645U, 0x0646U, 0x0647U,
  0x0648U, 0x0649U, 0x064aU, 0x064bU, 0x064cU, 0x064dU, 0x064eU, 0x064fU,
  0x0650U, 0x0651U, 0x0652U, 0xfffdU, 0xfffdU, 0xfffdU, 0xfffdU, 0xfffdU,
  0xfffdU, 0xfffdU, 0xfffdU, 0xfffdU, 0xfffdU, 0xfffdU, 0xfffdU, 0xfffdU,
};

/*
 * @brief ISO-8859-8 to UNICODES LookUp Table.
 */

 static const uint16_t systemstring_8859_8_table[96] =
{

  0x00a0U, 0xfffdU, 0x00a2U, 0x00a3U, 0x00a4U, 0x00a5U, 0x00a6U, 0x00a7U,
  0x00a8U, 0x00a9U, 0x00d7U, 0x00abU, 0x00acU, 0x00adU, 0x00aeU, 0x00afU,
  0x00b0U, 0x00b1U, 0x00b2U, 0x00b3U, 0x00b4U, 0x00b5U, 0x00b6U, 0x00b7U,
  0x00b8U, 0x00b9U, 0x00f7U, 0x00bbU, 0x00bcU, 0x00bdU, 0x00beU, 0xfffdU,
  0xfffdU, 0xfffdU, 0xfffdU, 0xfffdU, 0xfffdU, 0xfffdU, 0xfffdU, 0xfffdU,
  0xfffdU, 0xfffdU, 0xfffdU, 0xfffdU, 0xfffdU, 0xfffdU, 0xfffdU, 0xfffdU,
  0xfffdU, 0xfffdU, 0xfffdU, 0xfffdU, 0xfffdU, 0xfffdU, 0xfffdU, 0xfffdU,
  0xfffdU, 0xfffdU, 0xfffdU, 0xfffdU, 0xfffdU, 0xfffdU, 0xfffdU, 0x2017U,
  0x05d0U, 0x05d1U, 0x05d2U, 0x05d3U, 0x05d4U, 0x05d5U, 0x05d6U, 0x05d7U,
  0x05d8U, 0x05d9U, 0x05daU, 0x05dbU, 0x05dcU, 0x05ddU, 0x05deU, 0x05dfU,
  0x05e0U, 0x05e1U, 0x05e2U, 0x05e3U, 0x05e4U, 0x05e5U, 0x05e6U, 0x05e7U,
  0x05e8U, 0x05e9U, 0x05eaU, 0xfffdU, 0xfffdU, 0x200eU, 0x200fU, 0xfffdU,
};
#endif /* SYSTEMSTRING_ISO_8859_SUPPORT */

static const uint16_t systemstring_iso6937_table[96]=
{
	/*0xa0*/
	0x00a0U,	0x00a1U,	0x00a2U,	0x00a3U,	0x20acU,	0x00a5U,	0xfffdU,	0x00a7U,
	0x00a8U,	0x2018U,	0x201cU,	0x00abU,	0x2190U,	0x2191U,	0x2192U,	0x2193U,
	/*0xb0*/
	0x00b0U,	0x00b1U,	0x00b2U,	0x00b3U,	0x00d7U,	0x00b5U,	0x00b6U,	0x00b7U,
	0x00f7U,	0x002cU,	0x201dU,	0x00bbU,	0x00bcU,	0x00bdU,	0x00beU,	0x00bfU,
	/*0xc0*/
	0xfffdU,	0x0300U,	0x0301U,	0x0302U,	0x0303U,	0x0304U,	0x0306U,	0x0307U,
	0x0308U,	0xfffdU,	0x030aU,	0x00b8U,	0xfffdU,	0x02baU,	0x0328U,	0x030cU,
	/*0xd0*/
	0x02c9U,	0x00b9U,	0x00aeU,	0x00a9U,	0x2142U,	0x266aU,	0x00acU,	0x00a6U,
	0xfffdU,	0xfffdU,	0xfffdU,	0xfffdU,	0x215bU,	0x215cU,	0x215dU,	0x215eU,
	/*0xe0*/
	0x03a9U,	0x00c6U,	0x00d0U,	0x00aaU,	0x0126U,	0xfffdU,	0x0132U,	0x013fU,
	0x0141U,	0x00d8U,	0x0152U,	0x00baU,	0x00deU,	0x0166U,	0x014aU,	0x0149U,
	/*0xf0*/
	0x0138U,	0x0153U,	0x0111U,	0x00f0U,	0x0127U,	0x02e5U,	0x0133U,	0x0140U,
	0x0142U,	0x00f8U,	0x0153U,	0x00dfU,	0x00feU,	0x0167U,	0x014bU,	0x00ffU,
};

extern bool g_support_shekel_mapping;

/*----------------------------------------*Functions*---------------------------------------------*/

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

bool SYSTEMSTRING_ConvertToiso6937(uint8_t * dest,
							const uint8_t * src,
							uint16_t maxLength,
							uint16_t byteLen,
							uint32_t * actualLength,
							SYSTEMSTRING_Encoding curenc)
{
	pConvFunc funcptr = NULL ;
	uint16_t sIndex = 0U;
	uint16_t dIndex = 0U;
	uint16_t rv = 0U,count;
	uint32_t wc;
	uint16_t srcbytes = 0U;
	bool is_valid=false;

	/*Get Conversion function pointer*/
	(void )SYSTEMSTRING_getmbtowcFuncPointer(&funcptr,curenc);
	if( funcptr != NULL )
	{
		srcbytes = byteLen;
		/*In while loop we will just get corresponding Unicode character
		 * and convert it to ISO-6937 format. */
		while(( sIndex < byteLen) && (dIndex < maxLength))
		{
			/*In case some invalid characters occur we stop further processing and return false.*/
			rv = (*funcptr)(&wc,&src[sIndex],srcbytes);

			if((true==g_support_shekel_mapping)&&((uint16_t)wc==SHEKEL_CURRENCY_CHARACTER))
			{
				wc=DOLLAR_CURRENCY_CHARACTER;
			}

			is_valid=false;
			if( ( rv != SYSTEMSTRING_ERR_INVALID ) &&(rv != SYSTEMSTRING_ERR_NO_DATA )&&((uint16_t)wc!=INVALID_BYTE_VALUE))
			{
				sIndex += rv;

				if((uint16_t)wc<0x007fU)
				{
					dest[dIndex++]=(uint8_t)((uint16_t)wc&0x00ffU);
					is_valid=true;
				}
				else
				{
					for(count=0U;count<96U;count++)
					{
						if( (uint16_t)wc==systemstring_iso6937_table[count])
						{
							dest[dIndex++]=(uint8_t)count+0xa0U;
							is_valid=true;
							break;
						}
					}
					if(is_valid==false)
						{
							break;
						}
				}
			}
			else
			{
					break;
			}
			srcbytes = (byteLen - sIndex);
		}
		*actualLength = dIndex;
	}
	if(is_valid==false)
	{
			return false;
	}
	return true;
}


#ifdef SYSTEMSTRING_ISO_8859_SUPPORT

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


bool SYSTEMSTRING_ConvertToiso8859_4(uint8_t * dest,
							const uint8_t * src,
							uint16_t maxLength,
							uint16_t byteLen,
							uint32_t * actualLength,
							SYSTEMSTRING_Encoding curenc)
{
	pConvFunc funcptr = NULL ;
	uint16_t sIndex = 0U;
	uint16_t dIndex = 0U;
	uint16_t rv = 0U,count;
	uint32_t wc;
	uint16_t srcbytes = 0U;
	bool is_valid=false;

	/*Get Conversion function pointer*/
	(void )SYSTEMSTRING_getmbtowcFuncPointer(&funcptr,curenc);
	if( funcptr != NULL )
	{
		srcbytes = byteLen;

		/*In while loop we will just get corresponding Unicode character
		 * and convert it to ISO-8859-4 format. */
		while(( sIndex < byteLen) && (dIndex < maxLength))
		{
			/*In case some invalid characters occur we stop further processing and return false.*/
			rv = (*funcptr)(&wc,&src[sIndex],srcbytes);

			if((true==g_support_shekel_mapping)&&((uint16_t)wc==SHEKEL_CURRENCY_CHARACTER))
			{
				wc=DOLLAR_CURRENCY_CHARACTER;
			}

			is_valid=false;
			if( ( rv != SYSTEMSTRING_ERR_INVALID ) && (rv != SYSTEMSTRING_ERR_NO_DATA ) && ((uint16_t)wc!=INVALID_BYTE_VALUE))
			{
				sIndex += rv;
				if((uint16_t)wc<0x007fU)
				{
					dest[dIndex++]=(uint8_t)((uint16_t)wc&0x00ffU);
					is_valid=true;
				}
				else
				{
					for(count=0U;count<96U;count++)
					{
						if((uint16_t)wc==systemstring_8859_4_table[count])
						{
								dest[dIndex++]=(uint8_t)count+0xa0U;
								is_valid=true;
								break;
						}
					}
					if(is_valid==false)
					{
							break;
					}
				}
			}
			else
			{
					break;
			}
			srcbytes = (byteLen - sIndex);
		}
		*actualLength = dIndex;
	}
	if(is_valid==false)
	{
		return false;
	}
	return true;

}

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
bool SYSTEMSTRING_ConvertToiso8859_5(uint8_t * dest,
							const uint8_t * src,
							uint16_t maxLength,
							uint16_t byteLen,
							uint32_t * actualLength,
							SYSTEMSTRING_Encoding curenc)
{
	pConvFunc funcptr = NULL ;
	uint16_t sIndex = 0U;
	uint16_t dIndex = 0U;
	uint16_t rv = 0U;
	uint32_t wc;
	uint16_t srcbytes = 0U;
	bool is_invalid=false;

	/*Get Conversion function pointer*/
	(void )SYSTEMSTRING_getmbtowcFuncPointer(&funcptr,curenc);
	if( funcptr != NULL )
	{
		srcbytes = byteLen;

		/*In while loop we will just get corresponding Unicode character
		 * and convert it to ISO-8859-5 format. */
		while(( sIndex < byteLen) && (dIndex < maxLength))
		{
			/*In case some invalid characters occur we stop further processing and return false.*/
			rv = (*funcptr)(&wc,&src[sIndex],srcbytes);

			if((true==g_support_shekel_mapping)&&((uint16_t)wc==SHEKEL_CURRENCY_CHARACTER))
			{
				wc=DOLLAR_CURRENCY_CHARACTER;
			}

			if( ( rv != SYSTEMSTRING_ERR_INVALID ) && (rv != SYSTEMSTRING_ERR_NO_DATA ) && ((uint16_t)wc!=INVALID_BYTE_VALUE))
			{
				sIndex += rv;
				if(((uint16_t)wc<0x007fU)||((uint16_t)wc==0x00a0U)||((uint16_t)wc==0x00adU))
				{
					dest[dIndex++]=(uint8_t)((uint16_t)wc&0x00ffU);
				}
				else if(((uint16_t)wc>0x0400U)&&((uint16_t)wc<0x0460U))
				{
					dest[dIndex++]=(uint8_t)((wc-0x0400U)+0x00a0U);
				}
				else
					{
						switch((uint16_t)wc)
						{
							case 0x2116:	dest[dIndex++]=0xf0U;
							break;
							case 0x00a7:	dest[dIndex++]=0xfdU;
							break;
							default: 	is_invalid=true;
							break;
						}
					}
			}
			else
			{
					is_invalid=true;
					break;
			}
			srcbytes = (byteLen - sIndex);
		}
		*actualLength = dIndex;
	}
	else
	{
		is_invalid=true;
	}
	if(is_invalid==true)
		{
			return false;
		}

	return true;
}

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


bool SYSTEMSTRING_ConvertToiso8859_6(uint8_t * dest,
							const uint8_t * src,
							uint16_t maxLength,
							uint16_t byteLen,
							uint32_t * actualLength,
							SYSTEMSTRING_Encoding curenc)
{
	pConvFunc funcptr = NULL ;
	uint16_t sIndex = 0U;
	uint16_t dIndex = 0U;
	uint16_t rv = 0U;
	uint32_t wc;
	uint16_t srcbytes = 0U;
	uint16_t temp;
	bool is_invalid=false;

	/*Get Conversion function pointer*/
	(void )SYSTEMSTRING_getmbtowcFuncPointer(&funcptr,curenc);
	if( funcptr != NULL )
	{
		srcbytes = byteLen;

		/*In while loop we will just get corresponding Unicode character
		 * and convert it to ISO-8859-6 format. */
		while(( sIndex < byteLen) && (dIndex < maxLength))
		{
			/*In case some invalid characters occur we stop further processing and return false.*/
			rv = (*funcptr)(&wc,&src[sIndex],srcbytes);

			if((true==g_support_shekel_mapping)&&((uint16_t)wc==SHEKEL_CURRENCY_CHARACTER))
			{
				wc=DOLLAR_CURRENCY_CHARACTER;
			}

			if( ( rv != SYSTEMSTRING_ERR_INVALID ) && (rv != SYSTEMSTRING_ERR_NO_DATA ) && ((uint16_t)wc!=INVALID_BYTE_VALUE))
			{
				sIndex += rv;
				if(((uint16_t)wc<0x007fU)||((uint16_t)wc==0x00a0U)||((uint16_t)wc==0x00adU)||((uint16_t)wc==0x00a4U))
				{
					dest[dIndex++]=(uint8_t)((uint16_t)wc&0x00ffU);
				}
				else if(((uint16_t)wc>0x0600U)&&((uint16_t)wc<0x0653U))
				{
					temp=(uint16_t)(wc-0x0600U);
					if((temp<96U)&&(systemstring_8859_6_table[temp]!=INVALID_BYTE_VALUE))
					{
						dest[dIndex++]=(uint8_t)temp+0xa0U;
					}
				}
				else
					{
						is_invalid=true;
						break;
					}
			}
			else
			{
				is_invalid=true;
				break;
			}
			srcbytes = (byteLen - sIndex);

		}
		*actualLength = dIndex;
	}
	else
	{
		is_invalid=true;
	}
	if(is_invalid==true)
		{
			return false;
		}
	return true;
}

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

bool SYSTEMSTRING_ConvertToiso8859_8(uint8_t * dest,
							const uint8_t * src,
							uint16_t maxLength,
							uint16_t byteLen,
							uint32_t * actualLength,
							SYSTEMSTRING_Encoding curenc)
{
	pConvFunc funcptr = NULL ;
	uint16_t sIndex = 0U;
	uint16_t dIndex = 0U;
	uint16_t rv = 0U;
	uint32_t wc,temp;
	uint16_t srcbytes = 0U;
	bool is_invalid=false;

	/*Get Conversion function pointer */
	(void )SYSTEMSTRING_getmbtowcFuncPointer(&funcptr,curenc);
	if( funcptr != NULL )
	{
		srcbytes = byteLen;

		/*In while loop we will just get corresponding Unicode character
		 * and convert it to ISO-8859-8 format. */
		while(( sIndex < byteLen) && (dIndex < maxLength))
		{
			/*In case some invalid characters occur we stop further processing and return false.*/
			rv = (*funcptr)(&wc,&src[sIndex],srcbytes);

			if((true==g_support_shekel_mapping)&&((uint16_t)wc==SHEKEL_CURRENCY_CHARACTER))
			{
				wc=DOLLAR_CURRENCY_CHARACTER;
			}

			if( ( rv != SYSTEMSTRING_ERR_INVALID ) && (rv != SYSTEMSTRING_ERR_NO_DATA )
				&& ((uint16_t)wc!=0x00aaU)&&((uint16_t)wc!=0x00afU)
				&&((uint16_t)wc!=0x00baU)&&((uint16_t)wc!=0x00dfU))
			{
				sIndex += rv;
				temp=wc-0x00a0U;
				if((uint16_t)wc<0x007fU)
				{
					dest[dIndex++]=(uint8_t)((uint16_t)wc&0x00ffU);
				}
				else if(((uint16_t)wc>=0x00a0U)&&((uint16_t)wc<0x00bfU)&&
					(temp<96U)&&(systemstring_8859_8_table[temp]!=INVALID_BYTE_VALUE))
				{
					dest[dIndex++]=(uint8_t)((uint16_t)wc&0x00ffU);

				}
				else if(((uint16_t)wc>0x05cfU)&&((uint16_t)wc<0x05ebU))
				{
					dest[dIndex++]=(uint8_t)((wc-0x05d0U)+0x00e0U);
				}
				else
				{
					switch((uint16_t)wc)
					{
						case 0x00d7U:	dest[dIndex++]=0xaaU;
						break;
						case 0x203eU:	dest[dIndex++]=0xafU;
						break;
						case 0x00f7U:	dest[dIndex++]=0xbaU;
						break;
						case 0x2017U:	dest[dIndex++]=0xdfU;
						break;
						default: 	is_invalid=true;
						break;
					}
					if(is_invalid==true)
					{
						break;
					}
				}
			}
			else
			{
				is_invalid=true;
				break;
			}
			srcbytes = (byteLen - sIndex);

		}
		*actualLength = dIndex;
	}
	else
	{
		is_invalid=true;
	}
	if(is_invalid==true)
	{
			return false;
	}
	return true;
}

/*@brief UTF-8/UTF-16 to ISO-8859-9 .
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

bool SYSTEMSTRING_ConvertToiso8859_9(uint8_t * dest,
							const uint8_t * src,
							uint16_t maxLength,
							uint16_t byteLen,
							uint32_t * actualLength,
							SYSTEMSTRING_Encoding curenc)
{
	pConvFunc funcptr = NULL ;
	uint16_t sIndex = 0U;
	uint16_t dIndex = 0U;
	uint16_t rv = 0U;
	uint32_t wc;
	uint16_t srcbytes = 0U;
	bool is_invalid=false;

	/*Get Conversion function pointer*/
	(void )SYSTEMSTRING_getmbtowcFuncPointer(&funcptr,curenc);
	if( funcptr != NULL )
	{
		srcbytes = byteLen;

		/*In while loop we will just get corresponding Unicode character
		 * and convert it to ISO-8859-9 format. */
		while(( sIndex < byteLen) && (dIndex < maxLength))
		{
			/*In case some invalid characters occur we stop further processing and return false.*/
			rv = (*funcptr)(&wc,&src[sIndex],srcbytes);
			if( ( rv != SYSTEMSTRING_ERR_INVALID ) && (rv != SYSTEMSTRING_ERR_NO_DATA )
				&&((uint16_t)wc!=INVALID_BYTE_VALUE)
				&&((uint16_t)wc!=0x00ddU)&&((uint16_t)wc!=0x00deU)
				&&((uint16_t)wc!=0x00f0U)&&((uint16_t)wc!=0x00fdU)
				&&((uint16_t)wc!=0x00feU)&&((uint16_t)wc!=0x00d0U))
			{
				sIndex += rv;
				if((((uint16_t)wc>0x0019U)&&((uint16_t)wc<0x007fU))||(((uint16_t)wc>0x009fU)&&((uint16_t)wc<=0x00ffU)))
				{
					dest[dIndex++]=(uint8_t)((uint16_t)wc&0x00ffU);
				}
				else
				{
					switch((uint16_t)wc)
					{
						case 0x011eU:	dest[dIndex++]=0xd0U;
						break;
						case 0x0130U:	dest[dIndex++]=0xddU;
						break;
						case 0x015eU:	dest[dIndex++]=0xdeU;
						break;
						case 0x011fU:	dest[dIndex++]=0xf0U;
						break;
						case 0x0131U:	dest[dIndex++]=0xfdU;
						break;
						case 0x015fU:	dest[dIndex++]=0xfeU;
						break;
						default: 	is_invalid=true;
						break;
					}
					if(is_invalid==true)
					{
						break;
					}
				}
			}
			else
			{
				is_invalid=true;
				break;
			}
			srcbytes = (byteLen - sIndex);

		}
		*actualLength = dIndex;
	}
	if(is_invalid==true)
	{
			return false;
	}
	return true;
}
#endif /* SYSTEMSTRING_ISO_8859_SUPPORT */

bool SYSTEMSTRING_GetBytesCountUTFtoiso(const uint8_t * str, SYSTEMSTRING_Encoding curenc, uint16_t * byteLength)
{
	uint32_t wc = 0U;
	uint16_t count;
	uint16_t rv ;
	uint16_t nbytes = 0U;
	pConvFunc pfunc = NULL;
	bool is_invalid=false;

	/*Get Byte count */
	/* Convert native encodings into unicode*/
	(void)SYSTEMSTRING_getmbtowcFuncPointer( &pfunc,curenc);
	if( pfunc != NULL )
	{
		for( count = 0U; count < *byteLength ; )
		{
			rv = pfunc(&wc,&str[count],(uint16_t)(*byteLength - count));
			if ( (rv != SYSTEMSTRING_ERR_INVALID) && ( rv != SYSTEMSTRING_ERR_NO_DATA )&& ((uint16_t)wc!=INVALID_BYTE_VALUE))
			{
				nbytes+=1U;
				count += rv;
			}
			else
			{
				is_invalid=true;
				break;
			}
		}
		*byteLength = nbytes;
	}
	else
	{
		is_invalid=true;
	}

	if(is_invalid==true)
	{
		return false;
	}

	return true;
}

