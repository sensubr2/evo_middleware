#include "vws_mock_internal.h"

#include "apihdtv.h"
#include "apidlddg.h"

#include "ucos.h"
#include "vws_test_util.h"

#if defined (FEATURE_PRIVATE_REF_API) || defined (FEATURE_MGW_IPC_DB_DOWNLOAD_SUPPORT)
#include "apimhsi.h"
#include "ibsi.h"
#endif

typedef ULONG TIME_STAMP;
#define END_OF_DAY              (86400)

static STATUS f_APIGetUtcNdsCurrentTime_status = OK;
static STATUS f_APINdsTimeToAnsiTimeType_status = OK;

void Mock_Set_CORE_Return_Value(VWS_MOCK_CORE_API_VALUE api, void* value)
{
    if(value)
    {
        switch(api)
        {
            case VWS_MOCK_CORE_APIGETUTCNDSCURRENTTIME_STATUS:
                f_APIGetUtcNdsCurrentTime_status = *((STATUS*)value);
                break;
            case VWS_MOCK_CORE_APINDSTIMETOANSITIMETYPE_STATUS:
                f_APINdsTimeToAnsiTimeType_status = *((STATUS*)value);
                break;
        }
    }
}

STATUS APISendSelfEvent (ULONG event, void *payload, int payload_length)
{
    return OK;
}

 /*******************************************************************************
 * ConvertTimeStampToNdsTime
 *
 * This function converts a 32-bit TIME_STAMP value to an NDS_TIME structure.
 * Timestamps are stored as seconds since 01-Jan-1970, so WILL WRAPAROUND
 * SOMETIME DURING 2106. **YOU HAVE BEEN WARNED!**
 *
 * Inputs:        time_stamp     a 32-bit TIME_STAMP
 *                p_ndsTime      points to an NDS_TIME structure in which
 *                               the converted time is returned
 * Returns:       none
 * Side effects:  none
 ******************************************************************************/
void ConvertTimeStampToNdsTime(const TIME_STAMP time_stamp, NDS_TIME *p_ndsTime)
{
  p_ndsTime->mjd = (USHORT)(time_stamp / SECONDS_PER_DAY) + MJD_01JAN1970;
  p_ndsTime->mutc = time_stamp % SECONDS_PER_DAY;
}

STATUS APIAnsiTimeTypeToNdsTime(const ULONG *ansi_time_t, NDS_TIME *nds_time)
{
    if((ansi_time_t != NULL) && (nds_time != NULL))
    {
        ConvertTimeStampToNdsTime(*ansi_time_t, nds_time);
        return(OK);
    }
    return(ERROR);
}

STATUS APIStrCpy(UBYTE *dest, const UBYTE *src)
{
    strcpy(dest, src);
    return OK;
}

STATUS APIStrnCpy(UBYTE *dest, const UBYTE *src, USHORT count)
{
    strncpy(dest, src, count);
    return OK;
}

STATUS GetUtcNdsCurrentTime(NDS_TIME *nds_time)
{
    nds_time->mjd = 40587;
    nds_time->mutc = 0;
    return OK;
}

/*******************************************************************************
 *
 *  Function Name : APIGetUtcNdsCurrentTime
 *  Description   : Gets Utc current time
 *  Parameters    :  mjd - Modified Julien Date
 *                  mutc - Modified UTC - based on the MJD principal for seconds
 *                         ie. a single ULONG is used to represent any hours, mins
 *                         and seconds in a day.
 *  Changes       :
 *  Returns       : OK or ERROR
 *
 ******************************************************************************/

STATUS APIGetUtcNdsCurrentTime(NDS_TIME *nds_time)
{
    GetUtcNdsCurrentTime(nds_time);

    return f_APIGetUtcNdsCurrentTime_status;
}

 /*******************************************************************************
  *
  *  Function Name : APIGetLocalTimeOffsetSeconds
  *  Description     : This function returns the local time offset based on the current time
  *
  *  Parameters      : seconds - local time offset (output parameter)
  *
  *  Returns         : STATUS
  *
  ******************************************************************************/
 STATUS APIGetLocalTimeOffsetSeconds(LONG *seconds)
 {
    *seconds = 0;
     return OK;
 }

 /*******************************************************************************
 * ConvertNdsTimeToTimeStamp
 *
 * This function converts an NDS_TIME structure to a 32-bit TIME_STAMP value.
 * Timestamps are stored as seconds since 01-Jan-1970, so WILL WRAPAROUND
 * SOMETIME DURING 2106. **YOU HAVE BEEN WARNED!**
 *
 * Inputs:        p_ndsTime      points to the NDS_TIME structure to be
 *                               converted
 * Returns:       32-bit TIME_STAMP
 * Side effects:  none
 ******************************************************************************/
TIME_STAMP ConvertNdsTimeToTimeStamp(const NDS_TIME *p_ndsTime)
{
  /* Avoid overflow by basing dates on 01Jan1970 */
  return (p_ndsTime->mutc + (p_ndsTime->mjd - MJD_01JAN1970) * SECONDS_PER_DAY);
}

/*******************************************************************************
 *
 *  Function Name : APINdsTimeToAnsiTimeType
 *  Description   : This function will convert an NDS_TIME to an ANSI time
 *                : (seconds since 1/1/1970)
 *
 *  Parameters    : const NDS_TIME *nds_time
 *                : ULONG *ansi_time_t
 *
 *  Changes       : ansi_time_t
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS APINdsTimeToAnsiTimeType(const NDS_TIME *nds_time, ULONG *ansi_time_t)
{
    if((ansi_time_t != NULL) && (nds_time != NULL))
    {
        *ansi_time_t = ConvertNdsTimeToTimeStamp(nds_time);
        return(f_APINdsTimeToAnsiTimeType_status);
    }
    return(ERROR);
}

#if defined (FEATURE_PRIVATE_REF_API) || defined (FEATURE_MGW_IPC_DB_DOWNLOAD_SUPPORT)
/*******************************************************************************
 *
 *  Function Name : MHSI_API_GetActiveDirectoryName
 *  Description   : This function returns active DB directory name
 *
 *  Parameters    : active_dir_name - active db directory name
 *
 *  Returns       : MHSI_API_STATUS
 *
 ******************************************************************************/
MHSI_API_STATUS MHSI_API_GetActiveDirectoryName(char* active_dir_name)
{
    if (active_dir_name != NULL)
    {
        memcpy(active_dir_name, "directory_0", 128U);
        return MHSI_API_STATUS_OK;
    }
    return MHSI_API_STATUS_INVALID_PARAMETER;
}

/*******************************************************************************
 *
 *  Function Name : RMD_GetActiveDirectory
 *  Description   : This function returns active RMD DB directory name
 *
 *  Parameters    : active_dir_name - active RMD ENC db directory name
 *
 *  Returns       : void
 *
 ******************************************************************************/
void RMD_GetActiveDirectory(char* active_rmd_dir_name)
{
    if (active_rmd_dir_name != NULL)
    {
        memcpy(active_rmd_dir_name, "rmd_enc_directory_0", 128U);
    }
}

/*******************************************************************************
 *
 *  Function Name : RMD_GetCurrentDirectoryDBName
 *  Description   : This function returns current RMD DB directory name
 *
 *  Parameters    : current_rmd_dir_name - current RMD ENC db directory name
 *
 *  Returns       : void
 *
 ******************************************************************************/
void RMD_GetCurrentDirectoryDBName(char* current_rmd_dir_name)
{
    if (current_rmd_dir_name != NULL)
    {
        memcpy(current_rmd_dir_name, "rmd_enc_directory_0", 128U);
    }
}
#endif

#ifdef FEATURE_MGW_IPC_DB_DOWNLOAD_SUPPORT
/*******************************************************************************
 *
 *  Function Name : MHSI_API_GetCurrentFileListInfo
 *  Description   : This function returns active DB list info
 *
 *  Parameters    : list_info - active db list
 *                          : number_of_db_infos_copied - number of DB info file copied
 *                          : requested_lang - DB list is required for this preferred language
 *
 *  Returns           : MHSI_API_STATUS
 *
 ******************************************************************************/
MHSI_API_STATUS MHSI_API_GetCurrentFileListInfo(MHSI_API_CURRENT_FILE_LIST_INFO *list_info,
                                            uint32_t *number_of_db_infos_copied, unsigned char* requested_lang)

{
    if ((list_info != NULL) && (number_of_db_infos_copied != NULL) && (requested_lang != NULL))
    {
        *number_of_db_infos_copied = 0;
        return MHSI_API_STATUS_OK;
    }
    return MHSI_API_STATUS_INVALID_PARAMETER;
}

/*******************************************************************************
 *
 *  Function Name : RMD_GetCurrentFileListInfo
 *  Description   : This function returns active RMD DB list info
 *
 *  Parameters    : list_info - active db list
 *                          : number_of_db_infos_copied - number of DB info file copied
 *                          : requested_lang - DB list is required for this preferred language
 *
 *  Returns       : void
 *
 ******************************************************************************/
void RMD_GetCurrentFileListInfo(void *list_info, unsigned int *number_of_db_infos_copied,
                    unsigned char* requested_lang)
{
    if ((list_info != NULL) && (number_of_db_infos_copied != NULL) && (requested_lang != NULL))
    {
        *number_of_db_infos_copied = 0;
    }
}
#endif

#ifdef FEATURE_MGW_MULTI_LANG_DB_DOWNLOAD_SUPPORT
/*******************************************************************************
 *
 *  Function Name : MHSI_API_NotifyDBStatusUpdate
 *  Description   : This function notifies IBSI/MHSI client about DB status
 *
 *  Parameters    : box_language - Client needs notification about this lang type DBs.
 *
 *  Returns       : MHSI_API_STATUS
 *
 ******************************************************************************/
MHSI_API_STATUS MHSI_API_NotifyDBStatusUpdate(char* box_language)
{
    if (box_language != NULL)
    {
        return MHSI_API_STATUS_OK;
    }
    return MHSI_API_STATUS_INVALID_PARAMETER;
}

/*******************************************************************************
 *
 *  Function Name : RMD_GetCurrentFileListInfo
 *  Description   : This function notifies IBSI client about RMD DB status
 *
 *  Parameters    : box_language - DB status is notified for this language type
 *
 *  Returns       : void
 *
 ******************************************************************************/
void RMD_NotifyDBStatusUpdate(char* box_language)
{
}

/*******************************************************************************
 *
 *  Function Name : DBS_API_NotifyLangUpdateToClient
 *  Description   : This function notifies client about language update
 *
 *  Parameters    : void
 *
 *  Returns       : void
 *
 ******************************************************************************/
void DBS_API_NotifyLangUpdateToClient(void)
{
}

/*******************************************************************************
 *
 *  Function Name : MHSI_API_SetPreferredSILang
 *  Description   : This function set preferred Si lang on language change
 *
 *  Parameters    : box_language to set
 *
 *  Returns       : MHSI_API_STATUS
 *
 ******************************************************************************/

MHSI_API_STATUS MHSI_API_SetPreferredSILang(const char* box_language)
{
    if (box_language != NULL)
    {
        return MHSI_API_STATUS_OK;
    }
    return MHSI_API_STATUS_INVALID_PARAMETER;
}

#endif/*FEATURE_MGW_MULTI_LANG_DB_DOWNLOAD_SUPPORT*/

STATUS APIDisableAllEitServices(TABLE_TYPE table)
{
    return OK;
}

STATUS APISetCoreConfigParam(CORE_CONFIG_PARAM param, TAG config_data)
{
    return OK;
}

STATUS APIRegisterSupplementarySection(UBYTE *section)
{
    return ERROR;
}

STATUS APIConvertAnsiTimeToNdsTime(struct tm *ansi_time,NDS_TIME *nds_time)
{
    return OK;
}


STATUS APIOfsGetCommLinkState(COMM_LINK_IF_TYPE comm_link_type, UBYTE if_device_no, COMM_LINK_STATE * comm_link_state)
{
    *comm_link_state = 1;
    return OK;
}
/*******************************************************************************
               FUNCTIONS USED INTERNALLY WITH IN GLOBALSEARCH MODULE
*******************************************************************************/
#if 0
GS_STATUS GLOBALSEARCH_GetNotificationHandler(_in_out_ NotifySearchStatusHandler *gs_handler)
{
    return GS_STATUS_OK;
}
#endif /* 0 */

STATUS APISetAudioPreferenceLanguage(LANG_PREF preference, ISO639 *lang)
{
    STATUS status = OK;

    return status;
}

STATUS APIDisplaySubtitles(BOOLEAN subtitles_on, XCONNECTION xconnection)
{
    STATUS status = OK;

    return status;
}

STATUS APISetSubtitleUserPref( SUBTITLE_USER_PREF sub_user_pref,
                                  XCONNECTION xconnection
                                )
{
    STATUS status = OK;

    return status;
}

GCA_STATUS APICaUserGetParentalRating(UBYTE user_id, UBYTE *param_value)
{
    return OK;
}

GCA_STATUS APICaUserSetParentalRating(UBYTE user_id, UBYTE param_value)
{
    return OK;
}

GCA_STATUS APICaUserSetPassword(UBYTE user_id, UBYTE *password, UBYTE password_length)
{
    return OK;
}

STATUS APISetSubtitlePreferenceLanguageEx( LANG_PREF preference,
                                                  ISO639 * lang,
                                                  XCONNECTION xconnection,
                                                  SUBTITLE_INFO * subtitle_info
                                                )

{
    STATUS status = OK;

    return status;
}

STATUS APIGetAVOutputPortStatus(AV_OUTPUT_PORT port, BOOLEAN *enabled)
{
    STATUS status = OK;

    return status;
}

STATUS APIGetAVPortHotPlugStatus(AV_OUTPUT_PORT port, BOOLEAN *connected)
{
    STATUS status = OK;

    return status;
}

STATUS APIEnableAVOutputPort(AV_OUTPUT_PORT port, BOOLEAN enable)
{
    STATUS status = OK;

    return status;
}

STATUS APISetAVPortResolution(AV_OUTPUT_PORT port,  VIDEO_MODE mode)
{
    STATUS status = OK;

    return status;
}

STATUS APIGetAVPortResolution(AV_OUTPUT_PORT port,  VIDEO_MODE *mode)
{
    STATUS status = OK;

    return status;
}

STATUS APISetAspectRatioAndDisplayFormat (UBYTE video_out_group_id,
              DF_SETTINGS_TYPE df_type, TV_ASPECT_RATIOS aspect_ratio,
              DISPLAY_FORMAT display_format, DF_OVERRIDE_TYPE override_type)
{
    STATUS status = OK;

    return status;
}

STATUS APIGetAspectRatioAndDisplayFormat (UBYTE video_out_group_id,
            DF_SETTINGS_TYPE df_type, TV_ASPECT_RATIOS *aspect_ratio,
            DISPLAY_FORMAT *display_format, DF_OVERRIDE_TYPE* override_type)
{
    STATUS status = OK;

    return status;
}

STATUS APIGetSTBProperty(ULONG property, ULONG max_length, UBYTE *data, ULONG *actual_length)
{
    STATUS status = OK;

    return status;
}

STATUS APIEnquireSTBIdentityEx (STB_IDENTITY_EX *identity_ex)
{
    STATUS status = OK;

    return status;
}

GCA_STATUS APICaGetCaSTBIDEx(CA_STB_IDENTITY_EX *ca_stb_identity_ex)
{
    GCA_STATUS status = OK;

    return status;
}

STATUS APIGetDownloadDiagnostic(DLD_DIAGNOSTIC *dld_diagnostic)
{
    STATUS status = OK;

    return status;
}

STATUS APIGetAVPortDiagnostics(AV_OUTPUT_PORT port, AV_PORT_DIAGS *diagnostics)
{
    STATUS status = OK;

    return status;
}

#ifdef ENABLE_NOTIFICATION_SERVICES_SUPPORT
NS_STATUS APINSRegsiterEventListener( TMS_MSG_TARGET_ID function_id,
            NS_MSG_EVENT_LISTENER_CB cb, uint32_t prv_data,
            NS_MSG_EVENT_LISTENER_H *listener_h )
{
    return NS_STATUS_OK;
}

NS_STATUS APINSUnRegsiterEventListener(NS_MSG_EVENT_LISTENER_H listener_h)
{
    return NS_STATUS_OK;
}
#endif

#ifdef MEMORY_LEAK_ANALYSIS
STATUS CMIMemoryRequest_Debug(MEMORY_TAG *p_tag, UBYTE discard, size_t size, char* file_name, ULONG line_no)
{
    return OK;
}
#else
STATUS CMIMemoryRequest(MEMORY_TAG *p_tag, UBYTE discard, size_t size)
{
    return OK;
}
#endif

#ifdef CMI_SAFE_MEM_CHECK
    STATUS CMIMemoryRelease_Debug(MEMORY_TAG *tag_in, char* file_name, ULONG line_no)
    {
        return OK;
    }

    STATUS CMIMemoryLock_Debug(MEMORY_TAG tag, void **ptr, char* file_name, ULONG line_no)
    {
        return OK;
    }

    STATUS CMIMemoryUnlock_Debug(MEMORY_TAG tag, char* file_name, ULONG line_no)
    {
        return OK;
    }

#else

    STATUS CMIMemoryRelease(MEMORY_TAG *tag)
    {
        return OK;
    }

    STATUS CMIMemoryLock(MEMORY_TAG tag, void **ptr)
    {
        return OK;
    }

    STATUS CMIMemoryUnlock(MEMORY_TAG tag)
    {
        return OK;
    }

#endif

