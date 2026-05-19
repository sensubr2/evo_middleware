/*
 * Copyright (c) Synamedia Limited 2026
 *
 * P R O P R I E T A R Y & C O N F I D E N T I A L
 */

#ifndef HDMICEC_MOCK_HEADER
#define HDMICEC_MOCK_HEADER

#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include "EvoMockBase.h"

#ifdef __cplusplus
extern "C" {
#endif

/* System includes */
#include "type.h"

/* System common headers */
#include "device.h"
#include "xtv1_037.h"

/* Middleware specific headers */
#include "apitype.h"
#include "apisvm.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apigui.h"
#include "apicagen.h"
#include "api_ffs.h"

/* Nvram */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"

/* Core includes */
#include "client_cfg.h"
#include "apihdtv.h"

/* AppEngine includes */
#include "appenglog.h"
#include "hdmicec.h"
#include "storage.h"

#ifdef __cplusplus
}
#endif

using namespace ::testing;

class AppEngine_hdmicecMock : public EvoModuleMock
{
public:
    virtual ~AppEngine_hdmicecMock() {}

    MOCK_METHOD(STATUS, ENGAPIStorageGetHDMICECSettings,
        (_out_ STORAGE_NVRAM_HDMI_CEC_SETTINGS *cec_settings), ());
    MOCK_METHOD(STATUS, ENGAPIStorageSetHDMICECSettings,
        (_in_ const STORAGE_NVRAM_HDMI_CEC_SETTINGS *cec_settings), ());
    MOCK_METHOD(STATUS, CLIENT_GetHdmiCecConfig,
        (_out_ HDMI_CEC_CONFIG *cec_config), ());
    MOCK_METHOD(STATUS, APIHDMICECControl,
        (_in_ HDMI_CEC_CONTROL_TYPE hdmi_cec_control_type,
         _in_ BOOLEAN hdmi_cec_control_state), ());
};

#endif /* HDMICEC_MOCK_HEADER */
