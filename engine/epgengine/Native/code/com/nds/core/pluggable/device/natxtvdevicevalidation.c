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
*  Task/Module Name    :  Native part of XTV device validation module         *
*  File Name           :  natxtvdevicevalidation.c                            *
*  Author              :  Guruprasad Jois                                     *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  This module deals with Java part.It exposes         *
*                         functions to Java related with XTV device validation*
*                      :                                                      *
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
#include "natxtvdevicevalidation.h"

#ifdef EPGE_PLUGGABLE_DEVICE_VALIDATION_HANDLING 
static STORAGE_DEVICE_VALIDATION_LIST_ENTRY *f_device_validation_head = NULL;
static jobject f_DeviceValidationCallbackObj             = 0;
static NAT_METHOD f_DeviceValidationCallbackMeth         = NULLVAL;
static NatEnv* gEnv = NULL;

static STORAGE_DEVICE_VALIDATION_LIST_ENTRY *GetStorageDeviceValidationListEntry(_in_ OBJ_TAG device_handle,
    _in_ ENG_VALIDATION_REPORT * validation_report);


static void NotifyJava_DeviceValidationEvent(_in_ ULONG device_handle,
    _in_ ENG_DEVICE_TYPE device_type);

static void NotifyJava_DeviceValidationReport(_in_ ULONG device_handle, _in_ ENG_VALIDATION_REPORT * validation_report);


/* callback function for storage device validation*/
static void NotifyJava_DeviceValidationReport(_in_ ULONG device_handle,
    _in_ ENG_VALIDATION_REPORT * validation_report)
{
    STORAGE_DEVICE_VALIDATION_LIST_ENTRY *device_validation_list_entry = NULL;

    device_validation_list_entry = GetStorageDeviceValidationListEntry((OBJ_TAG)device_handle, validation_report);

    if (device_validation_list_entry!= NULL)
    {
        CALL_VOID_METHOD_NPARAMS(gEnv, device_validation_list_entry->methp, device_validation_list_entry->handler,
            0,  1, (jint) device_validation_list_entry->deviceHandle);
    }
}

/* callback function for device validation */
static void NotifyJava_DeviceValidationEvent(_in_ ULONG device_handle,
        _in_ ENG_DEVICE_TYPE device_type)
{
    if(f_DeviceValidationCallbackMeth != NULLVAL)
    {
        CALL_VOID_METHOD_NPARAMS(gEnv, f_DeviceValidationCallbackMeth, f_DeviceValidationCallbackObj,
            0, 2,  (jint)device_handle, (jint)device_type);
    }
}

static STORAGE_DEVICE_VALIDATION_LIST_ENTRY *GetStorageDeviceValidationListEntry(_in_ OBJ_TAG device_handle,
    _in_ ENG_VALIDATION_REPORT * validation_report)
{
    STORAGE_DEVICE_VALIDATION_LIST_ENTRY *device_validation_info_node = f_device_validation_head;

    /* Find the linked list entry that relates to this device number */
    while (device_validation_info_node != NULL)
    {
        if (device_validation_info_node->deviceHandle == (OBJ_TAG)device_handle)
        {
            device_validation_info_node->validationReport.readThroughput = (jint) validation_report->read_throughput;
            device_validation_info_node->validationReport.writeThroughput = (jint) validation_report->write_throughput;
            device_validation_info_node->validationReport.validationStatus = (jint) validation_report->validation_status;
            break;  /* from while */
        }
        device_validation_info_node= device_validation_info_node->next;
    }
    return device_validation_info_node;
}

void com_nds_core_xtvdevicevalidation_shutdown(void)
{
    STORAGE_DEVICE_VALIDATION_LIST_ENTRY *device_validation_list = f_device_validation_head;

    while (device_validation_list != NULL)
    {
        f_device_validation_head = f_device_validation_head->next;
        PDfree(device_validation_list);
        device_validation_list = f_device_validation_head;
    }
    gEnv = NULL;
}
#endif /* EPGE_PLUGGABLE_DEVICE_VALIDATION_HANDLING */

/*This will return the validation status defined in StorageDeviceValidationReport*/
NATEXPORT jint NATCALL NATXTVDEVICEVALIDATION_natFillValidationReport(_in_ NatEnv* env, _in_ jclass thisClass, _in_out_ jobject jValidationReportObj, _in_ jint jDeviceHandle)
{
    STATUS                                  status                  = ERROR;
#ifdef EPGE_PLUGGABLE_DEVICE_VALIDATION_HANDLING 
    STORAGE_DEVICE_VALIDATION_LIST_ENTRY    *device_validation_list = f_device_validation_head;
    JNI_VALIDATION_REPORT_OBJREF            jni_validation_report   = NULLVAL;


    if (jValidationReportObj != 0)
    {
        jni_validation_report = (JNI_VALIDATION_REPORT_OBJREF)NAT_GET_OBJREF(env, jValidationReportObj);
        /* Find the linked list entry that relates to this device number */
        while (device_validation_list != NULL)
        {
            if (device_validation_list->deviceHandle == (OBJ_TAG)jDeviceHandle)
            {
                NAT_SET_INT(env, jni_validation_report, readThroughput, (jint)device_validation_list->validationReport.readThroughput);
                NAT_SET_INT(env, jni_validation_report, writeThroughput, (jint)device_validation_list->validationReport.writeThroughput);
                NAT_SET_INT(env, jni_validation_report, validationStatus, (jint)device_validation_list->validationReport.validationStatus);
                status = OK;
                break;  /* from while */
            }
        }
    }
#endif/*#ifdef EPGE_PLUGGABLE_DEVICE_VALIDATION_HANDLING */
    return ((status == OK) ? JNI_OK : JNI_ERROR);
}

/* This is a combined validaion report for the device which will return combined status defined
in DeviceValidationReport interface*/
NATEXPORT jint NATCALL NATXTVDEVICEVALIDATION_natFillDeviceValidationReport(_in_ NatEnv* env,
    _in_out_ jobject jValidationReportObj, _in_ jint jDeviceHandle)
{
    STATUS status = ERROR;
#ifdef EPGE_PLUGGABLE_DEVICE_VALIDATION_HANDLING 
    PL_ENGINE_VALIDATION_REPORT report = {0};
    JNI_DEVICE_VALIDATION_REPORT_OBJREF jni_validation_report  = NULLVAL;

    if (jValidationReportObj != 0)
    {
        jni_validation_report = (JNI_DEVICE_VALIDATION_REPORT_OBJREF)NAT_GET_OBJREF(env, jValidationReportObj);

        if (jni_validation_report != NULLVAL)
        {
            status = ENGAPIXtvDeviceValidationGetValidationReportFromDeviceHandle((ULONG)jDeviceHandle, &report);

            if (status == OK)
            {
                NAT_SET_INT(env, jni_validation_report, reportStatus, (jint)report.validation_report.validation_status);
            }
        }
    }
#endif /* EPGE_PLUGGABLE_DEVICE_VALIDATION_HANDLING  */
    return ((status == OK) ? JNI_OK : JNI_ERROR);
}

NATEXPORT void NATCALL NATXTVDEVICEVALIDATION_natRegisterDeviceValidationListener(_in_ NatEnv* env, _in_ jobject jStorageDevice, _in_ jobject jStorageDeviceValidationHandler)
{
#ifdef EPGE_PLUGGABLE_DEVICE_VALIDATION_HANDLING 
    int meth_index = 0;
    NAT_CLASSREF clsp = NULLVAL;
    JNI_STORAGE_DEVICE_OBJREF storage_device = NULLVAL;
    STORAGE_DEVICE_VALIDATION_LIST_ENTRY *device_validation_list = NULL;

    /* Add this listener to our list */
    device_validation_list = PDalloc(sizeof (STORAGE_DEVICE_VALIDATION_LIST_ENTRY));

    if((device_validation_list != NULL) && (env != NULL))
    {
        clsp = NAT_GET_OBJCLASSREF((Envcast )env, jStorageDeviceValidationHandler);
        if(clsp != NULL)
        {
            device_validation_list->handler = jStorageDeviceValidationHandler;
#ifndef FEATURE_STANDARD_JNI
            meth_index = clsp->first_method_index;
#endif
            device_validation_list->methp = NAT_GET_METHOD(env, clsp, meth_index, "notifyDeviceValidation", "(I)V");
            storage_device = (JNI_STORAGE_DEVICE_OBJREF)NAT_GET_OBJREF(env, jStorageDevice);

            if (storage_device != NULLVAL)
            {
                device_validation_list->deviceHandle = NAT_GET_INT(env, storage_device, deviceHandle);

                if (f_device_validation_head == NULL)
                {
                    /* 1st element in list */
                    device_validation_list->next = NULL;
                    /* Register the listener only once with appengine */
                    gEnv=env;
                    ENGAPIXtvDeviceValidationRegisterDeviceValidationHandler(NotifyJava_DeviceValidationReport);
                }
                else
                {
                    /* link into existing list */
                    device_validation_list->next = f_device_validation_head;
                }
                f_device_validation_head = device_validation_list;
            }
        }
    }
#endif/*EPGE_PLUGGABLE_DEVICE_VALIDATION_HANDLING */
}

NATEXPORT void NATCALL NATXTVDEVICEVALIDATION_natDeRegisterDeviceValidationListener(_in_ NatEnv* env, _in_ jclass thisClass, _in_ jobject jStorageDeviceValidationHandler)
{
#ifdef EPGE_PLUGGABLE_DEVICE_VALIDATION_HANDLING 
    STORAGE_DEVICE_VALIDATION_LIST_ENTRY *device_validation_info_node       = f_device_validation_head;
    STORAGE_DEVICE_VALIDATION_LIST_ENTRY *prev_device_validation_info_node  = NULL;

    /* Remove this listener from our list */
    while (device_validation_info_node != NULL)
    {
        if (device_validation_info_node->handler == jStorageDeviceValidationHandler)
        {
            if (device_validation_info_node == f_device_validation_head)
            {
                /* reset the list of the head */
                f_device_validation_head = device_validation_info_node->next;
            }
            else
            {
                /* re-link the list around this node that will be removed */
                prev_device_validation_info_node->next = device_validation_info_node->next;
            }
            PDfree(device_validation_info_node);
            break;  /* from while */
        }
        prev_device_validation_info_node = device_validation_info_node;
        device_validation_info_node = device_validation_info_node->next;
    }
    if (f_device_validation_head == NULL)
    {
        /* DeRegister the listener with appengine */
        ENGAPIXtvDeviceValidationRegisterDeviceValidationHandler(NULL);
    }
#endif /* EPGE_PLUGGABLE_DEVICE_VALIDATION_HANDLING  */
}

NATEXPORT jint NATCALL NATXTVDEVICEVALIDATION_natSetDeviceValidationHandlerCallback(_in_ NatEnv* env, _in_ jclass thisClass,
    _in_out_ jobject jValidationHandlerObj)
{
    STATUS status = ERROR;
#ifdef EPGE_PLUGGABLE_DEVICE_VALIDATION_HANDLING 
    int meth_index = 0;
    NAT_CLASSREF clsp = NULLVAL;

    if ((env == NULL) || (jValidationHandlerObj == 0))
    {
        ENGAPIXtvDeviceValidationRegisterValidationHandler(NULL);
        if(f_DeviceValidationCallbackObj != 0)
        {
            NAT_CLEAR_PERSIST_OBJECT(env, f_DeviceValidationCallbackObj);
        }
        f_DeviceValidationCallbackObj   = 0;
        f_DeviceValidationCallbackMeth  = NULLVAL;
    }
    else
    {
        clsp = NAT_GET_OBJCLASSREF(env, jValidationHandlerObj);
        if(clsp != NULL)
        {
            f_DeviceValidationCallbackObj = jValidationHandlerObj;
#ifndef FEATURE_STANDARD_JNI
            meth_index = clsp->first_method_index;
#endif
            f_DeviceValidationCallbackMeth = NAT_GET_METHOD(env, clsp, meth_index, "notifyDeviceValidation", "(I)V");
            if(f_DeviceValidationCallbackObj != (jobject)0)
            {
                f_DeviceValidationCallbackObj=NAT_SET_PERSIST_OBJECT(env, f_DeviceValidationCallbackObj);
            }
            gEnv = env;
            ENGAPIXtvDeviceValidationRegisterValidationHandler(NotifyJava_DeviceValidationEvent);
         }
    }
#endif /* EPGE_PLUGGABLE_DEVICE_VALIDATION_HANDLING  */
    return ((status == OK) ? JNI_OK : JNI_ERROR);
}

NATEXPORT jint NATCALL NATXTVDEVICEVALIDATION_natGetStorageDeviceValidationErrorCode(_in_ NatEnv* env, _out_ jobject jObjStorageErrorCode,
    _in_ jint jDeviceHandle)
{
    STATUS status = ERROR;
#ifdef EPGE_PLUGGABLE_DEVICE_VALIDATION_HANDLING 
    ULONG device_errorcode = 0;
    JNI_STORAGE_DEV_VAL_ERR_CODE error_num = NOT_IN_XTVFS_FORMAT;
    UBYTE error_count = 0;
    jintArray jTempErrorCode = 0;
    JNI_STORAGE_DEVICE_ERROR *jni_storage_error_code = NULL;
    PL_ENGINE_VALIDATION_REPORT report = {0};
    ULONG errorCode[MAX_STORAGE_DEVICE_ERROR] = {0};

    if ( (jObjStorageErrorCode == 0) || ( env == NULL) )
    {
        return JNI_ERROR;
    }

    jni_storage_error_code = (JNI_STORAGE_DEVICE_ERROR *)NAT_GET_OBJREF(env, jObjStorageErrorCode);
    if (jni_storage_error_code != NULL)
    {
        status = ENGAPIXtvDeviceValidationGetValidationReportFromDeviceHandle((OBJ_TAG)jDeviceHandle, &report);
        if (status == OK)
        {
            for (device_errorcode = DVEC_NOT_IN_XTVFS_FORMAT_MASK, error_num = NOT_IN_XTVFS_FORMAT;
                device_errorcode <= DVEC_GREENLIST_FAILURE_MASK; device_errorcode <<= 1, error_num++)
            {
                if ((report.validation_report.error_code & device_errorcode) == device_errorcode)
                {
                    errorCode[error_count] = error_num;
                    error_count++;
                }
            }/*END OF FOR*/
            jTempErrorCode = JavaIntArrayFromCLongArray(env, errorCode, error_count);
            jni_storage_error_code = (JNI_STORAGE_DEVICE_ERROR *)NAT_GET_OBJREF(env, jObjStorageErrorCode);

            NAT_SET_OBJECT(env, jni_storage_error_code, jErrorCode, "[I", jTempErrorCode);
        }
    }
#endif /* EPGE_PLUGGABLE_DEVICE_VALIDATION_HANDLING  */
    return ((status == OK) ? JNI_OK : JNI_ERROR);
}
#endif/* FEATURE_PLUGGABLE_DEVICE */
