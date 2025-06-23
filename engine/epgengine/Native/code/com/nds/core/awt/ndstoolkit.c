/*******************************************************************************
*  Copyright (c) 2002  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
********************************************************************************
*
*  Project Name        :  EPG Engine
*  Task/Module Name    :  VM native methods
*  File Name           :  ndstoolkit.c
*  Author              :  Vijay Prakash
*  Originated          :
*
*  Description         :  Native code for com.nds.core.awt.NDSToolkit
*
********************************************************************************
*
*  Last Modification  (Ref. Clearcase for Modification History)
*  -------------------------------------------------------------------------
*  $Revision: 1.0  $$Author: VijayP  $$Date:   29 Jan 2010 10:34:12  $
*
********************************************************************************/

#include "type.h"
#include "device.h"

/* XTV includes */
#include "xtv1_037.h"

#include "apitype.h"
#include "apievent.h"
#include "apisvm.h"
#include "apisienq.h"
#include "apicagen.h"
#include "apigui.h"
#include "apimodem.h"
#include "apiusrio.h"
#include "appmgr.h"
#include "api_cmm.h"
#include "natdata.h"

/* VMEngine specific headers */
#ifndef FEATURE_STANDARD_JNI
#include "vm_defs.h"
#include "mchai.h"

#endif
#ifndef FEATURE_STANDARD_JNI
#include "nat.h"
#include "mchai.h"
#endif
#include "jni.h"
#include "api_dvci.h"
#include "applog.h"
#include "nds_comm.h"
#include "natrputil.h"
#include "natdavinci.h"


#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params) EPGE_NDSTOOLKIT_DBG(params)
#else
    #define EPGE_DBG(params)
#endif

#ifndef FEATURE_STANDARD_JNI
typedef struct __JNI_IMAGE_INFO{
		jint ImageType;
		jint width;
		jint height;
} JNI_IMAGE_INFO;
	typedef JNI_IMAGE_INFO* DavinciImageInfoObjRef;
#else
	typedef jobject DavinciImageInfoObjRef;
#endif
extern void raiseMicrochaiExceptionWithMsg( void *env, STATUS status, u8 *const msg);
/*******************************Static Functions*******************************/

static STATUS getScreenSaverSettingsFromNVRAM(APPMGR_SCREENSAVER_SETTINGS *scr_saver_settings);


/***********************Native Functions Used in Java Layer********************/
#ifndef FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION
NATEXPORT jint NATCALL Java_com_nds_core_awt_NDSToolkit_natIsScreenSaverEnabled(NatEnv *env, jclass thisClass)
{
    jint jRet = JNI_ERROR;
    STATUS status = ERROR;
    APPMGR_SCREENSAVER_SETTINGS scr_saver_settings = {0};

    EPGE_ENTRY_DBG(("Java_com_nds_core_awt_NDSToolkit_natIsScreenSaverEnabled"));

    status = getScreenSaverSettingsFromNVRAM(&scr_saver_settings);

    jRet = (status == OK)? scr_saver_settings.is_enabled : JNI_ERROR;

    EPGE_EXIT_DBG(("Java_com_nds_core_awt_NDSToolkit_natIsScreenSaverEnabled"));
    return jRet;
}

NATEXPORT jint NATCALL Java_com_nds_core_awt_NDSToolkit_natGetScreenSaverTimeOut(NatEnv *env, jclass thisClass)
{
    jint jRet = JNI_ERROR;
    STATUS status = ERROR;
    APPMGR_SCREENSAVER_SETTINGS scr_saver_settings = {0};

    EPGE_ENTRY_DBG(("Java_com_nds_core_awt_NDSToolkit_natGetScreenSaverTimeOut"));

    status = getScreenSaverSettingsFromNVRAM(&scr_saver_settings);

    jRet = (status == OK)? scr_saver_settings.time_out : JNI_ERROR;

    EPGE_EXIT_DBG(("Java_com_nds_core_awt_NDSToolkit_natGetScreenSaverTimeOut"));
    return jRet;
}

NATEXPORT jint NATCALL Java_com_nds_core_awt_NDSToolkit_natGetScreenSaverType(NatEnv *env, jclass thisClass)
{
    jint jRet = JNI_ERROR;
    STATUS status = ERROR;
    APPMGR_SCREENSAVER_SETTINGS scr_saver_settings = {0};

    EPGE_ENTRY_DBG(("Java_com_nds_core_awt_NDSToolkit_natGetScreenSaverTimeOut"));

    status = getScreenSaverSettingsFromNVRAM(&scr_saver_settings);

    jRet = (status == OK)? scr_saver_settings.screensaver_type : JNI_ERROR;

    EPGE_EXIT_DBG(("Java_com_nds_core_awt_NDSToolkit_natGetScreenSaverTimeOut"));
    return jRet;
}
#endif

static STATUS getScreenSaverSettingsFromNVRAM(APPMGR_SCREENSAVER_SETTINGS *scr_saver_settings)
{
    STATUS status = ERROR;

    status = APPMGRInvokeOperation(APPMGR_CB_NVRAM_GET_SCREENSAVER_SETTINGS , (void*)scr_saver_settings);

    EPGE_DBG(("getScreenSaverSettingsFromNVRAM: APPMGRInvokeOperation(APPMGR_CB_NVRAM_GET_SCREENSAVER_SETTINGS)"
        " returned status = %d", status));

    return status;
}

NATEXPORT jint NATCALL Java_com_nds_core_awt_NDSToolkit_natgetImageInfo___3BIILjava_lang_Object_2(NatEnv *env, jclass thisClass, jbyteArray jdata, jint joffset, jint jlength, jobject imageInfoObj)
{
    STATUS status = ERROR;
	jbyte *data   =   NULL;
    u16 len     =   (u16)jlength;
	DavinciImageInfo tempBuf;
	if((jdata != (jobject)0)&&(imageInfoObj != (jobject)0))
	{
		DavinciImageInfoObjRef objRef = (DavinciImageInfoObjRef)NAT_GET_OBJREF(env, imageInfoObj);
		data   =   NAT_GET_BYTEARRAY_ELEMENTS(env, jdata);

		/*Readng values*/
		tempBuf.imageType = NAT_GET_INT(env, objRef, ImageType);
		tempBuf.width = NAT_GET_INT(env, objRef, width);
		tempBuf.height = NAT_GET_INT(env, objRef, height);
    EPGE_ENTRY_DBG(("daVinci_Image_natgetImageInfo__BI"));
		if(data != NULL)
		{
    data += joffset;
    		status = APIDavinci_GetImageInfo((UBYTE*)data, (int)len, &tempBuf);
			if(status != OK)
			{
				NAT_SIGNAL_EXCEPTION(env, NAT_EXCEPTION_RUNTIME, "exception in Java_com_nds_core_awt_NDSToolkit_natgetImageInfo___3BIILjava_lang_Object_2", status);
			}
			NAT_SET_INT(env, objRef, ImageType, tempBuf.imageType);
			NAT_SET_INT(env, objRef, width, tempBuf.width);
			NAT_SET_INT(env, objRef, height, tempBuf.height);
			EPGE_DBG(("daVinci_Image_natgetImageInfo__BI -> status = %d", status));
    		EPGE_EXIT_DBG(("daVinci_Image_natgetImageInfo__BI"));
			NAT_RELEASE_BYTEARRAY_ELEMENTS(env, jdata, data);
		}
		else
		{
			EPGE_DBG(("daVinci_Image_natgetImageInfo__BI -> data is NULL"));
		}
	}
    return status;
}

NATEXPORT jint NATCALL Java_com_nds_core_awt_NDSToolkit_natgetImageInfo__Lcom_nds_core_CoreFile_2Ljava_lang_Object_2(NatEnv *env , jclass thisClass, jobject corefile, jobject imageInfoObj)
{
    STATUS status = ERROR;
    UBYTE *data = NULL;
    ULONG len = 0;
	DavinciImageInfo tempBuf;
	DavinciImageInfoObjRef objRef = NULLVAL;

	if((imageInfoObj != (jobject)0)&&(corefile != (jobject)0))
	{
		objRef = (DavinciImageInfoObjRef)NAT_GET_OBJREF(env, imageInfoObj);
		/*Readng values*/
		tempBuf.imageType = NAT_GET_INT(env, objRef, ImageType);
		tempBuf.width = NAT_GET_INT(env, objRef, width);
		tempBuf.height = NAT_GET_INT(env, objRef, height);
    EPGE_ENTRY_DBG(("daVinci_Image_natgetImageInfo__Lcom_nds_core_CoreFile_2"));
    coreFileGetData(corefile, &data, &len);
	    if ( data == 0 )
		{
	        EPGE_ERROR_DBG(("daVinci_Image_natgetImageInfo__Lcom_nds_core_CoreFile_2 -> data is NULL "));
			NAT_SIGNAL_EXCEPTION(env, NAT_EXCEPTION_NULLPOINTER, "Null string from Java", 0);
	    }
		else if ( len == 0 )
	    {
	        EPGE_ERROR_DBG(("daVinci_Image_natgetImageInfo__Lcom_nds_core_CoreFile_2 -> Array index is zero"));
			NAT_SIGNAL_EXCEPTION(env, NAT_EXCEPTION_ARRAYINDEXOUTOFBOUND, "Invalide Offset", 0);
	    }
		else
		{
	            status = APIDavinci_GetImageInfo((UBYTE*)data, (int)len, &tempBuf);
			if(status != OK)
			{
				NAT_SIGNAL_EXCEPTION(env, NAT_EXCEPTION_RUNTIME, "exception in Java_com_nds_core_awt_NDSToolkit_natgetImageInfo__Lcom_nds_core_CoreFile_2Ljava_lang_Object_2", status);
			}
			NAT_SET_INT(env, objRef, ImageType, tempBuf.imageType);
			NAT_SET_INT(env, objRef, width, tempBuf.width);
			NAT_SET_INT(env, objRef, height, tempBuf.height);
		}
    EPGE_DBG(("daVinci_Image_natgetImageInfo__Lcom_nds_core_CoreFile_2 -> status = %d", status));
    EPGE_EXIT_DBG(("daVinci_Image_natgetImageInfo__Lcom_nds_core_CoreFile_2"));
	}
    return status;
}

NATEXPORT jint NATCALL Java_com_nds_core_awt_NDSToolkit_natgetImageInfo__IBILjava_lang_Object_2(NatEnv *env , jclass thisClass, jint jResourcePoolID, jbyte jResourceSchemaID, jint jResourceID, jobject imageInfoObj)
{
    STATUS status = ERROR;

	DavinciImageInfoObjRef objRef = (DavinciImageInfoObjRef)NAT_GET_OBJREF(env, imageInfoObj);
	DavinciImageInfo tempBuf;
    RESOURCE_PARAMS resourceParams = {0};
    IMAGE_RESOURCE_DATA imageData = {0};

	tempBuf.imageType = NAT_GET_INT(env, objRef, ImageType);
	tempBuf.width = NAT_GET_INT(env, objRef, width);
	tempBuf.height = NAT_GET_INT(env, objRef, height);
    EPGE_ENTRY_DBG(("NDSToolkit_natgetImageInfo__BI"));

    resourceParams.resourcePoolID = (ULONG)jResourcePoolID;
    resourceParams.resourceSchemaID = (UBYTE)jResourceSchemaID;
    resourceParams.resourceID = (ULONG)jResourceID;

    NATRPUTIL_natReadImageResourceData(&resourceParams , &imageData);
    if( imageData.data == NULL )
    {
        EPGE_ERROR_DBG(("NDSToolkit_natgetImageInfo__BI -> resource data is NULL !"));
	NAT_SIGNAL_EXCEPTION(env, NAT_EXCEPTION_NULLPOINTER, "Null string from Java", 0);
    }
    else if ( imageData.size == 0 )
    {
        EPGE_ERROR_DBG(("NDSToolkit_natgetImageInfo__BI -> resource size is NULL !"));
        NAT_SIGNAL_EXCEPTION(env, NAT_EXCEPTION_ARRAYINDEXOUTOFBOUND, "Invalide Offset 0", 0);
    }
    else
    {
        status = APIDavinci_GetImageInfo((UBYTE*)imageData.data, (int)imageData.size, &tempBuf);
	 if(status != OK)
	 {
		NAT_SIGNAL_EXCEPTION(env, NAT_EXCEPTION_RUNTIME, "exception in Java_com_nds_core_awt_NDSToolkit_natgetImageInfo__BILjava_lang_Object_2", status);
    }
	NAT_SET_INT(env, objRef, ImageType, tempBuf.imageType);
	NAT_SET_INT(env, objRef, width, tempBuf.width);
	NAT_SET_INT(env, objRef, height, tempBuf.height);
    }
    EPGE_DBG(("NDSToolkit_natgetImageInfo__BI -> status = %d", status));
    EPGE_EXIT_DBG(("NDSToolkit_natgetImageInfo__BI"));

    return status;
}



