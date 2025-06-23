/*****************************************************************************
*  Copyright (c) 2000  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  AppEngine
*  Task/Module Name    :  PinManager
*  File Name           :  pinman.c
*  Author              :  saravananr
*
*  Description         :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*
******************************************************************************/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef ENABLE_LP64_SUPPORT
#include <stdint.h>
#endif

#include "type.h"
#if API >= 40
#include "xtvtypes.h"
#endif
#include "hditype.h"

#include "xtv1_037.h"

/* Verifier Specific headers */
#include "dverkcm.h"

/* Middleware specific headers */
#include "apitype.h"
#include "apigui.h"
#include "api_cmm.h"
#include "device.h"
#include "apisvm.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apisienq.h"
#include "apimodem.h"
#include "apievent.h"
#include "apigfx.h"
#include "apidld.h"
#include "apicagen.h"
#include "apidlddg.h"
#include "apicontext.h"
#include "appmgr.h"
#include "api_dvci.h"
#include "api_ffs.h"
#include "apirtc.h"
#include "locator.h"

/* Nvram */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* Navigator */
#include "navitypes.h"
#include "parambagtypes.h"
#include "parambagapi.h"
#include "naviapi.h"

/* Girgit */
#include "gimtypes.h"

/* AppEngine specific headers */
#include "appbase.h"
#include "parental.h"
#include "transportstream.h"
#include "istorage.h"
#include "videoguard.h"
#include "diagnostics.h"
#include "dvbsim.h"
#include "favourites.h"
#include "onsim.h"
#include "system.h"
#include "streamstate.h"
#include "remotebook.h"
#include "simonitoring.h"
#include "housekeeping.h"
#include "storage.h"
#include "autofav.h"
#include "epgads.h"
#include "dlna.h"
#include "pinman.h"
#include "clientdef.h"

/* SafeC includes */
#ifdef ENABLE_SAFEC_LIB_SUPPORT
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_str_lib.h"
#endif

#ifdef FEATURE_EMS_TEST_FRAME_WORK
#include "ems_common.h"
#endif /* FEATURE_EMS_TEST_FRAME_WORK */

/* Debug specific headers */
#include "applog.h"

/* Logger Macro*/
#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params)
#else
    #define EPGE_DBG(params)
#endif

#define PIN_INDEX_INVALID                       (0xffff)
#define PIN_TIMER_INTERVAL_TIMER_IN_SEC         (60) /* 60 seconds */

/* KBW Algorithm Specific Macros */
#define PIN_CONTROL_R_MAX_SIZE                  (2)
#define PIN_CONTROL_R1_MAX_SIZE                 (20)
#define PIN_CONTROL_CA_INFO_MAX_NO_DIGITS       (12)
#define PIN_CONTROL_PASS_PHRASE                 ("Copyright * NDS *.%Pass sentence for KBW Adult PinCode#:")

#ifdef ENABLE_LP64_SUPPORT
#define SHORT_TO_MSB(X) (uint32_t)((((X & 0xFF00) >> (8)) | ((X) << (32-(8)))) & 0xffffffffL)
#else
#define SHORT_TO_MSB(X) ((((X & 0xFF00) >> (8)) | ((X) << (32-(8)))) & 0xffffffffL)
#endif
#define SHORT_TO_LSB(X) (X & 0x00FF)

#define BYTES_TO_SHORT(X) (((((X[0]) << (8)) | ((X[0]) >> (32-(8)))) & 0xffffffffL) + X[1])

static PINMAN_CALLBACK f_callback = NULL;
static PINMAN_LEGACY_CALLBACK f_legacy_callback = NULL;
static PIN_USE_CASE_TYPE f_use_case_types[PIN_USE_CASE_TYPE_MAX];

static void ResetPinCount(GENERIC_PIN_TYPE pin_type);
static PIN_CONTROL_TYPE GetPinControlPinTypeFromGeneric(GENERIC_PIN_TYPE pin_type);
static TIMEUTIL_TIMER * GetTimerUtil(GENERIC_PIN_TYPE pin_type);
static STATUS PinTimerCallabck(TIMEUTIL_TIMER *timer);
static void StartPinTimer(GENERIC_PIN_TYPE pin_type, UBYTE time_left);
static void ReducePinLockTime(GENERIC_PIN_TYPE pin_type);
static STATUS ReducePinCountForWrongTry(GENERIC_PIN_TYPE pin_type);
static PIN_CONTROL_ITEM_ID GetSecondaryPinControlPinTypeFromGeneric(GENERIC_PIN_TYPE pin_type);
static STATUS ValidatePin(UBYTE *pin, USHORT pin_length, GENERIC_PIN_TYPE pin_type);
static STATUS GetPinControlNVIndex(PIN_CONTROL_TYPE pin_item_type, USHORT *nv_index);
static STATUS GetSecondaryPinControlNVIndex(PIN_CONTROL_ITEM_ID pin_item_type, USHORT *nv_index);
static STATUS GetPinControlValues(GENERIC_PIN_TYPE pin_type, UBYTE *tries_left, UBYTE *time_left);
static STATUS IsPinLocked(GENERIC_PIN_TYPE pin_type, BOOLEAN *is_locked);
static BOOLEAN IsSecondaryPin(GENERIC_PIN_TYPE pin_type);
static STATUS SetPinControlParams(GENERIC_PIN_TYPE pin_type, USHORT nv_index,
    NVRAM_PIN_CONTROL* pin_control);
static STATUS VerifyKBWAdultPin(UBYTE *pin, USHORT pin_length);
static STATUS VerifyVideoconAutoPin(UBYTE *pin, USHORT pin_length);
static BOOLEAN IsDigitsIdentical(USHORT pin);
static STATUS VerifyAutoPin(UBYTE *pin, USHORT pin_length);

STATUS ENGAPIPinManVerify(_in_ GENERIC_PIN_TYPE pin_type, _in_ UBYTE *pin,
    _in_ USHORT pin_len, _in_ BOOLEAN can_lock)
{
    STATUS status = ERROR;
    STATUS retry_reduce_status = ERROR;
    BOOLEAN is_locked = FALSE;

#ifdef FEATURE_EMS_TEST_FRAME_WORK
    EMS_SRV_MSG             msg={0};
#endif /* FEATURE_EMS_TEST_FRAME_WORK */

    EPGE_ENTRY_DBG(("ENGAPIPinManVerify"));

    EPGE_DBG(("ENGAPIPinManVerify: pin_type[%d] can_lock[%d]", pin_type, can_lock));

    if ((pin == NULL) || (pin_len != NVRAM_MAX_PIN_LENGTH))
    {
        EPGE_ERROR_DBG(("ENGAPIPinManVerify: Invalid Parameter: pin[%p] "
            "pin_len[%d] ", pin, pin_len));
        EPGE_EXIT_DBG(("ENGAPIPinManVerify"));
        return ERROR;
    }

    if (can_lock == TRUE)
    {
        status = IsPinLocked(pin_type, &is_locked);
        if ((status == OK) || (status == PINMAN_STATUS_LOCK_NOT_SUPPORTED))
        {
            if (is_locked == TRUE)
            {
                EPGE_DBG(("ENGAPIPinManVerify: Pin is locked"));
                status = PINMAN_STATUS_PIN_LOCKED;
            }
            else
            {
                status = ValidatePin(pin, pin_len, pin_type);

                if (status == OK)
                {
                    /* If it is valid pin, then reset the pin try count */
                    ResetPinCount(pin_type);
                    EPGE_DBG(("ENGAPIPinManVerify: Pin Validation Success - "
                        "Reset Pin Retry Count"));
                }
                else if (status == PINMAN_STATUS_WRONG_PIN)
                {
                    EPGE_DBG(("ENGAPIPinManVerify: Wrong pin"));
                    retry_reduce_status = ReducePinCountForWrongTry(pin_type);
                    if (retry_reduce_status == PINMAN_STATUS_PIN_LOCKED)
                    {
                        EPGE_DBG(("ENGAPIPinManVerify: Pin is locked on 3rd wrong entry"));
                        status = PINMAN_STATUS_PIN_LOCKED;
                    }
                }
            }
        }
    }
    else
    {
        /* Application wants to bypass the locking feature and use validation */
        status = ValidatePin(pin, pin_len, pin_type);
    }

#ifdef FEATURE_EMS_TEST_FRAME_WORK
    if(EMS_RunLevelState_IsRunning())
    {
        EPGE_DBG(("PIN Request verify status Sending Message to EMS"));
        msg.msg_class =E_EMS_SRV_CLASS_SERVICE_DYNAMIC_STB_EVENT;
        msg.type =E_EMS_SRV_MSG_CLASS_TYPE_PIN_VERIFY_STATUS;
        msg.info.ems_tune_info.lock_verify_status = status;
        EMS_MONITOR_SendMessage(&msg);
    }
#endif /* FEATURE_EMS_TEST_FRAME_WORK */

    EPGE_DBG(("ENGAPIPinManVerify: Verification Status [%d]", status));
    EPGE_EXIT_DBG(("ENGAPIPinManVerify"));

    return status;
}

STATUS ENGAPIPinManIsLocked(_in_ GENERIC_PIN_TYPE pin_type, _out_ BOOLEAN *is_locked)
{
    STATUS status = ERROR;
#ifdef FEATURE_EMS_TEST_FRAME_WORK
    EMS_SRV_MSG             msg={0};
#endif /* FEATURE_EMS_TEST_FRAME_WORK */

    EPGE_ENTRY_DBG(("ENGAPIPinManIsLocked"));

    if (is_locked == NULL)
    {
        EPGE_ERROR_DBG(("ENGAPIPinManIsLocked: Invalid Parameter: is_locked[%p] ", is_locked));
        EPGE_EXIT_DBG(("ENGAPIPinManIsLocked"));
        return ERROR;
    }

    status = IsPinLocked(pin_type, is_locked);

    EPGE_DBG(("ENGAPIPinManIsLocked: pin_type[%d] is_locked[%d] status[%d]",
        pin_type, *is_locked, status));

#ifdef FEATURE_EMS_TEST_FRAME_WORK
    if(EMS_RunLevelState_IsRunning())
    {
        EPGE_DBG(("PIN Request Event Sending Message to EMS"));
        msg.msg_class =E_EMS_SRV_CLASS_SERVICE_DYNAMIC_STB_EVENT;
        msg.type =E_EMS_SRV_MSG_CLASS_TYPE_PIN_LOCK_EVENT;
        EMS_MONITOR_SendMessage(&msg);
    }
#endif /* FEATURE_EMS_TEST_FRAME_WORK */

    EPGE_EXIT_DBG(("ENGAPIPinManIsLocked"));

    return status;
}

STATUS ENGAPIPinManGetTriesLeft(_in_ GENERIC_PIN_TYPE pin_type, _out_ UBYTE *tries)
{
    STATUS status = ERROR;
    PIN_CONTROL_ITEM_ID pin_item_id = PIN_CONTROL_ITEM_ID_MAX;
    UBYTE time_left = 0;

    EPGE_ENTRY_DBG(("ENGAPIPinManGetTriesLeft"));

    if (tries == NULL)
    {
        EPGE_ERROR_DBG(("ENGAPIPinManGetTriesLeft: Invalid Parameter: tries[%p] ", tries));
        EPGE_EXIT_DBG(("ENGAPIPinManGetTriesLeft"));
        return ERROR;
    }

    if (IsSecondaryPin(pin_type) == TRUE)
    {
        pin_item_id = GetSecondaryPinControlPinTypeFromGeneric(pin_type);

        if (pin_item_id < PIN_CONTROL_ITEM_ID_MAX)
        {
            /* Pin is enabled for the project but lock feature is not supported */
            status = PINMAN_STATUS_LOCK_NOT_SUPPORTED;
        }
        else
        {
            /* Pin is not enabled for this project */
            EPGE_ERROR_DBG(("ENGAPIPinManGetTriesLeft: Invalid Pin Type [%d]", pin_type));
            status = PINMAN_STATUS_INVALID_PIN_TYPE;
        }
    }
    else
    {
        status = GetPinControlValues(pin_type, tries, &time_left);
    }

    EPGE_DBG(("ENGAPIPinManGetTriesLeft: pin_type[%d] tries[%d] status[%d]",
        pin_type, *tries, status));

    EPGE_EXIT_DBG(("ENGAPIPinManGetTriesLeft"));

    return status;
}

STATUS ENGAPIPinManGetTimeLeft(_in_ GENERIC_PIN_TYPE pin_type, _out_ UBYTE *time_in_mins)
{
    STATUS status = ERROR;
    PIN_CONTROL_ITEM_ID pin_item_id = PIN_CONTROL_ITEM_ID_MAX;
    UBYTE tries_left = 0;

    EPGE_ENTRY_DBG(("ENGAPIPinManGetTimeLeft"));

    if (time_in_mins == NULL)
    {
        EPGE_ERROR_DBG(("ENGAPIPinManGetTimeLeft: Invalid Parameter: time_in_mins[%p] ", time_in_mins));
        EPGE_EXIT_DBG(("ENGAPIPinManGetTimeLeft"));
        return ERROR;
    }

    if (IsSecondaryPin(pin_type) == TRUE)
    {
        pin_item_id = GetSecondaryPinControlPinTypeFromGeneric(pin_type);

        if (pin_item_id < PIN_CONTROL_ITEM_ID_MAX)
        {
            /* Pin is enabled for the project but lock feature is not supported */
            status = PINMAN_STATUS_LOCK_NOT_SUPPORTED;
        }
        else
        {
            /* Pin is not enabled for this project */
            EPGE_ERROR_DBG(("ENGAPIPinManGetTimeLeft: Invalid Pin Type [%d]", pin_type));
            status = PINMAN_STATUS_INVALID_PIN_TYPE;
        }
    }
    else
    {
        status = GetPinControlValues(pin_type, &tries_left, time_in_mins);
    }

    EPGE_DBG(("ENGAPIPinManGetTimeLeft: pin_type[%d] time_in_mins[%d] status[%d]",
        pin_type, *time_in_mins, status));

    EPGE_EXIT_DBG(("ENGAPIPinManGetTimeLeft"));

    return status;
}

STATUS ENGAPIPinManSetPinEnable(_in_ GENERIC_PIN_TYPE pin_type, _in_ BOOLEAN state)
{
    STATUS status = ERROR;
    UBYTE pin_status = 0;
    UBYTE new_pin_status= 0;
    PIN_CONTROL_ITEM_ID pin_item_id = PIN_CONTROL_ITEM_ID_MAX;

    EPGE_ENTRY_DBG(("ENGAPIPinManSetPinEnable"));

    EPGE_DBG(("ENGAPIPinManSetPinEnable: pin_type[%d] new state[%d]", pin_type, state));

    new_pin_status = (state == TRUE)?(1):(0);

    if (IsSecondaryPin(pin_type) == TRUE)
    {
        pin_item_id = GetSecondaryPinControlPinTypeFromGeneric(pin_type);

        if (pin_item_id < PIN_CONTROL_ITEM_ID_MAX)
        {
            status = ENGAPIStorageGetSecondaryPinControlState(
                pin_item_id, &pin_status);

            EPGE_DBG(("ENGAPIPinManSetPinEnable: "
                "ENGAPIStorageGetSecondaryPinControlState: "
                "pin_item_id[%d] current pin_status[%d] status[%d] ",
                pin_item_id, pin_status, status));
        }
        else
        {
            EPGE_ERROR_DBG(("ENGAPIPinManSetPinEnable: Invalid Pin Type [%d]", pin_type));
            status = PINMAN_STATUS_INVALID_PIN_TYPE;
        }


        if (status == OK)
        {
            if (pin_status != new_pin_status)
            {
                status = ENGAPIStorageSetSecondaryPinControlState(
                    pin_item_id, new_pin_status);
            }
        }
    }
    else if (pin_type == GENERIC_PIN_TYPE_CARD)
    {
        status = STORAGE_GetPasswordStatus(&pin_status);

        EPGE_DBG(("ENGAPIPinManSetPinEnable: STORAGE_GetPasswordStatus: "
            "current pin_status[%d] status[%d]", pin_status, status));
        if (status == OK)
        {
            if (pin_status != new_pin_status)
            {
                status = STORAGE_SetPasswordStatus(new_pin_status);
            }
        }
    }
    else
    {
        EPGE_ERROR_DBG(("ENGAPIPinManSetPinEnable: Invalid Pin Type [%d]", pin_type));
        status = PINMAN_STATUS_INVALID_PIN_TYPE;
    }

    EPGE_EXIT_DBG(("ENGAPIPinManSetPinEnable"));

    return status;
}

STATUS ENGAPIPinManIsPinEnabled(_in_ GENERIC_PIN_TYPE pin_type, _out_ BOOLEAN *state)
{
    STATUS status = ERROR;
    UBYTE pin_status= 1; /* default is enabled */
    PIN_CONTROL_ITEM_ID pin_item_id = PIN_CONTROL_ITEM_ID_MAX;

    EPGE_ENTRY_DBG(("ENGAPIPinManIsPinEnabled"));

    if (state == NULL)
    {
        EPGE_ERROR_DBG(("ENGAPIPinManIsPinEnabled: Invalid Parameter: state[%p] ", state));
        EPGE_EXIT_DBG(("ENGAPIPinManIsPinEnabled"));
        return ERROR;
    }

    *state = FALSE;

    if (IsSecondaryPin(pin_type) == TRUE)
    {
        pin_item_id = GetSecondaryPinControlPinTypeFromGeneric(pin_type);
        if (pin_item_id < PIN_CONTROL_ITEM_ID_MAX)
        {
            status = ENGAPIStorageGetSecondaryPinControlState(
                pin_item_id, &pin_status);
        }
        else
        {
            EPGE_ERROR_DBG(("ENGAPIPinManIsPinEnabled: Invalid Pin Type [%d]", pin_type));
            status = PINMAN_STATUS_INVALID_PIN_TYPE;
        }
    }
    else if (pin_type == GENERIC_PIN_TYPE_CARD)
    {
        status = STORAGE_GetPasswordStatus(&pin_status);
    }
    else
    {
         status = PINMAN_STATUS_INVALID_PIN_TYPE;
    }

    if (status == OK)
    {
        *state = (pin_status == 1)?(TRUE):(FALSE);
    }
    EPGE_DBG(("ENGAPIPinManIsPinEnabled: pin_type[%d] state[%d] status[%d]",
        pin_type, *state, status));

    EPGE_EXIT_DBG(("ENGAPIPinManIsPinEnabled"));

    return status;
}

STATUS ENGAPIPinManSetPinState(_in_ ULONG use_case_type, _in_ BOOLEAN state)
{
    STATUS status = ERROR;
    UBYTE pin_status = 0;

    EPGE_ENTRY_DBG(("ENGAPIPinManSetPinState"));

    EPGE_DBG(("ENGAPIPinManSetPinState: use_case_type[%d] new state[%d]", use_case_type, state));

    pin_status = (state == TRUE) ? (1) : (0);

    status = STORAGE_SetPinStatus(pin_status, use_case_type);

    EPGE_DBG(("ENGAPIPinManSetPinState: status[%d]", status));

    EPGE_EXIT_DBG(("ENGAPIPinManSetPinState"));

    return status;
}

STATUS ENGAPIPinManSetPinUseCaseTypeConfig(_in_ UBYTE max_num_use_case_types, _in_ BYTE *use_case_types)
{
    STATUS status = OK;
    UBYTE use_case_type = PIN_USE_CASE_TYPE_VOD;

    EPGE_ENTRY_DBG(("ENGAPIPinManSetPinUseCaseTypeConfig"));

    if (max_num_use_case_types > PIN_USE_CASE_TYPE_MAX)
    {
        EPGE_DBG("ENGAPIPinManSetPinUseCaseTypeConfig. Invalid use case type");
        return ERROR;
    }

    for (;use_case_type < max_num_use_case_types; use_case_type++)
    {
        f_use_case_types[use_case_type] = use_case_types[use_case_type];
        EPGE_DBG(("ENGAPIPinManSetPinUseCaseTypeConfig: Index[%d] use_case_types[%d] ",use_case_type, f_use_case_types[use_case_type]));
    }

    EPGE_EXIT_DBG(("ENGAPIPinManSetPinUseCaseTypeConfig"));
    return status;
}

STATUS ENGAPIPinManIsPinPoupEnabled(_in_ ULONG use_case_type, _out_ BOOLEAN *state)
{
    STATUS status = ERROR;
    UBYTE pin_status= 1; /* default is enabled */

    EPGE_ENTRY_DBG(("ENGAPIPinManIsPinPoupEnabled"));

    if (state == NULL)
    {
        EPGE_ERROR_DBG(("ENGAPIPinManIsPinPoupEnabled: Invalid Parameter: state[%p] ", state));
        EPGE_EXIT_DBG(("ENGAPIPinManIsPinPoupEnabled"));
        return ERROR;
    }

    *state = FALSE;

    status = STORAGE_GetPinStatus(&pin_status, use_case_type);

    if (status == OK)
    {
        *state = (pin_status == 1)?(TRUE):(FALSE);
    }

    EPGE_DBG(("ENGAPIPinManIsPinPoupEnabled: state[%d] status[%d]", *state, status));

    EPGE_EXIT_DBG(("ENGAPIPinManIsPinPoupEnabled"));

    return status;
}

STATUS ENGAPIPinManRegisterCallback(_in_ PINMAN_CALLBACK clbk)
{
    EPGE_ENTRY_DBG(("ENGAPIPinManRegisterCallback"));
    f_callback = clbk;
    EPGE_EXIT_DBG(("ENGAPIPinManRegisterCallback"));
    return OK;
}

STATUS ENGAPIPinManIsDefaultPasswordChanged(_in_ GENERIC_PIN_TYPE pin_type, _out_ BOOLEAN *is_default)
{
    STATUS status = ERROR;
    PIN_CONTROL_ITEM_ID pin_item_id = PIN_CONTROL_ITEM_ID_MAX;

    EPGE_ENTRY_DBG(("ENGAPIPinManIsDefaultPasswordChanged"));

    if (is_default == NULL)
    {
        EPGE_ERROR_DBG(("ENGAPIPinManIsDefaultPasswordChanged: Invalid "
            "Parameter: is_default[%p] ", is_default));
        EPGE_EXIT_DBG(("ENGAPIPinManIsDefaultPasswordChanged"));
        return ERROR;
    }

    if (IsSecondaryPin(pin_type) == TRUE)
    {
        pin_item_id = GetSecondaryPinControlPinTypeFromGeneric(pin_type);
        if (pin_item_id < PIN_CONTROL_ITEM_ID_MAX)
        {
            *is_default = ENGAPISystemIsDefaultSecondaryPassword(pin_item_id);
            EPGE_DBG(("ENGAPIPinManIsDefaultPasswordChanged: "
                "ENGAPISystemIsDefaultSecondaryPassword: "
                "pin_item_id[%d] *is_default[%d] ", pin_item_id, *is_default));
            status = OK;
        }
        else
        {
            EPGE_ERROR_DBG(("ENGAPIPinManIsDefaultPinChanged: Invalid Pin Type [%d]", pin_type));
            status = PINMAN_STATUS_INVALID_PIN_TYPE;
        }

    }
    else
    {
        EPGE_ERROR_DBG(("ENGAPIPinManIsDefaultPasswordChanged: Invalid Pin Type [%d]", pin_type));
        status = PINMAN_STATUS_INVALID_PIN_TYPE;
    }

    EPGE_DBG(("ENGAPIPinManIsDefaultPasswordChanged: pin_type[%d] is_default[%d] status[%d]",
        pin_type, *is_default, status));

    EPGE_EXIT_DBG(("ENGAPIPinManIsDefaultPasswordChanged"));

    return status;
}

STATUS ENGAPIPinManChangePin(_in_ GENERIC_PIN_TYPE pin_type, _in_ UBYTE *pin,
    _in_ USHORT pin_len)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIPinManChangePin"));

    if ((pin == NULL) || (pin_len != NVRAM_MAX_PIN_LENGTH))
    {
        EPGE_ERROR_DBG(("ENGAPIPinManChangePin: Invalid Parameter: pin[%p] "
            "pin_len[%d] ", pin, pin_len));
        EPGE_EXIT_DBG(("ENGAPIPinManChangePin"));
        return ERROR;
    }

    EPGE_DBG(("ENGAPIPinManChangePin: pin_type[%d] ", pin_type));
    if (IsSecondaryPin(pin_type) == TRUE)
    {
        status = PINMAN_SetSecondaryPassword(pin_type, pin, pin_len);
    }
    else if (pin_type == GENERIC_PIN_TYPE_CARD)
    {
        status = ENGAPIStorageSetPassword(CA_SUPER_USER_ID, pin, pin_len);
        EPGE_DBG(("ENGAPIPinManChangePin: ENGAPIStorageSetPassword: "
            "status[%d]", status));
    }
    else
    {
        EPGE_ERROR_DBG(("ENGAPIPinManChangePin: Invalid Pin Type [%d]", pin_type));
        status = PINMAN_STATUS_INVALID_PIN_TYPE;
    }

    EPGE_EXIT_DBG(("ENGAPIPinManChangePin"));

    return status;

}

STATUS ENGAPIPinManChangePinWithMasterPin(_in_ GENERIC_PIN_TYPE pin_type, _in_ UBYTE *pin,
    _in_ USHORT pin_len)
{
    STATUS status = ERROR;
    EPGE_ENTRY_DBG(("ENGAPIPinManChangePinWithMasterPin"));

    if ((pin == NULL) || (pin_len != NVRAM_MAX_PIN_LENGTH))
    {
        EPGE_ERROR_DBG(("ENGAPIPinManChangePinWithMasterPin: Invalid Parameter: pin[%p] "
            "pin_len[%d] ", pin, pin_len));
        EPGE_EXIT_DBG(("ENGAPIPinManChangePinWithMasterPin"));
        return ERROR;
    }
    EPGE_DBG(("ENGAPIPinManChangePinWithMasterPin: pin_type[%d] ", pin_type));
    if (IsSecondaryPin(pin_type) == TRUE)
    {
        status = PINMAN_SetSecondaryPassword(pin_type, pin, pin_len);
    }
    else if (pin_type == GENERIC_PIN_TYPE_CARD)
    {
        status = ENGAPIStorageSetPasswordWithMasterPin(CA_SUPER_USER_ID, pin, pin_len);
        EPGE_DBG(("ENGAPIStorageSetPasswordWithMasterPin: ENGAPIStorageSetPwdWithMasterPin: "
            "status[%d]", status));
    }
    else
    {
        EPGE_ERROR_DBG(("ENGAPIPinManChangePinWithMasterPin: Invalid Pin Type [%d]", pin_type));
        status = PINMAN_STATUS_INVALID_PIN_TYPE;
    }
    EPGE_EXIT_DBG(("ENGAPIPinManChangePinWithMasterPin"));
    return status;
}

/* Required for EPG backward compatiblity support */
STATUS ENGAPIPinManRegisterLegacyCallback(_in_ PINMAN_LEGACY_CALLBACK clbk)
{
    EPGE_ENTRY_DBG(("ENGAPIPinManRegisterLegacyCallback"));
    f_legacy_callback = clbk;
    EPGE_EXIT_DBG(("ENGAPIPinManRegisterLegacyCallback"));
    return OK;
}

/* Required for EPG backward compatiblity support */
STATUS ENGAPIPinManStartCardPinLegacyTimer(void)
{
    STATUS status = ERROR;
    UBYTE tries_left = 0;
    UBYTE time_left = 0;

    EPGE_ENTRY_DBG(("ENGAPIPinManStartCardPinLegacyTimer"));
    EPGE_DBG(("ENGAPIPinManStartCardPinLegacyTimer: Legacy Start Called for card pin"));
    status = GetPinControlValues(GENERIC_PIN_TYPE_CARD, &tries_left, &time_left);
    if ((status == OK) && (tries_left == 0))
    {
        StartPinTimer(GENERIC_PIN_TYPE_CARD, time_left);
    }
    EPGE_EXIT_DBG(("ENGAPIPinManStartCardPinLegacyTimer"));
    return OK;
}

/******************************************************************************/

void PINMAN_Init(void)
{
    STATUS status = ERROR;
    GENERIC_PIN_TYPE pin_type = GENERIC_PIN_TYPE_CARD;
    UBYTE tries_left = 0;
    UBYTE time_left = 0;
    UBYTE use_case_type = PIN_USE_CASE_TYPE_VOD;

    for ( ; pin_type < GENERIC_PIN_TYPE_MAX; pin_type++)
    {
        status = GetPinControlValues(pin_type, &tries_left, &time_left);
        if ((status == OK) && (tries_left == 0))
        {
            StartPinTimer(pin_type, time_left);
        }
    }

    /* Initialising all the use_case_type with INVALID. use_case_type to be overridden by Application */
    for(; use_case_type < PIN_USE_CASE_TYPE_MAX; use_case_type++)
    {
        f_use_case_types[use_case_type] = PIN_USE_CASE_TYPE_INVALID;
    }
}

STATUS PINMAN_SetSecondaryPassword(_in_ GENERIC_PIN_TYPE pin_type, _in_ UBYTE *pin,
    _in_ USHORT pin_len)
{
    STATUS status = ERROR;
    PIN_CONTROL_ITEM_ID item_id = PIN_CONTROL_ITEM_ID_MAX;

    item_id = GetSecondaryPinControlPinTypeFromGeneric(pin_type);
    if (item_id < PIN_CONTROL_ITEM_ID_MAX)
    {
        status = ENGAPIStorageSetSecondaryPassword(item_id, pin, pin_len);
        EPGE_DBG(("ENGAPIPinManChangePin: ENGAPIStorageSetSecondaryPassword: "
            "item_id[%d] status[%d] ", item_id, status));
    }
    else
    {
        EPGE_ERROR_DBG(("ENGAPIPinManChangePin: Invalid Pin Type [%d]", pin_type));
        status = PINMAN_STATUS_INVALID_PIN_TYPE;
    }
    EPGE_DBG(("ENGAPIPinManChangePin: ENGAPIStorageSetSecondaryPassword: "
        "item_id[%d] status[%d]", item_id, status));

    return status;
}

/*******************************************************************************
*
*  Function Name : Handle the PIN reset EMM
*  Description   :
*  Parameters    :  .In- Payload - contain the complete EMM data
*
*  Returns       : STATUS OK if PIN reset successfully else NOT_OK
*
******************************************************************************/
STATUS PINMAN_HandleResetPinInNvram(UBYTE* payload)
{

    /************************************************
    -------------------------------------------------
    |  PIN reset EMM Payload                        |
    -------------------------------------------------
    | ACTION TYPE | ACTION COUNTER | ACTION DATA    |
    -------------------------------------------------
    | ACTION TYPE : 0x17 (1 byte)                   |
    | ACTION COUNTER : (4 bytes) EMM version        |
    | ACTION DATA : (4 bytes) PIN Code, MSB first   |
    ************************************************/

    ULONG emm_version = 0;
    STATUS status = ERROR;
    USHORT nv_index = 0;
    NVRAM_SECONDARY_PIN_CONTROL nv_pin_config = {0};
    PINCODEOVERLAY pincode = {0};
    ULONG value = 0;
    UBYTE digit = 0;
    int index = 0;

    PIN_CONTROL_ITEM_ID pin_item_id = GetSecondaryPinControlPinTypeFromGeneric(GENERIC_PIN_TYPE_NV_1);

    status = GetSecondaryPinControlNVIndex(pin_item_id, &nv_index);

    if ((status == OK) && (payload != NULL))
    {
        status = STORAGE_GetSecondaryPinControl(&nv_pin_config, nv_index);
        if (status == OK)
        {
            /*skip the action Type*/
            payload++;

            /*calculate the action Counter*/
            emm_version=0;
            for(index=0; index<4; index++)
            {
                emm_version = emm_version << 8;
                emm_version += *payload;
                payload++;
            }
            if(emm_version > nv_pin_config.reset_emm_version)
            {
                nv_pin_config.reset_emm_version = emm_version;

                for(index=0; index<4; index++)
                {
                    /* First BCD digit */
                    digit = (*payload & 0xF0)>>4;
                    value = value*10 + digit;

                    /* Second BCD digit */
                    digit = *payload & 0xF;
                    value = value*10 + digit;
                    payload++;
                }

                pincode.pincode_as_ulong = value;
                pincode.pincode_as_ulong = (ULONG)GET_32BIGEND((UBYTE *)pincode.pincode_as_byte_array);

#ifdef ENABLE_SAFEC_LIB_SUPPORT
                memcpy_s((void*)nv_pin_config.password, NVRAM_MAX_PIN_LENGTH,
                    (void*)pincode.pincode_as_byte_array, NVRAM_MAX_PIN_LENGTH);
#else
                memcpy((void*)nv_pin_config.password,
                    (void*)pincode.pincode_as_byte_array, NVRAM_MAX_PIN_LENGTH);
#endif
                status = STORAGE_API_PutSecondaryPinControl(&nv_pin_config, nv_index);
                if(status != OK)
                {
                    EPGE_ERROR_DBG(("PINMAN_HandleResetPinInNvram: "
                        "PINMAN_HandleResetPinInNvram: status[0x%x]", status));
                }
            }
        }
        else
        {
            EPGE_ERROR_DBG(("PINMAN_HandleResetPinInNvram: "
                "PINMAN_HandleResetPinInNvram: status[0x%x]", status));
        }
    }
    else
    {
        EPGE_ERROR_DBG(("PINMAN_HandleResetPinInNvram: "
            "PINMAN_HandleResetPinInNvram: status[0x%x] payload=%p", status,payload));
    }
    return status;
}


STATUS PINMAN_VerifySecondaryPin(UBYTE *pin, USHORT pin_length, GENERIC_PIN_TYPE pin_type)
{
    STATUS status = ERROR;
    USHORT nv_index = 0;
    NVRAM_SECONDARY_PIN_CONTROL nv_pin_config = {0};
    PINCODEOVERLAY pincode = {0};
    PIN_CONTROL_ITEM_ID pin_item_id = GetSecondaryPinControlPinTypeFromGeneric(pin_type);

    status = GetSecondaryPinControlNVIndex(pin_item_id, &nv_index);

    if (status == OK)
    {
        status = STORAGE_GetSecondaryPinControl(&nv_pin_config, nv_index);
        if (status == OK)
        {
            pincode.pincode_as_ulong =
                (ULONG)atol((const char *)pin);
            pincode.pincode_as_ulong =
                (ULONG)GET_32BIGEND((UBYTE *)pincode.pincode_as_byte_array);

        EPGE_DBG(("PINMAN_VerifySecondaryPin [Nv_Get] Pin[%d:%d:%d:%d] ",
            nv_pin_config.password[0],
            nv_pin_config.password[1],
            nv_pin_config.password[2],
            nv_pin_config.password[3]));

        EPGE_DBG(("PINMAN_VerifySecondaryPin From User Pin[%d:%d:%d:%d] ",
            pincode.pincode_as_byte_array[0],
            pincode.pincode_as_byte_array[1],
            pincode.pincode_as_byte_array[2],
            pincode.pincode_as_byte_array[3]));
            if (memcmp((void*)pincode.pincode_as_byte_array,
                       (void*)nv_pin_config.password, NVRAM_MAX_PIN_LENGTH)==0)
            {
                EPGE_DBG(("VerifySecondaryPin: Correct Entry"));
                status = OK;
            }
            else
            {
                EPGE_DBG(("VerifySecondaryPin: Wrong Entry"));
                status = PINMAN_STATUS_WRONG_PIN;
            }
        }
        else
        {
            EPGE_ERROR_DBG(("VerifySecondaryPin: "
                "STORAGE_GetSecondaryPinControl: status[0x%x]", status));
        }
    }

    return status;
}

BOOLEAN PINMAN_GetVODPinEnabledStatus(void)
{
    STATUS status = ERROR;
    BOOLEAN is_enabled = FALSE;
    UBYTE pin_status = 0;

    if(f_use_case_types[PIN_USE_CASE_TYPE_VOD] != PIN_USE_CASE_TYPE_INVALID)
    {
        status = STORAGE_GetPinStatus(&pin_status, f_use_case_types[PIN_USE_CASE_TYPE_VOD]);
        if ((OK == status) && (pin_status == 1))
        {
            is_enabled = TRUE;
        }
    }
    else
    {
        EPGE_DBG("PINMAN_GetVODPinEnabledStatus: use_case_type [PIN_USE_CASE_TYPE_VOD] not overridden "
                 "by Application. Use PinManager.setPinUseCaseTypeConfig(pinUseCaseTable) to override");
    }
    EPGE_DBG(("PINMAN_GetVODPinEnabledStatus: status[%d] is_enabled[%d]",
            status, is_enabled));
    return is_enabled;
}

/******************************************************************************/

static void ResetPinCount(GENERIC_PIN_TYPE pin_type)
{
    STATUS status = ERROR;
    PIN_CONTROL_TYPE pin_control_type = PIN_TYPE_MAX;
    USHORT nv_index = 0;
    NVRAM_PIN_CONTROL pin_control = {0};
    UBYTE default_tries_left = 0;
    UBYTE default_time_left = 0;

    if (IsSecondaryPin(pin_type) == FALSE)
    {
        pin_control_type = GetPinControlPinTypeFromGeneric(pin_type);
        status = GetPinControlNVIndex(pin_control_type, &nv_index);
        if (status == OK)
        {
            status = STORAGE_GetPinControl(nv_index, &pin_control);
            if (status != OK)
            {
                EPGE_ERROR_DBG(("ResetPinCount: STORAGE_GetPinControl: status[0x%x]", status));
            }
        }

        if (status == OK)
        {
            status = CLIENT_GetDefaultPinControl(&default_tries_left, &default_time_left);
            if (status != OK)
            {
                EPGE_ERROR_DBG(("ResetPinCount: CLIENT_GetDefaultPinControl: "
                    "status[0x%x]", status));
            }
        }

        if (status == OK)
        {
            if ((pin_control.num_tries_left != default_tries_left) ||
                (pin_control.num_time_left != default_time_left))
            {
                EPGE_DBG(("ResetPinCount: Pin Type [%d]'s values are reset", pin_type));
                pin_control.num_tries_left = default_tries_left;
                pin_control.num_time_left = default_time_left;
                status = SetPinControlParams(pin_type, nv_index, &pin_control);
            }
        }
    }
}

static PIN_CONTROL_TYPE GetPinControlPinTypeFromGeneric(GENERIC_PIN_TYPE pin_type)
{
    PIN_CONTROL_TYPE pin_control_type = PIN_TYPE_MAX;

    if (pin_type == GENERIC_PIN_TYPE_CARD)
    {
        pin_control_type = PIN_TYPE_CARD;
    }
    else if (pin_type == GENERIC_PIN_TYPE_AUTO)
    {
        pin_control_type = PIN_TYPE_ADULT;
    }

    return pin_control_type;
}


static TIMEUTIL_TIMER * GetTimerUtil(GENERIC_PIN_TYPE pin_type)
{
    static TIMEUTIL_TIMER card_timer = {0};
    static TIMEUTIL_TIMER auto_timer = {0};

    TIMEUTIL_TIMER *return_timer = NULL;

    if (pin_type == GENERIC_PIN_TYPE_CARD)
    {
        return_timer = &card_timer;
    }
    else if (pin_type == GENERIC_PIN_TYPE_AUTO)
    {
        return_timer = &auto_timer;
    }

    return return_timer;
}

static STATUS PinTimerCallabck(TIMEUTIL_TIMER *timer)
{
    GENERIC_PIN_TYPE pin_type = GENERIC_PIN_TYPE_MAX;
    ULONG pin_user_data = 0;

    if (timer != NULL)
    {
        /* Direct conversion of void* to enum results in compilation error
           in ARM target, so copying void* to ULONG and then to eum */
        pin_user_data = (ULONG)timer->userdata;
        pin_type = (GENERIC_PIN_TYPE)pin_user_data;
        EPGE_DBG(("PinTimerCallabck: Timer Expired for pin [%d] ", pin_type));
        ReducePinLockTime(pin_type);
    }

    return OK;
}

static void StartPinTimer(GENERIC_PIN_TYPE pin_type, UBYTE time_left)
{
     TIMEUTIL_TIMER *timer = NULL;

    if (IsSecondaryPin( pin_type) == FALSE)
    {
        if (time_left == 0)
        {
            /* Cannot happen, this is a safe condition */
            ResetPinCount(pin_type);
        }
        else
        {
            timer = GetTimerUtil(pin_type);
            if (timer != NULL)
            {
                timer->delay = PIN_TIMER_INTERVAL_TIMER_IN_SEC;
                timer->timer_proc = PinTimerCallabck;
                timer->userdata = (void*)pin_type;
                TIMEUTIL_SetTimer(timer);
            }
        }
    }
}

static void ReducePinLockTime(GENERIC_PIN_TYPE pin_type)
{
    STATUS status = PINMAN_STATUS_WRONG_PIN;
    PIN_CONTROL_TYPE pin_control_type = PIN_TYPE_MAX;
    NVRAM_PIN_CONTROL pin_control = {0};
    USHORT nv_index = 0;
    PIN_STATE_UPDATE state = PIN_STATE_UPDATE_NONE;
    UBYTE legacy_time_to_notify = 0;

    if (IsSecondaryPin(pin_type) == FALSE)
    {
        pin_control_type = GetPinControlPinTypeFromGeneric(pin_type);
        status = GetPinControlNVIndex(pin_control_type, &nv_index);

        if (status == OK)
        {
            status = STORAGE_GetPinControl(nv_index,  &pin_control);
            if (status != OK)
            {
                EPGE_ERROR_DBG(("ReducePinLockTime: STORAGE_GetPinControl: status[0x%x]", status));
            }
        }

        if (status == OK)
        {
            pin_control.num_time_left--;
            legacy_time_to_notify = pin_control.num_time_left;
            if (pin_control.num_time_left == 0)
            {
                /* Notify and Reset */
                EPGE_DBG(("ReducePinLockTime: Lock Timer expired, pin [%d] is "
                    "unlocked for application", pin_type));
                state = PIN_STATE_UPDATE_UNLOCKED;
                CLIENT_GetDefaultPinControl(&pin_control.num_tries_left,
                    &pin_control.num_time_left);
            }
            else
            {
                EPGE_DBG(("ReducePinLockTime: Lock Timer interval expired - "
                    "Remaining Time [%d]", pin_control.num_time_left));
                state = PIN_STATE_UPDATE_INTERVAL_EXPIRED;
                StartPinTimer(pin_type, pin_control.num_time_left);
            }

            /* As per legacy implementation, the callback should be given before
               updating the NVRAM with the new time values and it is applicable
               only for card pin */
            if ((f_legacy_callback != NULL) && (pin_type == GENERIC_PIN_TYPE_CARD))
            {
                EPGE_DBG(("ReducePinLockTime: Notify EPG (legacy callback): time left[%d]",
                    legacy_time_to_notify));
                f_legacy_callback(legacy_time_to_notify);
            }

            status = SetPinControlParams(pin_type, nv_index, &pin_control);
            if (status == OK)
            {
                if (f_callback != NULL)
                {
                    EPGE_DBG(("ReducePinLockTime: Notify EPG: pin_type[%d] "
                        "state[%d] time left[%d]",
                        pin_type, state, pin_control.num_time_left));
                    f_callback(pin_type, state);
                }
            }
        }
    }
}

static STATUS ReducePinCountForWrongTry(GENERIC_PIN_TYPE pin_type)
{
    STATUS status = PINMAN_STATUS_WRONG_PIN;
    PIN_CONTROL_TYPE pin_control_type = PIN_TYPE_CARD;
    NVRAM_PIN_CONTROL pin_control = {0};
    USHORT nv_index = 0;

    if (IsSecondaryPin(pin_type) == TRUE)
    {
        /* Lock is not supported for secondary pin, so always keep it as
           wrong pin */
        status = PINMAN_STATUS_WRONG_PIN;
    }
    else
    {
        pin_control_type = GetPinControlPinTypeFromGeneric(pin_type);
        status = GetPinControlNVIndex(pin_control_type, &nv_index);

        if (status == OK)
        {
            status = STORAGE_GetPinControl(nv_index,  &pin_control);
            if (status != OK)
            {
                EPGE_ERROR_DBG(("ReducePinCountForWrongTry: STORAGE_GetPinControl:"
                    " status[0x%x]", status));
            }
        }

        if (status == OK)
        {
            pin_control.num_tries_left--;
            status = SetPinControlParams(pin_type, nv_index, &pin_control);
            if (pin_control.num_tries_left == 0)
            {
                StartPinTimer(pin_type, pin_control.num_time_left);
                status = PINMAN_STATUS_PIN_LOCKED;
                EPGE_DBG(("ReducePinCountForWrongTry: Pin is locked"));
            }
        }
    }

    return status;
}

static PIN_CONTROL_ITEM_ID GetSecondaryPinControlPinTypeFromGeneric(GENERIC_PIN_TYPE pin_type)
{
    STATUS status = ERROR;
    USHORT pin_index = PIN_INDEX_INVALID;
    PIN_CONTROL_ITEM_ID pin_item_id = PIN_CONTROL_ITEM_ID_MAX;
    USHORT no_of_items = 0;
    PIN_CONTROL_ITEM_ID *item_type = NULL;

    /* Get the application value of the pin type and map it to the array index
       in the NVRAM. With this NV_1 can be used for both the types of pins
       STB_PIN (for KBW) and EXPLICIT_PIN (for GET) */
    if (pin_type == GENERIC_PIN_TYPE_NV_1)
    {
        pin_index = 0;
    }
    else if (pin_type == GENERIC_PIN_TYPE_NV_2)
    {
        pin_index = 1;
    }

    if (pin_index != PIN_INDEX_INVALID)
    {
        status = CLIENT_GetSecondaryPinControlItemOrder(&no_of_items, (void**)&item_type);

        if (status == OK)
        {
            if (pin_index < no_of_items)
            {
                pin_item_id = item_type[pin_index];
            }
        }
        else
        {
            EPGE_ERROR_DBG(("GetSecondaryPinControlPinTypeFromGeneric: "
                "CLIENT_GetSecondaryPinControlItemOrder: status[0x%x]", status));
        }
    }

    return pin_item_id;
}

static STATUS VerifyAutoPin(UBYTE *pin, USHORT pin_length)
{
    STATUS status = ERROR;
    USHORT algo_id = AUTO_GEN_PIN_ALGO_NONE;

    algo_id = CLIENT_GetAutoGeneratedPinAlgorithmId();

    if (algo_id == AUTO_GEN_PIN_ALGO_KBW)
    {
        EPGE_DBG(("VerifyAutoPin: KBW Auto Generated Pin Algorithm Enabled"));
        status = VerifyKBWAdultPin(pin, pin_length);
    }
    else if (algo_id == AUTO_GEN_PIN_ALGO_VIDEOCON)
    {
        status = VerifyVideoconAutoPin(pin, pin_length);
    }
    else
    {
        EPGE_DBG(("VerifyAutoPin: No Auto Generated Pin Algo - Check Client Config"));
        status = PINMAN_STATUS_INVALID_PIN_TYPE;
    }

    return status;
}

static STATUS ValidatePin(UBYTE *pin, USHORT pin_length, GENERIC_PIN_TYPE pin_type)
{
    STATUS status = ERROR;

    if (pin_type == GENERIC_PIN_TYPE_CARD)
    {
        status = ENGAPIVideoguardVerifyPassword(CA_SUPER_USER_ID, pin, pin_length);
        if (status == ILLEGAL_PARAMETER)
        {
            /* Convert to status to the local staus */
            status = PINMAN_STATUS_WRONG_PIN;
            EPGE_DBG(("ValidatePin: ENGAPIVideoguardVerifyPassword: Wrong Pin"));
        }
    }
    else if (pin_type == GENERIC_PIN_TYPE_AUTO)
    {
        status = VerifyAutoPin(pin, pin_length);
    }
    else if (IsSecondaryPin(pin_type) == TRUE)
    {
        status = PINMAN_VerifySecondaryPin(pin, pin_length, pin_type);
    }
    else
    {
        EPGE_DBG(("ValidatePin: Invalid Pin Type[%d] ", pin_type));
        status = PINMAN_STATUS_INVALID_PIN_TYPE;
    }

    return status;
}

static STATUS GetPinControlNVIndex(PIN_CONTROL_TYPE pin_item_type, USHORT *nv_index)
{
    STATUS status = ERROR;
    USHORT no_of_items = 0;
    USHORT counter = 0;
    PIN_CONTROL_TYPE *item_type = NULL;
    UBYTE tries_left = 0, time_left = 0;

    status = CLIENT_GetDefaultPinControl(&tries_left, &time_left);
    if (status == OK)
    {
        status = CLIENT_GetPinControlTypeOrder(&no_of_items, (void**)&item_type);
        if (status == OK)
        {
            status = PINMAN_STATUS_INVALID_PIN_TYPE;
            for (counter = 0; counter < no_of_items; counter++)
            {
                if (item_type[counter] == pin_item_type)
                {
                    status = OK;
                    *nv_index = counter;
                    break;
                }
            }

            /* Only Debug */
            if (status == PINMAN_STATUS_INVALID_PIN_TYPE)
            {
                EPGE_DBG(("GetPinControlNVIndex: pin_item_type[%d]  is not defined"
                    " in client config ", pin_item_type));
            }
        }
        else
        {
            EPGE_DBG(("GetPinControlNVIndex: Client Config (CLIENT_PIN_CONTROL_TYPE_ORDER)"
                "for Pin type order not defined "));
            status = PINMAN_STATUS_INVALID_PIN_TYPE;
        }
    }
    else
    {
        EPGE_DBG(("GetPinControlNVIndex: Client Config (CLIENT_DEFAULT_PIN_CONTROL)"
            "for default values not defined. So Lock is not supported "));
        status = PINMAN_STATUS_LOCK_NOT_SUPPORTED;
    }
    return status;
}

static STATUS GetSecondaryPinControlNVIndex(PIN_CONTROL_ITEM_ID pin_item_type, USHORT *nv_index)
{
    STATUS status = ERROR;
    USHORT no_of_items = 0;
    USHORT counter = 0;
    PIN_CONTROL_ITEM_ID *item_type = NULL;

    status = CLIENT_GetSecondaryPinControlItemOrder(&no_of_items, (void**)&item_type);
    if (status == OK)
    {
        status = PINMAN_STATUS_INVALID_PIN_TYPE;
        for (counter = 0; counter < no_of_items; counter++)
        {
            if (item_type[counter] == pin_item_type)
            {
                status = OK;
                *nv_index = counter;
                break;
            }
        }
        /* Only Debug */
        if (status == PINMAN_STATUS_INVALID_PIN_TYPE)
        {
            EPGE_DBG(("GetSecondaryPinControlNVIndex: pin_item_type[%d]  is not"
                " defined in client config ", pin_item_type));
        }
    }
    else
    {
        EPGE_DBG(("GetSecondaryPinControlNVIndex: Client Config "
            "(CLIENT_SECONDARY_PIN_CONTROL_ITEM_ORDER) for secondary pin type"
            " order is not defined"));
        status = PINMAN_STATUS_INVALID_PIN_TYPE;
    }

    return status;
}

static STATUS GetPinControlValues(GENERIC_PIN_TYPE pin_type, UBYTE *tries_left, UBYTE *time_left)
{
    STATUS status = ERROR;
    USHORT nv_index = 0;
    NVRAM_PIN_CONTROL pin_control = {0};
    GCA_STATUS gca_status = GCA_NOT_SUPPORTED;
    UBYTE default_tries_left = 0;
    UBYTE default_time_left = 0;

    if (pin_type == GENERIC_PIN_TYPE_CARD)
    {
        /* For Card pin, the lock params can be stored either in NVRAM or in
           card depends on the project requirement */
        status = GetPinControlNVIndex(PIN_TYPE_CARD, &nv_index);
        if (status == OK)
        {
            status = STORAGE_GetPinControl(nv_index, &pin_control);
            if (status == OK)
            {
                *tries_left = pin_control.num_tries_left;
                *time_left = pin_control.num_time_left;
            }
            else
            {
                EPGE_ERROR_DBG(("GetPinControlValues: STORAGE_GetPinControl: status[0x%x]", status));
            }
        }
        else if ((status == PINMAN_STATUS_LOCK_NOT_SUPPORTED) ||
                 (status == PINMAN_STATUS_INVALID_PIN_TYPE))
        {
            /* Get the information from CASM */
            status = CLIENT_GetDefaultPinControl(&default_tries_left, &default_time_left);
            gca_status = APICaGetNumPinTriesLeft(tries_left);
            if ((status == OK) && (gca_status == OK))
            {
                status = OK;
            }
            else
            {
                EPGE_ERROR_DBG(("GetPinControlValues: APICaGetNumPinTriesLeft: "
                    "gca_status[0x%x] status[0x%x]", gca_status, status));
                status = PINMAN_STATUS_LOCK_NOT_SUPPORTED;
            }
        }
    }
    else if (pin_type == GENERIC_PIN_TYPE_AUTO)
    {
        status = GetPinControlNVIndex(PIN_TYPE_ADULT, &nv_index);
        if (status == OK)
        {
            status = STORAGE_GetPinControl(nv_index, &pin_control);
            if (status == OK)
            {
                *tries_left = pin_control.num_tries_left;
                *time_left = pin_control.num_time_left;
            }
            else
            {
                EPGE_ERROR_DBG(("GetPinControlValues: STORAGE_GetPinControl: status[0x%x]", status));
            }
        }
    }
    else
    {
        EPGE_DBG(("GetPinControlValues: Invalid Pin Type[%d] ", pin_type));
        status = PINMAN_STATUS_INVALID_PIN_TYPE;
    }
    return status;
}

static STATUS IsPinLocked(GENERIC_PIN_TYPE pin_type, BOOLEAN *is_locked)
{
    STATUS status = ERROR;
    UBYTE tries_left = 0;
    UBYTE time_left = 0;
    PIN_CONTROL_ITEM_ID pin_item_id = PIN_CONTROL_ITEM_ID_MAX;

    *is_locked = FALSE;

    if (IsSecondaryPin(pin_type) == TRUE)
    {
        pin_item_id = GetSecondaryPinControlPinTypeFromGeneric(pin_type);

        if (pin_item_id < PIN_CONTROL_ITEM_ID_MAX)
        {
            status = PINMAN_STATUS_LOCK_NOT_SUPPORTED;
        }
        else
        {
            status = PINMAN_STATUS_INVALID_PIN_TYPE;
        }
        EPGE_DBG(("IsPinLocked: Secondary Pin is not supported for lock feature"));
    }
    else
    {
        status = GetPinControlValues(pin_type, &tries_left, &time_left);
        EPGE_DBG(("IsPinLocked: tries_left[%d] status[%d] ", tries_left, status));
        if (status == OK)
        {
            if (tries_left == 0)
            {
                *is_locked = TRUE;
            }
        }
        else if (status == PINMAN_STATUS_INVALID_PIN_TYPE)
        {
            /* Card Pin is always supported by the project but lock feature can
               be enabled or disabled
               Auto pin will be enabled based on the project (as of current
               requirement, auto pin will be enabled along with lock feature,
               but this can be changed in future)
               Logic here should be
               Card Pin - Return Lock Not supporeted if pin is invalid
               Auto Pin - Return invalid pin */

            if (pin_type == GENERIC_PIN_TYPE_CARD)
            {
                status = PINMAN_STATUS_LOCK_NOT_SUPPORTED;
            }
        }
    }

    return status;
}

static BOOLEAN IsSecondaryPin(GENERIC_PIN_TYPE pin_type)
{
    BOOLEAN is_secondary = FALSE;

    if ((pin_type == GENERIC_PIN_TYPE_CARD) ||
        (pin_type == GENERIC_PIN_TYPE_AUTO))
    {
        is_secondary = FALSE;
    }
    else
    {
        is_secondary = TRUE;
    }
    return is_secondary;
}

static STATUS SetPinControlParams(GENERIC_PIN_TYPE pin_type, USHORT nv_index,
    NVRAM_PIN_CONTROL* pin_control)
{
    STATUS status = ERROR;
    GCA_STATUS gca_status = GCA_NOT_SUPPORTED;

    status = STORAGE_PutPinControl(nv_index, pin_control);

    if (status != OK)
    {
        EPGE_ERROR_DBG(("SetPinControlParams: STORAGE_PutPinControl: status[0x%x] ", status));
    }

    /* Keeping legacy implementation, whenever NVRAM is updated, set it with
     * verifier also
     */
    if ((pin_type == GENERIC_PIN_TYPE_CARD) && (status == OK))
    {
        gca_status = APICaSetSafetyPreferences((USHORT)CA_SAFETY_PREFERENCE_FLAG,
            pin_control->num_tries_left, (pin_control->num_time_left * SECONDS_PER_MINUTE));
        EPGE_DBG(("SetPinControlParams: APICaSetSafetyPreferences: gca_status[%d]", gca_status));
    }

    return status;
}


static STATUS VerifyKBWAdultPin(UBYTE *pin, USHORT pin_length)
{
    STATUS status = ERROR;
    DIAGNOSTICS_CA diagnostics = {0};
    UBYTE smart_card_id[PIN_CONTROL_CA_INFO_MAX_NO_DIGITS] = {'\0'};
    USHORT password_length    = 0;
    USHORT smartcard_length    = 0;
    USHORT hash_data_length    = 0;
    USHORT bytes_to_short = 0;
    USHORT adult_pin_code = 0;
    UBYTE* hash_data = NULL;
    UBYTE pass_phrase[] = PIN_CONTROL_PASS_PHRASE;
    UBYTE R1[PIN_CONTROL_R1_MAX_SIZE] = {0};
    UBYTE R2[PIN_CONTROL_R_MAX_SIZE] = {0};
    UBYTE R3[PIN_CONTROL_R_MAX_SIZE] = {0};
    UBYTE R4[PIN_CONTROL_R_MAX_SIZE] = {0};
    UBYTE R5[PIN_CONTROL_R_MAX_SIZE] = {0};
    UBYTE count = 0;
    BOOLEAN is_identical = FALSE;
    USHORT adult_pin = 0;
    ULONG adult_pin_ulong = 0;
    UBYTE pin_str[NVRAM_MAX_PIN_LENGTH + 5] = {0};

    memcpy(pin_str, pin, pin_length);

    /* TODO: Change it as NULL termindated string */
    APPBASE_Atoi(pin_str, &adult_pin_ulong);
    adult_pin = (USHORT)adult_pin_ulong;

    EPGE_DBG(("VerifyKBWAdultPin : adult_pin %d", adult_pin));
    status = ENGAPIDiagnosticsGetCADiagnostics(&diagnostics);
    if(status == OK)
    {
        sprintf((char*)smart_card_id, "%011u", (unsigned int)diagnostics.cardID);
        status = APIStrLen(pass_phrase, &password_length);
        status |= APIStrLen(smart_card_id, &smartcard_length);

        /* APIStrLen returns length including '\0' */
        hash_data_length = password_length + smartcard_length - 2;

        EPGE_DBG(("VerifyKBWAdultPin : hash_data_length %d", hash_data_length));

        hash_data = (UBYTE*)APIMalloc(sizeof(UBYTE) * hash_data_length);
        if(hash_data != NULL)
        {
            status = APIStrnCpy(hash_data, smart_card_id, smartcard_length);
            status |= APIStrCat(hash_data, pass_phrase);

            EPGE_DBG(("VerifyKBWAdultPin : hash_data %s", hash_data));

            status = CalculateSHAHash((UBYTE *)hash_data, (ULONG)hash_data_length,
                                                    (UBYTE *)R1, 1); /*SHA_1*/

            EPGE_DBG(("VerifyKBWAdultPin : CalculateSHAHash status %d", status));

            /*print_sha1(R1);*/

            for(count = 0; count < PIN_CONTROL_R1_MAX_SIZE; count+=2)
            {
                R2[0] = R1[count];
                R2[1] = R1[count + 1];
                bytes_to_short = BYTES_TO_SHORT(R2);

                EPGE_DBG(("VerifyKBWAdultPin : R2 %d", bytes_to_short));

                if(bytes_to_short != 0)
                {
                    break;
                }
            }
            if((count == PIN_CONTROL_R1_MAX_SIZE) && (bytes_to_short == 0))
            {
                R2[0] = 0x24;
                R2[1] = 0xD3;
                adult_pin_code = BYTES_TO_SHORT(R2);

                EPGE_DBG(("VerifyKBWAdultPin : R2 Magic %d", adult_pin_code));
            }
            else
            {
                bytes_to_short = BYTES_TO_SHORT(R2) % 10000;
                R3[0] = SHORT_TO_MSB(bytes_to_short);
                R3[1] = SHORT_TO_LSB(bytes_to_short);
                bytes_to_short = BYTES_TO_SHORT(R3);

                EPGE_DBG(("VerifyKBWAdultPin : R3[1 - 9999] %d", bytes_to_short));

                is_identical = IsDigitsIdentical(bytes_to_short);

                if(is_identical == TRUE)
                {
                    R4[0] = ~(SHORT_TO_MSB(bytes_to_short));
                    R4[1] = ~(SHORT_TO_LSB(bytes_to_short));
                    bytes_to_short = BYTES_TO_SHORT(R4);

                    EPGE_DBG(("VerifyKBWAdultPin : R4 %d", bytes_to_short));

                    bytes_to_short %= 10000;
                    R5[0] = SHORT_TO_MSB(bytes_to_short);
                    R5[1] = SHORT_TO_LSB(bytes_to_short);

                    EPGE_DBG(("VerifyKBWAdultPin : R5[1 - 9999] %d", bytes_to_short));

                    adult_pin_code = BYTES_TO_SHORT(R5);
                }
                else
                {
                    adult_pin_code = BYTES_TO_SHORT(R3);
                }
            }

            EPGE_DBG(("VerifyKBWAdultPin : adult_pin_code %d", adult_pin_code));

            if (adult_pin_code == adult_pin)
            {
                status = OK;
            }
            else
            {
                status = PINMAN_STATUS_WRONG_PIN;
                EPGE_DBG(("VerifyKBWAdultPin : Pin Verification Failed"));
            }
            APIFree(hash_data);
        }
        else
        {
            EPGE_DBG(("VerifyKBWAdultPin : No Memory"));
        }
    }
    else
    {
        EPGE_DBG(("VerifyKBWAdultPin : ENGAPIDiagnosticsGetCADiagnostics "
            "returned status %d", status));
    }

    EPGE_DBG(("VerifyKBWAdultPin : Adult Pin status %d", status));
    return status;
}

static BOOLEAN IsDigitsIdentical(USHORT pin)
{
    UBYTE last_digit = 0;
    UBYTE current_digit = 0;
    BOOLEAN is_same = TRUE;

    if ((pin > 0) && (pin < 1000))
    {
        is_same = FALSE;
    }
    else
    {
        last_digit = pin % 10;
        pin /= 10;
        while(pin > 0)
        {
            current_digit = pin % 10;
            if(current_digit != last_digit)
            {
                is_same = FALSE;
                break;
            }
            pin /= 10;
        }
    }

    EPGE_DBG(("IsDigitsIdentical: pin[%d] is_same[%d]", pin, is_same));
    return is_same;
}


static STATUS VerifyVideoconAutoPin(UBYTE *pin, USHORT pin_length)
{
	STATUS status = OK; //initialize to OK. for smartcard less scenario it works with default PIN
	UBYTE smart_card_id[PIN_CONTROL_CA_INFO_MAX_NO_DIGITS] = {'\0'};
	UBYTE pin_str[NVRAM_MAX_PIN_LENGTH + 1] = {0};
	UBYTE smart_card_pin[NVRAM_MAX_PIN_LENGTH + 1] = { '1', '2', '3', '4' }; //initialized with default pin
	ULONG card_id = 0;
	USHORT smartcard_length = 0;
	UBYTE position_buff[NVRAM_MAX_PIN_LENGTH + 1] = { 3, 5, 7, 9 }; //index/position of the digits in the smart card ID which is be used to generate the Technical Pin. Position is counted as 1 to 12 of the Smart Card ID.
	UBYTE card_status = 0;

	memcpy(pin_str, pin, pin_length);

	EPGE_DBG(("VerifyVideoconAutoPin : INPUT> pin[%d %d %d %d] pin_str[%s]", pin[0],pin[1],pin[2],pin[3], pin_str));

	ENGAPIVideoguardGetCardStatus(&card_status);
	EPGE_DBG(("VerifyVideoconAutoPin : card_status[0x%x]", card_status));

	if ( card_status == CA_CARD_READY )
	{
		status = VIDEOGUARD_GetSmartCardID(&card_id);
		sprintf((char*)smart_card_id, "%011u", card_id);
		status = APIStrLen(smart_card_id, &smartcard_length);
		EPGE_DBG(("VerifyVideoconAutoPin : smart_card_id[%s] smartcard_length %d", smart_card_id, smartcard_length));

		if ( smartcard_length >= position_buff[3] ) //validation to avoid illegal memory access. Position will be a non-zero value
		{
			//For VIDEOCON, 4, 6, 8, 10th digit of Smart Card ID is used as Technical PIN. if smart card id is 0000 0000 2139, actual smart id would be 000 0000 213 (ignored 1st and last digit). So PIN would be 0023.
			smart_card_pin[0]=smart_card_id[position_buff[0]]; //Read 4th digit from Smart Card
			smart_card_pin[1]=smart_card_id[position_buff[1]]; //Read 6th digit from Smart Card
			smart_card_pin[2]=smart_card_id[position_buff[2]]; //Read 8th digit from Smart Card
			smart_card_pin[3]=smart_card_id[position_buff[3]]; //Read 10th digit from Smart Card
			status = OK;
			EPGE_DBG(("PIN Read from SMART CARD: pin[%d %d %d %d]", smart_card_pin[0],smart_card_pin[1],smart_card_pin[2],smart_card_pin[3]));
		}
		else
		{
			status = ERROR;
			EPGE_ERROR_DBG(("VerifyVideoconAutoPin : smartcard_length is less than max smart card position value."));
		}            
	}
	if(status == OK)
	{
		EPGE_DBG(("VerifyVideoconAutoPin : comparing pin_str[%s] smart_card_pin[%s]", pin_str, smart_card_pin));
		if (strcmp (smart_card_pin, pin_str) == 0)
		{
			status = OK;
		}
		else
		{
			status = PINMAN_STATUS_WRONG_PIN;
			EPGE_DBG(("VerifyVideoconAutoPin : Pin Verification Failed"));
		}
	}     
	EPGE_DBG(("VerifyVideoconAutoPin : Adult Pin status %d", status));
	return status;
}


