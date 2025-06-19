/*****************************************************************************
*  Copyright (c) 2003  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  EPG Engine
*  Task/Module Name    :  VM native methods
*  File Name           :  natdlna.h
*  Author              :  Vijay Prakash
*  Originated          :
*
*  Description         :  Native DLNA module definitions
*
******************************************************************************
*  Last Modification
*  -------------------------------------------------------
*  $Revision:     $$Author:   $$Date:     $
*
******************************************************************************/

typedef enum _DLNA_ERROR
{
    DLNA_ERROR_DOMAIN_ID_UNAVAILABLE = -100, /* DLNAConstants.DOMAIN_ID_UNAVAILABLE is mapped on this enum */
} DLNA_ERROR;


typedef struct _JNI_HND_LOCATOR
{
    jstring jObjectId;
    jint jObjectType;
    jint jListIndex;
    jint jObjIndex;
    jint jLocType;
} JNI_HND_LOCATOR;

/* Structrue for DLNA device. */
typedef struct _JNI_DLNA_DEVICE
{
    jstring jFriendlyName;
    jstring jDeviceType;
    jstring jControlURL;
    jstring jModelNumber;
    jstring jUDN;
    jstring jSTBFeatureSet;
    jint jDeviceID;
    jint jDeviceAuthStatus;
    jint jDeviceAuthErrorCode;	
} JNI_DLNA_DEVICE;

/* Structrue for DLNA device list. */
typedef struct _JNI_DLNA_DEVICE_LIST
{
    jint jSize;
    jint jDiscoverySessionHandle;
} JNI_DLNA_DEVICE_LIST;

/* Structrue for DLNA device browser  */
typedef struct _JNI_DLNA_SORT_CRITERIA
{
    jint jSortType;
    jint jSortOrder;
} JNI_DLNA_SORT_CRITERIA;

/* Structrue for DLNA device browser  */
typedef struct _JNI_DLNA_DEVICE_BROWSER
{
    jobject jBrowseRequestTable;
    jobject jPlayListQueryResponseHandler;
    jobject jBrowserSettings;
    jint jBrowserHandle;
    jint jDeviceID;
} JNI_DLNA_DEVICE_BROWSER;

/* Structrue for DLNA device browser settings. */
typedef struct _JNI_DLNA_DEVICE_BROWSER_SETTINGS
{
    jobject jDmsDevice;
    jobject jSortCriteria;
    jstring jAcceptLanguage;
} JNI_DLNA_DEVICE_BROWSER_SETTINGS;

/* Structrue for DLNA device browser settings. */
typedef struct _JNI_DLNA_BROWSER_REQUEST_PARAMS
{
    jobject jHNDObjectLoc;
    jobject jBrowseFilter;
    jint jStartingIndex;
    jint jRequestCount;
    jint jBrowseType;
} JNI_DLNA_BROWSER_REQUEST_PARAMS;

typedef struct _JNI_DLNA_DEVICE_BROWSE_FILTER
{
    jintArray jObjectTypes;
}JNI_DLNA_DEVICE_BROWSE_FILTER;

/* Structrue for DLNA Browse Response Event. */
typedef struct _JNI_DLNA_BROWSE_RESPONSE_EVENT
{
    jobjectArray jHNDObjectLocList;
    jobject jHNDObjectList;
    jint jRequestStatus;
    jint jTotalNumResults;
    jint jResultCount;
    jint jNumContainers;
    jint jNumItems;
    jint jRequestHandle;
    jint jBrowserHandle;
    jint jErrorId;
    jint jOperationCode;
} JNI_DLNA_BROWSE_RESPONSE_EVENT;

/* Structrue for DLNA device browser  */
typedef struct _JNI_DLNA_DEVICE_HANDLER
{
    jobject jDeviceUpdateHandler;
    jobject jDeviceDiscoveryStatusHandler;
    jint    jDiscoverDeviceType;
    jint    jDiscoverySessionHandle;
    jint    deviceDiscoveryFilter;
} JNI_DLNA_DEVICE_HANDLER;

typedef struct _JNI_CDS_OBJECT
{
    jobject jObjLoc;
    jobject jParentObjLoc;
    jstring jTitle;
    jstring jCreator;
    jstring jClass;
    jstring jWriteStatus;
    jstring jIconURL;
    jstring jDeviceUDN;
    jint jRating;
    BOOLEAN jRestricted;
} JNI_CDS_OBJECT;

typedef struct _JNI_CDS_ITEM
{
    /* inherited from JNI_CDS_OBJECT */
    JNI_CDS_OBJECT jHndObject;
    jstring jRefID;
    jstring jRes;
    jstring jAlbumArtUri;
} JNI_CDS_ITEM;

typedef struct _JNI_CDS_AUDIO_ITEM
{
    JNI_CDS_ITEM jItem;
    jstring jGenre;
    jstring jDescription;
    jstring jLongDescription;
    jstring jPublisher;
    jstring jLanguage;
    jstring jRelation;
    jstring jRights;
    jint jDuration;
    jint jBitrate;
} JNI_CDS_AUDIO_ITEM;

typedef struct _JNI_CDS_MUSIC_TRACK
{
    JNI_CDS_AUDIO_ITEM jAudioItem;
    jstring             jArtist;
    jstring             jAlbum;
    jstring             jOriginal_track_number;
    jstring             jPlaylist;
    jstring             jStorage_medium;
    jstring             jContributor;
    jstring             jDate;
    jstring             jTime;
} JNI_CDS_MUSIC_TRACK;

typedef struct _JNI_CDS_AUDIO_BROADCAST
{
    JNI_CDS_AUDIO_ITEM jAudioItem;
    jstring             jRegion;
    jstring             jRadioCallSign;
    jstring             jRadioStationId;
    jstring             jRadioBand;
    jstring             jChannelNum;
}JNI_CDS_AUDIO_BROADCAST;

typedef struct _JNI_CDS_AUDIO_BOOK
{
    JNI_CDS_AUDIO_ITEM jAudioItem;
    jstring             jStorageMedium;
    jstring             jProducer;
    jstring             jContributor;
    jstring             jDate;
    jstring             jTime;
}JNI_CDS_AUDIO_BOOK;

typedef struct _JNI_CDS_VIDEO_ITEM
{
    JNI_CDS_ITEM jItem;
    jstring jGenre;
    jstring jLongDescription;
    jstring jProducer;
    jstring jActor;
    jstring jDirector;
    jstring jDescription;
    jstring jPublisher;
    jstring jLanguage;
    jstring jRelation;
    jint jDuration;
    jint jBitrate;
    jint jResolutionHeight;
    jint jResolutionWidth;
    jint jLocalLastViewedPosition;
    jint jGlobalLastViewedPosition;
    jint jLocalLastViewedTimePosition;
    jint jGlobalLastViewedTimePosition;
} JNI_CDS_VIDEO_ITEM;

typedef struct _JNI_CDS_MOVIE
{
    JNI_CDS_VIDEO_ITEM jVideoItem;
    jstring            jStorageMedium;
    jstring             jDvdRegionCode;
    jstring             jChannelName;
    jstring             jScheduledStartTime;
    jstring             jScheduledEndTime;
} JNI_CDS_MOVIE;

typedef struct _JNI_CDS_VIDEO_BROADCAST
{
    JNI_CDS_VIDEO_ITEM jVideoItem;
    jstring             jRegion;
    jstring             jChannelNumber;
} JNI_CDS_VIDEO_BROADCAST;

typedef struct _JNI_CDS_MUSIC_VIDEOCLIP
{
    JNI_CDS_VIDEO_ITEM jVideoItem;
    jstring             jArtist;
    jstring             jStorageMedium;
    jstring             jAlbum;
    jstring             jScheduledStartTime;
    jstring             jScheduledEndTime;
    jstring             jDirector;
    jstring             jContributor;
    jstring             jDate;
    jstring             jTime;
}JNI_CDS_MUSIC_VIDEOCLIP;

typedef struct _JNI_CDS_IMAGE_ITEM
{
    JNI_CDS_ITEM jItem;
    jstring jLongDescription;
    jstring jStorageMedium;
    jstring jDescription;
    jstring jPublisher;
    jstring jDate;
    jstring jTime;
    jstring jRights;
    jint jResolutionHeight;
    jint jResolutionWidth;
    jint jSize;
} JNI_CDS_IMAGE_ITEM;

typedef struct _JNI_CDS_PHOTO
{
    JNI_CDS_IMAGE_ITEM jImageItem;
    jstring             jAlbum;
} JNI_CDS_PHOTO;

typedef struct _JNI_CDS_PLAYLIST_ITEM
{
    JNI_CDS_ITEM   jItem;
    jstring         jArtist;
    jstring         jGenre;
    jstring         jLongDescription;
    jstring         jStorageMedium;
    jstring         jDescription;
    jstring         jDate;
    jstring         jTime;
    jstring         jLanguage;
}JNI_CDS_PLAYLIST_ITEM;

typedef struct _JNI_CDS_TEXT_ITEM
{
     JNI_CDS_ITEM   jItem;
    jstring         jAuthor;
    jstring         jProtection;
    jstring         jLongDescription;
    jstring         jStorageMedium;
    jstring         jDescription;
    jstring         jPublisher;
    jstring         jContributor;
    jstring         jDate;
    jstring         jTime;
    jstring         jRelation;
    jstring         jLanguage;
    jstring         jRights;
}JNI_CDS_TEXT_ITEM;

typedef struct _JNI_CDS_CONTAINER
{
    JNI_CDS_OBJECT jHndObject;
    jstring jCreateClass;
    jstring jSearchClass;
    jint jChildCount;
    BOOLEAN jSearchable;
    BOOLEAN jRestricted;
} JNI_CDS_CONTAINER;

typedef struct _JNI_CDS_ALBUM
{
    JNI_CDS_CONTAINER jContainer;
    jstring jStorageMedium;
    jstring jLongDescription;
    jstring jDescription;
    jstring jPublisher;
    jstring jContributor;
    jstring jDate;
    jstring jTime;
    jstring jRelation;
    jstring jRights;

} JNI_CDS_ALBUM;

typedef struct _JNI_CDS_MUSIC_ALBUM
{
    JNI_CDS_ALBUM  jAlbum;
    jstring         jArtist;
    jstring         jGenre;
    jstring         jProducer;
    jstring         jAlbumArtUrl;
    jstring         jToc;
} JNI_CDS_MUSIC_ALBUM;

typedef struct _JNI_CDS_GENRE
{
    JNI_CDS_CONTAINER jContainer;
    jstring             jLongDescription;
    jstring             jDescription;
} JNI_CDS_GENRE;

typedef struct _JNI_CDS_MUSIC_GENRE
{
    JNI_CDS_GENRE jGenre;
} JNI_CDS_MUSIC_GENRE;

typedef struct _JNI_CDS_MOVIE_GENRE
{
    JNI_CDS_GENRE jGenre;
} JNI_CDS_MOVIE_GENRE;

typedef struct _JNI_CDS_PLAYLIST_CONTAINER
{
    JNI_CDS_CONTAINER jContainer;
    jstring             jArtist;
    jstring             jGenre;
    jstring             jLongDescription;
    jstring             jProducer;
    jstring             jStorageMedium;
    jstring             jDescription;
    jstring             jContributor;
    jstring             jDate;
    jstring             jTime;
    jstring             jLanguage;
    jstring             jRights;
} JNI_CDS_PLAYLIST_CONTAINER;

typedef struct _JNI_CDS_PERSON
{
    JNI_CDS_CONTAINER jContainer;
    jstring             jLanguage;
} JNI_CDS_PERSON;

typedef struct _JNI_CDS_MUSIC_ARTIST
{
    JNI_CDS_CONTAINER jPerson;
    jstring         jGenre;
    jstring         jArtistDiscographyUri;
} JNI_CDS_MUSIC_ARTIST;

typedef struct _JNI_CDS_STORAGE_SYSTEM
{
   JNI_CDS_CONTAINER jContainer;
    jstring             jStorageTotal;
    jstring             jStorageUsed;
    jstring             jStorageFree;
    jstring             jStorageMaxPartition;
    jstring             jStorageMedium;
} JNI_CDS_STORAGE_SYSTEM;

typedef struct _JNI_CDS_STORAGE_VOLUME
{
    JNI_CDS_CONTAINER jContainer;
    jstring             jStorageTotal;
    jstring             jStorageUsed;
    jstring             jStorageFree;
    jstring             jStorageMedium;
} JNI_CDS_STORAGE_VOLUME;

typedef struct _JNI_CDS_STORAGE_FOLDER
{
    JNI_CDS_CONTAINER jContainer;
    jstring             jStorageUsed;
} JNI_CDS_STORAGE_FOLDER;

typedef struct _JNI_DMS_DEVICE
{
    jobject jDevice;
    jobject jCdsService;
    jobject jConnService;
    jobject jVendorService;

} JNI_DMS_DEVICE;

typedef struct _JNI_DLNA_DEVICE_INFO
{
    jstring jBaseURL;
    jstring jDeviceType;
    jstring     jFriendlyName;
    jstring     jManufacturerName;
    jstring     jManufacturerURL;
    jstring     jModelDescription;
    jstring     jModelName;
    jstring     jModelNumber;
    jstring     jModelURL;
    jstring     jSerialNumber;
    jstring     jUpc;
    jstring     jUdn;
    jstring     jPresentationURL;
    jint            jAdvrTimeOut;
} JNI_DLNA_DEVICE_INFO;

typedef struct _JNI_DLNA_SERVICE
{
    jstring     jServiceType;
    jstring     jServiceId;
    jstring     jSCPDURL;
    jstring     jControlURL;
    jstring     jEventSubURL;
    jstring     jEventSID;
    jint         jSubscrTimeout;
} JNI_DLNA_SERVICE;

typedef struct
_JNI_BROWSE_RESPONSE_INFORMATION
{
    jobject  jDeviceInfo;
    jint jBrowseReqCount;
    jint jRequestTag;

} JNI_BROWSE_RESPONSE_INFORMATION;

typedef struct _JNI_DLNA_SETTINGS
{
    jstring jUserAgent;
    jint jCommitMask;
}JNI_DLNA_SETTINGS;

STATUS NATDLNA_ComposeHNDObject(NatEnv *env,	_out_ jobject jHndObject,
	_in_ NAV_OBJECT *nav_object);

/* Native methods of DLNADeviceBrowser. */

#define NATDLNA_natSetBrowseStatusHandler               \
            Java_com_nds_core_dlna_DLNABrowseHandler_natSetBrowseStatusHandler

#define NATDLNA_natCreateDeviceBrowser                  \
            Java_com_nds_core_dlna_DLNADeviceBrowser_natCreateDeviceBrowser

#define NATDLNA_natDestroyDeviceBrowser                  \
            Java_com_nds_core_dlna_DLNADeviceBrowser_natDestroyDeviceBrowser

#define NATDLNA_natSetBrowserSettings                   \
            Java_com_nds_core_dlna_DLNADeviceBrowser_natSetBrowserSettings

#define NATDLNA_natGetBrowseResponseData                   \
            Java_com_nds_core_dlna_BrowseResponseEvent_natGetBrowseResponseData

#define NATDLNA_natFillBrowseResponse                   \
            Java_com_nds_core_dlna_BrowseResponseEvent_natFillBrowseResponse

#define NATDLNA_natFreeBrowseResponseDataCache                   \
            Java_com_nds_core_dlna_BrowseResponseEvent_natFreeBrowseResponseDataCache

/* Native methods of DLNADeviceHandler. */
#define NATDLNA_natStartDeviceDiscovery \
            Java_com_nds_core_dlna_DLNADeviceHandler_natStartDeviceDiscovery

#define NATDLNA_natStopDeviceDiscovery \
            Java_com_nds_core_dlna_DLNADeviceHandler_natStopDeviceDiscovery

/* Native methods of DLNADevice. */
#define NATDLNA_natGetDevice    \
            Java_com_nds_core_dlna_DLNADevice_natGetDevice

/* Native methods of DLNADeviceList. */
#define NATDLNA_natGetDeviceList    \
            Java_com_nds_core_dlna_DLNADeviceList_natGetDeviceList

#define NATDLNA_natGetDeviceAtIndex    \
            Java_com_nds_core_dlna_DLNADeviceList_natGetDeviceAtIndex

#define NATDLNA_natGetDeviceFromUDN    \
            Java_com_nds_core_dlna_DLNADeviceList_natGetDeviceFromUDN

#define NATDLNA_natGetDeviceIndexInList    \
            Java_com_nds_core_dlna_DLNADeviceList_natGetDeviceIndexInList


/* Native methods of DLNADeviceBrowser. */
#define NATDLNA_natBrowseRequest    \
            Java_com_nds_core_dlna_DLNADeviceBrowser_natBrowseRequest

#define NATDLNA_natCreateDeviceBrowser    \
            Java_com_nds_core_dlna_DLNADeviceBrowser_natCreateDeviceBrowser

#define NATDLNA_natGetBrowserSettings    \
            Java_com_nds_core_dlna_DLNADeviceBrowser_natGetBrowserSettings

#define NATDLNA_natSetBrowserSettings    \
            Java_com_nds_core_dlna_DLNADeviceBrowser_natSetBrowserSettings

#define NATDLNA_natGetRootHNDObject    \
            Java_com_nds_core_dlna_DLNADeviceBrowser_natGetRootHNDObject

/* For Navigation */
#define NATDLNA_natGetHNDObject \
    Java_com_nds_core_dlna_HNDObject_natGetHNDObject

#define NATDLNA_natGetAudioItem \
    Java_com_nds_core_dlna_AudioItem_natGetAudioItem

#define NATDLNA_natGetContainer \
    Java_com_nds_core_dlna_Container_natGetContainer

#define NATDLNA_natGetImageItem     \
    Java_com_nds_core_dlna_ImageItem_natGetImageItem

#define NATDLNA_natGetHNDItem    \
    Java_com_nds_core_dlna_Item_natGetHNDItem

#define NATDLNA_natGetVideoItem   \
    Java_com_nds_core_dlna_VideoItem_natGetVideoItem

#define NATDLNA_natSetVideoItem   \
    Java_com_nds_core_dlna_VideoItem_natSetVideoItem

#define NATDLNA_natGetAlbum   \
    Java_com_nds_core_dlna_Album_natGetAlbum

#define NATDLNA_natGetAudioBook   \
    Java_com_nds_core_dlna_AudioBook_natGetAudioBook

#define NATDLNA_natGetAudioBroadcast   \
    Java_com_nds_core_dlna_AudioBroadcast_natGetAudioBroadcast

#define NATDLNA_natGetGenre   \
    Java_com_nds_core_dlna_Genre_natGetGenre

#define NATDLNA_natGetMovie   \
    Java_com_nds_core_dlna_Movie_natGetMovie

#define NATDLNA_natGetMusicAlbum   \
    Java_com_nds_core_dlna_MusicAlbum_natGetMusicAlbum

#define NATDLNA_natGetMusicArtist   \
    Java_com_nds_core_dlna_MusicArtist_natGetMusicArtist

#define NATDLNA_natGetMusicTrack   \
    Java_com_nds_core_dlna_MusicTrack_natGetMusicTrack

#define NATDLNA_natGetMusicVideoclip   \
    Java_com_nds_core_dlna_MusicVideoclip_natGetMusicVideoclip

#define NATDLNA_natGetPerson   \
    Java_com_nds_core_dlna_Person_natGetPerson

#define NATDLNA_natGetPhoto   \
    Java_com_nds_core_dlna_Photo_natGetPhoto

#define NATDLNA_natGetPlaylistContainer   \
    Java_com_nds_core_dlna_PlaylistContainer_natGetPlaylistContainer

#define NATDLNA_natGetPlaylistItem   \
    Java_com_nds_core_dlna_PlaylistItem_natGetPlaylistItem

#define NATDLNA_natGetStorageFolder   \
    Java_com_nds_core_dlna_StorageFolder_natGetStorageFolder

#define NATDLNA_natGetStorageSystem   \
    Java_com_nds_core_dlna_StorageSystem_natGetStorageSystem

#define NATDLNA_natGetTextItem   \
    Java_com_nds_core_dlna_TextItem_natGetTextItem

#define NATDLNA_natGetVideoBroadcast   \
    Java_com_nds_core_dlna_VideoBroadcast_natGetVideoBroadcast

#define NATDLNA_natGetStorageVolume   \
    Java_com_nds_core_dlna_StorageVolume_natGetStorageVolume

#define NATDLNA_natGetMovieGenre   \
    Java_com_nds_core_dlna_MovieGenre_natGetMovieGenre

#define NATDLNA_natGetMusicGenre   \
    Java_com_nds_core_dlna_MusicGenre_natGetMusicGenre

#define NATDLNA_natFindHNDObject    \
    Java_com_nds_core_dlna_HNDObjectList_natFindHNDObject

#define NATDLNA_natconfigureDLNASettings    \
        Java_com_nds_core_dlna_DLNAManagerImpl_natconfigureDLNASettings

#define NATDLNA_natQueryPlayListData \
                Java_com_nds_core_dlna_DLNADeviceBrowser_natQueryPlayListData

#define NATDLNA_natSetPlayListQueryListener \
    Java_com_nds_core_dlna_DLNABrowseHandler_natSetPlayListQueryListener

#define NATDLNA_natGetDeviceInfoFromUDN    \
    Java_com_nds_core_dlna_DLNAManagerImpl_natGetDeviceInfoFromUDN


