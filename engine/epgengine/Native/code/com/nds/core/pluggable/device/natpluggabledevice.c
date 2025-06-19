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
*  Task/Module Name    :  Native part of DEVICE Module                        *
*  File Name           :  natdevice.c                                         *
*  Author              :  Surendra Singh                                      *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  This module deals with Java part.It exposes         *
*                         functionsto Java related with Device                *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*                                                                             *
*                                                                             *
*                                                                             *
*                                                                             *
******************************************************************************/
/* System common headers  */
#include "type.h"

#ifdef FEATURE_PLUGGABLE_DEVICE
#include "device.h"

/* XTV includes */
#include "xtv1_037.h"

/* Middleware specific headers */
#include "apitype.h"
#include "apiofs.h"
#include "apisvm.h"
#include "apidev.h"
#include "apicontext.h"

/* VMEngine specific headers */
#ifndef FEATURE_STANDARD_JNI
#include "vm_defs.h"
#include "nat.h"
#endif
#include "jni.h"
#include "natdata.h"
#include "natutil.h"
#include "nds_comm.h"

#include "locator.h"
#include "xtvsim.h"
#include "xtvcontrol.h"
#include "pluggabledevice.h"
#include "xtvdevicevalidation.h"
#include "natpluggabledevice.h"

/* Device callback members */
static jobject		f_DeviceConnectionCallbackObj		= 0;
   static NAT_METHOD f_DeviceConnectionCallbackMeth		= NULLVAL;

static STORAGE_DEVICE_STATUS_LIST_ENTRY		*f_device_status_head		= NULL;
static NatEnv* gEnv = NULL;

static STATUS
    SerializeBusInfo(_in_ NatEnv *env, _in_ ENG_PLUGGABLE_DEVICE *plug_device, _out_ jobject jBusObj);

static void
    NotifyJava_DeviceConnectionEvent(_in_ UBYTE device_state, _in_ ULONG device_handle, _in_ UBYTE device_type );

static void
    NotifyJava_DeviceStatus(_in_ ULONG device_handle, _in_ ULONG device_status);

static STORAGE_DEVICE_STATUS_LIST_ENTRY *GetStorageDeviceStatusListEntry(_in_ OBJ_TAG device_handle);

static STATUS SerializeTunerDevice(_in_ void *env,
    _in_ ENG_PLUGGABLE_DEVICE *plug_device, _out_ jobject jTunerDeviceObj);

static void SerialisePVRExtendedDeviceInfo(_in_ void *env,
    _out_ JNI_PVR_EXTENDED_DEVICE_INFO_OBJREF jni_pvr_ext_device_info,
    _in_ DISKSPACE_INFO disk_space);

/* callback function for device connection */
static void
    NotifyJava_DeviceConnectionEvent(_in_ UBYTE device_state, _in_ ULONG device_handle, _in_ UBYTE device_type )
    {
        if(f_DeviceConnectionCallbackMeth != NULLVAL)
        {

			CALL_VOID_METHOD_NPARAMS(gEnv, f_DeviceConnectionCallbackMeth, f_DeviceConnectionCallbackObj,
						0, 3, (jint)device_state, (jint)device_handle, (jint)device_type);
        }
    }

/* callback function for storage device status */
static void
    NotifyJava_DeviceStatus(_in_ ULONG device_handle, _in_ ULONG device_status)
	{
	    STORAGE_DEVICE_STATUS_LIST_ENTRY	*device_status_list_entry	= NULL;

	    device_status_list_entry = GetStorageDeviceStatusListEntry((OBJ_TAG)device_handle);

	    if (device_status_list_entry!= NULL)
	    {

		CALL_VOID_METHOD_NPARAMS(gEnv, device_status_list_entry->methp, device_status_list_entry->handler,
				0, 1, (jint) device_status);

	    }
	}

void com_nds_core_pluggable_device_shutdown(void)
{
    STORAGE_DEVICE_STATUS_LIST_ENTRY *device_status_list = f_device_status_head;

    /* ULive01499061 : Destroy the device list as the application cannot create 
       list further if the application exits with out destroying it*/
    ENGAPIPluggableDeviceDestroyDevListOnAppExit();
    
    while (device_status_list != NULL)
    {
        f_device_status_head = f_device_status_head->next;
        PDfree(device_status_list);
        device_status_list = f_device_status_head;
    }

    f_DeviceConnectionCallbackObj    = 0;
    f_DeviceConnectionCallbackMeth   = NULLVAL;
    gEnv = NULL;
}

NATEXPORT void NATCALL NATPLUGGABLEDEVICE_natSetDeviceConnectionHandlerCallback(_in_ NatEnv* env, _in_ jclass thisClass, 	_in_ jobject jDeviceHandlerObj)
    {
	int meth_index = 0;
	NAT_CLASSREF clsp = NULLVAL;

		if ((env == NULL) || (jDeviceHandlerObj == 0))
		{
			ENGAPIPluggableDeviceRegisterConnectiontHandler(NULL);
			if(f_DeviceConnectionCallbackObj != 0)
			{
			NAT_CLEAR_PERSIST_OBJECT(env, f_DeviceConnectionCallbackObj);
			}
			f_DeviceConnectionCallbackObj   = 0;
		f_DeviceConnectionCallbackMeth	= NULLVAL;
		}
		else
		{
		clsp = NAT_GET_OBJCLASSREF(env, jDeviceHandlerObj);
		if(clsp != NULL)
		{
			f_DeviceConnectionCallbackObj = jDeviceHandlerObj;
#ifndef FEATURE_STANDARD_JNI
			meth_index = clsp->first_method_index;
#endif
			f_DeviceConnectionCallbackMeth = NAT_GET_METHOD(env, clsp, meth_index, "event", "(III)V");
			if(f_DeviceConnectionCallbackObj != (jobject)0)
			{
				f_DeviceConnectionCallbackObj=NAT_SET_PERSIST_OBJECT(env, f_DeviceConnectionCallbackObj);
			}
			gEnv = env;
			ENGAPIPluggableDeviceRegisterConnectiontHandler(NotifyJava_DeviceConnectionEvent);
		}
	}
    }

NATEXPORT void NATCALL NATPLUGGABLEDEVICE_natRegisterDeviceStatusListener(_in_ NatEnv* env, _in_ jobject jStorageDevice,
    											_in_ jobject jStorageDeviceListener)
    {
        int meth_index = 0;
	 NAT_CLASSREF 						  clsp;
        JNI_STORAGE_DEVICE_OBJREF                   storage_device;
        STORAGE_DEVICE_STATUS_LIST_ENTRY	*device_status_list;

        /* Add this listener to our list */
        device_status_list = PDalloc(sizeof (STORAGE_DEVICE_STATUS_LIST_ENTRY));

        if((device_status_list != NULL)  &&(env != NULL))
        {
	     clsp = NAT_GET_OBJCLASSREF((Envcast )env, jStorageDeviceListener);
	     if(clsp != NULL)
	     {
            device_status_list->handler = jStorageDeviceListener;
#ifndef FEATURE_STANDARD_JNI
		     meth_index = clsp->first_method_index;
#endif
		     device_status_list->methp = NAT_GET_METHOD(env, clsp, meth_index, "notifyDeviceStatus", "(I)V");//TO DO private method access
	            storage_device  = (JNI_STORAGE_DEVICE_OBJREF)NAT_GET_OBJREF(env, jStorageDevice);
		     device_status_list->deviceHandle = NAT_GET_INT(env, storage_device, deviceHandle);
            if (f_device_status_head == NULL)
            {
                /* 1st element in list */
                device_status_list->next = NULL;
                /* Register the listener only once with appengine */
				gEnv= env;
                ENGAPIPluggableDeviceRegisterStorageDeviceStatusHandler(NotifyJava_DeviceStatus);
            }
            else
            {
                /* link into existing list */
                device_status_list->next = f_device_status_head;
            }
            f_device_status_head = device_status_list;
	     	}
        }
        else
        {
            /* TODO : out of memory */
        }
    }

    NATEXPORT void NATCALL NATPLUGGABLEDEVICE_natDeRegisterDeviceStatusListener(_in_ NatEnv* env, _in_ jclass thisClass,
    											_in_ jobject jStorageDeviceStatusHandler)
	{
		STORAGE_DEVICE_STATUS_LIST_ENTRY *device_status_info_node		= f_device_status_head;
		STORAGE_DEVICE_STATUS_LIST_ENTRY *prev_device_status_info_node	= NULL;

		/* Remove this listener from our list */
		while (device_status_info_node != NULL)
		{
			if (device_status_info_node->handler == jStorageDeviceStatusHandler)
			{
				if (device_status_info_node == f_device_status_head)
				{
					/* reset the list of the head */
					f_device_status_head = device_status_info_node->next;
				}
				else
				{
					/* re-link the list around this node that will be removed */
					prev_device_status_info_node->next = device_status_info_node->next;
				}
				PDfree(device_status_info_node);
				break;  /* from while */
			}
			prev_device_status_info_node = device_status_info_node;
			device_status_info_node = device_status_info_node->next;
		}
		if (f_device_status_head == NULL)
		{
		    /* DeRegister the listener with appengine */
			ENGAPIPluggableDeviceRegisterStorageDeviceStatusHandler(NULL);
		}
	}

 NATEXPORT jint NATCALL NATPLUGGABLEDEVICE_natGetDeviceType(_in_ NatEnv* env, _in_ jclass thisClass, _in_ jint jIndex)
    {
        STATUS					status       	= ERROR;
        jint					jDeviceType		= JNI_ERROR;
        ENG_PLUGGABLE_DEVICE	plug_device 	= {0};

        if((env != NULL))
        {
			status = ENGAPIPluggableDeviceGetDeviceFromIndex((USHORT) jIndex, &plug_device);

            if(status == OK)
            {
                jDeviceType = plug_device.device_type;
            }
        }
        return  ((status == OK) ? jDeviceType : JNI_ERROR);
    }

NATEXPORT jint NATCALL NATPLUGGABLEDEVICE_natCreateDeviceList(_in_ NatEnv* env, _in_ jclass thisClass,
																			_out_ jobject  jDeviceListImpl,_in_ jobject jFilter)
	{
		STATUS							status				= ERROR;
		jint        					jRet        		= JNI_ERROR;
		USHORT							list_size			= 0;
		ENG_DEVICE_FILTER				device_filter 		= {0,0};
		JNI_DEVICE_LIST_IMPL_OBJREF        jni_device_list	= NULLVAL;

		jni_device_list = (JNI_DEVICE_LIST_IMPL_OBJREF)NAT_GET_OBJREF(env, jDeviceListImpl);

		if((env != NULL )&& (jni_device_list != NULLVAL))
		{
			status = NATPLUGGABLEDEVICE_DeSerializeDeviceFilter(env, jFilter, &device_filter);

			if(status == OK)
			{
				status = ENGAPIPluggableDeviceCreateDeviceList(&device_filter, &list_size);
				if (status == OK)
				{
					NAT_SET_INT(env, jni_device_list, listSize,list_size);
					jRet = JNI_OK;
				}
			}
		}
		return jRet;
	}

NATEXPORT jint NATCALL NATPLUGGABLEDEVICE_natDestroyDeviceList(_in_ NatEnv* env, _in_ jclass thisClass)
    {
        STATUS	status = ERROR;

        if(env != NULL)
        {
            status = ENGAPIPluggableDeviceDestroyDeviceList();
        }
        return ((status == OK) ? JNI_OK : JNI_ERROR);
    }

NATEXPORT jint NATCALL NATPLUGGABLEDEVICE_natGetDeviceFromIndex(_in_ NatEnv* env, _in_ jclass thisClass, _in_ jint jIndex, _in_out_ jobject jDeviceObj)
    {
        STATUS					status		= ERROR;
        ENG_PLUGGABLE_DEVICE	plug_device = {0};

        if((env != NULL))
        {
        	status = ENGAPIPluggableDeviceGetDeviceFromIndex((USHORT) jIndex, &plug_device);

            if(status == OK)
            {
                status = NATPLUGGABLEDEVICE_SerializeDevice(env,&plug_device,jDeviceObj);
            }
        }
        return  ((status == OK) ? JNI_OK : JNI_ERROR);
    }

NATEXPORT jint NATCALL NATPLUGGABLEDEVICE_natGetDeviceFromDeviceHandle(_in_ NatEnv* env, _in_ jclass thisClass, _in_ jint jDeviceHandle, _in_out_ jobject jDeviceObj)
    {
        STATUS					status		= ERROR;
        ENG_PLUGGABLE_DEVICE	plug_device = {0};

        if((env != NULL))
        {
            status = ENGAPIPluggableDeviceGetDeviceFromDeviceHandle((ULONG) jDeviceHandle, &plug_device);

            if(status == OK)
            {
                status = NATPLUGGABLEDEVICE_SerializeDevice(env,&plug_device,jDeviceObj);
            }
        }
        return ((status == OK) ? JNI_OK : JNI_ERROR);
    }

NATEXPORT jint NATCALL NATPLUGGABLEDEVICE_natGetStorageDeviceFromIndex(_in_ NatEnv* env, _in_ jclass thisClass, _in_ jint jIndex, _in_out_ jobject jStorageDeviceObj)
    {
        STATUS					status		= ERROR;
        ENG_PLUGGABLE_DEVICE	plug_device = {0};

        if((env != NULL))
        {
            status = ENGAPIPluggableDeviceGetDeviceFromIndex((USHORT) jIndex, &plug_device);

            if(status == OK)
            {
                status = NATPLUGGABLEDEVICE_SerializeStorageDevice(env,&plug_device,jStorageDeviceObj);
            }
        }
        return ((status == OK) ? JNI_OK : JNI_ERROR);
    }

NATEXPORT jint NATCALL NATPLUGGABLEDEVICE_natGetTunerDeviceFromIndex(
    _in_ NatEnv* env, _in_ jclass thisClass, _in_ jint jIndex, _in_out_ jobject jTunerDeviceObj)
{
    STATUS status = ERROR;
    ENG_PLUGGABLE_DEVICE plug_device = {0};

    if (env != NULL)
    {
        status = ENGAPIPluggableDeviceGetDeviceFromIndex((USHORT) jIndex, &plug_device);

        if(status == OK)
        {
            status = SerializeTunerDevice(env, &plug_device, jTunerDeviceObj);
        }
    }
    return ((status == OK) ? JNI_OK : JNI_ERROR);
}

NATEXPORT jint NATCALL NATPLUGGABLEDEVICE_natGetStorageDeviceFromDeviceHandle(_in_ NatEnv* env, _in_ jclass thisClass, _in_ jint jDeviceHandle, _in_out_ jobject jStorageDeviceObj)
    {
        STATUS					status		= ERROR;
        ENG_PLUGGABLE_DEVICE	plug_device = {0};

        if((env != NULL))
        {
            status = ENGAPIPluggableDeviceGetDeviceFromDeviceHandle((ULONG) jDeviceHandle, &plug_device);

            if(status == OK)
            {
                status = NATPLUGGABLEDEVICE_SerializeStorageDevice(env,&plug_device,jStorageDeviceObj);
            }
        }
        return ((status == OK) ? JNI_OK : JNI_ERROR);
    }

NATEXPORT jint NATCALL NATPLUGGABLEDEVICE_natGetTunerDeviceFromDeviceHandle(
    _in_ NatEnv* env, _in_ jclass thisClass, _in_ jint jDeviceHandle, _in_out_ jobject jTunerDeviceObj)
{
    STATUS status = ERROR;
    ENG_PLUGGABLE_DEVICE plug_device = {0};

    if(env != NULL)
    {
        status = ENGAPIPluggableDeviceGetDeviceFromDeviceHandle(
            (ULONG) jDeviceHandle, &plug_device);

        if(status == OK)
        {
            status = SerializeTunerDevice(env, &plug_device, jTunerDeviceObj);
        }
    }
    return ((status == OK) ? JNI_OK : JNI_ERROR);
}

NATEXPORT jint NATCALL NATPLUGGABLEDEVICE_natGetUSBBusInfoFromDeviceHandle(_in_ NatEnv* env, _in_ jclass thisClass, _in_ jint jDeviceHandle, _in_out_ jobject jUSBBusObj)
    {
        STATUS					status		= ERROR;
        ENG_PLUGGABLE_DEVICE	plug_device = {0};

        if((env != NULL))
        {
            status = ENGAPIPluggableDeviceGetDeviceFromDeviceHandle((ULONG) jDeviceHandle, &plug_device);

            if(status == OK)
            {
                status = SerializeBusInfo(env,&plug_device,jUSBBusObj);
            }
        }
        return ((status == OK) ? JNI_OK : JNI_ERROR);
    }

NATEXPORT jint NATCALL NATPLUGGABLEDEVICE_natGetESATABusInfoFromDeviceHandle
		(_in_ NatEnv* env, _in_ jclass thisClass, _in_ jint jDeviceHandle, _in_out_ jobject jESATABusObj)
{
	STATUS					status		= ERROR;
	ENG_PLUGGABLE_DEVICE	plug_device = {0};
	if((env != NULL))
	{
		status = ENGAPIPluggableDeviceGetDeviceFromDeviceHandle((ULONG) jDeviceHandle, &plug_device);
		if(status == OK)
		{
			status = SerializeBusInfo(env,&plug_device,jESATABusObj);
		}
	}
	return ((status == OK) ? JNI_OK : JNI_ERROR);
}


NATEXPORT jint NATCALL NATPLUGGABLEDEVICE_natProcessValidation(_in_ NatEnv* env, _in_ jclass thisClass, _in_ jint jDeviceHandle, _in_ jboolean jOperationMode)
    {
        STATUS 		status	= ERROR;

		if((env != NULL))
		{
			status = ENGAPIPluggableDeviceProcessValidation((ULONG)jDeviceHandle, (BOOLEAN)jOperationMode);
		}
		return ((status == OK) ? JNI_OK : status);
    }

NATEXPORT jint NATCALL NATPLUGGABLEDEVICE_natGetDeviceMode(_in_ NatEnv* env, _in_ jclass thisClass, _in_ jint jDeviceHandle)
    {
        STATUS      status      = ERROR;
        jint        jRet        = JNI_ERROR;
        DEVICE_MODE device_mode = DEVICE_MODE_NONE;

        if((env != NULL))
        {
            status = ENGAPIPluggableDeviceGetStorageDeviceMode((ULONG) jDeviceHandle, &device_mode);

            if(status == OK)
            {
                jRet = device_mode;
            }
        }
        return jRet;
    }

NATEXPORT jint NATCALL NATPLUGGABLEDEVICE_natSetDeviceMode(_in_ NatEnv* env, _in_ jclass thisClass, _in_ jint jDeviceHandle, _in_ jint jDeviceMode, _in_ jboolean jProceed)
    {
        STATUS		status 	= ERROR;

		if((env != NULL))
		{
			status = ENGAPIPluggableDeviceSetStorageDeviceMode((ULONG)jDeviceHandle, (USHORT)jDeviceMode, (BOOLEAN)jProceed);
		}
		return ((status == OK) ? JNI_OK : status);
    }

NATEXPORT jint NATCALL NATPLUGGABLEDEVICE_natFormat(_in_ NatEnv* env, _in_ jclass thisClass, _in_ jint jDeviceHandle, _in_ jboolean jFormatMode, _in_ jboolean jRebootReuired)
    {
        STATUS 		status	= ERROR;

		if((env != NULL))
		{
			status = ENGAPIPluggableDeviceFormat((ULONG)jDeviceHandle, (BOOLEAN)jFormatMode, (BOOLEAN)jRebootReuired);
		}
		return ((status == OK) ? JNI_OK : status);
    }

NATEXPORT jint NATCALL NATPLUGGABLEDEVICE_natFindDeviceByDeviceHandle(_in_ NatEnv* env, _in_ jclass thisClass, _in_ jint jDeviceHandle)
	{
		BOOLEAN    	is_found		= FALSE;
		USHORT      device_index	= 0;

		is_found = ENGAPIPluggableDeviceFindDeviceByDeviceHandle((ULONG)jDeviceHandle, &device_index);

		return ((is_found == TRUE) ? device_index : JNI_ERROR);
	}

/* Get the Validation Mode */
NATEXPORT jint NATCALL NATPLUGGABLEDEVICE_natGetValidationMode(NatEnv* env, jclass thisClass)
{
    jint jRet = JNI_ERROR;
    STATUS status = ERROR;
    UBYTE validation_mode = 0;

    if (env != NULL)
    {
        status = ENGAPIPluggableGetValidationMode(&validation_mode);
        if(OK == status)
        {
            jRet = (jint)validation_mode;
        }
    }
    return jRet;
}

/* Set the Validation Mode */
NATEXPORT jint NATCALL NATPLUGGABLEDEVICE_natSetValidationMode(NatEnv* env, jclass thisClass, jint jValidationMode)
{
    jint jRet = JNI_ERROR;
    STATUS status = ERROR;

    if (env != NULL)
    {
        status = ENGAPIPluggableSetValidationMode((UBYTE)jValidationMode);
        if(OK == status)
        {
            jRet = JNI_OK;
        }
    }
    return jRet;
}

/* Get Wifi pluggable device capabilities */
NATEXPORT jint NATCALL NATPLUGGABLEDEVICE_natGetWifiDeviceCapability(_in_ NatEnv* env, _in_ jclass thisClass, _in_ jint jdeviceHandle, _in_out_ jobject jObjWifiDevice)
{
    STATUS status = ERROR;
    ENG_PLUGGABLE_DEVICE plug_device = {0};

    if ((env != NULL) && (jObjWifiDevice != 0))
    {
        if (OK == ENGAPIPluggableDeviceGetDeviceFromDeviceHandle((ULONG) jdeviceHandle, &plug_device))
        {
            status = NATPLUGGABLEDEVICE_SerializeWifiDeviceCapabilities(env,&plug_device,jObjWifiDevice);
        }
    }
    return ((status == OK) ? JNI_OK : JNI_ERROR);
}

NATEXPORT jint NATCALL NATPLUGGABLEDEVICE_natGetWifiDeviceFromIndex(_in_ NatEnv* env, _in_ jclass thisClass, _in_ jint jIndex, _in_out_ jobject jWifiDeviceObj)
{
    STATUS status = ERROR;
    ENG_PLUGGABLE_DEVICE plug_device = {0};

    if (env != NULL)
    {
        status = ENGAPIPluggableDeviceGetDeviceFromIndex((USHORT) jIndex, &plug_device);

        if (status == OK)
        {
            status = NATPLUGGABLEDEVICE_SerializeWifiDeviceCapabilities(env,&plug_device,jWifiDeviceObj);
        }
    }
    return ((status == OK) ? JNI_OK : JNI_ERROR);
}

STATUS
    NATPLUGGABLEDEVICE_SerializeDevice(_in_ NatEnv *env, _in_ ENG_PLUGGABLE_DEVICE *plug_device, _out_ jobject jDeviceObj)
    {
		STATUS		status			= ERROR;
		jstring jTempString = 0;
		JNI_DEVICE_OBJREF jni_device		= NULLVAL;

		if ( (jDeviceObj!= 0) && ( env != NULL) )
		{
			jTempString = JavaStringFromCByteArray(env, plug_device->device_name);
			jni_device = (JNI_DEVICE_OBJREF)NAT_GET_OBJREF(env, jDeviceObj);

			if (NULLVAL != jni_device)
			{
				NAT_SET_OBJECT(env,jni_device,name,"Ljava/lang/String;",jTempString);
				NAT_SET_INT(env, jni_device, busType, (jint)plug_device->bus_type);
				NAT_SET_INT(env, jni_device, deviceType, (jint)plug_device->device_type);
				NAT_SET_INT(env, jni_device, deviceHandle, (jint)plug_device->device_handle);
				NAT_SET_INT(env, jni_device, lastError, (jint)plug_device->last_error);
				NAT_SET_INT(env, jni_device, lastErrorReason, (jint)plug_device->last_error_reason);

				status = OK;
			}
		}
       	return status;
    }


STATUS
    NATPLUGGABLEDEVICE_SerializeStorageDevice(_in_ NatEnv *env, _in_ ENG_PLUGGABLE_DEVICE *plug_device, _out_ jobject jStorageDeviceObj)
    {
        STATUS                      status              = ERROR;
        JNI_STORAGE_DEVICE_OBJREF   jni_storage_device  = NULLVAL;
        jstring                     jTempString         = 0;
        BOOLEAN                     isInteral           = FALSE;

        jlong lvar = {0};
        if ( (jStorageDeviceObj!= 0) && ( env != NULL) )
        {
            jni_storage_device = (JNI_STORAGE_DEVICE_OBJREF)NAT_GET_OBJREF(env, jStorageDeviceObj);
            jTempString = JavaStringFromCByteArray(env, plug_device->device_name);
            NAT_SET_OBJECT(env,jni_storage_device,name,"Ljava/lang/String;",jTempString);
            NAT_SET_INT(env, jni_storage_device, busType, (jint)plug_device->bus_type);
            NAT_SET_INT(env, jni_storage_device, deviceType, (jint)plug_device->device_type);
            NAT_SET_INT(env, jni_storage_device, deviceHandle, (jint)plug_device->device_handle);
            NAT_SET_INT(env, jni_storage_device, lastError, (jint)plug_device->last_error);
            NAT_SET_INT(env, jni_storage_device, lastErrorReason, (jint)plug_device->last_error_reason);
            NAT_SET_LONG_LO(lvar, (jint)plug_device->device.storage_device.sector_count_low);
            NAT_SET_LONG_HI(lvar, (jint)plug_device->device.storage_device.sector_count_high);
            NAT_SET_LONG(env, jni_storage_device, sectorCount, lvar);
            NAT_SET_INT(env, jni_storage_device, deviceMode, (jint)plug_device->device_mode);
            NAT_SET_INT(env, jni_storage_device, sectorSize, (jint)plug_device->device.storage_device.sector_size);
            NAT_SET_INT(env, jni_storage_device, powerState, (jint)plug_device->device.storage_device.power_state);
            if(plug_device->xtv_device.xtv_device_info.location_type == MASS_STORAGE_TYPE_INTERNAL)
            {
                isInteral = TRUE;
            }
            NAT_SET_INT(env, jni_storage_device, isInternal, (jboolean)isInteral);
            status = OK;
        }
        return status;
    }

STATUS
    NATPLUGGABLEDEVICE_DeSerializeDeviceFilter(_in_ NatEnv * env,
    _in_ jobject jDeviceFilter, _out_ ENG_DEVICE_FILTER * device_filter)
    {
        STATUS status = ERROR;
        JNI_DEVICE_FILTER_OBJREF jni_device_filter = NULLVAL;

        if (jDeviceFilter != 0)
        {
            jni_device_filter = (JNI_DEVICE_FILTER_OBJREF) NAT_GET_OBJREF(env,jDeviceFilter);
            if( jni_device_filter != NULLVAL)
            {
				device_filter->bus_type = (ENG_BUS_TYPE)NAT_GET_INT(env, jni_device_filter, busType);
				device_filter->device_type = (ENG_BUS_TYPE)NAT_GET_INT(env, jni_device_filter, deviceType);
                status = OK;
            }
        }
        return status;
    }

STATUS NATPLUGGABLEDEVICE_SerializeWifiDeviceCapabilities(_in_ void *env, _in_ ENG_PLUGGABLE_DEVICE *plug_device, _out_ jobject jObjWifiDevice)
{
    STATUS status = ERROR;
    jstring jTempString = 0;
    JNI_WIFI_DEVICE_OBJREF jni_wifi_device = NULLVAL;
    jbyteArray jTempByteArray = 0;

    if ( (plug_device != NULL) && (jObjWifiDevice != 0) && ( env != NULL) )
    {
        jni_wifi_device = (JNI_WIFI_DEVICE_OBJREF)NAT_GET_OBJREF(env, jObjWifiDevice);
        if (jni_wifi_device != NULLVAL)
        {
            NAT_SET_INT(env,jni_wifi_device,busType,plug_device->bus_type);
            NAT_SET_INT(env,jni_wifi_device,deviceType,plug_device->device_type);
            NAT_SET_INT(env,jni_wifi_device,deviceHandle,plug_device->device_handle);
            NAT_SET_INT(env,jni_wifi_device,lastError,plug_device->last_error);
            NAT_SET_INT(env,jni_wifi_device,lastErrorReason,plug_device->last_error_reason);
            jTempByteArray = JavaByteArrayFromCDataArray(env, (UBYTE*)plug_device->device.wifi_device.wifi_dev_caps.dev_mac_addr, WIFI_MAC_ADDR_MAX_LENGTH);
            jTempByteArray = NAT_SET_PERSIST_OBJECT(env,jTempByteArray);
            jTempString = JavaStringFromCByteArray(env, plug_device->device_name);
            jni_wifi_device = (JNI_WIFI_DEVICE_OBJREF)NAT_GET_OBJREF(env, jObjWifiDevice);
            if (NULLVAL != jni_wifi_device)
            {
                NAT_SET_OBJECT(env,jni_wifi_device,name,"Ljava/lang/String;",jTempString);
                NAT_SET_OBJECT(env, jni_wifi_device,devMacAddr, "[B", jTempByteArray);
                NAT_SET_INT(env,jni_wifi_device,operatingModes,plug_device->device.wifi_device.wifi_dev_caps.operating_modes);
                NAT_SET_INT(env,jni_wifi_device,wpsConfigMethods,plug_device->device.wifi_device.wifi_dev_caps.wps_config_methods);
                NAT_SET_INT(env,jni_wifi_device,features,plug_device->device.wifi_device.wifi_dev_caps.features);
                NAT_SET_INT(env,jni_wifi_device,estimatedScanTime,plug_device->device.wifi_device.wifi_dev_caps.estimated_scan_time);
                NAT_SET_INT(env,jni_wifi_device,estimatedConnectTime,plug_device->device.wifi_device.wifi_dev_caps.estimated_connect_time);
                if (plug_device->device.wifi_device.wifi_dev_caps.uuid != NULL)
                {
                    jTempString = 0;
                    jTempString = JavaStringFromCByteArray(env, plug_device->device.wifi_device.wifi_dev_caps.uuid);
                    jni_wifi_device = (JNI_WIFI_DEVICE_OBJREF)NAT_GET_OBJREF(env, jObjWifiDevice);
                    if (NULLVAL != jni_wifi_device)
                    {
                        NAT_SET_OBJECT(env,jni_wifi_device,uuID,"Ljava/lang/String;",jTempString);
                    }
                }
                status = OK;
            }
            NAT_CLEAR_PERSIST_OBJECT(env,jTempByteArray);
        }
    }
    return status;
}

NATEXPORT jint NATCALL NATPLUGGABLEDEVICE_natGetStatus(_in_ NatEnv* env, _in_ jclass thisClass, _in_ jint jDeviceHandle)
{
    STATUS status = ERROR;
    jint jRet = JNI_ERROR;
    STORAGE_DEVICE_STATUS device_status = STORAGE_DEVICE_EVENT_UNDEF;

    if (env != NULL)
    {
        status = ENGAPIPluggableDeviceGetDeviceStatus((ULONG)jDeviceHandle, &device_status);

        if (status == OK)
        {
            jRet = device_status;
        }
    }
    return jRet;
}

NATEXPORT jint NATCALL NATPLUGGABLEDEVICE_natGetDevicePartitionType(_in_ NatEnv* env, _in_ jclass thisClass, _in_ jint jDeviceHandle, _out_ jobject jpartitionType)
{
    STATUS status = ERROR;
    jint jRet = JNI_ERROR;
    PNP_PARTITION_TYPE partition_type = PNP_PARTITION_TYPE_NONE;
    NAT_INT_OBJREF jni_partition_type = NULLVAL;

	if( jpartitionType != 0)
	{
        jni_partition_type = (NAT_INT_OBJREF)NAT_GET_OBJREF(env, jpartitionType);
        if((env != NULL )&& (jni_partition_type != NULLVAL))
        {
            status = ENGAPIPluggableDeviceGetDevicePartitionType((ULONG)jDeviceHandle, &partition_type);

            if (status == OK)
            {
                 NAT_SET_INT(env, jni_partition_type, value ,(jint)partition_type);
                 jRet = JNI_OK; 
            }
        }
	}
    return jRet;
}

NATEXPORT jint NATCALL NATPLUGGABLEDEVICE_natGetRGMIIBusInfoFromDeviceHandle (_in_ NatEnv* env,
    _in_ jclass thisClass, _in_ jint jDeviceHandle, _out_ jobject jRGMIIBusObj)
    {
        STATUS					status		= ERROR;
        ENG_PLUGGABLE_DEVICE	plug_device = {0};

        if((env != NULL))
        {
            status = ENGAPIPluggableDeviceGetDeviceFromDeviceHandle((ULONG) jDeviceHandle, &plug_device);

            if(status == OK)
            {
                status = SerializeBusInfo(env,&plug_device,jRGMIIBusObj);
            }
        }
        return ((status == OK) ? JNI_OK : JNI_ERROR);
    }

NATEXPORT jint NATCALL NATPLUGGABLEDEVICE_natGetPVRExtendedDeviceInfo(
    NatEnv* env, jobject jObjPVRExtendedDeviceInfo)
{
    STATUS                              status                 =  ERROR;
    DISKSPACE_INFO                      disk_space              = {0};
    JNI_PVR_EXTENDED_DEVICE_INFO_OBJREF jni_pvr_ext_device_info = NULLVAL;

    if ((env != NULL) && (jObjPVRExtendedDeviceInfo != 0))
    {
        jni_pvr_ext_device_info = (JNI_PVR_EXTENDED_DEVICE_INFO_OBJREF)NAT_GET_OBJREF(env, jObjPVRExtendedDeviceInfo);

        if(jni_pvr_ext_device_info != NULLVAL)
        {
            status = ENGAPIPluggableDeviceGetDeviceInfo(
                (ULONG)(NAT_GET_INT(env, jni_pvr_ext_device_info, deviceHandle)),
                (USHORT)(NAT_GET_INT(env, jni_pvr_ext_device_info, partitionType)),
                &disk_space);
            if(status == OK)
            {
                SerialisePVRExtendedDeviceInfo(env, jni_pvr_ext_device_info, disk_space);
            }
        }
    }
    return ((status == OK)? JNI_OK: JNI_ERROR);
}

NATEXPORT jint NATCALL NATPLUGGABLEDEVICE_natGetActualFreeDiskSize( NatEnv* env, jclass thisClass, jint jDiskPartionType,
    jint deviceHandle)
{
    STATUS   status   = ERROR;
    XULONG   disk_size = 0;

    status = ENGAPIPluggableDeviceGetActualFreeDiskSize((XTV_DISK_PARTITION_TYPE)jDiskPartionType, &disk_size);

    return ((status == OK)? ((jint)disk_size): JNI_ERROR);
}

#ifdef FEATURE_USB_CAM
NATEXPORT jint NATCALL NATPLUGGABLEDEVICE_natGetUsbCamStatus(_in_ NatEnv* env, _in_ jclass thisClass, _in_ jint jDeviceHandle)
    {
        STATUS      status      = ERROR;
        jint        jRet        = JNI_ERROR;
        PLUGGABLE_DEVICE_STATE device_status = -1;

        if(env != NULL)
        {
            status = ENGAPIPluggableDeviceGetUsbCamStatus((ULONG) jDeviceHandle, &device_status);

            if(status == OK)
            {
                jRet = device_status;
            }
        }
        return jRet;
    }
#endif/*FEATURE_USB_CAM*/

static STATUS SerializeBusInfo(_in_ NatEnv *env, _in_ ENG_PLUGGABLE_DEVICE *plug_device, _out_ jobject jBusObj)
    {
    STATUS status                               = ERROR;
    JNI_USB_BUS_INFORMATION_OBJREF jni_bus_Info       = NULLVAL;
    JNI_USB_BUS_INFORMATION  jni_bus_Info_local = {0};
    JNI_ESATA_BUS_INFORMATION_OBJREF jni_esata_bus_info = NULLVAL;
    JNI_ESATA_BUS_INFORMATION jni_esata_bus_info_local = {0};
    JNI_RGMII_BUS_INFORMATION_OBJREF jni_rgmii_bus_Info = NULLVAL;
    jstring         jTemp1       = 0;
    jstring         jTemp2       = 0;
    jstring         jTemp3       = 0;
    jstring         jTemp4       = 0;

    if ( (jBusObj!= 0) && ( env != NULL) )
        {
            if(plug_device->bus_type == ENG_BUS_TYPE_USB)
            {
                jni_bus_Info_local.vendorName   = JavaStringFromCByteArray(env,
                                                    (UBYTE*)plug_device->bus_info.usb_bus_info.vendor_name);
                jTemp1 = NAT_SET_PERSIST_OBJECT(env, jni_bus_Info_local.vendorName);

                jni_bus_Info_local.serialNumber = JavaStringFromCByteArray(env,
                                                    (UBYTE*)plug_device->bus_info.usb_bus_info.serial_number);

                jTemp2 = NAT_SET_PERSIST_OBJECT(env, jni_bus_Info_local.serialNumber);

                jni_bus_Info_local.deviceName   = JavaStringFromCByteArray(env, plug_device->device_name);

                jTemp3 = NAT_SET_PERSIST_OBJECT(env, jni_bus_Info_local.deviceName);

                jni_bus_Info_local.productName  = JavaStringFromCByteArray(env,
                                                    (UBYTE*)plug_device->bus_info.usb_bus_info.product_name);

                jni_bus_Info = (JNI_USB_BUS_INFORMATION_OBJREF)NAT_GET_OBJREF(env, jBusObj);

                NAT_SET_INT(env, jni_bus_Info, busType, (jint)plug_device->bus_type );
                NAT_SET_INT(env, jni_bus_Info, vendorId, (jint)plug_device->bus_info.usb_bus_info.vendor_id );
                NAT_SET_INT(env, jni_bus_Info, productId, (jint)plug_device->bus_info.usb_bus_info.product_id );
                NAT_SET_INT(env, jni_bus_Info, deviceClass, (jint)plug_device->bus_info.usb_bus_info.device_class );
                NAT_SET_INT(env, jni_bus_Info, subClass, (jint)plug_device->bus_info.usb_bus_info.sub_class);
                NAT_SET_INT(env, jni_bus_Info, protocol, (jint)plug_device->bus_info.usb_bus_info.protocol);
                NAT_SET_INT(env, jni_bus_Info, busSpeed,(jint)plug_device->bus_info.usb_bus_info.bus_speed);

                NAT_SET_OBJECT(env, jni_bus_Info, vendorName,"Ljava/lang/String;", jni_bus_Info_local.vendorName);
                NAT_SET_OBJECT(env, jni_bus_Info, serialNumber,"Ljava/lang/String;", jni_bus_Info_local.serialNumber);
                NAT_SET_OBJECT(env, jni_bus_Info, deviceName,"Ljava/lang/String;", jni_bus_Info_local.deviceName);
                NAT_SET_OBJECT(env, jni_bus_Info, productName,"Ljava/lang/String;", jni_bus_Info_local.productName);

                NAT_CLEAR_PERSIST_OBJECT(env, jTemp1);
                NAT_CLEAR_PERSIST_OBJECT(env, jTemp2);
                NAT_CLEAR_PERSIST_OBJECT(env, jTemp3);

                status = OK;
            }
            else if (plug_device->bus_type == ENG_BUS_TYPE_ESATA)
            {
                jni_esata_bus_info_local.modelNumber = JavaStringFromCDataArray(env, (UBYTE*)plug_device->bus_info.esata_bus_info.model_number,
                                                                    ENG_MAX_LENGTH_ESATA_MODEL_NUMBER) ;
                jTemp1 = NAT_SET_PERSIST_OBJECT(env, jni_esata_bus_info_local.modelNumber);

                jni_esata_bus_info_local.serialNumber = JavaStringFromCDataArray(env, (UBYTE*)plug_device->bus_info.esata_bus_info.serial_number,
                                                                    ENG_MAX_LENGTH_ESATA_SERIAL_NUMBER) ;
                jTemp2 = NAT_SET_PERSIST_OBJECT(env, jni_esata_bus_info_local.serialNumber);

                jni_esata_bus_info_local.deviceName = JavaStringFromCDataArray(env, (UBYTE*)plug_device->device_name,
                                                                    ENG_MAX_LENGTH_DEVICE_NAME) ;
                jTemp3 = NAT_SET_PERSIST_OBJECT(env, jni_esata_bus_info_local.deviceName);

                jni_esata_bus_info_local.firmwareRevision = JavaStringFromCDataArray(env, (UBYTE*)plug_device->bus_info.esata_bus_info.firmware_revision,
                                                                    ENG_MAX_LENGTH_ESATA_FIRMWARE_REVISION_NUMBER) ;

                jni_esata_bus_info_local.manufacturerID = JavaStringFromCDataArray(env, (UBYTE*)plug_device->bus_info.esata_bus_info.manufacturerID,
                                                                    ENG_MAX_LENGTH_ESATA_MANUFACTURER_NUMBER) ;
                jTemp4 = NAT_SET_PERSIST_OBJECT(env, jni_esata_bus_info_local.manufacturerID);

                jni_esata_bus_info = (JNI_ESATA_BUS_INFORMATION_OBJREF)NAT_GET_OBJREF(env, jBusObj);

                NAT_SET_INT(env, jni_esata_bus_info, busType, (jint)plug_device->bus_type );
                NAT_SET_OBJECT(env, jni_esata_bus_info, modelNumber,"Ljava/lang/String;", jni_esata_bus_info_local.modelNumber);
                NAT_SET_OBJECT(env, jni_esata_bus_info, serialNumber,"Ljava/lang/String;", jni_esata_bus_info_local.serialNumber);
                NAT_SET_OBJECT(env, jni_esata_bus_info, deviceName,"Ljava/lang/String;", jni_esata_bus_info_local.deviceName);
                NAT_SET_OBJECT(env, jni_esata_bus_info, firmwareRevision,"Ljava/lang/String;", jni_esata_bus_info_local.firmwareRevision);
                NAT_SET_OBJECT(env, jni_esata_bus_info, manufacturerID,"Ljava/lang/String;", jni_esata_bus_info_local.manufacturerID);

                NAT_CLEAR_PERSIST_OBJECT(env, jTemp1);
                NAT_CLEAR_PERSIST_OBJECT(env, jTemp2);
                NAT_CLEAR_PERSIST_OBJECT(env, jTemp3);
                NAT_CLEAR_PERSIST_OBJECT(env, jTemp4);

                status = OK;
            }
            else if (plug_device->bus_type == ENG_BUS_TYPE_RGMII)
            {
                jni_rgmii_bus_Info = (JNI_RGMII_BUS_INFORMATION_OBJREF)NAT_GET_OBJREF(env, jBusObj);

                NAT_SET_INT(env, jni_rgmii_bus_Info, busType, (jint)plug_device->bus_type );
            }
        }
        return status;
    }

static STORAGE_DEVICE_STATUS_LIST_ENTRY *GetStorageDeviceStatusListEntry(_in_ OBJ_TAG device_handle)
	{
		STORAGE_DEVICE_STATUS_LIST_ENTRY *device_status_info_node = f_device_status_head;

		/* Find the linked list entry that relates to this device number */
		while (device_status_info_node != NULL)
		{
			if (device_status_info_node->deviceHandle == (OBJ_TAG)device_handle)
			{
				break;  /* from while */
			}
			device_status_info_node = device_status_info_node->next;
		}
		return device_status_info_node;
}

static STATUS SerializeTunerDevice(_in_ void *env,
    _in_ ENG_PLUGGABLE_DEVICE *plug_device, _out_ jobject jTunerDeviceObj)
{
    STATUS status = ERROR;
    JNI_TUNER_DEVICE_OBJREF jni_tuner_device = NULLVAL;

    if ((jTunerDeviceObj!= 0) && ( env != NULL))
    {
        jni_tuner_device = (JNI_TUNER_DEVICE_OBJREF)NAT_GET_OBJREF(env, jTunerDeviceObj);

        if (jni_tuner_device != NULLVAL)
        {
            NAT_SET_INT(env, jni_tuner_device, busType, (jint)plug_device->bus_type);
            NAT_SET_INT(env, jni_tuner_device, deviceType, (jint)plug_device->device_type);
            NAT_SET_INT(env, jni_tuner_device, deviceHandle, (jint)plug_device->device_handle);
            NAT_SET_INT(env, jni_tuner_device, lastError, (jint)plug_device->last_error);
            NAT_SET_INT(env, jni_tuner_device, lastErrorReason,
                (jint)plug_device->last_error_reason);
            NAT_SET_INT(env, jni_tuner_device, tunerType,
                (jint)plug_device->device.tuner_device.tuner_type);
            NAT_SET_INT(env, jni_tuner_device, tunerMode,
                (jint)plug_device->device.tuner_device.tuner_mode);
            NAT_SET_INT(env, jni_tuner_device, isWhiteListed,
                (jint)plug_device->device.tuner_device.whitelisted);
            status = OK;
        }
    }
    return status;
}

static void SerialisePVRExtendedDeviceInfo(_in_ void *env,
    _out_ JNI_PVR_EXTENDED_DEVICE_INFO_OBJREF jni_pvr_ext_device_info,
    _in_ DISKSPACE_INFO disk_space)
{
    NAT_SET_INT(env, jni_pvr_ext_device_info, fullSize, disk_space.full_disk_size);
    NAT_SET_INT(env, jni_pvr_ext_device_info, usedSize, disk_space.used_disk_size);
    NAT_SET_INT(env, jni_pvr_ext_device_info, freeSize, disk_space.free_disk_size);
    NAT_SET_INT(env, jni_pvr_ext_device_info, estimatedSize, disk_space.estiamted_disk_size);
    NAT_SET_INT(env, jni_pvr_ext_device_info, fullDuration, disk_space.full_disk_duration);
    NAT_SET_INT(env, jni_pvr_ext_device_info, usedDuration, disk_space.used_disk_duration);
    NAT_SET_INT(env, jni_pvr_ext_device_info, freeDuration, disk_space.free_disk_duration);
    NAT_SET_INT(env, jni_pvr_ext_device_info, estimatedDuration, disk_space.estiamted_disk_duration);
}

#endif/* FEATURE_PLUGGABLE_DEVICE */

