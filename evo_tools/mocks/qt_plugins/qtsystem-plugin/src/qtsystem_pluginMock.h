#ifndef QTSYSTEM_PLUGIN_MOCK_H
#define QTSYSTEM_PLUGIN_MOCK_H

#include <gtest/gtest.h>
#include <gmock/gmock.h>

#ifdef __cplusplus
extern "C" {
#endif

#include <stdio.h>
#include <stdbool.h>
#include "EvoPlatform.h"


#ifdef __cplusplus
}
#endif
#include "commercial_icon_info.h"
#include "ott_bundle_info.h"
#include "standby.h"
#include "signalquality.h"
#include "broadcaster_network_tune_timer.h"
#include "EvoMockBase.h"

using namespace ::testing;
using namespace stbsystem; // Added namespace stbsystem

const QString APP_IS_ALLOWED = "isAllowed";
const QString APP_DENIAL_REASON = "denialReason";

/** Denial reason */
// Add below defines since these were defined in source file instead of header file.
const QString APP_DENIAL_REASON_UNAUTHORIZED = "UN_AUTHORIZED";
const QString APP_DENIAL_REASON_NON_COMPATIBLE = "NON_COMPATIBLE";
const QString APP_DENIAL_REASON_PROV_NOT_READY = "PROVISION_NOT_READY";
const QString APP_DENIAL_REASON_APP_NOT_AVAILABLE = "APP_NOT_AVAILABLE";
const QString APP_DENIAL_REASON_CA_MSG_INSERT_CARD = "INSERT_CARD";  /*CA EROROR 1*/
const QString APP_DENIAL_REASON_CA_MSG_CARD_INVALID = "CARD_INVALID"; /*CA EROROR 2*/
const QString APP_DENIAL_REASON_CA_MSG_CARD_NOT_AUTHORISED = "CARD_NOT_AUTHORIZED"; /*CA EROROR 6*/
const QString APP_DENIAL_REASON_CA_MSG_CARD_BLACKEDOUT     = "CARD_BLACKEDOUT"; /*CA EROROR 9*/
const QString APP_DENIAL_REASON_CA_MSG_SECURITY_PROBLEM = "SECURITY_PROBLEM";/*CA EROROR 11*/
const QString APP_DENIAL_REASON_CA_MSG_WRONG_VIEWING_CARD = "WRONG_VIEWING_CARD"; /*CA EROROR 14*/
const QString APP_DENIAL_REASON_CA_MSG_USE_NEW_CARD = "USE_NEW_CARD"; /*CA EROROR 16*/
const QString APP_DENIAL_REASON_CA_MSG_SPECIAL = "MSG_SPECIAL"; /* CA EROROR 22 */
const QString APP_DENIAL_REASON_CA_MSG_WRONG_CARD_TYPE = "WRONG_CARD_TYPE"; /* CA EROROR 25 */
const QString APP_DENIAL_REASON_COMMERCIAL_MODE = "COMMERICIAL_MODE";
const QString APP_DENIAL_REASON_PARTIAL_DISCONNECT = "PARTIAL_DISCONNECT";
const QString APP_DENIAL_REASON_SOFTWARE_UPDATE_REQUIRED = "SOFTWARE_UPDATE_REQUIRED";
const QString APP_DENIAL_REASON_APP_NOT_AVAILABLE_SOFTWARE_UPDATE_REQUIRED = "APP_NOT_AVAILABLE_SOFTWARE_UPDATE_REQUIRED";
const QString APP_DENIAL_REASON_INVALID_SYSTEM_TIME = "INVALID_SYSTEM_TIME";
const QString APP_DENIAL_REASON_UNKNOWN = "UNKNOWN";

class Qt_PluginsSystemPlatformApiMock : public EvoModuleMock
{
public:
   virtual ~Qt_PluginsSystemPlatformApiMock() {}

    // Mock methods for external function calls
    MOCK_METHOD(ePlatformSystem_Status,
        PLATFORM_getCommercialIconInfo,(COMMERCIAL_ICON_INFO *commercial_icon_info), ());
    MOCK_METHOD(ePlatformSystem_Status, PLATFORM_isAppLaunchAllowed,(bool *is_allowed,
        ePlatformOttAppDenialReason *reason, const char* app_name),());
    MOCK_METHOD(ePlatformSystem_Status, PLATFORM_sendApplaunchFailureEvent,(const char* msg),());
    MOCK_METHOD(ePlatformSystem_Status, PLATFORM_getAutostandbySettings,(unsigned char *mode,
        unsigned short int *startTime, unsigned short int *endTime, unsigned short int *inactivePeriod,
        unsigned char *warningPeriod),());
    MOCK_METHOD(ePlatformSystem_Status , PLATFORM_getFrontEndSignalInfo,
        (unsigned char *is_tuner_locked, unsigned char *sig_strength, unsigned char *sig_margin,
        unsigned short int *cnr),());
    MOCK_METHOD(void, PLATFORM_setAutostandbySettings,(unsigned char mode,
        unsigned short int startTime, unsigned short int endTime, unsigned short int inactivePeriod,
        unsigned char warningPeriod),());
    MOCK_METHOD(void ,PLATFORM_setStandby,(int powerState),());
    MOCK_METHOD(int ,PLATFORM_getStandby,(),());
    MOCK_METHOD(void, PLATFORM_clearBroadcasterNetworkTuneTimer,(),());
};

#endif // QTSYSTEM_PLUGIN_MOCK_H
