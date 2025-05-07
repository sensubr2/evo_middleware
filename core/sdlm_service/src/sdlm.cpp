#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <syslog.h>
#include <unistd.h>
#include <pthread.h>
#include <errno.h>
#include <poll.h>
#include <time.h>
#include <signal.h>
#include <semaphore.h>
#include "sdlm.h"
#include "sdlm_msg.h"
#ifdef IB_TWO_WAY_DOWNLOAD
#include "imageutil.h"
#endif

extern "C"
{
#include "safe_lib.h"
/* SafeC includes */
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_str_lib.h"
#include "safec_mem_lib.h"

}

#define safe_strncpy(dest, src, sz) \
    do{ *dest = '\0'; strncat (dest, src, sz-1); } while(0)

#define SDLM_MSG_SOURCE_TYPE_FLASH                          "FLASH"

#ifdef IB_TWO_WAY_DOWNLOAD
//_____________________________________________________________________________________________________________ Private globals and defines
static pthread_t SDLM_Run_ThreadStruct;
static sem_t term_trigger;
//_____________________________________________________________________________________________________________ Private globals and defines

#define SDLM_STRING_PERCENTAGE_LENGTH    8
#define SDLM_ERROR_BUFFER_SIZE 128
#define RDK_TODO 1

// time sync re-check frequency, in uSec
#define WAIT_LOOP_TIME 500000
#endif /* IB_TWO_WAY_DOWNLOAD */


typedef enum {
    upg_none,         // No upgrade to worry about
    upg_success,      // Just rebooted successfully to new image
    upg_done,         // Rebooted successfully to new image and sent msg to DMM
    upg_fail,         // Reboot to new image failed, upgrade window elapsed, already running that version
    upg_now           // Upgrade in progress (dl, commit, reboot)
} upg_state_t;

//TODO: Consider removing since service state machine won't allow incoming messages until a
// given vsCVT has been processed.
static pthread_mutex_t mutex = PTHREAD_MUTEX_INITIALIZER;

typedef struct {
//    bool         ws_opened;
    upg_state_t  state;
    vscvt_t     *vscvt;
    vscvt_t     *newcvt_store;
    time_t       reboot_time;
    char         ver[50];
} sdlm_t;

static sdlm_t sdlm = {
//    false,        // ws_opened
    upg_none, // state
    NULL,     // vscvt
    NULL,     // newcvt_store
    0,        // reboot_time
    "",       // ver
};

#ifdef IB_TWO_WAY_DOWNLOAD

typedef void (*timeout_cb)(union sigval value);

//TODO: Make array of callback timers...
typedef struct  {
    timer_t    timer;
    pthread_t  thread;
//    void (*timeout_cb)(union sigval value);
} sdlm_timer_t;


static void _sdlm_trigger_reboot_cb(union sigval value);

sdlm_timer_t sdlm_reboot_timer;
//=
//{
//    0,
//    0,
//    _sdlm_trigger_reboot_cb
//};
#endif /* IB_TWO_WAY_DOWNLOAD */

static msg_callbacks_t msgCallback =
{
    NULL,
    NULL,
    NULL,
    NULL
};

#ifdef IB_TWO_WAY_DOWNLOAD
//_____________________________________________________________________________________________________________ Private prototypes
static void _sdlm_check_download_at_startup(msg_callbacks_t *pMessageCallbacks);

static sdlm_stat_t _start_download (msg_callbacks_t *pMessageCallbacks);

static void _proc_new_vscvt (vscvt_t *new_cvt, msg_callbacks_t *pMessageCallbacks);

static void* _do_image_download(void *data);
static int sdlm_schedule_timer(sdlm_timer_t *sdlm_timer_ptr,
                               double const seconds,
                               timeout_cb timer_cb);

static void report_sdlm_error(const char* key, char* value,  msg_callbacks_t *notifyMsg_cb, int sdlmError, char* errText, const char * eventType);
#endif /* IB_TWO_WAY_DOWNLOAD */
vscvt_t* get_newcvt_store_ptr(void)
{
    return sdlm.newcvt_store;
}

#ifdef IB_TWO_WAY_DOWNLOAD
static void _sdlm_trigger_reboot_cb(union sigval value)
{
    SDLM_NOTICE("Got callback to trigger reboot");

    if (sdlm.state == upg_now)
    {
        SDLM_DEBUG("libSDLM SoftwareDownloadEvent Rebooting CPE sdlmState %d", sdlm.state);
        IMAGE_UTIL_mark_for_image_trial();
        sdlm_msg_snd_internal_event_notf(&msgCallback, EVENT_TYPE_CPE_REBOOT);
    }
    else
    {
        SDLM_WARN("Time to begin download");
        _start_download (&msgCallback);
    }
}

static int sdlm_schedule_timer(sdlm_timer_t *sdlm_timer_ptr, double const seconds, timeout_cb timer_cb)
{
    struct itimerspec interval;
    struct sigevent   event;
    int               result;

    sdlm_timer_ptr->thread = pthread_self();

    event.sigev_notify = SIGEV_THREAD;
    event.sigev_value.sival_ptr = (void *)sdlm_timer_ptr;
    event.sigev_notify_function = timer_cb;
    event.sigev_notify_attributes = NULL;
    result = timer_create(CLOCK_REALTIME, &event, &(sdlm_timer_ptr->timer));
    if (result)
        return result;

    interval.it_interval.tv_sec = 0;
    interval.it_interval.tv_nsec = 0;
    interval.it_value.tv_sec = (long)seconds;
    interval.it_value.tv_nsec = (long)(999999999.0 * (seconds - (double)interval.it_value.tv_sec));
    result = timer_settime((sdlm_timer_ptr->timer), 0, &interval, NULL);
    if (result) {
        result = errno;
        timer_delete(sdlm_timer_ptr->timer);
        return result;
    }

    return 0;
}

static void _sdlm_check_download_at_startup(msg_callbacks_t *pMessageCallbacks)
{
    SDLM_NOTICE("Checking cvt...");

    if (SDLM_OK != sdlm_msg_init ())
    {
        SDLM_ERROR("Error from sdlm_msg_init()");
        exit (EXIT_FAILURE);
    }


    pthread_mutex_lock (&mutex);

    // Check if we already have a vsCVT
    if (sdlm.vscvt)
    {
        // If no upgrade is in progress, then schedule existing one
        if (sdlm.state == upg_none)
        {
            SDLM_DEBUG ("starting DL of version: %s", sdlm.ver);
            _start_download (pMessageCallbacks);
        }
        else if ((sdlm.state == upg_success) || (sdlm.state == upg_fail))
        {
            // Send message to DMM that the upgrade succeeded
            sdlm_msg_snd_dl_stat (sdlm.vscvt, false, SDLM_OK, NULL, pMessageCallbacks);
            // Make sure we don't send download message again
            sdlm.state = upg_done;
        }

    }

    // Don't care if it's an upgrade, just need to send everytime so SDLM_Service is
    // ready signal that SDLM Core is ready to receive vsCVT messages.
    sdlm_msg_snd_internal_event_notf(pMessageCallbacks, EVENT_TYPE_SDLMCORE_STARTUP_COMPLETION);
    pthread_mutex_unlock (&mutex);
}

#if 0  //TODO: rework scheduler -mg
void _ws_sched_cb (txMessageCB  notifyMsg_cb)
{

    if (sdlm.state == upg_now)
    {
        SDLM_WARN("Time to reboot");
        IMAGE_UTIL_mark_for_image_trial();
        sdlm_msg_snd_internal_event_notf(&msgCallback, EVENT_TYPE_CPE_REBOOT);
    }
    else
    {
        SDLM_WARN("Time to begin download");
        _start_download (notifyMsg_cb);
    }
}
#endif

//_____________________________________________________________________________________________________________________ schedule upgrade
static void _proc_new_vscvt (vscvt_t *new_cvt, msg_callbacks_t *pMessageCallbacks)
{
    pthread_mutex_lock (&mutex);

    if (sdlm.state == upg_now)
    {
        SDLM_WARN("Ignoring vsCVT. Update already in progress");
    }
    else
    {
        // Unschedule existing software download (if any)
        sdlm.state = upg_none;

        // Make a copy
        if (!sdlm.vscvt)
            sdlm.vscvt = (vscvt_t *) malloc (sizeof (vscvt_t));

        if (sdlm.vscvt)
        {
            memset (sdlm.vscvt, '\0', sizeof(vscvt_t));
            memcpy (sdlm.vscvt, new_cvt, sizeof (vscvt_t));

            SDLM_DEBUG ("starting DL of version: %s", sdlm.ver);
            _start_download (pMessageCallbacks);
        }

    }
    pthread_mutex_unlock (&mutex);
}

//_____________________________________________________________________________________________________________________ image download
/*
 * CURL PROGRESS CALLBACK.
 * Prototype : int progress_callback(void *clientp,   double dltotal,   double dlnow,   double ultotal,   double ulnow);
 *
 * The callback gets told how much data libcurl will transfer and has transferred, in number of bytes.
 * dltotal is the total number of bytes libcurl expects to download in this transfer.
 * dlnow is the number of bytes downloaded so far.
 * ultotal is the total number of bytes libcurl expects to upload in this transfer.
 * ulnow is the number of bytes uploaded so far.
 *
 * For more information, please see : https://curl.haxx.se/libcurl/c/CURLOPT_PROGRESSFUNCTION.html
 */
int progress_callback(void *data, double dltotal, double dlnow, double ultotal, double ulnow)
{
    static int last_percent = 0;
    char str_percent[SDLM_STRING_PERCENTAGE_LENGTH];
    int percent;
    const double epsilon = 0.001;
    if(dltotal < epsilon)
    {
        return 0;
    }
    percent = (int)(dlnow/dltotal *100.0);
    if( (percent%10 == 0) && (last_percent != percent))
    {
        memset(str_percent, 0, SDLM_STRING_PERCENTAGE_LENGTH);
        sprintf(str_percent,"%d",percent);
        msg_callbacks_t * cbs = (msg_callbacks_t *) data;
        SDLM_INFO("IMAGE_UTIL: DownloadPercent is : %d\n", percent);
        last_percent = percent;
        sdlm_msg_snd_internal_event_notf_with_value(&msgCallback, EVENT_TYPE_CPE_IMAGE_DOWNLOAD_PERCENT, str_percent);
    }
    return 0;
}

static sdlm_stat_t _start_download (msg_callbacks_t *pMessageCallbacks)
{
    pthread_t tid;
    sdlm.state = upg_now;
    if (pthread_create(&tid, NULL, _do_image_download, pMessageCallbacks))
    {
        SDLM_ERROR("error creating thread\n");
        return SDLM_FAIL;
    }

    return SDLM_OK;
}

static void report_sdlm_error(const char* key, char* value,  msg_callbacks_t *notifyMsg_cb, int sdlmError, char* errText, const char * eventType) {

    char* logMsg = errText;
    SDLM_DEBUG ("ENTERED REPORT_SDLM_ERROR with error text: %s\n", errText);
    if (errText == NULL) {
       errText = "SDLM General Failure";
    }
    if (sdlmError == 0)
    {
        sdlmError = SDLM_GENERAL_ERROR;
    }

    SDLM_ERROR("libSDLM SoftwareDownloadEventError logMsg[%s]  key[%s] value[%s] fcid[%s] \n", logMsg, key, value, sdlm.vscvt->fcid);
    pthread_mutex_lock (&mutex);
    SDLM_DEBUG ("REPORT_SDLM_ERROR - sending notification to dmm");
    sdlm_msg_snd_dl_stat (sdlm.vscvt, false, sdlmError, errText, notifyMsg_cb);
    if (eventType) {
        sdlm_msg_snd_internal_event_notf(notifyMsg_cb, eventType);
    }
    sdlm.state = upg_fail;
    pthread_mutex_unlock (&mutex);
}

static void* _do_image_download(void *data)
{
    pthread_detach (pthread_self());
    msg_callbacks_t *notifyMsg_cb = (msg_callbacks_t *) data;
    char* image_filename = NULL;

    char *url = NULL;
    char *bankerTarget = NULL;
    char *image_hash = NULL;
    int err = -1;
    char* errorText = NULL;
    char errorTextStatus[SDLM_ERROR_BUFFER_SIZE];
    bool rebootNeeded = true;

    pthread_mutex_lock(&mutex);

    if (sdlm.vscvt)
    {
        url = strdup(sdlm.vscvt->url);
        bankerTarget = strdup(sdlm.vscvt->bankerTarget);
        image_hash = strdup(sdlm.vscvt->ver);
        rebootNeeded = sdlm.vscvt->rebootNeeded;
    }
    pthread_mutex_unlock(&mutex);

    if (!url) {
        report_sdlm_error("url", "", notifyMsg_cb, SDLM_VSCVT_ERROR, "failed to parse vscvt, no url", EVENT_TYPE_CPE_UNABLE_TO_DOWNLOAD_FILE);
    } else if (!bankerTarget) {
        report_sdlm_error("bankerTarget", "", notifyMsg_cb, SDLM_VSCVT_ERROR, "failed to parse vscvt, no bankerTarget", EVENT_TYPE_CPE_UNABLE_TO_DOWNLOAD_FILE);
    } else {
        if (SDLM_OK != (err = IMAGE_UTIL_get_image_filename(url, &image_filename))) {
            report_sdlm_error("url", url, notifyMsg_cb, SDLM_VSCVT_ERROR, "failed to parse vscvt, invalid filename", EVENT_TYPE_CPE_UNABLE_TO_DOWNLOAD_FILE);
        } else {
            SDLM_DEBUG("libSDLM SoftwareDownloadEvent Try CURL of image  url[%s] fcid[%s] \n", url, sdlm.vscvt->fcid);
            if ( IMAGE_UTIL_STATUS_OK != (err = IMAGE_UTIL_get_image (url, image_filename, errorTextStatus, progress_callback)) ) {
                report_sdlm_error("url", url, notifyMsg_cb, SDLM_CURL_ERROR, errorTextStatus, EVENT_TYPE_CPE_UNABLE_TO_DOWNLOAD_FILE);
            } else {
                if (0 == strcmp(sdlm.vscvt->imgtype, SDLM_FIRMWARE_DOWNLOAD))
                {
                    // We're in he firmware case, and a reboot timer is running that will reboot the box if it
                    // expires, so there's not much point in providing a limitation to this loop.
                    SDLM_WARN("Wait for network time synchronization, may delay commit phase.");
                    while (system("/bin/sh -c 'timedatectl | grep -q \"NTP synchronized: yes\"'"))
                    {
                        usleep(WAIT_LOOP_TIME); // check again in WAIT_LOOP_TIME uSec
                    }
                    SDLM_WARN("Network time synchronization verified, proceeding to commit phase.");

                    SDLM_DEBUG("libSDLM SoftwareDownloadEvent Committing image  url[%s] fcid[%s] \n",
                        url, sdlm.vscvt->fcid );
                    /*
                     Event added to take into account the image installation, for the led.
                     */
                    sdlm_msg_snd_internal_event_notf(notifyMsg_cb, EVENT_TYPE_CPE_IMAGE_FLASHING);

                    if (IMAGE_UTIL_STATUS_OK != (err = IMAGE_UTIL_commit_image(image_filename, bankerTarget, image_hash, &errorText))) {
                        report_sdlm_error("url", url, notifyMsg_cb, SDLM_COMMIT_ERROR, errorText, EVENT_TYPE_CPE_UNABLE_TO_COMMIT_FILE);
                    } else {
                        if (rebootNeeded) {
                            pthread_mutex_lock (&mutex);
                            sdlm_msg_snd_rbt_notf (notifyMsg_cb);
                            sdlm_msg_snd_internal_event_notf(notifyMsg_cb, EVENT_TYPE_CPE_IMAGE_COMMITED);
                            /* We need the following reboot to cover the cases when software update occure out of first install or normal boot cases */
                            /* In case of first install or normal boot, the reboot controled by SUA should occur before the 30s delay. */
                            sdlm_schedule_timer(&sdlm_reboot_timer, 30, _sdlm_trigger_reboot_cb);
                            pthread_mutex_unlock (&mutex);
                        } else {
                            pthread_mutex_lock(&mutex);
                            // since we're not rebooting, not sending the reboot notification.
                            sdlm_msg_snd_internal_event_notf(notifyMsg_cb, EVENT_TYPE_CPE_IMAGE_COMMITED_NO_REBOOT);
                            sdlm_msg_snd_dl_stat(sdlm.vscvt, false, SDLM_OK, NULL, notifyMsg_cb);
                            // Make sure we don't send download message again
                            sdlm.state = upg_done;
                            sdlm_release_vsCVT();
                            pthread_mutex_unlock(&mutex);
                        }
                    }

                } else if (0 == strcmp(sdlm.vscvt->imgtype, SDLM_APP_DOWNLOAD)) {
                    pthread_mutex_lock (&mutex);
                    sdlm_msg_snd_internal_event_notf(notifyMsg_cb, EVENT_TYPE_PKG_APP_DOWNLOAD_READY);
                    pthread_mutex_unlock (&mutex);
                    SDLM_DEBUG ("_do_image_download: exiting app download thread");
                } else {
                    SDLM_ERROR("libSDLM SoftwareDownloadEvent unknown action  imgtype[%s] fcid[%s] \n",
                                                sdlm.vscvt->imgtype, sdlm.vscvt->fcid);
                }
            }
        }
    }

    free(url);
    free(bankerTarget);
    free(image_hash);
    return 0; // return value not used, but fits the pthread_create API.

}

//_____________________________________________________________________________________________________________________ read cvt file

/// \brief Read existing CVT from disk if one is available.  Memory is obtained via malloc() and should be freed with free() by caller
static vscvt_t *_getCvtFromFile()
{
    char *buf = NULL;
    vscvt_t *ret = NULL;
    do
    {
        // Read and parse /mnt/flash/vscvt.xml
        FILE *f = fopen (VSCVT_SAVE_PATH, "r");
        if (!f) break;

        long sz;
        if ((-1 == fseek (f, 0, SEEK_END)) ||
            (-1 == (sz = ftell (f))) ||
            (-1 == fseek (f, 0, SEEK_SET)) ||
            (NULL == (buf = (char*) malloc (sz +1))) ||
            (1 != fread (buf, sz, 1, f)) ||
            (NULL == (ret = (vscvt_t*) malloc (sizeof (vscvt_t)))))
            {
                SDLM_DEBUG("Error reading " VSCVT_SAVE_PATH);
                break;
            }

            buf [sz] = '\0';  // ensure buffer is null terminated

            if (SDLM_OK != sdlm_msg_parse_json_msg (buf, ret))
            {
                free (ret);
                ret = NULL;
                break;
            }

            if (-1 == remove (VSCVT_SAVE_PATH))
                SDLM_WARN ("Warning got error %s removing old vscvt file: " VSCVT_SAVE_PATH, strerror (errno) )


    } while(0);

    if (buf) free (buf);

    return ret;
}

static void* SDLM_Run(void *data)
{
    int opt = 0, use_ssl = 0;
    int log_level = LOG_WARNING;
    FILE * pFile;
    char buffer[64];
    unsigned int value;
    int upgrade_status;

    // Get currently running image version
    int sz;

    if (((sz = IMAGE_UTIL_get_booted_image_version (sdlm.ver, sizeof(sdlm.ver))) < 0) ||
          (sz >= (int) sizeof (sdlm.ver)))
    {
        SDLM_ERROR ("Error getting version no");
    }

    sdlm.ver [sz] = '\0';

    SDLM_DEBUG ("Currently running version %s", sdlm.ver);

    sdlm.state = upg_none;

    // Get vscvt from file if there is one
    sdlm.vscvt = _getCvtFromFile();

    if (sdlm.vscvt)
    {
        SDLM_NOTICE ("FOUND:vscvt.json, got version from stored vscvt: %s", sdlm.vscvt->ver);
        // Get whether there was just a trial image boot, clear the flag file.
        upgrade_status = IMAGE_UTIL_get_upgrade_status();
        sdlm.state = (upgrade_status == IMAGE_UTIL_TRIAL_VERSION_SUCCESS)  ? upg_success :
                     (upgrade_status == IMAGE_UTIL_NO_UPGRADE_IN_PROGRESS) ? upg_none : upg_fail;

        SDLM_NOTICE ("Upgrade status: %s", (upgrade_status == IMAGE_UTIL_TRIAL_VERSION_SUCCESS) ? "IMAGE_UTIL_TRIAL_VERSION_SUCCESS"\
                                         : (upgrade_status == IMAGE_UTIL_NO_UPGRADE_IN_PROGRESS)? "IMAGE_UTIL_NO_UPGRADE_IN_PROGRESS"\
                                         : "Unable to upgrade image");

        SDLM_DEBUG("libSDLM SoftwareDownloadEvent Upgrade StatusvsCVT_Version[%d] upgrade_status[%d] sdlmState[%d] fcid[%s] \n",
                   sdlm.vscvt->ver, upgrade_status, sdlm.state, sdlm.vscvt->fcid);
    }
    else
    {
        SDLM_NOTICE ("NOT FOUND: vscvt.json, Upgrade status: IMAGE_UTIL_NO_UPGRADE_IN_PROGRESS ");
        upgrade_status = IMAGE_UTIL_NO_UPGRADE_IN_PROGRESS;
    }

    IMAGE_UTIL_sdlm_status_file_update(upgrade_status);
    _sdlm_check_download_at_startup(&msgCallback);

    sem_wait(&term_trigger);

    return 0;

}
#endif /* IB_TWO_WAY_DOWNLOAD */

sdlm_stat_t SDLM_Start(txMessageCB txMsgCB, void *txMsgData,
                       rxInternalMessageCB rxIntMsgCB, void *rxMsgData)
{
    pthread_attr_t thread_attr;
    char *threadName1 = "SDLM_Run_Thread";
    char command[256];

    SDLM_INFO("%s\n", __func__);

    msgCallback.txMsg_cb = txMsgCB;
    msgCallback.pTxMsgData = txMsgData;
    msgCallback.rxIntMsg_cb = rxIntMsgCB;
    msgCallback.pRxMsgData = rxMsgData;
#ifdef IB_TWO_WAY_DOWNLOAD
    sem_init(&term_trigger, 0, 0);

    pthread_attr_init(&thread_attr);
    pthread_attr_setdetachstate(&thread_attr, PTHREAD_CREATE_JOINABLE);

    if (pthread_create(&SDLM_Run_ThreadStruct, &thread_attr, SDLM_Run, (void*) NULL))
    {
        SDLM_ERROR("SDLM_Run: error creating thread\n");
        return SDLM_FAIL;
    }

    pthread_attr_destroy(&thread_attr);
#endif /* IB_TWO_WAY_DOWNLOAD */

    sdlm_msg_snd_internal_event_notf(&msgCallback, EVENT_TYPE_SDLMCORE_STARTUP_COMPLETION);
    return SDLM_OK;
}

sdlm_stat_t SDLM_Stop()
{

    if(sdlm.state == upg_now)
    {
        return SDLM_BUSY;
    }
#ifdef IB_TWO_WAY_DOWNLOAD
    sem_post(&term_trigger);

    int thread_stat = pthread_join(SDLM_Run_ThreadStruct,NULL);

    if(thread_stat)
    {
         SDLM_ERROR("pthread_join failed at", thread_stat,
         __FILE__, __LINE__);
         exit(thread_stat);
    }

    sem_destroy(&term_trigger);
#endif /* IB_TWO_WAY_DOWNLOAD */
    pthread_mutex_destroy(&mutex);

    SDLM_NOTICE ("sdlm core has been stopped.");

    return SDLM_OK;
}

sdlm_stat_t sdlm_submit_vsCVT_for_parse(const char *in, size_t len, bool downloadToFlash, char* pkgPath)
{
    char fmt[250];
    sdlm_stat_t status = SDLM_OK;

    sprintf (fmt, "null-terminated: %%d, Read %%d bytes: %%.%ds", (int) len);
    SDLM_DEBUG2(fmt, (in[len -1] == '\0'), len, in);

    if (!sdlm.newcvt_store)
        sdlm.newcvt_store = (vscvt_t *) malloc (sizeof (vscvt_t));

    if (sdlm.newcvt_store)
    {
        memset (sdlm.newcvt_store, 0, sizeof (vscvt_t));
    }

    status = sdlm_msg_parse_json_msg((const char*) in, sdlm.newcvt_store);
    if (status == SDLM_OK) {
        sdlm.newcvt_store->downloadToFlash = downloadToFlash;
        safe_strncpy(sdlm.newcvt_store->pkgPath, pkgPath, PAIT_URL_BUFFER-1);
    }

    return status;
}

sdlm_stat_t sdlm_release_vsCVT(void)
{
    sdlm_stat_t stat = SDLM_OK;
    if (sdlm.vscvt)
    {
        free(sdlm.vscvt);
        sdlm.vscvt = NULL;
        SDLM_DEBUG ("sdlm_release_vsCVT: free sdlm.vscvt");
    }
    else
    {
        SDLM_WARN("sdlm_release_vsCVT: No sdlm.vscvt to free");
        stat = SDLM_FAIL;
    }

    if (sdlm.newcvt_store)
    {
        free(sdlm.newcvt_store);
        sdlm.newcvt_store = NULL;
        SDLM_DEBUG ("sdlm_release_vsCVT: free sdlm.newcvt_store");
    }
    else
    {
        SDLM_WARN("sdlm_release_vsCVT: No sdlm.newcvt_store to free");
        stat = SDLM_FAIL;
    }

    sdlm.state = upg_done;

    return stat;

}

sdlm_stat_t sdlm_get_imageType(const char **imgType)
{
    vscvt_t *submitted_cvt;
    const char *imgtype_ptr = NULL;

    if ( !imgType ) return SDLM_FAIL;

    *imgType = NULL;

    submitted_cvt = get_newcvt_store_ptr();

    if ( submitted_cvt != NULL )
    {
        imgtype_ptr = submitted_cvt->imgType;
    }

    if ( imgtype_ptr != NULL )
    {
        *imgType= strdup(imgtype_ptr);
    }

    if ( *imgType == NULL) return SDLM_FAIL;

    return SDLM_OK;
}

sdlm_stat_t sdlm_get_sourceType(const char **sourceType)
{
    vscvt_t *submitted_cvt;
    const char *sourcetype_ptr = NULL;

    if ( !sourceType ) return SDLM_FAIL;

    *sourceType = NULL;

    submitted_cvt = get_newcvt_store_ptr();

    if ( submitted_cvt != NULL )
    {
        sourcetype_ptr = submitted_cvt->sourceType;
    }

    if ( sourcetype_ptr != NULL )
    {
        *sourceType= strdup(sourcetype_ptr);
    }

    if ( *sourceType == NULL) return SDLM_FAIL;

    return SDLM_OK;
}

sdlm_stat_t sdlm_get_downloadType(const char **downloadType)
{
    vscvt_t *submitted_cvt;
    const char *downloadtype_ptr = NULL;

    if ( !downloadType ) return SDLM_FAIL;

    *downloadType = NULL;

    submitted_cvt = get_newcvt_store_ptr();

    if ( submitted_cvt != NULL )
    {
        downloadtype_ptr = submitted_cvt->downloadType;
    }

    if ( downloadtype_ptr != NULL )
    {
        *downloadType = strdup(downloadtype_ptr);
    }

    if( *downloadType == NULL ) return SDLM_FAIL;

    return SDLM_OK;
}

sdlm_stat_t sdlm_get_packageId(const char **pkgId)
{
    vscvt_t *submitted_cvt;
    const char *pkgId_con_ptr = NULL;

    if (!pkgId) return SDLM_FAIL;

    *pkgId = NULL;
    submitted_cvt = get_newcvt_store_ptr();

    if ( submitted_cvt != NULL )
    {
        pkgId_con_ptr = submitted_cvt->pkgId;
    }

    if ( pkgId_con_ptr != NULL )
    {
        *pkgId = strdup(pkgId_con_ptr);
    }

    if(*pkgId == NULL) return SDLM_FAIL;

    return SDLM_OK;
}

sdlm_stat_t sdlm_set_packageId(const char *pkgId)
{
    vscvt_t *submitted_cvt;

    if (!pkgId) return SDLM_FAIL;

    submitted_cvt = get_newcvt_store_ptr();

    if ( submitted_cvt != NULL )
    {
        safe_strncpy ( submitted_cvt->pkgId, pkgId, PAIT_PKG_ID_BUFFER-1 );
    }

    return SDLM_OK;
}

sdlm_stat_t sdlm_get_packageVersion(const char **pkgVer)
{
    vscvt_t *submitted_cvt;
    const char *pkgVer_ptr = NULL;
    SDLM_DEBUG ("sdlm_get_packageVersion:");

    if (!pkgVer) return SDLM_FAIL;

    *pkgVer = NULL;

    submitted_cvt = get_newcvt_store_ptr();

    if ( submitted_cvt != NULL )
    {
        pkgVer_ptr = submitted_cvt->pkgVer;
    }

    if ( pkgVer_ptr != NULL )
    {
        *pkgVer = strdup(pkgVer_ptr);
    }

    if(*pkgVer == NULL) return SDLM_FAIL;

    return SDLM_OK;
}

sdlm_stat_t sdlm_set_packageVersion(const char *pkgVer)
{
    vscvt_t *submitted_cvt;

    if (!pkgVer) return SDLM_FAIL;

    submitted_cvt = get_newcvt_store_ptr();

    if ( submitted_cvt != NULL )
    {
        safe_strncpy ( submitted_cvt->pkgVer, pkgVer, PAIT_PKG_VER_BUFFER-1 );
    }

    return SDLM_OK;

}

sdlm_stat_t sdlm_get_packageAction(const char **pkgAction)
{
    vscvt_t *submitted_cvt;
    const char *pkgAction_ptr = NULL;

    if (!pkgAction) return SDLM_FAIL;

    *pkgAction = NULL;

    submitted_cvt = get_newcvt_store_ptr();

    if ( submitted_cvt != NULL )
    {
        pkgAction_ptr = submitted_cvt->pkgAction;
    }

    if ( pkgAction_ptr != NULL )
    {
        *pkgAction = strdup(pkgAction_ptr);
    }

    if(*pkgAction == NULL) return SDLM_FAIL;

    return SDLM_OK;

}

sdlm_stat_t sdlm_get_packageURL(const char **pkgURL)
{
    vscvt_t *submitted_cvt;
    const char *pkgURL_ptr = NULL;

    if (!pkgURL) return SDLM_FAIL;

    *pkgURL = NULL;

    submitted_cvt = get_newcvt_store_ptr();

    if ( submitted_cvt != NULL )
    {
        pkgURL_ptr = submitted_cvt->url;
    }

    if ( pkgURL_ptr != NULL )
    {
        *pkgURL = strdup(pkgURL_ptr);
    }

    if ( *pkgURL == NULL ) return SDLM_FAIL;

    return SDLM_OK;

}

sdlm_stat_t sdlm_get_local_packageURL(const char **pkgURL)
{
    vscvt_t *submitted_cvt;
    char *pkgURL_filename;
    char local_pkg_url_buff[257];
    int str_operation_ret_status = EOK;
    SDLM_DEBUG ("sdlm_get_local_packageURL:");

    memset(local_pkg_url_buff,'\0', sizeof(local_pkg_url_buff));

    if (!pkgURL) return SDLM_FAIL;

    *pkgURL = NULL;

    submitted_cvt = get_newcvt_store_ptr();
    if ( submitted_cvt != NULL )
    {
#ifdef IB_TWO_WAY_DOWNLOAD
        if(IMAGE_UTIL_STATUS_OK != IMAGE_UTIL_get_image_filename(submitted_cvt->url, &pkgURL_filename))
        {
            SDLM_ERROR("sdlm_get_local_packageURL: couldn't get app package filename.\n");
            return SDLM_FAIL;
        }
        sprintf(local_pkg_url_buff,"%s/%s",submitted_cvt->pkgPath, pkgURL_filename);
#else
        SDLM_DEBUG ("submitted_cvt->sourceType: %s",submitted_cvt->sourceType);
        if(ERR_IS_OK(strcmp_s((char *)submitted_cvt->sourceType,(rsize_t) PAIT_SOURCE_TYPE_BUFFER,
            (const char *)SDLM_MSG_SOURCE_TYPE_FLASH, &str_operation_ret_status)) && (str_operation_ret_status==0))
        {
            sprintf(local_pkg_url_buff, "%s", submitted_cvt->url);
            SDLM_DEBUG (" local_pkg_url_buff: %s , submitted_cvt->url=%s ",local_pkg_url_buff,submitted_cvt->url);
        }
        else
        {
            sprintf(local_pkg_url_buff, "%s/%s", submitted_cvt->pkgPath, submitted_cvt->pkgName);
            SDLM_DEBUG ("sdlm local_pkg_url_buff: %s",local_pkg_url_buff);
        }

#endif
    }

    *pkgURL = strdup(local_pkg_url_buff);

#ifdef IB_TWO_WAY_DOWNLOAD
    free(pkgURL_filename);
#endif

    SDLM_DEBUG ("sdlm local_packageURL: %s", *pkgURL);

    return SDLM_OK;
}

sdlm_stat_t sdlm_get_paitPlatformVersion(const char **platfrmVer)
{
    vscvt_t *submitted_cvt;
    const char *platformver_ptr = NULL;
    SDLM_DEBUG ("sdlm_get_paitPlatformVersion:");

    if (!platfrmVer) return SDLM_FAIL;

    *platfrmVer = NULL;

    submitted_cvt = get_newcvt_store_ptr();

    if ( submitted_cvt != NULL )
    {
        platformver_ptr = submitted_cvt->platformVer;
    }

    if ( platformver_ptr != NULL )
    {
        *platfrmVer = strdup(platformver_ptr);
    }

    if ( *platfrmVer == NULL ) return SDLM_FAIL;

    return SDLM_OK;
}

sdlm_stat_t sdlm_get_packageUpgrade(bool *isPkgUpgrade)
{
    vscvt_t *submitted_cvt;
    sdlm_stat_t status = SDLM_FAIL;

    if ( isPkgUpgrade == NULL ) return SDLM_FAIL;

    submitted_cvt = get_newcvt_store_ptr();

    if ( submitted_cvt != NULL )
    {
        *isPkgUpgrade = submitted_cvt->isPkgUpgrade;
        status = SDLM_OK;
    }
    return status;
}

sdlm_stat_t sdlm_set_packageUpgrade(bool isPkgUpgrade)
{
    vscvt_t *submitted_cvt;
    sdlm_stat_t status = SDLM_FAIL;

    submitted_cvt = get_newcvt_store_ptr();

    if ( submitted_cvt != NULL )
    {
        submitted_cvt->isPkgUpgrade = isPkgUpgrade;
        status = SDLM_OK;
    }
    return status;
}

sdlm_stat_t sdlm_get_vscvtState(int *vscvtState)
{
    vscvt_t *submitted_cvt;
    sdlm_stat_t status = SDLM_FAIL;

    if ( vscvtState == NULL ) return SDLM_FAIL;

    submitted_cvt = get_newcvt_store_ptr();

    if ( submitted_cvt != NULL )
    {
        SDLM_DEBUG(" vscvtState: %d",submitted_cvt->vscvtState);
        *vscvtState = submitted_cvt->vscvtState;
        status = SDLM_OK;
    }
    return status;
}

sdlm_stat_t sdlm_set_vscvtState(int vscvtState)
{
    vscvt_t *submitted_cvt;
    sdlm_stat_t status = SDLM_FAIL;

    submitted_cvt = get_newcvt_store_ptr();

    if ( submitted_cvt != NULL )
    {
        SDLM_DEBUG(" vscvtState: %d",vscvtState);
        submitted_cvt->vscvtState = vscvtState;
        status = SDLM_OK;
    }
    return status;
}

sdlm_stat_t sdlm_initiate_download_process(void)
{
#ifdef IB_TWO_WAY_DOWNLOAD
    _proc_new_vscvt (sdlm.newcvt_store, &msgCallback);
#endif /* IB_TWO_WAY_DOWNLOAD */
    return SDLM_OK;
}

sdlm_stat_t sdlm_initiate_app_download_retry(void)
{
#ifdef IB_TWO_WAY_DOWNLOAD
    _start_download (&msgCallback);
#endif /* IB_TWO_WAY_DOWNLOAD */
    return SDLM_OK;
}

sdlm_stat_t sdlm_mark_for_image_trial(void)
{
    SDLM_DEBUG("libSDLM sdlm_mark_for_reboot Rebooting CPE");
#ifdef IB_TWO_WAY_DOWNLOAD
    IMAGE_UTIL_mark_for_image_trial();
#endif /* IB_TWO_WAY_DOWNLOAD */
    return SDLM_OK;
}

sdlm_stat_t sdlm_build_send_app_download_done(void)
{
#ifdef IB_TWO_WAY_DOWNLOAD
    // Send message to DMM that the upgrade succeeded
    sdlm_msg_snd_dl_stat(sdlm.vscvt, false, SDLM_OK, NULL, &msgCallback);
#endif /* IB_TWO_WAY_DOWNLOAD */
	return SDLM_OK;
}

sdlm_stat_t sdlm_send_internal_event_async(const char *eventType)
{
    if( msgCallback.txMsg_cb != NULL \
            && msgCallback.pRxMsgData != NULL \
            && msgCallback.pTxMsgData != NULL \
            && msgCallback.rxIntMsg_cb != NULL )
    {
        return sdlm_msg_snd_internal_event_notf(&msgCallback, eventType);
    }
    else
    {
        return SDLM_FAIL;
    }
}
