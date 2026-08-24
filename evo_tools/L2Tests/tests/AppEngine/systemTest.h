/*
 * Copyright (c) Synamedia Limited 2026
 *
 * P R O P R I E T A R Y & C O N F I D E N T I A L
 */

#ifndef SYSTEM_TEST_H
#define SYSTEM_TEST_H

#include "core_4_0CommonMock.h"
#include "storage_utilCommonMock.h"
#include "AppEngineCommonMock.h"

#ifdef __cplusplus
extern "C" {
#endif

#include <string.h>

#include "type.h"
#include "device.h"
#include "xtv1_037.h"
#include "apitype.h"
#include "apisvm.h"
#include "apihdtv.h"
#include "storage_api.h"

#ifndef LISTENR_TYPE_HDMI
#define LISTENR_TYPE_HDMI 0x00000000
#endif

#ifndef HDMI_DVI_HOTPLUG_DISCONNECTED
#define HDMI_DVI_HOTPLUG_DISCONNECTED 0x00000001
#endif

typedef STATUS (*HDMIEventHandler)(ULONG listener_type, ULONG event);

void ENGAPISystemRegisterHDMIEventHandler(HDMIEventHandler handler);
STATUS SYSTEM_HDMIEventHandler(_in_ ULONG event, _in_ void *payload);

#ifdef __cplusplus
}
#endif

#include <gmock/gmock.h>
#include <gtest/gtest.h>

class AppEngineSystemMultiMock : public Core_4_0CommonMock,
                                 public storage_utilCommonMock,
                                 public AppEngineCommonMock
{
public:
    AppEngineSystemMultiMock();
    ~AppEngineSystemMultiMock() override;
};

class AppEngineSystemTest : public EvoBaseFixture<AppEngineSystemMultiMock>
{
public:
    void SetUp() override;
    void TearDown() override;

protected:
    Core_4_0CommonMock &GetCoreMock();
    storage_utilCommonMock &GetStorageMock();

    static STATUS CaptureHdmiEvent(ULONG listener_type, ULONG event);

    static ULONG s_callback_count;
    static ULONG s_last_listener_type;
    static ULONG s_last_event;
};

#endif /* SYSTEM_TEST_H */
