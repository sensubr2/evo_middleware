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
*  File Name           :  swuprade_session.h
*  Author              :  Vasundhara Kamat
*  Originated          :  apr 24, 2018
*
*  Description         :  Header file for all SW upgrade session interfaces
*
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*  $Revision:   1.0  $$Author:   vasundhara  $$Date:   apr 24 2018 11:41:34  $
*
******************************************************************************/

#ifndef SWUPGRADE_SESSION_HEADER
#define SWUPGRADE_SESSION_HEADER

#ifndef SWUPGRADE_MAX_NUM_SESSIONS
#define SWUPGRADE_MAX_NUM_SESSIONS           (1)
#endif

#define SW_UPGRADE_DEV_ID_LEN_MAX             (16)

typedef struct swupgrade_session
{
    BOOLEAN                   in_use;                           /* Session used/unused */
    ULONG                     session_id;                       /* client session id */
    SW_UPGRADE_DEVICE_TYPE    device_type;                      /* Device type like RF4CE*/
    UBYTE                     device_id[SW_UPGRADE_DEV_ID_LEN_MAX];  /* Device address */
    USHORT                    device_id_length;
}SWUPGRADE_SESSION;

void SwupgradeSessionInit(void);
STATUS SwupgradeSessionRequestObj(SWUPGRADE_SESSION **session_obj);
STATUS SwupgradeSessionGetObjBySessionId(ULONG session_id, SWUPGRADE_SESSION **session_obj);
void SwupgradeSessionReleaseObj(SWUPGRADE_SESSION *session_obj);
BOOLEAN SwUpgradeSessionCheckIfAlreadyExist(SW_UPGRADE_DEVICE device);

#endif /* SWUPGRADE_SESSION_HEADER */

