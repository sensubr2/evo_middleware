/*****************************************************************************
*  Copyright (c) 2010  : NDS Ltd
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  FUSION-OS Helpers
*  Task/Module Name    :  Power Helper
*  File Name           :  xpower_priv.h
*  Author              :  Babu Shanmugam
*  Originated          :  10, June, 2010
*
*  Description         :  Private header for power helper
*
******************************************************************************
*
*  Modification History  (Ref. CVS for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/
#ifndef __xpower_priv_h__
#define __xpower_priv_h__

#include <stdio.h>

#ifdef STBS
/* Debug Macros */
#ifdef __DEBUG__
#define POWER_DBG_MSG printf
#define POWER_DBG_ERR printf
#else
#define POWER_DBG_MSG 
#define POWER_DBG_ERR printf
#endif
#else /* else STBS */
/* Debug Macros */
#ifdef __DEBUG__
#define POWER_DBG_MSG(str, arg...) \
    printf("PH-MSG: %s:%d - "str, __FUNCTION__, __LINE__, ##arg)
#define POWER_DBG_ERR(str, arg...) \
    printf("PH-ERR: %s:%d - "str, __FUNCTION__, __LINE__, ##arg)
#else
#define POWER_DBG_MSG(str, arg...) 
#define POWER_DBG_ERR(str, arg...) \
    printf("PH-ERR: %s:%d - "str, __FUNCTION__, __LINE__, ##arg)
#endif
#endif /* STBS*/

#define POWER_DEVICE_PATH       "/dev/nds/power"
#define ENABLE_WAKEUP_CONTROL   (1)
#define DISABLE_WAKEUP_CONTROL  (0)
#define ALARM_CONTROL_ENABLED   (1)
#define ALARM_CONTROL_DISABLED  (0)

struct power_priv_info_s{
    int                 device_fd;
    int                 power_state;
    uint8_t             alarm_ctrl_enabled;
    XPowerCapabilities  caps;
};

#endif
