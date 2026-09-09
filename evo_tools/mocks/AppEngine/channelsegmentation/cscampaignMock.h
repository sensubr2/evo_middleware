/*
 * Copyright (c) Synamedia Limited 2025
 *
 * P R O P R I E T A R Y & C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in
 * Synamedia Limited and may not be used except in accordance with the terms
 * of the licence that you have entered into with Synamedia Limited.
 * Use of this material without an express license from Synamedia Limited
 * shall be an infringement of copyright and any other intellectual
 * property rights that may be incorporated with this material.
 */

/**
 * ============================
 * cscampaignMock.h
 * ============================
 *
 * @Author - GitHub Copilot
 * @Created date - 24-07-2025
 *
 * @brief This file contains the Mock class header file for GTest L1 Test cases
 *        for cscampaign.c. It uses Unique class object to handle C to CPP call
 *        transition for functions specific to cscampaign module.
 */

#ifndef CSCAMPAIGN_MOCK_HEADER
#define CSCAMPAIGN_MOCK_HEADER

#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include <iostream>
#include "EvoMockBase.h"

#ifdef __cplusplus
extern "C" {
#endif

#include <time.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include "stdbool.h"

#include "type.h"
#include "device.h"

/* XTV includes */
#include "xtv1_037.h"

/* Middleware specific headers */
#include "apitype.h"
#include "apisvm.h"
#include "apisienq.h"
#include "apicagen.h"
#include "apicaprv.h"
#include "apigui.h"
#include "apiofs.h"
#include "apiinit.h"
#include "apirtc.h"
#include "apidld.h"
#include "appmgr.h"
#include "apicontext.h"
#include "apiprov.h"
#include "api_ffs.h"
#include "locator.h"

#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* AppEngine specific headers */
#include "appbase.h"
#include "parental.h"
#include "videoguard.h"
#include "channelsegmentation.h"
#include "csacquisition.h"
#include "cscampaign.h"
#include "caservicemapping.h"
#include "csutil.h"
#include "appenglog.h"
#include "csprofile.h"
#include "dvbsim.h"

#ifdef __cplusplus
}
#endif

using namespace ::testing;

class AppEngine_cscampaignMock : public virtual EvoModuleMock
{
public:
    virtual ~AppEngine_cscampaignMock(){}

    /* Mock APIs specific to cscampaign */
    MOCK_METHOD(STATUS, CSUTIL_GetCampaignFileData, (UBYTE **binary_data, ULONG *ffs_data_size), ());
    MOCK_METHOD(void, APPBASE_GetLongFromByteArray, (UBYTE *array, ULONG *value), ());
    MOCK_METHOD(void, CSACQUISITION_AcquisitionStart, (), ());
    MOCK_METHOD(BOOLEAN, CSUTIL_HasBytes, (ULONG ffs_data_size, ULONG offset, ULONG num_bytes), ());
    MOCK_METHOD(STATUS, CSUTIL_GetCampaignFileDataFromRAM, (UBYTE **binary_data, ULONG *ffs_data_size), ());
};

#endif /* CSCAMPAIGN_MOCK_HEADER */
