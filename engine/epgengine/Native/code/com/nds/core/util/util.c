/*****************************************************************************
*  Copyright (c) 2002  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  Karakatoa
*  Task/Module Name    :  VM native methods
*  File Name           :  util.c
*  Author              :  Steve Coul
*  Originated          :
*
*  Description         :  Misc utility code, native support
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.3  $$Author:   nishanthcv  $$Date:   Mar 08 2007 21:43:58  $
*
******************************************************************************/

#ifndef FEATURE_STANDARD_JNI
#include "vm_defs.h"
#include "mchai.h"
#endif


#include "type.h"
#include "device.h"
#include "xtv1_037.h"

#include "apitype.h"
#include "apisvm.h"

#include "apisienq.h"

#include "apiinit.h"
#include "apigui.h"
#include "apiofs.h"
#include "apiprov.h"
#include "api_ffs.h"
#include "apicontext.h"
#include "locator.h"

#include "natdata.h"
#include "com_nds.h"
#include "nat.h"
#include "natutil.h"
#include "jni.h"
#include "apixdbg.h"
#include "applog.h"

/* Nvram Includes */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

#ifdef FEATURE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT
#include "apidld.h"
#include "appbase.h"
#include "istorage.h"
#include "networksearch.h"
#include "system.h"
#include "xtvcontrol.h"
#endif


#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params)   EPGE_UTIL_DBG(params)
#else
    #define EPGE_DBG(params)
#endif



typedef struct
{
    jbyteArray  database;
    jbyteArray  sizeFields;
    jint        nRecords;
    jint        sizeRecord;
} JavaBitFieldRecordStruct;

#ifndef FEATURE_STANDARD_JNI
	typedef JavaBitFieldRecordStruct * JavaBitFieldRecordStruct_objref;
#else
	typedef jobject JavaBitFieldRecordStruct_objref;
#endif

#define     EPG_MAX_COMPONENT_NAME_SIZE  (10)
#define     EPG_MAX_FILE_NAME_SIZE  (40)
#define     EPG_MAX_FUNC_NAME_SIZE  (76)
#define     EPG_MAX_DEBUG_MSG_SIZE  (256)

#ifdef FEATURE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT
#define MAX_OSD_STRING_LENGTH (2048)
#endif /*FEATURE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT*/

extern void InteractiveSendRs232Info(UBYTE *debug_str);

NATEXPORT jint NATCALL Java_com_nds_core_util_BitfieldDataRecord_nativeGet(NatEnv* env, jobject t, jint record, jint index )
{

	JavaBitFieldRecordStruct_objref bf;
	jbyteArray byte_array1 = 0;
	jbyteArray byte_array2 = 0;
	UBYTE *database;
	UBYTE *sizeFields;
    jint    rc = 0;
    int     i = 0;
    int     bitIndex = 0;
    int     bitsToCopy = 0;
    UBYTE   current;
    int     bitsLeft = 0;

    if(t != (jobject)0)
    {
        bf = (JavaBitFieldRecordStruct_objref)NAT_GET_OBJREF(env, t);
        byte_array1 = NAT_GET_OBJECT(env, bf, database, "[B");
        byte_array2 = NAT_GET_OBJECT(env, bf, sizeFields, "[B");
        database              = (UBYTE*)NAT_GET_BYTEARRAY_ELEMENTS(env,byte_array1);
        sizeFields              = (UBYTE*)NAT_GET_BYTEARRAY_ELEMENTS(env,byte_array2);
        EPGE_ENTRY_DBG((" core_util_BitfieldDataRecord_nativeGet "));

        if((database != NULL) &&(sizeFields != NULL))
        {
            bitIndex = (int)( record * NAT_GET_INT(env, bf, sizeRecord));
            for ( i = 0; i < (int)index; i ++ )
            {
                bitIndex+=(int)sizeFields[i];
            }

            bitsToCopy = sizeFields[ index ];

            database+=( bitIndex / 8 );
            bitIndex%=8;

            current = *database++;
            bitsLeft = 8 - bitIndex;
            while( bitIndex-- > 0 ) current<<=1;

            while( bitsToCopy-- > 0 )
            {
                rc=rc<<1;
                if ( current & 0x080 ) rc|=1;
                current<<=1;
                bitsLeft--;
                if ( bitsLeft == 0 )
                {
                    current = *database++;
                    bitsLeft = 8;
                }
            }

            if(database != NULL)
            {
                NAT_RELEASE_BYTEARRAY_ELEMENTS(env, byte_array1, database);
            }

            if(sizeFields != NULL)
            {
                NAT_RELEASE_BYTEARRAY_ELEMENTS(env, byte_array2, sizeFields);
            }
        }
    }

    EPGE_EXIT_DBG((" core_util_BitfieldDataRecord_nativeGet "));
    return rc;
}


/*
typedef struct tagJava_Lang_StringBuffer
{
    ULONG   unknown1;
    ULONG   count;
    ULONG   unknown2;
    USHORT  maxLength;
    USHORT  data;
} Java_Lang_StringBuffer;*/

typedef struct tagJava_Lang_StringBuffer
{
	jobjectArray data;
	jint count;
} Java_Lang_StringBuffer;
#ifndef FEATURE_STANDARD_JNI
	typedef Java_Lang_StringBuffer * Java_Lang_StringBuffer_OBJREF;
#else
	typedef jobject Java_Lang_StringBuffer_OBJREF;
#endif

/* Convert UTF8 string to Java Unicode ( UCS2 and UTF16 are considered Java Unicode(2bytes) */
NATEXPORT jboolean NATCALL Java_com_nds_core_util_UTF8String_utf8ToUcs2( NatEnv *env, jclass thisClass, jbyteArray jSource, jint jSourceLen, jobject jStringBuffer, jobject jLength )
{
    jboolean rc = FALSE;
    STATUS status = ERROR;
    UBYTE *srcUTF8 = NULL;
    ULONG srcLen = (ULONG)jSourceLen;
    Java_Lang_StringBuffer_OBJREF dest = (Java_Lang_StringBuffer_OBJREF)NAT_GET_OBJREF( env, jStringBuffer );
    NAT_INT_OBJREF pdstLen = (NAT_INT_OBJREF)NAT_GET_OBJREF(env, jLength );
    USHORT dstLenTemp = 0;
    USHORT *dstUCS2 = NULL;
    jobjectArray data_array;
    if (pdstLen == NULLVAL)
    {
        return rc;
    }
    NAT_SET_INT(env, pdstLen, value, 0);
    if (srcLen == 0)
    {
        return TRUE; /* To return a empty string object instead of null from UTF8String.toString() */
    }
    srcUTF8 = (UBYTE *)NAT_GET_BYTEARRAY_ELEMENTS(env, jSource);

    if(srcUTF8 != NULL)
    {
        if(dest != NULL)
        {

            data_array = NAT_GET_OBJECT(env, dest, data, "[C");
            dstUCS2 =(USHORT *)NAT_GET_CHARARRAY_ELEMENTS(env, data_array);
        }
        EPGE_ENTRY_DBG((" core_util_UTF8String_utf8ToUcs2 "));
        /* Perform decode */
        status = NDS_COM_convertUTF8StringArrayToJavaString(srcUTF8, srcLen, dstUCS2, &dstLenTemp);
        if(status == OK)
        {
            rc = (jboolean)TRUE;
    	 NAT_SET_INT(env, pdstLen, value, dstLenTemp);
            if(dest != NULLVAL)
            {
    		NAT_SET_INT(env, dest, count, dstLenTemp);
    		NAT_RELEASE_CHARARRAY_ELEMENTS(env, dest, dstUCS2);
            }
        }

        NAT_RELEASE_BYTEARRAY_ELEMENTS(env, jSource, srcUTF8);

    }

    EPGE_EXIT_DBG((" core_util_UTF8String_utf8ToUcs2 "));
    return rc;
}


NATEXPORT void NATCALL Java_com_nds_core_util_Debug_natPrintLog(NatEnv* env, jclass thisClass, jbyte comp_id, jbyte severity_level, jstring file_name, jstring func_name, jstring debug_msg)
	{
		 UBYTE debug_message[EPG_MAX_DEBUG_MSG_SIZE] = {0};
#if API >= 40
		 UBYTE filename[EPG_MAX_FILE_NAME_SIZE]		 = {0};
		 UBYTE funcname[EPG_MAX_FUNC_NAME_SIZE]		 = {0};

         JavaStringToCUBYTEArray(env, file_name, (UBYTE *)filename, EPG_MAX_FILE_NAME_SIZE-1);
         JavaStringToCUBYTEArray(env, func_name, (UBYTE *)funcname, EPG_MAX_FUNC_NAME_SIZE-1);
#endif

         JavaStringToCUBYTEArray(env, debug_msg, (UBYTE *)debug_message, EPG_MAX_DEBUG_MSG_SIZE-1);

#if API >= 40
		APIDebug ( (UBYTE)comp_id, (char *)filename, (char *)funcname,0, severity_level, (const char *)debug_message);
#else
		InteractiveSendRs232Info((UBYTE *)debug_message);
#endif
	}

NATEXPORT jbyte NATCALL Java_com_nds_core_util_Debug_natRegisterXdebugComponent(NatEnv* env, jclass thisClass, jstring comp_name, jboolean enable)
	{
		jbyte    jcompId		  = INVALID_COMP_ID;
#if API >= 40
		UBYTE compname[EPG_MAX_COMPONENT_NAME_SIZE] = {0};
		UBYTE compId			= 0;
		char *version_string	= NULL;
		UBYTE unit_test_cb		= 0;
		STATUS      status      = ERROR                 ;

        JavaStringToCUBYTEArray(env, comp_name, (UBYTE *)compname, EPG_MAX_COMPONENT_NAME_SIZE-1);
        #ifdef FEATURE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT
            enable 			= FALSE;
        #endif

		status = APIRegisterCompXDebug((const char *)compname, &compId, enable, ELOG_NORMAL_DBG,(const char *)version_string, &unit_test_cb);
		if(status == OK)
		{
			jcompId = compId;
		}
		return jcompId;
#else
		return jcompId;
#endif
	}

NATEXPORT jbyte NATCALL	Java_com_nds_core_util_Debug_natGetEngineXDebugComponentId(NatEnv* env, jclass thisClass)
{
	return g_epge_comp_id;
}

#ifdef FEATURE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT
NATEXPORT jstring NATCALL Java_com_nds_core_util_DebugControl_natgetDebugOSD(NatEnv* env, jclass thisClass, jint jcurrKey, jint jnumOfLines, jint jcharsPerLine)
{
    jstring display_string = 0;
    XCHAR osd_msg[MAX_OSD_STRING_LENGTH] = {'\0'};
    USHORT length = 0;
    ULONG osd_len = 0;
    XSTATUS status = XSTATUS_ERROR;

    if (jnumOfLines != 0  &&  jcharsPerLine != 0)
    {
        osd_len = jnumOfLines * jcharsPerLine;
        if (osd_len >= MAX_OSD_STRING_LENGTH)
        {
              osd_len = MAX_OSD_STRING_LENGTH -1;
              jnumOfLines = osd_len/jcharsPerLine;
        }

        status = ENGAPIXtvControlXdebugGetOSD((ULONG)jcurrKey, (USHORT)jnumOfLines, osd_len, osd_msg, &length);

        if (status == XSTATUS_OK)
        {
            display_string = JavaStringFromCDataArray(env, (UBYTE*)osd_msg, length);
        }
    }
    return display_string;
}
#endif /*FEATURE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT*/

NATEXPORT jstring NATCALL Java_com_nds_core_util_Locale_natGetCountryName( NatEnv *env, jclass thisClass, jstring jdvbCountryCode)
{
    jstring jCountryNameString = 0;
    UBYTE country_name[MAX_COUNTRY_NAME_LENGTH];
    COUNTRY_CODE country_code = {0};
    
    if ( env != NULL) 
    {
        memset(&country_name, 0x00, MAX_COUNTRY_NAME_LENGTH);
        JavaStringToCUBYTEArray(env, jdvbCountryCode, &country_code.country, COUNTRY_CODE_MAX_LENGTH);
        if (OK == ENGAPIAppbaseGetCountryName(&country_code, &country_name))
        {
            jCountryNameString = JavaStringFromCByteArray(env, &country_name);
        }

    }

    return jCountryNameString;
}

