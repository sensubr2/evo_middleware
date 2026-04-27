/*
 * Copyright (c) Synamedia Limited 2026
 *
 * P R O P R I E T A R Y & C O N F I D E N T I A L
 */

#include "nathdmicecMock.h"

extern "C" {

STATUS ENGAPIHdmiCecIsEnabled(BOOLEAN *cec_enable)
{
    return GetInstance<epgEngine_nathdmicecMock>().ENGAPIHdmiCecIsEnabled(
        cec_enable);
}

STATUS ENGAPIHdmiCecEnable(BOOLEAN cec_enable)
{
    return GetInstance<epgEngine_nathdmicecMock>().ENGAPIHdmiCecEnable(
        cec_enable);
}

STATUS ENGAPIHdmiCecIsOneTouchPlayEnabled(BOOLEAN *one_touch_play_enable)
{
    return GetInstance<epgEngine_nathdmicecMock>()
        .ENGAPIHdmiCecIsOneTouchPlayEnabled(one_touch_play_enable);
}

STATUS ENGAPIHdmiCecOneTouchPlayEnable(BOOLEAN one_touch_play_enable)
{
    return GetInstance<epgEngine_nathdmicecMock>()
        .ENGAPIHdmiCecOneTouchPlayEnable(one_touch_play_enable);
}

}
