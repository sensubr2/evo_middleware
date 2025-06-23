/******************************************************************************
*           Copyright (c) 2006       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  VMEngine                                            *
*  Task/Module Name    :  Native Util Module                                  *
*  File Name           :  NatUtil.c                                           *
*  Author              :   Ramaraj Bijur                                      *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with EPG Util                     *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Modification History)                                  *
*  -------------------------------------------------------                    *
*  $$Author: senapathy T  $$Date: June 11 2008                                *
*     -- - to expose these utils to VM Engine also                            *
*  -------------------------------------------------------                    *
*                                                                             *
*                                                                             *
******************************************************************************/


/* System common headers */

#include <string.h>
#include "type.h"

/* Middleware specific headers */
#include "apitype.h"
#include "apigui.h"
#include "api_cmm.h"

/* VMEngine specific headers */
#include "natdata.h"
#include "nat.h"
#include "nds_comm.h"
#include "com_nds.h"
#include "natutil.h"
#include "applog.h"

#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params)  EPGE_NATUTIL_DBG(params)
#else
    #define EPGE_DBG(params)
#endif

#ifdef FEATURE_CHARSET_GB2312
#include "gb2312_u.h"

#endif /*FEATURE_CHARSET_GB2312*/

#define GET_STRING_LEN(len, max)  ((len > max) ? max : len)

#define VALIDATE_AND_UPDATE_STRING_LEN(max, length, char_set) (length = (char_set == CHARSET_UNICODE) ?  \
                                                   GET_STRING_LEN(length, max/2) :  \
                                                   GET_STRING_LEN(length, max))

/*******************************************************************************
  Function: JavaStringFromCByteArray

  Desc:     Returns a Java String object from a C byte array
 *******************************************************************************/
jstring
    JavaStringFromCByteArray(NatEnv *env, UBYTE *in_array)
    {

        jstring ret_str = 0;
        UBYTE temp_buff[MAX_STRING_LENGTH];
        UBYTE *buffer = NULL;
        BOOLEAN flag = FALSE;
        u16 length = 0;

        EPGE_ENTRY_DBG((" JavaStringFromCByteArray "));

        if (in_array != 0)
        {
            APIStrLen(in_array, &length);

            if (length > (MAX_STRING_LENGTH -2))
            {
                length = ((length > (MAX_MALLOC_SIZE -2)) ? (MAX_MALLOC_SIZE-2):length);
                buffer = (UBYTE *)APIMalloc((size_t)(length + 2)); /* 2 -bytes for null termination */
                flag = TRUE;
            }
            else
            {
                buffer = temp_buff;
            }

            if (NULL != buffer)
            {
                memcpy(buffer,in_array,length);
                buffer[length] = 0;
                buffer[length+1] = 0;

                ret_str = allocateJavaStringFromDVBString(env, buffer);

                if(flag)
                    APIFree((void*)buffer);
            }
            EPGE_DBG(("JavaStringFromCByteArray -> temp_buff = 0x%x ", buffer ));
        }
        EPGE_EXIT_DBG((" JavaStringFromCByteArray \n "));

        return (ret_str);

    }

/*******************************************************************************
  Function: JavaStringFromUTF8ByteArray

  Desc:     Returns a Java String object from UTF8 byte array
 *******************************************************************************/
jstring
    JavaStringFromUTF8ByteArray(NatEnv *env, UBYTE *in_array)
    {

        jstring ret_str = 0;
        UBYTE temp_buff[MAX_STRING_LENGTH];
        UBYTE *buffer = NULL;
        BOOLEAN flag = FALSE;
        u16 length = 0;

        EPGE_ENTRY_DBG(("JavaStringFromUTF8ByteArray"));

        if (in_array != 0)
        {
            APIStrLen(in_array, &length);

            if (length > (MAX_STRING_LENGTH -2))
            {
                length = ((length > (MAX_MALLOC_SIZE -2)) ? (MAX_MALLOC_SIZE-2):length);
                buffer = (UBYTE *)APIMalloc((size_t)(length + 2)); /* 2 -bytes for null termination */
                flag = TRUE;
            }
            else
            {
                buffer = temp_buff;
            }

            if (NULL != buffer)
            {
                memcpy(buffer,in_array,length);
                buffer[length] = 0;
                buffer[length+1] = 0;

                ret_str = allocateJavaStringFromUTF8ByteArray(env, buffer);

                if(flag)
                    APIFree((void*)buffer);
            }
            EPGE_DBG(("JavaStringFromUTF8ByteArray -> temp_buff = 0x%x ", buffer));
        }
        EPGE_EXIT_DBG(("JavaStringFromUTF8ByteArray"));

        return (ret_str);
    }
 
/*******************************************************************************
  Function: JavaStringFromCByteArray

  Desc:  	: Adapted it for handling length
			Returns a Java String object from a C byte array
 *******************************************************************************/
jstring
    JavaStringFromCDataArray(NatEnv *env, UBYTE *in_array, ULONG len)
    {

        jstring ret_str = 0;
        UBYTE temp_buff[MAX_STRING_LENGTH];
        UBYTE *buffer = NULL;
        BOOLEAN flag = FALSE;

        EPGE_ENTRY_DBG((" JavaStringFromCDataArray "));

        if (in_array != 0)
        {
            if (len > (MAX_STRING_LENGTH -2))
            {
                len = ((len > (MAX_MALLOC_SIZE -2)) ? (MAX_MALLOC_SIZE-2):len);
                buffer = (UBYTE *)APIMalloc((size_t)(len + 2)); /* 2 -bytes for null termination */
                flag = TRUE;
            }
            else
            {
                buffer = temp_buff;
            }

            if (NULL != buffer)
            {
                memcpy(buffer,in_array,(size_t)len);
                buffer[len] = 0;
                buffer[len+1] = 0;

                ret_str = allocateJavaStringFromDVBString(env, buffer);
                EPGE_DBG(("JavaStringFromCDataArray -> temp_buff = 0x%x ",buffer));

                if(flag)
                    APIFree((void*)buffer);
            }
        }
        EPGE_EXIT_DBG((" JavaStringFromCDataArray "));
        return (ret_str);

    }


/*******************************************************************************
  Function: JavaByteArrayFromCByteArray

  Desc:     Returns a Java Byte array object from a C byte array
 *******************************************************************************/
jbyteArray
    JavaByteArrayFromCByteArray(NatEnv *env, UBYTE *in_array)
    {

        jbyteArray new_obj;
        jchar *new_arrP = NULL;
        u16 len = 0;

        EPGE_ENTRY_DBG((" JavaByteArrayFromCByteArray "));

        if (in_array != NULL)
            APIStrLen(in_array, &len);

	    new_obj = NAT_ALLOCATE_BYTEARRAY(env, (i32)len);
        if( new_obj )
        {
            new_arrP =  (jchar *)NAT_GET_BYTEARRAY_ELEMENTS(env, new_obj);
            if(new_arrP != NULL)
            {
            if (in_array != NULL)
                memcpy(new_arrP, in_array, len);

            EPGE_DBG(("JavaByteArrayFromCByteArray -> new_arrP = 0x%x ", new_arrP ));
	         NAT_RELEASE_BYTEARRAY_ELEMENTS(env,new_obj,new_arrP);
	    }
        }
        EPGE_EXIT_DBG((" JavaByteArrayFromCByteArray "));

        return (new_obj);

    }


/*******************************************************************************
  Suresh Gopathy: Updated to Return Byte Array from C Data Array
  Function: JavaByteArrayFromCDataArray

  Desc:     Returns a Java Byte array object from a C byte array
 *******************************************************************************/
jbyteArray
    JavaByteArrayFromCDataArray(NatEnv *env, UBYTE *in_array, ULONG len)
    {

        jbyteArray new_obj = 0;
        jchar *new_arrP = NULL;

        EPGE_ENTRY_DBG((" JavaByteArrayFromCDataArray "));

	 new_obj = NAT_ALLOCATE_BYTEARRAY(env, (i32)len);

        if( new_obj )
        {
             new_arrP =  (jchar *)NAT_GET_BYTEARRAY_ELEMENTS(env, new_obj);
             if(new_arrP != NULL)
             {
        	    if (in_array != NULL)
		    {

                memcpy(new_arrP,in_array, (size_t)len);
        }
	            NAT_RELEASE_BYTEARRAY_ELEMENTS(env,new_obj,new_arrP);
	     }
        }

        EPGE_DBG(("JavaByteArrayFromCDataArray -> new_arrP = 0x%x ", new_arrP ));

        EPGE_EXIT_DBG((" JavaByteArrayFromCDataArray "));
        return (new_obj);

    }

/*******************************************************************************
  Function: JavaShortArrayFromCUByteArray

  Desc:     Returns a Java Short array object from a C UBYTE array
 *******************************************************************************/
jshortArray
    JavaShortArrayFromCUByteArray(NatEnv *env, UBYTE *in_array, USHORT len)
    {
        jshortArray new_obj;
        u16 *new_arrP = NULL;
        u32 i = 0;

        EPGE_ENTRY_DBG((" JavaShortArrayFromCUByteArray "));

        new_obj = NAT_ALLOCATE_SHORTARRAY(env, (i32)len);

        if ( new_obj )
        {

            new_arrP =  (u16 *)NAT_GET_SHORTARRAY_ELEMENTS(env, new_obj);
            if (new_arrP != NULL)
            {
                for (i=0; i<len; i++)
                {
                    new_arrP[i] =  ((jshort)in_array[i] & 0x00ff);
                }
            }

            NAT_RELEASE_SHORTARRAY_ELEMENTS(env, new_obj, new_arrP);

            EPGE_DBG(("JavaShortArrayFromCUByteArray -> new_arrP = 0x%x ", new_arrP ));
        }

        EPGE_EXIT_DBG((" JavaShortArrayFromCUByteArray "));
        return (new_obj);
    }

/*******************************************************************************
  Function: JavaShortArrayFromCShortArray

  Desc:     Returns a Java Short array object from a C short array
 *******************************************************************************/
jshortArray
    JavaShortArrayFromCShortArray(NatEnv *env, USHORT *in_array, USHORT len)
    {

        jshortArray new_obj;
        u16 *new_arrP = NULL;

        EPGE_ENTRY_DBG((" JavaShortArrayFromCShortArray "));

	     new_obj = NAT_ALLOCATE_SHORTARRAY(env, (i32)len);

        if( new_obj )
        {

            new_arrP =  (u16 *)NAT_GET_SHORTARRAY_ELEMENTS(env, new_obj);
            if(new_arrP != NULL)
            {

            if (len > 0)
                memcpy(new_arrP, in_array, len * sizeof (USHORT));

                NAT_RELEASE_SHORTARRAY_ELEMENTS(env, new_obj, new_arrP);

            EPGE_DBG(("JavaShortArrayFromCShortArray -> new_arrP = 0x%x ", new_arrP ));
        }
        }

        EPGE_EXIT_DBG((" JavaShortArrayFromCShortArray "));
        return (new_obj);

    }

/*******************************************************************************
  Function: JavaIntArrayFromCShortArray

  Desc:     Returns (very wastefully) a Java Int array object from a C short array
            This is because a UHSORT is u16. A jshort however is defined as i16;
            hence we need to use a jint (defined as i32) and then only copy data
            into the lower 16 bits of each element.
 *******************************************************************************/
jintArray
    JavaIntArrayFromCShortArray(NatEnv *env, USHORT *in_array, USHORT len)
    {
        jintArray new_obj;
        u32 *new_arrP;
        u32 i;

        EPGE_ENTRY_DBG((" JavaIntArrayFromCShortArray "));

	     new_obj = NAT_ALLOCATE_INTARRAY(env, (i32)len);

        if( new_obj )
        {

            new_arrP =  (u32 *)NAT_GET_INTARRAY_ELEMENTS(env, new_obj);


            for(i=0; i<len; i++)
            {
            	  new_arrP[i] =  ((jint)in_array[i] & 0x0000ffff);
            }
	    NAT_RELEASE_INTARRAY_ELEMENTS(env,new_obj,new_arrP);
        }

        EPGE_EXIT_DBG((" JavaIntArrayFromCShortArray "));
        return (new_obj);

    }

/*******************************************************************************
  Function: JavaIntArrayFromCLongArray

  Desc:     Returns a Java Int array object from a C Long array
 *******************************************************************************/
jintArray
    JavaIntArrayFromCLongArray(NatEnv *env, ULONG *in_array, USHORT len)
    {
        jintArray new_obj;
        u32 *new_arrP = NULL;

        EPGE_ENTRY_DBG(("JavaIntArrayFromCLongArray"));

	     new_obj = NAT_ALLOCATE_INTARRAY(env, (i32)len);

        if( new_obj )
        {
            new_arrP =  (u32 *)NAT_GET_INTARRAY_ELEMENTS(env, new_obj);
            if(new_arrP != NULL)
            {

                if (len > 0)
                {
                memcpy(new_arrP, in_array, len * sizeof (ULONG));
		    }
		    NAT_RELEASE_INTARRAY_ELEMENTS(env,new_obj,new_arrP);
                EPGE_DBG(("JavaIntArrayFromCLongArray-> new_arrP = 0x%x ", new_arrP ));
            }
        }
        EPGE_EXIT_DBG(("JavaIntArrayFromCLongArray"));

        return (new_obj);
    }
/*******************************************************************************
  Function: JavaStringToCUBYTEArray

  Desc : Converts a Java String into a UBYTE array cPtr. The max number
                of bytes to copy is passed in.

  Author: Claus Behn <cbehn@visionik.com>
*******************************************************************************/
void
    JavaStringToCUBYTEArray(NatEnv *env, jstring javaString, UBYTE *cPtr, USHORT max_len)
    {
        int ret = -1;

        EPGE_ENTRY_DBG((" JavaStringToCUBYTEArray "));

        if ((javaString == 0) || (cPtr == NULL) || (max_len == 0))
        {
            EPGE_DBG(("JavaStringToCUBYTEArray. Invalid parameters"));
            EPGE_EXIT_DBG((" JavaStringToCUBYTEArray "));
            return;
        }

        ret = CollapseJavaStringToANSI(env, javaString);
        if (ret > 0 )
        {
            if (ret > max_len)
            {
                tempStringBuffer[(max_len - 1)] = 0;
                ret = max_len - 1;
            }

            strncpy((char*)cPtr, (char*)tempStringBuffer, ret+1);
        }

        EPGE_DBG(("JavaStringToCUBYTEArray -> tempStringBuffer = %s ", tempStringBuffer ));

        EPGE_EXIT_DBG((" JavaStringToCUBYTEArray "));
    }

/*******************************************************************************
  Function: JavaStringToDVBCUBYTEArray

  Desc : Converts a Java String into a UBYTE array cPtr in DVB String Format.
    The max number of bytes to copy is passed in.
*******************************************************************************/
void JavaStringToDVBCUBYTEArray(NatEnv *env, jstring javaString, UBYTE *cPtr,
    USHORT max_len_in_bytes, USHORT encoding)
{
    u16 ret = 0;
    u16 dvbCharset = CHARSET_ANSI;

    EPGE_ENTRY_DBG((" JavaStringToDVBCUBYTEArray "));

    if (javaString != 0)
    {
        u16 len_in_bytes = (u16)NAT_GET_STRING_LEN(env, javaString);
        jchar *chars = NAT_GET_STRING_CHARS(env, javaString);

        if(chars != NULL )
        {
            dvbCharset = determineDVBCharset(chars, len_in_bytes);
            if (dvbCharset == CHARSET_INVALID)
                dvbCharset = encoding;

            if (dvbCharset == CHARSET_ANSI)
            {
                JavaStringToCUBYTEArray(env, javaString, cPtr, max_len_in_bytes);
            }
            else
            {
                if (dvbCharset != CHARSET_GB2312)
                {
                    VALIDATE_AND_UPDATE_STRING_LEN(max_len_in_bytes, len_in_bytes, dvbCharset);
                }

                ret = convertJavaUnicodeToDVB(len_in_bytes, dvbCharset, chars, cPtr, max_len_in_bytes);
                if (ret)
                {
                    cPtr[0] = 0;
                }

                if (strlen((char*)cPtr) > max_len_in_bytes)
                {
                    cPtr[(max_len_in_bytes - 1)] = 0;
                }
            }
            NAT_RELEASE_STRING_CHARS(env, javaString, chars);
        }
    }
    else
    {
        EPGE_DBG(("JavaStringToDVBCUBYTEArray: NULL javaString passed."));
    }

    EPGE_EXIT_DBG((" JavaStringToDVBCUBYTEArray "));
}

/*******************************************************************************
  Function: JavaDVBStringToDVBCUBYTEArray

  Desc : Converts a Java DVB String into a UBYTE array dvb_string in DVB String Format.
    The max number of bytes to copy is passed in. 
    This function relies on the dvb_charset passed as part of DVB_STRING argument. 
    It does not determines the dvb_charset from the dvb_string.
*******************************************************************************/
void JavaDVBStringToDVBCUBYTEArray(NatEnv *env, jstring javaString, DVB_STRING *dvb_str,
    USHORT max_len_in_bytes)
{
    u16 ret = 0;

    EPGE_ENTRY_DBG((" JavaDVBStringToDVBCUBYTEArray "));

    if (javaString != 0)
    {
        u16 len_in_bytes = (u16)NAT_GET_STRING_LEN(env, javaString);
        jchar *chars = NAT_GET_STRING_CHARS(env, javaString);

        if(chars != NULL )
        {
            if (dvb_str->dvb_charset == CHARSET_ANSI)
            {
                JavaStringToCUBYTEArray(env, javaString, dvb_str->dvb_string, max_len_in_bytes);
            }
            else
            {
                if (dvb_str->dvb_charset != CHARSET_GB2312)
                {
                    VALIDATE_AND_UPDATE_STRING_LEN(max_len_in_bytes, len_in_bytes, dvb_str->dvb_charset);
                }

                ret = convertJavaUnicodeToDVB(len_in_bytes, dvb_str->dvb_charset, chars, dvb_str->dvb_string, max_len_in_bytes);
                if (ret)
                {
                    dvb_str->dvb_string[0] = 0;
                }

                if (strlen((char*)dvb_str->dvb_string) > max_len_in_bytes)
                {
                    dvb_str->dvb_string[(max_len_in_bytes - 1)] = 0;
                }
            }
            NAT_RELEASE_STRING_CHARS(env, javaString, chars);
        }
    }
    else
    {
        EPGE_DBG(("JavaDVBStringToDVBCUBYTEArray: NULL javaString passed."));
    }

    EPGE_EXIT_DBG((" JavaDVBStringToDVBCUBYTEArray "));
}

/************************************************************************
   Converts a Java String into a UBYTE array cPtr. The max number
   of bytes to copy is passed in.
*************************************************************************/
void
    JavaByteArrayToCUBYTEArray(NatEnv *env, jbyteArray javaByteArray, UBYTE *cPtr, USHORT max_len)
    {

        EPGE_ENTRY_DBG((" JavaByteArrayToCUBYTEArray "));

        if ( ( javaByteArray != 0) && (cPtr != NULL))
        {

		i32 len = (i32)NAT_GET_ARRAY_LEN(env, javaByteArray);
              jbyte *bytes = NAT_GET_BYTEARRAY_ELEMENTS(env, javaByteArray);
            if(bytes != NULL)
            {
                len = (max_len > len) ? len : max_len;
                memcpy((char*)cPtr, (char*)bytes,  len);

                EPGE_DBG(("JavaByteArrayToCUBYTEArray -> cPtr = 0x%x ", cPtr ));
		    NAT_RELEASE_BYTEARRAY_ELEMENTS(env,javaByteArray,bytes);
        }

            }
        EPGE_EXIT_DBG((" JavaByteArrayToCUBYTEArray "));
     }

/*******************************************************************************
  Function: JavaStringToCDataArray

  Desc:     Returns a C byte array from a Java string
            Added for OIG send reqeust support. - ShivK - 15/Oct/2007
 *******************************************************************************/
void
    JavaStringToCDataArray(NatEnv *env, jstring javaString, UBYTE *cPtr, USHORT max_len)
    {
        int ret = -1;

        EPGE_ENTRY_DBG((" JavaStringToCDataArray "));

        if ((javaString == 0) || (cPtr == NULL) || (max_len == 0))
        {
            EPGE_DBG(("JavaStringToCDataArray. Invalid parameters"));
            EPGE_EXIT_DBG((" JavaStringToCDataArray "));
            return;
        }

        ret = CollapseJavaStringToANSI(env, javaString);

        if (ret > max_len)
        {
            tempStringBuffer[(max_len - 1)] = 0;
            ret = max_len - 1;
        }

        memcpy((void*)cPtr, (const void*)tempStringBuffer, ret+1);

        EPGE_DBG(("JavaStringToCDataArray -> tempStringBuffer = 0x%x ", tempStringBuffer ));

        EPGE_EXIT_DBG((" JavaStringToCDataArray "));
    }

#ifdef FEATURE_CHARSET_GB2312
/**********************************************************************/
/* Function: ConvertGB2312ToUnicode 								  */
/*																	  */
/* Description: This method converts the contents of the			  */
/* 				GB2312 string to a Unicode string.					  */
/*																	  */
/* Returns true if successful, or false otherwise.					  */
/**********************************************************************/

	STATUS ConvertGB2312ToUnicode(UBYTE *GB2312String, USHORT GB2312StringLen, UBYTE *UnicodeString)
	{
		UBYTE 	uc1			  = 0;
		UBYTE 	uc2			  = 0;
		ULONG 	i;
		ULONG 	count		  = 0;
		BOOLEAN inTabSettings = FALSE;

        EPGE_ENTRY_DBG((" ConvertGB2312ToUnicode "));

		/* skip the DVB GB2312 string prefix */
		GB2312String++;
		/* Insert the DVB UNICODE string prefix */
		*(UnicodeString + count++) = DVB_UNICODE_PRE;

		for (i = 0; i < GB2312StringLen; i += 2)
		{
			if (*(GB2312String + i) < 0x80)
			{
				if (*(GB2312String + i) == DVB_GB2312_PRE)
				{
					*(UnicodeString + count++) = DVB_UNICODE_PRE;
				}
				else
				{
					*(UnicodeString + count++) = 0;
					*(UnicodeString + count++) = (*(GB2312String + i) & 0xff);
				}

				i--;
			}
			else
			{
				int gb2312_char = (*(GB2312String + i) << 8) | *(GB2312String + i + 1);
				int unicode_char;

				if ( gb2312_char == 0xe08a || gb2312_char == 0xe086 || gb2312_char == 0xe087 ||
					 gb2312_char == 0xe18b || gb2312_char == 0xe18c || gb2312_char == 0xe18d ||
					 gb2312_char == 0xe18e || gb2312_char == 0xe110 || gb2312_char == 0xe111 || inTabSettings == TRUE)
				{
					/* Special Control Characters - copy 'as is', don't apply conversion rules */
					uc1 = gb2312_char >> 8;
					uc2 = gb2312_char;
					if (gb2312_char == 0xe18c || gb2312_char == 0xe18e)
					{
						inTabSettings = (inTabSettings == TRUE) ? FALSE : TRUE;
					}
				}
				else
				{
					/* Map from GB2312-80(EUC) to GB2312-80(HEX) */
					gb2312_char -= 0x8080;

					/* Look up cross mapping between GB2312-80 and UCS2 */
					if ((unicode_char = (gb2312_unicode_lookup[gb2312_char - FIRST_GB2312_CHAR])) != 0xff)
					{
						uc1 = unicode_char >> 8;
						uc2 = unicode_char;
					}
					else
					{
						/* GB2312-80 EUC-CHI has single byte ASCII equivalents */
						uc1 = 0;
						uc2 = gb2312_char & 0xff;
					}
				}

				*(UnicodeString + count++) = uc1;
				*(UnicodeString + count++) = uc2;
			}
		} /* for */

        EPGE_EXIT_DBG((" ConvertGB2312ToUnicode "));

		return(OK);
	}

/*
 * len : Number of characters (OR number of CHARACTERS in the Java string)
 * max_len : dvbstring size (OR DVB string (8 bit) excluding DVB prefix byte & NULL termination)
 */

STATUS ConvertJavaGB2312ToDVB(USHORT len, jchar *javaString, UBYTE *dvbString, USHORT dvb_max_len)
{
    UNICODE_TO_GB2312_INDEX gb_idx = {0};
    USHORT unicode_char  = 0;
    USHORT i = 0;
    USHORT dvb_length = 0;
    STATUS status = ERROR;
    UBYTE unicodePage = 0;
    UBYTE charByte = 0;
    BOOLEAN inTabSettings = FALSE;

    EPGE_ENTRY_DBG((" convertJavaGB2312ToDVB "));

    if ((dvbString != NULL) && (javaString != NULL) && (len != 0))
    {
        *dvbString++ = CHARSET_GB2312;

        for (i = 0; ((i < len) && (dvb_length < dvb_max_len)); i++, dvb_length++)
        {
            unicodePage = (UBYTE)((javaString[i] >> 8) & 0xFF);
            charByte = (UBYTE)(javaString[i] & 0xFF);

            if ((unicodePage == 0) && (charByte < 0x80))
            {
                *dvbString++ = charByte;
            }
            else
            {
                unicode_char = javaString[i];

                if ( unicode_char == 0xe08a || unicode_char == 0xe086 || unicode_char == 0xe087 ||
                     unicode_char == 0xe18b || unicode_char == 0xe18c || unicode_char == 0xe18d ||
                     unicode_char == 0xe18e || unicode_char == 0xe110 || unicode_char == 0xe111 || inTabSettings == TRUE)
                {
                    if (dvb_length + 1 >= dvb_max_len) /* Check memory available */
                        break;
                    
                    /* Special Control Characters - copy 'as is', don't apply conversion rules */
                    *dvbString++ = unicodePage;
                    *dvbString++ = charByte;
                    if (unicode_char == 0xe18c || unicode_char == 0xe18e)
                    {
                        inTabSettings = (inTabSettings == TRUE) ? FALSE : TRUE;
                    }

                    dvb_length++;
                }
                else
                {
                    gb_idx = unicode_to_gb2312_index[unicodePage];

                    if (((gb_idx.start != 0) || (gb_idx.end != 0)) && (gb_idx.end >= charByte))
                    {
                        /* Look up cross mapping between UCS2 and GB2312-80 */
                        if ((unicode_char = (unicode_to_gb2312_lookup[gb_idx.offset + (charByte - gb_idx.start)])) != 0x00ff)
                        {
                            if (dvb_length + 1 >= dvb_max_len) /* Check memory available */
                                break;
                            
                            *dvbString++ = (UBYTE)((unicode_char >> 8) & 0xFF);
                            *dvbString++ = (UBYTE)(unicode_char & 0xFF);

                            dvb_length++;    
                        }
                        else
                        {
                            *dvbString++ = charByte;
                        }
                    }
                    else
                    {
                        *dvbString++ = charByte;
                    }
                }
            }
        }

        *dvbString++ = '\0';
        status = OK;
    }

    EPGE_EXIT_DBG((" convertJavaGB2312ToDVB "));

    return status;
}

#endif /*FEATURE_CHARSET_GB2312*/


/*******************************************************************************
  Function: JavaStringToUTF8ByteArray

  Desc : Converts a Java String into a UTF8 byte array

  Arguments: jstring javaString  IN: java String object.
                    UBYTE *UTF8ByteArray  IN: UBYTE array where the converted UTF8 chars copied.
                    USHORT maxLen  IN:maximum  characters to be copied. (Less than or equal to the charPtr array size)

*******************************************************************************/
STATUS JavaStringToUTF8ByteArray(NatEnv *env, jstring javaString, UBYTE *UTF8ByteArray, USHORT maxLen)
{
    STATUS status = ERROR;
    ULONG UTF8Len = 0;
    u16 javaStringLen = 0;
    jchar *javaChars = NULL;

    if (javaString == 0  || UTF8ByteArray == NULL || maxLen == 0)
    {
        EPGE_DBG(("JavaStringToUTF8ByteArray:NULL input parameters"));
        return status;
    }
    javaStringLen = (u16)NAT_GET_STRING_LEN(env, javaString);
    javaChars  = NAT_GET_STRING_CHARS(env, javaString);
    if(javaChars != NULL)
    {
    status = ConvertJavaStringToUTF8ByteArray(javaChars, javaStringLen, &UTF8Len);
    if (status == OK)
    {
        ULONG copyLen = UTF8Len;
        /* If the UTF8 byte array generated is greater than the maxlen then bye array is trimmed. */
        if  (UTF8Len >  maxLen)
        {
            copyLen = maxLen - 1;
            /* Trim at begining of the last character in the range maxlen .  */
            while((tempStringBuffer[copyLen] & (~CONTINUING_OCTET_MASK)) == CONTINUING_OCTET_BASE) /* Skipping the continuing octet bytes ("10" leading bit pattern)of UTF8 byte array */
            {
                --copyLen;
            }
            UTF8ByteArray[copyLen] = 0;
        }
        memcpy(UTF8ByteArray, tempStringBuffer, copyLen);
    }
        NAT_RELEASE_STRING_CHARS(env, javaString, javaChars);
    }

    return status;
}

/*******************************************************************************
  Function: GetUTF8CByteArrayLengthFromJavaString

  Desc : This method gets the utf8 c char array length from java string 

  Arguments: jstring javaStr  IN: java String object.
                  ULONG *utf8len  OUT: utf8 length of the java string.

*******************************************************************************/
STATUS GetUTF8CByteArrayLengthFromJavaString(NatEnv *env, jstring javaStr, ULONG *utf8len)
{
    STATUS status = ERROR;
    u16 javaStringLen = 0;
    jchar *javaChars = NULL;

    if (utf8len != NULL)
    {
        javaStringLen = (u16)NAT_GET_STRING_LEN(env, javaStr);
        javaChars  = NAT_GET_STRING_CHARS(env, javaStr);
        if (javaChars != NULL)
        {
            status = ConvertJavaStringToUTF8ByteArray(javaChars, javaStringLen, utf8len);
        }
        
        NAT_RELEASE_STRING_CHARS(env, javaStr, javaChars);
    }

    return status;
}

