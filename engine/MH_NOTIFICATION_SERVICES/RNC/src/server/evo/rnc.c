/*
Copyright (c) NDS Limited 2006

P R O P R I E T A R Y & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
*/

#include "rnc.h"
#include "rnc_main.h"
#include "rnc_err.h"
#include "rnc_utils.h"
#ifdef ENABLE_MQTT_CLIENT_SUPPORT
#include "rnc_mqtt_interface.h"
#endif
/*****************************************************************************\
  Definitions
\*****************************************************************************/
static int      initFlag = 0;

/*===========================================================================*/
/*                       Private functions                                   */
/*===========================================================================*/

/*===========================================================================*/
/*                       Implementation                                      */
/*===========================================================================*/
SYSTEM_STATUS RNC_Init(void)
{
    SYSTEM_STATUS   stat = RNC_MSG_STATUS_OK;
    DIAG_DECLARE_FUNCTION("RNC_Init");

    E_SET(initFlag == 0, stat, RNC_MSG_STATUS_FAILURE);
    initFlag = 1;

    (void)SYSTEMCONFIG_Init();
    stat = RNC_MAIN_RequestInitialise(); E(stat);
    stat = RNC_MAIN_RequestPrepare(); E(stat);
    stat = RNC_MAIN_RequestActive(); E(stat);
#ifdef ENABLE_MQTT_CLIENT_SUPPORT	
    RNC_MQTT_Evo_Init();
#endif
    DIAG_LOG_INFO(g_rnc_diag_handle, ("ended. stat = 0x%08X", stat));

E_EXIT:
    stat = RNC_UTILS_SetExtRncStat( stat );
    return stat;
}

SYSTEM_STATUS RNC_Term(void)
{
    SYSTEM_STATUS   stat = RNC_MSG_STATUS_OK;
    DIAG_DECLARE_FUNCTION("RNC_Term");

    E_SET(initFlag == 1, stat, RNC_MSG_STATUS_FAILURE);
    initFlag = 0;

    stat |= RNC_MAIN_Term();
    (void)SYSTEMCONFIG_Term();
    E(stat);

    DIAG_LOG_INFO(g_rnc_diag_handle, ("ended. stat = 0x%08X", stat));
E_EXIT:
    stat = RNC_UTILS_SetExtRncStat( stat );
    return stat;
}

#define RNC_VERSION_STR "RNC_V1.0"
SYSTEM_STATUS RNC_GetVersionString (char *pStaticVersionString)
{
    strcpy(pStaticVersionString, RNC_VERSION_STR);
    return RNC_MSG_STATUS_OK;
}
