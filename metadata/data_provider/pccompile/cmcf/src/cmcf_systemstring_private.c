/*
    Copyright (c) NDS Limited 2006

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/



#include <stdint.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>
#include <stddef.h>
#include <assert.h>
#include <errno.h>

#include "systemstring.h"
#include "systemconfig.h"
#include "memman_api.h"
#include "systemstring_private.h"
#include "systemstring_conv.h"
#include "systemstring_base64.h"



#define SYSTEMSTRING_CONTROLCODES_MAX 50U
/* @brief Encodings LookUP Table, values corresponds to SYSTEMSTRING_Encodings enumeration.*/
static uint8_t const gaEncoding[2][22] =
                {
                    {0U,5U,6U,7U,8U,9U,10U,11U,12U,13U,14U,15U,0U,17U,18U,19U,20U,0U,0U,0U,0U,0U},
                    {0U,9U,10U,11U,12U,13U,14U,15U,16U,17U,18U,19U,0U,0U,0U,0U,0U,20U,23U,24U,21U,22U}
                };

extern MEMMAN_API_MemoryPoolHandle *SYSTEMSTRING_PoolHandle;
uint16_t SYSTEMSTRING_GetControlCodesByteLength(   uint8_t *str,SYSTEMSTRING_StringType strtype,
                                                   uint16_t byteLength );

bool SYSTEMSTRING_searchControlCodes( const uint8_t *str,
                                      SYSTEMSTRING_StringType strtype,
                                      uint16_t aIndex,
                                      const uint16_t *pbyteLength,
                                      struct SYSTEMSTRING_CtrlSearchResult *pctrl);


/*----------------------------------------*Functions*---------------------------------------------*/

/*brief get the particular encoding from the table(enum)*/
 bool SYSTEMSTRING_GetEncodingFromString( const uint8_t *str ,SYSTEMSTRING_Encoding *plocalencoding)
{
    uint8_t index_enc = 0U;
    if( 0x10U == str[0] )
    {
        if(( str[2] <= 0x0FU ) && ( str[2] > 0x0U ) )
        {
            index_enc = (uint8_t)str[2];
            *plocalencoding = ( SYSTEMSTRING_Encoding )gaEncoding[0][index_enc];
        }
    }
    else if ( 0x20U <=  str[0] )
    {
        *plocalencoding = SYSTEMSTRING_ENCODING_ISO_6937_DVB;
    }
    else if ( (str[0] < 0x16U) && (str[0] > 0x00U ))
    {
        if( !((str[0] >= 0x0cU) && (str[0] <= 0x0fU)) )
        {
            index_enc = str[0];
            *plocalencoding = ( SYSTEMSTRING_Encoding )gaEncoding[1][index_enc];
        }
    }
    else
    {
        return false;
    }
    if( *plocalencoding == SYSTEMSTRING_ENCODING_DVB )
    {
        return false;
    }
    return true;
}


/*@brief Get total number of control bytes present in string.

DVB control codes are transmitted with ordinary strings, which are used for
many purposes like emphasizing part of string etc.

Below table shows various control codes and their purpose
--------------------------------------------------------------------
One byte            UTF-8 Encoded          Description
Control code        Control code
--------------------------------------------------------------------

0x86                0xC2 0x86              character emphasis on
0x87                0xC2 0x87              character emphasis off

--------------------------------------------------------------------
Two byte            UTF-8 Encoded          Description
Control code        Control code


0xE086              0xEE 82 0x86          character emphasis on
0xE087              0xEE 82 0x87          character emphasis off

-----------------------------------------------------------------------
*/
 uint16_t SYSTEMSTRING_GetControlCodesByteLength(   uint8_t *str,
                                                       SYSTEMSTRING_StringType strtype,
                                                       uint16_t byteLength)
{
    uint16_t byte_index = 0U;
    uint16_t bytes = 0U;

    while( byte_index < byteLength )
    {
		if(str[byte_index] == 0x8aU)
		{
			str[byte_index] = 0x0aU;
		}

		if((str[byte_index]>=0x80U)&&(str[byte_index]<=0x9FU))
        {
            if( ( strtype == SYSTEMSTRING_UTF8_STRING ))
            {
                /*index checking is done to avoid array overflow*/
                if( ( (byte_index>1U) && (str[byte_index - 1U] == 0x82U) && (str[byte_index-2U] == 0xEEU) )
                    || ( (byte_index > 0U ) && (str[byte_index-1U] == 0xC2U)))
                {
                    bytes += ((str[byte_index-1U] == 0xC2U)?2U:3U);
                }
            }
            else if( (strtype == SYSTEMSTRING_MB_CHAR_STRING) && (byte_index!=0U))
            {
                if( (str[byte_index-1U] == 0xE0U ) )
                {
                    bytes += 2U;
                }
            }
            else
            {
                bytes += 1U;
            }
        }

        byte_index++;
    }
    return bytes;
}


/* @brief search control ON and Control OFF codes and return
    index,control code type and number of bytes taken by control code.

Below table shows control codes and their purpose.
--------------------------------------------------------------------
One byte            UTF-8 Encoded          Description
Control code        Control code
--------------------------------------------------------------------

0x86                0xC2 0x86              character emphasis on
0x87                0xC2 0x87              character emphasis off

--------------------------------------------------------------------
Two byte            UTF-8 Encoded          Description
Control code        Control code


0xE086              0xEE 0x82 0x86        character emphasis on
0xE087              0xEE 0x82 0x87        character emphasis off

-----------------------------------------------------------------------

*/
 bool SYSTEMSTRING_searchControlCodes(const uint8_t *str,
                                    SYSTEMSTRING_StringType strtype,
                                    uint16_t aIndex,
                                    const uint16_t *pbyteLength,
                                    struct SYSTEMSTRING_CtrlSearchResult *pctrl)
{
    uint16_t byte_index = aIndex;
    struct SYSTEMSTRING_CtrlSearchResult ctrlresult = {0U,0U,0U};

    while( byte_index < *pbyteLength )
    {
		if((str[byte_index]>=0x80U)&&(str[byte_index]<=0x9FU)) 
        {
            if( ( strtype == SYSTEMSTRING_UTF8_STRING ) )
            {
                /* index checking is done to avoid array overflow.*/
                /* Check control codes for UTF8 stream mentioned in above table.*/
                if( ( (byte_index>1U) && (str[byte_index- 1U] == 0x82U) && (str[byte_index-2U] == 0xEEU) )
                    || ( (byte_index > 0U ) && (str[byte_index-1U] == 0xC2U)))
                {
                    ctrlresult.index = ( str[byte_index-1U] == 0xC2U)?(byte_index - 1U):(byte_index-2U);
                    ctrlresult.ctrlType = (uint16_t)((str[byte_index] == 0x86U)?SYSTEMSTRING_CON:SYSTEMSTRING_COFF);
                    ctrlresult.nbbytes = ((str[byte_index-1U] == 0xC2U)?2U:3U);
                    break;
                }
            }
            else if( (strtype == SYSTEMSTRING_MB_CHAR_STRING) && (byte_index!=0U))
            {
                /* Check control codes for 2 byte character stream mentioned in above table.*/
                if( (str[byte_index-1U] == 0xE0U) )
                {
                    ctrlresult.index = (byte_index - 1U);
                    ctrlresult.ctrlType = (uint16_t)((str[byte_index] == 0x86U)?SYSTEMSTRING_CON:SYSTEMSTRING_COFF);
                    ctrlresult.nbbytes = 2U;
                    break;
                }
            }
            else
            {
                /* Check control codes for 1 byte character stream mentioned in above table.*/
                ctrlresult.index = byte_index;
                ctrlresult.ctrlType = (uint16_t)((str[byte_index] == 0x86U)?SYSTEMSTRING_CON:SYSTEMSTRING_COFF);
                ctrlresult.nbbytes = 1U;
                break;
            }
        }
        byte_index++;
    }

	if( (str[byte_index] != 0x86U) && (str[byte_index] != 0x87U) )
	{
		ctrlresult.ctrlType = 0U;
	}

    if( byte_index == *pbyteLength)
    {
        return false;
    }
    *pctrl = ctrlresult;
    return true;
}


/* @brief Get String WithOut Control Codes and create (con , coff ) pairs.*/
 bool SYSTEMSTRING_GetStringWithOutControlCodes( uint8_t *encodedString,
                            uint8_t **pstr,
                            uint16_t *pbyteLength,
                            SYSTEMSTRING_StringType streamtype,
                            SYSTEMSTRING_CtrlCodePair **pCtrlPts,
                            uint16_t *nbCodepts)
{
    uint8_t *str = NULL;
    uint16_t count = 0U;
    uint16_t destByteLength = 0U;
    uint16_t a_on[SYSTEMSTRING_CONTROLCODES_MAX],a_off[SYSTEMSTRING_CONTROLCODES_MAX];
    uint16_t icon = 0U , icoff = 0U ,byte_index = 0U,offset = 0U;
    uint16_t nb_pairs = 0U;
    uint16_t i,k;
    SYSTEMSTRING_CtrlCodePair ctrlpts[SYSTEMSTRING_CONTROLCODES_MAX];
    struct SYSTEMSTRING_CtrlSearchResult ctrlres;

    memset(a_on,0,SYSTEMSTRING_CONTROLCODES_MAX);
    memset(a_off,0,SYSTEMSTRING_CONTROLCODES_MAX);
    memset(ctrlpts,0,(SYSTEMSTRING_CONTROLCODES_MAX * sizeof(SYSTEMSTRING_CtrlCodePair)));

    /*Get total number of control code bytes*/
    count = SYSTEMSTRING_GetControlCodesByteLength(encodedString,streamtype,*pbyteLength);
    destByteLength = *pbyteLength - count;
    str = (uint8_t *) MEMMAN_API_AllocStaticP(SYSTEMSTRING_PoolHandle,(uint32_t)destByteLength);
    if( str == NULL )
    {
        *pstr = NULL;
        return false;
    }
    count = 0U;
    for( byte_index = 0U ; byte_index < *pbyteLength;)
    {
        if( true == SYSTEMSTRING_searchControlCodes(encodedString,streamtype,byte_index,pbyteLength,&ctrlres))
        {
            if( ctrlres.ctrlType == (uint16_t)SYSTEMSTRING_CON )
            {
                a_on[icon++] =  (ctrlres.index  - count);
            }
            else if( ctrlres.ctrlType == (uint16_t)SYSTEMSTRING_COFF )
            {
                a_off[icoff++] = (ctrlres.index  - count) - 1U;
            }
            else
            {
                /* misra */
            }
            if( byte_index == ctrlres.index )
            {
                byte_index += ctrlres.nbbytes;
                count+= ctrlres.nbbytes;
            }
            else
            {
                (void)memcpy((str + offset),(encodedString+byte_index),(size_t)((uint32_t)(ctrlres.index)-byte_index));
                count += ctrlres.nbbytes;
                offset += (ctrlres.index - byte_index);
                byte_index =  (ctrlres.index + ctrlres.nbbytes );
            }
        }
        else
        {
            /* cpy all data after last control code found*/
            (void)memcpy( (str+offset),(encodedString+byte_index),(size_t)((uint32_t)(*pbyteLength )- byte_index));
            break;
        }
    }

    /** we create pairs (c_on,c_off) which are valid,
        incase if control codes does not appear corectly ( ON, OFF )
        we will consider first ON and first OFF as valid control codes.
     **/

    for( (i = 0U),(k = 0U);((i < icon) && (k < icoff));)
    {
        /* ON should be first,if OFF appears first we ignore them.*/
        if( ( a_on[i] <= a_off[k] ))
        {
            /* After first ON, if there are many ON codes before first
                OFF code, we ignore all of them.*/
            if( (k != 0U ) && ( a_on[i] < a_off[k-1U]))
            {
                i++;
            }
            else
            {
                /*store valid codes*/
                ctrlpts[i].i_con = a_on[i];
                ctrlpts[i].i_coff = a_off[k];
                i++; k++;
                nb_pairs++;
            }
        }
        else
        {
            k++;
        }
    }

    if( nb_pairs != 0U )
    {
        *pCtrlPts = (SYSTEMSTRING_CtrlCodePair *) MEMMAN_API_AllocStaticP(SYSTEMSTRING_PoolHandle,\
                                                    ((sizeof(SYSTEMSTRING_CtrlCodePair)) * (uint32_t)nb_pairs ));
        if( *pCtrlPts != NULL )
        {
            (void)memcpy(*pCtrlPts,ctrlpts,(sizeof(SYSTEMSTRING_CtrlCodePair) * nb_pairs ));
        }
        else
        {
            return false;
        }
    }
    *pbyteLength = destByteLength;
    *nbCodepts = nb_pairs;
    *pstr = str;
    return true;
}


/*brief get the no bytes required for requested encoding*/
 bool  SYSTEMSTRING_GetBytesCount(
                                    const uint8_t *str,
                                    SYSTEMSTRING_Encoding curenc,
                                    SYSTEMSTRING_Encoding reqenc,
                                    uint16_t byteLen,
                                    uint32_t *actualLen
                                 )
{
	uint32_t temp_bytelen = 0U;

    SYSTEMSTRING_StringType strtype = SYSTEMSTRING_getstringtype(curenc);

    if( ( str != NULL ) && ( byteLen != 0U ) )
    {
        switch(reqenc)
        {
            case  SYSTEMSTRING_ENCODING_UNCHANGED:
                /*If Request encoding type is unchanged return byteLength.*/
                 *actualLen = byteLen;
            break;
            case  SYSTEMSTRING_ENCODING_UTF8:
                if( strtype != SYSTEMSTRING_UTF8_STRING  )
                {
                /*Get Length need to store bytes after converting them to UTF8.*/
                #if !defined(SYSTEMSTRING_REMOVE_UTF8_10646_1_SUPPORT) &&\
                !defined(SYSTEMSTRING_REMOVE_UTF8_SUPPORT)
                    (void)SYSTEMSTRING_GetBytesCountDVBtoUTF8(str,curenc,&byteLen);
                #else
                byteLen = 0U;
                #endif
                }
                /*If Request type and current encoding are UTF8, return byteLength.*/
                *actualLen =  byteLen;
            break;
            case  SYSTEMSTRING_ENCODING_UTF16:
                if(strtype  == SYSTEMSTRING_UTF8_STRING )
                {
                /*if Requested is UTF16 ,but string is of type UTF8, convert it to UCS(BMP) */
                #if !defined(SYSTEMSTRING_REMOVE_UTF8_10646_1_SUPPORT)&& !defined(SYSTEMSTRING_REMOVE_UTF8_SUPPORT)
                    (void)SYSTEMSTRING_GetBytesCountUTF8toUCS(str,&byteLen);
                #else
                byteLen = 0U;
                #endif
                }
            /* we need two bytes to store each character in BMP plane as per UTF16*/
                *actualLen = (( strtype == SYSTEMSTRING_SB_CHAR_STRING)?((uint32_t)byteLen * 2U):(uint32_t)(byteLen));
            break;
		case  SYSTEMSTRING_ENCODING_ASCII:
		    temp_bytelen = (uint32_t)byteLen;
			(void)SYSTEMSTRING_GetBytesCountBase64ToASCII(str, &temp_bytelen);    
			*actualLen = temp_bytelen;

		break;
		case  SYSTEMSTRING_ENCODING_BASE64:
		    temp_bytelen = (uint32_t)byteLen;
			(void)SYSTEMSTRING_GetBytesCountASCIIToBase64(&temp_bytelen);
			*actualLen = temp_bytelen;

		break;
		case SYSTEMSTRING_ENCODING_ISO_6937_DVB:
				(void)SYSTEMSTRING_GetBytesCountUTFtoiso(str,curenc,&byteLen);
				*actualLen = byteLen;
		break;	
		case SYSTEMSTRING_ENCODING_ISO_8859_4:
		#ifndef SYSTEMSTRING_REMOVE_SUPPORT_ISO_8859_4_SUPPORT
				(void)SYSTEMSTRING_GetBytesCountUTFtoiso(str,curenc,&byteLen);
				*actualLen = byteLen;
		#endif
		break;
		case SYSTEMSTRING_ENCODING_ISO_8859_5:
		#ifndef SYSTEMSTRING_REMOVE_SUPPORT_ISO_8859_5_SUPPORT
				(void)SYSTEMSTRING_GetBytesCountUTFtoiso(str,curenc,&byteLen);
				*actualLen = byteLen;
		#endif
		break;
		case SYSTEMSTRING_ENCODING_ISO_8859_6:
		#ifndef SYSTEMSTRING_REMOVE_SUPPORT_ISO_8859_6_SUPPORT
				(void)SYSTEMSTRING_GetBytesCountUTFtoiso(str,curenc,&byteLen);
				*actualLen = byteLen;
		#endif
		break;
		case SYSTEMSTRING_ENCODING_ISO_8859_8:
		#ifndef SYSTEMSTRING_REMOVE_SUPPORT_ISO_8859_8_SUPPORT
				(void)SYSTEMSTRING_GetBytesCountUTFtoiso(str,curenc,&byteLen);
				*actualLen = byteLen;
		#endif
		break;
		case SYSTEMSTRING_ENCODING_ISO_8859_9:
		#ifndef SYSTEMSTRING_REMOVE_SUPPORT_ISO_8859_9_SUPPORT
				(void)SYSTEMSTRING_GetBytesCountUTFtoiso(str,curenc,&byteLen);
				*actualLen = byteLen;
		#endif	
		break;
		case  SYSTEMSTRING_ENCODING_ISO_8859_1:
				if(curenc == SYSTEMSTRING_ENCODING_UTF8)
				{
					temp_bytelen = (uint32_t)byteLen;
					(void)SYSTEMSTRING_GetBytesCountUTF8ToLatin1(str, &temp_bytelen);
					*actualLen = temp_bytelen;
				}
		break;
            default:
            break;
        }
    }
    return true;
}

/*breif this will give the bytes in requested encoding format along with length*/
 bool SYSTEMSTRING_GetConvBytes(
                                        const struct SYSTEMSTRING_GetBytesInput *ptGbInput,
                                        uint32_t *actualLength
                                )
{
    uint8_t *src = NULL,*dest = NULL,*temp = NULL;
    uint16_t byteLen;
    uint16_t uiMinLength;
    uint16_t maxLength ,i = 0U;
    SYSTEMSTRING_StringType strtype = SYSTEMSTRING_getstringtype(ptGbInput->curenc);
    bool status = true;

    byteLen = ptGbInput->srcLength;
    maxLength = ptGbInput->maxLength;
    uiMinLength =  (uint16_t)((byteLen < maxLength)?byteLen:maxLength);
    dest = ptGbInput->dest;
    src = ptGbInput->src;
    *actualLength = 0U;

    if(  SYSTEMSTRING_ENCODING_ISO_6937_DVB == ptGbInput->curenc )
    {
        temp = (uint8_t *) MEMMAN_API_AllocStaticP(SYSTEMSTRING_PoolHandle,(uint32_t)byteLen);
        if( temp != NULL )
        {
            while(i < byteLen)
            {
                if( (ptGbInput->src[i] > 0xc0U) && (ptGbInput->src[i] <= 0xcfU))
                {
                    temp[i] = ptGbInput->src[i+1U];
                    temp[i+1U] = ptGbInput->src[i];
                    i += 2U;
                }
                else
                {
                    temp[i] = ptGbInput->src[i];
                    i++;
                }
            }
            src = temp;
        }
    }
    switch(ptGbInput->reqenc)
    {
       case SYSTEMSTRING_ENCODING_UNCHANGED:
            (void)memcpy(dest,src,(size_t)uiMinLength);
            *actualLength = uiMinLength;
            status = true;
        break;
        case SYSTEMSTRING_ENCODING_UTF8:
            if( strtype != SYSTEMSTRING_UTF8_STRING)
            {
            #if !defined(SYSTEMSTRING_REMOVE_UTF8_10646_1_SUPPORT)&&!defined(SYSTEMSTRING_REMOVE_UTF8_SUPPORT)
                status = SYSTEMSTRING_ConvertToUTF8(dest,src,maxLength,byteLen,actualLength,ptGbInput->curenc);
            #endif
            }
            else
            {
				(void)memcpy(dest,src,(size_t)uiMinLength);
				*actualLength = uiMinLength;
            }
        break;
        case SYSTEMSTRING_ENCODING_UTF16:
        #ifndef SYSTEMSTRING_REMOVE_SUPPORT_UTF16
            status = SYSTEMSTRING_ConvertToUTF16(dest,src,maxLength,byteLen,actualLength,ptGbInput->curenc);
        #endif
        break;
		case SYSTEMSTRING_ENCODING_ISO_8859_1:
			if(ptGbInput->curenc == SYSTEMSTRING_ENCODING_UTF8)
			{
				status = SYSTEMSTRING_ConvertUTF8ToLatin1(dest,src,maxLength,byteLen,actualLength);
			}
			else
			{
				status = false;
			}
		break;
	    case SYSTEMSTRING_ENCODING_ISO_6937_DVB:
			status = SYSTEMSTRING_ConvertToiso6937(dest,src,maxLength,byteLen,actualLength,ptGbInput->curenc);
		break;	
	    case SYSTEMSTRING_ENCODING_ISO_8859_4:
		#ifndef SYSTEMSTRING_REMOVE_SUPPORT_ISO_8859_4_SUPPORT
			status = SYSTEMSTRING_ConvertToiso8859_4(dest,src,maxLength,byteLen,actualLength,ptGbInput->curenc);
		#endif
		break;
	    case SYSTEMSTRING_ENCODING_ISO_8859_5:
		#ifndef SYSTEMSTRING_REMOVE_SUPPORT_ISO_8859_5_SUPPORT
			status = SYSTEMSTRING_ConvertToiso8859_5(dest,src,maxLength,byteLen,actualLength,ptGbInput->curenc);
		#endif
		break;
	    case SYSTEMSTRING_ENCODING_ISO_8859_6:
		#ifndef SYSTEMSTRING_REMOVE_SUPPORT_ISO_8859_6_SUPPORT
			status = SYSTEMSTRING_ConvertToiso8859_6(dest,src,maxLength,byteLen,actualLength,ptGbInput->curenc);
		#endif
		break;
	    case SYSTEMSTRING_ENCODING_ISO_8859_8:
		#ifndef SYSTEMSTRING_REMOVE_SUPPORT_ISO_8859_8_SUPPORT
			status = SYSTEMSTRING_ConvertToiso8859_8(dest,src,maxLength,byteLen,actualLength,ptGbInput->curenc);
		#endif
		break;
	    case SYSTEMSTRING_ENCODING_ISO_8859_9:
		#ifndef SYSTEMSTRING_REMOVE_SUPPORT_ISO_8859_9_SUPPORT
			status = SYSTEMSTRING_ConvertToiso8859_9(dest,src,maxLength,byteLen,actualLength,ptGbInput->curenc);
		#endif	
		break;
        default:
        break;
    }
    if(temp != NULL )
    {
        (void)MEMMAN_API_FreeStaticP(SYSTEMSTRING_PoolHandle, temp);
    }
    return status;
}

/*brief get the no of  diacratic charecters */
static uint16_t  SYSTEMSTRING_GetDiacriticsCount(const uint8_t *buf,uint16_t byteLength)
{
    uint16_t i;
    uint16_t count = 0U;
    for( i = 0U ; i < byteLength ; i++)
    {
        /*This is to get character Length, without Diacritics.*/
        if((buf[i] > 0xC0U )&&(buf[i] <= 0xCFU ))
        {
            count++;
        }
    }
    return count;
}
/*brief it will give no of charecters of corresponding encoding which is passed*/
bool     SYSTEMSTRING_GetCharCount  (
                                        const uint8_t *str,
                                        uint16_t byteLength,
                                        uint32_t *charLength,
                                        SYSTEMSTRING_Encoding enc
                                    )
{
    SYSTEMSTRING_StringType strType;
    uint16_t count;

    strType = SYSTEMSTRING_getstringtype(enc);
    *charLength = 0U;
    switch(strType)
    {
        case SYSTEMSTRING_SB_CHAR_STRING:
            count = 0U;
            if( enc == SYSTEMSTRING_ENCODING_ISO_6937_DVB )
            {
                count = SYSTEMSTRING_GetDiacriticsCount(str,byteLength);
            }
            *charLength = ((uint32_t)byteLength - (uint32_t)count);
        break;
        case SYSTEMSTRING_MB_CHAR_STRING:
            *charLength = ((uint32_t)byteLength/2U);
        break;
        case SYSTEMSTRING_UTF8_STRING:
        #if !defined(SYSTEMSTRING_REMOVE_UTF8_10646_1_SUPPORT) && !defined(SYSTEMSTRING_REMOVE_UTF8_SUPPORT)
            (void)SYSTEMSTRING_GetBytesCountUTF8toUCS(str,&byteLength);
            *charLength = (( uint32_t)byteLength / 2U);
        #endif
        break;
        default:
        break;
    }
    return true;
}


/*brief it will if the particular encoding is supported or not*/
bool SYSTEMSTRING_CheckEncodingSupport(SYSTEMSTRING_Encoding enc)
{
    bool rv = false;
    switch(enc)
    {
        case SYSTEMSTRING_ENCODING_ISO_6937_DVB:
            rv = true;
        break;
        case SYSTEMSTRING_ENCODING_ISO_8859_1:
            rv = ( SUPPORT_8859_1 == 1);
        break;
        case SYSTEMSTRING_ENCODING_ISO_8859_2:
            rv = ( SUPPORT_8859_2 == 1);
        break;
        case SYSTEMSTRING_ENCODING_ISO_8859_3:
            rv = ( SUPPORT_8859_3 == 1);
        break;
        case SYSTEMSTRING_ENCODING_ISO_8859_4:
            rv = ( SUPPORT_8859_4 == 1);
        break;
        case SYSTEMSTRING_ENCODING_ISO_8859_5:
            rv = ( SUPPORT_8859_5 == 1);
        break;
        case SYSTEMSTRING_ENCODING_ISO_8859_6:
            rv = ( SUPPORT_8859_6 == 1);
        break;
        case SYSTEMSTRING_ENCODING_ISO_8859_7:
            rv = ( SUPPORT_8859_7 == 1);
        break;
        case SYSTEMSTRING_ENCODING_ISO_8859_8:
            rv = ( SUPPORT_8859_8 == 1);
        break;
        case SYSTEMSTRING_ENCODING_ISO_8859_9:
            rv = ( SUPPORT_8859_9 == 1);
        break;
        case SYSTEMSTRING_ENCODING_ISO_8859_10:
            rv = ( SUPPORT_8859_10 == 1);
        break;
        case SYSTEMSTRING_ENCODING_ISO_8859_11:
            rv = ( SUPPORT_8859_11 == 1);
        break;
        case SYSTEMSTRING_ENCODING_ISO_8859_12:
            rv = false;
        break;
        case SYSTEMSTRING_ENCODING_ISO_8859_13:
            rv = ( SUPPORT_8859_13 == 1);
        break;
        case SYSTEMSTRING_ENCODING_ISO_8859_14:
            rv = ( SUPPORT_8859_14 == 1);
        break;
        case SYSTEMSTRING_ENCODING_ISO_8859_15:
            rv = ( SUPPORT_8859_15 == 1);
        break;
        case SYSTEMSTRING_ENCODING_ISO_10646_1:
            rv = ( SUPPORT_ISO10646 == 1);
        break;
        case SYSTEMSTRING_ENCODING_KSC5601_1987:
            rv = ( SUPPORT_KSC5601 == 1);
        break;
        case SYSTEMSTRING_ENCODING_GB_2312_1980:
            rv = ( SUPPORT_GB52312 == 1);
        break;
        case SYSTEMSTRING_ENCODING_BIG5_10646_1:
            rv = ( SUPPORT_BIG5 == 1);
        break;
        case SYSTEMSTRING_ENCODING_UTF8_10646_1:
            rv = ( SUPPORT_UTF8 == 1);
        break;
		case SYSTEMSTRING_ENCODING_ASCII:
			rv = true;
		break;
		case SYSTEMSTRING_ENCODING_BASE64:
			rv = true;
		break;
        case SYSTEMSTRING_ENCODING_UTF8:
            rv = (SUPPORT_UTF8 == 1);
        break;
        case SYSTEMSTRING_ENCODING_UTF16:
            rv = (SUPPORT_UTF16 == 1);
        break;
		case SYSTEMSTRING_ENCODING_UTF16_BE:
			rv = (SUPPORT_UTF16BE == 1);
		break;
		case SYSTEMSTRING_ENCODING_UTF16_LE:
			rv = (SUPPORT_UTF16LE == 1);
		break;
        default:
            rv = false;
            break;
    }
    return rv;
}

/*brief it will give which type of encoded format(single byte or multi byte or UTF8)*/
SYSTEMSTRING_StringType SYSTEMSTRING_getstringtype( SYSTEMSTRING_Encoding curenc )
{
    SYSTEMSTRING_StringType strtype;

    /* Based on current encoding we will strip control codes*/
    switch(curenc)
    {
        /* IF UTF8 */
        case SYSTEMSTRING_ENCODING_UTF8:
        case SYSTEMSTRING_ENCODING_UTF8_10646_1:
            strtype = SYSTEMSTRING_UTF8_STRING;
            break;
        /* IF Encoding is multicharacter encoding*/
        case SYSTEMSTRING_ENCODING_ISO_10646_1:
        case SYSTEMSTRING_ENCODING_KSC5601_1987:
        case SYSTEMSTRING_ENCODING_GB_2312_1980:
        case SYSTEMSTRING_ENCODING_BIG5_10646_1:
		case SYSTEMSTRING_ENCODING_UTF16:
		case SYSTEMSTRING_ENCODING_UTF16_BE:
		case SYSTEMSTRING_ENCODING_UTF16_LE:
            strtype = SYSTEMSTRING_MB_CHAR_STRING;
            break;
        /* IF Encoding is single character encoding*/
        case SYSTEMSTRING_ENCODING_ISO_6937_DVB:
        case SYSTEMSTRING_ENCODING_ISO_8859_1:
        case SYSTEMSTRING_ENCODING_ISO_8859_2:
        case SYSTEMSTRING_ENCODING_ISO_8859_3:
        case SYSTEMSTRING_ENCODING_ISO_8859_4:
        case SYSTEMSTRING_ENCODING_ISO_8859_5:
        case SYSTEMSTRING_ENCODING_ISO_8859_6:
        case SYSTEMSTRING_ENCODING_ISO_8859_7:
        case SYSTEMSTRING_ENCODING_ISO_8859_8:
        case SYSTEMSTRING_ENCODING_ISO_8859_9:
        case SYSTEMSTRING_ENCODING_ISO_8859_10:
        case SYSTEMSTRING_ENCODING_ISO_8859_11:
        case SYSTEMSTRING_ENCODING_ISO_8859_12:
        case SYSTEMSTRING_ENCODING_ISO_8859_13:
        case SYSTEMSTRING_ENCODING_ISO_8859_14:
        case SYSTEMSTRING_ENCODING_ISO_8859_15:
		case SYSTEMSTRING_ENCODING_BASE64:
		case SYSTEMSTRING_ENCODING_ASCII:
            strtype = SYSTEMSTRING_SB_CHAR_STRING;
            break;
        default:
            strtype = SYSTEMSTRING_SB_CHAR_STRING;
            break;
    }
    return strtype;
}

/*brief it will give the function pointer which will convert from specified encoding to unicode*/
void SYSTEMSTRING_getmbtowcFuncPointer( pConvFunc  *pfuncptr,SYSTEMSTRING_Encoding enc)
{
    switch(enc)
    {
        case SYSTEMSTRING_ENCODING_ISO_6937_DVB:
        *pfuncptr = SYSTEMSTRING_iso6937_9_touni;
        break;
        case SYSTEMSTRING_ENCODING_ISO_8859_1:
        *pfuncptr = FNPTR_8859_1_TOWC;
        break;
        case SYSTEMSTRING_ENCODING_ISO_8859_2:
        *pfuncptr = FNPTR_8859_2_TOWC;
        break;
        case SYSTEMSTRING_ENCODING_ISO_8859_3:
        *pfuncptr = FNPTR_8859_3_TOWC;
        break;
        case SYSTEMSTRING_ENCODING_ISO_8859_4:
        *pfuncptr = FNPTR_8859_4_TOWC;
        break;
        case SYSTEMSTRING_ENCODING_ISO_8859_5:
        *pfuncptr = FNPTR_8859_5_TOWC;
        break;
        case SYSTEMSTRING_ENCODING_ISO_8859_6:
        *pfuncptr = FNPTR_8859_6_TOWC;
        break;
        case SYSTEMSTRING_ENCODING_ISO_8859_7:
        *pfuncptr = FNPTR_8859_7_TOWC;
        break;
        case SYSTEMSTRING_ENCODING_ISO_8859_8:
        *pfuncptr = FNPTR_8859_8_TOWC;
        break;
        case SYSTEMSTRING_ENCODING_ISO_8859_9:
        *pfuncptr = FNPTR_8859_9_TOWC;
        break;
        case SYSTEMSTRING_ENCODING_ISO_8859_10:
        *pfuncptr = FNPTR_8859_10_TOWC;
        break;
        case SYSTEMSTRING_ENCODING_ISO_8859_11:
        *pfuncptr = FNPTR_8859_11_TOWC;
        break;
        case SYSTEMSTRING_ENCODING_ISO_8859_12:
        break;
        case SYSTEMSTRING_ENCODING_ISO_8859_13:
        *pfuncptr = FNPTR_8859_13_TOWC;
        break;
        case SYSTEMSTRING_ENCODING_ISO_8859_14:
        *pfuncptr = FNPTR_8859_14_TOWC;
        break;
        case SYSTEMSTRING_ENCODING_ISO_8859_15:
        *pfuncptr = FNPTR_8859_15_TOWC;
        break;
        case SYSTEMSTRING_ENCODING_ISO_10646_1:
        *pfuncptr = FNPTR_ISO10646_TOWC;
        break;
        case SYSTEMSTRING_ENCODING_KSC5601_1987:
        *pfuncptr = FNPTR_KSC5601_TOWC;
        break;
        case SYSTEMSTRING_ENCODING_GB_2312_1980:
        *pfuncptr = FNPTR_GB52312_TOWC;
        break;
        case SYSTEMSTRING_ENCODING_BIG5_10646_1:
        *pfuncptr = FNPTR_BIG5_TOWC;
        break;
        case SYSTEMSTRING_ENCODING_UTF8_10646_1:
        *pfuncptr = FNPTR_UTF8_TOWC;
        break;
        case SYSTEMSTRING_ENCODING_UTF8:
        *pfuncptr = FNPTR_UTF8_TOWC;
        break;
		case SYSTEMSTRING_ENCODING_UTF16:
		*pfuncptr = FNPTR_UTF16BE_TOWC;
		break;
		case SYSTEMSTRING_ENCODING_UTF16_BE:
		*pfuncptr = FNPTR_UTF16BE_TOWC;
		break;
		case SYSTEMSTRING_ENCODING_UTF16_LE:
		*pfuncptr = FNPTR_UTF16LE_TOWC;
		break;
        default:
            *pfuncptr = NULL;
            break;
    }
}

/*brief it will give the endianness(BE or LE) of the string*/
bool SYSTEMSTRING_GetEndiannessFromString(const uint8_t * str,SYSTEMSTRING_Encoding * plocalencoding,uint8_t * bom_count)
{

	if(*plocalencoding == SYSTEMSTRING_ENCODING_ISO_10646_1)
	{
		*plocalencoding = SYSTEMSTRING_ENCODING_UTF16;
	}

	if(*plocalencoding == SYSTEMSTRING_ENCODING_UTF16)
	{
		if((str[0] == 0xFEU) && (str[1] == 0xFFU))
		{
				*plocalencoding = SYSTEMSTRING_ENCODING_UTF16_BE;
				*bom_count = 2U;
		}
		if((str[0] == 0xFFU) && (str[1] == 0xFEU))
		{
				*plocalencoding = SYSTEMSTRING_ENCODING_UTF16_LE;
				*bom_count = 2U;
		}
		else
		{
				*plocalencoding = SYSTEMSTRING_ENCODING_UTF16_BE;
				*bom_count = 0U;
		}
	}

	if((*plocalencoding == SYSTEMSTRING_ENCODING_UTF16_BE) || (*plocalencoding == SYSTEMSTRING_ENCODING_UTF16_LE))
	{
		if((str[0] == 0xFEU) || (str[0] == 0xFFU))
		{
				*bom_count = 2U;
		}
	}
	return true;
}

