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
*  File Name           :  cookie.c
*  Author              :  Steve Coul
*  Originated          :
*
*  Description         :  Implementation of com.nds.core.TransientCookie native methods
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:   Couls  $$Date:   18 Apr 2002 12:55:26  $
*
******************************************************************************/
#include <string.h>
#ifndef FEATURE_STANDARD_JNI
#include "vm_defs.h"
#include "mchai.h"
#endif 
#if API >= 40
#include "xtvtypes.h"
#endif
#include "type.h"
#include "apitype.h"
#include "apigui.h"
#include "apisienq.h"
#include "device.h"
#include "apisvm.h"
#include "appmgr.h"
#include "natdata.h"
#include "com_nds.h"
#include "nds_comm.h"

#include "api_ieng.h"
#include "nat.h"
#include "hditype.h"
#include "apievent.h"
#if API >= 40
#include "xtv1_037.h"
#endif
#include "apiinit.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apicagen.h"
#include "api_cmm.h"
#include "apimodem.h"
#include "apidld.h"
#include "api_ffs.h"
#include "apicontext.h"
#include "locator.h"
/* Navigator */
#include "navitypes.h"
#include "parambagtypes.h"
#include "parambagapi.h"
#include "naviapi.h"

/* Nvram Includes */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* Girgit */
#include "gimtypes.h"

#ifndef FEATURE_STANDARD_JNI
#include "mch_intf.h"
#endif

/* AppEngine specific headers */
#include "appbase.h"
#include "transportstream.h"
#include "networksearch.h"
#include "system.h"
#include "remotebook.h"
#include "vod.h"
#include "dvbsim.h"
#include "streamstate.h"
#include "onsim.h"
#include "parental.h"
#include "videoguard.h"
#include "simonitoring.h"

#include "housekeeping.h"
#include "storage.h"
#include "autofav.h"
#include "epgads.h"
#include "dlna.h"
#include "clientdef.h" 
#include "applog.h"
#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params) EPGE_COOKIE_DBG(params)
#else
    #define EPGE_DBG(params)
#endif


/* The cookie infrastructure will now support cookie entries in unicode also.
there will be two cookie files maintained now, one for unicode and other for non-unicode.
cookies from java app will by default be considered as unicode and from HTML apps, non-unicode.
backward compatibility for java apps able to read non-unicode cookies will continue.
EPG can reset any other cookie also if IGNORE_SCHEMA_TYPE_FOR_COOKIES is enabled. */


/*Don't remove this native call though not used in code - required for maintaining
compatibility for non-incremental fdr compiled against fdcon 2.4*/
NATEXPORT jboolean NATCALL Java_com_nds_core_TransientCookie_setCookie(NatEnv *env , jclass thisClass, jstring jCookie )
{
    STATUS  status  =   ERROR;
    jboolean rc = (jboolean)0;

    EPGE_ENTRY_DBG(("TransientCookie_setCookie "));

    if ( CollapseJavaStringToANSI( env, jCookie ) > 0 )
    {
        status = APISetCookie( gFDRUrl, (UBYTE *)tempStringBuffer, COOKIE_LIFESPAN_TRANSIENT, FALSE, FALSE );
        if ( status == OK)
        {
            rc = (jboolean)1;  
        }

        EPGE_DBG(("TransientCookie_setCookie -> gFDRUrl = 0x%x, tempStringBuffer = 0x%x, status = %d, rc = %d ",
                (char *)gFDRUrl, (char *)tempStringBuffer, status, rc));

    }

    EPGE_EXIT_DBG(("TransientCookie_setCookie "));

    return rc;
}

/*Don't remove this native call though not used in code - required for maintaining
compatibility for non-incremental fdr compiled against fdcon 2.4*/
NATEXPORT jint NATCALL Java_com_nds_core_TransientCookie_getCookieFile(NatEnv *env , jclass thisClass, jbyteArray returnArray )
{
    jint    rc = (jint)-1;
    USHORT  length;

    UBYTE   *cookieFile     =   NULL;

    EPGE_ENTRY_DBG(("TransientCookie_getCookieFile "));

    if ( APIGetAllCookies( gFDRUrl, &cookieFile, TRUE, FALSE ) == OK )
    {
        EPGE_DBG(("TransientCookie_getCookieFile -> gFDRUrl = 0x%x, cookieFile = 0x%x ",
                (char *)gFDRUrl, (char *)cookieFile));

        if ( cookieFile != NULL )
        {
            if ( APIStrLen( cookieFile, &length ) == OK )
            {
                EPGE_DBG(("TransientCookie_getCookieFile -> length = %d ", length));

                if ( returnArray == (jbyteArray)0 )
                {
                    rc = (jint)length;
                } else {


					jbyte *a = NAT_GET_BYTEARRAY_ELEMENTS(env, returnArray);
					jsize len = NAT_GET_ARRAY_LEN(env, returnArray);
					if(a != NULL)
					{
						if ( length <= (USHORT)len )
                    {
                        EPGE_DBG(("TransientCookie_getCookieFile -> length = %d, len = %d ", length, len));
                        if ( APIStrCpy((UBYTE*)a, cookieFile) == OK )
                        {
                            rc = (jint)length;
                        }
						}
						NAT_RELEASE_BYTEARRAY_ELEMENTS(env,returnArray,a);
					}
					else
					{
						EPGE_DBG(("TransientCookie_getCookieFile -> a is NULL "));
                    }
                }
            }
            EPGE_DBG(("TransientCookie_getCookieFile calling APIReleaseCookieString "));
            APIReleaseCookieString( cookieFile );
        }

    }

    EPGE_DBG(("TransientCookie_getCookieFile -> rc = %d ", rc ));

    EPGE_EXIT_DBG(("TransientCookie_getCookieFile "));

    return rc;
}

static STATUS GetLen(const UBYTE *string, USHORT *length, jboolean isUnicode);
static USHORT CollapseJavaString( void *env, jstring javaString );

NATEXPORT jboolean NATCALL Java_com_nds_core_TransientCookie_setCookie_1Unicode(NatEnv *env , jclass thisClass, jstring jCookie, jboolean unicode )
{
    STATUS  status  =   ERROR;
    jboolean rc = (jboolean)0;
    BOOLEAN ignoreSchemaType = FALSE;
    USHORT ret_status = -1;
#ifdef IGNORE_SCHEMA_TYPE_FOR_COOKIES
    UBYTE temp_fdr[MAX_URL_LENGTH] = {0};
    UBYTE app_fdr[MAX_URL_LENGTH] = {0};
#endif

    EPGE_ENTRY_DBG(("TransientCookie_setCookie_1Unicode "));
#ifdef IGNORE_SCHEMA_TYPE_FOR_COOKIES
    EPGE_DBG(("TransientCookie_setCookie_1Unicode :: IGNORE_SCHEMA_TYPE_FOR_COOKIES defined url [%s]\n", gFDRUrl));
    APPMGRInvokeOperation(APPMGR_CB_GET_CLIENT_APP_FDR_NAME, (void*)temp_fdr);
    APIStrCpy(app_fdr, (const UBYTE*) "file:"); /* Prefix "file:", as core expects szURL in this format -> "file:/filename.fdr"*/
    APIStrCat(app_fdr, (const UBYTE *) temp_fdr);
    APIStrCmp((const UBYTE *)gFDRUrl,(const UBYTE *)app_fdr,&ignoreSchemaType) ;
    /*ignore schema type while setting cookie in case the request is from EPG*/
    /*It means we are allowing EPG to overwrite cookie set by any other application*/
#else
    EPGE_DBG(("TransientCookie_setCookie_1Unicode :: IGNORE_SCHEMA_TYPE_FOR_COOKIES not defined!! url [%s]\n", gFDRUrl));
#endif
	if(CLIENT_IgnoreShemaTypeInCookiesForAllApps())
	{
		ignoreSchemaType = TRUE;
		EPGE_DBG(("TransientCookie_setCookie -> Schema check is disabled for all applications "));
	}
    if(unicode == NAT_TRUE)
    {
        ret_status = CollapseJavaString( env, jCookie );
    }
    else
    {
        ret_status = CollapseJavaStringToANSI( env, jCookie );
    }

    if(ret_status > 0)
    {
        status = APISetCookie( gFDRUrl, (UBYTE *)tempStringBuffer, COOKIE_LIFESPAN_TRANSIENT, unicode, ignoreSchemaType );
        if ( status == OK)
        {
            rc = (jboolean)1;
        }

        EPGE_DBG(("TransientCookie_setCookie -> gFDRUrl = 0x%x, tempStringBuffer = 0x%x, status = %d, rc = %d ",
                                                            (char *)gFDRUrl, (char *)tempStringBuffer, status, rc));
    }

    EPGE_EXIT_DBG(("TransientCookie_setCookie "));

    return rc;
}

NATEXPORT jint NATCALL Java_com_nds_core_TransientCookie_getCookieFile_1Unicode(NatEnv *env , jclass thisClass, jbyteArray returnArray, jboolean isUnicode )
{
    jint    rc = (jint)-1;
    USHORT  length;
    UBYTE   *cookieFile     =   NULL;
	jbyte *a = NULL;
	u16 len = 0;

    EPGE_ENTRY_DBG(("TransientCookie_getCookieFile "));

    if ( APIGetAllCookies( gFDRUrl, &cookieFile, TRUE,  (BOOLEAN)isUnicode) == OK )
    {
        EPGE_DBG(("TransientCookie_getCookieFile -> gFDRUrl = 0x%x, cookieFile = 0x%x ",
                (char *)gFDRUrl, (char *)cookieFile));

        if ( cookieFile != NULL )
        {
            if ( GetLen( cookieFile, &length, isUnicode) == OK )
            {
                EPGE_DBG(("TransientCookie_getCookieFile -> length = %d ", length));

                if ( returnArray == (jbyteArray)0 )
                {
                    rc = (jint)length;
                } else {
                    a = NAT_GET_BYTEARRAY_ELEMENTS(env, returnArray);
					if(a != NULL)
					{
	                    len = NAT_GET_ARRAY_LEN(env, returnArray);
	                    if ( length <= len )
	                    {
	                        EPGE_DBG(("TransientCookie_getCookieFile -> length = %d, len = %d ", length, len));
	                        if(memcpy (a,cookieFile,len))
	                        {
	                            rc = (jint)length;
	                        }
	                    }
						NAT_RELEASE_BYTEARRAY_ELEMENTS(env, returnArray, a);
					}
                }
            }
            EPGE_DBG(("TransientCookie_getCookieFile calling APIReleaseCookieString "));
            APIReleaseCookieString( cookieFile );
        }

    }

    EPGE_DBG(("TransientCookie_getCookieFile -> rc = %d ", rc ));

    EPGE_EXIT_DBG(("TransientCookie_getCookieFile "));

    return rc;
}

static STATUS GetLen(const UBYTE *string, USHORT *length, jboolean isUnicode)
{
    USHORT i = 0;
    STATUS ret = ERROR;
    if(isUnicode)
    {
        while( !((string[i] == '\0') && (string[i+1] == '\0')) )
        {
            i = i+2;
        }
        i += 2;
        ret = OK;
    }
    else
    {
        ret = APIStrLen( string, &i );
    }
    *length = i;
    return ret;
}


static USHORT CollapseJavaString( void *env, jstring javaString )
{
    USHORT rc = -1;
    USHORT rc1 = -1;
    USHORT len = 0;
    jchar *chars = NULL;

    EPGE_ENTRY_DBG(("CollapseJavaString"));
	
	
    chars = NAT_GET_STRING_CHARS(env, javaString);
	
	if(chars != NULL)
	{
	
	len = (USHORT)NAT_GET_STRING_LEN(env, javaString);

    if ( ( javaString != 0 ) && ( len <= MAX_STRING_BUFFER_SIZE ) )
    {
        rc = 0;
        rc1 = 0;
        while ( rc<len )
        {
            tempStringBuffer[rc1] = (UBYTE)((chars[rc]&0xFF00)>>8);
            rc1++;
            tempStringBuffer[rc1] = (UBYTE)(chars[rc]&0x0FF);
            rc++;
            rc1++;
        }
        tempStringBuffer[rc1] = '\0';
        rc1++;
        tempStringBuffer[rc1] = '\0';
    }
	
	NAT_RELEASE_STRING_CHARS(env, javaString, chars);
	
	}
    EPGE_EXIT_DBG(("CollapseJavaString"));
    return rc;
}



