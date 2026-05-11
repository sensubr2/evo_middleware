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

#include "type.h"
#include "apitype.h"
#include "hdmicec.h"

/* HDMI_CEC_CONTROL_TYPE enum (mirrors hdisys.h; duplicated here so the mock
 * compiles without pulling in the full HAL/hdi4/INC include tree) */
#ifndef HDMI_CEC_CONTROL_TYPE_DEFINED
#define HDMI_CEC_CONTROL_TYPE_DEFINED
typedef enum
{
    HDMI_CEC_ENABLE,           /* Controls user policy for CEC master enable */
    HDMI_CEC_ONE_TOUCH_ENABLE, /* Controls user policy for One Touch Play enable */
    HDMI_CEC_UNDEFINED         /* Invalid / sentinel value */
} HDMI_CEC_CONTROL_TYPE;
#endif /* HDMI_CEC_CONTROL_TYPE_DEFINED */

typedef struct _HDMI_CEC_CONFIG
{
    BOOLEAN hdmi_cec_enable;
    BOOLEAN hdmi_cec_on_bootup_enable;
    BOOLEAN hdmi_cec_one_touch_play_enable;
} HDMI_CEC_CONFIG;

/* STORAGE_NVRAM_HDMI_CEC_SETTINGS uses UBYTE fields to match the definition
 * in storage_api.h (UBYTE = unsigned char, 1 byte each).
 * Using BOOLEAN (typedef int, 4 bytes each) would cause a struct size
 * mismatch (8 bytes vs 2 bytes) leading to stack smashing in tests that
 * use SetArgPointee to populate this struct via a pointer from the C source.
 */
typedef struct _STORAGE_NVRAM_HDMI_CEC_SETTINGS
{
    UBYTE cec_enable;
    UBYTE cec_one_touch_play_enable;
} STORAGE_NVRAM_HDMI_CEC_SETTINGS;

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
