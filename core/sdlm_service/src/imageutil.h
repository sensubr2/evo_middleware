/*
 * Copyright Synamedia, All rights reserved
 */
/**
* * \addtogroup SDLM
*   \brief IMAGE_UTIL (File Download and Flash Load Support)
*
*  IMAGE_UTIL_get_image(...): provides a single call interface
*  to the Software Download Module (SDLM) that perfoms the necessary
*  system calls to:
*      In IB builds, IMAGE_UTIL provides support to download Application packages over network.
*  Refer Wiki: https://wiki.cisco.com/pages/viewpage.action?pageId=58820421
*
*- Fetch an RDK image from the Videoscape Head-end provider as
*      URI by caller.
*  - Commit the image to banker.
* 
*
*  Image Utility
*  Note: when file is included by more than one source file, link error
* @code
#include "image_util.h"
* @endcode
* @{
*/
// -----------------------------------------------------
/**
*   \file: image_util.h
*
*   \ingroup SDLM
*
*   \brief OpenUX Web Server Interface.
*
*   System: Linux
*   Component Name : SDLM (Software Download Module)
*   Status         : Version 0.1 Release 1
*   Language       : C
*
*
*
*
*
*   Description: This header file contains the prototypes for to support image retrieval/validation/commit.
*   Thread Safe: Yes
*
*   \authors : Matthew Gerard, magerard@cisco.com
*   Platform Dependencies: Linux
*
*/

// -----------------------------------------------------



/**
* Get image and commit, and Flash the banker
*/

#ifndef __IMAGE_UTIL_H__
#define __IMAGE_UTIL_H__

#define IMAGE_UTIL_STATUS_OK 0
#define IMAGE_UTIL_STATUS_FAIL (-1)

// IMAGE_UTIL_get_upgrade_status specific returns.
#define IMAGE_UTIL_TRIAL_VERSION_SUCCESS  (IMAGE_UTIL_STATUS_OK+(0x10))
#define IMAGE_UTIL_NO_UPGRADE_IN_PROGRESS (IMAGE_UTIL_STATUS_OK+(0x80))

// Json file support
#define IMAGE_UTIL_SOFTWARE_STATUS_FILE              "/mnt/flash/libsdlm/sdlm-status-json.txt"
#define IMAGE_UTIL_TMP_SOFTWARE_STATUS_FILE          "/mnt/flash/libsdlm/sdlm-status-json.tmp"
#define IMAGE_UTIL_STATUS_FIELD_FIRMWARE             "firmware_status"

#define IMAGE_UTIL_FW_STATUS_FIELD_LAST_UPDATE_TIME  "LastSWDLTime"   // UTC format.

#define IMAGE_UTIL_FW_STATUS_FIELD_LAST_STATUS_STATE "LastSWDLStatus"
#define IMAGE_UTIL_FW_STATUSVAL_NONE          "None"
#define IMAGE_UTIL_FW_STATUSVAL_SUCCESS       "Success"

#define IMAGE_UTIL_MAX_COMMAND_LENGTH         256

#ifdef __cplusplus
extern "C"
{
#endif

#include <stdio.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>
#include <libgen.h>
#include <ctype.h>
#include <json.h>
#include "sdlm.h"

#define IMAGE_UTIL_ERROR    SDLM_ERROR
//#define IMAGE_UTIL_WARN(...)     syslog(LOG_WARNING, __VA_ARGS__);
//#define IMAGE_UTIL_NOTICE(...)   syslog(LOG_NOTICE, __VA_ARGS__);
#define IMAGE_UTIL_INFO     SDLM_INFO
//#define IMAGE_UTIL_DEBUG(...)    syslog(LOG_DEBUG, __VA_ARGS__);

#define NEW_TRIAL_IMAGE_REQUEST_FLAG_PATH "/mnt/flash/new_image_trial_requested"
#define SYSTEM_IMAGE_VERSION_FILE_PATH    "/image_brand"
#define CPE_DEVICE_ID_PATH				  "/etc/cpe-deviceid"
#define BANKER_REPORT_PATH                "/tmp/banker_report.txt"

#define IS_NEW_TRIAL_IMAGE_REQUESTED (access(NEW_TRIAL_IMAGE_REQUEST_FLAG_PATH, F_OK) != -1)

static const char local_image_location[] = "/tmp";

static const char command_RemoveOldFile[] = "rm -rf";
static const char command_BankerCommit[] = "/usr/Cisco/banker commit";
static const char command_BankerCommitArgs[] = "-bMAIN -t2";

static const char command_BankerReport[] = "/usr/Cisco/banker Report";

typedef int (*progress_callback_t) ( void *data, double dltotal, double dlnow, double ultotal, double ulnow);

//API FUNCTIONS:
int runcommand(const char *pCommand);
int IMAGE_UTIL_get_image(char * vsCVT_image_url, char* image_filename, char* errorText, progress_callback_t progress_cb);

int IMAGE_UTIL_commit_image(char *image_filename, char *bankerTarget, char *image_hash, char **errorText);

int IMAGE_UTIL_mark_for_image_trial();
int IMAGE_UTIL_get_image_filename(char * vsCVT_image_url, char **pCVT_image_filename);
int IMAGE_UTIL_get_upgrade_status();
size_t IMAGE_UTIL_get_booted_image_version(char *dest_str, size_t len_dest_str);
int IMAGE_UTIL_sdlm_status_file_update(int new_fw_download_status);
int IMAGE_UTIL_get_banker_commit_datetime(char **pBankderCommitDateTime);
int IMAGE_UTIL_write_sdlm_status_json_file(char *pJsonBuf, int jsonBufSize);


/** @} */ // end of IMAGE_UTIL group

#ifdef __cplusplus
}
#endif

#endif /*__IMAGE_UTIL_H__*/

