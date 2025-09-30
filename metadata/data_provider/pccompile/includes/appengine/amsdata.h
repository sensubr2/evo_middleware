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
*  Project Name        :  AppEngine                                           *
*  Task/Module Name    :  AMS AppEngine module for application                *
*  File Name           :  amsdata.h                                           *
*  Author              :  Praveen K                                           *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  This module support the logging of ewvent with      *
*                         AMS Engine                                          *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   1.0  $$Author:   Praveen K  $$Date:   Dec 12 2011 12:59:14  $ *
*                                                                             *
******************************************************************************/
#ifdef FEATURE_AMS
#ifndef _in_
#define _in_
#endif

#ifndef _out_
#define _out_
#endif

#define AMS_MAX_COMPONENT_PRIVATE_DATA_SIZE (55)
#define MAX_NUM_SERVICES_PER_PAYLOAD (24)

typedef enum _AMS_APP_DATA_TYPE_MASK
{
    AMS_APP_DATA_NONE_MASK                  = 0x00000000,
    AMS_APP_DATA_SCREEN_MENU_DISPLAY_MASK   = 0x00000001,
    AMS_APP_DATA_BMAIL_MASK                 = 0x00000002,
    AMS_APP_DATA_REMINDER_SETTING_MASK      = 0x00000004,
    AMS_APP_DATA_RECORD_SETTING_MASK        = 0x00000008,
    AMS_APP_DATA_HD_SETTING_MASK            = 0x00000010,
    AMS_APP_DATA_LANGUAGE_SETTING_MASK      = 0x00000020,
    AMS_APP_DATA_NOTIFICATION_SETTING_MASK  = 0x00000040,
    AMS_APP_DATA_CHANNEL_LIST_CHANGE_MASK   = 0x00000080,
    AMS_APP_DATA_CHANNEL_LIST_MASK          = 0x00000100,
    AMS_APP_DATA_PLANNER_ACCESS_MASK        = 0x00000200,
    AMS_APP_DATA_PICTURE_SETTING_MASK       = 0x00000400,
    AMS_APP_DATA_SOUND_SETTING_MASK         = 0x00000800,
    AMS_APP_DATA_PARENTAL_RATING_MASK       = 0x00001000,
    AMS_APP_DATA_EPG_AD_DISPLAY_MASK        = 0x00002000,
    AMS_APP_DATA_VOD_DOWNLOAD_MASK          = 0x00004000
}AMS_APP_DATA_TYPE_MASK;

typedef enum _AMS_COMPONENT_ID
{
    AMS_COMPONENT_NONE          = 0,
    AMS_COMPONENT_EPG           = 1,
    AMS_COMPONENT_INTERACTIVE   = 2,
    AMS_COMPONENT_MAX           = 0xFF
}AMS_COMPONENT_ID;

typedef enum _AMS_DATA_TYPE
{
    AMS_DATA_TYPE_NONE                       = 0,
    AMS_DATA_TYPE_SCREEN_MENU_DISPLAY        = 1,
    AMS_DATA_TYPE_BMAIL                      = 2,
    AMS_DATA_TYPE_REMINDER_SETTING           = 3,
    AMS_DATA_TYPE_RECORD_SETTING             = 4,
    AMS_DATA_TYPE_HD_SETTING                 = 5,
    AMS_DATA_TYPE_LANGUAGE_SETTING           = 6,
    AMS_DATA_TYPE_NOTIFICATION_SETTING       = 7,
    AMS_DATA_TYPE_CHANNEL_LIST_CHANGE        = 8,
    AMS_DATA_TYPE_CHANNEL_LIST               = 9,
    AMS_DATA_TYPE_PLANNER_ACCESS             = 10,
    AMS_DATA_TYPE_PICTURE_SETTING            = 11,
    AMS_DATA_TYPE_SOUND_SETTING              = 12,
    AMS_DATA_TYPE_PARENTAL_RATING            = 13,
    AMS_DATA_TYPE_VOD_DOWNLOAD               = 14,
    AMS_DATA_TYPE_EPG_AD_DISPLAY            = 100,  /*Giving different value for ads to make space for other EPG logging req in future as per Architect comment*/
    AMS_DATA_TYPE_MAX                        = 0xFF
}AMS_DATA_TYPE;

typedef enum _AMS_LIST_TYPE
{
    AMS_LIST_TYPE_NONE          = 0,
    AMS_LIST_TYPE_FAVOURITE     = 1,
    AMS_LIST_TYPE_MAX           = 0xFF
}AMS_LIST_TYPE;

typedef enum _AMS_ACTION_ID
{
    AMS_ACTION_ID_NONE         = 0,
    AMS_ACTION_ID_ADDED        = 1,
    AMS_ACTION_ID_DELETED      = 2,
    AMS_ACTION_ID_SHOWED       = 3,
    AMS_ACTION_ID_HIDDEN       = 4,
    AMS_ACTION_ID_OPENED       = 5,
    AMS_ACTION_ID_CLOSED       = 6,
    AMS_ACTION_ID_CHANGED      = 7,
    AMS_ACTION_ID_LISTED       = 8,
    AMS_ACTION_ID_MAX          = 0xFF
}AMS_ACTION_ID;

typedef enum _AMS_LANGUAGE_SETTING_TYPE
{
    AMS_LANGUAGE_SETTING_NONE               = 0,
    AMS_LANGUAGE_SETTING_EPG                = 1,
    AMS_LANGUAGE_SETTING_AUDIO              = 2,
    AMS_LANGUAGE_SETTING_SUBTITLE           = 3,
    AMS_LANGUAGE_SETTING_AUDIO_OVERRIDE     = 4,
    AMS_LANGUAGE_SETTING_SUBTITLE_OVERRIDE  = 5,
    AMS_LANGUAGE_SETTING_MAX                = 0xFF
}AMS_LANGUAGE_SETTING_TYPE;

typedef enum _AMS_NOTIFICATION_SETTING_TYPE
{
    AMS_NOTIFICATION_SETTING_NONE                       = 0,
    AMS_NOTIFICATION_SETTING_BANNER_DURATION            = 1,
    AMS_NOTIFICATION_SETTING_REMINDER_AUTO_TUNE         = 2,
    AMS_NOTIFICATION_SETTING_REMINDER_NOTIFICATION_TIME = 3,
    AMS_NOTIFICATION_SETTING_MAX                        = 0xFF
}AMS_NOTIFICATION_SETTING_TYPE;

typedef enum _AMS_EVENT_BOOKING_TYPE
{
    AMS_EVENT_BOOKING_TYPE_RECORD   = 0,
    AMS_EVENT_BOOKING_TYPE_SERIES   = 1,
    AMS_EVENT_BOOKING_TYPE_LAST     = 0xFF
}AMS_EVENT_BOOKING_TYPE;

typedef union _AMS_SETTING_DATA
{
    UBYTE value;
    ISO639 lang;
}AMS_SETTING_DATA;

typedef enum _AMS_SOUND_SETTING_TYPE
{
    MUTE                    = 0,
    VOLUME                  = 1,
    AUDIO_DELAY             = 2,
    DEFAULT_VOLUME          = 3,
    AUDIO_MODE              = 4,
    PREF_AUDIO_FOR_SPDIF    = 5,
    PREF_AUDIO_FOR_HDMI     = 6,    
    SOUND_SETTING_NONE      = 0xFF
}AMS_SOUND_SETTING_TYPE;

typedef enum _AMS_PICTURE_SETTING
{
    TV_TYPE                 = 0,
    DISP_FORMAT             = 1,
    ASPECT_RATIO            = 2,
    PICTURE_SETTING_NONE    = 0xFF
}AMS_PICTURE_SETTING;

typedef enum
{
    AMS_VOD_DOWNLOAD_STATUS_STARTED,
    AMS_VOD_DOWNLOAD_STATUS_STOPPED,
    AMS_VOD_DOWNLOAD_STATUS_COMPLETED
}AMS_VOD_DOWNLOAD_STATUS;

typedef enum
{
    AMS_VOD_DOWNLOAD_COMPLETION_STATUS_INVALID,
    AMS_VOD_DOWNLOAD_COMPLETION_STATUS_SUCCESS,
    AMS_VOD_DOWNLOAD_COMPLETION_STATUS_FAILURE
}AMS_VOD_DOWNLOAD_COMPLETION_STATUS;

typedef enum
{
    AMS_VOD_DOWNLOAD_STOP_REASON_INVALID,
    AMS_VOD_DOWNLOAD_STOP_REASON_USER_STOPPED,
    AMS_VOD_DOWNLOAD_STOP_REASON_SYSTEM_STOPPED
}AMS_VOD_DOWNLOAD_STOP_REASON;

typedef struct _AMS_LOG_INFO
{
    UBYTE component_id;
    UBYTE data_type;
    UBYTE action_id;
}AMS_LOG_INFO;

typedef struct _AMS_EPG_DATA
{
    UBYTE length;
    UBYTE private_data[AMS_MAX_COMPONENT_PRIVATE_DATA_SIZE - 1];
}AMS_EPG_DATA;

typedef struct _AMS_FAV_LIST_DATA
{
    UBYTE user_id;
    USHORT ch_num;
}AMS_FAV_LIST_DATA;

typedef struct _AMS_LIST_DATA
{
    UBYTE type;
    union
    {
        AMS_FAV_LIST_DATA fav;
    }list_data;
}AMS_LIST_DATA;

typedef struct _AMS_SETTING_DATA_CHANGE
{
    UBYTE               setting_type;
    void*               extra_data;   /* If some extra data need to be logged along with old and new. 
                                         For Eg user Id in parental rating or user id in favourite.*/     
    AMS_SETTING_DATA    old_data;
    AMS_SETTING_DATA    new_data;
}AMS_SETTING_DATA_CHANGE;

typedef struct _AMS_BOOKING_DATA
{
    ULONG   prog_id;
    USHORT  channel_no;
    UBYTE   booking_type;
}AMS_BOOKING_DATA;

typedef struct _AMS_VOD_DATA
{
    ULONG xtv_program_id;           /* Xcatalog program ID */
    AMS_VOD_DOWNLOAD_STATUS download_status;                /* VOD download status */
    AMS_VOD_DOWNLOAD_COMPLETION_STATUS completion_status;   /* VOD download completion status */
    AMS_VOD_DOWNLOAD_STOP_REASON stop_reason;               /* VOD download stop reason */
}AMS_VOD_DATA;

typedef struct _AMS_DATA_BUCKET
{
    AMS_LOG_INFO ams_log_info;
    union
    {
        AMS_EPG_DATA            epg_data;
        AMS_SETTING_DATA_CHANGE setting_data_change;
        AMS_BOOKING_DATA        booking;
        AMS_LIST_DATA           list;
        AMS_VOD_DATA            vod_data;
    }data_set;
}AMS_DATA_BUCKET;


/******************************************************************************
 * Function Name : ENGAPIAMSDataMakePayloadAndLog
 * Description   : This function makes the payload and logs with AMS Engine.
 *
 * Parameters    : _in_ AMS_DATA_BUCKET*
 *                          This structure holds all the required data to
 *                          construct the payload.
 * Returns       : STATUS
 *                   OK - success, ERROR - otherwise
 *****************************************************************************/
STATUS ENGAPIAMSDataMakePayloadAndLog(_in_ AMS_DATA_BUCKET* ams_data);

/******************************************************************************
* Function Name : AMSDATA_MakePayloadAndLog
* Description   : This function pakes the payload and logs the payload with
*                 AMS Engine.
*
* Parameters    : _in_ AMS_DATA_BUCKET*
*                           This structure holds all the required data required
*                           construct the payload.
*
* Returns       : STATUS
*                   OK - success, ERROR - otherwise
******************************************************************************/
STATUS AMSDATA_MakePayloadAndLog(_in_ AMS_DATA_BUCKET* data);

/******************************************************************************
* Function Name : AMSDATA_Init
* Description   : Function does the initial logging required at the bootup.
*
* Parameters    : void
* Returns       : void
******************************************************************************/
void AMSDATA_Init(void);
#endif /* FEATURE_AMS */

