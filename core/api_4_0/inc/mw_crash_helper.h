/**********************************************************************
*
* Copyright Synamedia, All rights reserved.
*
***********************************************************************
*
* Project Name     : middle_ware
* Task/Module Name :
* File Name        : mw_crash_helper.cpp
* Author           : Uvaraja Pandian
* Description      : Helps in configuring the crash functionality between the process
*
***********************************************************************/
#ifndef __MW_CRASH_HELPER__
#define __MW_CRASH_HELPER__

#ifdef __cplusplus
extern "C" {
#endif
#define MW_RESOURCE_STRINGS_USED_BY_OTHER_PROCESS \
                    {"MEDIA_SESSION_ID", "MEDIA_CLIENT_ID", "MEDIA_AVCU_SESSION_ID", "GFX_SYSTEMUI",\
                    "GFX_CLIENT_HANDLE", "GFX_PLANE_HANDLE"}

typedef enum tag_MW_RESOURCE_USED_BY_OTHER_PROCESS_
{
  MW_RES_MEDIA_SESSION_ID,
  MW_RES_MEDIA_CLIENT_ID,
  MW_RES_MEDIA_AVCU_SESSION_ID,
  MW_RES_GFX_SYSTEMUI,
  MW_RES_GFX_CLIENT_HANDLE,
  MW_RES_GFX_PLANE_HANDLE,
  MW_RES_MAX
} MW_RESOURCE_USED_BY_OTHER_PROCESS;

#define MW_RESOURCE_STRINGYFY_SEPARATOR ","
#define MW_RESOURCE_KEY_VALUE_SEPARATOR ":"

#define MW_SERVER_CRASH_HANDLER_FIFO_PATH "/tmp/crash_fifo"
#define MAX_BACKTRACE_BUFFER_SIZE (8*1024)
#define MAX_FIFO_BUFFER_SIZE (1024)
#define INVALID_CRASH_HANDLE (-1)
#define MAX_RESOURCE_STRING (64)

#ifdef FEATURE_ANALYTICS_LOGGER
/**
 * @brief function to monitor number of dctap restart event
*/
void CRASH_HANDLER_SetDctapRestartCounter(void);

/**
 * @brief function to handle errors on stand by key
*/
void CRASH_HANDLER_HandleErrorOnStandbyKey(void);

#endif /* FEATURE_ANALYTICS_LOGGER */

#ifdef __cplusplus
}
#endif
#endif /* __MW_CRASH_HELPER__ */

