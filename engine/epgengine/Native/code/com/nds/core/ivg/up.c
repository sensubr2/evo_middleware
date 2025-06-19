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
*  File Name           :  up.c
*  Author              :  Steve Coul
*  Originated          :
*
*  Description         :  Implementation of com.nds.core.iVideoGuard.UserProfile native methods
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.12  $$Author:   sreenathr  $$Date:   May 22 2007 14:33:22  $
*
******************************************************************************/

#include <string.h>
#include <stdlib.h>
#include <stdio.h>

#include "type.h"
#if API >= 40
#include "xtvtypes.h"
#endif
/* XTV related Header files */
#include "xtv1_037.h"

#include "apitype.h"
#include "apicagen.h"
#include "n3t309.h"
#include "itv_ivg.h"

#include "device.h"
#include "apisvm.h"
#include "apisienq.h"
#include "apigui.h"
#include "appmgr.h"

#include "apiofs.h"
#include "apiprov.h"
#include "api_ffs.h"
/* Nvram */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* AppEngine specific headers */
#include "appbase.h"
#include "parental.h"
#include "videoguard.h"
#ifdef FEATURE_CHANNEL_SEGMENTATION
#include "channelsegmentation.h"
#endif /*FEATURE_CHANNEL_SEGMENTATION*/

#ifndef FEATURE_STANDARD_JNI
#include "vm_defs.h"
#include "mchai.h"
#endif

#include "natdata.h"
#include "nds_comm.h"
#include "com_nds.h"
#include "nat.h"
#include "applog.h"


#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params)   EPGE_IVG_DBG(params)
#else
    #define EPGE_DBG(params)
#endif

/**
 * Maximum length of a string propery is characters (excluding NULL).
 */
#define MAX_STRING_PROP_LEN_USERPROFILE (81)

/* these must match the index values passed by getAttribute(index) */
#define IVGUP_ATTRIBUTE_SPENDINGLIMIT       (-1)
#define IVGUP_ATTRIBUTE_STBID               (-2)
#define IVGUP_ATTRIBUTE_ISLOCKED            (-3)
#define IVGUP_ATTRIBUTE_ISXTV               (-4)
#define MAX_SERVICE_BITMAP_BLOCK_RECORD_DATA         (256)
#define SERVICE_BITMAP_BLOCK_RECORD_HEADER_SIZE      (20)

/**
 * This structure reflects the data organisation of the java object UserProfile. If
 * the Java changes, so must this.
 *
 * It's used to return property values from the native code.
 */
typedef struct tagUserProfile
{
    jbyteArray  regionBits;
    jbyteArray  returnByteArray;
    jobject     permissionString;
    jobject     returnString;
    jint        returnInt;
    jboolean    returnBool;
} UserProfile;

#ifdef FEATURE_STANDARD_JNI
	typedef jobject UserProfile_type;
#else
	typedef UserProfile* UserProfile_type;
#endif
static jint GetIntVariableProperty(NatEnv *env, jobject jthis, int property);

static jint GetSpendingLimit(NatEnv *env, jobject jthis);
static jint GetStbID(NatEnv *env, jobject jthis);

/* Capabilities */

/**
 * Query the availability of individialisation support.
 */
NATEXPORT jboolean NATCALL Java_com_nds_core_iVideoGuard_UserProfile_supported( NatEnv *env , jobject jthis )
{
    jboolean rc = (jboolean)0;
    unsigned char is_supported[10];
    int length = 10;
    int ivg_status;
    EPGE_ENTRY_DBG((" iVideoGuard_UserProfile_supported "));
    ivg_status = iVG_GetIvgCapabilities(IVG_INDIVIDUALIZATION_SUPPORT, &length, is_supported);

    EPGE_DBG(("iVideoGuard_UserProfile_supported => iVG_GetIvgCapabilities() returned status= %s\n", APIConvertSSFAPIErrorCodeToString(ivg_status)));

    if ((ivg_status == IVG_STATUS_OK) || (ivg_status == IVG_STATUS_INSUFFICIENT_BUFFER_SIZE))
    {
        if (is_supported[0] == IVG_SUPPORTED)
        {
            rc = NAT_TRUE;
        }
    }
    EPGE_EXIT_DBG((" iVideoGuard_UserProfile_supported "));

    return rc;
}

/* User Profile */

/**
 * Get a property from the iVG UserProfile which is represented as a 4 byte MSB Integer.
 * Store INT value in java object, and return ivg_status code.
 */
static
jint getInt32Property( NatEnv *env, jobject jthis, int property )
{
	UserProfile_type up;
    UBYTE           *permission =   NULL;
    int             rc = 0;
    UBYTE           buffer[4];
    int             bufferLen = 4;
    char            appId[APP_ID_DESCRIPTOR_LEN];

    APPMGRGetAppId((UBYTE *)appId, gFDRUrl);
	if(jthis != 0)
	{
		up = (UserProfile_type)NAT_GET_OBJREF(env, jthis);
		if ( NAT_GET_OBJECT(env, up, permissionString, "Ljava/lang/String;"))
    {
			CollapseJavaStringToANSI( env, NAT_GET_OBJECT(env, up, permissionString, "Ljava/lang/String;") );
        permission = tempStringBuffer;
    }




          EPGE_DBG(("getInt32Property => iVG_GetUserProfile([ appID[0]= %d appID[1]= %d appID[2]= %d appID[3]= %d appID[4]= %d ]) ",appId[0],
                            appId[1],
                            appId[2],
                            appId[3],
                            appId[4]));
          EPGE_DBG(("getInt32Property => iVG_GetUserProfile([ appID[5]= %d appID[6]= %d appID[7]= %d appID[8]= %d appID[9]= %d ])",appId[5],
                            appId[6],
                            appId[7],
                            appId[8],
                            appId[9]));

          EPGE_DBG(("getInt32Property => iVG_GetUserProfile((%s), %s, %d,  buf[0]= 0x%02x buf[1]= 0x%02x buf[2]= 0x%02x buf[3]= 0x%02x)\n",permission,
                            APIConvertiVGPropertyToString(property),
                               bufferLen,
                               buffer[0],
                               buffer[1],
                               buffer[2],
                               buffer[3]));
    rc = IVG_GETUSERPROFILE(appId, permission, property, &bufferLen, buffer);

        EPGE_DBG(("getInt32Property => iVG_GetUserProfile([ appID[0]= %d appID[1]= %d appID[2]= %d appID[3]= %d appID[4]= %d ])",appId[0],
                            appId[1],
                            appId[2],
                            appId[3],
                            appId[4]));

        EPGE_DBG(("getInt32Property => iVG_GetUserProfile([ appID[5]= %d appID[6]= %d appID[7]= %d appID[8]= %d appID[9]= %d ])",appId[5],
                            appId[6],
                            appId[7],
                            appId[8],
                            appId[9]));

         EPGE_DBG(("getInt32Property => iVG_GetUserProfile((%s), %s, %d,  buf[0]= 0x%02x buf[1]= 0x%02x buf[2]= 0x%02x buf[3]= 0x%02x) => %s\n",permission,
                            APIConvertiVGPropertyToString(property),
                            bufferLen,
                               buffer[0],
                               buffer[1],
                               buffer[2],
                               buffer[3],
                               APIConvertiVGErrorCodeToString(rc)));

    if ( rc == IVG_STATUS_OK )
    {
        ULONG returnNum = 0;
        returnNum=buffer[0];
        returnNum<<=8;
        returnNum+=buffer[1];
        returnNum<<=8;
        returnNum+=buffer[2];
        returnNum<<=8;
        returnNum+=buffer[3];
			NAT_SET_INT(env, up, returnInt, (jint)returnNum);
    }
	}
    return (jint)rc;
}

/**
 * Get a property from the iVG UserProfile which is represented as a 2 byte MSB Integer.
 * Store INT value in java object, and return ivg_status code.
 */
static
jint getInt16Property( NatEnv *env, jobject jthis, int property )
{
	UserProfile_type up;
    UBYTE           *permission =   NULL;
    int             rc = 0;
    UBYTE           buffer[2];
    int             bufferLen = 2;
    char            appId[APP_ID_DESCRIPTOR_LEN];

    APPMGRGetAppId((UBYTE *)appId, gFDRUrl);

	if(jthis != 0)
	{
		up = (UserProfile_type)NAT_GET_OBJREF(env, jthis);
		if ( NAT_GET_OBJECT(env, up, permissionString, "Ljava/lang/String;"))
    {
			CollapseJavaStringToANSI( env, NAT_GET_OBJECT(env, up, permissionString, "Ljava/lang/String;") );
        permission = tempStringBuffer;
    }



         EPGE_DBG(("getInt16Property => iVG_GetUserProfile([ appID[0]= %d appID[1]= %d appID[2]= %d appID[3]= %d appID[4]= %d ]) ",appId[0],
                            appId[1],
                            appId[2],
                            appId[3],
                            appId[4]));

          EPGE_DBG(("getInt16Property => iVG_GetUserProfile([ appID[5]= %d appID[6]= %d appID[7]= %d appID[8]= %d appID[9]= %d ])",appId[5],
                            appId[6],
                            appId[7],
                            appId[8],
                            appId[9]));

          EPGE_DBG(("getInt16Property => iVG_GetUserProfile((%s), %s, %d, buf[0]= 0x%02x buf[1]= 0x%02x)\n",permission,
                            APIConvertiVGPropertyToString(property),
                            bufferLen,
                               buffer[0],
                               buffer[1]));
    rc = IVG_GETUSERPROFILE(appId, permission, property, &bufferLen, buffer);

         EPGE_DBG(("getInt16Property => iVG_GetUserProfile([ appID[0]= %d appID[1]= %d appID[2]= %d appID[3]= %d appID[4]= %d ]) ",appId[0],
                            appId[1],
                            appId[2],
                            appId[3],
                            appId[4]));

          EPGE_DBG(("getInt16Property => iVG_GetUserProfile([ appID[5]= %d appID[6]= %d appID[7]= %d appID[8]= %d appID[9]= %d ])",appId[5],
                            appId[6],
                            appId[7],
                            appId[8],
                            appId[9]));

          EPGE_DBG(("getInt16Property => iVG_GetUserProfile((%s), %s, %d, buf[0]= 0x%02x buf[1]= 0x%02x) => %s\n",permission,
                            APIConvertiVGPropertyToString(property),
                            bufferLen,
                               buffer[0],
                               buffer[1],
                               APIConvertiVGErrorCodeToString(rc)));

    if ( rc == IVG_STATUS_OK )
    {
        ULONG returnNum = 0;
        returnNum=buffer[0];
        returnNum<<=8;
        returnNum+=buffer[1];
			NAT_SET_INT(env, up, returnInt, (jint)returnNum);
    }
	}
    return (jint)rc;
}

/**
 * Get a property from the iVG UserProfile which is represented as a 1 byte MSB Integer.
 * Store INT value in java object, and return ivg_status code.
 */
static
jint getInt8Property( NatEnv *env, jobject jthis, int property )
{
	UserProfile_type up = NULLVAL;
    UBYTE           *permission =   NULL;
    int             rc = 0;
    UBYTE           buffer[2];
    int             bufferLen = 1;
    char            appId[APP_ID_DESCRIPTOR_LEN];

    APPMGRGetAppId((UBYTE *)appId, gFDRUrl);
	if(jthis != (jobject)0)
	{
		up = (UserProfile_type)NAT_GET_OBJREF(env, jthis);
		if(NAT_GET_OBJECT(env, up, permissionString, "Ljava/lang/String;"))
    {
			CollapseJavaStringToANSI( env,NAT_GET_OBJECT(env, up, permissionString, "Ljava/lang/String;"));
        permission = tempStringBuffer;
    }



         EPGE_DBG(("getInt8Property => iVG_GetUserProfile([ appID[0]= %d appID[1]= %d appID[2]= %d appID[3]= %d appID[4]= %d ]) ",appId[0],
                            appId[1],
                            appId[2],
                            appId[3],
                            appId[4]));

       EPGE_DBG(("getInt8Property => iVG_GetUserProfile([ appID[5]= %d appID[6]= %d appID[7]= %d appID[8]= %d appID[9]= %d ])",appId[5],
                            appId[6],
                            appId[7],
                            appId[8],
                            appId[9]));

      EPGE_DBG(("getInt8Property => iVG_GetUserProfile((%s), %s, %d, buf[0]= 0x%02x buf[1]= 0x%02x) => %s\n",permission,
                            APIConvertiVGPropertyToString(property),
                            bufferLen,
                            buffer[0]));
    rc = IVG_GETUSERPROFILE(appId, permission, property, &bufferLen, buffer);



       EPGE_DBG(("getInt8Property => iVG_GetUserProfile([ appID[0]= %d appID[1]= %d appID[2]= %d appID[3]= %d appID[4]= %d ]) ",appId[0],
                            appId[1],
                            appId[2],
                            appId[3],
                            appId[4]));

        EPGE_DBG(("getInt8Property => iVG_GetUserProfile([ appID[5]= %d appID[6]= %d appID[7]= %d appID[8]= %d appID[9]= %d ])",appId[5],
                            appId[6],
                            appId[7],
                            appId[8],
                            appId[9]));


      EPGE_DBG(("getInt8Property => iVG_GetUserProfile((%s), %s, %d, buf[0]= 0x%02x buf[1]= 0x%02x) => %s\n",permission,
                            APIConvertiVGPropertyToString(property),
                            bufferLen,
                            buffer[0],
                            APIConvertiVGErrorCodeToString(rc)));
    if ( rc == IVG_STATUS_OK )
    {
			NAT_SET_INT(env, up, returnInt, (jint)buffer[0]);
    }
	}
    return (jint)rc;
}

/*****************************************************************************
*
* Function Name : GetIntVariableProperty
* Description   : Get a property from the iVG UserProfile that is represented
*                 as a variable length MSB Integer and store its value in the
*                 Java object. This will handle values that are represented
*                 with up to 32 bits (4 bytes).
*
* Arguments     : IN: env      - Pointer to runtime environment
*                 IN: jthis    - Java UserProfile object
*                 IN: property - Property ID
* Modifies      :
* Returns       : iVG status code
*
*****************************************************************************/
static jint GetIntVariableProperty(NatEnv *env, jobject jthis, int property)
{
    int rc = 0;
	UserProfile_type up = NULLVAL;
    UBYTE *permission = NULL;
    UBYTE buffer[4];
    int bufferLen = 0;
    char appId[APP_ID_DESCRIPTOR_LEN];

    APPMGRGetAppId((UBYTE *)appId, gFDRUrl);
	if(jthis != (jobject)0)
	{
		up = (UserProfile_type)NAT_GET_OBJREF(env, jthis);
		if(NAT_GET_OBJECT(env, up, permissionString, "Ljava/lang/String;"))
    {
			CollapseJavaStringToANSI(env, NAT_GET_OBJECT(env, up, permissionString, "Ljava/lang/String;"));
        permission = tempStringBuffer;
    }


            EPGE_DBG(("GetIntVariableProperty => iVG_GetUserProfile([ appID[0]= %d appID[1]= %d appID[2]= %d appID[3]= %d appID[4]= %d ]) ",appId[0],
                            appId[1],
                            appId[2],
                            appId[3],
                            appId[4]));

        EPGE_DBG(("GetIntVariableProperty => iVG_GetUserProfile([ appID[5]= %d appID[6]= %d appID[7]= %d appID[8]= %d appID[9]= %d ])",appId[5],
                            appId[6],
                            appId[7],
                            appId[8],
                            appId[9]));

         EPGE_DBG(("GetIntVariableProperty => iVG_GetUserProfile((%s), %s, %d, buf[0]= 0x%02x buf[1]= 0x%02x buf[2]= 0x%02x buf[3]= 0x%02x)\n",permission,
                            APIConvertiVGPropertyToString(property),
                            bufferLen,
                            buffer[0],
                            buffer[1],
                            buffer[2],
                            buffer[3]));
    rc = IVG_GETUSERPROFILE(appId, permission, property, &bufferLen, buffer);

      EPGE_DBG(("GetIntVariableProperty => iVG_GetUserProfile([ appID[0]= %d appID[1]= %d appID[2]= %d appID[3]= %d appID[4]= %d ]) ",appId[0],
                            appId[1],
                            appId[2],
                            appId[3],
                            appId[4]));

         EPGE_DBG(("GetIntVariableProperty => iVG_GetUserProfile([ appID[5]= %d appID[6]= %d appID[7]= %d appID[8]= %d appID[9]= %d ])",appId[5],
                            appId[6],
                            appId[7],
                            appId[8],
                            appId[9]));

         EPGE_DBG(("GetIntVariableProperty => iVG_GetUserProfile((%s), %s, %d, buf[0]= 0x%02x buf[1]= 0x%02x buf[2]= 0x%02x buf[3]= 0x%02x)\n",permission,
                            APIConvertiVGPropertyToString(property),
                            bufferLen,
                            buffer[0],
                            buffer[1],
                            buffer[2],
                            buffer[3],
                            APIConvertiVGErrorCodeToString(rc)));

    if(rc == IVG_STATUS_INSUFFICIENT_BUFFER_SIZE)
    {
        if(bufferLen > 4)
        {
            bufferLen = 4;
        }



        EPGE_DBG(("GetIntVariableProperty => iVG_GetUserProfile([ appID[0]= %d appID[1]= %d appID[2]= %d appID[3]= %d appID[4]= %d ]) ",appId[0],
                            appId[1],
                            appId[2],
                            appId[3],
                            appId[4]));

         EPGE_DBG(("GetIntVariableProperty => iVG_GetUserProfile([ appID[5]= %d appID[6]= %d appID[7]= %d appID[8]= %d appID[9]= %d ])",appId[5],
                            appId[6],
                            appId[7],
                            appId[8],
                            appId[9]));

          EPGE_DBG(("GetIntVariableProperty => iVG_GetUserProfile((%s), %s, %d,buf[0]= 0x%02xbuf[1]= 0x%02xbuf[2]= 0x%02xbuf[3]= 0x%02x)\n",permission,
                            APIConvertiVGPropertyToString(property),
                            bufferLen,
                            buffer[0],
                            buffer[1],
                            buffer[2],
                            buffer[3]));
        rc = IVG_GETUSERPROFILE(appId, permission, property, &bufferLen, buffer);

       EPGE_DBG(("GetIntVariableProperty => iVG_GetUserProfile([ appID[0]= %d appID[1]= %d appID[2]= %d appID[3]= %d appID[4]= %d ]) ",appId[0],
                            appId[1],
                            appId[2],
                            appId[3],
                            appId[4]));

         EPGE_DBG(("GetIntVariableProperty => iVG_GetUserProfile([ appID[5]= %d appID[6]= %d appID[7]= %d appID[8]= %d appID[9]= %d ])",appId[5],
                            appId[6],
                            appId[7],
                            appId[8],
                            appId[9]));

         EPGE_DBG(("GetIntVariableProperty => iVG_GetUserProfile((%s), %s, %d,buf[0]= 0x%02x buf[1]= 0x%02x buf[2]= 0x%02x buf[3]= 0x%02x)\n",permission,
                            APIConvertiVGPropertyToString(property),
                            bufferLen,
                            buffer[0],
                            buffer[1],
                            buffer[2],
                            buffer[3],
                            APIConvertiVGErrorCodeToString(rc)));

        if (rc == IVG_STATUS_OK)
        {
            int i;
            ULONG returnNum = 0;

            for(i = 0; i < bufferLen; i++)
            {
                returnNum <<= 8;
                returnNum += buffer[i];
            }
				NAT_SET_INT(env, up, returnInt, (jint)returnNum);
			}
        }
    }
    return (jint)rc;
}

/**
 * Get a property from the iVG UserProfile which is represented as a string of 'numChars'
 * Create java String()object, store in java object, and return ivg_status code.
 */
static
jint getStringProperty( NatEnv *env, jobject jthis, int property, int numChars )
{
	UserProfile_type up = NULLVAL;
    UBYTE           *permission =   NULL;
    int             rc = 0;
    UBYTE           buffer[ MAX_STRING_PROP_LEN_USERPROFILE ];
    int             bufferLen = numChars;
	jstring			jtempreturnString = 0;
    char            appId[APP_ID_DESCRIPTOR_LEN];
    buffer[ numChars] = '\0';
	if(jthis != (jobject)0)
	{
		up = (UserProfile_type)NAT_GET_OBJREF(env, jthis);
    APPMGRGetAppId((UBYTE *)appId, gFDRUrl);

		if( NAT_GET_OBJECT(env, up, permissionString, "Ljava/lang/String;") )
    {
			CollapseJavaStringToANSI( env, NAT_GET_OBJECT(env, up, permissionString, "Ljava/lang/String;") );
        permission = tempStringBuffer;
    }

    if ( numChars <= MAX_STRING_PROP_LEN_USERPROFILE )
    {


                EPGE_DBG(("getStringProperty => iVG_GetUserProfile([ appID[0]= %d appID[1]= %d appID[2]= %d appID[3]= %d appID[4]= %d ]) ",appId[0],
                            appId[1],
                            appId[2],
                            appId[3],
                            appId[4]));

           EPGE_DBG(("getStringProperty => iVG_GetUserProfile([ appID[5]= %d appID[6]= %d appID[7]= %d appID[8]= %d appID[9]= %d ])",appId[5],
                            appId[6],
                            appId[7],
                            appId[8],
                            appId[9]));

            EPGE_DBG(("getStringProperty => iVG_GetUserProfile((%s), %s, %d,  0x%x)\n",permission,
                            APIConvertiVGPropertyToString(property),
                            bufferLen,
                            buffer));
        rc = IVG_GETUSERPROFILE(appId, permission, property, &bufferLen, buffer);


        EPGE_DBG(("getStringProperty => iVG_GetUserProfile([ appID[0]= %d appID[1]= %d appID[2]= %d appID[3]= %d appID[4]= %d ]) ",appId[0],
                            appId[1],
                            appId[2],
                            appId[3],
                            appId[4]));

           EPGE_DBG(("getStringProperty => iVG_GetUserProfile([ appID[5]= %d appID[6]= %d appID[7]= %d appID[8]= %d appID[9]= %d ])",appId[5],
                            appId[6],
                            appId[7],
                            appId[8],
                            appId[9]));


            EPGE_DBG(("getStringProperty => iVG_GetUserProfile((%s), %s, %d,  0x%x)=> %s\n",permission,
                            APIConvertiVGPropertyToString(property),
                            bufferLen,
                            buffer,
                            APIConvertiVGErrorCodeToString(rc)));
        if ( rc == IVG_STATUS_OK )
        {
            /* This bit from mchai.c allocate_string_object() */
            u16 objSize     =   (u16)( ((( bufferLen + 1) + 0x01) & ~0x01) / 2 );

#ifndef FEATURE_STANDARD_JNI
			jtempreturnString = allocate_object( env, CLSID_STRING, objSize );
#else
				jtempreturnString = NAT_NEW_STRING(env,buffer,objSize);
#endif
				up = (UserProfile_type)NAT_GET_OBJREF(env, jthis);
				NAT_SET_OBJECT(env, up, returnString, "Ljava/lang/String;",jtempreturnString);
				if ( NAT_GET_OBJECT(env, up, returnString, "Ljava/lang/String;") != (jobject)0 )
            {
#ifndef FEATURE_STANDARD_JNI
                UBYTE *source = (UBYTE *)buffer;
                u16 *javaChars = (u16 *)(GET_OBJPTR(env, up->returnString));
                *javaChars++ = (u16)bufferLen;
                while ( bufferLen > 0 )
                {
                    *javaChars++ = *source++;
                    bufferLen--;
                }
#endif
            } else {
                EPGE_ERROR_DBG(("getStringProperty => no memory left for new objects"));
                EPGE_ERROR_DBG(("getStringProperty => raising FD_errNO_MEMORY exception"));
				NAT_SIGNAL_EXCEPTION(env, NAT_EXCEPTION_OUTOFMEMORY, "Null string from Java", 0);
                rc = -1;    /* doesn't really matter, exception thrown anyway */
            }
        }
    } else {
        rc = IVG_STATUS_INSUFFICIENT_BUFFER_SIZE;
    }
	}
    return rc;
}

/**
 * Get a property from the iVG UserProfile which is represented as a counted byte array.
 * Create java byte[] array, store in java object, and return ivg_status code.
 */
static
jint getByteArrayProperty( NatEnv *env, jobject jthis, int property )
{
	UserProfile_type up = NULLVAL;
    UBYTE           *permission =   NULL;
    int             rc = 0;
    int             bufferLen = 0;
    char            appId[APP_ID_DESCRIPTOR_LEN];
    jbyteArray jtempByteArray = 0;
	jbyteArray return_ByteArray = 0;
	jbyte * buffer;
	if(jthis != (jobject)0)
	{
		up = (UserProfile_type)NAT_GET_OBJREF(env, jthis);
    APPMGRGetAppId((UBYTE *)appId, gFDRUrl);

		if(NAT_GET_OBJECT(env, up, permissionString, "Ljava/lang/String;"))
    {
		CollapseJavaStringToANSI( env, NAT_GET_OBJECT(env, up, permissionString, "Ljava/lang/String;") );
        permission = tempStringBuffer;
    }


        EPGE_DBG(("getByteArrayProperty => iVG_GetUserProfile([ appID[0]= %d appID[1]= %d appID[2]= %d appID[3]= %d appID[4]= %d ]) ",appId[0],
                        appId[1],
                        appId[2],
                        appId[3],
                        appId[4]));

     EPGE_DBG(("getByteArrayProperty => iVG_GetUserProfile([ appID[5]= %d appID[6]= %d appID[7]= %d appID[8]= %d appID[9]= %d ])",appId[5],
                        appId[6],
                        appId[7],
                        appId[8],
                        appId[9]));

    EPGE_DBG(("getByteArrayProperty => iVG_GetUserProfile((%s), %s, %d,  0x%02x)\n",permission,
                        APIConvertiVGPropertyToString(property),
                        bufferLen,
                        NULL));

    rc = IVG_GETUSERPROFILE(appId, permission, property, &bufferLen, NULL);


      EPGE_DBG(("getByteArrayProperty => iVG_GetUserProfile([ appID[0]= %d appID[1]= %d appID[2]= %d appID[3]= %d appID[4]= %d ]) ",appId[0],
                        appId[1],
                        appId[2],
                        appId[3],
                        appId[4]));

    EPGE_DBG(("getByteArrayProperty => iVG_GetUserProfile([ appID[5]= %d appID[6]= %d appID[7]= %d appID[8]= %d appID[9]= %d ])",appId[5],
                        appId[6],
                        appId[7],
                        appId[8],
                        appId[9]));


     EPGE_DBG(("getByteArrayProperty => iVG_GetUserProfile((%s), %s, %d,  0x%02x)=> %s\n",permission,
                        APIConvertiVGPropertyToString(property),
                        bufferLen,
                        NULL,
                        APIConvertiVGErrorCodeToString(rc)));


    if ( rc == IVG_STATUS_OK )
    {
			NAT_SET_OBJECT(env, up, returnByteArray, "[B", (jobject)0);
    } else {
        if ( rc == IVG_STATUS_INSUFFICIENT_BUFFER_SIZE )
        {
            /* Allocation of byte array taken from mchai.c */

				jtempByteArray = NAT_ALLOCATE_BYTEARRAY(env, (i32)bufferLen);
				if(jtempByteArray != 0)
				{
					up = (UserProfile_type)NAT_GET_OBJREF(env, jthis);
					NAT_SET_OBJECT(env, up, returnByteArray, "[B", jtempByteArray);
			if ( NAT_GET_OBJECT(env, up, returnByteArray, "[B") == (jobject)0 )
            {
                EPGE_ERROR_DBG(("getByteArrayProperty => no memory left for new objects"));
                EPGE_ERROR_DBG(("getByteArrayProperty => raising FD_errNO_MEMORY exception"));
				NAT_SIGNAL_EXCEPTION(env, NAT_EXCEPTION_OUTOFMEMORY, "Null string from Java", 0);
                rc = -1;    /* doesn't really matter, exception thrown anyway */
            } else {
						return_ByteArray  = NAT_GET_OBJECT(env, up, returnByteArray, "[B");
						buffer = (jbyte *)NAT_GET_BYTEARRAY_ELEMENTS(env, return_ByteArray);


						if(buffer != NULL)
						{
                  EPGE_DBG(("getByteArrayProperty => iVG_GetUserProfile([ appID[0]= %d appID[1]= %d appID[2]= %d appID[3]= %d appID[4]= %d ]) ",appId[0],
                        appId[1],
                        appId[2],
                        appId[3],
                        appId[4]));

                EPGE_DBG(("getByteArrayProperty => iVG_GetUserProfile([ appID[5]= %d appID[6]= %d appID[7]= %d appID[8]= %d appID[9]= %d ])",appId[5],
                        appId[6],
                        appId[7],
                        appId[8],
                        appId[9]));


                     EPGE_DBG(("getByteArrayProperty => iVG_GetUserProfile((%s), %s, %d,  0x%02x)\n",permission,
                                            APIConvertiVGPropertyToString(property),
                                            bufferLen,
                                            buffer));

                rc = IVG_GETUSERPROFILE(appId, permission, property, &bufferLen, buffer);


                     EPGE_DBG(("getByteArrayProperty => iVG_GetUserProfile([ appID[0]= %d appID[1]= %d appID[2]= %d appID[3]= %d appID[4]= %d ]) ",appId[0],
                        appId[1],
                        appId[2],
                        appId[3],
                        appId[4]));

                EPGE_DBG(("getByteArrayProperty => iVG_GetUserProfile([ appID[5]= %d appID[6]= %d appID[7]= %d appID[8]= %d appID[9]= %d ])",appId[5],
                        appId[6],
                        appId[7],
                        appId[8],
                        appId[9]));

                     EPGE_DBG(("getByteArrayProperty => iVG_GetUserProfile((%s), %s, %d,  0x%02x)=> %s\n",permission,
                                            APIConvertiVGPropertyToString(property),
                                            bufferLen,
                                            buffer,
                                            APIConvertiVGErrorCodeToString(rc)));

							NAT_RELEASE_BYTEARRAY_ELEMENTS(env, return_ByteArray, buffer);

						}
                if ( rc != IVG_STATUS_OK )
                {
							NAT_SET_OBJECT(env, up, returnByteArray, "[B", (jobject)0);
                }
            }
				}
				else
				{
					EPGE_ERROR_DBG(("jtempByteArray is NULL"));
				}
        } else {
            rc = rc;        /* some sort of error, the first time */
        }
    }
	}
    return rc;
}

/**
 * Query card id, store in java object, return status.
 */
NATEXPORT jint NATCALL Java_com_nds_core_iVideoGuard_UserProfile_getCardId( NatEnv *env , jobject jthis )
{
    return getInt32Property( env, jthis, IVG_PROPERTY_CARD_ID );
}

/**
 * Query card id check digit, store in java object, return status.
 */
NATEXPORT jint NATCALL Java_com_nds_core_iVideoGuard_UserProfile_getCardIdCheckDigit(NatEnv *env , jobject jthis)
{
    return getInt8Property( env, jthis, IVG_PROPERTY_CARD_ID_CHECK_DIGIT );
}

/**
 * Query CasID id, store in java object, return status.
 */
NATEXPORT jint NATCALL Java_com_nds_core_iVideoGuard_UserProfile_getCasID( NatEnv *env , jobject jthis )
{
    return getInt16Property( env, jthis, IVG_PROPERTY_CAS_ID );
}

/**
 * Query subscriber id, store in java object, return status.
 */
NATEXPORT jint NATCALL Java_com_nds_core_iVideoGuard_UserProfile_getSubscriberId( NatEnv *env , jobject jthis )
{
    return getInt32Property( env, jthis, IVG_PROPERTY_SUBSCRIBER_ID );
}

/**
 * Query rating level, store in java object, return status.
 */
NATEXPORT jint NATCALL Java_com_nds_core_iVideoGuard_UserProfile_getRatingLevel( NatEnv *env , jobject jthis )
{
    return GetIntVariableProperty(env, jthis, IVG_PROPERTY_RATING_LEVEL);
}

/**
 * Query country code, store in java object, return status.
 */
NATEXPORT jint NATCALL Java_com_nds_core_iVideoGuard_UserProfile_getCountryCode( NatEnv *env , jobject jthis )
{
    return getStringProperty( env, jthis, IVG_PROPERTY_COUNTRY_CODE, 3 );
}

/**
 * Query zip code, store in java object, return status.
 */
NATEXPORT jint NATCALL Java_com_nds_core_iVideoGuard_UserProfile_getZipCode( NatEnv *env , jobject jthis )
{
    return getStringProperty( env, jthis, IVG_PROPERTY_ZIPCODE, 8 );
}

/**
 * Query region bits, store in java object, return status.
 */
NATEXPORT jint NATCALL Java_com_nds_core_iVideoGuard_UserProfile_getRegionBits( NatEnv *env , jobject jthis )
{
    return getByteArrayProperty( env, jthis, IVG_PROPERTY_REGION_BITS );
}

/**
 * Query card status, store in java object, return status.
 */
NATEXPORT jint NATCALL Java_com_nds_core_iVideoGuard_UserProfile_getCardStatus( NatEnv *env , jobject jthis )
{
    return getInt8Property( env, jthis, IVG_PROPERTY_CARD_STATUS );
}

/**
 * Query Bouquet ID, store in java object, return status.
 */
NATEXPORT jint NATCALL Java_com_nds_core_iVideoGuard_UserProfile_getBouquetID( NatEnv *env , jobject jthis )
{
    return getInt16Property( env, jthis, IVG_PROPERTY_SI_FILTER );
}

/**
 * Query verifier Version, store in java object, return status.
 */
NATEXPORT jint NATCALL Java_com_nds_core_iVideoGuard_UserProfile_getVerifierVersion( NatEnv *env , jobject jthis )
{
    return getStringProperty( env, jthis, IVG_PROPERTY_VERIFIER_VERSION_STRING, 80 );
}

/*****************************************************************************
*
* Function Name : Java_com_nds_core_iVideoGuard_UserProfile_isPinValid
* Description   : Check whether a given PIN matches the smartcard PIN
*
* Parameters    : env   - Pointer to run time environment
*                 jthis - Pointer to this object
*                 pin   - PIN number string
* Changes       :
* Returns       : IVG_STATUS_OK            - Action completed successfully
*                 IVG_STATUS_ACTION_FAILED - Some kind of error occurred
*
*****************************************************************************/
NATEXPORT jint NATCALL Java_com_nds_core_iVideoGuard_UserProfile_isPinValid(NatEnv *env, jobject jthis, jstring pin)
{
    int ivg_status = IVG_STATUS_OK;
	UserProfile_type up = (UserProfile_type)NAT_GET_OBJREF(env, jthis);
    jboolean isValid = NAT_FALSE;
    unsigned int pin_number;
    unsigned char data[4];
    EPGE_ENTRY_DBG(("core_iVideoGuard_UserProfile_isPinValid"));

    /* Convert the PIN string and check for 4 digits */
    if (CollapseJavaStringToANSI(env, pin) == 4)
    {
        /* Convert the PIN string to an unsigned integer */
        pin_number = (unsigned int)atoi((char *)tempStringBuffer);

        data[0] = (unsigned char)((pin_number & 0xFF000000) >> 24);
        data[1] = (unsigned char)((pin_number & 0x00FF0000) >> 16);
        data[2] = (unsigned char)((pin_number & 0x0000FF00) >> 8);
        data[3] = (unsigned char)(pin_number & 0x000000FF);

        /* Check the PIN by passing the address of the PIN integer (assumed
           to be 32bit) */
        EPGE_DBG(("core_iVideoGuard_UserProfile_isPinValid => iVG_CheckPIN(0, %02x%02x%02x%02x, 0)\n",
                                data[0],
                                data[1],
                                data[2],
                                data[3]));
        ivg_status = iVG_CheckPIN(0, data, 0);

        EPGE_DBG(("core_iVideoGuard_UserProfile_isPinValid => iVG_CheckPIN(0, %02x%02x%02x%02x, 0) => %s\n",
                                data[0],
                                data[1],
                                data[2],
                                data[3],
                                APIConvertiVGErrorCodeToString(ivg_status)));
        if (ivg_status == IVG_STATUS_OK)
        {
            isValid = NAT_TRUE;

            /* Notify the EPG that a correct PIN has been validated */
            APPMGRPinValidated((UBYTE *)data);
        }
        else if (ivg_status == IVG_STATUS_INVALID_PIN)
        {
            ivg_status = IVG_STATUS_OK;
        }
        else
        {
            ivg_status = IVG_STATUS_ACTION_FAILED;
        }
    }
    /* Set the boolean instance field accordingly */
	NAT_SET_BOOLEAN(env, up, returnBool,isValid);

    EPGE_EXIT_DBG(("core_iVideoGuard_UserProfile_isPinValid"));
    return ivg_status;
}

/*****************************************************************************
*
* Function Name : Java_com_nds_core_iVideoGuard_UserProfile_getAttribute
* Description   : generic function to return requested iVG UP attribute
*
* Parameters    : env           - Pointer to run time environment
*                 jthis         - Pointer to this object
*                 jattribute    - Which iVG attribute we wish to enquire upon
*                                   -1 = Spending Limit
*                                   -2 = STB ID
*                                   -3 = Lock Status
* Changes       :
* Returns       :   IVG_STATUS  -  Action completed successfully
*                   IVG_STATUS_INVALID_PARAMETERS
*                   IVG_STATUS_INSUFFICIENT_BUFFER_SIZE
*                   IVG_STATUS_ACCESS_DENIED
*                   IVG_STATUS_CARD_ERROR
*                   IVG_STATUS_ACTION_FAILED - Some kind of error occurred
*
*****************************************************************************/
NATEXPORT jint NATCALL Java_com_nds_core_iVideoGuard_UserProfile_getAttribute(NatEnv *env , jobject jthis, jint jattribute)
{
    jint rc = IVG_STATUS_INVALID_PARAMETERS;
 	UserProfile_type up = (UserProfile_type)NAT_GET_OBJREF(env, jthis);
 int return_int = 0;
    EPGE_ENTRY_DBG(("core_iVideoGuard_UserProfile_getAttribute"));
    EPGE_DBG(("core_iVideoGuard_UserProfile_getAttribute => query for %d attribute", jattribute));

    switch (jattribute)
    {
    case IVGUP_ATTRIBUTE_SPENDINGLIMIT: /* spendingLimit */
        rc = GetSpendingLimit(env, jthis);
        break;
    case IVGUP_ATTRIBUTE_STBID: /* stbID */
        rc = GetStbID(env, jthis);
        break;
    case IVGUP_ATTRIBUTE_ISLOCKED:  /* isLocked */
        rc = getInt8Property( env, jthis, IVG_PROPERTY_LOCK_STATUS );
	 up = (UserProfile_type)NAT_GET_OBJREF(env, jthis);
        if ( rc == IVG_STATUS_OK )
        {
	     	return_int = NAT_GET_INT(env, up, returnInt);
		NAT_SET_BOOLEAN(env, up, returnBool, (return_int== IVG_SYSTEM_LOCKED) ? NAT_TRUE : NAT_FALSE);
        }
        break;
    case IVGUP_ATTRIBUTE_ISXTV: /* isXTV */
        rc = getInt8Property( env, jthis, IVG_PROPERTY_XTV_SUBSCRIBER );
	 up = (UserProfile_type)NAT_GET_OBJREF(env, jthis);
        if ( rc == IVG_STATUS_OK )
        {
			return_int = NAT_GET_INT(env, up, returnInt);
	NAT_SET_BOOLEAN(env, up, returnBool, (return_int== IVG_XTV_SUBSCRIBER) ? NAT_TRUE : NAT_FALSE);
        }
        break;
    default:
        rc = IVG_STATUS_INVALID_PARAMETERS;
        break;
    }
    EPGE_EXIT_DBG(("core_iVideoGuard_UserProfile_getAttribute"));
    return rc;
}

/*****************************************************************************
*
* Function Name : Java_com_nds_core_iVideoGuard_UserProfile_DVBbyteArrayToString
* Description   : Function to convert byte array to string object
*
* Parameters    : env           - Pointer to run time environment
*             jbyteArray              -  bytearray to convert to sting object

* Changes       :
* Returns       :   jstring -  The string object after conversion from bytearray.
*
*****************************************************************************/


NATEXPORT jstring NATCALL Java_com_nds_core_iVideoGuard_UserProfile_DVBbyteArrayToString(NatEnv* env, jclass thisClass, jbyteArray data)
{
    UBYTE   temp_buff[512] = {0};
	jsize length = 0;
	jbyte * jBuffer = NULL;
    jstring jret = 0;
    EPGE_ENTRY_DBG(("core_iVideoGuard_UserProfile_DVBbyteArrayToString"));

    if (data != 0)
    {
		jBuffer = NAT_GET_BYTEARRAY_ELEMENTS(env, data);
		length = NAT_GET_ARRAY_LEN(env,data);

        if(jBuffer != NULL)
        {
            if(length >= 511)
            {
                length = 510;
            }

            memcpy(temp_buff,jBuffer,length);

            temp_buff[length] = 0;
            temp_buff[length+1] = 0;
            jret = allocateJavaStringFromDVBString(env, temp_buff);
			NAT_RELEASE_BYTEARRAY_ELEMENTS(env, data, jBuffer);
        }
    }
    EPGE_EXIT_DBG(("core_iVideoGuard_UserProfile_DVBbyteArrayToString"));
    return jret;
}

NATEXPORT jshortArray NATCALL Java_com_nds_core_iVideoGuard_UserProfile_natReadServiceBitmapBlock(NatEnv *env, jclass thisClass,
	                             jshort jSlot)
{
    STATUS          status                                                  = ERROR;
    jshortArray     jCAServiceBitmap                                        = (jshortArray)NULL;
    UBYTE           output_data[MAX_SERVICE_BITMAP_BLOCK_RECORD_DATA]       = {0};
    USHORT          output_data_size                                        = 0;
    USHORT          data_size                                               = 0;

    if( env != NULL)
    {
        status = ENGAPIVideoguardGetServiceBitmapBlock((USHORT)jSlot, output_data, &output_data_size);
        EPGE_DBG(("natReadServiceBitmapBlock status = %d", status));

        if(OK == status)
        {
            data_size = output_data_size - SERVICE_BITMAP_BLOCK_RECORD_HEADER_SIZE;
            jCAServiceBitmap = JavaShortArrayFromCUByteArray(env, (UBYTE *)&output_data[SERVICE_BITMAP_BLOCK_RECORD_HEADER_SIZE],
                data_size);
        }
    }

    return jCAServiceBitmap;
}

#ifdef FEATURE_CHANNEL_SEGMENTATION
/* Get the switched service Diagnostics Data */
NATEXPORT jshortArray NATCALL Java_com_nds_core_iVideoGuard_UserProfile_natGetCSProfiles(
                                   _in_ NatEnv *env, _in_ jclass thisClass)
{
    CS_DIAGNOSTICS_INFO cs_diagnostics = {0};
    jshortArray jTempShortArray = (jshortArray)NULL;

    if (env != NULL)
    {
        if (OK == ENGAPICSGetDiagnosticsInfo(&cs_diagnostics))
        {
            jTempShortArray = JavaShortArrayFromCUByteArray (env, (UBYTE *)cs_diagnostics.applicable_profiles,
                                                            cs_diagnostics.num_profile);
        }
    }
    return jTempShortArray;
}

#endif /*FEATURE_CHANNEL_SEGMENTATION*/
/*****************************************************************************
*
* Function Name : GetSpendingLimit
* Description   : Called by Java_com_nds_core_iVideoGuard_UserProfile_getAttribute
*                 to enquire on iVG Spending limit
*
* Parameters    : env           - Pointer to run time environment
*                 jthis         - Pointer to this object
* Changes       : up->returnString - spending limit string formatted for local currency
* Returns       :   IVG_STATUS  -  Action completed successfully
*                   IVG_STATUS_INVALID_PARAMETERS
*                   IVG_STATUS_INSUFFICIENT_BUFFER_SIZE
*                   IVG_STATUS_ACCESS_DENIED
*                   IVG_STATUS_CARD_ERROR
*                   IVG_STATUS_ACTION_FAILED - Some kind of error occurred
*
*****************************************************************************/
static jint GetSpendingLimit(NatEnv *env, jobject jthis)
{
	UserProfile_type up = (UserProfile_type)NAT_GET_OBJREF(env, jthis);
    jint                rc = 0;
    unsigned char   data[30];
    CA_DATA         caData;
    GCA_STATUS      gca_status;
	jobject jtempreturnString = 0;

    /* get the 4 byte value into up->returnInt */
    rc = getInt32Property( env, jthis, IVG_PROPERTY_SPENDING_LIMIT );

    if ( rc == IVG_STATUS_OK )
    {
        caData.buffer = data;
        caData.buffer_length = sizeof(data);

        /* Ignore the currency ID returned. The Core does not support multiple
           currencies.  Therefore we must assume the currency in use for this
           option price is the currency whose currency table has been acquired
           by the Core. */

        /* Convert the token price to a price string that is returned in priceStr */
	    gca_status = APICaGetPriceString((ULONG)(NAT_GET_INT(env, up, returnInt)), &caData);
        if (gca_status == GCA_OK)
        {
            /* Set the return string */
			jtempreturnString = allocateJavaStringFromDVBString(env, (u8 *)caData.buffer);
			up = (UserProfile_type)NAT_GET_OBJREF(env, jthis);
			if(jtempreturnString != 0)
			{
				NAT_SET_OBJECT(env, up, returnString, "Ljava/lang/String;",jtempreturnString);
			}
			else
			{
    				EPGE_DBG((" iVideoGuard_UserProfile_supported -> failed to allocate java string"));
			}
        }
        else
        {
            rc = IVG_STATUS_ACTION_FAILED;
        }

    }
    return rc;
}

/*****************************************************************************
*
* Function Name : GetStbID
* Description   : Called by Java_com_nds_core_iVideoGuard_UserProfile_getAttribute
*                 to enquire on iVG STB ID
*
* Parameters    : env           - Pointer to run time environment
*                 jthis         - Pointer to this object
* Changes       : up->returnString - STB ID/serial number formatted as FFFFFFFF
* Returns       :   IVG_STATUS  -  Action completed successfully
*                   IVG_STATUS_INVALID_PARAMETERS
*                   IVG_STATUS_INSUFFICIENT_BUFFER_SIZE
*                   IVG_STATUS_ACCESS_DENIED
*                   IVG_STATUS_CARD_ERROR
*                   IVG_STATUS_ACTION_FAILED - Some kind of error occurred
*
*****************************************************************************/
static jint GetStbID(NatEnv *env, jobject jthis)
{
 	UserProfile_type up = (UserProfile_type)NAT_GET_OBJREF(env, jthis);
    jint    rc = 0;
    UBYTE stbIdStr[MAX_STRING_PROP_LEN_USERPROFILE+1];
	jstring jtempreturnString = 0;

    rc = getInt32Property( env, jthis, IVG_PROPERTY_STB_ID );
    if ( rc == IVG_STATUS_OK )
    {
		  sprintf((char *)stbIdStr, "%08X", (int)(NAT_GET_INT(env, up, returnInt)));
        /* Set the return string */
		jtempreturnString = allocateJavaStringFromDVBString(env, (u8 *)stbIdStr);
	       up = (UserProfile_type)NAT_GET_OBJREF(env, jthis);
		NAT_SET_OBJECT(env, up, returnString, "Ljava/lang/String;",jtempreturnString);
    }
    return rc;
}




