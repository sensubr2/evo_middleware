/*
 * Copyright (c) Synamedia Limited 2026
 *
 * P R O P R I E T A R Y & C O N F I D E N T I A L
 */

#include "hdmicecMock.h"

extern "C" {

STATUS ENGAPIStorageGetHDMICECSettings(
    STORAGE_NVRAM_HDMI_CEC_SETTINGS *cec_settings)
{
    return GetInstance<AppEngine_hdmicecMock>()
        .ENGAPIStorageGetHDMICECSettings(cec_settings);
}

STATUS ENGAPIStorageSetHDMICECSettings(
    const STORAGE_NVRAM_HDMI_CEC_SETTINGS *cec_settings)
{
    return GetInstance<AppEngine_hdmicecMock>()
        .ENGAPIStorageSetHDMICECSettings(cec_settings);
}

STATUS CLIENT_GetHdmiCecConfig(HDMI_CEC_CONFIG *cec_config)
{
    return GetInstance<AppEngine_hdmicecMock>().CLIENT_GetHdmiCecConfig(
        cec_config);
}

STATUS APIHDMICECControl(HDMI_CEC_CONTROL_TYPE hdmi_cec_control_type,
                         BOOLEAN hdmi_cec_control_state)
{
    return GetInstance<AppEngine_hdmicecMock>()
        .APIHDMICECControl(hdmi_cec_control_type, hdmi_cec_control_state);
}

}
