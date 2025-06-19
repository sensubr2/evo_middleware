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
*  Task/Module Name    :  Native part of XTV device validation Module         *
*  File Name           :  natxtvdevicevalidation.h                            *
*  Author              :  Guruprasad Jois                                     *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  This module deals with Java part.It exposes         *
*                         functions to Java related to XTV device validation  *
*                      :                                                      *
*                                                                             *
******************************************************************************/
#ifdef FEATURE_PLUGGABLE_DEVICE

typedef enum _JNI_STORAGE_DEV_VAL_ERR_CODE
{
    NOT_IN_XTVFS_FORMAT = 1,
    XTV_BIT_IS_NOT_SET = 2,
    INVALID_SIZE = 3,
    INVALID_BUS_SPEED = 4,
    DISK_EXPANSION_ENTITLEMENT_BIT_NOT_SET = 5,
    WHITELIST_FAILED = 6
}JNI_STORAGE_DEV_VAL_ERR_CODE;

/*JNI structure for storage device validation report list*/
typedef struct _JNI_VALIDATION_REPORT
{
    jint    readThroughput;
    jint    writeThroughput;
    jint    validationStatus;
} JNI_VALIDATION_REPORT;

typedef struct _JNI_DEVICE_VALIDATION_REPORT
{
    jobject    device;
    jint       reportStatus;
} JNI_DEVICE_VALIDATION_REPORT;

/* Structrue for storage device validation entry */
typedef struct _STORAGE_DEVICE_VALIDATION_LIST_ENTRY
{
    jobject     handler; /* The Java listener object ID */
#ifndef FEATURE_STANDARD_JNI
    FDMethod    *methp; /* The method pointer of the Java listener */
#else
    NAT_METHOD   methp;
#endif
    JNI_VALIDATION_REPORT   validationReport; /*Validation Report - fill at the time of validation callback */
    OBJ_TAG                 deviceHandle;     /* Device Handle - fill at the time of listener registeration  */
    struct _STORAGE_DEVICE_VALIDATION_LIST_ENTRY *next;
} STORAGE_DEVICE_VALIDATION_LIST_ENTRY;

#ifndef FEATURE_STANDARD_JNI
    typedef JNI_VALIDATION_REPORT * JNI_VALIDATION_REPORT_OBJREF;
    typedef JNI_DEVICE_VALIDATION_REPORT *JNI_DEVICE_VALIDATION_REPORT_OBJREF;
#else
    typedef jobject JNI_VALIDATION_REPORT_OBJREF;
    typedef jobject JNI_DEVICE_VALIDATION_REPORT_OBJREF;
#endif

#define NATXTVDEVICEVALIDATION_natFillDeviceValidationReport                           \
        Java_com_nds_core_pluggable_device_DeviceValidationReportImpl_natFillDeviceValidationReport

#define NATXTVDEVICEVALIDATION_natRegisterDeviceValidationListener  \
        Java_com_nds_core_pluggable_device_StorageDeviceImpl_natRegisterDeviceValidationListener

#define NATXTVDEVICEVALIDATION_natDeRegisterDeviceValidationListener    \
        Java_com_nds_core_pluggable_device_StorageDeviceImpl_natDeRegisterDeviceValidationListener

#define NATXTVDEVICEVALIDATION_natSetDeviceValidationHandlerCallback                     \
        Java_com_nds_core_pluggable_device_DeviceManagerImpl_natSetDeviceValidationHandlerCallback

#define NATXTVDEVICEVALIDATION_natGetStorageDeviceValidationErrorCode              \
            Java_com_nds_core_pluggable_device_StorageDeviceValidationErrorCodeImpl_natGetStorageDeviceValidationErrorCode

#define NATXTVDEVICEVALIDATION_natFillValidationReport          \
            Java_com_nds_core_pluggable_device_StorageDeviceImpl_natFillValidationReport

#endif /* FEATURE_PLUGGABLE_DEVICE */
