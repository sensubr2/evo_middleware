/*****************************************************************************
*  Copyright (c) 1996-1999  : NDS Ltd.
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  CORE
*  Task/Module Name    :  SWUPGRADE
*  File Name           :  swupgradeevent.h
*  Author              :  Vasundhara Kamat
*  Originated          :  apr 23, 2018
*
*  Description         :  Header file for all Events related to device sw upgrade
*
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*  $Revision:   1.0  $$Author:   vasundhara  $$Date:   apr 23 2017 11:41:34  $
*
******************************************************************************/
#ifndef SWUPGRADEEVENT_HEADER
#define SWUPGRADEEVENT_HEADER

/* Reference base for application events for SW upgrade */
#define SW_UPGRADE_EV_OFFSET                    (VOICE_EV_OFFSET + 0x500)

#define SW_UPGRADE_EV_GET_DEV_SW_VERSION        (SW_UPGRADE_EV_OFFSET + 0x01)

typedef struct sw_upgrade_pl_dev_sw_version
{
    SW_UPGRADE_DEVICE *device_info;
    UBYTE *sw_version;
} SW_UPGRADE_PL_DEV_SW_VERSION;

#define SW_UPGRADE_EV_CREATE_SESSION             (SW_UPGRADE_EV_OFFSET + 0x02)

typedef struct sw_upgrade_pl_create_session
{
    SW_UPGRADE_DEVICE *device_info;
    ULONG *session_id;
} SW_UPGRADE_PL_CREATE_SESSION;

#define SW_UPGRADE_EV_DESTROY_SESSION            (SW_UPGRADE_EV_OFFSET + 0x03)

#define SW_UPGRADE_EV_SET_UPGRADE_PARAMS         (SW_UPGRADE_EV_OFFSET + 0x04)

typedef struct sw_upgrade_pl_set_params
{
    ULONG session_id;
    SW_UPGRADE_PARAMS *upgrade_params;
} SW_UPGRADE_PL_SET_PARAMS;

#define SW_UPGRADE_EV_UPGRADE_DEV_SW             (SW_UPGRADE_EV_OFFSET + 0x05)

#define SW_UPGRADE_EV_CHECK_SW_UPGRADE           (SW_UPGRADE_EV_OFFSET + 0x06)

typedef struct sw_upgrade_pl_check_upgrade
{
    ULONG session_id;
    SW_UPGRADE_PARAMS *sw_upgrade_params;
    SW_UPGRADABILTY_INFO *upradability_info;
} SW_UPGRADE_PL_CHECK_UPGRADE;

#define SW_UPGRADE_EV_GET_SW_UPGRADE_STATUS      (SW_UPGRADE_EV_OFFSET + 0x07)

typedef struct sw_upgrade_pl_get_status
{
    ULONG session_id;
    SW_UPGRADE_STATUS_INFO *status_info;
} SW_UPGRADE_PL_GET_STATUS;

#define SW_UPGRADE_EV_SW_UPGRADE_CANCEL             (SW_UPGRADE_EV_OFFSET + 0x08)

#endif /* #ifndef SWUPGRADEEVENT_HEADER */
