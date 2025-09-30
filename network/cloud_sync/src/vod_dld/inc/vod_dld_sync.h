/*****************************************************************************
*  Copyright (c) 2019       : Synamedia
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Cloud sync
*  Task/Module Name    : vod dld sync
*  File Name           : vod_dld_sync.h
*  Author                : Amit
*  Originated          : 29th July 2019
*
******************************************************************************/

#ifndef _VOD_DLD_SYNC_H_
#define  _VOD_DLD_SYNC_H_

typedef enum _vod_dld_sync_sess_type_
{
    VOD_DLD_SYNC_SESS_TYPE_START,
    VOD_DLD_SYNC_SESS_TYPE_SYNC_DELETE_TABLE_ENTERIES_TO_CLOUD, /* Download event is deleted from local but not from cloud */
    VOD_DLD_SYNC_SESS_TYPE_SYNC_CLOUD_DELETED_ENTERIES_TO_LOCAL, /* Download event is deleted from cloud but not from local */
    VOD_DLD_SYNC_SESS_TYPE_DISK_FORMAT, /* Disk is formatted, fetch all the  booked events from cloud and update the status to delete */
    VOD_DLD_SYNC_SESS_TYPE_DISK_CHANGE, /* User has connected another disk, mark enteries as orphan */
    VOD_DLD_SYNC_SESS_TYPE_MAX
} VOD_DLD_SYNC_SESS_TYPE;

/**  @brief Initialize VOD DLD sync plugin/module.
  *  @param[in] void:
  *  Register conn status and pvr mode change handler with cloud sync.
  */
SYSTEM_STATUS VOD_DLD_SYNC_Init(void);

/**  @brief Initialize Check is session is active.
  *  @param[in] void:
  *  Checks if specified session type is active.
  */
bool VOD_DLD_SYNC_IsSessionActive(VOD_DLD_SYNC_SESS_TYPE session_type);

#endif
