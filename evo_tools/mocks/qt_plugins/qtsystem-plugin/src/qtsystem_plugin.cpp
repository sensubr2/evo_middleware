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
 *
 *
 * @Author - Rohan Alli
 * @Created date - 25-04-2025
 *
 * @brief This file contains the Mocks for qtsystem_plugin Platform API's.
    It uses Unique class object to handle C to CPP call transition.
 */


#include "qtsystem_pluginMock.h"

#ifdef __cplusplus
extern "C" {
#endif
    ePlatformSystem_Status PLATFORM_getCommercialIconInfo(
            COMMERCIAL_ICON_INFO *commercial_icon_info)
    {
        return (GetInstance<Qt_PluginsSystemPlatformApiMock>().
            PLATFORM_getCommercialIconInfo(commercial_icon_info));
    }
    ePlatformSystem_Status PLATFORM_isAppLaunchAllowed(bool *is_allowed,
        ePlatformOttAppDenialReason *reason,
        const char* app_name)
    {
    return (GetInstance<Qt_PluginsSystemPlatformApiMock>().
        PLATFORM_isAppLaunchAllowed(is_allowed,reason,app_name));
    }
    ePlatformSystem_Status PLATFORM_sendApplaunchFailureEvent(const char* msg)
    {
        return(GetInstance<Qt_PluginsSystemPlatformApiMock>().
            PLATFORM_sendApplaunchFailureEvent(msg));
    }

    ePlatformSystem_Status PLATFORM_getAutostandbySettings(unsigned char *mode,
        unsigned short int *startTime, unsigned short int *endTime,
        unsigned short int *inactivePeriod, unsigned char *warningPeriod)
    {
        return (GetInstance<Qt_PluginsSystemPlatformApiMock>().
            PLATFORM_getAutostandbySettings(mode, startTime, endTime, inactivePeriod, warningPeriod));
    }

    ePlatformSystem_Status PLATFORM_getFrontEndSignalInfo(unsigned char *is_tuner_locked,
        unsigned char *sig_strength, unsigned char *sig_margin, unsigned short int *cnr)
    {
        return (GetInstance<Qt_PluginsSystemPlatformApiMock>().
            PLATFORM_getFrontEndSignalInfo(is_tuner_locked, sig_strength, sig_margin, cnr));
    }

    void PLATFORM_setAutostandbySettings(unsigned char mode, unsigned short int startTime,
        unsigned short int endTime, unsigned short int inactivePeriod, unsigned char warningPeriod)
    {
        (GetInstance<Qt_PluginsSystemPlatformApiMock>().
            PLATFORM_setAutostandbySettings(mode, startTime, endTime, inactivePeriod, warningPeriod));
    }

    void PLATFORM_setStandby(int powerState)
    {
        (GetInstance<Qt_PluginsSystemPlatformApiMock>().
            PLATFORM_setStandby(powerState));
    }

    int PLATFORM_getStandby()
    {
        return (GetInstance<Qt_PluginsSystemPlatformApiMock>(). PLATFORM_getStandby());
    }

    void PLATFORM_clearBroadcasterNetworkTuneTimer()
    {
        (GetInstance<Qt_PluginsSystemPlatformApiMock>().
            PLATFORM_clearBroadcasterNetworkTuneTimer());
    }

#ifdef __cplusplus
    }
#endif
