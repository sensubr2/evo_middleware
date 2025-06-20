/*****************************************************************************
*  Copyright (c) 2002  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  VOD over IP
*  Task/Module Name    :  VM native
*  File Name           :  group.h
*  Author              :  Vinod Kumar Mishra
*  Originated          :
*
*  Description         :  header file for vod over IP native implementation series based
*                      :
*
******************************************************************************/


#ifndef _GROUP_H_
#define _GROUP_H_

typedef enum
{
    PROGRAM_GROUP_ERROR_NO_IP_NETWORK_CONN = 1,
    PROGRAM_GROUP_MEMORY_REQUEST_ERROR,
    PROGRAM_GROUP_ERROR_UNKNOWN,
    PROGRAM_GROUP_ERROR_ON_DEMOND_SERVER_NOT_SET,
    PROGRAM_GROUP_ERROR_ON_DEMOND_SERVER_NOT_AVAILABLE,
    PROGRAM_GROUP_ERROR_FEATURE_NOT_SUPPORTED,
    PROGRAM_GROUP_TFTP_REQUEST_ERROR
}PROGRAM_GROUP_ERROR_ENUM;

/*******************************************************
 *            Data structure                           *
 *******************************************************/

typedef struct _vod_event_ref
{
    USHORT    event_id;               /* Event ID */
    USHORT    service_id;             /* Service ID */
    USHORT    transport_stream_id;    /* Transport stream ID */
    USHORT    original_network_id;    /* Original network ID */
    NDS_TIME  start_date_time;        /* Event starting date/time */
}SERIES_EVENT_REF;


typedef struct _JNI_PROGRAM_GROUP
{
    jobjectArray assetList;
    jobjectArray returnAssetList;
    jobject      refLocation;

    jstring  progGroupName ;
    jstring  titleSortString;

    jint     programGroupId;
    jint     programGroupType;

    jint     receivedNumberOfPrograms ;
    jint     MaxNoOfProgramEntries;


    jint     genre;
    jint     subGenre;
    jint     sortType;
    jint     sortStringStartIndex;
    jint     sortStringEndIndex;
    jint     contentFilter;

    jint     ndsTime;
    jint     ndsDate;
    jint     episodeNumber;
    jint     newProgramGroup;
    jint     direction;
    jint     includeCurrent;
    jint     gotNull;
}JNI_PROGRAM_GROUP;
#ifndef FEATURE_STANDARD_JNI
typedef JNI_PROGRAM_GROUP* JNI_PROGRAM_GROUP_REF;
#else
typedef jobject JNI_PROGRAM_GROUP_REF;
#endif

/*
 * Native definition of the layout of private fields within the Java com.nds.core.vod.Asset
 * class that we need to access.  Any changes to the Java class will need to be
 * reflected in this definition.
 */
typedef struct _JNI_ASSET
{
    jstring     assetID;                  /* Asset Id */
    jstring     uri;
	jstring     urlString;
    jstring     title;
    jstring     synopsis;
    jint        duration;
    jint        genre;
    jint        subGenre;
    jint        userNibbles;
    jint        parentalRating;
    jint        eventID;
    jint        serviceID;
    jint        transportStreamID;
    jint        originalNetworkID;
    jint        ndsTime;
    jint        ndsDate;
    jint        sortStringStartIndex;
    jint        sortStringEndIndex;
    jint        episodeNumber;
	jint        urlType;
    jboolean    ppv;
} JNI_ASSET;
#ifndef FEATURE_STANDARD_JNI
typedef JNI_ASSET* JNI_ASSET_REF;
#else
typedef jobject JNI_ASSET_REF;
#endif


#ifdef _WIN32
extern BOOLEAN first_group_search;
extern BOOLEAN all_group_data_sent;
extern BOOLEAN all_event_data_sent;
extern BOOLEAN first_event_search;
#endif /* _WIN32 */

extern jint convertStatusToJniErrorCodeForSeries(STATUS status);
extern UBYTE* RemoveLanguageCode(UBYTE *title_match_string);

#define DEFAULT_SERVICE_ID          (9999)
#define DEFAULT_TR_STREAM_ID        (0)
#define DEFAULT_ORIGINAL_NETWORK_ID (171)
#endif /* _GROUP_H_ */
