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
*  Project Name        :  Netfront Browser
*  Task/Module Name    :  Netfront Config
*  File Name           :  nfcfg.c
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

#include "type.h"
#if API >= 40
#include "xtvtypes.h"
#endif
#include "hditype.h"

/* NetFront Engine specific headers */
#include "nfengine_intf.h"
#include "nfengine_inc.h"

/* XTV includes    */
#include "xtv1_037.h"

/* Middleware specific headers */
#include "apitype.h"
#include "apigui.h"
#include "apievent.h"

/* AppEngine specific headers */
#include "memcfg.h"
#include "pinman.h"

/* NetFront Adaptation layer specific headers */
#include "netappdef.h"
#include "netfrontconfig.h"

#include "netfrontdebug.h"



void NFCFG_GetPinList(GENERIC_PIN_TYPE **pin_list, USHORT *pin_list_count)
{
    static const GENERIC_PIN_TYPE default_pin_type_list[] = NF_PIN_TYPE_LIST;

    *pin_list = (GENERIC_PIN_TYPE *)default_pin_type_list;
    *pin_list_count = sizeof(default_pin_type_list) / sizeof(GENERIC_PIN_TYPE);
}

void NFCFG_GetDefaultKeyMapList(NF_KEY_EVENT_MAP **default_key_map, USHORT *count)
{
    static const NF_KEY_EVENT_MAP cfg_default_key_map[] = NF_CUSTOM_KEY_EVENT_MAP;

    *default_key_map = (NF_KEY_EVENT_MAP *)cfg_default_key_map;
    *count = sizeof(cfg_default_key_map) / sizeof(NF_KEY_EVENT_MAP);
}

void NFCFG_GetNonDefaultKeyMapList(NF_KEY_EVENT_MAP **non_default_key_map, USHORT *count)
{
    static const NF_KEY_EVENT_MAP cfg_non_default_key_map[] = NF_CUSTOM_NON_DEFAULT_KEY_EVENT_MAP;

    *non_default_key_map = (NF_KEY_EVENT_MAP *)cfg_non_default_key_map;
    *count = sizeof(cfg_non_default_key_map) / sizeof(NF_KEY_EVENT_MAP);
}

BOOLEAN NFCFG_IsKeyboardEnabled(void)
{
    BOOLEAN user_keyboard = FALSE;
    user_keyboard = NETFRONT_USER_KEYBOARD;
    return user_keyboard;
}

BOOLEAN NFCFG_IsExitOnStandby(void)
{
    BOOLEAN is_exit_on_standby = FALSE;
    is_exit_on_standby = NETFRONT_EXIT_ON_STANDBY_IN_OVERLAY;
    return is_exit_on_standby;
}

BOOLEAN NETFRONTCONFIG_IsDrawAtOnceEnabled(void)
{
    BOOLEAN is_draw_at_once_enabled = FALSE;

#ifdef EBL_USE_DRAWATONCE
    is_draw_at_once_enabled = ((slim_true == NETFRONT_PAGE_DRAW_AT_ONCE) ? TRUE : FALSE);
#endif /* EBL_USE_DRAWATONCE */

    return is_draw_at_once_enabled;
}

BOOLEAN NFCFG_IsUserScriptEnabled(void)
{
    BOOLEAN is_user_script_enabled = FALSE;
    is_user_script_enabled = NETFRONT_ENABLE_USER_SCRIPT;
    return is_user_script_enabled;
}

