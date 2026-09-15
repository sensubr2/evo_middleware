/*
 * Copyright (c) Synamedia Limited 2026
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
 * channelsegmentationMock.h
 * ============================
 *
 * @Author - GitHub Copilot
 * @Created date - 27-07-2026
 *
 * @brief This file contains the Mock class header file for GTest L1 Test cases
    for channelsegmentation.c file. It uses a Unique class object to handle C to
    CPP call transition. The current channel-segmentation L1 executable routes
    the channelsegmentation.c external dependencies through sibling mocks (for
    example dvbsimMock and csprofileMock), so this mock is intentionally empty.
 */

#ifndef CHANNELSEGMENTATION_MOCK_HEADER
#define CHANNELSEGMENTATION_MOCK_HEADER

#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include <iostream>
#include "EvoMockBase.h"

/* C headers used by channelsegmentation.c which are pure C headers */
#ifdef __cplusplus
extern "C" {
#endif

#include <time.h>
#include <stdio.h>
#include <string.h>

#include "type.h"
#include "device.h"

/* XTV includes */
#include "xtv1_037.h"

/* Middleware specific headers */
#include "apitype.h"
#include "apicagen.h"
#include "locator.h"
#include "apigui.h"
#include "apisienq.h"
#include "apisvm.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apicontext.h"
#include "api_ffs.h"

/* Nvram */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* AppEngine specific headers */
#include "states.h"
#include "appevent.h"
#include "caservicemapping.h"
#include "channelsegmentation.h"
#include "csacquisition.h"
#include "cscampaign.h"
#include "csprofile.h"
#include "csutil.h"
#include "appbase.h"
#include "dvbsim.h"
#include "appenglog.h"

void CHANNELSEGMENTATION_ResetForTest(void);

#ifdef __cplusplus
}
#endif


class AppEngine_channelsegmentationMock : public EvoModuleMock
{
public:
    virtual ~AppEngine_channelsegmentationMock(){}
};

#endif /* CHANNELSEGMENTATION_MOCK_HEADER */
