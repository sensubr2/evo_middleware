/*****************************************************************************
*  Copyright (c) 1995  : DMV - DigiMedia Vision
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in DigiMedia Vision Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  CORE 1.5
*  Task/Module Name    :  SERVICE MONITOR
*  File Name           :  svmnvram.h
*  Author              :  John Wood
*  Originated          :  02/12/96 13:24:34
*
*  Description         :  NVRAM access functions for Service Monitor
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.12  $$Author:   MARKARIK  $$Date:   Sep 10 2001 11:34:44  $
*
******************************************************************************/

#ifndef SVMNVRAM_HEADER
#define SVMNVRAM_HEADER

typedef struct
{
    /* Freeze Frame settings */
    VIDEO_STOP_MODES    mode;

    /* Composite Video Standard Settings */
    VIDEO_STANDARDS     comp625linestd;
    VIDEO_STANDARDS     comp525linestd;

    /* RF Channel Mode */
    CHANNEL_MODE    channelmode;

    /* Preferred Audio Language Settings */
    ISO639  preferredaudiolang1;
    ISO639  preferredaudiolang2;
    ISO639  preferredaudiolang3;

    /* Preferred Subtitle Language Settings */
    ISO639  preferredsubtitlelang1;
    ISO639  preferredsubtitlelang2;
    ISO639  preferredsubtitlelang3;

    /* Line Standard Mask */
    UBYTE   allowedlinestd;

    /* RF Channel Number */
    UBYTE   channelnumber;

    /* STB Default Volume Settings */
    BYTE    volumelevelleft;
    BYTE    volumelevelright;   
}CORE_AREA_NVRAM_PARAMS;

STATUS GetNvFavServiceRef (UBYTE fav, SERVICE_REF *service_ref);
STATUS UpdateNvFavServiceRef (UBYTE fav, SERVICE_REF *service_ref);
STATUS GetNvFavDeliveryDesc (UBYTE fav, DELIVERY_DESC *delivery);   /* favourite 0 */
STATUS UpdateNvFavDeliveryDesc (UBYTE fav, DELIVERY_DESC *delivery);
STATUS GetNvFavPrivateData (UBYTE fav, void *private_data);
STATUS UpdateNvFavPrivateData (UBYTE fav, void *private_data);

STATUS GetNVSubtitlesState(BOOLEAN *subtitles_on);
STATUS SetNVSubtitlesState(BOOLEAN subtitles_on);

STATUS UpdateAudioPref(LANG_PREF preference,ISO639 *lang);
STATUS UpdateSubtitlesPref(LANG_PREF preference,ISO639 *lang);

STATUS GetNvAudioPref(LANG_PREF preference,ISO639 *lang);
STATUS GetAudioPref(LANG_PREF preference, ISO639 *lang);
STATUS GetNvSubtitlesPref(LANG_PREF preference,ISO639 *lang);
STATUS GetSubtitlesPref(LANG_PREF preference,ISO639 *lang);

STATUS GetNvAllowedLineStandards(UBYTE *mask);
STATUS GetAllowedLineStandards(UBYTE *mask);
STATUS UpdateAllowedLineStandards(UBYTE *mask);

STATUS SetDefaultFreezeFrameMode( VIDEO_STOP_MODES mode);
STATUS GetNvFreezeFrameMode( VIDEO_STOP_MODES *mode);
STATUS GetFreezeFrameMode(VIDEO_STOP_MODES *mode);

STATUS SetNvDisplayType( TV_ASPECT_RATIOS display_type);
STATUS GetNvDisplayType( TV_ASPECT_RATIOS *display_type);

STATUS GetNv525LineCompStd( VIDEO_STANDARDS *std );
STATUS Get525LineCompStd( VIDEO_STANDARDS *std );
STATUS Set525LineCompStd( VIDEO_STANDARDS std );
STATUS Update525LineCompStd( VIDEO_STANDARDS std );
STATUS GetNv625LineCompStd( VIDEO_STANDARDS *std );
STATUS Get625LineCompStd( VIDEO_STANDARDS *std );
STATUS Set625LineCompStd( VIDEO_STANDARDS std );
STATUS Update625LineCompStd( VIDEO_STANDARDS std );

STATUS SetNvChannelFrequency( ULONG vision_carrier );

STATUS SetNvScartVideoFormat (SCART_VIDEO_FORMATS vcr_video_format, SCART_VIDEO_FORMATS tv_video_format);
STATUS GetNvScartVideoFormat (SCART_VIDEO_FORMATS *vcr_video_format, SCART_VIDEO_FORMATS *tv_video_format);

STATUS GetNvConfigLNB( LNB_CONFIG *config);
STATUS SetNvConfigLNB( LNB_CONFIG config );

STATUS GetNvChannelNumber (UBYTE *channel);
STATUS GetChannelNumber   (UBYTE *channel);
STATUS SetChannelNumber   (UBYTE channel);
STATUS GetNvChannelMode   (CHANNEL_MODE *channel_mode);
STATUS GetChannelMode     (CHANNEL_MODE *channel_mode);
STATUS SetChannelMode     (CHANNEL_MODE channel_mode);

STATUS SetDefaultVolume   (BYTE left_level,BYTE right_level);
STATUS GetNvDefaultVolume (BYTE *left_level,BYTE *right_level);
STATUS GetDefaultVolume   (BYTE *left_level,BYTE *right_level);

STATUS GetNvAntiTapingParams(ANTI_TAPING_PARAMS *macrovision_version);

void InitializeCoreNvramCache(void);

#endif


