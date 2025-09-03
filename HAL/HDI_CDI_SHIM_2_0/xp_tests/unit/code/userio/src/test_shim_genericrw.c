/*****************************************************************************
 *  Copyright (c) 2017  : Cisco Ltd
 *
 *  P R O P R I E T A R Y    &    C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in Cisco Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  DBS
 *  Task/Module Name    :  GenericRW device Unit Testcase
 *  File Name           :  test_shim_genericrw.c
 *  Author              :  Uvaraja Pandian
 *  Originated          :
 *
 *  Description         :  Implementation of GenericRW (RF) Device support
 *
 ******************************************************************************
 *  Modification History  (Ref. CVS for Modification History)
 *  ---------------------------------------------------------------------------
 *  $Revision:   1.0  $$Author:                             $$Date:  21-02-2017   $
 *******************************************************************************/

/* STD library support */
#include <stdio.h>
#include <stdarg.h>
#include <unistd.h>
#include <errno.h>
#include <fcntl.h>
#include <stdlib.h>
#include <stropts.h>
#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include <poll.h>
#include <time.h>

/* CDI Headers */
#include <common.h>
#include <userinput.h>
#include <rf4cecommon.h>
#include <rf4cecontrol.h>
#include <rf4cegenericrw.h>


/* HDI Headers */
#include "ucos.h"
#include "type.h"
#include "hditype.h"
#include "hdivideo.h"
#include "hdicore.h"
#include "hdievent.h"
#include "swconfig.h"
#include "drvinit.h"
#include "drvvideoout.h"

/* SHIM Headers */
#include "shim_proc_hndlr.h"
#include "shim_usrio_priv.h"
#include "hdishim_common.h"
#include "shim_debug.h"
#include "hdishim_rf4ce.h"
#include "shim_genericrw.h"
#include "hdishim_genericrw.h"


/* Novaprova framework headers */
#include "np.h"
#include "np_mock_framework.h"
#include "mock_ucos_opt.h"

extern SHIM_RF_GENERICRW grw_device;

static HDI_STATUS NPM_SHIM_RF_GenericRW_WriteFifo(char buf[])
{
    NPF_STATUS  npf_status = NPF_STATUS_NOT_OK;
    HDI_STATUS return_value = OK;

   if (NPF_STATUS_OK != (npf_status = NPF_API_getReturnValue(
                                                    "SHIM_RF_GenericRW_WriteFifo",
                                                    &return_value,
                                                    sizeof(return_value))))
    {
        NPF_ERROR_PRINT(("ERROR NPF_API_getReturnValue() failed with npf_status: %d",
            npf_status));
    }
    return return_value;
}

static int32_t NPM_close(int32_t fd)
{
    NPF_STATUS  npf_status = NPF_STATUS_NOT_OK;
    int32_t return_value = -1;

   if (NPF_STATUS_OK != (npf_status = NPF_API_getReturnValue(
                                                    "USERIO_Close",
                                                    &return_value,
                                                    sizeof(return_value))))
    {
        NPF_ERROR_PRINT(("ERROR NPF_API_getReturnValue() failed with npf_status: %d",
            npf_status));
    }
    return return_value;
}

static int32_t NPM_USERIO_write(int32_t fd, void *buf, int32_t size)
{
    NPF_STATUS  npf_status = NPF_STATUS_NOT_OK;
    int32_t return_value = -1;

   if (NPF_STATUS_OK != (npf_status = NPF_API_getReturnValue(
                                                    "USERIO_write",
                                                    &return_value,
                                                    sizeof(return_value))))
    {
        NPF_ERROR_PRINT(("ERROR NPF_API_getReturnValue() failed with npf_status: %d",
            npf_status));
    }
    return return_value;
}

static HDI_STATUS NPM_OSAddTask(ULONG event, void *payload, USHORT payload_size)
{
    NPF_STATUS  npf_status = NPF_STATUS_NOT_OK;
    OS_STATUS os_status = NOT_OK;

   if (NPF_STATUS_OK != (npf_status = NPF_API_getReturnValue(
                                                    "OSAddTask",
                                                    &os_status,
                                                    sizeof(OS_STATUS))))
    {
        NPF_ERROR_PRINT(("ERROR NPF_API_getReturnValue() failed with npf_status: %d", npf_status));
    }

    return os_status;
}

static HDI_STATUS NPM_CoreRF4CEGenericRWData(HDISHIM_RF4CE_GENERICRW_DATA *rf4ce_genrw_data)
{
    NPF_STATUS  npf_status = NPF_STATUS_NOT_OK;
    HDI_STATUS return_value = NOT_OK;

   if (NPF_STATUS_OK != (npf_status = NPF_API_getReturnValue(
                                                    "CoreRF4CEGenericRWData",
                                                    &return_value,
                                                    sizeof(return_value))))
    {
        NPF_ERROR_PRINT(("ERROR NPF_API_getReturnValue() failed with npf_status: %d", npf_status));
    }

    return return_value;
}

static HDI_STATUS NPM_OSQPostToCore(ULONG event, void *payload, USHORT payload_size)
{
    NPF_STATUS  npf_status = NPF_STATUS_NOT_OK;
    USHORT os_status = NOT_OK;

   if (NPF_STATUS_OK != (npf_status = NPF_API_getReturnValue(
                                                    "OSQPostToCore",
                                                    &os_status,
                                                    sizeof(USHORT))))
    {
        NPF_ERROR_PRINT(("ERROR NPF_API_getReturnValue() failed with npf_status: %d", npf_status));
    }

    return os_status;
}

static void test_SHIM_RF_GenericRW_CloseDevice_CheckDeviceNotAvailable(void)
{
    HDI_STATUS status = OK;
    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;

    grw_device.fd = -1;

    /* Clean up any previous mock behaviours */
    npf_status = NPF_API_cleanUp();
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    /* 2. Assiciate runtime mocks */
    np_mock_by_name("SHIM_RF_GenericRW_WriteFifo", &NPM_SHIM_RF_GenericRW_WriteFifo);

    status = OK;
    npf_status = NPF_API_returnAlways(
                        "SHIM_RF_GenericRW_WriteFifo",
                        &status,
                        sizeof(HDI_STATUS));
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    status = SHIM_RF_GenericRW_CloseDevice ();

    np_unmock_by_name("SHIM_RF_GenericRW_WriteFifo");

    NPF_ERROR_PRINT(("SHIM_TEST: close = 0x%X\n", status));

    NP_ASSERT_EQUAL(status, NOT_OK);
}

static void test_SHIM_RF_GenericRW_CloseDevice_CheckDeviceAvailable_driverSuccess(void)
{
    HDI_STATUS status = OK;
    NPF_STATUS          npf_status = NPF_STATUS_NOT_OK;
    int ioctl_status = -1;

    grw_device.fd = 10;

    /* Clean up any previous mock behaviours */
    npf_status = NPF_API_cleanUp();
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    /* 2. Assiciate runtime mocks */
    np_mock_by_name("SHIM_RF_GenericRW_WriteFifo", &NPM_SHIM_RF_GenericRW_WriteFifo);
    np_mock_by_name("USERIO_Close", &NPM_close);

    status = OK;
    npf_status = NPF_API_returnAlways(
                        "SHIM_RF_GenericRW_WriteFifo",
                        &status,
                        sizeof(HDI_STATUS));
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    ioctl_status = 0;
    npf_status = NPF_API_returnAlways(
                        "USERIO_Close",
                        &ioctl_status,
                        sizeof(int32_t));
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    status = SHIM_RF_GenericRW_CloseDevice ();

    np_unmock_by_name("SHIM_RF_GenericRW_WriteFifo");
    np_unmock_by_name("USERIO_Close");

    NPF_ERROR_PRINT(("SHIM_TEST: close = 0x%X\n", status));

    NP_ASSERT_EQUAL(status, OK);
}

static void test_SHIM_RF_GenericRW_CloseDevice_CheckDeviceAvailable_driverFailed(void)
{
    HDI_STATUS status = OK;
    NPF_STATUS          npf_status = NPF_STATUS_NOT_OK;
    int ioctl_status = 0;

    grw_device.fd = 10;

    /* Clean up any previous mock behaviours */
    npf_status = NPF_API_cleanUp();
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    /* 2. Assiciate runtime mocks */
    np_mock_by_name("SHIM_RF_GenericRW_WriteFifo", &NPM_SHIM_RF_GenericRW_WriteFifo);
    np_mock_by_name("USERIO_Close", &NPM_close);

    status = OK;
    npf_status = NPF_API_returnAlways(
                        "SHIM_RF_GenericRW_WriteFifo",
                        &status,
                        sizeof(HDI_STATUS));
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    ioctl_status = -1;
    npf_status = NPF_API_returnAlways(
                        "USERIO_Close",
                        &ioctl_status,
                        sizeof(int32_t));
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    status = SHIM_RF_GenericRW_CloseDevice ();


    np_unmock_by_name("SHIM_RF_GenericRW_WriteFifo");
    np_unmock_by_name("USERIO_Close");

    NPF_ERROR_PRINT(("SHIM_TEST: close = 0x%X\n", status));

    NP_ASSERT_EQUAL(status, NOT_OK);
}


static void test_SHIM_RF_GenericRW_OpenDevice_CheckDeviceAvailable(void)
{
    HDI_STATUS status = OK;

    grw_device.fd = 10;

    status = SHIM_RF_GenericRW_OpenDevice ();

    NPF_ERROR_PRINT(("SHIM_TEST: Open = 0x%X\n", status));

    NP_ASSERT_EQUAL(status, NOT_OK);
}

static void test_SHIM_RF_GenericRW_WriteDevice_DeviceNotAvailable(void)
{
    HDI_STATUS status = OK;
    HDISHIM_RF4CE_GENERICRW_DATA write_data;

    grw_device.fd = -1;

    status = HDISHIM_RF_GenericRWWriteData (&write_data);

    NPF_ERROR_PRINT(("SHIM_TEST: close = 0x%X\n", status));

    NP_ASSERT_EQUAL(status, NOT_OK);
}

static void test_SHIM_RF_GenericRW_WriteDevice_DeviceAvailable_Param_NULL(void)
{
    HDI_STATUS status = OK;
    HDISHIM_RF4CE_GENERICRW_DATA write_data;

    grw_device.fd = 10;

    status = HDISHIM_RF_GenericRWWriteData (NULL);

    NPF_ERROR_PRINT(("SHIM_TEST: close = 0x%X\n", status));

    NP_ASSERT_EQUAL(status, NOT_OK);
}

static void test_SHIM_RF_GenericRW_WriteDevice_DeviceAvailable_Param_Invalid(void)
{
    HDI_STATUS status = OK;
    HDISHIM_RF4CE_GENERICRW_DATA write_data;

    grw_device.fd = 10;
    write_data.feature = HDISHIM_RF4CE_GENERICRW_SUPPORTED_FEATURE_NORMAL_TRANSFER;

    status = HDISHIM_RF_GenericRWWriteData (&write_data);

    NPF_ERROR_PRINT(("SHIM_TEST: close = 0x%X\n", status));

    NP_ASSERT_EQUAL(status, NOT_OK);
}

static void test_SHIM_RF_GenericRW_WriteDevice_DeviceAvailable_Param_valid(void)
{
    HDI_STATUS status = OK;
    NPF_STATUS          npf_status = NPF_STATUS_NOT_OK;
    int32_t write_status = OK;
    HDISHIM_RF4CE_GENERICRW_DATA write_data;

    grw_device.fd = 1;
    grw_device.capability.capabilityVersion = RF4CE_GENERIC_RW_CAP_V0;
    grw_device.capability.caps.capV0.features = 1;

    write_data.feature = HDISHIM_RF4CE_GENERICRW_SUPPORTED_FEATURE_EXTENDED_TRANSFER;

    /* Clean up any previous mock behaviours */
    npf_status = NPF_API_cleanUp();
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    /* 2. Assiciate runtime mocks */
    np_mock_by_name("USERIO_write", &NPM_USERIO_write);

    write_status = 10;
    npf_status = NPF_API_returnAlways(
                        "USERIO_write",
                        &write_status,
                        sizeof(int32_t));
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    status = HDISHIM_RF_GenericRWWriteData (&write_data);

    np_unmock_by_name("USERIO_write");

    NPF_ERROR_PRINT(("SHIM_TEST: close = 0x%X\n", status));

    NP_ASSERT_EQUAL(status, OK);
}

static void test_SHIM_RF_GenericRWReadData_InvalidInput(void)
{
    HDI_STATUS status = OK;
    NPF_STATUS          npf_status = NPF_STATUS_NOT_OK;


    /* Clean up any previous mock behaviours */
    npf_status = NPF_API_cleanUp();
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    /* 2. Assiciate runtime mocks */
    status = SHIM_RF_GenericRWReadData (NULL);

    NP_ASSERT_EQUAL(status, NOT_OK);
}

static void test_SHIM_RF_GenericRWReadData_CoreFailed(void)
{
    HDI_STATUS status = NOT_OK;
    HDI_STATUS core_status = NOT_OK;
    NPF_STATUS          npf_status = NPF_STATUS_NOT_OK;

    HDISHIM_RF4CE_GENERICRW_DATA read_data;

    /* Clean up any previous mock behaviours */
    npf_status = NPF_API_cleanUp();
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    npf_status = NPF_API_returnAlways(
                        "CoreRF4CEGenericRWData",
                        &core_status,
                        sizeof(HDI_STATUS));

    /* 2. Assiciate runtime mocks */
    np_mock_by_name("CoreRF4CEGenericRWData", &NPM_CoreRF4CEGenericRWData);
    status = SHIM_RF_GenericRWReadData(&read_data);

    np_unmock_by_name("CoreRF4CEGenericRWData");

    NP_ASSERT_EQUAL(status, NOT_OK);
}


static void test_SHIM_RF_GenericRWReadData_OSFailed(void)
{
    HDI_STATUS status = OK;
    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    HDI_STATUS core_status = OK;
    USHORT os_status = NOT_OK;
    HDISHIM_RF4CE_GENERICRW_DATA read_data;

    /* Clean up any previous mock behaviours */
    npf_status = NPF_API_cleanUp();
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    npf_status = NPF_API_returnAlways(
                        "CoreRF4CEGenericRWData",
                        &core_status,
                        sizeof(HDI_STATUS));

    npf_status = NPF_API_returnAlways(
                        "OSQPostToCore",
                        &os_status,
                        sizeof(USHORT));

    /* 2. Assiciate runtime mocks */
    np_mock_by_name("CoreRF4CEGenericRWData", &NPM_CoreRF4CEGenericRWData);
    np_mock_by_name("OSQPostToCore", &NPM_OSQPostToCore);

    status = SHIM_RF_GenericRWReadData(&read_data);

    np_unmock_by_name("CoreRF4CEGenericRWData");
    np_unmock_by_name("OSQPostToCore");

    NP_ASSERT_EQUAL(status, NOT_OK);
}

static void test_SHIM_RF_GenericRWReadData_Success(void)
{
    HDI_STATUS status = OK;
    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    HDI_STATUS core_status = OK;
    USHORT os_status = OK;
    HDISHIM_RF4CE_GENERICRW_DATA read_data;

    /* Clean up any previous mock behaviours */
    npf_status = NPF_API_cleanUp();
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    npf_status = NPF_API_returnAlways(
                        "CoreRF4CEGenericRWData",
                        &core_status,
                        sizeof(HDI_STATUS));

    npf_status = NPF_API_returnAlways(
                        "OSQPostToCore",
                        &os_status,
                        sizeof(USHORT));

    /* 2. Assiciate runtime mocks */
    np_mock_by_name("CoreRF4CEGenericRWData", &NPM_CoreRF4CEGenericRWData);
    np_mock_by_name("OSQPostToCore", &NPM_OSQPostToCore);

    status = SHIM_RF_GenericRWReadData(&read_data);

    np_unmock_by_name("CoreRF4CEGenericRWData");
    np_unmock_by_name("OSQPostToCore");

    NP_ASSERT_EQUAL(status, OK);
}

static void test_HDISHIM_RF_GenericRW_GetCapability_InvalidInput(void)
{
    HDI_STATUS status = OK;
    NPF_STATUS          npf_status = NPF_STATUS_NOT_OK;

    /* Clean up any previous mock behaviours */
    npf_status = NPF_API_cleanUp();
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    /* 2. Assiciate runtime mocks */
    status = HDISHIM_RF_GenericRW_GetCapability (NULL);

    NP_ASSERT_EQUAL(status, NOT_OK);
}

static void test_HDISHIM_RF_GenericRW_GetCapability_DeviceNotOpened(void)
{
    HDI_STATUS status = OK;
    NPF_STATUS          npf_status = NPF_STATUS_NOT_OK;

    grw_device.fd = -1;

    /* Clean up any previous mock behaviours */
    npf_status = NPF_API_cleanUp();
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    /* 2. Assiciate runtime mocks */
    status = HDISHIM_RF_GenericRW_GetCapability (NULL);

    NP_ASSERT_EQUAL(status, NOT_OK);
}


static void test_HDISHIM_RF_GenericRW_GetCapability_FeatureNormal(void)
{
    HDI_STATUS status = OK;
    NPF_STATUS          npf_status = NPF_STATUS_NOT_OK;
    HDISHIM_RF4CE_GENERICRW_SUPPORTED_FEATURE transfer_support = HDISHIM_RF4CE_GENERICRW_SUPPORTED_FEATURE_LAST;

    grw_device.fd = 1;
    grw_device.capability.capabilityVersion = RF4CE_GENERIC_RW_CAP_V0;
    grw_device.capability.caps.capV0.features = HDISHIM_RF4CE_GENERICRW_SUPPORTED_FEATURE_NORMAL_TRANSFER;

    /* Clean up any previous mock behaviours */
    npf_status = NPF_API_cleanUp();
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    /* 2. Assiciate runtime mocks */
    status = HDISHIM_RF_GenericRW_GetCapability (&transfer_support);
    NP_ASSERT_EQUAL(transfer_support, HDISHIM_RF4CE_GENERICRW_SUPPORTED_FEATURE_NORMAL_TRANSFER);

    NP_ASSERT_EQUAL(status, OK);
}

static void test_HDISHIM_RF_GenericRW_GetCapability_FeatureExtended(void)
{
    HDI_STATUS status = OK;
    NPF_STATUS          npf_status = NPF_STATUS_NOT_OK;
    HDISHIM_RF4CE_GENERICRW_SUPPORTED_FEATURE transfer_support = HDISHIM_RF4CE_GENERICRW_SUPPORTED_FEATURE_LAST;

    /* Clean up any previous mock behaviours */
    npf_status = NPF_API_cleanUp();
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    grw_device.fd = 1;
    grw_device.capability.capabilityVersion = RF4CE_GENERIC_RW_CAP_V0;
    grw_device.capability.caps.capV0.features = HDISHIM_RF4CE_GENERICRW_SUPPORTED_FEATURE_EXTENDED_TRANSFER;

    /* 2. Assiciate runtime mocks */
    status = HDISHIM_RF_GenericRW_GetCapability (&transfer_support);
    NP_ASSERT_EQUAL(transfer_support, HDISHIM_RF4CE_GENERICRW_SUPPORTED_FEATURE_EXTENDED_TRANSFER);

    NP_ASSERT_EQUAL(status, OK);
}

static void test_HDISHIM_RF_GenericRW_GetCapability_CapVersionNotSupported(void)
{
    HDI_STATUS status = OK;
    NPF_STATUS          npf_status = NPF_STATUS_NOT_OK;
    HDISHIM_RF4CE_GENERICRW_SUPPORTED_FEATURE transfer_support = HDISHIM_RF4CE_GENERICRW_SUPPORTED_FEATURE_LAST;

    /* Clean up any previous mock behaviours */
    npf_status = NPF_API_cleanUp();
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    grw_device.fd = 1;
    grw_device.capability.capabilityVersion = 0;

    /* 2. Assiciate runtime mocks */
    status = HDISHIM_RF_GenericRW_GetCapability (&transfer_support);

    NP_ASSERT_EQUAL(status, NOT_OK);
}

static void test_SHIM_RF_GenericRW_CreateTask_PriorityError(void)
{
    HDI_STATUS status = OK;
    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    OS_STATUS os_status = OS_FAILURE;
    uint32_t task_priority = 178;

    /* Clean up any previous mock behaviours */
    npf_status = NPF_API_cleanUp();
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    os_status = OS_PRIO_EXIST;
    npf_status = NPF_API_returnAlways(
                        "OSAddTask",
                        &os_status,
                        sizeof(OS_STATUS));

    /* 2. Assiciate runtime mocks */

    np_mock_by_name("OSAddTask", &NPM_OSAddTask);
    status = SHIM_RF_GenericRW_CreateTask (task_priority, 2 * 1024, NULL);
    np_unmock_by_name("OSAddTask");

    NP_ASSERT_EQUAL(status, NOT_OK);
}

static void test_SHIM_RF_GenericRW_CreateTask_AddTaskFailed(void)
{
    HDI_STATUS status = OK;
    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    OS_STATUS os_status = OS_FAILURE;
    uint32_t task_priority = 178;

    /* Clean up any previous mock behaviours */
    npf_status = NPF_API_cleanUp();
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    os_status = OS_FAILURE;
    npf_status = NPF_API_returnAlways(
                        "OSAddTask",
                        &os_status,
                        sizeof(OS_STATUS));

    /* 2. Assiciate runtime mocks */

    np_mock_by_name("OSAddTask", &NPM_OSAddTask);
    status = SHIM_RF_GenericRW_CreateTask (task_priority, 2 * 1024, NULL);
    np_unmock_by_name("OSAddTask");

    NP_ASSERT_EQUAL(status, NOT_OK);
}

static void test_SHIM_RF_GenericRW_CreateTask_Success(void)
{
    HDI_STATUS status = OK;
    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    OS_STATUS os_status = OS_FAILURE;
    uint32_t task_priority = 178;

    /* Clean up any previous mock behaviours */
    npf_status = NPF_API_cleanUp();
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    os_status = OS_NO_ERR;
    npf_status = NPF_API_returnAlways(
                        "OSAddTask",
                        &os_status,
                        sizeof(OS_STATUS));

    /* 2. Assiciate runtime mocks */

    np_mock_by_name("OSAddTask", &NPM_OSAddTask);
    status = SHIM_RF_GenericRW_CreateTask (task_priority, 2 * 1024, NULL);
    np_unmock_by_name("OSAddTask");

    NP_ASSERT_EQUAL(status, OK);
}


