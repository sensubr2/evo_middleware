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
*  Other utility functions:
*  IMAGE_UTIL_reboot_settop(...):            reboots set-top for new image trial
*  IMAGE_UTIL_get_upgrade_status():          return current upgrade status
*
*  Image Utility
*  Note: when file is included by more than one source file, link error
* @code
#include "imageutil.h"
* @endcode
* @{
*/
// -----------------------------------------------------
/**
*
*   \authors : Matthew Gerard, magerard@cisco.com
*   Platform Dependencies: Linux
*
*/
// -----------------------------------------------------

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
#include "json.h"
#include "imageutil.h"
#include "sdlm.h"
#ifdef IB_TWO_WAY_DOWNLOAD
#include <curl/curl.h>
#endif

#define TEXT_ERRORS_FILE "/tmp/text_errors"
#define TEMP_TEXT_ERRORS "/tmp/temp_text_errors"

#define REDIRECT_TO_TEXT_ERRORS_FILE  "2> " TEXT_ERRORS_FILE
// some bash magic to massage the commit error messages into one line
#define REDIRECT_ERRS_FROM_STDOUT     "&> " TEMP_TEXT_ERRORS
#define MASSAGE_ERRS     "grep 'Err' " TEMP_TEXT_ERRORS " | tr '\\n' ' '  &> " TEXT_ERRORS_FILE

#define TEXT_ERROR_MAX_LENGTH   512
#define IMAGE_DOWNLOAD_TIMEOUT (15 * 60) // in seconds

//************************helper functions*****************************/
//HELPER FUNCTIONS
static void print_command_status(const char *pCommand, int command_status);
static void convert_lowercase(char *dest_str, char *src_str);
static char *get_text_error_from_file(const char *prefix);
static int download_image(char * url, char * filename, progress_callback_t progress_cb);

char sdlmErrorText[TEXT_ERROR_MAX_LENGTH];

static void print_command_status(const char *pCommand, int command_status)
{
    if(WIFEXITED(command_status))
    {
        IMAGE_UTIL_INFO("IMAGE_UTIL: system command: %s, completed execution\n", pCommand);
    }
    else if(WIFSIGNALED(command_status))
    {
        IMAGE_UTIL_ERROR("IMAGE_UTIL: system command: %s, error->ABNORMAL TERMINATION!, sig no. = %d\n", pCommand, WTERMSIG(command_status));
    }
    else if(WIFSTOPPED(command_status))
    {
        IMAGE_UTIL_ERROR("IMAGE_UTIL: system command: %s, error->SUPPORT PROCESS STOPPED!, sig no. = %d\n", pCommand, WSTOPSIG(command_status));
    }
    else
    {
        IMAGE_UTIL_ERROR("IMGAE_UTIL: system command: %s\nunidentified error\n", pCommand);
    }
}

int runcommand(const char *pCommand)
{
    int ret_status = IMAGE_UTIL_STATUS_OK;
    int command_status = 0;

    if((command_status = system(pCommand)) != 0)
    {
        ret_status = IMAGE_UTIL_STATUS_FAIL;
    }

    print_command_status(pCommand, command_status);

    return ret_status;
}

static void convert_lowercase(char *dest_str, char *src_str)
{
    int i, len = strlen(src_str);

    for(i=0; i<len; i++)
    {
        dest_str[i] = tolower(src_str[i]);

    }
}

static char *get_text_error_from_file(const char *prefix)
{
    FILE *fp;
    char textFromFile[TEXT_ERROR_MAX_LENGTH];

    memset(sdlmErrorText, '\0', sizeof(sdlmErrorText)); // static variable
    memset(textFromFile, '\0', sizeof(textFromFile));
    if ((fp = fopen(TEXT_ERRORS_FILE, "r")) != NULL)
    {
        if (fgets(textFromFile, sizeof(textFromFile), fp) != NULL)
        {
            IMAGE_UTIL_INFO("IMAGE_UTIL: got error text: %s\n", textFromFile);
        }
        fclose(fp);
    }

    snprintf(sdlmErrorText, sizeof(sdlmErrorText),"%s%s", prefix, textFromFile);

    return sdlmErrorText;
}

static size_t write_data(void *ptr, size_t size, size_t nmemb, FILE *stream)
{
    size_t written = fwrite(ptr, size, nmemb, stream);
    return written;
}

static int download_image(char * url, char * filename, progress_callback_t progress_cb)
{
#ifdef IB_TWO_WAY_DOWNLOAD
    CURL *curl;
    FILE *fp;
    CURLcode res;
    curl = curl_easy_init();
    if (curl)
    {   IMAGE_UTIL_INFO("IMAGE_UTIL: download_image : %s\n", url);
        fp = fopen(filename,"wb");
        if(fp == NULL)
        {
            IMAGE_UTIL_ERROR("IMAGE_UTIL: Impossible to open file : %s\n", filename);
            curl_easy_cleanup(curl);
            return -1;
        }
        curl_easy_setopt(curl, CURLOPT_URL, url);
        curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, write_data);
        curl_easy_setopt(curl, CURLOPT_WRITEDATA, fp);
        curl_easy_setopt(curl, CURLOPT_NOPROGRESS, FALSE);
        curl_easy_setopt(curl, CURLOPT_PROGRESSFUNCTION, progress_cb);
        curl_easy_setopt(curl, CURLOPT_PROGRESSDATA, NULL);
        curl_easy_setopt(curl, CURLOPT_TIMEOUT, IMAGE_DOWNLOAD_TIMEOUT);
        res = curl_easy_perform(curl);
        /* always cleanup */
        curl_easy_cleanup(curl);
        fclose(fp);
    }
    return res;
#else
    return -1;
#endif /* IB_TWO_WAY_DOWNLOAD */
}

/******************image util API functions*******************************/
/**
 *  \brief \b IMAGE_UTIL_get_image
 *

 *  Perform steps to acquire new image
 *
 *  \param[in] vsCVT_image_url        This is the HTTP request structure pointer
 *
 *  \post
 *
 *  \return  IMAGE_UTIL_STATUS_OK or IMAGE_UTIL_STATUS_FAIL
 *
 *  \ingroup SDLM
 */
int IMAGE_UTIL_get_image(char * vsCVT_image_url, char* image_filename, char* errorText, progress_callback_t progress_cb)
{
    char command[IMAGE_UTIL_MAX_COMMAND_LENGTH];
    int status = IMAGE_UTIL_STATUS_OK;

    IMAGE_UTIL_INFO("IMAGE_UTIL: Enter IMAGE_UTIL_get_image, url: %s\n", vsCVT_image_url);

//--- Change to /tmp since the download is going to be from there:
    if((status = chdir ("/tmp")) != IMAGE_UTIL_STATUS_OK)
    {
        strcpy(errorText, "Failed to chdir to tmp dir");
        IMAGE_UTIL_ERROR("IMAGE_UTIL: Failed to change to local image dir, status: %s\n", status);
        return status;
    }
    IMAGE_UTIL_INFO("IMAGE_UTIL: Successfully changed to local image dir");

//---  Force remove any previous image.
    memset(command, '\0', IMAGE_UTIL_MAX_COMMAND_LENGTH);
    snprintf(command, IMAGE_UTIL_MAX_COMMAND_LENGTH, "%s '%s'", command_RemoveOldFile, image_filename);

    if((status = runcommand(command)) != IMAGE_UTIL_STATUS_OK)
    {
        strcpy(errorText, "Unable to remove old files");
        IMAGE_UTIL_ERROR("IMAGE_UTIL: error: Unable to remove file...exiting");
        return status;
    }
    IMAGE_UTIL_INFO("IMAGE_UTIL: Clean-up initial files done");

//---  Use Curl to download image
    if((status=download_image(vsCVT_image_url, image_filename, progress_cb)) != 0)
    {
#ifdef IB_TWO_WAY_DOWNLOAD
        sprintf(errorText, "curl (%d) %s", status, curl_easy_strerror((CURLcode)status));
#endif
        IMAGE_UTIL_ERROR("IMAGE_UTIL: error: Unable to download image file, errorText=%s...exiting \n", errorText);
        return status;
    }
    IMAGE_UTIL_INFO("IMAGE_UTIL: Successfully Retrieved image file");
    return IMAGE_UTIL_STATUS_OK;
}
/****************************************************************************/

/*
 * Commit image to banker.
 */
int IMAGE_UTIL_commit_image(char *image_filename, char *bankerTarget, char *image_hash, char **errorText)
{
    char command[IMAGE_UTIL_MAX_COMMAND_LENGTH];
    int status = IMAGE_UTIL_STATUS_OK;

    //--- Commit the image
    IMAGE_UTIL_INFO("IMAGE_UTIL: Commit the image to %s", bankerTarget);
    memset(command, '\0', IMAGE_UTIL_MAX_COMMAND_LENGTH);

    snprintf(command, IMAGE_UTIL_MAX_COMMAND_LENGTH, "%s '%s/%s' -b%s -m%s -t2 %s", command_BankerCommit,
            local_image_location,
            image_filename,
            bankerTarget,
            image_hash,
            REDIRECT_ERRS_FROM_STDOUT);

    if ((status = runcommand(command)) != IMAGE_UTIL_STATUS_OK)
    {
        IMAGE_UTIL_ERROR("IMAGE_UTIL: error: Unable to commit image file to banker %s, exiting", bankerTarget);
        snprintf(command, IMAGE_UTIL_MAX_COMMAND_LENGTH, "%s", MASSAGE_ERRS);
        runcommand(command); // this is already an error case; no need to check for more.
        *errorText = get_text_error_from_file("banker commit: ");
        return status;
    }

    IMAGE_UTIL_INFO("IMAGE_UTIL: Image committed to banker %s", bankerTarget);

    return status;
}


/*****************************************************************************/
int IMAGE_UTIL_get_image_filename(char * vsCVT_image_url, char **pCVT_image_filename)
{
    char image_filename[257];
    int status = IMAGE_UTIL_STATUS_OK;

    //--- Extract filename from uri
    memset(image_filename,'\0', sizeof(image_filename));

    if(basename(vsCVT_image_url) == NULL )
    {
        IMAGE_UTIL_ERROR("IMAGE_UTIL: error: Unable to retrieve filename from url...exiting");
        return IMAGE_UTIL_STATUS_FAIL;
    }

    strcpy(image_filename, basename(vsCVT_image_url));

    IMAGE_UTIL_INFO("IMAGE_UTIL: filename: %s\n", image_filename);

    *pCVT_image_filename = strdup(image_filename);

    return IMAGE_UTIL_STATUS_OK;

}

/**********************************************************************************

/**
 *  \brief \b IMAGE_UTIL_mark_for_image_trial
 *
 *  Set-top reboot.
 *
 *  \param[in]
 *
 *
 *  \post
 *
 *  \return  IMAGE_UTIL_STATUS_OK or IMAGE_UTIL_STATUS_FAIL
 *
 *  \ingroup SDLM
 */
int IMAGE_UTIL_mark_for_image_trial()
{
    char command[IMAGE_UTIL_MAX_COMMAND_LENGTH];
    int status = IMAGE_UTIL_STATUS_OK;

    memset(command, '\0', IMAGE_UTIL_MAX_COMMAND_LENGTH);
    snprintf(command, IMAGE_UTIL_MAX_COMMAND_LENGTH, "touch %s", NEW_TRIAL_IMAGE_REQUEST_FLAG_PATH);

    if(runcommand(command) != IMAGE_UTIL_STATUS_OK)
    {
        IMAGE_UTIL_ERROR("IMAGE_UTIL: error: Unable to write flag for new image request...exiting");
    }

    return status;

}

//*****************************************************************************


/***********************************************************************************

/**
 *  \brief \b IMAGE_UTIL_get_booted_image_version
 *
 *  Gets /etc/version va: format - yyyy:mm:dd:min(2):seconds(2) = 12 chars
 *  Flexible buff length (currently 50 chars) so can adapt version copy
 *  should change in version format occur in the future.
 *
 *  Note: Does not Null terminate.  Copies chars.
 *
 *  \param[in] dest_str: in/out buff to return
 *
 *  \param[in] len_dest_str: char size of dest buff
 *
 *
 *  \post
 *
 *  \return  Byte count copied
 *           or IMAGE_UTIL_STATUS_FAIL
 *
 *  \ingroup SDLM
 */
size_t IMAGE_UTIL_get_booted_image_version(char *dest_str, size_t len_dest_str)
{
    FILE *fp;
    char buff_booted_image_version[50];
    int status = IMAGE_UTIL_STATUS_OK;
    size_t len_image_version = 0;

    // Get system version value.
    if((fp = fopen(SYSTEM_IMAGE_VERSION_FILE_PATH,"r")) == NULL)
    {
        IMAGE_UTIL_ERROR("IMAGE_UTIL: Failed to open system image version file: %s", SYSTEM_IMAGE_VERSION_FILE_PATH);
        return IMAGE_UTIL_STATUS_FAIL;
    }

    if(fgets(buff_booted_image_version, sizeof(buff_booted_image_version), fp) == NULL)
    {
        IMAGE_UTIL_ERROR("IMAGE_UTIL: Couldn't get system image version");
        fclose(fp);
        return IMAGE_UTIL_STATUS_FAIL;
    }

    fclose(fp);

    len_image_version = strlen(buff_booted_image_version); // yyyy:mm:dd:min(2):seconds(2) = 12 chars,

    if(len_image_version > 0)
    {
        // strlen(buff_booted_image_version) above could have a newline and perhaps return at end of line in file,
        // so removing need be.
        if(buff_booted_image_version[len_image_version - 1] == '\n') buff_booted_image_version[--len_image_version]= '\0';
        if(buff_booted_image_version[len_image_version - 1] == '\r') buff_booted_image_version[--len_image_version]= '\0';
    }
    else
    {
        IMAGE_UTIL_ERROR("IMAGE_UTIL: system image version has invalid length.");
        return IMAGE_UTIL_STATUS_FAIL;
    }

    IMAGE_UTIL_INFO("len_image_version: %d", len_image_version);

    if(len_dest_str <= len_image_version)
    {
        IMAGE_UTIL_ERROR("IMAGE_UTIL: buffer provided too small");
        return IMAGE_UTIL_STATUS_FAIL;
    }

    strncpy(dest_str, buff_booted_image_version, len_image_version);

    return len_image_version;
}

//***********************************************************************************

/**
 *  \brief \b IMAGE_UTIL_get_upgrade_status
 *
 *  Check file flag to see whether we have just booted into a trial image;
 *  clear the flag if found.
 *
 *  \post
 *
 *  \return  IMAGE_UTIL_NO_UPGRADE_IN_PROGRESS,
 *           IMAGE_UTIL_TRIAL_VERSION_SUCCESS,
 *           or IMAGE_UTIL_STATUS_FAIL (command failures)
 *
 *  \ingroup SDLM
 */
int IMAGE_UTIL_get_upgrade_status()
{
    char command[IMAGE_UTIL_MAX_COMMAND_LENGTH];
    int status = IMAGE_UTIL_TRIAL_VERSION_SUCCESS;

    if (IS_NEW_TRIAL_IMAGE_REQUESTED)
    {
        // Clear trial image request flag (remove file).
        memset(command,'\0', IMAGE_UTIL_MAX_COMMAND_LENGTH);
        snprintf(command, IMAGE_UTIL_MAX_COMMAND_LENGTH, "%s %s", command_RemoveOldFile, NEW_TRIAL_IMAGE_REQUEST_FLAG_PATH);
        if ((runcommand(command)) != IMAGE_UTIL_STATUS_OK)
        {
            IMAGE_UTIL_ERROR("IMAGE_UTIL: error: Unable to remove file...exiting");
            status = IMAGE_UTIL_STATUS_FAIL;
        }

    }
    else
    {
        IMAGE_UTIL_INFO("IMAGE_UTIL: No firmware upgrade requested.");
        status = IMAGE_UTIL_NO_UPGRADE_IN_PROGRESS;
    }

    return status;
}

//***********************************************************************************

int IMAGE_UTIL_sdlm_status_file_update(int new_fw_download_status)
{
    int status = IMAGE_UTIL_STATUS_OK;
    json_object *jobj = NULL, *jfwstat = NULL;
    char *bufLastSWDLTime = NULL;

    // Get time of commit, MAIN-A
    if(IMAGE_UTIL_STATUS_OK != IMAGE_UTIL_get_banker_commit_datetime(&bufLastSWDLTime))
    {
        IMAGE_UTIL_ERROR("IMAGE_UTIL: error: unable to retreive LastSWDLTime from file.");
        return IMAGE_UTIL_STATUS_FAIL;
    }

    // make json like this
    //{
    //   "firmware_status":{
    //      "LastSWDLTime":"0000-00-00 00:00:00",
    //      "LastSWDLStatus":"None"
    //   }
    //}
    jobj = json_object_new_object();
    json_object_object_add (jobj, IMAGE_UTIL_STATUS_FIELD_FIRMWARE, (jfwstat = json_object_new_object()));
    json_object_object_add (jfwstat, IMAGE_UTIL_FW_STATUS_FIELD_LAST_UPDATE_TIME, json_object_new_string(bufLastSWDLTime));

    switch(new_fw_download_status)
    {
        case IMAGE_UTIL_TRIAL_VERSION_SUCCESS:
            {
                json_object_object_add (jfwstat, IMAGE_UTIL_FW_STATUS_FIELD_LAST_STATUS_STATE,
                                        json_object_new_string(IMAGE_UTIL_FW_STATUSVAL_SUCCESS));
            }
            break;
        case IMAGE_UTIL_NO_UPGRADE_IN_PROGRESS:
            {
                json_object_object_add (jfwstat, IMAGE_UTIL_FW_STATUS_FIELD_LAST_STATUS_STATE,
                                        json_object_new_string(IMAGE_UTIL_FW_STATUSVAL_NONE));
            }
            break;
        default:
            IMAGE_UTIL_ERROR("IMAGE_UTIL: error: no such sdlm upgrade status value: %d", new_fw_download_status);
            status = IMAGE_UTIL_STATUS_FAIL;
            break;
    }

    // Won't update unless have all the info needed for the json file.
    if(status == IMAGE_UTIL_STATUS_OK)
    {
        char *json = (char*)json_object_to_json_string (jobj);

        int json_sz = strlen (json) +1;
        json[json_sz] = '\0'; //Null terminate

        IMAGE_UTIL_INFO("Generated %d bytes of json: %s", json_sz, json);

        char *p_json_bytes = strdup (json);
        if (p_json_bytes)
        {
            IMAGE_UTIL_write_sdlm_status_json_file(p_json_bytes, json_sz-1); //json_sz-1 to remove null for file write
            free(p_json_bytes);
        }
    }

    if (jobj) json_object_put (jobj);
    if (bufLastSWDLTime) free(bufLastSWDLTime);

    return status;

}

int IMAGE_UTIL_write_sdlm_status_json_file(char *pJsonBuf, int jsonBufSize)
{
    int status = IMAGE_UTIL_STATUS_OK;
    char command[IMAGE_UTIL_MAX_COMMAND_LENGTH];
    FILE *pFile;

    if ((NULL == (pFile = fopen (IMAGE_UTIL_TMP_SOFTWARE_STATUS_FILE, "w")))
            || (1 != fwrite (pJsonBuf, jsonBufSize, 1, pFile)))
    {
        IMAGE_UTIL_ERROR("Error writing json to %s. size: %d", IMAGE_UTIL_TMP_SOFTWARE_STATUS_FILE, jsonBufSize);
    }
    if (pFile) fclose (pFile);

    memset(command,'\0', IMAGE_UTIL_MAX_COMMAND_LENGTH);
    snprintf(command, IMAGE_UTIL_MAX_COMMAND_LENGTH, "cp %s %s", IMAGE_UTIL_TMP_SOFTWARE_STATUS_FILE, IMAGE_UTIL_SOFTWARE_STATUS_FILE);

    if((status = runcommand(command)) != IMAGE_UTIL_STATUS_OK)
    {
        IMAGE_UTIL_ERROR("IMAGE_UTIL: error: Unable cp %s working .tmp file to %s...exiting",
                          IMAGE_UTIL_TMP_SOFTWARE_STATUS_FILE,
                          IMAGE_UTIL_SOFTWARE_STATUS_FILE);

        return status;
    }

    // Clear trial image request flag (remove file).
    memset(command,'\0', IMAGE_UTIL_MAX_COMMAND_LENGTH);
    snprintf(command, IMAGE_UTIL_MAX_COMMAND_LENGTH,"%s %s", command_RemoveOldFile, IMAGE_UTIL_TMP_SOFTWARE_STATUS_FILE);

    if((status = runcommand(command)) != IMAGE_UTIL_STATUS_OK)
    {
        IMAGE_UTIL_ERROR("IMAGE_UTIL: error: Unable to remove file %s...exiting", IMAGE_UTIL_TMP_SOFTWARE_STATUS_FILE);
        return status;
    }

}

int IMAGE_UTIL_get_banker_commit_datetime(char **pBankderCommitDateTime)
{
    int status = IMAGE_UTIL_STATUS_OK;
    FILE *pFile;
    char command[IMAGE_UTIL_MAX_COMMAND_LENGTH];
    char buffer[256];
    char datetime[30];

    memset(command,'\0', IMAGE_UTIL_MAX_COMMAND_LENGTH);
    snprintf(command, IMAGE_UTIL_MAX_COMMAND_LENGTH, "%s  > %s", command_BankerReport, BANKER_REPORT_PATH);

    if((runcommand(command)) != IMAGE_UTIL_STATUS_OK)
    {
        IMAGE_UTIL_ERROR("IMAGE_UTIL: error: unable to generate banker report file...exiting");
        return IMAGE_UTIL_STATUS_FAIL;
    }

    pFile = fopen (BANKER_REPORT_PATH , "r");

    if(pFile == NULL)
    {
        IMAGE_UTIL_ERROR("open %s failed!", BANKER_REPORT_PATH);
        return IMAGE_UTIL_STATUS_FAIL;
    }
    else
    {
        IMAGE_UTIL_INFO("%s opened", BANKER_REPORT_PATH);

        bool done = false;
        bool mainAFound = false;
        bool found = false;
        char date[11];
        char time[10];
        int fmtYearChk,fmtMonthChk,fmtDayChk,fmtHoursChk,fmtMinsChk,fmtSecondsChk;
        char iso8601FormatCheck[] = "%d-%d-%d %d:%d:%d";

        memset(date, '\0', sizeof(date));
        memset(time, '\0', sizeof(time));
        memset(datetime,'\0', sizeof(datetime));

        // The line we're looking for in MAIN-A is...
        //  Commit Message: vssrdkimg5-ptest-g8-bcm7425b2.g8.orimg [2015-04-10 16:15:16 Banker-v1.1]
        do
        {
            if(fgets(buffer, sizeof(buffer), pFile))
            {
                char *str = buffer;
                char word[256];

                while (sscanf(str, "%255s", word) == 1)
                {
                    if(!mainAFound)
                    {
                        if(strncmp("MAIN-A:", word, sizeof("MAIN-A:")) == 0)
                        {
                            mainAFound = true;
                            printf("found main-a\n");
                        }
                        break;

                    }
                    else
                    {
                        if(strncmp("Commit", word, sizeof("Commit")) == 0)
                        {
                            IMAGE_UTIL_INFO("Found: %s\n", word);
                            done = true;

                            // Move str pointer to start bracket in
                            // '[2015-04-10 16:15:16 Banker-v1.1]'
                            str=strchr(str,'[');
                            if(str == NULL)
                            {
                                IMAGE_UTIL_INFO("Error: Unable to find \'[\'\n");
                                status = IMAGE_UTIL_STATUS_FAIL;
                                break;
                            }

                            // Move str pointer
                            str++;

                            // Grab date, time
                            if(sscanf(str, "%s %s", date,time) != 2)
                            {
                                IMAGE_UTIL_ERROR("Error: Unable to find date, time\n");
                                status = IMAGE_UTIL_STATUS_FAIL;
                                break;
                            }
                            // Combine in single buf
                            sprintf(datetime,"%s %s", date, time);
                            IMAGE_UTIL_INFO("datetime: %s\n",datetime);

                            char *pDateTime = datetime;

                            // Check time format
                            if(sscanf(pDateTime,iso8601FormatCheck,
                                  &fmtYearChk,&fmtMonthChk,&fmtDayChk,
                                  &fmtHoursChk,&fmtMinsChk,&fmtSecondsChk) != 6)
                            {
                                IMAGE_UTIL_ERROR("Error: date format unknown\n");
                                status = IMAGE_UTIL_STATUS_FAIL;
                                break;
                            }
                            found = true;
                        }
                        else
                        {
                            break;
                        }
                    }
                }//while
            }//fgets
            else done = true;

        }while(done == false);

        if(found)
        {
            *pBankderCommitDateTime = strdup(datetime);
        }
        else
        {
            status = IMAGE_UTIL_STATUS_FAIL;
        }
        if(pFile) fclose(pFile);
    }
    return status;
}
}

