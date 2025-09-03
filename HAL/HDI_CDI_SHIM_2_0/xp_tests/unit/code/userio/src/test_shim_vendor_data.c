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
#include "shim_vendor_data.h"

/* Novaprova framework headers */
#include "np.h"
#include "np_mock_framework.h"

extern SHIM_RF_GENERICRW grw_device;

static void test_HDISHIM_ParseGenericRWData_ParamError_SrcData(void)
{
    HDI_STATUS status = OK;
    NPF_STATUS          npf_status = NPF_STATUS_NOT_OK;
    HDISHIM_RF4CE_GENERICRW_DATA *src_data = NULL;
    uint8_t *address = NULL;
    uint32_t length = -1;
    HDISHIM_VENDOR_SPECIFIC_GENERICRW_DATA parsed_data;

    /* Clean up any previous mock behaviours */
    npf_status = NPF_API_cleanUp();
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    /* 2. Assiciate runtime mocks */

    /* 3. Function under test */
    status = HDISHIM_ParseGenericRWData(src_data, &address, &length, &parsed_data);

    NPF_DEBUG_PRINT(("HDISHIM_ParseGenericRWData = 0x%X\n", status));

    NP_ASSERT_EQUAL(status, NOT_OK);
}

static void test_HDISHIM_ParseGenericRWData_ParamError_Addr(void)
{
    HDI_STATUS status = OK;
    NPF_STATUS          npf_status = NPF_STATUS_NOT_OK;
    HDISHIM_RF4CE_GENERICRW_DATA src_data;
    uint8_t **address = NULL;
    uint32_t length;
    HDISHIM_VENDOR_SPECIFIC_GENERICRW_DATA parsed_data;

    /* Clean up any previous mock behaviours */
    npf_status = NPF_API_cleanUp();
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    /* 2. Assiciate runtime mocks */

    /* 3. Function under test */
    status = HDISHIM_ParseGenericRWData(&src_data, address, &length, &parsed_data);

    NPF_DEBUG_PRINT(("HDISHIM_ParseGenericRWData = 0x%X\n", status));

    NP_ASSERT_EQUAL(status, NOT_OK);
}

static void test_HDISHIM_ParseGenericRWData_ParamError_Length(void)
{
    HDI_STATUS status = OK;
    NPF_STATUS          npf_status = NPF_STATUS_NOT_OK;
    HDISHIM_RF4CE_GENERICRW_DATA src_data;
    uint8_t *address;
    uint32_t *length = NULL;
    HDISHIM_VENDOR_SPECIFIC_GENERICRW_DATA parsed_data ;

    /* Clean up any previous mock behaviours */
    npf_status = NPF_API_cleanUp();
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    /* 2. Assiciate runtime mocks */

    /* 3. Function under test */
    status = HDISHIM_ParseGenericRWData(&src_data, &address, length, &parsed_data);

    NPF_DEBUG_PRINT(("HDISHIM_ParseGenericRWData = 0x%X\n", status));

    NP_ASSERT_EQUAL(status, NOT_OK);
}

static void test_HDISHIM_ParseGenericRWData_ParamError_parsedData(void)
{
    HDI_STATUS status = OK;
    NPF_STATUS          npf_status = NPF_STATUS_NOT_OK;
    HDISHIM_RF4CE_GENERICRW_DATA src_data;
    uint8_t *address;
    uint32_t length;
    HDISHIM_VENDOR_SPECIFIC_GENERICRW_DATA *parsed_data = NULL;

    /* Clean up any previous mock behaviours */
    npf_status = NPF_API_cleanUp();
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    /* 2. Assiciate runtime mocks */

    /* 3. Function under test */
    status = HDISHIM_ParseGenericRWData(&src_data, &address, &length, parsed_data);

    NPF_DEBUG_PRINT(("HDISHIM_ParseGenericRWData = 0x%X\n", status));

    NP_ASSERT_EQUAL(status, NOT_OK);
}

static void test_HDISHIM_ParseGenericRWData_InvalidFeature(void)
{
    HDI_STATUS status = OK;
    NPF_STATUS          npf_status = NPF_STATUS_NOT_OK;
    HDISHIM_RF4CE_GENERICRW_DATA src_data;
    uint8_t *address;
    uint32_t length;
    HDISHIM_VENDOR_SPECIFIC_GENERICRW_DATA *parsed_data = NULL;
    UBYTE remote_addr[8] = { 0x0, 0x15, 0x5F, 0x0, 0x3C, 0x8, 0xB7, 0x17 };
    UBYTE remote_packet[] = { 0xD, 0x0, 0x0, 0x0, 0xC, 0x0, 0x0, 0x0, 0x1, 0xEF, 0x10, 0x6, 0x4, 0xAF, 0x36, 0x41, 0x80, 0x3E, 0x90, 0x3 };

    /* Clean up any previous mock behaviours */
    npf_status = NPF_API_cleanUp();
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    /* 2. Assiciate runtime mocks */
    src_data.feature = HDISHIM_RF4CE_GENERICRW_SUPPORTED_FEATURE_NORMAL_TRANSFER;

    /* 3. Function under test */
    status = HDISHIM_ParseGenericRWData(&src_data, &address, &length, parsed_data);

    NPF_DEBUG_PRINT(("HDISHIM_ParseGenericRWData = 0x%X\n", status));

    NP_ASSERT_EQUAL(status, NOT_OK);
}

static void test_HDISHIM_ParseGenericRWData_InvalidVendorType(void)
{
    HDI_STATUS status = OK;
    NPF_STATUS          npf_status = NPF_STATUS_NOT_OK;
    HDISHIM_RF4CE_GENERICRW_DATA src_data;
    uint8_t *address;
    uint32_t length;
    HDISHIM_VENDOR_SPECIFIC_GENERICRW_DATA *parsed_data = NULL;
    UBYTE remote_addr[8] = { 0x0, 0x15, 0x5F, 0x0, 0x3C, 0x8, 0xB7, 0x17 };
    UBYTE remote_packet[] = { 0xA, 0x0, 0x0, 0x0, 0xC, 0x0, 0x0, 0x0, 0x1, 0xEF, 0x10, 0x6, 0x4, 0xAF, 0x36, 0x41, 0x80, 0x3E, 0x90, 0x3 };

    /* Clean up any previous mock behaviours */
    npf_status = NPF_API_cleanUp();
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    /* 2. Assiciate runtime mocks */
    src_data.feature = HDISHIM_RF4CE_GENERICRW_SUPPORTED_FEATURE_EXTENDED_TRANSFER;
    memcpy(src_data.data.rf4ce_data_ex.address, remote_addr, sizeof(remote_addr));
    src_data.data.rf4ce_data_ex.length = sizeof(remote_packet);
    memcpy(src_data.data.rf4ce_data_ex.payload, remote_packet, sizeof(remote_packet));

    /* 3. Function under test */
    status = HDISHIM_ParseGenericRWData(&src_data, &address, &length, parsed_data);

    NPF_DEBUG_PRINT(("HDISHIM_ParseGenericRWData = 0x%X\n", status));

    NP_ASSERT_EQUAL(status, NOT_OK);
}

static void test_HDISHIM_ParseGenericRWData_InvalidPayloadLength(void)
{
    HDI_STATUS status = OK;
    NPF_STATUS          npf_status = NPF_STATUS_NOT_OK;
    HDISHIM_RF4CE_GENERICRW_DATA src_data;
    uint8_t *address;
    uint32_t length;
    HDISHIM_VENDOR_SPECIFIC_GENERICRW_DATA *parsed_data = NULL;
    UBYTE remote_addr[8] = { 0x0, 0x15, 0x5F, 0x0, 0x3C, 0x8, 0xB7, 0x17 };
    UBYTE remote_packet[] = { 0xA, 0x0, 0x0, 0x0, 0xC, 0x0, 0x0, 0x0, 0x1, 0xEF, 0x10, 0x6, 0x4, 0xAF, 0x36, 0x41, 0x80, 0x3E, 0x90, 0x3 };

    /* Clean up any previous mock behaviours */
    npf_status = NPF_API_cleanUp();
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    /* 2. Assiciate runtime mocks */
    src_data.feature = HDISHIM_RF4CE_GENERICRW_SUPPORTED_FEATURE_EXTENDED_TRANSFER;
    memcpy(src_data.data.rf4ce_data_ex.address, remote_addr, sizeof(remote_addr));
    src_data.data.rf4ce_data_ex.length = 0;
    memcpy(src_data.data.rf4ce_data_ex.payload, remote_packet, sizeof(remote_packet));

    /* 3. Function under test */
    status = HDISHIM_ParseGenericRWData(&src_data, &address, &length, parsed_data);

    NPF_DEBUG_PRINT(("HDISHIM_ParseGenericRWData = 0x%X\n", status));

    NP_ASSERT_EQUAL(status, NOT_OK);
}

static void test_HDISHIM_ParseGenericRWData_ValidPayloadLength_StartPacket(void)
{
    HDI_STATUS status = OK;
    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    HDISHIM_RF4CE_GENERICRW_DATA src_data;
    uint8_t *address;
    uint32_t length;
    HDISHIM_VENDOR_SPECIFIC_GENERICRW_DATA parsed_data;
    UBYTE remote_addr[8] = { 0x0, 0x15, 0x5F, 0x0, 0x3C, 0x8, 0xB7, 0x17 };
    UBYTE remote_packet[] = { 0xD, 0x0, 0x0, 0x0, 0xC, 0x0, 0x0, 0x0, 0x1, 0xEF, 0x10, 0x6, 0x4, 0xAF, 0x36, 0x41, 0x80, 0x3E, 0x90, 0x3 };
    int32_t compare_result = -1;

    /* Clean up any previous mock behaviours */
    npf_status = NPF_API_cleanUp();
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    /* 2. Assiciate runtime mocks */
    src_data.feature = HDISHIM_RF4CE_GENERICRW_SUPPORTED_FEATURE_EXTENDED_TRANSFER;
    memcpy(src_data.data.rf4ce_data_ex.address, remote_addr, sizeof(remote_addr));
    src_data.data.rf4ce_data_ex.length = sizeof(remote_packet);
    memcpy(src_data.data.rf4ce_data_ex.payload, remote_packet, sizeof(remote_packet));

    /* 3. Function under test */
    status = HDISHIM_ParseGenericRWData(&src_data, &address, &length, &parsed_data);

    NPF_DEBUG_PRINT(("HDISHIM_ParseGenericRWData = 0x%X\n", status));

    /* validation */
    NP_ASSERT_EQUAL(length, sizeof(remote_packet));

    compare_result = memcmp(remote_addr, address, sizeof(remote_addr));

    if(compare_result == 0)
    {
        NP_ASSERT_EQUAL(status, OK);

        NP_ASSERT_EQUAL(parsed_data.vendor_data_type, 0xD);
        NP_ASSERT_EQUAL(parsed_data.vendor_data.rx_data.tag, 0xD);
        NP_ASSERT_EQUAL(parsed_data.vendor_data.rx_data.length, 0xC);
        NP_ASSERT_EQUAL(parsed_data.vendor_data.rx_data.profileID, 0x1);
        NP_ASSERT_EQUAL(parsed_data.vendor_data.rx_data.vendorID, 0x10EF);
        NP_ASSERT_EQUAL(parsed_data.vendor_data.rx_data.isRxFlagBroadcast, FALSE);
        NP_ASSERT_EQUAL(parsed_data.vendor_data.rx_data.isRxFlagSecured, TRUE);
        NP_ASSERT_EQUAL(parsed_data.vendor_data.rx_data.isRxFlagVendorSpecific, TRUE);
        compare_result = memcmp(parsed_data.vendor_data.rx_data.payload, &remote_packet[12], parsed_data.vendor_data.rx_data.length - 4);
    }
    NP_ASSERT_EQUAL(compare_result, 0);
}

static void test_HDISHIM_ParseGenericRWData_ValidPayloadLength_DataPacket(void)
{
    HDI_STATUS status = OK;
    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    HDISHIM_RF4CE_GENERICRW_DATA src_data;
    uint8_t *address;
    uint32_t length;
    HDISHIM_VENDOR_SPECIFIC_GENERICRW_DATA parsed_data;
    UBYTE remote_addr[8] = { 0x0, 0x15, 0x5F, 0x0, 0x3C, 0x8, 0xB7, 0x17 };
    int32_t compare_result = -1;
    UBYTE remote_packet[] = { 0xD, 0x0, 0x0, 0x0, 0x61, 0x0, 0x0, 0x0, 0x1, 0xEF, 0x10, 0x6, 0x0, 0xB1, 0x36, 0x44, 0xA8, 0x0, 0x0, 0x0, 0x0, 0xFF, 0xFF, 0xFF, 0xC, 0x88, 0x0, 0x88, 0x0, 0x8, 0x8, 0x8, 0x8, 0x8, 0x8, 0x8, 0x8, 0x80, 0x0, 0x8, 0x0, 0x8, 0x80, 0x0, 0x0, 0x10, 0x10, 0x1, 0x22, 0x20, 0x11, 0x31, 0x91, 0x23, 0x31, 0x33, 0x70, 0x1, 0x20, 0x83, 0x52, 0x44, 0x3, 0x40, 0x98, 0x33, 0x13, 0x33, 0x73, 0x32, 0x32, 0x41, 0x33, 0x11, 0x62, 0x10, 0x25, 0x30, 0x34, 0x94, 0x4, 0x0, 0x39, 0x11, 0x43, 0xA3, 0x4A, 0x13, 0x17, 0x14, 0x28, 0x3, 0x12, 0x35, 0x49, 0x81, 0x21, 0x13, 0x4C, 0x4, 0x1, 0x33, 0x32, 0x36, 0x11 };

    /* Clean up any previous mock behaviours */
    npf_status = NPF_API_cleanUp();
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    /* 2. Assiciate runtime mocks */
    src_data.feature = HDISHIM_RF4CE_GENERICRW_SUPPORTED_FEATURE_EXTENDED_TRANSFER;
    memcpy(src_data.data.rf4ce_data_ex.address, remote_addr, sizeof(remote_addr));
    src_data.data.rf4ce_data_ex.length = sizeof(remote_packet);
    memcpy(src_data.data.rf4ce_data_ex.payload, remote_packet, sizeof(remote_packet));

    /* 3. Function under test */
    status = HDISHIM_ParseGenericRWData(&src_data, &address, &length, &parsed_data);

    NPF_DEBUG_PRINT(("HDISHIM_ParseGenericRWData = 0x%X\n", status));

    /* validation */
    NP_ASSERT_EQUAL(length, sizeof(remote_packet));

    compare_result = memcmp(remote_addr, address, sizeof(remote_addr));

    if(compare_result == 0)
    {
        NP_ASSERT_EQUAL(status, OK);

        NP_ASSERT_EQUAL(parsed_data.vendor_data_type, 0xD);
        NP_ASSERT_EQUAL(parsed_data.vendor_data.rx_data.tag, 0xD);
        NP_ASSERT_EQUAL(parsed_data.vendor_data.rx_data.length, 0x61);
        NP_ASSERT_EQUAL(parsed_data.vendor_data.rx_data.profileID, 0x1);
        NP_ASSERT_EQUAL(parsed_data.vendor_data.rx_data.vendorID, 0x10EF);
        NP_ASSERT_EQUAL(parsed_data.vendor_data.rx_data.isRxFlagBroadcast, FALSE);
        NP_ASSERT_EQUAL(parsed_data.vendor_data.rx_data.isRxFlagSecured, TRUE);
        NP_ASSERT_EQUAL(parsed_data.vendor_data.rx_data.isRxFlagVendorSpecific, TRUE);
        compare_result = memcmp(parsed_data.vendor_data.rx_data.payload, &remote_packet[12], parsed_data.vendor_data.rx_data.length - 4);
    }

    NP_ASSERT_EQUAL(compare_result, 0);
}

static void test_HDISHIM_ParseGenericRWData_ValidPayloadLength_StopPacket(void)
{
    HDI_STATUS status = OK;
    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    HDISHIM_RF4CE_GENERICRW_DATA src_data;
    uint8_t *address;
    uint32_t length;
    HDISHIM_VENDOR_SPECIFIC_GENERICRW_DATA parsed_data;
    UBYTE remote_addr[8] = { 0x0, 0x15, 0x5F, 0x0, 0x3C, 0x8, 0xB7, 0x17 };
    int32_t compare_result = -1;
    UBYTE remote_packet[] = {0xD, 0x0, 0x0, 0x0, 0x8, 0x0, 0x0, 0x0, 0x1, 0xEF, 0x10, 0x6, 0x0, 0xD7, 0x36, 0x43};

    /* Clean up any previous mock behaviours */
    npf_status = NPF_API_cleanUp();
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    /* 2. Assiciate runtime mocks */
    src_data.feature = HDISHIM_RF4CE_GENERICRW_SUPPORTED_FEATURE_EXTENDED_TRANSFER;
    memcpy(src_data.data.rf4ce_data_ex.address, remote_addr, sizeof(remote_addr));
    src_data.data.rf4ce_data_ex.length = sizeof(remote_packet);
    memcpy(src_data.data.rf4ce_data_ex.payload, remote_packet, sizeof(remote_packet));

    /* 3. Function under test */
    status = HDISHIM_ParseGenericRWData(&src_data, &address, &length, &parsed_data);

    NPF_DEBUG_PRINT(("HDISHIM_ParseGenericRWData = 0x%X\n", status));

    /* validation */
    NP_ASSERT_EQUAL(length, sizeof(remote_packet));

    compare_result = memcmp(remote_addr, address, sizeof(remote_addr));

    if(compare_result == 0)
    {
        NP_ASSERT_EQUAL(status, OK);

        NP_ASSERT_EQUAL(parsed_data.vendor_data_type, 0xD);
        NP_ASSERT_EQUAL(parsed_data.vendor_data.rx_data.tag, 0xD);
        NP_ASSERT_EQUAL(parsed_data.vendor_data.rx_data.length, 0x8);
        NP_ASSERT_EQUAL(parsed_data.vendor_data.rx_data.profileID, 0x1);
        NP_ASSERT_EQUAL(parsed_data.vendor_data.rx_data.vendorID, 0x10EF);
        NP_ASSERT_EQUAL(parsed_data.vendor_data.rx_data.isRxFlagBroadcast, FALSE);
        NP_ASSERT_EQUAL(parsed_data.vendor_data.rx_data.isRxFlagSecured, TRUE);
        NP_ASSERT_EQUAL(parsed_data.vendor_data.rx_data.isRxFlagVendorSpecific, TRUE);
        compare_result = memcmp(parsed_data.vendor_data.rx_data.payload, &remote_packet[12], parsed_data.vendor_data.rx_data.length - 4);
    }

    NP_ASSERT_EQUAL(compare_result, 0);
}

static void test_HDISHIM_ParseGenericRWData_ValidPayloadLength_AgilityTruePacket(void)
{
    HDI_STATUS status = OK;
    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    HDISHIM_RF4CE_GENERICRW_DATA src_data;
    uint8_t *address;
    uint32_t length;
    HDISHIM_VENDOR_SPECIFIC_GENERICRW_DATA parsed_data;
    UBYTE remote_addr[8] = { 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0};
    int32_t compare_result = -1;
    UBYTE remote_packet[] = {0xF, 0x0, 0x0, 0x0, 0x4, 0x0, 0x0, 0x0, 0x1, 0x0, 0x0, 0x0};

    /* Clean up any previous mock behaviours */
    npf_status = NPF_API_cleanUp();
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    /* 2. Assiciate runtime mocks */
    src_data.feature = HDISHIM_RF4CE_GENERICRW_SUPPORTED_FEATURE_EXTENDED_TRANSFER;
    memcpy(src_data.data.rf4ce_data_ex.address, remote_addr, sizeof(remote_addr));
    src_data.data.rf4ce_data_ex.length = sizeof(remote_packet);
    memcpy(src_data.data.rf4ce_data_ex.payload, remote_packet, sizeof(remote_packet));

    /* 3. Function under test */
    status = HDISHIM_ParseGenericRWData(&src_data, &address, &length, &parsed_data);

    NPF_DEBUG_PRINT(("HDISHIM_ParseGenericRWData = 0x%X\n", status));

    /* validation */
    NP_ASSERT_EQUAL(length, sizeof(remote_packet));

    compare_result = memcmp(remote_addr, address, sizeof(remote_addr));

    if(compare_result == 0)
    {
        NP_ASSERT_EQUAL(parsed_data.vendor_data_type, 0xF);
        NP_ASSERT_EQUAL(parsed_data.vendor_data.agility_data.tag, 0xF);
        NP_ASSERT_EQUAL(parsed_data.vendor_data.agility_data.length, 0x4);
        NP_ASSERT_EQUAL(parsed_data.vendor_data.agility_data.action, 0x1);

        NP_ASSERT_EQUAL(status, OK);
    }

    NP_ASSERT_EQUAL(compare_result, 0);
}

static void test_HDISHIM_ParseGenericRWData_ValidPayloadLength_AgilityFalsePacket(void)
{
    HDI_STATUS status = OK;
    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    HDISHIM_RF4CE_GENERICRW_DATA src_data;
    uint8_t *address;
    uint32_t length;
    HDISHIM_VENDOR_SPECIFIC_GENERICRW_DATA parsed_data;
    UBYTE remote_addr[8] = { 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0};
    int32_t compare_result = -1;
    UBYTE remote_packet[] = {0xF, 0x0, 0x0, 0x0, 0x4, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0};

    /* Clean up any previous mock behaviours */
    npf_status = NPF_API_cleanUp();
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    /* 2. Assiciate runtime mocks */
    src_data.feature = HDISHIM_RF4CE_GENERICRW_SUPPORTED_FEATURE_EXTENDED_TRANSFER;
    memcpy(src_data.data.rf4ce_data_ex.address, remote_addr, sizeof(remote_addr));
    src_data.data.rf4ce_data_ex.length = sizeof(remote_packet);
    memcpy(src_data.data.rf4ce_data_ex.payload, remote_packet, sizeof(remote_packet));

    /* 3. Function under test */
    status = HDISHIM_ParseGenericRWData(&src_data, &address, &length, &parsed_data);

    NPF_DEBUG_PRINT(("HDISHIM_ParseGenericRWData = 0x%X\n", status));

    /* validation */
    NP_ASSERT_EQUAL(length, sizeof(remote_packet));

    compare_result = memcmp(remote_addr, address, sizeof(remote_addr));

    if(compare_result == 0)
    {
        NP_ASSERT_EQUAL(parsed_data.vendor_data_type, 0xF);
        NP_ASSERT_EQUAL(parsed_data.vendor_data.agility_data.tag, 0xF);
        NP_ASSERT_EQUAL(parsed_data.vendor_data.agility_data.length, 0x4);
        NP_ASSERT_EQUAL(parsed_data.vendor_data.agility_data.action, 0x0);

        NP_ASSERT_EQUAL(status, OK);
    }

    NP_ASSERT_EQUAL(compare_result, 0);
}

static void test_HDISHIM_ParseGenericRWData_ValidPayloadLength_TxConfirmPacketSuccess(void)
{
    HDI_STATUS status = OK;
    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    HDISHIM_RF4CE_GENERICRW_DATA src_data;
    uint8_t *address;
    uint32_t length;
    HDISHIM_VENDOR_SPECIFIC_GENERICRW_DATA parsed_data;
    UBYTE remote_addr[8] = { 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0};
    int32_t compare_result = -1;
    UBYTE remote_packet[] = { 0x10, 0x0, 0x0, 0x0, 0x4, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0 };

    /* Clean up any previous mock behaviours */
    npf_status = NPF_API_cleanUp();
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    /* 2. Assiciate runtime mocks */
    src_data.feature = HDISHIM_RF4CE_GENERICRW_SUPPORTED_FEATURE_EXTENDED_TRANSFER;
    memcpy(src_data.data.rf4ce_data_ex.address, remote_addr, sizeof(remote_addr));
    src_data.data.rf4ce_data_ex.length = sizeof(remote_packet);
    memcpy(src_data.data.rf4ce_data_ex.payload, remote_packet, sizeof(remote_packet));

    /* 3. Function under test */
    status = HDISHIM_ParseGenericRWData(&src_data, &address, &length, &parsed_data);

    NPF_DEBUG_PRINT(("HDISHIM_ParseGenericRWData = 0x%X\n", status));

    /* validation */
    NP_ASSERT_EQUAL(length, sizeof(remote_packet));

    compare_result = memcmp(remote_addr, address, sizeof(remote_addr));

    if(compare_result == 0)
    {
        NP_ASSERT_EQUAL(parsed_data.vendor_data_type, 0x10);
        NP_ASSERT_EQUAL(parsed_data.vendor_data.tx_confirm_data.tag, 0x10);
        NP_ASSERT_EQUAL(parsed_data.vendor_data.tx_confirm_data.length, 0x4);
        NP_ASSERT_EQUAL(parsed_data.vendor_data.tx_confirm_data.result, 0x0);

        NP_ASSERT_EQUAL(status, OK);
    }

    NP_ASSERT_EQUAL(compare_result, 0);
}

static void test_HDISHIM_ParseGenericRWData_ValidPayloadLength_TxConfirmPacketFailed(void)
{
    HDI_STATUS status = OK;
    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    HDISHIM_RF4CE_GENERICRW_DATA src_data;
    uint8_t *address;
    uint32_t length;
    HDISHIM_VENDOR_SPECIFIC_GENERICRW_DATA parsed_data;
    UBYTE remote_addr[8] = { 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0};
    int32_t compare_result = -1;
    UBYTE remote_packet[] = { 0x10, 0x0, 0x0, 0x0, 0x4, 0x0, 0x0, 0x0, 0x1B, 0x0, 0x0, 0x0 };

    /* Clean up any previous mock behaviours */
    npf_status = NPF_API_cleanUp();
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    /* 2. Assiciate runtime mocks */
    src_data.feature = HDISHIM_RF4CE_GENERICRW_SUPPORTED_FEATURE_EXTENDED_TRANSFER;
    memcpy(src_data.data.rf4ce_data_ex.address, remote_addr, sizeof(remote_addr));
    src_data.data.rf4ce_data_ex.length = sizeof(remote_packet);
    memcpy(src_data.data.rf4ce_data_ex.payload, remote_packet, sizeof(remote_packet));

    /* 3. Function under test */
    status = HDISHIM_ParseGenericRWData(&src_data, &address, &length, &parsed_data);

    NPF_DEBUG_PRINT(("HDISHIM_ParseGenericRWData = 0x%X\n", status));

    /* validation */
    NP_ASSERT_EQUAL(length, sizeof(remote_packet));

    compare_result = memcmp(remote_addr, address, sizeof(remote_addr));

    if(compare_result == 0)
    {
        NP_ASSERT_EQUAL(parsed_data.vendor_data_type, 0x10);
        NP_ASSERT_EQUAL(parsed_data.vendor_data.tx_confirm_data.tag, 0x10);
        NP_ASSERT_EQUAL(parsed_data.vendor_data.tx_confirm_data.length, 0x4);
        NP_ASSERT_EQUAL(parsed_data.vendor_data.tx_confirm_data.result, 0x1B);

        NP_ASSERT_EQUAL(status, OK);
    }

    NP_ASSERT_EQUAL(compare_result, 0);
}

static void test_HDISHIM_ParseGenericRWData_ValidPayloadLength_TxPacket(void)
{
    HDI_STATUS status = OK;
    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    HDISHIM_RF4CE_GENERICRW_DATA src_data;
    uint8_t *address;
    uint32_t length;
    HDISHIM_VENDOR_SPECIFIC_GENERICRW_DATA parsed_data;
    UBYTE remote_addr[8] = { 0x0, 0x15, 0x5F, 0x0, 0x3C, 0x8, 0xB7, 0x17 };
    int32_t compare_result = -1;
    UBYTE remote_packet[] = { 0xE, 0x0, 0x0, 0x0, 0x10, 0x0, 0x0, 0x0, 0x1, 0xEF, 0x10, 0x4C, 0x64, 0x0, 0x0, 0x0, 0x0, 0x0, 0x36, 0x42, 0x80, 0x3E, 0x90, 0x3 };

    /* Clean up any previous mock behaviours */
    npf_status = NPF_API_cleanUp();
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    /* 2. Assiciate runtime mocks */
    src_data.feature = HDISHIM_RF4CE_GENERICRW_SUPPORTED_FEATURE_EXTENDED_TRANSFER;
    memcpy(src_data.data.rf4ce_data_ex.address, remote_addr, sizeof(remote_addr));
    src_data.data.rf4ce_data_ex.length = sizeof(remote_packet);
    memcpy(src_data.data.rf4ce_data_ex.payload, remote_packet, sizeof(remote_packet));

    /* 3. Function under test */
    status = HDISHIM_ParseGenericRWData(&src_data, &address, &length, &parsed_data);

    NPF_ERROR_PRINT(("HDISHIM_ParseGenericRWData = 0x%X\n", status));

    /* validation */
    NP_ASSERT_EQUAL(length, sizeof(remote_packet));

    compare_result = memcmp(remote_addr, address, sizeof(remote_addr));

    if(compare_result == 0)
    {
        NP_ASSERT_EQUAL(parsed_data.vendor_data_type, 0xE);
        NP_ASSERT_EQUAL(parsed_data.vendor_data.tx_data.tag, 0xE);
        NP_ASSERT_EQUAL(parsed_data.vendor_data.tx_data.length, 0x10);
        NP_ASSERT_EQUAL(parsed_data.vendor_data.tx_data.profileID, 0x1);
        NP_ASSERT_EQUAL(parsed_data.vendor_data.tx_data.vendorID, 0x10EF);
        NP_ASSERT_EQUAL(parsed_data.vendor_data.tx_data.isTxOptionsBroadcast, FALSE);
        NP_ASSERT_EQUAL(parsed_data.vendor_data.tx_data.isTxOptions64BitDestAddr, FALSE);
        NP_ASSERT_EQUAL(parsed_data.vendor_data.tx_data.isTxOptionsAckedTransmission, TRUE);
        NP_ASSERT_EQUAL(parsed_data.vendor_data.tx_data.isTxOptionsSecured, TRUE);
        NP_ASSERT_EQUAL(parsed_data.vendor_data.tx_data.isTxOptionsSingleChannel, FALSE);
        NP_ASSERT_EQUAL(parsed_data.vendor_data.tx_data.isTxOptionsAddChannelDesignator, FALSE);
        NP_ASSERT_EQUAL(parsed_data.vendor_data.tx_data.isTxOptionsVendorSpecific, TRUE);
        NP_ASSERT_EQUAL(parsed_data.vendor_data.tx_data.rfRetriesPeriod, 0x64);

        compare_result = memcmp(parsed_data.vendor_data.tx_data.payload, &remote_packet[16], parsed_data.vendor_data.tx_data.length - 8);

    }
    NP_ASSERT_EQUAL(compare_result, 0);
}


static void test_HDISHIM_ParseGenericRWData_ValidPayloadLength_InvalidPacket(void)
{
    HDI_STATUS status = OK;
    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    HDISHIM_RF4CE_GENERICRW_DATA src_data;
    uint8_t *address;
    uint32_t length;
    HDISHIM_VENDOR_SPECIFIC_GENERICRW_DATA parsed_data;
    UBYTE remote_addr[8] = { 0x0, 0x15, 0x5F, 0x0, 0x3C, 0x8, 0xB7, 0x17 };
    int32_t compare_result = -1;
    UBYTE remote_packet[] = { 0xE, 0x0, 0x0, 0x0, 0x10, 0x0, 0x0, 0x0, 0x1, 0xEF, 0x10, 0x4C, 0x64, 0x0, 0x0, 0x0, 0x0, 0x0, 0x36, 0x3F, 0x80, 0x3E, 0x90, 0x3 };

    /* Clean up any previous mock behaviours */
    npf_status = NPF_API_cleanUp();
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    /* 2. Assiciate runtime mocks */
    src_data.feature = HDISHIM_RF4CE_GENERICRW_SUPPORTED_FEATURE_EXTENDED_TRANSFER;
    memcpy(src_data.data.rf4ce_data_ex.address, remote_addr, sizeof(remote_addr));
    src_data.data.rf4ce_data_ex.length = sizeof(remote_packet);
    memcpy(src_data.data.rf4ce_data_ex.payload, remote_packet, sizeof(remote_packet));

    /* 3. Function under test */
    status = HDISHIM_ParseGenericRWData(&src_data, &address, &length, &parsed_data);

    NPF_ERROR_PRINT(("HDISHIM_ParseGenericRWData = 0x%X\n", status));

    /* validation */
    NP_ASSERT_EQUAL(length, sizeof(remote_packet));

    compare_result = memcmp(remote_addr, address, sizeof(remote_addr));

    if(compare_result == 0)
    {
        NP_ASSERT_EQUAL(parsed_data.vendor_data_type, 0xE);
        NP_ASSERT_EQUAL(parsed_data.vendor_data.tx_data.tag, 0xE);
        NP_ASSERT_EQUAL(parsed_data.vendor_data.tx_data.length, 0x10);
        NP_ASSERT_EQUAL(parsed_data.vendor_data.tx_data.profileID, 0x1);
        NP_ASSERT_EQUAL(parsed_data.vendor_data.tx_data.vendorID, 0x10EF);
        NP_ASSERT_EQUAL(parsed_data.vendor_data.tx_data.isTxOptionsBroadcast, FALSE);
        NP_ASSERT_EQUAL(parsed_data.vendor_data.tx_data.isTxOptions64BitDestAddr, FALSE);
        NP_ASSERT_EQUAL(parsed_data.vendor_data.tx_data.isTxOptionsAckedTransmission, TRUE);
        NP_ASSERT_EQUAL(parsed_data.vendor_data.tx_data.isTxOptionsSecured, TRUE);
        NP_ASSERT_EQUAL(parsed_data.vendor_data.tx_data.isTxOptionsSingleChannel, FALSE);
        NP_ASSERT_EQUAL(parsed_data.vendor_data.tx_data.isTxOptionsAddChannelDesignator, FALSE);
        NP_ASSERT_EQUAL(parsed_data.vendor_data.tx_data.isTxOptionsVendorSpecific, TRUE);
        NP_ASSERT_EQUAL(parsed_data.vendor_data.tx_data.rfRetriesPeriod, 0x64);

        compare_result = memcmp(parsed_data.vendor_data.tx_data.payload, &remote_packet[16], parsed_data.vendor_data.tx_data.length - 8);

    }
    NP_ASSERT_EQUAL(compare_result, 0);
}


static void test_HDISHIM_CreateGenericRWData_ParamError_InvalidAddress(void)
{
    HDI_STATUS status = OK;
    NPF_STATUS          npf_status = NPF_STATUS_NOT_OK;
    uint8_t *address = NULL;
    uint32_t length = 0;
    HDISHIM_VENDOR_SPECIFIC_GENERICRW_DATA src_data;
    HDISHIM_RF4CE_GENERICRW_DATA created_data;


    /* Clean up any previous mock behaviours */
    npf_status = NPF_API_cleanUp();
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    /* 2. Assiciate runtime mocks */

    /* 3. Function under test */
    status = HDISHIM_CreateGenericRWData(address, length, &src_data, &created_data);

    NPF_DEBUG_PRINT(("HDISHIM_CreateGenericRWData = 0x%X\n", status));

    NP_ASSERT_EQUAL(status, NOT_OK);
}


static void test_HDISHIM_CreateGenericRWData_ParamError_InvalidLength(void)
{
    HDI_STATUS status = OK;
    NPF_STATUS          npf_status = NPF_STATUS_NOT_OK;
    uint8_t address[8] = { 0x0, 0x15, 0x5F, 0x0, 0x3C, 0x8, 0xB7, 0x17 };
    uint32_t length = 0;
    HDISHIM_VENDOR_SPECIFIC_GENERICRW_DATA src_data;
    HDISHIM_RF4CE_GENERICRW_DATA created_data;


    /* Clean up any previous mock behaviours */
    npf_status = NPF_API_cleanUp();
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    /* 2. Assiciate runtime mocks */

    /* 3. Function under test */
    status = HDISHIM_CreateGenericRWData(address, length, &src_data, &created_data);

    NPF_DEBUG_PRINT(("HDISHIM_CreateGenericRWData = 0x%X\n", status));

    NP_ASSERT_EQUAL(status, NOT_OK);
}

static void test_HDISHIM_CreateGenericRWData_ParamError_InvalidVendorData(void)
{
    HDI_STATUS status = OK;
    NPF_STATUS          npf_status = NPF_STATUS_NOT_OK;
    uint8_t address[8] = { 0x0, 0x15, 0x5F, 0x0, 0x3C, 0x8, 0xB7, 0x17 };
    uint32_t length = 10;
    HDISHIM_VENDOR_SPECIFIC_GENERICRW_DATA *src_data = NULL;
    HDISHIM_RF4CE_GENERICRW_DATA created_data;


    /* Clean up any previous mock behaviours */
    npf_status = NPF_API_cleanUp();
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    /* 2. Assiciate runtime mocks */

    /* 3. Function under test */
    status = HDISHIM_CreateGenericRWData(address, length, src_data, &created_data);

    NPF_DEBUG_PRINT(("HDISHIM_CreateGenericRWData = 0x%X\n", status));

    NP_ASSERT_EQUAL(status, NOT_OK);
}

static void test_HDISHIM_CreateGenericRWData_ParamError_InvalidRF4CEData(void)
{
    HDI_STATUS status = OK;
    NPF_STATUS          npf_status = NPF_STATUS_NOT_OK;
    uint8_t address[8] = { 0x0, 0x15, 0x5F, 0x0, 0x3C, 0x8, 0xB7, 0x17 };
    uint32_t length = 10;
    HDISHIM_VENDOR_SPECIFIC_GENERICRW_DATA src_data;
    HDISHIM_RF4CE_GENERICRW_DATA *created_data = NULL;


    /* Clean up any previous mock behaviours */
    npf_status = NPF_API_cleanUp();
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    /* 2. Assiciate runtime mocks */

    /* 3. Function under test */
    status = HDISHIM_CreateGenericRWData(address, length, &src_data, created_data);

    NPF_DEBUG_PRINT(("HDISHIM_CreateGenericRWData = 0x%X\n", status));

    NP_ASSERT_EQUAL(status, NOT_OK);
}

static void test_HDISHIM_CreateGenericRWData_CapabilityFeatureNotSupported(void)
{
    HDI_STATUS status = OK;
    NPF_STATUS          npf_status = NPF_STATUS_NOT_OK;
    uint8_t address[8] = { 0x0, 0x15, 0x5F, 0x0, 0x3C, 0x8, 0xB7, 0x17 };
    uint32_t length = 10;
    HDISHIM_VENDOR_SPECIFIC_GENERICRW_DATA src_data;
    HDISHIM_RF4CE_GENERICRW_DATA created_data;


    /* Clean up any previous mock behaviours */
    npf_status = NPF_API_cleanUp();
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    /* 2. Assiciate runtime mocks */
    grw_device.fd = 1;
    grw_device.capability.capabilityVersion = RF4CE_GENERIC_RW_CAP_V0;
    grw_device.capability.caps.capV0.features = HDISHIM_RF4CE_GENERICRW_SUPPORTED_FEATURE_NORMAL_TRANSFER;

    /* 3. Function under test */
    status = HDISHIM_CreateGenericRWData(address, length, &src_data, &created_data);

    NPF_DEBUG_PRINT(("HDISHIM_CreateGenericRWData = 0x%X\n", status));

    NP_ASSERT_EQUAL(status, NOT_OK);
}

static void test_HDISHIM_CreateGenericRWData_Rx(void)
{
    HDI_STATUS status = OK;
    NPF_STATUS          npf_status = NPF_STATUS_NOT_OK;
    uint8_t address[8] = { 0x0, 0x15, 0x5F, 0x0, 0x3C, 0x8, 0xB7, 0x17 };
    uint32_t length = 0xC;
    HDISHIM_VENDOR_SPECIFIC_GENERICRW_DATA vendor_data;
    HDISHIM_RF4CE_GENERICRW_DATA rf4ce_data;
    uint8_t vendor_payload[] = { 0x4, 0xAF, 0x36, 0x41, 0x80, 0x3E, 0x90, 0x3 };
    int32_t compare_result = -1;
    uint8_t output_data[] = { 0xD, 0x0, 0x0, 0x0, 0xC, 0x0, 0x0, 0x0, 0x1, 0xEF, 0x10, 0x6, 0x4, 0xAF, 0x36, 0x41, 0x80, 0x3E, 0x90, 0x3 };

    /* Clean up any previous mock behaviours */
    npf_status = NPF_API_cleanUp();
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    /* 2. Assiciate runtime mocks */
    grw_device.fd = 1;
    grw_device.capability.capabilityVersion = RF4CE_GENERIC_RW_CAP_V0;
    grw_device.capability.caps.capV0.features = HDISHIM_RF4CE_GENERICRW_SUPPORTED_FEATURE_EXTENDED_TRANSFER;


    vendor_data.vendor_data_type = 0xD;
    vendor_data.vendor_data.rx_data.tag = 0xD;
    vendor_data.vendor_data.rx_data.length = length;
    vendor_data.vendor_data.rx_data.profileID = 0x1;
    vendor_data.vendor_data.rx_data.vendorID = 0x10EF;
    vendor_data.vendor_data.rx_data.isRxFlagBroadcast = FALSE;
    vendor_data.vendor_data.rx_data.isRxFlagSecured = TRUE;
    vendor_data.vendor_data.rx_data.isRxFlagVendorSpecific = TRUE;
    vendor_data.vendor_data.rx_data.payload = vendor_payload;

    /* 3. Function under test */
    status = HDISHIM_CreateGenericRWData(address, vendor_data.vendor_data.rx_data.length, &vendor_data, &rf4ce_data);

    NPF_DEBUG_PRINT(("HDISHIM_CreateGenericRWData = 0x%X\n", status));

    NP_ASSERT_EQUAL(rf4ce_data.feature, HDISHIM_RF4CE_GENERICRW_SUPPORTED_FEATURE_EXTENDED_TRANSFER);

    NP_ASSERT_EQUAL(rf4ce_data.data.rf4ce_data_ex.length, length);

    compare_result = memcmp(rf4ce_data.data.rf4ce_data_ex.address, address, sizeof(address));

    if(compare_result == 0)
    {
        compare_result = memcmp(rf4ce_data.data.rf4ce_data_ex.payload, output_data, sizeof(output_data));
    }

    NP_ASSERT_EQUAL(compare_result, 0);

    NP_ASSERT_EQUAL(status, OK);
}

static void test_HDISHIM_CreateGenericRWData_InvalidPacket(void)
{
    HDI_STATUS status = OK;
    NPF_STATUS          npf_status = NPF_STATUS_NOT_OK;
    uint8_t address[8] = { 0x0, 0x15, 0x5F, 0x0, 0x3C, 0x8, 0xB7, 0x17 };
    uint32_t length = 0xC;
    HDISHIM_VENDOR_SPECIFIC_GENERICRW_DATA vendor_data;
    HDISHIM_RF4CE_GENERICRW_DATA rf4ce_data;
    uint8_t vendor_payload[] = { 0x4, 0xAF, 0x36, 0x41, 0x80, 0x3E, 0x90, 0x3 };
    int32_t compare_result = -1;
    uint8_t output_data[] = { 0xD, 0x0, 0x0, 0x0, 0xC, 0x0, 0x0, 0x0, 0x1, 0xEF, 0x10, 0x6, 0x4, 0xAF, 0x36, 0x41, 0x80, 0x3E, 0x90, 0x3 };

    /* Clean up any previous mock behaviours */
    npf_status = NPF_API_cleanUp();
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    /* 2. Assiciate runtime mocks */
    grw_device.fd = 1;
    grw_device.capability.capabilityVersion = RF4CE_GENERIC_RW_CAP_V0;
    grw_device.capability.caps.capV0.features = HDISHIM_RF4CE_GENERICRW_SUPPORTED_FEATURE_EXTENDED_TRANSFER;


    vendor_data.vendor_data_type = 0x15;
    vendor_data.vendor_data.rx_data.tag = 0x15;
    vendor_data.vendor_data.rx_data.length = length;
    vendor_data.vendor_data.rx_data.profileID = 0x1;
    vendor_data.vendor_data.rx_data.vendorID = 0x10EF;
    vendor_data.vendor_data.rx_data.isRxFlagBroadcast = FALSE;
    vendor_data.vendor_data.rx_data.isRxFlagSecured = TRUE;
    vendor_data.vendor_data.rx_data.isRxFlagVendorSpecific = TRUE;
    vendor_data.vendor_data.rx_data.payload = vendor_payload;

    /* 3. Function under test */
    status = HDISHIM_CreateGenericRWData(address, vendor_data.vendor_data.rx_data.length, &vendor_data, &rf4ce_data);

    NP_ASSERT_EQUAL(status, OK);

    NPF_DEBUG_PRINT(("HDISHIM_CreateGenericRWData = 0x%X\n", status));
}


static void test_HDISHIM_CreateGenericRWData_Tx(void)
{
    HDI_STATUS status = OK;
    NPF_STATUS          npf_status = NPF_STATUS_NOT_OK;
    uint8_t address[8] = { 0x0, 0x15, 0x5F, 0x0, 0x3C, 0x8, 0xB7, 0x17 };
    uint32_t length = 24;
    HDISHIM_VENDOR_SPECIFIC_GENERICRW_DATA vendor_data;
    HDISHIM_RF4CE_GENERICRW_DATA rf4ce_data;
    uint8_t vendor_payload[] = { 0x0, 0x0, 0x36, 0x42, 0x80, 0x3E, 0x90, 0x3  };
    int32_t compare_result = -1;
    uint8_t output_data[] = { 0xE, 0x0, 0x0, 0x0, 0x10, 0x0, 0x0, 0x0, 0x1, 0xEF, 0x10, 0x4C, 0x64, 0x0, 0x0, 0x0, 0x0, 0x0, 0x36, 0x42, 0x80, 0x3E, 0x90, 0x3 };

    /* Clean up any previous mock behaviours */
    npf_status = NPF_API_cleanUp();
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    /* 2. Assiciate runtime mocks */
    grw_device.fd = 1;
    grw_device.capability.capabilityVersion = RF4CE_GENERIC_RW_CAP_V0;
    grw_device.capability.caps.capV0.features = HDISHIM_RF4CE_GENERICRW_SUPPORTED_FEATURE_EXTENDED_TRANSFER;


    vendor_data.vendor_data_type = 0xE;
    vendor_data.vendor_data.tx_data.tag = 0xE;
    vendor_data.vendor_data.tx_data.length = length-8;
    vendor_data.vendor_data.tx_data.profileID = 0x1;
    vendor_data.vendor_data.tx_data.vendorID = 0x10EF;
    vendor_data.vendor_data.tx_data.isTxOptionsBroadcast = FALSE;
    vendor_data.vendor_data.tx_data.isTxOptions64BitDestAddr = FALSE;
    vendor_data.vendor_data.tx_data.isTxOptionsAckedTransmission = TRUE;
    vendor_data.vendor_data.tx_data.isTxOptionsSecured = TRUE;
    vendor_data.vendor_data.tx_data.isTxOptionsSingleChannel = FALSE;
    vendor_data.vendor_data.tx_data.isTxOptionsAddChannelDesignator = FALSE;
    vendor_data.vendor_data.tx_data.isTxOptionsVendorSpecific = TRUE;
    vendor_data.vendor_data.tx_data.rfRetriesPeriod = 0x64;

    vendor_data.vendor_data.tx_data.payload = vendor_payload;

    /* 3. Function under test */
    status = HDISHIM_CreateGenericRWData(address, length, &vendor_data, &rf4ce_data);

    NPF_DEBUG_PRINT(("HDISHIM_CreateGenericRWData = 0x%X\n", status));

    NP_ASSERT_EQUAL(rf4ce_data.feature, HDISHIM_RF4CE_GENERICRW_SUPPORTED_FEATURE_EXTENDED_TRANSFER);

    NP_ASSERT_EQUAL(rf4ce_data.data.rf4ce_data_ex.length, length);

    compare_result = memcmp(rf4ce_data.data.rf4ce_data_ex.address, address, sizeof(address));

    if(compare_result == 0)
    {
        compare_result = memcmp(rf4ce_data.data.rf4ce_data_ex.payload, output_data, sizeof(output_data));
    }

    NP_ASSERT_EQUAL(compare_result, 0);

    NP_ASSERT_EQUAL(status, OK);
}

static void test_HDISHIM_CreateGenericRWData_TxConfirmFailed(void)
{
    HDI_STATUS status = OK;
    NPF_STATUS          npf_status = NPF_STATUS_NOT_OK;
    uint8_t address[8] = { 0x0, 0x15, 0x5F, 0x0, 0x3C, 0x8, 0xB7, 0x17 };
    uint32_t length = 4;
    HDISHIM_VENDOR_SPECIFIC_GENERICRW_DATA vendor_data;
    HDISHIM_RF4CE_GENERICRW_DATA rf4ce_data;
    int32_t compare_result = -1;
    uint8_t output_data[] = { 0x10, 0x0, 0x0, 0x0, 0x4, 0x0, 0x0, 0x0, 0x1B, 0x0, 0x0, 0x0 };

    /* Clean up any previous mock behaviours */
    npf_status = NPF_API_cleanUp();
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    /* 2. Assiciate runtime mocks */
    grw_device.fd = 1;
    grw_device.capability.capabilityVersion = RF4CE_GENERIC_RW_CAP_V0;
    grw_device.capability.caps.capV0.features = HDISHIM_RF4CE_GENERICRW_SUPPORTED_FEATURE_EXTENDED_TRANSFER;


    vendor_data.vendor_data_type = 0x10;
    vendor_data.vendor_data.tx_confirm_data.tag = 0x10;
    vendor_data.vendor_data.tx_confirm_data.length = length;
    vendor_data.vendor_data.tx_confirm_data.result = 0x1B;

    /* 3. Function under test */
    status = HDISHIM_CreateGenericRWData(address, vendor_data.vendor_data.tx_data.length, &vendor_data, &rf4ce_data);

    NPF_DEBUG_PRINT(("HDISHIM_CreateGenericRWData = 0x%X\n", status));

    NP_ASSERT_EQUAL(rf4ce_data.feature, HDISHIM_RF4CE_GENERICRW_SUPPORTED_FEATURE_EXTENDED_TRANSFER);

    NP_ASSERT_EQUAL(rf4ce_data.data.rf4ce_data_ex.length, length);

    compare_result = memcmp(rf4ce_data.data.rf4ce_data_ex.address, address, sizeof(address));

    if(compare_result == 0)
    {
        compare_result = memcmp(rf4ce_data.data.rf4ce_data_ex.payload, output_data, sizeof(output_data));
    }

    NP_ASSERT_EQUAL(compare_result, 0);

    NP_ASSERT_EQUAL(status, OK);
}

static void test_HDISHIM_CreateGenericRWData_TxConfirmSuccess(void)
{
    HDI_STATUS status = OK;
    NPF_STATUS          npf_status = NPF_STATUS_NOT_OK;
    uint8_t address[8] = { 0x0, 0x15, 0x5F, 0x0, 0x3C, 0x8, 0xB7, 0x17 };
    uint32_t length = 4;
    HDISHIM_VENDOR_SPECIFIC_GENERICRW_DATA vendor_data;
    HDISHIM_RF4CE_GENERICRW_DATA rf4ce_data;

    int32_t compare_result = -1;
    uint8_t output_data[] = { 0x10, 0x0, 0x0, 0x0, 0x4, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0 };

    /* Clean up any previous mock behaviours */
    npf_status = NPF_API_cleanUp();
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    /* 2. Assiciate runtime mocks */
    grw_device.fd = 1;
    grw_device.capability.capabilityVersion = RF4CE_GENERIC_RW_CAP_V0;
    grw_device.capability.caps.capV0.features = HDISHIM_RF4CE_GENERICRW_SUPPORTED_FEATURE_EXTENDED_TRANSFER;


    vendor_data.vendor_data_type = 0x10;
    vendor_data.vendor_data.tx_confirm_data.tag = 0x10;
    vendor_data.vendor_data.tx_confirm_data.length = length;
    vendor_data.vendor_data.tx_confirm_data.result = 0;

    /* 3. Function under test */
    status = HDISHIM_CreateGenericRWData(address, vendor_data.vendor_data.tx_data.length, &vendor_data, &rf4ce_data);

    NPF_DEBUG_PRINT(("HDISHIM_CreateGenericRWData = 0x%X\n", status));

    NP_ASSERT_EQUAL(rf4ce_data.feature, HDISHIM_RF4CE_GENERICRW_SUPPORTED_FEATURE_EXTENDED_TRANSFER);

    NP_ASSERT_EQUAL(rf4ce_data.data.rf4ce_data_ex.length, length);

    compare_result = memcmp(rf4ce_data.data.rf4ce_data_ex.address, address, sizeof(address));

    if(compare_result == 0)
    {
        compare_result = memcmp(rf4ce_data.data.rf4ce_data_ex.payload, output_data, sizeof(output_data));
    }

    NP_ASSERT_EQUAL(compare_result, 0);

    NP_ASSERT_EQUAL(status, OK);
}

static void test_HDISHIM_CreateGenericRWData_AgilityEnable(void)
{
    HDI_STATUS status = OK;
    NPF_STATUS          npf_status = NPF_STATUS_NOT_OK;
    uint8_t address[8] = { 0x0, 0x15, 0x5F, 0x0, 0x3C, 0x8, 0xB7, 0x17 };
    uint32_t length = 4;
    HDISHIM_VENDOR_SPECIFIC_GENERICRW_DATA vendor_data;
    HDISHIM_RF4CE_GENERICRW_DATA rf4ce_data;
    int32_t compare_result = -1;
    uint8_t output_data[] = { 0x10, 0x0, 0x0, 0x0, 0x4, 0x0, 0x0, 0x0, 0x1, 0x0, 0x0, 0x0 };

    /* Clean up any previous mock behaviours */
    npf_status = NPF_API_cleanUp();
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    /* 2. Assiciate runtime mocks */
    grw_device.fd = 1;
    grw_device.capability.capabilityVersion = RF4CE_GENERIC_RW_CAP_V0;
    grw_device.capability.caps.capV0.features = HDISHIM_RF4CE_GENERICRW_SUPPORTED_FEATURE_EXTENDED_TRANSFER;


    vendor_data.vendor_data_type = 0x10;
    vendor_data.vendor_data.agility_data.tag = 0x10;
    vendor_data.vendor_data.agility_data.length = length;
    vendor_data.vendor_data.agility_data.action = 1;

    /* 3. Function under test */
    status = HDISHIM_CreateGenericRWData(address, vendor_data.vendor_data.tx_data.length, &vendor_data, &rf4ce_data);

    NPF_DEBUG_PRINT(("HDISHIM_CreateGenericRWData = 0x%X\n", status));

    NP_ASSERT_EQUAL(rf4ce_data.feature, HDISHIM_RF4CE_GENERICRW_SUPPORTED_FEATURE_EXTENDED_TRANSFER);

    NP_ASSERT_EQUAL(rf4ce_data.data.rf4ce_data_ex.length, length);

    compare_result = memcmp(rf4ce_data.data.rf4ce_data_ex.address, address, sizeof(address));

    if(compare_result == 0)
    {
        compare_result = memcmp(rf4ce_data.data.rf4ce_data_ex.payload, output_data, sizeof(output_data));
    }

    NP_ASSERT_EQUAL(compare_result, 0);

    NP_ASSERT_EQUAL(status, OK);
}

static void test_HDISHIM_CreateGenericRWData_AgilityDisable(void)
{
    HDI_STATUS status = OK;
    NPF_STATUS          npf_status = NPF_STATUS_NOT_OK;
    uint8_t address[8] = { 0x0, 0x15, 0x5F, 0x0, 0x3C, 0x8, 0xB7, 0x17 };
    uint32_t length = 4;
    HDISHIM_VENDOR_SPECIFIC_GENERICRW_DATA vendor_data;
    HDISHIM_RF4CE_GENERICRW_DATA rf4ce_data;
    int32_t compare_result = -1;
    uint8_t output_data[] = { 0x10, 0x0, 0x0, 0x0, 0x4, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0 };

    /* Clean up any previous mock behaviours */
    npf_status = NPF_API_cleanUp();
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    /* 2. Assiciate runtime mocks */
    grw_device.fd = 1;
    grw_device.capability.capabilityVersion = RF4CE_GENERIC_RW_CAP_V0;
    grw_device.capability.caps.capV0.features = HDISHIM_RF4CE_GENERICRW_SUPPORTED_FEATURE_EXTENDED_TRANSFER;


    vendor_data.vendor_data_type = 0x10;
    vendor_data.vendor_data.agility_data.tag = 0x10;
    vendor_data.vendor_data.agility_data.length = length;
    vendor_data.vendor_data.agility_data.action = 0;

    /* 3. Function under test */
    status = HDISHIM_CreateGenericRWData(address, vendor_data.vendor_data.tx_data.length, &vendor_data, &rf4ce_data);

    NPF_DEBUG_PRINT(("HDISHIM_CreateGenericRWData = 0x%X\n", status));

    NP_ASSERT_EQUAL(rf4ce_data.feature, HDISHIM_RF4CE_GENERICRW_SUPPORTED_FEATURE_EXTENDED_TRANSFER);

    NP_ASSERT_EQUAL(rf4ce_data.data.rf4ce_data_ex.length, length);

    compare_result = memcmp(rf4ce_data.data.rf4ce_data_ex.address, address, sizeof(address));

    if(compare_result == 0)
    {
        compare_result = memcmp(rf4ce_data.data.rf4ce_data_ex.payload, output_data, sizeof(output_data));
    }

    NP_ASSERT_EQUAL(compare_result, 0);

    NP_ASSERT_EQUAL(status, OK);
}



