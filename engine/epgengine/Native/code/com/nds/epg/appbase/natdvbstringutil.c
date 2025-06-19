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
*  Author              :  Senapathy T                                         *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with EPG Util                     *
*                      :                                                      *
*                                                                             *
*******************************************************************************/

/* System common headers */
#include <string.h>
#include "type.h"
#include "device.h"

/* XTV includes */
#include "xtv1_037.h"

/* Middleware specific headers */
#include "apitype.h"
#include "apigui.h"

#include "apisvm.h"
#include "apisienq.h"

/* AppEngine specific headers */
#include "memcfg.h"
#include "appbase.h"

/* VMEngine specific headers */
#include "natdata.h"
#include "nat.h"

#include "nds_comm.h"
#include "com_nds.h"
#include "natdvbstringutil.h"
#include "natutil.h"

/** Convert a java byte array into a java string */
NATEXPORT jstring NATCALL NATUTIL_natGetDVBStringFromDVBByteArray(NatEnv *env ,
		jclass thisClass,
        jbyteArray jDVBByteArray)
	{
	    jstring jRet = 0;
	    UBYTE   *byte_array = NULL;
		jsize str_len = 0;

	    if (jDVBByteArray != 0)
	    {
	        byte_array = (UBYTE*)NAT_GET_BYTEARRAY_ELEMENTS(env, jDVBByteArray);
		if(byte_array != NULL)
		{
			str_len = NAT_GET_ARRAY_LEN(env, jDVBByteArray);
	        if(byte_array != NULL && str_len > 0)
	        {
	            jRet = allocateJavaStringFromDVBStringEx(env, byte_array,str_len);
	        }
			NAT_RELEASE_BYTEARRAY_ELEMENTS(env, jDVBByteArray, byte_array);
	    }
	}
	    return (jRet);
	}

/* convert a java string into a java byte array */
NATEXPORT jbyteArray NATCALL NATUTIL_natGetDVBByteArrayFromDVBString(NatEnv *env , jclass thisClass, jstring jObjDVBString)
    {
        jbyteArray  jRet = 0;
        ULONG       rcount = 0;

        rcount = CollapseJavaStringToANSI(env, jObjDVBString);
        if(rcount >= MAX_STRING_BUFFER_SIZE -1)
        {
            rcount = MAX_STRING_BUFFER_SIZE -1;
        }

        jRet = JavaByteArrayFromCDataArray(env, tempStringBuffer, rcount);

        return jRet;
    }

/* convert a UNI code java string into a DVB java byte array */
/* FIX ME : This function should be changed to use convertJavaUnicodeToDVB() instead of RawJavaStringToCoreString(). */
NATEXPORT jbyteArray NATCALL NATUTIL_natGetDVBByteArrayFromUNICodeString(NatEnv *env , jclass thisClass, jstring jObjUNICodeString, jbyte  jEncoding)
{
    jbyteArray jRet = 0;
    jsize len = NAT_GET_ARRAY_LEN(env, jObjUNICodeString);
    jchar *chars = NAT_GET_STRING_CHARS(env, jObjUNICodeString);

	if(chars != NULL)
	{
    jRet = RawJavaStringToCoreString( env, jObjUNICodeString, chars, len, (UBYTE)jEncoding,
           /* Font engine type is not required here. */ -1, FALSE);
    if(jRet < 0)
    {
            NAT_RELEASE_STRING_CHARS(env, jObjUNICodeString, chars);
        /* failed conversion, just treat as null, should never happen */
		NAT_SIGNAL_EXCEPTION(env, NAT_EXCEPTION_NULLPOINTER, "Null string from Java", 0);
        return jRet;
    }

     /* Special case:Search string with only english charecter in HEBREW or Russian, Add proper DVB prefix since
        RawJavaStringToCoreString does not add it. CQ 683090 */
        if(len != 0 && ((UBYTE)jEncoding == CHARSET_HEBREW || (UBYTE)jEncoding == CHARSET_CYRILLIC))
        {
            u16 charset = 0;

            charset = determineDVBCharset(chars, len);
            if(charset == CHARSET_ANSI)
            {
                len += 1; /* include the termination charecter */
                memmove(&tempStringBuffer[1], tempStringBuffer, len);
                tempStringBuffer[0] = (UBYTE)jEncoding;
                len -= 1;
            }
        }
        jRet = JavaByteArrayFromCDataArray(env, tempStringBuffer,len + 1);
		NAT_RELEASE_STRING_CHARS(env, jObjUNICodeString, chars);
	}
        return jRet;
}

STATUS NATDVBSTRINGUTIL_SerialiseDVBStringFromEngineDVBString(
    NatEnv *env,jobject jObjDvbString,DVB_STRING *dvb_str)
{
    JNI_DVB_STRING_OBJREF jni_dvb_str		= 		NULLVAL;
    STATUS ret =  ERROR;
    jstring jtempDvbstr = 0;

    if(jObjDvbString != (jobject)0)
    {
        jni_dvb_str = (JNI_DVB_STRING_OBJREF)NAT_GET_OBJREF(env, jObjDvbString);
        if((jni_dvb_str  != NULLVAL) && (dvb_str != NULL))
        {
            jtempDvbstr = JavaStringFromCByteArray(env, dvb_str->dvb_string);
            jni_dvb_str = (JNI_DVB_STRING_OBJREF)NAT_GET_OBJREF(env, jObjDvbString);
            if (jni_dvb_str != NULLVAL)
            {
                NAT_SET_OBJECT( env, jni_dvb_str, dvbString,"Ljava/lang/String;", jtempDvbstr);
                NAT_SET_OBJECT( env, jni_dvb_str, dvbShortString,"Ljava/lang/String;", 0);
                NAT_SET_OBJECT( env, jni_dvb_str, dvbLongString,"Ljava/lang/String;", 0);
                NAT_SET_INT(env, jni_dvb_str, dvbCharacterSet, (jint)dvb_str->dvb_charset);
            }
            ret = OK;
        }
    }
    return ret;
}

STATUS NATDVBSTRINGUTIL_DeSerialiseDVBStringToEngineDVBString(
    _in_ NatEnv *env, _in_ jobject jObjDvbString, _out_ DVB_STRING *dvb_str)
{
    JNI_DVB_STRING_OBJREF jni_dvb_str = NULLVAL;
    STATUS ret = ERROR;
    jstring jTempString = 0;

    if (jObjDvbString != 0)
    {
        jni_dvb_str = (JNI_DVB_STRING_OBJREF)NAT_GET_OBJREF(env, jObjDvbString);
        if ((jni_dvb_str != NULLVAL) && (dvb_str != NULL))
        {
            dvb_str->dvb_charset = NAT_GET_INT(env, jni_dvb_str, dvbCharacterSet);

            jTempString = NAT_GET_OBJECT(env, jni_dvb_str, dvbString, NAT_SIG_JSTRING);
            if (jTempString != 0)
            {
                JavaStringToDVBCUBYTEArray(env, jTempString, dvb_str->dvb_string,
                    MAX_STRING_LEN, (USHORT)dvb_str->dvb_charset);
            }
            ret = OK;
        }
    }
    return ret;
}

/* Deserialize a DVB String java object in to DVB_STRING structure. 
   This function does not determine the dvb_charset from the dvb_string.
   It relies on the dvb_charset present in the DVB String java object.
*/
STATUS NATDVBSTRINGUTIL_DeSerialiseDVBStringObjToEngineDVBString(
    _in_ NatEnv *env, _in_ jobject jObjDvbString, _out_ DVB_STRING *dvb_str)
{
    JNI_DVB_STRING_OBJREF jni_dvb_str = NULLVAL;
    STATUS ret = ERROR;
    jstring jTempString = 0;

    if (jObjDvbString != 0)
    {
        jni_dvb_str = (JNI_DVB_STRING_OBJREF)NAT_GET_OBJREF(env, jObjDvbString);
        if ((jni_dvb_str != NULLVAL) && (dvb_str != NULL))
        {
            dvb_str->dvb_charset = NAT_GET_INT(env, jni_dvb_str, dvbCharacterSet);

            jTempString = NAT_GET_OBJECT(env, jni_dvb_str, dvbString, NAT_SIG_JSTRING);
            if (jTempString != 0)
            {
                JavaDVBStringToDVBCUBYTEArray(env, jTempString, dvb_str, MAX_STRING_LEN);
            }
            ret = OK;
        }
    }
    return ret;
}