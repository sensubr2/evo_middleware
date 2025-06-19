/******************************************************************************
*           Copyright (c) 2006       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  VMEngine                                            *
*  Task/Module Name    :  Native part of DLNA Module                          *
*  File Name           :  natdlna.c                                           *
*  Author              :  Vijay Prakash                                       *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal DLNA module                       *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*  Last Modification                                                          *
*  -------------------------------------------------------                    *
*  $Revision:     $$Author:   $$Date:     $                                   *
*                                                                             *
******************************************************************************/

/* System common headers */
#include "type.h"

#ifdef FEATURE_MEDIA_EXTENDER
/* System common headers */
#include "device.h"
#include "xtv1_037.h"

/* Middleware specific headers */
#include "apitype.h"
#include "apisvm.h"
#include "apioig.h"
#include "apievent.h"
#include "apierror.h"

#include "navitypes.h"
#include "parambagtypes.h"
#include "parambagapi.h"
#include "naviapi.h"

/* LPS Header files */
#include "lpsapi_common.h"

/*Interactive Header Includes*/
#include "memcfg.h"
#include "appbase.h"
#include "dlna.h"
#include "applog.h"

/* VMEngine specific headers */
#ifndef FEATURE_STANDARD_JNI
#include "vm_defs.h"
#endif
#include "nds_comm.h"
#include "jni.h"
#include "com_nds.h"
#include "natutil.h"
#include "nat.h"
#include "natdlna.h"

#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params) EPGE_NATDLNA_DBG(params)
#else
    #define EPGE_DBG(params)
#endif

typedef struct _DEV_DISCOVERY_HANDLER_LIST_ENTRY
{
    ULONG    discoverySessionHandle;
    jobject  dev_disc_status_handler;
    FDMethod *notify_disc_status_methp;
    jobject  dev_update_handler;
    FDMethod *notify_dev_update_methp;
    struct _DEV_DISCOVERY_HANDLER_LIST_ENTRY *next;
} DEV_DISCOVERY_HANDLER_LIST_ENTRY;

static jobject f_browse_status_callback_obj = 0;
static FDMethod *f_browse_status_callback_meth = NULL;

static jobject   f_PlaylistQueryResponseCallbackObj = 0;
static FDMethod *f_PlaylistQueryResponseCallbackMethod = NULL;

static DEV_DISCOVERY_HANDLER_LIST_ENTRY *f_dev_handler_list_head = NULL;

static NAV_PARTIAL_DEVICE_INFO f_last_updated_device_info;

/************************** Static functions declaration ****************************/

static void RemoveDevDiscoveryHandlerEntry(_in_ ULONG session_handle);

static void NotifyJava_DeviceDiscoveryStatus(PL_ENG_DLNA_DEV_DISCOVERY_EVENT *pld,
                        ENG_DLNA_DEVICE_DISCOVERY_STATUS dev_discovery_status);

static void NotifyJava_DeviceUpdateEvent(ULONG session_handle, NAV_DEVICE_NOTIFY_TYPE device_update,
                        NAV_PARTIAL_DEVICE_INFO *nav_partial_dev_info);

static void NotifyJava_DLNABrowseStatus(_in_ ULONG session_handle, _in_ USHORT slot_index);

static void NotifyJava_PlaylistQueryResponse(ULONG session_handle, NAV_PROPERTY_QUERY_STATUS query_status, NAV_PLYALIST_CALLBACK_DATA *nav_callback_data);

static void RemoveDevDiscoveryHandlerList(Globals *gp);

static STATUS SetDevDiscoveryCallback(_in_ NatEnv *env,_in_ jobject jDLNADeviceHandler);

static STATUS PopulateHNDObject(_in_ NatEnv *env, jobject jHNDLoc, jobject jObject);

static void FillUDNIntoHNDObject(NatEnv *env, _out_ jobject jHndObject,_in_ NAV_OBJECT *nav_object);
static STATUS ComposeHNDObject(NatEnv *env, _out_ jobject jHndObject, _in_ NAV_OBJECT *nav_object);

static void RemovePlaylistQueryListener(void);

static void CreateDummyHNDObject(NatEnv *env, _out_ jobject jHndObject);

/********************************** Local Macros *****************************************/

#define CREATE_TEMP_JSTRING(env, jStr, i, c_str)            \
    if(c_str[0] != '\0')                                    \
    {                                                       \
        jStr[i] = allocateJavaStringFromUTF8ByteArray(env, c_str);  \
        set_persistent_flag((Globals *)env, jStr[i]);       \
    }                                                       \
    i++

#define RELEASE_ALL_TEMP_JSTRINGS(env, jStr, count)             \
    for (; count >= 0; count--)                                 \
    {                                                           \
        if (jStr[count] != 0)                                   \
            clear_persistent_flag((Globals *)env, jStr[count]); \
    }

/*********************  Serailzation & Deserialization functions *************************/

static void SerialiseDeviceInfo(NatEnv *env, _out_ jobject jDevice,
                                            _in_ NAV_PARTIAL_DEVICE_INFO *device_info)
{
    JNI_DLNA_DEVICE *jni_device = NULL;
    jstring jTempString[6] = {0};
    SHORT i = 0;

    EPGE_DBG(("SerialiseDeviceInfo"));

    EPGE_DBG(("Device Number: [%d]", device_info->device_number));
    EPGE_DBG(("friendly_name: [%s],\n device_type: [%s],\n control_url: [%s],\n"
        "model_number: [%s] auth_status:[%d]", device_info->friendly_name,
        device_info->device_type, device_info->control_url,
        device_info->model_number, device_info->auth_status));

    CREATE_TEMP_JSTRING(env, jTempString, i, device_info->friendly_name);
    CREATE_TEMP_JSTRING(env, jTempString, i, device_info->device_type);
    CREATE_TEMP_JSTRING(env, jTempString, i, device_info->control_url);
    CREATE_TEMP_JSTRING(env, jTempString, i, device_info->model_number);
    CREATE_TEMP_JSTRING(env, jTempString, i, device_info->udn);
    CREATE_TEMP_JSTRING(env, jTempString, i, device_info->stb_feature_list);

    /* Re-initialize i to 0, before start assigning strings to object. */
    i = 0;

    jni_device = (JNI_DLNA_DEVICE*)GET_OBJPTR(env, jDevice);

    jni_device->jFriendlyName = jTempString[i++];
    jni_device->jDeviceType = jTempString[i++];
    jni_device->jControlURL = jTempString[i++];
    jni_device->jModelNumber = jTempString[i++];
    jni_device->jUDN = jTempString[i++];
    jni_device->jSTBFeatureSet = jTempString[i];

    RELEASE_ALL_TEMP_JSTRINGS(env, jTempString, i);

    jni_device->jDeviceID = device_info->device_number;

    if ((device_info->auth_status == NAV_DEVICE_AUTH_STATUS_AUTHORISED) || 
        (device_info->auth_status == NAV_DEVICE_AUTH_STATUS_NOT_REQUIRED))
    {
        jni_device->jDeviceAuthStatus = ENG_DLNA_DEVICE_AUTHENTICATED;
    }
    else
    {
        jni_device->jDeviceAuthStatus = ENG_DLNA_DEVICE_UNAUTHENTICATED;    
    }

    jni_device->jDeviceAuthErrorCode = device_info->auth_status;
    EPGE_DBG(("SerialiseDeviceInfo: Exits"));
}

static void DeSerialiseDeviceBrowserSettings(NatEnv *env, _in_ jobject jDeviceBrowserSettings,
                                    _out_ ENG_DLNA_BROWSE_SESSION_SETTINGS *session_settings)
{
    JNI_DLNA_DEVICE *jni_device = NULL;
    JNI_DLNA_SORT_CRITERIA *jni_sort_criteria = NULL;
    JNI_DLNA_DEVICE_BROWSER_SETTINGS *jni_browser_settings = NULL;

    jni_browser_settings = (JNI_DLNA_DEVICE_BROWSER_SETTINGS*)GET_OBJPTR(
                    env, jDeviceBrowserSettings);
    JavaStringToCUBYTEArray(env, jni_browser_settings->jAcceptLanguage,
        session_settings->accept_lang, NAV_MAX_STR_LEN);

    jni_device = (JNI_DLNA_DEVICE*)GET_OBJPTR(env, jni_browser_settings->jDmsDevice);
    session_settings->device_id = jni_device->jDeviceID;

    if (jni_browser_settings->jSortCriteria != 0)
    {
        jni_sort_criteria = (JNI_DLNA_SORT_CRITERIA*)GET_OBJPTR(env,
            jni_browser_settings->jSortCriteria);
        session_settings->sort_criteria.type_of_sort = jni_sort_criteria->jSortType;
        session_settings->sort_criteria.sort_order = jni_sort_criteria->jSortOrder;
    }

    EPGE_DBG(("DeSerialiseDeviceBrowserSettings: Exits"));
}

static STATUS DeSerializeHNDObjectLocator(NatEnv *env, _in_ jobject jHNDObjLoc,
                                            _out_ ENG_DLNA_HND_OBJECT_LOC *hnd_obj_loc)
{
    STATUS status = ERROR;
    JNI_HND_LOCATOR *jni_hnd_obj_loc = NULL;

    if (jHNDObjLoc != 0)
    {
        jni_hnd_obj_loc = (JNI_HND_LOCATOR*)GET_OBJPTR(env, jHNDObjLoc);

        hnd_obj_loc->loc_type = jni_hnd_obj_loc->jLocType;
        hnd_obj_loc->object_type = jni_hnd_obj_loc->jObjectType;
        hnd_obj_loc->list_index = jni_hnd_obj_loc->jListIndex;
        hnd_obj_loc->obj_index = jni_hnd_obj_loc->jObjIndex;

        JavaStringToCUBYTEArray(env,
                            jni_hnd_obj_loc->jObjectId,
                            (UBYTE*) hnd_obj_loc->object_id,
                            NAV_MAX_STR_LEN);

        status = OK;
    }
    return status;
}

static STATUS SerialiseHNDObjectLocator(NatEnv *env, _out_ jobject jHNDObjLoc,
                                            _in_ ENG_DLNA_HND_OBJECT_LOC *hnd_obj_loc)
{
    STATUS status = ERROR;
    JNI_HND_LOCATOR *jni_hnd_obj_loc = NULL;
    jstring jTempString = 0;

    if ((jHNDObjLoc != 0) && (hnd_obj_loc != NULL))
    {
        jTempString = allocateJavaStringFromUTF8ByteArray(env, hnd_obj_loc->object_id);

        jni_hnd_obj_loc = (JNI_HND_LOCATOR*)GET_OBJPTR(env, jHNDObjLoc);

        jni_hnd_obj_loc->jObjectId = jTempString;
        jni_hnd_obj_loc->jObjectType = hnd_obj_loc->object_type;
        jni_hnd_obj_loc->jListIndex = hnd_obj_loc->list_index;
        jni_hnd_obj_loc->jObjIndex = hnd_obj_loc->obj_index;
        jni_hnd_obj_loc->jLocType = hnd_obj_loc->loc_type;

        status = OK;
    }
    return status;
}

static void DeSerializeDLNADeviceBrowseFilter(NatEnv* env, jobject jBrowseFilter,
    ENG_DLNA_DEVICE_BROWSE_FILTER *filter)
{
    USHORT index = 0;
    jint* jObjectTypes = NULL;
    JNI_DLNA_DEVICE_BROWSE_FILTER *jni_browse_filter = NULL;

    jni_browse_filter = (JNI_DLNA_DEVICE_BROWSE_FILTER *)GET_OBJPTR(env, jBrowseFilter);

    if (jni_browse_filter != NULL)
    {
        filter->num_obj_types = JARRAY_LEN(env, jni_browse_filter->jObjectTypes);

        jObjectTypes = (jint*)JARRAY_INT_DATA(env, jni_browse_filter->jObjectTypes);
        if (jObjectTypes != NULL)
        {
            for (index = 0; index < filter->num_obj_types; index++)
            {
                filter->object_types[index] = jObjectTypes[index];
            }
        }
    }

}

static STATUS DeSerializeBrowseRequestParams(NatEnv *env, _in_ jobject jDLNADeviceBrowser,
                _in_ jobject jBrowseRequestParams, _out_ ENG_DLNA_BROWSE_REQUEST *browse_params)
{
    STATUS status = ERROR;
    JNI_DLNA_BROWSER_REQUEST_PARAMS *jni_browse_request_params = NULL;
    JNI_DLNA_DEVICE_BROWSER *jni_device_browser = NULL;
    ENG_DLNA_HND_OBJECT_LOC hnd_obj_loc = {0};

    if ((env != NULL) && (jDLNADeviceBrowser != 0) && (jBrowseRequestParams != 0) &&
        (browse_params != NULL))
    {
        jni_browse_request_params =
            (JNI_DLNA_BROWSER_REQUEST_PARAMS*) GET_OBJPTR(env, jBrowseRequestParams);
        jni_device_browser =
            (JNI_DLNA_DEVICE_BROWSER *) GET_OBJPTR(env, jDLNADeviceBrowser);

        if ((jni_device_browser != NULL) && (jni_browse_request_params != NULL) &&
            (jni_browse_request_params->jHNDObjectLoc != 0))
        {
            browse_params->session_handle = jni_device_browser->jBrowserHandle;

            DeSerializeHNDObjectLocator(env, jni_browse_request_params->jHNDObjectLoc, &hnd_obj_loc);
            memcpy(browse_params->object_id, hnd_obj_loc.object_id, NAV_MAX_STR_LEN);

            DeSerializeDLNADeviceBrowseFilter(env, jni_browse_request_params->jBrowseFilter, &browse_params->browse_filter);

            browse_params->start_index = (USHORT)(jni_browse_request_params->jStartingIndex);
            browse_params->requested_count = (USHORT)(jni_browse_request_params->jRequestCount);
            browse_params->browse_type = (USHORT)(jni_browse_request_params->jBrowseType);
            status = OK;
        }
    }

    return status;
}

static void CreateDummyHNDObject(NatEnv *env, _out_ jobject jHndObject)
{
    JNI_HND_LOCATOR *jni_hnd_obj_loc = NULL;
    JNI_CDS_OBJECT *jni_hnd_obj = NULL;

    jni_hnd_obj = (JNI_CDS_OBJECT*)GET_OBJPTR(env, jHndObject);
    jni_hnd_obj_loc = (JNI_HND_LOCATOR*)GET_OBJPTR(env, jni_hnd_obj->jObjLoc);
    jni_hnd_obj_loc->jObjectType = CDS_DUMMY;
}

static void SerialiseHNDObject(NatEnv *env, _out_ jobject jHndObject,
                                        _in_ NAV_UPNP_CDS_OBJECT *hnd_object)
{
    JNI_HND_LOCATOR *jni_parent_hnd_obj_loc = NULL;
    JNI_HND_LOCATOR *jni_hnd_obj_loc = NULL;
    JNI_CDS_OBJECT *jni_hnd_obj = NULL;
    jstring jTempString[7] = {0};
    SHORT i = 0;

    CREATE_TEMP_JSTRING(env, jTempString, i, hnd_object->parent_id);
    CREATE_TEMP_JSTRING(env, jTempString, i, hnd_object->title);
    CREATE_TEMP_JSTRING(env, jTempString, i, hnd_object->creator);
    CREATE_TEMP_JSTRING(env, jTempString, i, hnd_object->class);
    CREATE_TEMP_JSTRING(env, jTempString, i, hnd_object->write_status);
    CREATE_TEMP_JSTRING(env, jTempString, i, hnd_object->icon);
    CREATE_TEMP_JSTRING(env, jTempString, i, hnd_object->id);

    jni_hnd_obj = (JNI_CDS_OBJECT*)GET_OBJPTR(env, jHndObject);
    jni_parent_hnd_obj_loc = (JNI_HND_LOCATOR*)GET_OBJPTR(env, jni_hnd_obj->jParentObjLoc);
    jni_hnd_obj_loc = (JNI_HND_LOCATOR*)GET_OBJPTR(env, jni_hnd_obj->jObjLoc);

    /* Re-initialize i to 0, before start assigning strings to object. */
    i = 0;
    jni_parent_hnd_obj_loc->jObjectId = jTempString[i++];

    /*Hardcoding for parent obj, as we get only Object ID from Navigator.*/
    jni_parent_hnd_obj_loc->jObjectType = CDS_CONTAINER;
    jni_parent_hnd_obj_loc->jListIndex = ENG_DLNA_INVALID_INDEX;
    jni_parent_hnd_obj_loc->jObjIndex = ENG_DLNA_INVALID_INDEX;
    jni_parent_hnd_obj_loc->jLocType = LOCATOR_TYPE_HND_OBJECT;

    jni_hnd_obj->jTitle = jTempString[i++];
    jni_hnd_obj->jCreator = jTempString[i++];
    jni_hnd_obj->jClass = jTempString[i++];
    jni_hnd_obj->jWriteStatus = jTempString[i++];
    jni_hnd_obj->jIconURL = jTempString[i++];
    jni_hnd_obj_loc->jObjectId = jTempString[i];

    RELEASE_ALL_TEMP_JSTRINGS(env, jTempString, i);

    jni_hnd_obj->jRestricted= hnd_object->restricted;
    jni_hnd_obj->jRating = hnd_object->rating;
}

static void SerialiseItem(NatEnv *env, _out_ jobject jHndObject,
                                            _in_ NAV_UPNP_CDS_ITEM *item)
{
    JNI_CDS_ITEM *jItem = NULL;
    jstring jTempString[3] = {0};
    SHORT i = 0;

    SerialiseHNDObject(env, jHndObject, &(item->object));

    CREATE_TEMP_JSTRING(env, jTempString, i, item->ref_id);
    CREATE_TEMP_JSTRING(env, jTempString, i, item->res);
    CREATE_TEMP_JSTRING(env, jTempString, i, item->albumArtURI);

    jItem = (JNI_CDS_ITEM*) GET_OBJPTR(env, jHndObject);

    i = 0;
    jItem->jRefID = jTempString[i++];
    jItem->jRes = jTempString[i++];
    jItem->jAlbumArtUri = jTempString[i];
    RELEASE_ALL_TEMP_JSTRINGS(env, jTempString, i);
}

static void SerialiseAudioItem(NatEnv *env, _out_ jobject jHndObject,
                                    _in_ NAV_UPNP_CDS_AUDIO_ITEM *audio_item)
{
    JNI_CDS_AUDIO_ITEM *jAudioItem = NULL;
    jstring jTempString[7] = {0};
    SHORT i = 0;

    SerialiseItem(env, jHndObject, &(audio_item->item));

    CREATE_TEMP_JSTRING(env, jTempString, i, audio_item->genre);
    CREATE_TEMP_JSTRING(env, jTempString, i, audio_item->description);
    CREATE_TEMP_JSTRING(env, jTempString, i, audio_item->long_description);
    CREATE_TEMP_JSTRING(env, jTempString, i, audio_item->publisher);
    CREATE_TEMP_JSTRING(env, jTempString, i, audio_item->language);
    CREATE_TEMP_JSTRING(env, jTempString, i, audio_item->relation);
    CREATE_TEMP_JSTRING(env, jTempString, i, audio_item->rights);

    jAudioItem = (JNI_CDS_AUDIO_ITEM*) GET_OBJPTR(env, jHndObject);

    i = 0;
    jAudioItem->jDuration = audio_item->duration;
    jAudioItem->jBitrate = audio_item->bitrate;
    jAudioItem->jGenre = jTempString[i++];
    jAudioItem->jDescription = jTempString[i++];
    jAudioItem->jLongDescription = jTempString[i++];
    jAudioItem->jPublisher = jTempString[i++];
    jAudioItem->jLanguage = jTempString[i++];
    jAudioItem->jRelation = jTempString[i++];
    jAudioItem->jRights = jTempString[i];
    RELEASE_ALL_TEMP_JSTRINGS(env, jTempString, i);
}

static void SerialiseMusicTrack(NatEnv *env, _out_ jobject jHndObject,
                                    _in_ NAV_UPNP_CDS_MUSIC_TRACK *music_track)
{
    JNI_CDS_MUSIC_TRACK *jMusicTrack = NULL;
    jstring jTempString[8] = {0};
    SHORT i = 0;

    SerialiseAudioItem(env, jHndObject, &(music_track->audio_item));

    CREATE_TEMP_JSTRING(env, jTempString, i, music_track->artist);
    CREATE_TEMP_JSTRING(env, jTempString, i, music_track->album);
    CREATE_TEMP_JSTRING(env, jTempString, i, music_track->original_track_number);
    CREATE_TEMP_JSTRING(env, jTempString, i, music_track->playlist);
    CREATE_TEMP_JSTRING(env, jTempString, i, music_track->storage_medium);
    CREATE_TEMP_JSTRING(env, jTempString, i, music_track->contributor);
    CREATE_TEMP_JSTRING(env, jTempString, i, music_track->date);
    CREATE_TEMP_JSTRING(env, jTempString, i, music_track->time);

    jMusicTrack = (JNI_CDS_MUSIC_TRACK*) GET_OBJPTR(env, jHndObject);

    i = 0;
    jMusicTrack->jArtist = jTempString[i++];
    jMusicTrack->jAlbum = jTempString[i++];
    jMusicTrack->jOriginal_track_number = jTempString[i++];
    jMusicTrack->jPlaylist = jTempString[i++];
    jMusicTrack->jStorage_medium = jTempString[i++];
    jMusicTrack->jContributor = jTempString[i++];
    jMusicTrack->jDate = jTempString[i++];
    jMusicTrack->jTime = jTempString[i];
    RELEASE_ALL_TEMP_JSTRINGS(env, jTempString, i);
}

static void SerialiseAudioBroadCast(NatEnv *env, _out_ jobject jHndObject,
                            _in_ NAV_UPNP_CDS_AUDIO_BROADCAST *audio_broadcast)
{
    JNI_CDS_AUDIO_BROADCAST *jAudioBroadCast = NULL;
    jstring jTempString[5] = {0};
    SHORT i = 0;

    SerialiseAudioItem(env, jHndObject, &(audio_broadcast->audio_item));

    CREATE_TEMP_JSTRING(env, jTempString, i, audio_broadcast->region);
    CREATE_TEMP_JSTRING(env, jTempString, i, audio_broadcast->radio_call_sign);
    CREATE_TEMP_JSTRING(env, jTempString, i, audio_broadcast->radio_station_id);
    CREATE_TEMP_JSTRING(env, jTempString, i, audio_broadcast->radio_band);
    CREATE_TEMP_JSTRING(env, jTempString, i, audio_broadcast->channel_num);

    jAudioBroadCast = (JNI_CDS_AUDIO_BROADCAST*) GET_OBJPTR(env, jHndObject);

    i = 0;
    jAudioBroadCast->jRegion = jTempString[i++];
    jAudioBroadCast->jRadioCallSign = jTempString[i++];
    jAudioBroadCast->jRadioStationId = jTempString[i++];
    jAudioBroadCast->jRadioBand = jTempString[i++];
    jAudioBroadCast->jChannelNum = jTempString[i];
    RELEASE_ALL_TEMP_JSTRINGS(env, jTempString, i);
}

static void SerialiseAudioBook(NatEnv *env, _out_ jobject jHndObject,
                                    _in_ NAV_UPNP_CDS_AUDIO_BOOK *audio_book)
{
    JNI_CDS_AUDIO_BOOK *jAudioBook = NULL;
    jstring jTempString[5] = {0};
    SHORT i = 0;

    SerialiseAudioItem(env, jHndObject, &(audio_book->audio_item));

    CREATE_TEMP_JSTRING(env, jTempString, i, audio_book->storage_medium);
    CREATE_TEMP_JSTRING(env, jTempString, i, audio_book->producer);
    CREATE_TEMP_JSTRING(env, jTempString, i, audio_book->contributor);
    CREATE_TEMP_JSTRING(env, jTempString, i, audio_book->date);
    CREATE_TEMP_JSTRING(env, jTempString, i, audio_book->time);

    jAudioBook = (JNI_CDS_AUDIO_BOOK*) GET_OBJPTR(env, jHndObject);

    i = 0;
    jAudioBook->jStorageMedium = jTempString[i++];
    jAudioBook->jProducer = jTempString[i++];
    jAudioBook->jContributor = jTempString[i++];
    jAudioBook->jDate = jTempString[i++];
    jAudioBook->jTime = jTempString[i];
    RELEASE_ALL_TEMP_JSTRINGS(env, jTempString, i);
}

static void SerialiseVideoItem(NatEnv *env, _out_ jobject jHndObject,
                                    _in_ NAV_UPNP_CDS_VIDEO_ITEM *video_item)
{
    JNI_CDS_VIDEO_ITEM *jVideoItem = NULL;
    jstring jTempString[9] = {0};
    SHORT i = 0;

    SerialiseItem(env, jHndObject, &(video_item->item));

    CREATE_TEMP_JSTRING(env, jTempString, i, video_item->genre);
    CREATE_TEMP_JSTRING(env, jTempString, i, video_item->long_description);
    CREATE_TEMP_JSTRING(env, jTempString, i, video_item->producer);
    CREATE_TEMP_JSTRING(env, jTempString, i, video_item->actor);
    CREATE_TEMP_JSTRING(env, jTempString, i, video_item->director);
    CREATE_TEMP_JSTRING(env, jTempString, i, video_item->description);
    CREATE_TEMP_JSTRING(env, jTempString, i, video_item->publisher);
    CREATE_TEMP_JSTRING(env, jTempString, i, video_item->language);
    CREATE_TEMP_JSTRING(env, jTempString, i, video_item->relation);

    jVideoItem = (JNI_CDS_VIDEO_ITEM*) GET_OBJPTR(env, jHndObject);

    i = 0;
    jVideoItem->jGenre = jTempString[i++];
    jVideoItem->jLongDescription = jTempString[i++];
    jVideoItem->jProducer = jTempString[i++];
    jVideoItem->jActor = jTempString[i++];
    jVideoItem->jDirector = jTempString[i++];
    jVideoItem->jDescription = jTempString[i++];
    jVideoItem->jPublisher = jTempString[i++];
    jVideoItem->jLanguage = jTempString[i++];
    jVideoItem->jRelation = jTempString[i];
    RELEASE_ALL_TEMP_JSTRINGS(env, jTempString, i);

    jVideoItem->jDuration = video_item->duration;
    jVideoItem->jBitrate = video_item->bitrate;
    jVideoItem->jResolutionHeight = video_item->resolution.height;
    jVideoItem->jResolutionWidth = video_item->resolution.width;
    jVideoItem->jLocalLastViewedPosition = video_item->last_position_this_stb;
    jVideoItem->jGlobalLastViewedPosition = video_item->last_position_most_recent_stb;
    jVideoItem->jLocalLastViewedTimePosition = video_item->last_time_position_this_stb;
    jVideoItem->jGlobalLastViewedTimePosition = video_item->last_time_position_most_recent_stb;
}

static void SerialiseMovie(NatEnv *env, _out_ jobject jHndObject,
                             _in_ NAV_UPNP_CDS_MOVIE *movie)
{
    JNI_CDS_MOVIE *jMovie = NULL;
    jstring jTempString[5] = {0};
    SHORT i = 0;

    SerialiseVideoItem(env, jHndObject, &(movie->video_item));

    CREATE_TEMP_JSTRING(env, jTempString, i, movie->storage_medium);
    CREATE_TEMP_JSTRING(env, jTempString, i, movie->dvd_region_code);
    CREATE_TEMP_JSTRING(env, jTempString, i, movie->channel_name);
    CREATE_TEMP_JSTRING(env, jTempString, i, movie->scheduled_start_time);
    CREATE_TEMP_JSTRING(env, jTempString, i, movie->scheduled_end_time);

    jMovie = (JNI_CDS_MOVIE*) GET_OBJPTR(env, jHndObject);

    i = 0;
    jMovie->jStorageMedium = jTempString[i++];
    jMovie->jDvdRegionCode = jTempString[i++];
    jMovie->jChannelName = jTempString[i++];
    jMovie->jScheduledStartTime = jTempString[i++];
    jMovie->jScheduledEndTime = jTempString[i];
    RELEASE_ALL_TEMP_JSTRINGS(env, jTempString, i);
}

static void SerialiseVideoBroadcast(NatEnv *env, _out_ jobject jHndObject,
                            _in_ NAV_UPNP_CDS_VIDEO_BROADCAST *video_broadcast)
{
    JNI_CDS_VIDEO_BROADCAST *jVideoBroadCast = NULL;
    jstring jTempString[2] = {0};
    SHORT i = 0;

    SerialiseVideoItem(env, jHndObject, &(video_broadcast->video_item));

    CREATE_TEMP_JSTRING(env, jTempString, i, video_broadcast->region);
    CREATE_TEMP_JSTRING(env, jTempString, i, video_broadcast->channel_number);

    jVideoBroadCast = (JNI_CDS_VIDEO_BROADCAST*) GET_OBJPTR(env, jHndObject);

    i = 0;
    jVideoBroadCast->jRegion = jTempString[i++];
    jVideoBroadCast->jChannelNumber = jTempString[i];
    RELEASE_ALL_TEMP_JSTRINGS(env, jTempString, i);
}

static void SerialiseMusicVideoclip(NatEnv *env, _out_ jobject jHndObject,
                            _in_ NAV_UPNP_CDS_MUSIC_VIDEOCLIP *music_video_clip)
{
    JNI_CDS_MUSIC_VIDEOCLIP *jMusicVideoclip = NULL;
    jstring jTempString[9] = {0};
    SHORT i = 0;

    SerialiseVideoItem(env, jHndObject, &(music_video_clip->video_item));

    CREATE_TEMP_JSTRING(env, jTempString, i, music_video_clip->artist);
    CREATE_TEMP_JSTRING(env, jTempString, i, music_video_clip->storage_medium);
    CREATE_TEMP_JSTRING(env, jTempString, i, music_video_clip->album);
    CREATE_TEMP_JSTRING(env, jTempString, i, music_video_clip->scheduled_start_time);
    CREATE_TEMP_JSTRING(env, jTempString, i, music_video_clip->scheduled_end_time);
    CREATE_TEMP_JSTRING(env, jTempString, i, music_video_clip->director);
    CREATE_TEMP_JSTRING(env, jTempString, i, music_video_clip->contributor);
    CREATE_TEMP_JSTRING(env, jTempString, i, music_video_clip->date);
    CREATE_TEMP_JSTRING(env, jTempString, i, music_video_clip->time);

    jMusicVideoclip = (JNI_CDS_MUSIC_VIDEOCLIP*) GET_OBJPTR(env, jHndObject);

    i = 0;
    jMusicVideoclip->jArtist = jTempString[i++];
    jMusicVideoclip->jStorageMedium = jTempString[i++];
    jMusicVideoclip->jAlbum = jTempString[i++];
    jMusicVideoclip->jScheduledStartTime = jTempString[i++];
    jMusicVideoclip->jScheduledEndTime = jTempString[i++];
    jMusicVideoclip->jDirector = jTempString[i++];
    jMusicVideoclip->jContributor = jTempString[i++];
    jMusicVideoclip->jDate = jTempString[i++];
    jMusicVideoclip->jTime = jTempString[i];
    RELEASE_ALL_TEMP_JSTRINGS(env, jTempString, i);
}

static void SerialiseImageItem(NatEnv *env, _out_ jobject jHndObject,
                                    _in_ NAV_UPNP_CDS_IMAGE_ITEM *image_item)
{
    JNI_CDS_IMAGE_ITEM *jImageItem = NULL;
    jstring jTempString[7] = {0};
    SHORT i = 0;

    SerialiseItem(env, jHndObject,&(image_item->item));

    CREATE_TEMP_JSTRING(env, jTempString, i, image_item->long_description);
    CREATE_TEMP_JSTRING(env, jTempString, i, image_item->storage_medium);
    CREATE_TEMP_JSTRING(env, jTempString, i, image_item->description);
    CREATE_TEMP_JSTRING(env, jTempString, i, image_item->publisher);
    CREATE_TEMP_JSTRING(env, jTempString, i, image_item->date);
    CREATE_TEMP_JSTRING(env, jTempString, i, image_item->time);
    CREATE_TEMP_JSTRING(env, jTempString, i, image_item->rights);

    jImageItem = (JNI_CDS_IMAGE_ITEM*) GET_OBJPTR(env, jHndObject);

    i = 0;
    jImageItem->jLongDescription = jTempString[i++];
    jImageItem->jStorageMedium = jTempString[i++];
    jImageItem->jDescription = jTempString[i++];
    jImageItem->jPublisher = jTempString[i++];
    jImageItem->jDate = jTempString[i++];
    jImageItem->jTime = jTempString[i++];
    jImageItem->jRights = jTempString[i];
    RELEASE_ALL_TEMP_JSTRINGS(env, jTempString, i);

    jImageItem->jResolutionHeight = image_item->resolution.height;
    jImageItem->jResolutionWidth = image_item->resolution.width;
    jImageItem->jSize = image_item->size;
}

static void SerialisePhoto(NatEnv *env, _out_ jobject jHndObject,
                                _in_ NAV_UPNP_CDS_PHOTO *photo)
{
    JNI_CDS_PHOTO *jPhoto = NULL;
    jstring jTempString = 0;

    SerialiseImageItem(env, jHndObject, &(photo->image_item));

    jTempString = allocateJavaStringFromUTF8ByteArray(env, photo->album);

    jPhoto = (JNI_CDS_PHOTO*) GET_OBJPTR(env, jHndObject);
    jPhoto->jAlbum = jTempString;
}

static void SerialisePlaylistItem(NatEnv *env, _out_ jobject jHndObject,
                                _in_ NAV_UPNP_CDS_PLAYLIST_ITEM *playlist_item)
{
    JNI_CDS_PLAYLIST_ITEM *jPlaylistItem = NULL;
    jstring jTempString[8] = {0};
    SHORT i = 0;

    SerialiseItem(env, jHndObject, &(playlist_item->item));

    CREATE_TEMP_JSTRING(env, jTempString, i, playlist_item->artist);
    CREATE_TEMP_JSTRING(env, jTempString, i, playlist_item->genre);
    CREATE_TEMP_JSTRING(env, jTempString, i, playlist_item->long_description);
    CREATE_TEMP_JSTRING(env, jTempString, i, playlist_item->storage_medium);
    CREATE_TEMP_JSTRING(env, jTempString, i, playlist_item->description);
    CREATE_TEMP_JSTRING(env, jTempString, i, playlist_item->date);
    CREATE_TEMP_JSTRING(env, jTempString, i, playlist_item->time);
    CREATE_TEMP_JSTRING(env, jTempString, i, playlist_item->language);

    jPlaylistItem = (JNI_CDS_PLAYLIST_ITEM*) GET_OBJPTR(env, jHndObject);

    i = 0;
    jPlaylistItem->jArtist = jTempString[i++];
    jPlaylistItem->jGenre = jTempString[i++];
    jPlaylistItem->jLongDescription = jTempString[i++];
    jPlaylistItem->jStorageMedium = jTempString[i++];
    jPlaylistItem->jDescription = jTempString[i++];
    jPlaylistItem->jDate = jTempString[i++];
    jPlaylistItem->jTime = jTempString[i++];
    jPlaylistItem->jLanguage = jTempString[i];
    RELEASE_ALL_TEMP_JSTRINGS(env, jTempString, i);
}


static void SerialiseTextItem(NatEnv *env, _out_ jobject jHndObject,
                                        _in_ NAV_UPNP_CDS_TEXT_ITEM *text_item)
{
    JNI_CDS_TEXT_ITEM *jTextItem = NULL;
    jstring jTempString[12] = {0};
    SHORT i = 0;

    SerialiseItem(env, jHndObject, &(text_item->item));

    CREATE_TEMP_JSTRING(env, jTempString, i, text_item->author);
    CREATE_TEMP_JSTRING(env, jTempString, i, text_item->protection);
    CREATE_TEMP_JSTRING(env, jTempString, i, text_item->long_description);
    CREATE_TEMP_JSTRING(env, jTempString, i, text_item->storage_medium);
    CREATE_TEMP_JSTRING(env, jTempString, i, text_item->description);
    CREATE_TEMP_JSTRING(env, jTempString, i, text_item->publisher);
    CREATE_TEMP_JSTRING(env, jTempString, i, text_item->contributor);
    CREATE_TEMP_JSTRING(env, jTempString, i, text_item->date);
    CREATE_TEMP_JSTRING(env, jTempString, i, text_item->time);
    CREATE_TEMP_JSTRING(env, jTempString, i, text_item->relation);
    CREATE_TEMP_JSTRING(env, jTempString, i, text_item->language);
    CREATE_TEMP_JSTRING(env, jTempString, i, text_item->rights);

    jTextItem = (JNI_CDS_TEXT_ITEM*) GET_OBJPTR(env, jHndObject);

    i = 0;
    jTextItem->jAuthor= jTempString[i++];
    jTextItem->jProtection= jTempString[i++];
    jTextItem->jLongDescription= jTempString[i++];
    jTextItem->jStorageMedium= jTempString[i++];
    jTextItem->jDescription= jTempString[i++];
    jTextItem->jPublisher= jTempString[i++];
    jTextItem->jContributor= jTempString[i++];
    jTextItem->jDate= jTempString[i++];
    jTextItem->jTime = jTempString[i++];
    jTextItem->jRelation= jTempString[i++];
    jTextItem->jLanguage= jTempString[i++];
    jTextItem->jRights= jTempString[i];
    RELEASE_ALL_TEMP_JSTRINGS(env, jTempString, i);
}

static void SerialiseContainer(NatEnv *env, _out_ jobject jHndObject,
                                    _in_ NAV_UPNP_CDS_CONTAINER *container)
{
    JNI_CDS_CONTAINER *jContainer = NULL;
    jstring jTempString[2] = {0};
    SHORT i = 0;

    SerialiseHNDObject(env, jHndObject, &(container->object));

    CREATE_TEMP_JSTRING(env, jTempString, i, container->create_class);
    CREATE_TEMP_JSTRING(env, jTempString, i, container->search_class);

    jContainer = (JNI_CDS_CONTAINER*) GET_OBJPTR(env, jHndObject);

    i = 0;
    jContainer->jCreateClass = jTempString[i++];
    jContainer->jSearchClass = jTempString[i];
    RELEASE_ALL_TEMP_JSTRINGS(env, jTempString, i);

    jContainer->jChildCount = container->child_count;
    jContainer->jSearchable = container->searchable;
    jContainer->jRestricted = container->restricted;
}

static void SerialiseAlbum(NatEnv *env, _out_ jobject jHndObject,
                                            _in_ NAV_UPNP_CDS_ALBUM *album)
{
    JNI_CDS_ALBUM *jAlbum = NULL;
    jstring jTempString[9] = {0};
    SHORT i = 0;

    SerialiseContainer(env, jHndObject, &(album->container));

    CREATE_TEMP_JSTRING(env, jTempString, i, album->storage_medium);
    CREATE_TEMP_JSTRING(env, jTempString, i, album->long_description);
    CREATE_TEMP_JSTRING(env, jTempString, i, album->description);
    CREATE_TEMP_JSTRING(env, jTempString, i, album->publisher);
    CREATE_TEMP_JSTRING(env, jTempString, i, album->contributor);
    CREATE_TEMP_JSTRING(env, jTempString, i, album->date);
    CREATE_TEMP_JSTRING(env, jTempString, i, album->time);
    CREATE_TEMP_JSTRING(env, jTempString, i, album->relation);
    CREATE_TEMP_JSTRING(env, jTempString, i, album->rights);

    jAlbum = (JNI_CDS_ALBUM*) GET_OBJPTR(env, jHndObject);

    i = 0;
    jAlbum->jStorageMedium = jTempString[i++];
    jAlbum->jLongDescription = jTempString[i++];
    jAlbum->jDescription = jTempString[i++];
    jAlbum->jPublisher = jTempString[i++];
    jAlbum->jContributor = jTempString[i++];
    jAlbum->jDate = jTempString[i++];
    jAlbum->jTime = jTempString[i++];
    jAlbum->jRelation = jTempString[i++];
    jAlbum->jRights = jTempString[i];
    RELEASE_ALL_TEMP_JSTRINGS(env, jTempString, i);
}

static void SerialiseMusicAlbum(NatEnv *env, _out_ jobject jHndObject,
                                    _in_ NAV_UPNP_CDS_MUSIC_ALBUM *music_album)
{
    JNI_CDS_MUSIC_ALBUM *jMusicAlbum = NULL;
    jstring jTempString[5] = {0};
    SHORT i = 0;

    SerialiseAlbum(env, jHndObject, &(music_album->album));

    CREATE_TEMP_JSTRING(env, jTempString, i, music_album->artist);
    CREATE_TEMP_JSTRING(env, jTempString, i, music_album->genre);
    CREATE_TEMP_JSTRING(env, jTempString, i, music_album->producer);
    CREATE_TEMP_JSTRING(env, jTempString, i, music_album->albumArt_url);
    CREATE_TEMP_JSTRING(env, jTempString, i, music_album->toc);

    jMusicAlbum = (JNI_CDS_MUSIC_ALBUM*) GET_OBJPTR(env, jHndObject);

    i = 0;
    jMusicAlbum->jArtist = jTempString[i++];
    jMusicAlbum->jGenre = jTempString[i++];
    jMusicAlbum->jProducer = jTempString[i++];
    jMusicAlbum->jAlbumArtUrl = jTempString[i++];
    jMusicAlbum->jToc = jTempString[i];
    RELEASE_ALL_TEMP_JSTRINGS(env, jTempString, i);
}

static void SerialiseGenre(NatEnv *env, _out_ jobject jHndObject,
                                            _in_ NAV_UPNP_CDS_GENRE *genre)
{
    JNI_CDS_GENRE *jGenre = NULL;
    jstring jTempString[2] = {0};
    SHORT i = 0;

    SerialiseContainer(env, jHndObject, &(genre->container));

    CREATE_TEMP_JSTRING(env, jTempString, i, genre->long_description);
    CREATE_TEMP_JSTRING(env, jTempString, i, genre->description);

    jGenre = (JNI_CDS_GENRE*) GET_OBJPTR(env, jHndObject);

    i = 0;
    jGenre->jLongDescription = jTempString[i++];
    jGenre->jDescription = jTempString[i];
    RELEASE_ALL_TEMP_JSTRINGS(env, jTempString, i);
}

static void SerialiseMusicGenre(NatEnv *env, _out_ jobject jHndObject,
                                    _in_ NAV_UPNP_CDS_MUSIC_GENRE *music_genre)
{
    SerialiseGenre(env, jHndObject, &(music_genre->genre));
}

static void SerialiseMovieGenre(NatEnv *env, _out_ jobject jHndObject,
                                    _in_ NAV_UPNP_CDS_MOVIE_GENRE *movie_genre)
{
    SerialiseGenre(env, jHndObject, &(movie_genre->genre));
}

static void SerialisePlaylistItemContainer(NatEnv *env, _out_ jobject jHndObject,
                    _in_ NAV_UPNP_CDS_PLAYLIST_CONTAINER *playlist_container)
{
    JNI_CDS_PLAYLIST_CONTAINER *jPlaylistItemContainer = NULL;
    jstring jTempString[11] = {0};
    SHORT i = 0;

    SerialiseContainer(env, jHndObject, &(playlist_container->container));

    CREATE_TEMP_JSTRING(env, jTempString, i, playlist_container->artist);
    CREATE_TEMP_JSTRING(env, jTempString, i, playlist_container->genre);
    CREATE_TEMP_JSTRING(env, jTempString, i, playlist_container->long_description);
    CREATE_TEMP_JSTRING(env, jTempString, i, playlist_container->producer);
    CREATE_TEMP_JSTRING(env, jTempString, i, playlist_container->storage_medium);
    CREATE_TEMP_JSTRING(env, jTempString, i, playlist_container->description);
    CREATE_TEMP_JSTRING(env, jTempString, i, playlist_container->contributor);
    CREATE_TEMP_JSTRING(env, jTempString, i, playlist_container->date);
    CREATE_TEMP_JSTRING(env, jTempString, i, playlist_container->time);
    CREATE_TEMP_JSTRING(env, jTempString, i, playlist_container->language);
    CREATE_TEMP_JSTRING(env, jTempString, i, playlist_container->rights);

    jPlaylistItemContainer = (JNI_CDS_PLAYLIST_CONTAINER*) GET_OBJPTR(env, jHndObject);

    i = 0;
    jPlaylistItemContainer->jArtist = jTempString[i++];
    jPlaylistItemContainer->jGenre = jTempString[i++];
    jPlaylistItemContainer->jLongDescription = jTempString[i++];
    jPlaylistItemContainer->jProducer = jTempString[i++];
    jPlaylistItemContainer->jStorageMedium = jTempString[i++];
    jPlaylistItemContainer->jDescription = jTempString[i++];
    jPlaylistItemContainer->jContributor = jTempString[i++];
    jPlaylistItemContainer->jDate = jTempString[i++];
    jPlaylistItemContainer->jTime = jTempString[i++];
    jPlaylistItemContainer->jLanguage = jTempString[i++];
    jPlaylistItemContainer->jRights = jTempString[i];
    RELEASE_ALL_TEMP_JSTRINGS(env, jTempString, i);
}

static void SerialisePerson(NatEnv *env, _out_ jobject jHndObject, _in_ NAV_UPNP_CDS_PERSON *person)
{
    JNI_CDS_PERSON *jPerson = NULL;
    jstring jTempString = 0;

    SerialiseContainer(env, jHndObject, &(person->container));

    jTempString = allocateJavaStringFromUTF8ByteArray(env, person->language);

    jPerson = (JNI_CDS_PERSON*) GET_OBJPTR(env, jHndObject);
    jPerson->jLanguage = jTempString;
}

static void SerialiseMusicArtist(NatEnv *env, _out_ jobject jHndObject,
                                _in_ NAV_UPNP_CDS_MUSIC_ARTIST *music_artist)
{
    JNI_CDS_MUSIC_ARTIST *jMusicArtist = NULL;
    jstring jTempString[2] = {0};
    SHORT i = 0;

    SerialisePerson(env, jHndObject, &(music_artist->person));

    CREATE_TEMP_JSTRING(env, jTempString, i, music_artist->genre);
    CREATE_TEMP_JSTRING(env, jTempString, i, music_artist->artist_discography_uri);

    jMusicArtist = (JNI_CDS_MUSIC_ARTIST*) GET_OBJPTR(env, jHndObject);

    i = 0;
    jMusicArtist->jGenre = jTempString[i++];
    jMusicArtist->jArtistDiscographyUri = jTempString[i];
    RELEASE_ALL_TEMP_JSTRINGS(env, jTempString, i);
}

static void SerialiseStorageSystem(NatEnv *env, _out_ jobject jHndObject,
                            _in_ NAV_UPNP_CDS_STORAGE_SYSTEM *storage_system)
{
    JNI_CDS_STORAGE_SYSTEM *jStorageSystem = NULL;
    jstring jTempString[5] = {0};
    SHORT i = 0;

    SerialiseContainer(env, jHndObject, &(storage_system->container));

    CREATE_TEMP_JSTRING(env, jTempString, i, storage_system->storage_total);
    CREATE_TEMP_JSTRING(env, jTempString, i, storage_system->storage_used);
    CREATE_TEMP_JSTRING(env, jTempString, i, storage_system->storage_free);
    CREATE_TEMP_JSTRING(env, jTempString, i, storage_system->storage_max_partition);
    CREATE_TEMP_JSTRING(env, jTempString, i, storage_system->storage_medium);

    jStorageSystem = (JNI_CDS_STORAGE_SYSTEM*) GET_OBJPTR(env, jHndObject);

    i = 0;
    jStorageSystem->jStorageTotal = jTempString[i++];
    jStorageSystem->jStorageUsed = jTempString[i++];
    jStorageSystem->jStorageFree = jTempString[i++];
    jStorageSystem->jStorageMaxPartition = jTempString[i++];
    jStorageSystem->jStorageMedium = jTempString[i];
    RELEASE_ALL_TEMP_JSTRINGS(env, jTempString, i);
}

static void SerialiseStorageVolume(NatEnv *env, _out_ jobject jHndObject,
                            _in_ NAV_UPNP_CDS_STORAGE_VOLUME *storage_volume)
{
    JNI_CDS_STORAGE_VOLUME *jStorageVolume = NULL;
    jstring jTempString[4] = {0};
    SHORT i = 0;

    SerialiseContainer(env, jHndObject, &(storage_volume->container));

    CREATE_TEMP_JSTRING(env, jTempString, i, storage_volume->storage_total);
    CREATE_TEMP_JSTRING(env, jTempString, i, storage_volume->storage_used);
    CREATE_TEMP_JSTRING(env, jTempString, i, storage_volume->storage_free);
    CREATE_TEMP_JSTRING(env, jTempString, i, storage_volume->storage_medium);

    jStorageVolume = (JNI_CDS_STORAGE_VOLUME*) GET_OBJPTR(env, jHndObject);

    i = 0;
    jStorageVolume->jStorageTotal = jTempString[i++];
    jStorageVolume->jStorageUsed = jTempString[i++];
    jStorageVolume->jStorageFree = jTempString[i++];
    jStorageVolume->jStorageMedium = jTempString[i];
    RELEASE_ALL_TEMP_JSTRINGS(env, jTempString, i);
}

static void SerialiseStorageFolder(NatEnv *env, _out_ jobject jHndObject,
                            _in_ NAV_UPNP_CDS_STORAGE_FOLDER *storage_folder)
{
    JNI_CDS_STORAGE_FOLDER *jStorageFolder = NULL;
    jstring jTempString = 0;

    SerialiseContainer(env, jHndObject, &(storage_folder->container));

    jTempString = allocateJavaStringFromUTF8ByteArray(env, storage_folder->storage_used);

    jStorageFolder = (JNI_CDS_STORAGE_FOLDER*) GET_OBJPTR(env, jHndObject);
    jStorageFolder->jStorageUsed= jTempString;
}

static STATUS DeSerialiseHNDObject(NatEnv *env, _out_ jobject jHndObject, _in_ NAV_UPNP_CDS_OBJECT *hnd_object)
{
    JNI_CDS_OBJECT *jni_hnd_obj = NULL;
    ENG_DLNA_HND_OBJECT_LOC hnd_obj_loc = {0};
    STATUS status = ERROR;

    jni_hnd_obj = (JNI_CDS_OBJECT*)GET_OBJPTR(env, jHndObject);

    if (jni_hnd_obj != NULL)
    {
        if ((jni_hnd_obj->jObjLoc != 0) && (jni_hnd_obj->jParentObjLoc != 0))
        {
            DeSerializeHNDObjectLocator(env, jni_hnd_obj->jObjLoc, &hnd_obj_loc);
            memcpy(hnd_object->id, hnd_obj_loc.object_id, NAV_MAX_STR_LEN);

            DeSerializeHNDObjectLocator(env, jni_hnd_obj->jParentObjLoc, &hnd_obj_loc);
            memcpy(hnd_object->parent_id, hnd_obj_loc.object_id, NAV_MAX_STR_LEN);

            JavaStringToUTF8ByteArray(env,
                                jni_hnd_obj->jTitle,
                                (UBYTE*) hnd_object->title,
                                NAV_MAX_STR_LEN);

            JavaStringToUTF8ByteArray(env,
                                jni_hnd_obj->jCreator,
                                (UBYTE*) hnd_object->creator,
                                NAV_MAX_STR_LEN);

            JavaStringToUTF8ByteArray(env,
                                jni_hnd_obj->jClass,
                                (UBYTE*) hnd_object->class,
                                NAV_MAX_STR_LEN);

            JavaStringToUTF8ByteArray(env,
                                jni_hnd_obj->jWriteStatus,
                                (UBYTE*) hnd_object->write_status,
                                NAV_MAX_STR_LEN);

            JavaStringToUTF8ByteArray(env,
                                jni_hnd_obj->jIconURL,
                                (UBYTE*) hnd_object->icon,
                                NAV_MAX_STR_LEN);

            hnd_object->restricted = jni_hnd_obj->jRestricted;
            hnd_object->rating = jni_hnd_obj->jRating;
            status = OK;
        }
    }
    return status;
}

/*******************************************************************************/

void com_nds_core_dlna_shutdown(Globals *gp)
{
    RemoveDevDiscoveryHandlerList(gp);
    RemovePlaylistQueryListener();
}

NATEXPORT jint NATCALL NATDLNA_natStartDeviceDiscovery(_in_ NatEnv *env,
                               _in_ jobject jDLNADeviceHandler)
{
    jint jRet = JNI_ERROR ;
    STATUS status = ERROR;
    JNI_DLNA_DEVICE_HANDLER *jni_device_handler;
    ULONG discovery_session_handle = 0;
    ENG_DLNA_DISCOVERY_FAILURE_REASON reason = ENG_DLNA_DISCOVERY_FAILURE_REASON_UNKNOWN;

    EPGE_DBG(("NATDLNA_natStartDeviceDiscovery"));
    if (env != NULL && jDLNADeviceHandler != 0)
    {
        jni_device_handler = (JNI_DLNA_DEVICE_HANDLER *) GET_OBJPTR(env, jDLNADeviceHandler);
        EPGE_DBG(("NATDLNA_natStartDeviceDiscovery: Filter set by application = %d", jni_device_handler->deviceDiscoveryFilter));

        status = ENGAPIDLNAStartDeviceDiscovery(jni_device_handler->jDiscoverDeviceType,
                                                jni_device_handler->deviceDiscoveryFilter,
                                                &discovery_session_handle,
                                                &reason);
        EPGE_DBG(("NATDLNA_natStartDeviceDiscovery: ENGAPIDLNAStartDeviceDiscovery()"
            " returns status [%d] and discovery_session_handle [%u] and reason [%d] ", status, discovery_session_handle, reason));

        if (OK == status)
        {
            /* Update the created Session Handle in Java Device handler object.*/
            jni_device_handler->jDiscoverySessionHandle = (jint) discovery_session_handle;
            status = SetDevDiscoveryCallback(env, jDLNADeviceHandler);
        }
        jRet = (OK == status) ? JNI_OK : (reason == ENG_DLNA_DISCOVERY_FAILURE_REASON_DOMAIN_ID_UNAVAILABLE) ? DLNA_ERROR_DOMAIN_ID_UNAVAILABLE : JNI_ERROR;
    }
    EPGE_DBG(("NATDLNA_natStartDeviceDiscovery: Exits with jRet [%d]", jRet));
    return jRet;
}

NATEXPORT jint NATCALL NATDLNA_natStopDeviceDiscovery(_in_ NatEnv *env,
                               _in_ jobject jDLNADeviceHandler)
{
    STATUS status = ERROR;
    jint jRet = JNI_ERROR ;
    JNI_DLNA_DEVICE_HANDLER *jni_device_handler;

    EPGE_DBG(("NATDLNA_natStopDeviceDiscovery"));
    if (env != NULL && jDLNADeviceHandler != 0)
    {
        jni_device_handler = (JNI_DLNA_DEVICE_HANDLER *) GET_OBJPTR(env, jDLNADeviceHandler);

        status = ENGAPIDLNAStopDeviceDiscovery(jni_device_handler->jDiscoverySessionHandle);
        EPGE_DBG(("NATDLNA_natStopDeviceDiscovery: ENGAPIDLNAStopDeviceDiscovery() returns status [%d]", status));

        if (OK == status)
        {
            /* Remove Device discovery handler. */
            RemoveDevDiscoveryHandlerEntry(jni_device_handler->jDiscoverySessionHandle);
            clear_persistent_flag((Globals *)env, jni_device_handler->jDeviceDiscoveryStatusHandler);
            clear_persistent_flag((Globals *)env, jni_device_handler->jDeviceUpdateHandler);
            jRet = JNI_OK;
        }
    }
    EPGE_DBG(("NATDLNA_natStopDeviceDiscovery: Exits"));
    return jRet;
}

NATEXPORT jint NATCALL NATDLNA_natGetDeviceList(_in_ NatEnv *env,
                               _in_ jobject jDLNADeviceList)
{
    jint jRet = JNI_ERROR;
    JNI_DLNA_DEVICE_LIST *jni_dlna_device_list = NULL;
    ULONG list_size = 0;
    STATUS status = ERROR;

    EPGE_DBG(("NATDLNA_natGetDeviceList"));
    if (env != NULL && jDLNADeviceList != 0)
    {
        jni_dlna_device_list = (JNI_DLNA_DEVICE_LIST *) GET_OBJPTR(env, jDLNADeviceList);
        status = ENGAPIDLNAGetDeviceListSize(
                            (ULONG)jni_dlna_device_list->jDiscoverySessionHandle, &list_size);
        if (status == OK)
        {
            jni_dlna_device_list->jSize = list_size;
            jRet = JNI_OK;
        }
        EPGE_DBG(("NATDLNA_natGetDeviceList: ENGAPIDLNAGetDeviceListSize()"
            " returns List Size [%d]", jni_dlna_device_list->jSize));
    }

    return jRet;
}

NATEXPORT jint NATCALL NATDLNA_natGetDeviceAtIndex(_in_ NatEnv *env,
            _in_ jobject jDLNADeviceList, _in_ jint index, _in_ jobject jDLNADevice)
{
    jint jRet = JNI_ERROR;
    STATUS status = ERROR;
    JNI_DLNA_DEVICE_LIST *jni_dlna_device_list = NULL;
    NAV_PARTIAL_DEVICE_INFO* pDevice_info = NULL;

    EPGE_DBG(("NATDLNA_natGetDeviceAtIndex"));

    if (env != NULL && jDLNADevice != 0 && jDLNADeviceList != 0)
    {
        jni_dlna_device_list = (JNI_DLNA_DEVICE_LIST *) GET_OBJPTR(env, jDLNADeviceList);
        EPGE_DBG(("NATDLNA_natGetDeviceAtIndex: Session Handle [%lu]",
                                jni_dlna_device_list->jDiscoverySessionHandle));

        pDevice_info = (NAV_PARTIAL_DEVICE_INFO*)APIMalloc(sizeof(NAV_PARTIAL_DEVICE_INFO));

        if(pDevice_info != NULL)
        {
            status = ENGAPIDLNAGetPartialDeviceInfoAtIndex(
                        jni_dlna_device_list->jDiscoverySessionHandle, index, pDevice_info);
            EPGE_DBG(("NATDLNA_natGetDeviceAtIndex: ENGAPIDLNAGetPartialDeviceInfoAtIndex()"
                " returns Status [%d]", status));

            if (OK == status)
            {
                SerialiseDeviceInfo(env, jDLNADevice, pDevice_info);
                jRet = JNI_OK;
            }
            APIFree(pDevice_info);
        }
    }
    EPGE_DBG(("NATDLNA_natGetDeviceAtIndex: Exits with Status [%d]", jRet));
    return jRet;
}

NATEXPORT jint NATCALL NATDLNA_natGetDeviceFromUDN(_in_ NatEnv *env,
            _in_ jobject jDLNADeviceList, _in_ jstring jUdn, _out_ jobject jDLNADevice)
{
    jint jRet = JNI_ERROR;
    STATUS status = ERROR;
    JNI_DLNA_DEVICE_LIST *jni_dlna_device_list = NULL;
    NAV_PARTIAL_DEVICE_INFO* pDevice_info = NULL;
    UBYTE udn[NAV_MAX_URI_LEN] = {0};

    EPGE_DBG(("NATDLNA_natGetDeviceFromUDN"));
    if (env != NULL && jDLNADevice != 0 && jDLNADeviceList != 0)
    {
        jni_dlna_device_list = (JNI_DLNA_DEVICE_LIST *) GET_OBJPTR(env, jDLNADeviceList);
        EPGE_DBG(("NATDLNA_natGetDeviceFromUDN: Session Handle [%lu]",
                                jni_dlna_device_list->jDiscoverySessionHandle));

        JavaStringToCUBYTEArray(env, jUdn, udn, NAV_MAX_URI_LEN);
        pDevice_info = (NAV_PARTIAL_DEVICE_INFO*)APIMalloc(sizeof(NAV_PARTIAL_DEVICE_INFO));

        if(pDevice_info != NULL)
        {
            status = ENGAPIDLNAGetPartialDeviceInfoFromUDN(
                jni_dlna_device_list->jDiscoverySessionHandle, udn, pDevice_info);
            EPGE_DBG(("NATDLNA_natGetDeviceFromUDN: ENGAPIGetPartialDeviceInfoWithUDN()"
                " returns Status [%d]", status));
    
            if (OK == status)
            {
                SerialiseDeviceInfo(env, jDLNADevice, pDevice_info);
                jRet = JNI_OK;
            }
            APIFree(pDevice_info);
        }
    }
    EPGE_DBG(("NATDLNA_natGetDeviceFromUDN: Exits with Status [%d]", jRet));
    return jRet;
}

NATEXPORT jint NATCALL NATDLNA_natGetDeviceIndexInList(_in_ NatEnv *env,
            _in_ jobject jDLNADeviceList, _in_ jobject jDLNADevice)
{
    jint jListIndex = ENG_DLNA_INVALID_INDEX;
    STATUS status = OK;
    JNI_DLNA_DEVICE_LIST *jni_dlna_device_list = NULL;
    JNI_DLNA_DEVICE *jni_device = NULL;
    USHORT list_index = 0;

    EPGE_DBG(("NATDLNA_natGetDeviceIndexInList"));
    if (env != NULL && jDLNADevice != 0 && jDLNADeviceList != 0)
    {
        jni_dlna_device_list = (JNI_DLNA_DEVICE_LIST*) GET_OBJPTR(env, jDLNADeviceList);
        jni_device = (JNI_DLNA_DEVICE*) GET_OBJPTR(env, jDLNADevice);
        EPGE_DBG(("NATDLNA_natGetDeviceIndexInList: Session Handle [%ld], Device ID [%ld]",
                    jni_dlna_device_list->jDiscoverySessionHandle, jni_device->jDeviceID));

        status = ENGAPIDLNAFindDeviceInList(jni_dlna_device_list->jDiscoverySessionHandle,
                    jni_device->jDeviceID, &list_index);

        EPGE_DBG(("NATDLNA_natGetDeviceIndexInList: ENGAPIDLNAFindDeviceInList()"
            " returns Status [%d]", status));

        if (OK == status)
        {
            jListIndex = (jint) list_index;
        }
    }

    EPGE_DBG(("NATDLNA_natGetDeviceIndexInList: List Index [%d]", jListIndex));
    return jListIndex;
}

NATEXPORT jint NATCALL NATDLNA_natGetDevice(_in_ NatEnv *env,
                               _in_ jobject jDLNADevice)
{
    jint jRet = JNI_ERROR;
    STATUS status = OK;
    JNI_DLNA_DEVICE *dlna_device = NULL;
    NAV_PARTIAL_DEVICE_INFO* pDevice_info = NULL;

    EPGE_DBG(("NATDLNA_natGetDevice"));
    if ((env != NULL) && (jDLNADevice != 0))
    {
        dlna_device = (JNI_DLNA_DEVICE *) GET_OBJPTR(env, jDLNADevice);

        /* For faster response, check if the last updated device info being queried. */
        if (dlna_device->jDeviceID == f_last_updated_device_info.device_number)
        {
            EPGE_DBG(("NATDLNA_natGetDevice: Last updated device info queried."));
            SerialiseDeviceInfo(env, jDLNADevice, &f_last_updated_device_info);
        }
        else
        {
            pDevice_info = (NAV_PARTIAL_DEVICE_INFO*)APIMalloc(sizeof(NAV_PARTIAL_DEVICE_INFO));

            if(pDevice_info != NULL)
            {
                 status = ENGAPIDLNAGetPartialDeviceInfoWithID(dlna_device->jDeviceID, pDevice_info);
                 EPGE_DBG(("NATDLNA_natGetDevice: ENGAPIDLNAGetPartialDeviceInfoWithID()"
                     "with Device ID [%d] returns Status [%d]", dlna_device->jDeviceID, status));

                 if (OK == status)
                 {
                     SerialiseDeviceInfo(env, jDLNADevice, pDevice_info);
                 }
                 APIFree(pDevice_info);
            }
        }
        jRet = (OK == status)? JNI_OK : JNI_ERROR;
    }

    EPGE_DBG(("NATDLNA_natGetDevice: Exits with Status [%d]", jRet));
    return jRet;
}

NATEXPORT void NATCALL NATDLNA_natSetBrowseStatusHandler(_in_ NatEnv *env,
                               _in_ jclass thisClass, _in_ jobject jBrowseStatusHandler)
{
    Class *clsp = NULL;

    EPGE_DBG(("NATDLNA_natSetBrowseStatusHandler:  jBrowseStatusHandler [%u]", jBrowseStatusHandler));

    if ((env == NULL) || (jBrowseStatusHandler == 0))
    {
        EPGE_DBG(("NATDLNA_natSetBrowseStatusHandler: Deregestering BrowseStatusHandler. "));
        ENGAPIDLNARegisterBrowseStatusHandler(NULL);

        if (f_browse_status_callback_obj)
        {
            clear_persistent_flag((Globals *)env, f_browse_status_callback_obj);
            f_browse_status_callback_obj  = 0;
        }
        f_browse_status_callback_meth = NULL;
    }
    else
    {
        clsp = GET_CLASS((Globals *)env, GET_OBJTYPE(jBrowseStatusHandler));
        f_browse_status_callback_obj = jBrowseStatusHandler;
        f_browse_status_callback_meth =
            get_method(GET_CLSP_FDBUF((Globals *)env, clsp), clsp->first_method_index);

        set_persistent_flag((Globals *)env, f_browse_status_callback_obj);

        /* Register the listener only once with appengine */
        ENGAPIDLNARegisterBrowseStatusHandler(NotifyJava_DLNABrowseStatus);
    }

    EPGE_DBG(("NATDLNA_natSetBrowseStatusHandler: Exits"));
}

NATEXPORT jint NATCALL NATDLNA_natCreateDeviceBrowser(_in_ NatEnv *env,
                            _in_ jobject jDLNADeviceBrowser, jobject jDeviceBrowserSettings)
{
    jint jRet = JNI_ERROR;
    STATUS status = ERROR;
    ULONG browse_session_handle = NAV_INVALID_HANDLE;
    ENG_DLNA_BROWSE_SESSION_SETTINGS session_settings  = {{0}, 0, {0}};
    JNI_DLNA_DEVICE_BROWSER *jni_device_browser = NULL;

    EPGE_DBG(("NATDLNA_natCreateDeviceBrowser"));
    if ((env != NULL) && (jDeviceBrowserSettings != 0))
    {
        DeSerialiseDeviceBrowserSettings(env, jDeviceBrowserSettings, &session_settings);

        status = ENGAPIDLNACreateBrowseSession(&session_settings, &browse_session_handle);
    }

    if (OK == status)
    {
        /* Set session handle in Device Browser Object. */
        jni_device_browser = (JNI_DLNA_DEVICE_BROWSER *) GET_OBJPTR(env, jDLNADeviceBrowser);
        jni_device_browser->jBrowserHandle = browse_session_handle;
        jRet = JNI_OK;
    }
    else
    {
        jRet = JNI_ERROR;
    }

    EPGE_DBG(("NATDLNA_natCreateDeviceBrowser: Exits with status [%d], BH [%u]",
                                                    jRet, browse_session_handle));
    return jRet;
}

NATEXPORT jint NATCALL NATDLNA_natDestroyDeviceBrowser(_in_ NatEnv *env,
                                                _in_ jobject jDLNADeviceBrowser)
{
    jint jRet = JNI_ERROR;
    STATUS status = ERROR;
    ULONG browse_session_handle = NAV_INVALID_HANDLE;
    JNI_DLNA_DEVICE_BROWSER *jni_device_browser = NULL;

    EPGE_DBG(("NATDLNA_natDestroyDeviceBrowser"));
    if ((env != NULL) && (jDLNADeviceBrowser != 0))
    {
        /* Get session handle from Device Browser Object. */
        jni_device_browser = (JNI_DLNA_DEVICE_BROWSER *) GET_OBJPTR(env, jDLNADeviceBrowser);
        browse_session_handle = jni_device_browser->jBrowserHandle;

        status = ENGAPIDLNADestroyBrowseSession(browse_session_handle);
        EPGE_DBG(("NATDLNA_natDestroyDeviceBrowser: ENGAPIDLNADestroyBrowseSession() "
            "returned status [%d], browse_session_handle [%lu]", status, browse_session_handle));
        jRet = (OK == status)? JNI_OK : JNI_ERROR;
    }

    EPGE_DBG(("NATDLNA_natDestroyDeviceBrowser: Exits with status [%d]", jRet));
    return jRet;
}

NATEXPORT jint NATCALL NATDLNA_natSetBrowserSettings(_in_ NatEnv *env,
                                    _in_ jobject jDLNADeviceBrowser, jobject jDeviceBrowserSettings)
{
    jint jRet = JNI_ERROR;
    STATUS status = ERROR;
    ULONG browse_session_handle = NAV_INVALID_HANDLE;
    ENG_DLNA_BROWSE_SESSION_SETTINGS session_settings  = {{0}, 0, {0}};
    JNI_DLNA_DEVICE_BROWSER *jni_device_browser = NULL;

    EPGE_DBG(("NATDLNA_natCreateDeviceBrowser"));
    if ((env != NULL) && (jDeviceBrowserSettings != 0))
    {
        /* Get session handle from Device Browser Object. */
        jni_device_browser = (JNI_DLNA_DEVICE_BROWSER *) GET_OBJPTR(env, jDLNADeviceBrowser);
        browse_session_handle = jni_device_browser->jBrowserHandle;

        DeSerialiseDeviceBrowserSettings(env, jDeviceBrowserSettings, &session_settings);

        status = ENGAPIDLNAUpdateBrowseSessionSettings(browse_session_handle, &session_settings);
        jRet = (OK == status)? JNI_OK : JNI_ERROR;
    }

    return jRet;
}

NATEXPORT jint NATCALL NATDLNA_natGetRootHNDObject(_in_ NatEnv *env,
                                    _in_ jobject jDLNADeviceBrowser, jobject jHNDObjLoc)
{
    jint jRet = JNI_ERROR;
    JNI_HND_LOCATOR *jni_hnd_obj_loc = NULL;
    jstring jTempString = 0;

    if (jHNDObjLoc != 0)
    {
        jTempString = JavaStringFromCByteArray(env, (UBYTE*) NAV_UPNP_ROOT_CONTAINER_ID);
        jni_hnd_obj_loc = (JNI_HND_LOCATOR*)GET_OBJPTR(env, jHNDObjLoc);

        jni_hnd_obj_loc->jObjectId = jTempString;
        jni_hnd_obj_loc->jObjectType = CDS_CONTAINER;
        jni_hnd_obj_loc->jListIndex = ENG_DLNA_INVALID_INDEX;
        jni_hnd_obj_loc->jObjIndex = ENG_DLNA_INVALID_INDEX;
        jni_hnd_obj_loc->jLocType = LOCATOR_TYPE_HND_OBJECT;
        jRet = JNI_OK;
    }

    return jRet;
}

NATEXPORT jint NATCALL NATDLNA_natBrowseRequest(_in_ NatEnv *env,
                _in_ jobject jDLNADeviceBrowser, _in_ jobject jBrowseRequestParams)
{
    STATUS status = ERROR;
    ENG_DLNA_BROWSE_REQUEST browse_params = {{0},0};
    ULONG browse_request_handle = NAV_INVALID_HANDLE;

    if ((env != NULL) && (jBrowseRequestParams != 0))
    {
        DeSerializeBrowseRequestParams(env, jDLNADeviceBrowser,
                                            jBrowseRequestParams, &browse_params);

        status = ENGAPIDLNABrowse(&browse_params, &browse_request_handle);
    }

    /* Return Browse Request Handle created. */
    return (jint) browse_request_handle;
}

NATEXPORT jint NATCALL NATDLNA_natFillBrowseResponse(_in_ NatEnv *env,
                                    _out_ jobject jBrowseResponseEvent, jint jSlotIndex)
{
    jint jRet = JNI_ERROR;
    STATUS status = ERROR;
    JNI_DLNA_BROWSE_RESPONSE_EVENT *jni_browse_response_event = NULL;
    ENG_DLNA_BROWSE_RESULT *browse_response;

    if ((env != NULL) && (jBrowseResponseEvent != 0))
    {
        jni_browse_response_event = (JNI_DLNA_BROWSE_RESPONSE_EVENT*)GET_OBJPTR(env, jBrowseResponseEvent);
        if (jni_browse_response_event != NULL)
        {
            status = ENGAPIGetBrowseRequestResponse((USHORT)jSlotIndex, &browse_response);

            if (OK == status)
            {
                jni_browse_response_event->jErrorId = browse_response->upnp_error_code;
                jni_browse_response_event->jOperationCode = browse_response->api_type;
                jni_browse_response_event->jRequestStatus = browse_response->ntfy_type;
                jni_browse_response_event->jResultCount = browse_response->nav_response.number_returned;
                jni_browse_response_event->jTotalNumResults = browse_response->nav_response.total_count;
                jni_browse_response_event->jNumContainers = browse_response->nav_response.containers_returned;
                jni_browse_response_event->jNumItems = browse_response->nav_response.items_returned;

                jni_browse_response_event->jBrowserHandle = browse_response->session_handle;
                jni_browse_response_event->jRequestHandle = browse_response->user_context;
                jRet = JNI_OK;
            }
        }
    }

    EPGE_DBG(("NATDLNA_natFillBrowseResponse: exit status jRet [%d]", jRet));
    return jRet;
}

NATEXPORT jint NATCALL NATDLNA_natGetBrowseResponseData(_in_ NatEnv *env,
                                    _out_ jobject jBrowseResponseEvent, jint jSlotIndex)
{
    jint jRet = JNI_ERROR;
    STATUS status = ERROR;
    JNI_DLNA_BROWSE_RESPONSE_EVENT *jni_browse_response_event = NULL;
    NAV_BROWSE_RESPONSE *browse_response = NULL;
    ENG_DLNA_HND_OBJECT_LOC browsed_objects[MAX_RESULTS_PER_DLNA_BROWSE_REQUEST] = {{0, {0}, 0}};
    USHORT count = 0;
    jobject *jHNDObjLocArray = NULL;

    if ((env != NULL) && (jBrowseResponseEvent != 0))
    {
        jni_browse_response_event = (JNI_DLNA_BROWSE_RESPONSE_EVENT*)GET_OBJPTR(env, jBrowseResponseEvent);
        if (jni_browse_response_event != NULL)
        {
            status = ENGAPIGetBrowseResult((USHORT)jSlotIndex, &browse_response, browsed_objects);
            EPGE_DBG(("NATDLNA_natGetBrowseResponseData: ENGAPIGetBrowseResult() returned "
                "status [%d], browse_response [%d]", status, browse_response));
        }

        if ((OK == status) && (browse_response != NULL))
        {
            EPGE_DBG(("NATDLNA_natGetBrowseResponseData: number_returned [%d] "
                "total_count[%d] ", browse_response->number_returned, browse_response->total_count));

            /* Fill all the HND Object Locators of browse result into Browse Response. */
            jHNDObjLocArray = JARRAY_OBJREF_DATA(env, jni_browse_response_event->jHNDObjectLocList);

            for (count = 0; count < browse_response->number_returned; count++)
            {
                SerialiseHNDObjectLocator(env, jHNDObjLocArray[count], &browsed_objects[count]);
            }
        }
        jRet = (OK == status)? JNI_OK : JNI_ERROR;
    }

    EPGE_DBG(("NATDLNA_natGetBrowseResponseData: exit status jRet [%d]", jRet));
    return jRet;
}

NATEXPORT jint NATCALL NATDLNA_natFreeBrowseResponseDataCache(_in_ NatEnv *env,
                        _in_ jobject jBrowseResponseEvent, _in_ jint jSlotIndex)
{
    jint jRet = JNI_ERROR;
    STATUS status = ERROR;
    JNI_DLNA_BROWSE_RESPONSE_EVENT *jni_browse_response_event = NULL;

    if ((env != NULL) && (jBrowseResponseEvent != 0))
    {

        jni_browse_response_event = (JNI_DLNA_BROWSE_RESPONSE_EVENT*)
            GET_OBJPTR(env, jBrowseResponseEvent);
        if (jni_browse_response_event != NULL)
        {
            status = ENGAPIDLNAFreeBrowseResultSlot((USHORT) jSlotIndex);
        }
        jRet = (OK == status)? JNI_OK : JNI_ERROR;
    }

    return jRet;
}

jint NATDLNA_natGetHNDObject(_in_ NatEnv *env, jobject jHNDObject, jobject jHNDObjLoc)
{
    STATUS  status   = JNI_ERROR;
    ENG_DLNA_HND_OBJECT_LOC hnd_obj_loc = {0};
    NAV_OBJECT *nav_object = NULL;
    jint jRet = JNI_ERROR;

    if (env != NULL && jHNDObject != 0 && jHNDObjLoc != 0)
    {
        status = DeSerializeHNDObjectLocator(env, jHNDObjLoc, &hnd_obj_loc);

        if (OK == status)
        {
            status = ENGAPIDLNAGetHNDObject(&hnd_obj_loc, &nav_object);

            if ((OK == status) && (nav_object != NULL))
            {
                /* serialise HND Object. */
                status = ComposeHNDObject(env, jHNDObject, nav_object);
            }
        }
        jRet = (OK == status)? JNI_OK : JNI_ERROR;
    }

    EPGE_DBG(("NATDLNA_natGetHNDObject: exit status jRet [%d]", jRet));
    return jRet;
}


jboolean NATDLNA_natFindHNDObject(_in_ NatEnv *env, _in_ jclass thisClass,
    jobject jHNDObjLoc, jint jListIndex)
{
    BOOLEAN is_found = FALSE;
    ENG_DLNA_HND_OBJECT_LOC hnd_obj_loc = {0};
    STATUS status = ERROR;
    jboolean jRet = JNI_FALSE;

    if (env != NULL && jHNDObjLoc != 0)
    {
        status = DeSerializeHNDObjectLocator(env, jHNDObjLoc, &hnd_obj_loc);

        if (OK == status)
        {
            is_found = ENGAPIDLNAFindHNDObject(&hnd_obj_loc, (USHORT)jListIndex);
        }

        jRet = (TRUE == is_found)? JNI_TRUE : JNI_FALSE;
    }

    EPGE_DBG(("NATDLNA_natGetHNDObject: exit status jRet [%d]", jRet));
    return jRet;
}

jint  NATDLNA_natGetHNDItem(_in_ NatEnv *env, _in_ jclass thisClass,
            jobject jHNDLoc, jobject jItemObj)
{
    STATUS  status   = ERROR ;
    jint jRet = JNI_ERROR;

    status = PopulateHNDObject(env, jHNDLoc, jItemObj);
    jRet = (OK == status)? JNI_OK : JNI_ERROR;

    return jRet;
}

jint NATDLNA_natGetVideoItem(_in_ NatEnv *env, _in_ jclass thisClass,
            jobject jHNDLoc, jobject jVideoItemObj)
{
    STATUS  status   = ERROR ;
    jint jRet = JNI_ERROR;

    status = PopulateHNDObject(env, jHNDLoc, jVideoItemObj);
    jRet = (OK == status)? JNI_OK : JNI_ERROR;

    return jRet;
}

jint NATDLNA_natSetVideoItem(void *env, _in_ jobject jVideoItemObj)
{
    STATUS  status   = ERROR;
    jint jRet = JNI_ERROR;
    JNI_CDS_VIDEO_ITEM *jVideoItem = NULL;
    ENG_DLNA_HND_OBJECT_LOC hnd_obj_loc = {0};
    UBYTE device_UDN[NAV_MAX_UDN_LEN] = {0};

    if (jVideoItemObj != 0)
    {
        jVideoItem = (JNI_CDS_VIDEO_ITEM*) GET_OBJPTR(env, jVideoItemObj);

        if (jVideoItem != NULL)
        {
            status = DeSerializeHNDObjectLocator(env, jVideoItem->jItem.jHndObject.jObjLoc, &hnd_obj_loc);

            if (OK == status)
            {
                JavaStringToCUBYTEArray(env, jVideoItem->jItem.jHndObject.jDeviceUDN,
                                        device_UDN, NAV_MAX_UDN_LEN);
                status = ENGAPIDLNASetLastViewedPosition(hnd_obj_loc.object_id,
                                device_UDN, jVideoItem->jLocalLastViewedTimePosition);
            }
        }

        jRet = (OK == status)? JNI_OK : JNI_ERROR;
    }

    return jRet;
}

jint NATDLNA_natGetAudioItem(_in_ NatEnv *env, _in_ jclass thisClass,
            jobject jHNDLoc, jobject jAudioItemObj)
{
    STATUS  status   = ERROR ;
    jint jRet = JNI_ERROR;

    status = PopulateHNDObject(env, jHNDLoc, jAudioItemObj);
    jRet = (OK == status)? JNI_OK : JNI_ERROR;

    return jRet;
}

jint NATDLNA_natGetContainer(_in_ NatEnv *env, _in_ jclass thisClass,
            jobject jHNDLoc, jobject jContainerObj)
{
    STATUS  status   = ERROR ;
    jint jRet = JNI_ERROR;

    status = PopulateHNDObject(env, jHNDLoc, jContainerObj);
    jRet = (OK == status)? JNI_OK : JNI_ERROR;

    return jRet;
}

jint NATDLNA_natGetAlbum(_in_ NatEnv *env, _in_ jclass thisClass,
            jobject jHNDLoc, jobject jalbumObj)
{
    STATUS  status   = ERROR ;
    jint jRet = JNI_ERROR;

    status = PopulateHNDObject(env, jHNDLoc, jalbumObj);
    jRet = (OK == status)? JNI_OK : JNI_ERROR;

    return jRet;
}

jint NATDLNA_natGetImageItem(_in_ NatEnv *env, _in_ jclass thisClass,
            jobject jHNDLoc, jobject jImageItemObj)
{
    STATUS  status   = ERROR ;
    jint jRet = JNI_ERROR;

    status = PopulateHNDObject(env, jHNDLoc, jImageItemObj);
    jRet = (OK == status)? JNI_OK : JNI_ERROR;

    return jRet;
}

jint NATDLNA_natGetAudioBook(_in_ NatEnv *env, _in_ jclass thisClass,
            jobject jHNDLoc, jobject jAudioBookObj)
{
    STATUS  status   = ERROR ;
    jint jRet = JNI_ERROR;

    status = PopulateHNDObject(env, jHNDLoc, jAudioBookObj);
    jRet = (OK == status)? JNI_OK : JNI_ERROR;

    return jRet;
}

jint NATDLNA_natGetAudioBroadcast(_in_ NatEnv *env, _in_ jclass thisClass,
            jobject jHNDLoc, jobject jAudioBroadcastObj)
{
    STATUS  status   = ERROR ;
    jint jRet = JNI_ERROR;

    status = PopulateHNDObject(env, jHNDLoc, jAudioBroadcastObj);
    jRet = (OK == status)? JNI_OK : JNI_ERROR;

    return jRet;
}

jint NATDLNA_natGetGenre(NatEnv *env, _in_ jclass thisClass,
            jobject jHNDLoc, jobject jGenreObj)
{
    STATUS  status   = ERROR ;
    jint jRet = JNI_ERROR;

    status = PopulateHNDObject(env, jHNDLoc, jGenreObj);
    jRet = (OK == status)? JNI_OK : JNI_ERROR;

    return jRet;
}

jint NATDLNA_natGetMusicGenre(NatEnv *env, _in_ jclass thisClass,
            jobject jHNDLoc, jobject jMusicGenreObj)
{
    STATUS  status   = ERROR ;
    jint jRet = JNI_ERROR;

    status = PopulateHNDObject(env, jHNDLoc, jMusicGenreObj);
    jRet = (OK == status)? JNI_OK : JNI_ERROR;

    return jRet;
}

jint NATDLNA_natGetMovieGenre(NatEnv *env, _in_ jclass thisClass,
            jobject jHNDLoc, jobject jMovieGenreObj)
{
    STATUS  status   = ERROR ;
    jint jRet = JNI_ERROR;

    status = PopulateHNDObject(env, jHNDLoc, jMovieGenreObj);
    jRet = (OK == status)? JNI_OK : JNI_ERROR;

    return jRet;
}

jint NATDLNA_natGetMovie(NatEnv *env, _in_ jclass thisClass,
            jobject jHNDLoc, jobject jMovieObj)
{
    STATUS  status   = ERROR ;
    jint jRet = JNI_ERROR;

    status = PopulateHNDObject(env, jHNDLoc, jMovieObj);
    jRet = (OK == status)? JNI_OK : JNI_ERROR;

    return jRet;
}

jint NATDLNA_natGetMusicAlbum(NatEnv *env, _in_ jclass thisClass,
            jobject jHNDLoc, jobject jMusicAlbumObj)
{
    STATUS  status   = ERROR ;
    jint jRet = JNI_ERROR;

    status = PopulateHNDObject(env, jHNDLoc, jMusicAlbumObj);
    jRet = (OK == status)? JNI_OK : JNI_ERROR;

    return jRet;
}

jint NATDLNA_natGetMusicArtist(NatEnv *env, _in_ jclass thisClass,
            jobject jHNDLoc, jobject jMusicArtistObj)
{
    STATUS  status   = ERROR ;
    jint jRet = JNI_ERROR;

    status = PopulateHNDObject(env, jHNDLoc, jMusicArtistObj);
    jRet = (OK == status)? JNI_OK : JNI_ERROR;

    return jRet;

}

jint NATDLNA_natGetMusicTrack(NatEnv *env, _in_ jclass thisClass,
            jobject jHNDLoc, jobject jMusicTrack)
{
    STATUS  status   = ERROR ;
    jint jRet = JNI_ERROR;

    status = PopulateHNDObject(env, jHNDLoc, jMusicTrack);
    jRet = (OK == status)? JNI_OK : JNI_ERROR;

    return jRet;
}

jint NATDLNA_natGetMusicVideoclip(NatEnv *env, _in_ jclass thisClass,
            jobject jHNDLoc, jobject jMusicVideoObj)
{
    STATUS  status   = ERROR ;
    jint jRet = JNI_ERROR;

    status = PopulateHNDObject(env, jHNDLoc, jMusicVideoObj);
    jRet = (OK == status)? JNI_OK : JNI_ERROR;

    return jRet;
}

jint NATDLNA_natGetPerson(NatEnv *env, _in_ jclass thisClass,
            jobject jHNDLoc, jobject jPersonObj)
{

    STATUS  status   = ERROR ;
    jint jRet = JNI_ERROR;

    status = PopulateHNDObject(env, jHNDLoc, jPersonObj);
    jRet = (OK == status)? JNI_OK : JNI_ERROR;

    return jRet;
}

jint NATDLNA_natGetPhoto(NatEnv *env, _in_ jclass thisClass,
                            jobject jHNDLoc, jobject jPhotoObj)
{
    STATUS  status   = ERROR ;
    jint jRet = JNI_ERROR;

    status = PopulateHNDObject(env, jHNDLoc, jPhotoObj);
    jRet = (OK == status)? JNI_OK : JNI_ERROR;
    return jRet;
}

jint NATDLNA_natGetPlaylistContainer(NatEnv *env, _in_ jclass thisClass,
                            jobject jHNDLoc, jobject jPlaylistContainerObj)
{
    STATUS  status   = ERROR ;
    jint jRet = JNI_ERROR;

    status = PopulateHNDObject(env, jHNDLoc, jPlaylistContainerObj);
    jRet = (OK == status)? JNI_OK : JNI_ERROR;

    return jRet;
}

jint NATDLNA_natGetPlaylistItem(NatEnv *env, _in_ jclass thisClass,
                                jobject jHNDLoc, jobject jPlaylistItemObj)
{
    STATUS  status   = ERROR ;
    jint jRet = JNI_ERROR;

    status = PopulateHNDObject(env, jHNDLoc, jPlaylistItemObj);
    jRet = (OK == status)? JNI_OK : JNI_ERROR;
    return jRet;

}

jint NATDLNA_natGetStorageFolder(NatEnv *env, _in_ jclass thisClass,
                                   jobject jHNDLoc, jobject jStorageFolder)
{
    STATUS  status   = ERROR ;
    jint jRet = JNI_ERROR;

    status = PopulateHNDObject(env, jHNDLoc, jStorageFolder);
    jRet = (OK == status)? JNI_OK : JNI_ERROR;
    return jRet;

}

jint NATDLNA_natGetStorageSystem(NatEnv *env, _in_ jclass thisClass,
                                jobject jHNDLoc, jobject jStorageSystemObj)
{
    STATUS  status   = ERROR ;
    jint jRet = JNI_ERROR;

    status = PopulateHNDObject(env, jHNDLoc, jStorageSystemObj);
    jRet = (OK == status)? JNI_OK : JNI_ERROR;
    return jRet;

}

jint NATDLNA_natGetTextItem(NatEnv *env, _in_ jclass thisClass,
                                    jobject jHNDLoc, jobject jTextItemObj)
{
    STATUS  status   = ERROR ;
    jint jRet = JNI_ERROR;

    status = PopulateHNDObject(env, jHNDLoc, jTextItemObj);
    jRet = (OK == status)? JNI_OK : JNI_ERROR;
    return jRet;

}

jint NATDLNA_natGetVideoBroadcast(NatEnv *env, _in_ jclass thisClass,
                                jobject jHNDLoc, jobject jVideoBroadcastObj)
{
    STATUS  status   = ERROR ;
    jint jRet = JNI_ERROR;

    status = PopulateHNDObject(env, jHNDLoc, jVideoBroadcastObj);
    jRet = (OK == status)? JNI_OK : JNI_ERROR;
    return jRet;

}

jint NATDLNA_natGetStorageVolume(NatEnv *env, _in_ jclass thisClass,
                                jobject jHNDLoc, jobject jStorageVolumeObj)
{
    STATUS  status   = ERROR ;
    jint jRet = JNI_ERROR;

    status = PopulateHNDObject(env, jHNDLoc, jStorageVolumeObj);

    jRet = (OK == status)? JNI_OK : JNI_ERROR;
    return jRet;
}

NATEXPORT jint NATCALL NATDLNA_natconfigureDLNASettings(NatEnv *env, jclass thisClass, jobject jDLNAsettings)
{
    jint jRet = JNI_ERROR;
    STATUS status = ERROR;
    JNI_DLNA_SETTINGS *jni_settings = NULL;
    ENG_DLNA_SETTINGS dlna_settings = {0};

    if ((env != NULL) && (jDLNAsettings != 0))
    {
        jni_settings = (JNI_DLNA_SETTINGS *)GET_OBJPTR(env, jDLNAsettings);

        if (jni_settings != NULL && jni_settings->jCommitMask != DLNA_COMMIT_NONE)
        {
            if ((jni_settings->jCommitMask & DLNA_COMMIT_USER_AGENT) == DLNA_COMMIT_USER_AGENT)
            {
                dlna_settings.commit_mask = (USHORT) jni_settings->jCommitMask;
                JavaStringToCUBYTEArray(env, jni_settings->jUserAgent, &(dlna_settings.user_agent_str[0]),
                    ENG_MAX_USER_AGENT_LEN);
            }

            status = ENGAPIDLNAConfigureDLNASettings(&dlna_settings);
        }

        if (status == OK)
        {
            jRet = JNI_OK;
        }
    }
    return jRet;
}

NATEXPORT void NATCALL NATDLNA_natSetPlayListQueryListener(NatEnv *env , jclass this, jobject jHandler)
{
    Class* clsp = NULL;

    EPGE_DBG(("NATDLNA_natSetPlayListQueryListener()"));

    if (jHandler == 0)
    {
        ENGAPIDLNARegisterPlaylistQueryResponseHandler(NULL);
        if (f_PlaylistQueryResponseCallbackObj)
        {
            clear_persistent_flag((Globals *)env, f_PlaylistQueryResponseCallbackObj);
            f_PlaylistQueryResponseCallbackObj = 0;
        }
        f_PlaylistQueryResponseCallbackMethod = NULL;

    }
    else
    {
        clsp = GET_CLASS((Globals *)env, GET_OBJTYPE(jHandler));
        f_PlaylistQueryResponseCallbackObj = jHandler;
        f_PlaylistQueryResponseCallbackMethod = get_method(GET_CLSP_FDBUF((Globals *)env, clsp),
               clsp->first_method_index);
        set_persistent_flag((Globals *)env, f_PlaylistQueryResponseCallbackObj);

        ENGAPIDLNARegisterPlaylistQueryResponseHandler(NotifyJava_PlaylistQueryResponse);
    }
}

NATEXPORT jint NATCALL NATDLNA_natQueryPlayListData(NatEnv *env,
    jobject jDLNADeviceBrowser, jobject jBrowseRequestParam, jobject jHNDObject)
{
    jint jRet = JNI_ERROR;
    STATUS  status   = ERROR;
    NAV_UPNP_CDS_OBJECT hnd_object = {{0}};
    ENG_DLNA_BROWSE_REQUEST browse_req_params = {{0}};
    ENG_DLNA_SESSION_PROP_QUERY_PARAMS params = {0};

    status = DeSerializeBrowseRequestParams(env, jDLNADeviceBrowser, jBrowseRequestParam, &browse_req_params);

    if (status == OK)
    {
        status = DeSerialiseHNDObject(env, jHNDObject, &hnd_object);
        if (status == OK)
        {
            params.property_type = NAV_SESSION_PROPERTY_BROWSE_PLAYLIST_PARAMS;
            params.session_handle = browse_req_params.session_handle;
            params.property_params.playlist_query_params.browse_req_params = &browse_req_params;
            params.property_params.playlist_query_params.hnd_object =  &hnd_object;
            status = ENGAPIDLNAQuerySessionProperties(&params);
        }
    }

    jRet = (OK == status)? JNI_OK : JNI_ERROR;
    return jRet;
}

NATEXPORT jint NATCALL NATDLNA_natGetDeviceInfoFromUDN(_in_ NatEnv *env,
            _in_ jclass thisClass, _in_ jstring jUdn, _out_ jobject jDLNADevice)
{
    jint jRet = JNI_ERROR;
    STATUS status = ERROR;
    NAV_PARTIAL_DEVICE_INFO* pDevice_info = NULL;
    UBYTE udn[NAV_MAX_URI_LEN] = {0};

    EPGE_DBG(("NATDLNA_natGetDeviceInfoFromUDN"));
    if (env != NULL && jDLNADevice != 0 && jUdn != 0)
    {
        JavaStringToCUBYTEArray(env, jUdn, udn, NAV_MAX_URI_LEN);
        pDevice_info = (NAV_PARTIAL_DEVICE_INFO*)APIMalloc(sizeof(NAV_PARTIAL_DEVICE_INFO));

        if (pDevice_info != NULL)
        {
            status = ENGAPIDLNAGetPartialDeviceInfo(udn, pDevice_info);
            EPGE_DBG(("NATDLNA_natGetDeviceInfoFromUDN: ENGAPIDLNAGetPartialDeviceInfo: "
                "status[%d]", status));

            if (OK == status)
            {
                SerialiseDeviceInfo(env, jDLNADevice, pDevice_info);
                jRet = JNI_OK;
            }
            APIFree(pDevice_info);
        }
    }
    EPGE_DBG(("NATDLNA_natGetDeviceInfoFromUDN: Exits with Status [%d]", jRet));
    return jRet;
}

/********************************* Static Functions *********************************/

static STATUS PopulateHNDObject(NatEnv *env, jobject jHNDLoc, jobject jObject)
{
    STATUS  status   = ERROR ;
    NAV_OBJECT *nav_object = NULL;
    ENG_DLNA_HND_OBJECT_LOC hnd_obj_loc = {0};

    if (jHNDLoc != 0 && jObject != 0)
    {
        status = DeSerializeHNDObjectLocator(env, jHNDLoc, &hnd_obj_loc);

        if (OK == status)
        {
            status = ENGAPIDLNAGetHNDObject(&hnd_obj_loc, &nav_object);
            EPGE_DBG(("PopulateHNDObject: ENGAPIDLNAGetHNDObject"
                            " returned status status [%d]", status));

            if ((OK == status) && (nav_object != NULL))
            {
                status = ComposeHNDObject(env, jObject, nav_object);
            }
        }
    }
    else
    {
        EPGE_ERROR_DBG(("PopulateHNDObject: Invalid Object passed"));
    }
    EPGE_DBG(("PopulateHNDObject: returns [%d]", status));
    return status;
}

/* Exposed to GSA module to create HndObject from the result structure */
STATUS NATDLNA_ComposeHNDObject(NatEnv *env, _out_ jobject jHndObject,
    _in_ NAV_OBJECT *nav_object)
{
    STATUS status = ERROR;
    JNI_HND_LOCATOR *jni_hnd_obj_loc = NULL;
    JNI_CDS_OBJECT *jni_hnd_obj = NULL;

    EPGE_DBG(("NatdlnaComposeHNDObject: jHndObject:%d",jHndObject));

    if ((nav_object != NULL) && (jHndObject != 0))
    {
        status = ComposeHNDObject(env, jHndObject, nav_object);

        jni_hnd_obj = (JNI_CDS_OBJECT*)GET_OBJPTR(env, jHndObject);
        jni_hnd_obj_loc = (JNI_HND_LOCATOR*)GET_OBJPTR(env, jni_hnd_obj->jObjLoc);

        if (jni_hnd_obj_loc != NULL)
        {
            jni_hnd_obj_loc->jLocType = LOCATOR_TYPE_HND_OBJECT;
            jni_hnd_obj_loc->jObjectType = nav_object->type;
        }
        else
        {
            EPGE_DBG(("NatdlnaComposeHNDObject: loc NULL"));
        }
    }

    EPGE_DBG(("NatdlnaComposeHNDObject: status:%d",status));

    return status;
}

static void FillUDNIntoHNDObject(NatEnv *env, _out_ jobject jHndObject,_in_ NAV_OBJECT *nav_object)
{
    JNI_CDS_OBJECT *jni_hnd_obj = NULL;
    jstring jTempString[1] = {0};
    SHORT i = 0;

    CREATE_TEMP_JSTRING(env, jTempString, i, nav_object->udn);

    jni_hnd_obj = (JNI_CDS_OBJECT*)GET_OBJPTR(env, jHndObject);

    /* Re-initialize i to 0, before start assigning strings to object. */
    i = 0;
    jni_hnd_obj->jDeviceUDN = jTempString[i];

    RELEASE_ALL_TEMP_JSTRINGS(env, jTempString, i);
}

static STATUS ComposeHNDObject(NatEnv *env, _out_ jobject jHndObject, _in_ NAV_OBJECT *nav_object)
{
    STATUS status = OK;

    EPGE_DBG(("ComposeHNDObject: nav_object->type [%d]", nav_object->type));

    FillUDNIntoHNDObject(env, jHndObject, nav_object);

    switch (nav_object->type)
    {
    case CDS_ITEM:
        SerialiseItem(env, jHndObject, &nav_object->generic_object.item);
        break;

    case CDS_AUDIO_ITEM:
        SerialiseAudioItem(env, jHndObject, &(nav_object->generic_object.audio_item));
        break;

    case CDS_VIDEO_ITEM:
        SerialiseVideoItem(env, jHndObject, &(nav_object->generic_object.video_item));
        break;

    case CDS_CONTAINER:
        SerialiseContainer(env, jHndObject, &(nav_object->generic_object.container));
        break;

    case CDS_IMAGE_ITEM:
        SerialiseImageItem(env, jHndObject, &(nav_object->generic_object.image_item));
        break;

    case CDS_ALBUM:
        SerialiseAlbum(env, jHndObject, &(nav_object->generic_object.album));
        break;

    case CDS_PHOTO_ALBUM:
        SerialiseAlbum(env, jHndObject, &(nav_object->generic_object.photo_album.album));
        break;

    case CDS_MUSIC_TRACK:
        SerialiseMusicTrack(env, jHndObject, &(nav_object->generic_object.music_track));
        break;

    case CDS_AUDIO_BROADCAST:
        SerialiseAudioBroadCast(env, jHndObject, &(nav_object->generic_object.audio_broadcast));
        break;

    case CDS_AUDIO_BOOK:
        SerialiseAudioBook(env, jHndObject, &(nav_object->generic_object.audio_book));
        break;

    case CDS_MOVIE:
        SerialiseMovie(env, jHndObject, &(nav_object->generic_object.movie));
        break;

    case CDS_VIDEO_BROADCAST:
        SerialiseVideoBroadcast(env, jHndObject, &(nav_object->generic_object.video_broadcast));
        break;

    case CDS_MUSIC_VIDEOCLIP:
        SerialiseMusicVideoclip(env, jHndObject, &(nav_object->generic_object.music_videoclip));
        break;

    case CDS_PHOTO:
        SerialisePhoto(env, jHndObject, &(nav_object->generic_object.photo));
        break;

    case CDS_PLAYLIST_ITEM:
        SerialisePlaylistItem(env, jHndObject, &(nav_object->generic_object.playlist_item));
        break;

    case CDS_TEXT_ITEM:
        SerialiseTextItem(env, jHndObject, &(nav_object->generic_object.text_item));
        break;

    case CDS_MUSIC_ALBUM:
        SerialiseMusicAlbum(env, jHndObject, &(nav_object->generic_object.music_album));
        break;

    case CDS_GENRE:
        SerialiseGenre(env, jHndObject, &(nav_object->generic_object.genre));
        break;

    case CDS_MUSIC_GENRE:
        SerialiseMusicGenre(env, jHndObject, &(nav_object->generic_object.music_genre));
        break;

    case CDS_MOVIE_GENRE:
        SerialiseMovieGenre(env, jHndObject, &(nav_object->generic_object.movie_genre));
        break;

    case CDS_PLAYLIST_CONTAINER:
        SerialisePlaylistItemContainer(env, jHndObject,
                            &(nav_object->generic_object.playlist_container));
        break;

    case CDS_PERSON:
        SerialisePerson(env, jHndObject, &(nav_object->generic_object.person));
        break;

    case CDS_MUSIC_ARTIST:
        SerialiseMusicArtist(env, jHndObject,
                                &(nav_object->generic_object.music_artist));
        break;

    case CDS_STORAGE_SYSTEM:
        SerialiseStorageSystem(env, jHndObject, &(nav_object->generic_object.storage_system));
        break;

    case CDS_STORAGE_VOLUME:
        SerialiseStorageVolume(env, jHndObject, &(nav_object->generic_object.storage_volume));
        break;

    case CDS_STORAGE_FOLDER:
    case PRIVATE_AUDIO_ROOT:
    case PRIVATE_VIDEO_ROOT:
    case PRIVATE_IMAGE_ROOT:
    case PRIVATE_INTERNET_ROOT:
    case PRIVATE_FOLDER_ROOT:
    case PRIVATE_GENRE_ROOT:
    case PRIVATE_PUBLISHER_ROOT:
    case PRIVATE_ALBUM_ROOT:
    case PRIVATE_PLAYLIST_ROOT:
    case PRIVATE_ARTIST_ROOT:
    case PRIVATE_DATE_ROOT:
    case PRIVATE_ALL_ROOT:
        SerialiseStorageFolder(env, jHndObject, &(nav_object->generic_object.storage_folder));
        break;

    default:
        CreateDummyHNDObject(env,  jHndObject);

        EPGE_DBG(("ComposeHNDObject. HND Object type [%ld]"
                " is not supported. created dummy object", nav_object->type));
        break;
    }

    EPGE_DBG(("ComposeHNDObject: Exits with status [%d]", status));
    return status;
}

static DEV_DISCOVERY_HANDLER_LIST_ENTRY* GetDevDiscoveryNotificationHandlerEntry(
                                    _in_ ULONG session_handle)
{
    DEV_DISCOVERY_HANDLER_LIST_ENTRY *notification_handler =
                                                f_dev_handler_list_head;

    EPGE_DBG(("GetDevDiscoveryNotificationHandlerEntry: discovery_session_handle [%u]", session_handle));
    /* Find the linked list entry that relates to this Discovery Session Handle. */
    while (notification_handler != NULL)
    {
        if (notification_handler->discoverySessionHandle == session_handle)
        {
            break;
        }
        notification_handler = notification_handler->next;
    }

    EPGE_DBG(("GetDevDiscoveryNotificationHandlerEntry: notification_handler [%u]", notification_handler));
    return notification_handler;
}

static void RemoveDevDiscoveryHandlerList(Globals *gp)
{
    DEV_DISCOVERY_HANDLER_LIST_ENTRY *notification_handler_entry =
                                                f_dev_handler_list_head;
    DEV_DISCOVERY_HANDLER_LIST_ENTRY *temp_entry = NULL;

    while (notification_handler_entry != NULL)
    {
        temp_entry = notification_handler_entry;

        clear_persistent_flag(gp, notification_handler_entry->dev_disc_status_handler);
        clear_persistent_flag(gp, notification_handler_entry->dev_update_handler);

        notification_handler_entry = notification_handler_entry->next;

        PDfree(temp_entry);
    }

    f_dev_handler_list_head = NULL;

    f_browse_status_callback_meth = NULL;
    f_browse_status_callback_obj = 0;

    ENGAPIDLNARegisterDeviceDiscoveryStatusHandler(NULL);
    ENGAPIDLNARegisterDeviceUpdateHandler(NULL);
    ENGAPIDLNARegisterBrowseStatusHandler(NULL);
}

static void RemoveDevDiscoveryHandlerEntry(_in_ ULONG session_handle)
{
    DEV_DISCOVERY_HANDLER_LIST_ENTRY *notification_handler_entry =
                                                f_dev_handler_list_head;
    DEV_DISCOVERY_HANDLER_LIST_ENTRY *prev_handler_entry = NULL;

    /* Remove this listener from the linked list */
    while (notification_handler_entry != NULL)
    {
        if (notification_handler_entry->discoverySessionHandle == session_handle)
        {
            if (notification_handler_entry == f_dev_handler_list_head)
            {
                /* reset the head of the linked-list */
                f_dev_handler_list_head = notification_handler_entry->next;
            }
            else
            {
                /* re-link the list around the node being removed */
                prev_handler_entry->next = notification_handler_entry->next;
            }

            PDfree(notification_handler_entry);
            break;  /* from while */
        }
        prev_handler_entry = notification_handler_entry;
        notification_handler_entry = notification_handler_entry->next;
    }
    if (f_dev_handler_list_head == NULL)
    {
        /* Deregister the handler from appengine */
        ENGAPIDLNARegisterDeviceDiscoveryStatusHandler(NULL);
        ENGAPIDLNARegisterDeviceUpdateHandler(NULL);
    }

    return;
}

static void NotifyJava_DLNABrowseStatus(_in_ ULONG session_handle, _in_ USHORT slot_index)
{
    i32 ret = 0;

    EPGE_DBG(("NotifyJava_DLNABrowseStatus: browse_session_handle [%u], slot_index [%u], "
        "f_browse_status_callback_meth [%u]", session_handle, slot_index, f_browse_status_callback_meth));

    if (f_browse_status_callback_meth != NULL)
    {
        ret = CallVoidMethod(f_browse_status_callback_meth,
                                      f_browse_status_callback_obj,
                                      0, /* refs mask */
                                      2, /* num params */
                                      (jint)session_handle,
                                      (jint)slot_index);

        CheckCallVoidMethodReturn(ret);
        EPGE_DBG(("NotifyJava_DLNABrowseStatus: Notified to Engine JAVA."));
    }
    EPGE_DBG(("NotifyJava_DLNABrowseStatus: Exit"));
}

static void NotifyJava_DeviceUpdateEvent(ULONG session_handle, NAV_DEVICE_NOTIFY_TYPE device_update,
                                NAV_PARTIAL_DEVICE_INFO *nav_partial_dev_info)
{
    i32 ret = 0;
    DEV_DISCOVERY_HANDLER_LIST_ENTRY *notification_handler_entry = NULL;

    EPGE_DBG(("NotifyJava_DeviceUpdateEvent () :: device_status= %d",device_update));

    memcpy(&f_last_updated_device_info, nav_partial_dev_info, sizeof(NAV_PARTIAL_DEVICE_INFO));

    notification_handler_entry = GetDevDiscoveryNotificationHandlerEntry(session_handle);

    if (notification_handler_entry != NULL)
    {
        ret = CallVoidMethod(notification_handler_entry->notify_dev_update_methp,
                             notification_handler_entry->dev_update_handler,
                            0, /* refs mask */
                            2,
                            (jint)nav_partial_dev_info->device_number,
                            (jint)device_update);
        CheckCallVoidMethodReturn(ret);
    }
}

static void NotifyJava_DeviceDiscoveryStatus(PL_ENG_DLNA_DEV_DISCOVERY_EVENT *pld,
                        ENG_DLNA_DEVICE_DISCOVERY_STATUS dev_discovery_status)
{
    i32 ret = 0;
    DEV_DISCOVERY_HANDLER_LIST_ENTRY *notification_handler_entry = NULL;

    EPGE_DBG(("NotifyJava_DeviceDiscoveryStatus () :: dev_discovery_status= %d",
                                                            dev_discovery_status));

    notification_handler_entry = GetDevDiscoveryNotificationHandlerEntry(pld->discovery_session_handle);

    if (notification_handler_entry != NULL)
    {
        ret = CallVoidMethod(notification_handler_entry->notify_disc_status_methp,
                             notification_handler_entry->dev_disc_status_handler,
                            0, /* refs mask */
                            3,
                            (jint)dev_discovery_status,
                            (jint)pld->upnp_error_code,
                            (jint)pld->api_type);
        CheckCallVoidMethodReturn(ret);
        EPGE_DBG(("NotifyJava_DeviceDiscoveryStatus () : Notifed to JEPG."));
    }
}

static STATUS SetDevDiscoveryCallback(_in_ NatEnv *env,
                                                _in_ jobject jDLNADeviceHandler)
{
    Class *clsp = NULL;
    STATUS status = ERROR;
    JNI_DLNA_DEVICE_HANDLER *jni_device_handler = NULL;
    DEV_DISCOVERY_HANDLER_LIST_ENTRY *list_entry = NULL;

    if (env != NULL && jDLNADeviceHandler != 0)
    {
        jni_device_handler = (JNI_DLNA_DEVICE_HANDLER *) GET_OBJPTR(env, jDLNADeviceHandler);

        list_entry = GetDevDiscoveryNotificationHandlerEntry(jni_device_handler->jDiscoverySessionHandle);

        /* Add a new List Entry, iff there's no entry already existing for this session.*/
        if (list_entry == NULL)
        {
            list_entry = PDalloc(sizeof (DEV_DISCOVERY_HANDLER_LIST_ENTRY));

            if (list_entry != NULL)
            {
                list_entry->discoverySessionHandle =
                                            jni_device_handler->jDiscoverySessionHandle;

                /* Register Device discovery status handler. */
                clsp = GET_CLASS((Globals *)env,
                            GET_OBJTYPE(jni_device_handler->jDeviceDiscoveryStatusHandler));
                list_entry->dev_disc_status_handler =
                                    jni_device_handler->jDeviceDiscoveryStatusHandler;
                list_entry->notify_disc_status_methp =
                    get_method(GET_CLSP_FDBUF((Globals *)env, clsp), clsp->first_method_index);
                set_persistent_flag((Globals *)env, jni_device_handler->jDeviceDiscoveryStatusHandler);

                /* Register Device update handler. */
                clsp = GET_CLASS((Globals *)env, GET_OBJTYPE(jni_device_handler->jDeviceUpdateHandler));
                list_entry->dev_update_handler =
                                            jni_device_handler->jDeviceUpdateHandler;
                list_entry->notify_dev_update_methp =
                    get_method(GET_CLSP_FDBUF((Globals *)env, clsp), clsp->first_method_index);
                set_persistent_flag((Globals *)env, jni_device_handler->jDeviceUpdateHandler);

                if (f_dev_handler_list_head == NULL)
                {
                    /* 1st element in list */
                    list_entry->next = NULL;
                    /* Register the listener only once with appengine */
                    ENGAPIDLNARegisterDeviceDiscoveryStatusHandler(NotifyJava_DeviceDiscoveryStatus);
                    ENGAPIDLNARegisterDeviceUpdateHandler(NotifyJava_DeviceUpdateEvent);
                }
                else
                {
                    list_entry->next = f_dev_handler_list_head;
                }

                f_dev_handler_list_head = list_entry;
                status = OK;
            }
            else
            {
                EPGE_ERROR_DBG(("SetDevDiscoveryCallback: Failed Memory allocation"));
            }
        }
    }

    return status;
}

static void NotifyJava_PlaylistQueryResponse(ULONG session_handle, NAV_PROPERTY_QUERY_STATUS status, NAV_PLYALIST_CALLBACK_DATA *nav_callback_data)
{
    i32 ret = 0;

    EPGE_DBG(("NotifyJava_PlaylistQueryResponse"));
    ret = CallVoidMethod(f_PlaylistQueryResponseCallbackMethod ,
                         f_PlaylistQueryResponseCallbackObj,
                        0, /* refs mask */
                        4,
                        (jint)session_handle,
                        (jint)status,
                        (jint)nav_callback_data->total_count,
                        (jint)nav_callback_data->index_of_file);
    CheckCallVoidMethodReturn(ret);
}

static void RemovePlaylistQueryListener(void)
{
    ENGAPIDLNARegisterPlaylistQueryResponseHandler(NULL);

    f_PlaylistQueryResponseCallbackMethod = NULL;
    f_PlaylistQueryResponseCallbackObj = 0;
}

#endif /* FEATURE_MEDIA_EXTENDER */

