#ifndef _SDLM_IF_H_
#define _SDLM_IF_H_

#ifdef __cplusplus
extern "C" {
#endif
#include <unistd.h>

#define SDLM_FIRMWARE_DOWNLOAD  	"bin"
#define SDLM_APP_DOWNLOAD 			"app-pkgInfo"
#define SDLM_HDD_FORMAT_REQUEST 	"hdd-formatReq"
#define SDLM_BOOTSTRAP_REQUEST     "bootstrapReq"
#define SDLM_DEFAULT_LOCAL_PKG_PATH	"/tmp/cmaf_dl_apps/"

// SDLM Core Internal Events to SDLM-Service
//Fields
#define FUNCTION     "function"
#define PARAMETERS   "parameters"
#define EVENT        "event"
#define VALUE        "value"
//Types
#define FUNCTION_TYPE_INTERNAL_EVENT  "internalEvent"
#define EVENT_TYPE_PKG_APP_DOWNLOAD_READY "PKG_APP_DOWNLOAD_READY_EVENT"
#define EVENT_TYPE_PKG_SIGNATURE_VERIFICATION_COMPLETED "PKG_SIGNATURE_VERIFICATION_COMPLETED"
#define EVENT_TYPE_SDLMCORE_STARTUP_COMPLETION      "SDLMCORE_STARTUP_COMPLETION_EVENT"
#define EVENT_TYPE_SDLM_SVC_CREATE_CLIENT           "SDLM_SVC_CREATE_CLIENT_EVENT"
#define EVENT_TYPE_CPE_UNABLE_TO_DOWNLOAD_FILE    "CPE_UNABLE_TO_DOWNLOAD_FILE_EVENT"
#define EVENT_TYPE_CPE_UNABLE_TO_COMMIT_FILE    "CPE_UNABLE_TO_COMMIT_FILE_EVENT"
#define EVENT_TYPE_CPE_IMAGE_COMMITED    "CPE_IMAGE_COMMITED"
#define EVENT_TYPE_CPE_IMAGE_COMMITED_NO_REBOOT    "CPE_IMAGE_COMMITED_NO_REBOOT"
#define EVENT_TYPE_CPE_IMAGE_DOWNLOAD_PERCENT    "CPE_IMAGE_DOWNLOAD_PERCENT"
#define EVENT_TYPE_CPE_IMAGE_FLASHING   "CPE_IMAGE_FLASHING"
#define EVENT_TYPE_CPE_REBOOT "CPE_REBOOT"

//for error scenario
#define EVENT_TYPE_PKG_APP_DOWNLOAD_FAILED "PKG_APP_DOWNLOAD_FAILED_EVENT"
#define EVENT_TYPE_PKG_SIGNATURE_VERIFICATION_FAILED "PKG_SIGNATURE_VERIFICATION_FAILED"

#define SDLM_GENERAL_ERROR 1001
#define SDLM_VSCVT_ERROR 1002
#define SDLM_CURL_ERROR 1003
#define SDLM_COMMIT_ERROR 1004

/*!
 *  \brief  Maximum buffer length of the Url that is comming through vsCVT
 */
#define PAIT_URL_BUFFER 256
/*!
 *  \brief  Maximum buffer length of the package Name that is comming through vsCVT
 */
#define PAIT_PKG_NAME_BUFFER 256
/*!
 *  \brief  Maximum buffer length of the package Id that is comming through vsCVT
 */
#define PAIT_PKG_ID_BUFFER 256
/*!
 *  \brief  Maximum buffer length of the package version that is comming through vsCVT
 */
#define PAIT_PKG_VER_BUFFER 256
/*!
 *  \brief  Maximum buffer length of the platfrom version that is comming through vsCVT
 */
#define PAIT_PLATFORM_VERSION_BUFFER 128
/*!
 *  \brief  Maximum buffer length of the image type that is comming through vsCVT
 */
#define PAIT_IMG_TYPE_BUFFER 16
/*!
 *  \brief  Maximum buffer length of the Package Action that is comming through vsCVT
 */
#define PAIT_PKG_ACTION_BUFFER 16
/*!
 *  \brief  Maximum buffer length of the download type that is comming through vsCVT
 */
#define PAIT_DOWNLOAD_TYPE_BUFFER 128
/*!
 *  \brief  Maximum buffer length of the source type that is comming through vsCVT
 */
#define PAIT_SOURCE_TYPE_BUFFER 16


typedef enum { SDLM_OK = 0, SDLM_FAIL = -1, SDLM_BUSY = -2, SDLM_PACKAGE_ALREADY_INSTALLED = -3,SDLM_INSTALL_FAILED = -4} sdlm_stat_t;

typedef void (*txMessageCB)(const char *msg, size_t len, void *userData);
typedef void (*rxInternalMessageCB)(const char *msg, size_t len, void *userData);

typedef struct
{
    txMessageCB txMsg_cb;
    void * pTxMsgData;
    rxInternalMessageCB rxIntMsg_cb;
    void * pRxMsgData;
} msg_callbacks_t;

/*!
 *  \brief Structure to store the data obtained through vsCVT
 */
typedef struct
{
    char url[PAIT_URL_BUFFER];
    char pkgName[PAIT_PKG_NAME_BUFFER];
    char pkgPath[PAIT_URL_BUFFER];
    char pkgId[PAIT_PKG_ID_BUFFER];
    char pkgVer[PAIT_PKG_VER_BUFFER];
    char platformVer[PAIT_PLATFORM_VERSION_BUFFER];
    char downloadType[PAIT_DOWNLOAD_TYPE_BUFFER];
    char fcid[64];
    char ver[64];
    char imgType[PAIT_IMG_TYPE_BUFFER];
    char pkgAction[PAIT_PKG_ACTION_BUFFER];
    char sourceType[PAIT_SOURCE_TYPE_BUFFER];
    char bankerTarget[8];
    bool rebootNeeded;
    bool isPkgUpgrade; /* set to true during package upgrade */
    char stb_jid[81];
    char svr_jid[81];
    int  vscvtState;
    bool downloadToFlash;
} vscvt_t;

sdlm_stat_t SDLM_Start(txMessageCB txMsgCB, void *txMsgData,
                            rxInternalMessageCB rxIntMsgCB, void *rxIntData);

sdlm_stat_t SDLM_Stop(void);

sdlm_stat_t sdlm_submit_vsCVT_for_parse(const char *in, size_t len, bool downloadToFlash, char* pkgPath);
sdlm_stat_t sdlm_build_send_app_download_done(void);
sdlm_stat_t sdlm_release_vsCVT(void);

sdlm_stat_t sdlm_get_imageType(const char **imgType);
sdlm_stat_t sdlm_get_sourceType(const char **sourceType);
sdlm_stat_t sdlm_get_downloadType(const char **downloadType);

sdlm_stat_t sdlm_get_packageId(const char **pkgId);
sdlm_stat_t sdlm_set_packageId(const char *pkgId);
sdlm_stat_t sdlm_get_packageVersion(const char **pkgVer);
sdlm_stat_t sdlm_set_packageVersion(const char *pkgVer);
sdlm_stat_t sdlm_get_packageAction(const char **pkgAction);
sdlm_stat_t sdlm_get_packageURL(const char **pkgURL);
sdlm_stat_t sdlm_get_local_packageURL(const char **pkgURL);
sdlm_stat_t sdlm_get_paitPlatformVersion(const char **platfrmVer);
sdlm_stat_t sdlm_get_packageUpgrade(bool *isPkgUpgrade);
sdlm_stat_t sdlm_set_packageUpgrade(bool isPkgUpgrade);
sdlm_stat_t sdlm_get_vscvtState(int *vscvtState);
sdlm_stat_t sdlm_set_vscvtState(int vscvtState);
sdlm_stat_t sdlm_initiate_download_process(void);
sdlm_stat_t sdlm_initiate_app_download_retry(void);
sdlm_stat_t sdlm_mark_for_image_trial(void);

sdlm_stat_t sdlm_msg_snd_dl_stat(vscvt_t *vscvt, bool begin, int sdlmStatus, char* errorMsg, msg_callbacks_t *notifyMsg_cb);

sdlm_stat_t sdlm_retrieve_local_cpe_deviceid(const char **cpeDeviceId);

sdlm_stat_t sdlm_send_internal_event_async(const char *eventType);

#ifdef __cplusplus
}
#endif


#endif // _SDLM_H_
