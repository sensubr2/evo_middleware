/*****************************************************************************
*  Copyright (c) 2006  : NDS Ltd
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  NDS IP Application Manager for IP components
*  Task/Module Name    :
*  File Name           :  natpnp.c
*  Author              :  Rajesh Jain
*  Originated          :
*
*  Description         :	This module deals with Java part.It exposes funtions to Java related with PnP.
*
*
*
******************************************************************************
*
*
******************************************************************************/


/*  System common headers  */
#include "type.h"
#include "device.h"
#include "xtv1_037.h"

#include "xtvtypes.h"
#include "xtv1_037.h"
/* Middleware specific headers */
#include "apitype.h"
#include "apievent.h"
#include "apisvm.h"
#include "apidev.h"


/* VMEngine specific headers */
#ifndef FEATURE_STANDARD_JNI
#include "vm_defs.h"
#include "nat.h"
#endif
#include "nds_comm.h"
#include "jni.h"
#include "natutil.h"
#include "natpnp.h"


#include "pnp.h"

#include "natdata.h"

/* PnP callback members */
static jobject   f_PnpCallbackObj    = 0;
static NAT_METHOD f_PnpCallbackMeth   = NULLVAL;
static void NotifyJava_Pnp(UBYTE PnpState,UBYTE deviceNum);


static NatEnv * gEnv = NULL;

static STATUS
		SerializeDeviceInfoFromDeviceInfoObj(NatEnv *env,PNP_DEVICE_INFO *deviceInfo, jobject jDeviceInfo);

static STATUS
		SerializeDeviceInfoFromPnpArrayInfoObj(NatEnv *env,PNP_DEVICE_INFO *deviceInfo, jobjectArray jObjArrayPnpInfoList, int index);


static STATUS
    PopulateJavaUsbPnpDeviceInfoObjArray(NatEnv *env, jobjectArray jObjArrayPnpInfoList, jint jStartIdx,
        jint jNumobjects,PNP_DEVICE_INFO *dev_info);



   /* callback function for the Force Tuning */
static void
    NotifyJava_Pnp( UBYTE pnpState,UBYTE deviceNum)
    {

		switch(pnpState)
		{
			case DEVICE_ATTACH:
			case DEVICE_DETACH:

	        if ( f_PnpCallbackMeth != NULLVAL )
	        {

		CALL_VOID_METHOD_NPARAMS(gEnv, f_PnpCallbackMeth,
			f_PnpCallbackObj, 0,2,
			(jint)pnpState, (jint)deviceNum);
	        }
				break;
			default:
				break;
    	}
    }



NATEXPORT void NATCALL Java_com_nds_core_pnp_PnPManagerImpl_natSetPnpCallback(NatEnv *env, jclass thisClass, jobject callbackObject)
{
	int meth_index = 0;
	NAT_CLASSREF clsp = NULLVAL;
	if ((env == NULL) || (callbackObject == 0))
	{

		APIRegisterPnpHandler (NULL);
        /* ULive00795758 - Validate of callback object to avoid crash */
        if (f_PnpCallbackObj != 0)
        {
			NAT_CLEAR_PERSIST_OBJECT(env, f_PnpCallbackObj);
        }
		f_PnpCallbackMeth	= NULL;
		f_PnpCallbackObj 	= 0;
	}
	else
	{
		gEnv=env;
		APIRegisterPnpHandler(NotifyJava_Pnp);
		clsp	 = NAT_GET_OBJCLASSREF(env, callbackObject);
		if(clsp != NULL)
		{
			f_PnpCallbackObj = callbackObject;
#ifndef FEATURE_STANDARD_JNI
			meth_index = clsp->first_method_index;
#endif
			f_PnpCallbackMeth = NAT_GET_METHOD(env, clsp, meth_index, "event", "(II)V");
			if(f_PnpCallbackObj != (jobject)0)
			{
				f_PnpCallbackObj=NAT_SET_PERSIST_OBJECT(env, f_PnpCallbackObj);
			}
		}
	}
}



void com_nds_core_pnp_shutdown(void)
{
	f_PnpCallbackObj    = 0;
	f_PnpCallbackMeth   = NULLVAL;
	gEnv = NULL;
	NAT_CLEAR_PERSIST_OBJECT(gEnv, f_PnpCallbackObj);
}

NATEXPORT jint NATCALL Java_com_nds_core_pnp_PnPDeviceListimpl_natCreatePnpUsbDeviceInfoListCache(NatEnv *env, jclass thisClass)
{

	jshort 			noOfDevAttached = 0;
	PNP_DEVICE_INFO *deviceInfo = NULL ;

	APIPnp_DeviceInfo(&deviceInfo,(USHORT *)&noOfDevAttached);

	return noOfDevAttached;
}


static STATUS
		SerializeDeviceInfoFromPnpArrayInfoObj(NatEnv *env,PNP_DEVICE_INFO *deviceInfo, jobjectArray jObjArrayPnpInfoList, int index)
{
        STATUS  status  = ERROR;
        UBYTE   vendorName[MAX_LENGTH_USB_VENDOR_NAME];
        UBYTE   serialNumber[MAX_LENGTH_USB_SERIAL_NUMBER];
        UBYTE   deviceName[MAX_LENGTH_USB_DEVICE_NAME];

        JNI_PNP_DEVICE_INFO_OBJREF jpnpinfo = NULLVAL;
        jobject jPnpDeviceInfo = 0;
        jstring jtempVendorName = 0;
        jstring jtempDeviceName = 0;
        jstring jtempSerialNumber = 0;
        jstring jLocalVendorName = 0;
        jstring jLocalDeviceName = 0;


        jPnpDeviceInfo = NAT_GET_OBJECTARRAY_ELEMENT(env, jObjArrayPnpInfoList, index);
        jpnpinfo = (JNI_PNP_DEVICE_INFO_OBJREF)NAT_GET_OBJREF(env, jPnpDeviceInfo);


        if ( (jPnpDeviceInfo!= 0) && ( env != NULL) )
        {
            NAT_SET_INT(env, jpnpinfo, busType, (jint)deviceInfo->dev_type);
            NAT_SET_INT(env, jpnpinfo, deviceType, (jint)deviceInfo->sub_dev_type);
            NAT_SET_INT(env, jpnpinfo, deviceHandle, deviceInfo->device_no);

            NAT_SET_INT(env, jpnpinfo, vendorId, (jint)deviceInfo->dev_info.usb_device_info.vendorId);
            NAT_SET_INT(env, jpnpinfo, productId, (jint)deviceInfo->dev_info.usb_device_info.productId);
            NAT_SET_INT(env, jpnpinfo, deviceClass,(jint)deviceInfo->dev_info.usb_device_info.deviceClass);
            NAT_SET_INT(env, jpnpinfo, subClass,(jint)deviceInfo->dev_info.usb_device_info.subClass);
            NAT_SET_INT(env, jpnpinfo, protocol, (jint)deviceInfo->dev_info.usb_device_info.protocol);

            memcpy (vendorName, &(deviceInfo->dev_info.usb_device_info.vendor_name), MAX_LENGTH_USB_VENDOR_NAME);
            jtempVendorName = JavaStringFromCByteArray(env,vendorName);
            jLocalVendorName = NAT_SET_PERSIST_OBJECT(env, jtempVendorName);

            memcpy (deviceName, &(deviceInfo->dev_info.usb_device_info.device_name), MAX_LENGTH_USB_DEVICE_NAME);
            jtempDeviceName = JavaStringFromCByteArray(env,deviceName);
            jLocalDeviceName = NAT_SET_PERSIST_OBJECT(env, jtempDeviceName);

            memcpy (serialNumber, &(deviceInfo->dev_info.usb_device_info.serialNumber), MAX_LENGTH_USB_SERIAL_NUMBER);
            jtempSerialNumber = JavaStringFromCByteArray(env,serialNumber);

            jpnpinfo = (JNI_PNP_DEVICE_INFO_OBJREF)NAT_GET_OBJREF(env, jPnpDeviceInfo);
            if (NULL != jpnpinfo)
            {
                NAT_SET_OBJECT(env, jpnpinfo, vendorName,"Ljava/lang/String;", jtempVendorName);
                NAT_SET_OBJECT(env, jpnpinfo, serialNumber,"Ljava/lang/String;", jtempDeviceName);
                NAT_SET_OBJECT(env, jpnpinfo, deviceName,"Ljava/lang/String;", jtempSerialNumber);
            }
            NAT_CLEAR_PERSIST_OBJECT(env, jLocalVendorName);
            NAT_CLEAR_PERSIST_OBJECT(env, jLocalDeviceName);

            status = OK;
        }

        return status;
}

static STATUS
        SerializeDeviceInfoFromDeviceInfoObj(NatEnv *env,PNP_DEVICE_INFO *deviceInfo, jobject jDeviceInfo)
{
        STATUS  status  = ERROR;
        UBYTE   vendorName[MAX_LENGTH_USB_VENDOR_NAME];
        UBYTE   serialNumber[MAX_LENGTH_USB_SERIAL_NUMBER];
        UBYTE   deviceName[MAX_LENGTH_USB_DEVICE_NAME];
        jstring jtempVendorName;
        jstring jtempDeviceName;
        jstring jtempSerialNumber;
        jstring jLocalVendorName;
        jstring jLocalDeviceName;

        JNI_PNP_DEVICE_INFO_OBJREF jpnpinfo = (JNI_PNP_DEVICE_INFO_OBJREF)NAT_GET_OBJREF(env, jDeviceInfo);

        if ( (jDeviceInfo!= 0) && ( env != NULL) )
        {
            NAT_SET_INT(env, jpnpinfo, busType, (jint)deviceInfo->dev_type);
            NAT_SET_INT(env, jpnpinfo, deviceType, (jint)deviceInfo->sub_dev_type);
            NAT_SET_INT(env, jpnpinfo, deviceHandle, deviceInfo->device_no);

            NAT_SET_INT(env, jpnpinfo, vendorId, (jint)deviceInfo->dev_info.usb_device_info.vendorId);
            NAT_SET_INT(env, jpnpinfo, productId, (jint)deviceInfo->dev_info.usb_device_info.productId);
            NAT_SET_INT(env, jpnpinfo, deviceClass,(jint)deviceInfo->dev_info.usb_device_info.deviceClass);
            NAT_SET_INT(env, jpnpinfo, subClass,(jint)deviceInfo->dev_info.usb_device_info.subClass);
            NAT_SET_INT(env, jpnpinfo, protocol, (jint)deviceInfo->dev_info.usb_device_info.protocol);

            memcpy (vendorName, &(deviceInfo->dev_info.usb_device_info.vendor_name), MAX_LENGTH_USB_VENDOR_NAME);
            jtempVendorName = JavaStringFromCByteArray(env,vendorName);
            jLocalVendorName = NAT_SET_PERSIST_OBJECT(env, jtempVendorName);

            memcpy (deviceName, &(deviceInfo->dev_info.usb_device_info.device_name), MAX_LENGTH_USB_DEVICE_NAME);
            jtempDeviceName = JavaStringFromCByteArray(env,deviceName);
            jLocalDeviceName = NAT_SET_PERSIST_OBJECT(env, jtempDeviceName);

            memcpy (serialNumber, &(deviceInfo->dev_info.usb_device_info.serialNumber), MAX_LENGTH_USB_SERIAL_NUMBER);
            jtempSerialNumber = JavaStringFromCByteArray(env,serialNumber);

            jpnpinfo = (JNI_PNP_DEVICE_INFO_OBJREF)NAT_GET_OBJREF(env, jDeviceInfo);
            if (NULL != jpnpinfo)
            {
                NAT_SET_OBJECT( env, jpnpinfo, vendorName,"Ljava/lang/String;", jtempVendorName);
                NAT_SET_OBJECT( env, jpnpinfo, serialNumber,"Ljava/lang/String;", jtempDeviceName);
                NAT_SET_OBJECT( env, jpnpinfo, deviceName,"Ljava/lang/String;", jtempSerialNumber);
            }
            NAT_CLEAR_PERSIST_OBJECT(env, jLocalVendorName);
            NAT_CLEAR_PERSIST_OBJECT(env, jLocalDeviceName);
            status = OK;
        }

        return status;
}


static STATUS
    PopulateJavaUsbPnpDeviceInfoObjArray(NatEnv *env, jobjectArray jObjArrayPnpInfoList, jint jStartIdx,
        jint jNumobjects,PNP_DEVICE_INFO *dev_info)
    {

		STATUS				status					= ERROR;
		USHORT              index                   = 0;

		if(jObjArrayPnpInfoList != 0)
		{
			if(jObjArrayPnpInfoList != 0)
			{
				for(index = 0;((index < jNumobjects)&& (NAT_GET_OBJECTARRAY_ELEMENT(env, jObjArrayPnpInfoList, index) != 0));index++)
				{
					status |= SerializeDeviceInfoFromPnpArrayInfoObj(env, &dev_info[index], jObjArrayPnpInfoList, index);
				}
			}
		}

		return status;
}



NATEXPORT jint NATCALL Java_com_nds_core_pnp_PnPDeviceListimpl_natGetPnpUsbDeviceInfoList(NatEnv *env, jclass thisClass, jobjectArray jObjArrayPnpList, jint jStartIndex, jint jNumItems)
{
	jint	ret = JNI_ERROR;

	STATUS status = ERROR;

	PNP_DEVICE_INFO *deviceInfo = NULL;

	deviceInfo = APIPnp_GetDeviceinfo();

	if(deviceInfo != NULL)
	{
		status = PopulateJavaUsbPnpDeviceInfoObjArray(env,jObjArrayPnpList,jStartIndex,jNumItems,deviceInfo);
	}

	if(status == OK)
	{
		ret =JNI_OK;
	}

	return ret;
}

NATEXPORT jint NATCALL Java_com_nds_core_pnp_PnPManagerImpl_natGetPnpDeviceInfo( NatEnv *env, jclass thisClass, jint jDevNum, jobject jDeviceInfo)
{
	jint	ret = JNI_ERROR;
	STATUS status = ERROR;
	PNP_DEVICE_INFO deviceInfo = {0};

	status = ENGINE_GetDeviceInfo(jDevNum,&deviceInfo);

	if(status == OK)
	{
		status = SerializeDeviceInfoFromDeviceInfoObj(env,&deviceInfo,jDeviceInfo);
	}

	if(status == OK)
	{
		ret =JNI_OK;
	}

	return ret;
}

