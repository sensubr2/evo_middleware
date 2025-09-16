/*****************************************************************************
*  Copyright (c) 2003  : NDS
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :
*  Task/Module Name    :  Core AMS support
*  File Name           :  amsdefs.h
*  Author              :  N Azani (IL) (checked in by R Barnes)
*  Originated          :  19/05/03
*
*  Description         :  AMS API datatypes.....
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.2  $$Author:   rameshbabup  $$Date:   Feb 26 2007 19:35:14  $
*
******************************************************************************/

#ifndef AMS_AMSDEFS_H
#define AMS_AMSDEFS_H


/*Changins the XCHAR type because of problems dealings with strings with the current definition*/



/*========================  Error code  =======================*/
/*AMS_ERRORS*/
typedef enum AMS_AMS_STATUS
{
    AMS_SUCCEEDED,                     /*0    No error.*/
    AMS_ERROR_FAILURE,                 /*1    Indicates a general fail*/
    AMS_ERROR_WRONG_PARAM,            /*2    There is a parameter error.*/
    AMS_ERROR_QUEUE_FULL,             /*3    The event queue is full, the event will not be logged.*/
    AMS_ERROR_BUSY,                 /*4    If AMS can't process the operation due to other operational processing.*/
    AMS_ERROR_NOT_INITIALIZED,        /*5    task didn't started yet*/
    AMS_ERROR_CARD_IS_NOT_PAIRED    /*6 the card id in not paired*/
}AMS_STATUS;





/*========================  Common definitions  =======================*/
 typedef AMS_STATUS(*AMS_TimerAwake_F)(void*);
typedef XUCHAR EventType ;
typedef int FileHandle;





/*========================   AMS_Event function  =======================*/
/* Component name */
typedef enum AMS_Component
{
    EPG,                        /*epg.*/
    MIDDLEWARE,                    /*midleware, openTV, NDS core…*/
    VERIFIER,                    /*verifier*/
    SSF                            /*store and forward component*/
}Component;

/* Event mode */
typedef enum AMS_EventMode
{
    LIVE_MODE,                        /*Live view .*/
    EPG_MODE,                        /*EPG.*/
    INTERACTIVE_MODE,                /*Interactive.*/
    PVR_MODE,                        /*Basic playback events.*/
    /*Add new classes*/
    STB_MODE=20,                    /*data on the operational mode of the STB ( stand by on/off volume) .*/
    MISC_MODE,                    /*extra data on actions performed in the STB that are not in other events.*/
    EMM_MODE                        /*EMM data */
}EventMode;


/*==================   Event information   =====================*/

/********Live mode structures******/

/* Service format (channel location identification in the stream) */
typedef struct AMS_ServiceLocation
{
    XUSHORT network_id;
    XUSHORT transport_id;
    XUSHORT service_id;
}ServiceLocation_T;


/* Channel location */
typedef struct AMS_ChannelLocation
{
    ServiceLocation_T     service_location;
    XUSHORT                channel_id;
}ChannelLocation_T;


/* Location mode */
typedef enum AMS_LocationFormat
{
    CHANNEL_ID,            /*When using the channel_ID parameter*/
    SERVICE_LOCATION,    /*When using the service_location structure*/
    BOTH                /*using the two format*/
}LocationFormat;


/*Main structure*/
typedef struct AMS_LiveView
{
    ChannelLocation_T    channel_location;
    LocationFormat        location_format;
}LiveView_T;






/********STB mode structures******/
/*Stand by mode*/
typedef enum AMS_StandBy
{
    STAND_BY_ON,            /*STB got into stand by.*/
    STAND_BY_OFF            /*STB get out from stand by*/
}StandBy;


/*STB data*/
typedef union AMS_STBData
{
    StandBy    stand_by;
    /*Next TBD*/
}STBData_U;


/*STB mode*/
typedef enum AMS_STBLogMode
{
    STB_STAND_BY,
    STB_MUTE,
    STB_VOLUME
}STBLogMode;


/*Main structure*/
typedef struct AMS_STB
{
    STBData_U    stb_data;
    STBLogMode stb_mode;
}STB_T;






/********EMM mode structures******/
/*Main structure*/
typedef struct AMS_EMM
{
    XUSHORT    message_length;
    void*        msg;
}EMM_T;






/********EMM mode structures******/
/*Misc mode*/
typedef enum AMS_MiscMode
{
    MISC_TERMINATION
    /*Can be added if necessary*/
}MiscMode;


/*Main structure*/
typedef struct AMS_Misc
{
    MiscMode misc_mode;
    /*Can be added if necessary*/
}Misc_T;


/********PVR mode structures******/

typedef enum AMS_PVREvent
{
    PLAYBACK_START,
    PLAYBACK_STOP
}PVREvent;

typedef struct AMS_PVR
{
    PVREvent event;
}PVR_T;


/*----------------------     TBD   ------------------------------------*/

typedef struct AMS_EPG
{
/*    TBD.*/int TBD;
}EPG_T;


typedef struct AMS_Interactive
{
/*    TBD.*/int TBD;
}Interactive_T;


/*========================   File system mode function  =======================*/


typedef enum AMS_SeekOrigin
{
    AMS_FILE_SET,     /*From the beginning of the file*/
    AMS_FILE_CUR,    /*From the current position*/
    AMS_FILE_END    /*From the end of the file*/
}SeekOrigin;


typedef enum AMS_FileOpenMode
{
    LOOP           =1,    /*-  cyclic file.*/
    APPEND        =2,    /*- append the file from the end.*/
    WR_ONLY        =4,    /*- open file for read only.*/
    RD_ONLY        =8,/*- open file for write only.*/
    RDWR        =16,/*- open file for read and write.*/
    DATA_SAFE    =32,/*- data safe mode (protect from shutdown).*/
    CREATE        =64 /*- create new file.*/
}FileOpenMode;




#endif /*AMS_AMSDEFS_H*/

