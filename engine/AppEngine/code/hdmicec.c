/******************************************************************************
 *  Copyright (c) 2026 Synamedia. All rights reserved.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in Synamedia. Without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  AppEngine
 *  Task/Module Name    :  HDMI CEC Module
 *  File Name           :  hdmicec.c
 *  Author              :
 *  Originated          :
 *
 ******************************************************************************/

#ifdef FEATURE_HDMI_CEC_SUPPORT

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

#if (defined _DEBUG || defined WIN32)
    #define EPGE_DBG(params)   EPGE_HDMI_CEC_DBG(params)
#else
    #define EPGE_DBG(params)
#endif

/* Module-level cached CEC configuration */
static HDMI_CEC_CONFIG f_hdmi_cec_config = {0};

/******************************************************************************
*
*  Function Name : ShouldSuppressCecOnBoot
*  Description   : Determines whether CEC should be suppressed in SHIM during
*                  boot based on reboot reason, startup mode and deployment
*                  config.
*
*  Parameters    : reboot_reason - persisted periodic reboot reason
*                  startup_mode  - startup operating mode
*  Returns       : TRUE if suppression is required, FALSE otherwise.
*
******************************************************************************/
static BOOLEAN ShouldSuppressCecOnBoot(
    PERIODIC_REBOOT_REASON reboot_reason,
    OPERATING_MODES startup_mode)
{
    return ((reboot_reason != PERIODIC_REBOOT_REASON_PASSIVE_STANDBY) &&
            (startup_mode == NORMAL_MODE) &&
            (f_hdmi_cec_config.hdmi_cec_on_bootup_enable == FALSE));
}

/******************************************************************************
*
*  Function Name : ENGAPIHdmiCecIsEnabled
*  Description   : Returns the current CEC master enable state from the
*                  module-level cached configuration (f_hdmi_cec_config).
*
*  Parameters    : cec_enable - _out_ pointer to BOOLEAN receiving current
*                               enable state
*  Returns       : OK on success, ERROR on NULL parameter.
*
******************************************************************************/
STATUS ENGAPIHdmiCecIsEnabled(_out_ BOOLEAN *cec_enable)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIHdmiCecIsEnabled"));

    do
    {
        if (cec_enable == NULL)
        {
            EPGE_ERROR_DBG(("ENGAPIHdmiCecIsEnabled: NULL parameter"));
            break;
        }

        *cec_enable = f_hdmi_cec_config.hdmi_cec_enable;
        EPGE_HDMI_CEC_DBG(("ENGAPIHdmiCecIsEnabled: cec_enable[%d]",
            (UBYTE)*cec_enable));
        status = OK;
        EPGE_DBG(("ENGAPIHdmiCecIsEnabled: status[%d]", status));
    } while (FALSE);

    EPGE_EXIT_DBG(("ENGAPIHdmiCecIsEnabled status[%d]", status));
    return status;
}

/******************************************************************************
*
*  Function Name : ENGAPIHdmiCecEnable
*  Description   : Sets the CEC master enable state. Reads current NVRAM
*                  settings, modifies the hdmi_cec_enable field, writes back to
*                  NVRAM, and updates the module cache on success.
*
*  Parameters    : cec_enable - _in_ BOOLEAN new enable state
*  Returns       : OK on success, ERROR on failure.
*
******************************************************************************/
STATUS ENGAPIHdmiCecEnable(_in_ BOOLEAN cec_enable)
{
    STATUS status = ERROR;
    STORAGE_NVRAM_HDMI_CEC_SETTINGS cec_settings = {0};

    EPGE_ENTRY_DBG(("ENGAPIHdmiCecEnable cec_enable[%d]",
        (UBYTE)cec_enable));

    status = ENGAPIStorageGetHDMICECSettings(&cec_settings);
    if (status == OK)
    {
        if (cec_settings.cec_enable != (UBYTE)cec_enable)
        {
            cec_settings.cec_enable = cec_enable;
            status = ENGAPIStorageSetHDMICECSettings(&cec_settings);
        }
        else
        {
            status = OK;
            EPGE_DBG(("ENGAPIHdmiCecEnable: no NVRAM write needed"
                " cec_enable[%d]", (UBYTE)cec_enable));
        }

        if (status == OK)
        {
            f_hdmi_cec_config.hdmi_cec_enable = cec_enable;
            EPGE_DBG(("ENGAPIHdmiCecEnable: NVRAM updated"
                " cec_enable[%d]", (UBYTE)cec_enable));

            if (APIHDMICECControl(HDMI_CEC_ENABLE, cec_enable) != OK)
            {
                EPGE_ERROR_DBG(("ENGAPIHdmiCecEnable: APIHDMICECControl failed"));
                status = ERROR;
            }
        }
    }
    EPGE_DBG(("ENGAPIHdmiCecEnable: status[%d]", status));

    EPGE_EXIT_DBG(("ENGAPIHdmiCecEnable status[%d]", status));
    return status;
}

/******************************************************************************
*
*  Function Name : ENGAPIHdmiCecIsOneTouchPlayEnabled
*  Description   : Returns the current One-Touch Play enable state from the
*                  module-level cached configuration (f_hdmi_cec_config).
*
*  Parameters    : one_touch_play_enable - _out_ pointer to BOOLEAN receiving
*                                          current state
*  Returns       : OK on success, ERROR on NULL parameter.
*
******************************************************************************/
STATUS ENGAPIHdmiCecIsOneTouchPlayEnabled(
    _out_ BOOLEAN *one_touch_play_enable)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIHdmiCecIsOneTouchPlayEnabled"));

    do
    {
        if (one_touch_play_enable == NULL)
        {
            EPGE_ERROR_DBG(("ENGAPIHdmiCecIsOneTouchPlayEnabled:"
                " NULL parameter"));
            break;
        }

        *one_touch_play_enable =
            f_hdmi_cec_config.hdmi_cec_one_touch_play_enable;
        EPGE_HDMI_CEC_DBG(("ENGAPIHdmiCecIsOneTouchPlayEnabled:"
            " one_touch_play_enable[%d]",
            (UBYTE)*one_touch_play_enable));
        status = OK;
        EPGE_DBG(("ENGAPIHdmiCecIsOneTouchPlayEnabled: status[%d]", status));
    } while (FALSE);

    EPGE_EXIT_DBG(("ENGAPIHdmiCecIsOneTouchPlayEnabled"
        " status[%d]", status));
    return status;
}

/******************************************************************************
*
*  Function Name : ENGAPIHdmiCecOneTouchPlayEnable
*  Description   : Sets the One-Touch Play enable state. Reads current NVRAM
*                  settings, modifies the cec_one_touch_play_enable field,
*                  writes back to NVRAM, and updates the module cache on
*                  success.
*
*  Parameters    : one_touch_play_enable - _in_ BOOLEAN new enable state
*  Returns       : OK on success, ERROR on failure.
*
******************************************************************************/
STATUS ENGAPIHdmiCecOneTouchPlayEnable(
    _in_ BOOLEAN one_touch_play_enable)
{
    STATUS status = ERROR;
    STORAGE_NVRAM_HDMI_CEC_SETTINGS cec_settings = {0};

    EPGE_ENTRY_DBG(("ENGAPIHdmiCecOneTouchPlayEnable"
        " one_touch_play_enable[%d]", (UBYTE)one_touch_play_enable));

    status = ENGAPIStorageGetHDMICECSettings(&cec_settings);
    if (status == OK)
    {
        if (cec_settings.cec_one_touch_play_enable != (UBYTE)one_touch_play_enable)
        {
            cec_settings.cec_one_touch_play_enable = one_touch_play_enable;
            status = ENGAPIStorageSetHDMICECSettings(&cec_settings);
        }
        else
        {
            status = OK;
            EPGE_DBG(("ENGAPIHdmiCecOneTouchPlayEnable:"
                " no NVRAM write needed one_touch_play_enable[%d]",
                (UBYTE)one_touch_play_enable));
        }

        if (status == OK)
        {
            f_hdmi_cec_config.hdmi_cec_one_touch_play_enable =
                one_touch_play_enable;
            EPGE_DBG(("ENGAPIHdmiCecOneTouchPlayEnable:"
                " NVRAM updated one_touch_play_enable[%d]",
                (UBYTE)one_touch_play_enable));

            if (APIHDMICECControl(HDMI_CEC_ONE_TOUCH_ENABLE,
                                  one_touch_play_enable) != OK)
            {
                EPGE_ERROR_DBG(("ENGAPIHdmiCecOneTouchPlayEnable:"
                    " APIHDMICECControl failed"));
                status = ERROR;
            }
        }
    }
    EPGE_DBG(("ENGAPIHdmiCecOneTouchPlayEnable: status[%d]", status));

    EPGE_EXIT_DBG(("ENGAPIHdmiCecOneTouchPlayEnable"
        " status[%d]", status));
    return status;
}

/******************************************************************************
*
*  Function Name : HDMI_CEC_UpdatePeriodicRebootReasonInNvram
*  Description   : Updates the periodic reboot reason in the NVRAM record.
*                  Reads the current value and writes back only when the
*                  stored reason differs from the requested reason, avoiding
*                  unnecessary NVRAM writes.
*                  Called by PMM with PERIODIC_REBOOT_REASON_PASSIVE_STANDBY
*                  before entering shutdown passive-standby mode.
*
*  Parameters    : reboot_reason - the periodic reboot reason to persist
*  Returns       : OK on success, ERROR on NVRAM read/write failure.
*
******************************************************************************/
STATUS HDMI_CEC_UpdatePeriodicRebootReasonInNvram(
    PERIODIC_REBOOT_REASON reboot_reason)
{
    STATUS status = OK;
    STORAGE_PERIODIC_REBOOT_INFO periodic_reboot_info = {0};

    EPGE_ENTRY_DBG(("HDMI_CEC_UpdatePeriodicRebootReasonInNvram:"
        " reason[%d]", reboot_reason));

    status = STORAGE_API_GetPeriodicRebootInfo(&periodic_reboot_info);
    if ((status == OK) &&
        (periodic_reboot_info.reboot_reason != reboot_reason))
    {
        periodic_reboot_info.reboot_reason = reboot_reason;
        status = STORAGE_API_PutPeriodicRebootInfo(&periodic_reboot_info);
        if (status != OK)
        {
            EPGE_ERROR_DBG(("HDMI_CEC_UpdatePeriodicRebootReasonInNvram:"
                " failed to persist reboot reason[%d]", reboot_reason));
        }
    }

    EPGE_EXIT_DBG(("HDMI_CEC_UpdatePeriodicRebootReasonInNvram"
        " status[%d]", status));
    return status;
}

/******************************************************************************
*
*  Function Name : ENGAPIHdmiCecApplyNvramSettings
*  Description   : Restores the cached NVRAM CEC user preferences to SHIM.
*
*  Parameters    : None
*  Returns       : OK on success, ERROR on failure.
*
******************************************************************************/
STATUS ENGAPIHdmiCecApplyNvramSettings(void)
{
    STATUS status = OK;

    EPGE_ENTRY_DBG(("ENGAPIHdmiCecApplyNvramSettings"));

    if (APIHDMICECControl(HDMI_CEC_ENABLE,
                          f_hdmi_cec_config.hdmi_cec_enable) != OK)
    {
        EPGE_ERROR_DBG(("ENGAPIHdmiCecApplyNvramSettings:"
            " APIHDMICECControl CEC failed"));
        status = ERROR;
    }

    if (APIHDMICECControl(HDMI_CEC_ONE_TOUCH_ENABLE,
                          f_hdmi_cec_config.hdmi_cec_one_touch_play_enable) != OK)
    {
        EPGE_ERROR_DBG(("ENGAPIHdmiCecApplyNvramSettings:"
            " APIHDMICECControl OTP failed"));
        status = ERROR;
    }

    EPGE_HDMI_CEC_DBG(("ENGAPIHdmiCecApplyNvramSettings: restored"
        " cec[%d] otp[%d]",
        (UBYTE)f_hdmi_cec_config.hdmi_cec_enable,
        (UBYTE)f_hdmi_cec_config.hdmi_cec_one_touch_play_enable));

    EPGE_EXIT_DBG(("ENGAPIHdmiCecApplyNvramSettings status[%d]", status));
    return status;
}

/******************************************************************************
*
*  Function Name : HDMI_CEC_Init
*  Description   : Initialises the HDMI CEC module. Reads persisted CEC
*                  settings from NVRAM via ENGAPIStorageGetHDMICECSettings
*                  and stores them in the module-level static cache.
*                  The cec_on_bootup_enable field is read from client config
*                  as it is a static deployment setting not stored in NVRAM.
*                  Reads the periodic reboot reason from NVRAM to detect a
*                  passive-standby wakeup. CEC SHIM suppression (driven by
*                  cec_on_bootup_enable) is skipped on passive-standby wakeup
*                  and on standby startup mode so that the user's NVRAM
*                  preferences are restored to SHIM in those cases. Resets
*                  the reboot reason to PERIODIC_REBOOT_REASON_REGULAR only
*                  when it is currently PERIODIC_REBOOT_REASON_PASSIVE_STANDBY.
*
*  Parameters    : None
*  Returns       : None
*
******************************************************************************/
void HDMI_CEC_Init(void)
{
    STATUS status = ERROR;
    STORAGE_NVRAM_HDMI_CEC_SETTINGS nv_cec = {0};
    HDMI_CEC_CONFIG client_config = {0};
    STORAGE_PERIODIC_REBOOT_INFO periodic_reboot_info = {0};
    PERIODIC_REBOOT_REASON reboot_reason = PERIODIC_REBOOT_REASON_REGULAR;
    OPERATING_MODES startup_mode = NORMAL_MODE;
    EPGE_ENTRY_DBG(("HDMI_CEC_Init"));

    /* Read deployment config first to gate SHIM sync on boot */
    f_hdmi_cec_config.hdmi_cec_on_bootup_enable = TRUE;
    if (OK == CLIENT_GetHdmiCecConfig(&client_config))
    {
        f_hdmi_cec_config.hdmi_cec_on_bootup_enable =
            client_config.hdmi_cec_on_bootup_enable;
        EPGE_HDMI_CEC_DBG(("HDMI_CEC_Init: cec_on_bootup_enable[%d]",
            (UBYTE)f_hdmi_cec_config.hdmi_cec_on_bootup_enable));
    }

    /* Read periodic reboot reason to detect a passive-standby wakeup.
     * CEC suppression is skipped for passive-standby wakeup regardless
     * of cec_on_bootup_enable so that NVRAM preferences are always
     * restored to SHIM in that scenario. */
    if (STORAGE_API_GetPeriodicRebootInfo(&periodic_reboot_info) == OK)
    {
        reboot_reason = periodic_reboot_info.reboot_reason;
        EPGE_HDMI_CEC_DBG(("HDMI_CEC_Init: reboot_reason[%d]"
            " is_passive_standby_wakeup[%d]",
            reboot_reason,
            (UBYTE)(reboot_reason ==
                    PERIODIC_REBOOT_REASON_PASSIVE_STANDBY)));
    }

    if (APIGetStartupOperatingMode(&startup_mode) == OK)
    {
        EPGE_HDMI_CEC_DBG(("HDMI_CEC_Init: startup_mode[%d]", startup_mode));
    }

    /* Read persisted CEC settings from NVRAM */
    status = ENGAPIStorageGetHDMICECSettings(&nv_cec);
    if (status == OK)
    {
        f_hdmi_cec_config.hdmi_cec_enable = nv_cec.cec_enable;
        f_hdmi_cec_config.hdmi_cec_one_touch_play_enable =
            nv_cec.cec_one_touch_play_enable;
        EPGE_HDMI_CEC_DBG(("HDMI_CEC_Init: cec_enable[%d] one_touch_play[%d]",
            (UBYTE)f_hdmi_cec_config.hdmi_cec_enable,
            (UBYTE)f_hdmi_cec_config.hdmi_cec_one_touch_play_enable));

        if (ShouldSuppressCecOnBoot(reboot_reason, startup_mode))
        {
            /* Suppress CEC in SHIM: regular/automatic reboot with boot CEC
             * disabled, confirmed not a passive-standby wakeup, and startup
             * mode is normal */
            EPGE_HDMI_CEC_DBG(("HDMI_CEC_Init: cec_on_bootup_enable=FALSE,"
               " suppressing CEC in SHIM"));
            if (APIHDMICECControl(HDMI_CEC_ENABLE, FALSE) != OK)
            {
                EPGE_ERROR_DBG(("HDMI_CEC_Init: APIHDMICECControl"
                    " suppress CEC failed"));
            }
            if (APIHDMICECControl(HDMI_CEC_ONE_TOUCH_ENABLE, FALSE) != OK)
            {
                EPGE_ERROR_DBG(("HDMI_CEC_Init: APIHDMICECControl"
                    " suppress OTP failed"));
            }
        }
        else
        {
            /* Sync user NVRAM preferences to SHIM:
             * - cec_on_bootup_enable is TRUE, or
             * - waking from passive standby (always restore regardless of
             *   cec_on_bootup_enable), or
             * - startup mode is STANDBY_MODE */
            if (ENGAPIHdmiCecApplyNvramSettings() != OK)
            {
                EPGE_ERROR_DBG(("HDMI_CEC_Init: ENGAPIHdmiCecApplyNvramSettings failed"));
            }
        }
    }
    EPGE_DBG(("HDMI_CEC_Init: ENGAPIStorageGetHDMICECSettings status[%d]",
        status));

    /* Reset passive-standby reboot reason to regular after wakeup.
     * Only write when the current reason is passive-standby to avoid
     * unnecessary NVRAM writes on regular/automatic reboots. */
    if (reboot_reason == PERIODIC_REBOOT_REASON_PASSIVE_STANDBY)
    {
        if (HDMI_CEC_UpdatePeriodicRebootReasonInNvram(
                PERIODIC_REBOOT_REASON_REGULAR) != OK)
        {
            EPGE_ERROR_DBG(("HDMI_CEC_Init:"
                " HDMI_CEC_UpdatePeriodicRebootReasonInNvram reset failed"));
        }
    }

    EPGE_EXIT_DBG(("HDMI_CEC_Init"));
}

#endif /* FEATURE_HDMI_CEC_SUPPORT */
