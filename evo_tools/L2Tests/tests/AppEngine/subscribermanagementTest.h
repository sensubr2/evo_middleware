/*
 * Copyright (c) Synamedia Limited 2026
 *
 * P R O P R I E T A R Y & C O N F I D E N T I A L
 */

#ifndef SUBSCRIBERMANAGEMENT_TEST_H
#define SUBSCRIBERMANAGEMENT_TEST_H

#include "cmcf_evolutionCommonMock.h"
#include "xtvharm_g4/target/inc/vgc_drm.h"
#include "xtvharm_g4/target/inc/vgc_dsam.h"
#include "mhc_http_wrapperCommonMock.h"
#include "core_4_0CommonMock.h"
#include "Client_CfgCommonMock.h"
#include "casmCommonMock.h"
#include "lpsapi_CommonMock.h"
#include "evo_mdmCommonMock.h"
#include "watermarkCommonMock.h"
#include "MH_NOTIFICATION_SERVICESCommonMock.h"
/* Last: this header #undefs the SafeC macros so the mock methods stay visible. */
#include "ciscosafecCommonMock.h"

extern "C" {
#include "type.h"
#include "apitype.h"
#include "content_util.h"
#include "subscribermanagement.h"
}

#include <gtest/gtest.h>
#include <gmock/gmock.h>

class AppEngineSubscriberManagementMultiMock :
    public Core_4_0CommonMock,
    public core_4_0Client_cfgMock,
    public casmCommonMock,
    public LPS_API_CommonMock,
    public cmcf_evolutionMock,
    public mhc_http_wrapperMock,
    public evo_mdmCommonMock,
    public watermarkCommonMock,
    public MH_NOTIFICATION_SERVICESCommonMock,
    public ciscosafecCommonMock
{
public:
    AppEngineSubscriberManagementMultiMock();
    virtual ~AppEngineSubscriberManagementMultiMock();

private:
    void InstallSafeCPassThroughDefaults();
};

class AppEngineSubscriberManagementTest :
    public EvoBaseFixture<AppEngineSubscriberManagementMultiMock>
{
public:
    void SetUp() override;
    void TearDown() override;

protected:
    Core_4_0CommonMock& GetCoreMock();
    casmCommonMock& GetCasmMock();
    LPS_API_CommonMock& GetLpsMock();
    cmcf_evolutionMock& GetConfigMock();
    mhc_http_wrapperMock& GetHttpMock();
    core_4_0Client_cfgMock& GetClientCfgMock();
    ciscosafecCommonMock& GetSafeCMock();
    void CheckActivationResponse(const char *response, SBS_STATUS expected_status,
                                 const char *expected_code);
    void CheckLoginAuthorityFailure(const char *response,
                                    const char *expected_code,
                                    bool lose_first_post = false);
    void CheckNetworkResponse(bool lose_report_post);
};

#endif /* SUBSCRIBERMANAGEMENT_TEST_H */
