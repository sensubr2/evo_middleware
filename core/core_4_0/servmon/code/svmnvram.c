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
*  File Name           :  svmnvram.c
*  Author              :  John Wood
*  Originated          :  02/12/96 13:26:05
*
*  Description         :  NVRAM functions for Service Monitor
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.28  $$Author:   dharmendrap  $$Date:   Jul 04 2007 14:54:54  $
*
******************************************************************************/

/* ANSI includes */
#include <string.h> /*for memcpy*/
#ifdef ENABLE_MHC_SUPPORT
#include "stdint.h"
#include "stdbool.h"
#endif

/* General includes */
#include "type.h"
#include "xtvtypes.h"
#include "ucos.h"

/* HDI includes */
#include "hditype.h"
#include "hdinvram.h"
#include "hdiscart.h"
#include "hdivideo.h"

/* API includes */
#include "apitype.h"
#include "apisvm.h"
#ifdef NVRAM_MANAGER_SUPPORTED
#include "apinvram.h"
#endif
#ifdef ENABLE_MHC_SUPPORT
#include "apimhc.h"
#endif

/* Intermodule includes */
#ifdef EXTENDED_NVRAM_SUPPORTED
#include "core_env.h"
#else
#include "core_nv.h"
#endif /* EXTENDED_NVRAM_SUPPORTED */

#include "nvmcore.h"
#include "dldevent.h"
#include "coretask.h"
#include "svmevent.h"

/* Intramodule includes */
#include "svmnvram.h"

CORE_AREA_NVRAM_PARAMS core_nvram_params;


/*******************************************************************************
 *
 *  Function Name : InitializeCoreNvramCache
 *  Description   : Initialize the cache for core nvram settings to be cached
 *
 *  Parameters    : NONE
 *  Changes       : NON
 *  Returns       : NONE
 *
 ******************************************************************************/

void InitializeCoreNvramCache(void)
{
    memset( &core_nvram_params, 0xFF, sizeof(core_nvram_params));
}

/*******************************************************************************
 *
 *  Function Name : GetNvFavServiceRef
 *  Description   : Reads the service reference for a favourite channel from NVRAM
 *
 *  Parameters    : fav, service_ref
 *  Changes       : service_ref
 *  Returns       : NONE
 *
 ******************************************************************************/

STATUS GetNvFavServiceRef(UBYTE fav, SERVICE_REF *service_ref)
{
    return (FavChReadNvram(fav, sizeof (DELIVERY_DESC), sizeof (SERVICE_REF), service_ref));
}

/*******************************************************************************
 *
 *  Function Name : UpdateNvFavServiceRef
 *  Description   : writes the service reference for a favourite channel to NVRAM
 *
 *  Parameters    : fav, service_ref
 *  Changes       : service_ref
 *  Returns       : NONE
 *
 ******************************************************************************/

STATUS UpdateNvFavServiceRef(UBYTE fav, SERVICE_REF *service_ref)
{
    return (FavChWriteNvram(fav, sizeof (DELIVERY_DESC), sizeof( SERVICE_REF), service_ref));
}

/***************************************************************************
 Name:          *
 Function:      *
 Parameters:    *
 Changes:       *
 Returns:       *
 ***************************************************************************/

STATUS GetNvFavDeliveryDesc(UBYTE fav, DELIVERY_DESC *delivery)
{
    return (FavChReadNvram(fav, 0, sizeof (DELIVERY_DESC), delivery));
}

/***************************************************************************
 Name:          *
 Function:      *
 Parameters:    *
 Changes:       *
 Returns:       *
 ***************************************************************************/

STATUS UpdateNvFavDeliveryDesc(UBYTE fav, DELIVERY_DESC *delivery)
{
    return (FavChWriteNvram( fav, 0, sizeof( DELIVERY_DESC), delivery));
}

/*******************************************************************************
 *
 *  Function Name : GetNvFavPrivateData
 *  Description   : reads favourite channel information from NVRAM
 *
 *  Parameters    : IN: fav_ch, private_data
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/

STATUS GetNvFavPrivateData(UBYTE fav_ch, void *private_data)
{
    return (FavChReadPrivate(fav_ch, 0, FavChGetPrivateLength(), private_data));
}

/*******************************************************************************
 *
 *  Function Name : UpdateNvFavPrivateData
 *  Description   : writes favourite channel information to NVRAM
 *
 *  Parameters    : IN: fav_ch, private_data
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/

STATUS UpdateNvFavPrivateData(UBYTE fav_ch, void *private_data)
{
    return (FavChWritePrivate(fav_ch, 0, FavChGetPrivateLength(), private_data));
}

/*******************************************************************************
 *
 *  Function Name :  UpdateAudioPref
 *  Description   :  Update the preferred audio language in cache
 *  Parameters    :  IN: lang
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/

STATUS UpdateAudioPref(LANG_PREF preference,ISO639 *lang)
{
    STATUS retstat = OK;

    switch  (preference)
    {
        case    PREF1_LANG:
                        memcpy(&core_nvram_params.preferredaudiolang1, lang, sizeof(ISO639));
                    break;

        case    PREF2_LANG:
                        memcpy(&core_nvram_params.preferredaudiolang2, lang, sizeof(ISO639));
                    break;

        case    PREF3_LANG:
                        memcpy(&core_nvram_params.preferredaudiolang3, lang, sizeof(ISO639));
                    break;

        case    OVERRIDE_LANG:
        case    DEFAULT_LANG:
        default:
                retstat = NOT_OK;
                break;
    }

    return(retstat);
}

/*******************************************************************************
 *
 *  Function Name :  UpdateSubtitlesPref
 *  Description   :  Update the preferred subtitle language in cache
 *  Parameters    :  IN: lang
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/

STATUS UpdateSubtitlesPref(LANG_PREF preference,ISO639 *lang)
{
    STATUS retstat = OK;

    switch  (preference)
    {
        case    PREF1_LANG:
                        memcpy(&core_nvram_params.preferredsubtitlelang1, lang, sizeof(ISO639));
                    break;
        case    PREF2_LANG:
                        memcpy(&core_nvram_params.preferredsubtitlelang2, lang, sizeof(ISO639));
                    break;

        case    PREF3_LANG:
                        memcpy(&core_nvram_params.preferredsubtitlelang3, lang, sizeof(ISO639));
                    break;

        case    OVERRIDE_LANG:
        case    DEFAULT_LANG:
        default:
                retstat = NOT_OK;
                break;
    }

    return(retstat);
}

/*******************************************************************************
 *
 *  Function Name : GetNvAudioPref
 *  Description   : Read the preferred audio language from CORE NVRAM
 *  Parameters    : OUT: lang
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/

STATUS GetNvAudioPref(LANG_PREF preference, ISO639 *lang)
{
    STATUS  retstat = OK;

    switch  (preference)
    {
        case    PREF1_LANG:
                    retstat = NVM_ReadDataFromCoreArea(NVM_AUDIO1, NVM_LEN_AUDIO1,(UBYTE *)lang);
                    break;

        case    PREF2_LANG:
                    retstat = NVM_ReadDataFromCoreArea(NVM_AUDIO2, NVM_LEN_AUDIO2,(UBYTE *)lang);
                    break;

        case    PREF3_LANG:
                    retstat = NVM_ReadDataFromCoreArea(NVM_AUDIO3, NVM_LEN_AUDIO3,(UBYTE *)lang);
                    break;

        case    OVERRIDE_LANG:
        case    DEFAULT_LANG:
        default:
                    retstat = NOT_OK;
                break;
    }
    return(retstat);
}

/*******************************************************************************
 *
 *  Function Name : GetAudioPref
 *  Description   : Read the cached (from ENGINE NVRAM) preferred audio language
 *  Parameters    : OUT: lang
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/

STATUS GetAudioPref(LANG_PREF preference, ISO639 *lang)
{
    STATUS  retstat = OK;

    switch  (preference)
    {
        case    PREF1_LANG:
                    memcpy(lang, &core_nvram_params.preferredaudiolang1, sizeof(ISO639));
                    break;

        case    PREF2_LANG:
                    memcpy(lang, &core_nvram_params.preferredaudiolang2, sizeof(ISO639));
                    break;

        case    PREF3_LANG:
                    memcpy(lang, &core_nvram_params.preferredaudiolang3, sizeof(ISO639));
                    break;

        case    OVERRIDE_LANG:
        case    DEFAULT_LANG:
        default:
                    retstat = NOT_OK;
                break;
    }

    return(retstat);
}

/*******************************************************************************
 *
 *  Function Name : GetNvSubtitlesPref
 *  Description   : Read the preferred subtitle language from CORE NVRAM
 *  Parameters    : OUT: lang
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/

STATUS GetNvSubtitlesPref(LANG_PREF preference,ISO639 *lang)
{
    STATUS  retstat = OK;

    switch  (preference)
    {
        case    PREF1_LANG:
                    retstat = NVM_ReadDataFromCoreArea(NVM_SUBTITLE_LANG1, NVM_LEN_SUBTITLE_LANG1,(UBYTE *)lang);
                    break;
        case    PREF2_LANG:
                    retstat = NVM_ReadDataFromCoreArea(NVM_SUBTITLE_LANG2, NVM_LEN_SUBTITLE_LANG2,(UBYTE *)lang);
                    break;

        case    PREF3_LANG:
                    retstat = NVM_ReadDataFromCoreArea(NVM_SUBTITLE_LANG3, NVM_LEN_SUBTITLE_LANG3,(UBYTE *)lang);
                    break;

        case    OVERRIDE_LANG:
        case    DEFAULT_LANG:
        default:
                retstat = NOT_OK;
                break;
    }
    return(retstat);
}

/*******************************************************************************
 *
 *  Function Name : GetSubtitlesPref
 *  Description   : Read the cached (from ENGINE NVRAM) preferred subtitle language
 *  Parameters    : OUT: lang
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/

STATUS GetSubtitlesPref(LANG_PREF preference,ISO639 *lang)
{
    STATUS  retstat = OK;

    switch  (preference)
    {
        case    PREF1_LANG:
                    memcpy(lang, &core_nvram_params.preferredsubtitlelang1, sizeof(ISO639));
                    break;

        case    PREF2_LANG:
                    memcpy(lang, &core_nvram_params.preferredsubtitlelang2, sizeof(ISO639));
                    break;

        case    PREF3_LANG:
                    memcpy(lang, &core_nvram_params.preferredsubtitlelang3, sizeof(ISO639));
                    break;

        case    OVERRIDE_LANG:
        case    DEFAULT_LANG:
        default:
                retstat = NOT_OK;
                break;
    }

    return(retstat);
}

/*******************************************************************************
 *
 *  Function Name : GetNVSubtitlesState
 *  Description   : Gets the status of the subtitles from NVRAM
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : subtitles_status
 *
 ******************************************************************************/

STATUS GetNVSubtitlesState(BOOLEAN *subtitles_status)
{
    UBYTE value;
    STATUS status;

    status = NVM_ReadDataFromCoreArea(NVM_SUBTITLE_STATUS, NVM_LEN_SUBTITLE_STATUS, &value);
    *subtitles_status = (value) ? TRUE: FALSE;
    return(status);
}


/*******************************************************************************
 *
 *  Function Name : SetNVSubtitlesState
 *  Description   : Sets the subtitles status in NVRAM
 *
 *  Parameters    :  IN: subtitles_on
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/

STATUS SetNVSubtitlesState(BOOLEAN subtitles_on)
{
    UBYTE value;

    value = ( subtitles_on ) ? 1 :0;
    return(NVM_WriteDataToCoreArea(NVM_SUBTITLE_STATUS, NVM_LEN_SUBTITLE_STATUS,&value));
}


/*******************************************************************************
 *
 *  Function Name : SetDefaultFreezeFrameMode
 *  Description   : Update the video freeze mode in cache
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/

STATUS SetDefaultFreezeFrameMode(VIDEO_STOP_MODES mode)
{
    core_nvram_params.mode = mode;
    return (OK);
}


/*******************************************************************************
 *
 *  Function Name : GetNvFreezeFrameMode
 *  Description   : Read the line standard bitmask from CORE NVRAM
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/

STATUS GetNvFreezeFrameMode(VIDEO_STOP_MODES *mode)
{
    UBYTE value;
    STATUS status;

    status = NVM_ReadDataFromCoreArea(NVM_OP_VIDEO_LOSS, NVM_LEN_OP_VIDEO_LOSS, &value);
    *mode =(VIDEO_STOP_MODES) value;
    return (status);
}

/*******************************************************************************
 *
 *  Function Name : GetFreezeFrameMode
 *  Description   : Read the cached (from ENGINE NVRAM) line standard bitmask
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/

STATUS GetFreezeFrameMode(VIDEO_STOP_MODES *mode)
{
    *mode = core_nvram_params.mode;
    return (OK);
}


/******************************************************************************
*******************************************************************************
*                                                                             *
* T V    T Y P E   A N D   C O M P O S I T E    V I D E O   O U T P U T       *
*                                                                             *
******************************************************************************/


/*******************************************************************************
 *
 *  Function Name : SetNvDisplayType
 *  Description   : Called from APISetDisplayType
 *
 *  Parameters    : vmonitor display_type
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/


STATUS SetNvDisplayType( TV_ASPECT_RATIOS display_type )
{
    UBYTE value;

    value = (UBYTE)display_type;
    return(NVM_WriteDataToCoreArea(NVM_MONITOR_TYPE, NVM_LEN_MONITOR_TYPE, &value));
}



/*******************************************************************************
 *
 *  Function Name : GetNvDisplayType
 *  Description   : Called from APIGetDisplayType
 *
 *  Parameters    : TV_ASPECT_RATIOS display_type
                    typedef enum {TV_4_3  = 0,
                                  TV_16_9 = 1
                                 } TV_ASPECT_RATIOS;
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/

STATUS GetNvDisplayType(TV_ASPECT_RATIOS *display_type )
{
    UBYTE value;
    STATUS status;

    status = NVM_ReadDataFromCoreArea(NVM_MONITOR_TYPE, NVM_LEN_MONITOR_TYPE, &value);
    *display_type =(TV_ASPECT_RATIOS)value;
    return( status );
}


/*******************************************************************************
 *
 *  Function Name : GetNv525LineCompStd
 *  Description   : Read the 525 video standard from CORE NVRAM
 *
 *  Parameters    : COMP_525_STD *std
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/

STATUS GetNv525LineCompStd( VIDEO_STANDARDS *std )
{
    UBYTE value;
    STATUS status;

    status = NVM_ReadDataFromCoreArea( NVM_525_COMP_VIDEO, NVM_LEN_525_COMP_VIDEO, &value);
    *std = (VIDEO_STANDARDS) value;
    return( status );
}

/*******************************************************************************
 *
 *  Function Name : Get525LineCompStd
 *  Description   : Read the cached (from ENGINE NVRAM) 525 video standard
 *
 *  Parameters    : COMP_525_STD *std
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/

STATUS Get525LineCompStd( VIDEO_STANDARDS *std )
{
    *std = core_nvram_params.comp525linestd;
    return (OK);
}

/*******************************************************************************
 *
 *  Function Name : Set525LineCompStd
 *  Description   : Update the 525 video standard in cache & FDCA
 *
 *  Parameters    : COMP_525_STD std
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/

STATUS Set525LineCompStd( VIDEO_STANDARDS std )
{
    UBYTE value;
    DLD_PL_NEW_COMP_STD dld_new_composite_std;

    value = (UBYTE) std;

    /*If this is a FDLD box*/
    if(ForegroundDownloadMode() == TRUE)
    {
        /* Set payload*/
        dld_new_composite_std.composite_standard = value;

        /* Notify FDLD support task that video std config changed */
        OSQEasyPost((void *)&dld_new_composite_std, sizeof(DLD_PL_NEW_COMP_STD),
                    DLD_EV_QUEUE, SVM_TASK, DLD_TASK, DLD_EV_NEW_525_COMP_STD);
    }

    core_nvram_params.comp525linestd = std;

    return(OK);
}


/*******************************************************************************
 *
 *  Function Name : Update525LineCompStd
 *  Description   : Update the 525 video standard in cache
 *
 *  Parameters    : COMP_525_STD std
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/

STATUS Update525LineCompStd( VIDEO_STANDARDS std )
{
    core_nvram_params.comp525linestd = std;
    return(OK);
}


/*******************************************************************************
 *
 *  Function Name : GetNv625LineCompStd
 *  Description   : Read the 625 video standard from CORE NVRAM
 *
 *  Parameters    : COMP_625_STD *std
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/

STATUS GetNv625LineCompStd( VIDEO_STANDARDS *std )
{
    UBYTE value;
    STATUS status;

    status = NVM_ReadDataFromCoreArea(NVM_625_COMP_VIDEO, NVM_LEN_625_COMP_VIDEO,&value);
    *std =(VIDEO_STANDARDS) value;

    return( status );
}

/*******************************************************************************
 *
 *  Function Name : Get625LineCompStd
 *  Description   : Read the cached (from ENGINE NVRAM) 625 video standard
 *
 *  Parameters    : COMP_625_STD *std
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/

STATUS Get625LineCompStd( VIDEO_STANDARDS *std )
{
    *std = core_nvram_params.comp625linestd;
    return (OK);
}

/*******************************************************************************
 *
 *  Function Name : Set625LineCompStd
 *  Description   : Update the 625 video standard in cache & FDCA
 *
 *  Parameters    : COMP_625_STD std
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/

STATUS Set625LineCompStd( VIDEO_STANDARDS std )
{
    UBYTE value;
    DLD_PL_NEW_COMP_STD dld_new_composite_std;

    value = (UBYTE) std;

    /*If this is a FDLD box*/
    if(ForegroundDownloadMode() == TRUE)
    {
        /* Set payload*/
        dld_new_composite_std.composite_standard = value;

        /* Notify FDLD support task that video std config changed */
        OSQEasyPost((void *)&dld_new_composite_std, sizeof(DLD_PL_NEW_COMP_STD),
                    DLD_EV_QUEUE, SVM_TASK, DLD_TASK, DLD_EV_NEW_625_COMP_STD);
    }

    core_nvram_params.comp625linestd = std;

    return(OK);
}


/*******************************************************************************
 *
 *  Function Name : Update625LineCompStd
 *  Description   : Update the 625 video standard in cache
 *
 *  Parameters    : COMP_625_STD std
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/

STATUS Update625LineCompStd( VIDEO_STANDARDS std )
{
    core_nvram_params.comp625linestd = std;
    return(OK);
}


/*******************************************************************************
 *
 *  Function Name : SetNvScartVideoFormat
 *  Description   :
 *
 *  Parameters    : SCART_VIDEO_FORMATS vcr_video_format, SCART_VIDEO_FORMATS tv_video_format
 *  Changes       :
 *  Returns       : Status of nvram write
 *
 ******************************************************************************/

STATUS SetNvScartVideoFormat (SCART_VIDEO_FORMATS vcr_video_format, SCART_VIDEO_FORMATS tv_video_format)
{
    UBYTE value;
    STATUS status;

    /* put the tv format in lower half */
    value = (UBYTE)(tv_video_format & (SCART_VIDEO_FORMATS)0x0f);
    /* and the vcr in the top half */
    value += (UBYTE)((vcr_video_format & (SCART_VIDEO_FORMATS)0x0f) * 16);
    /* write it */
    status = NVM_WriteDataToCoreArea(NVM_SCART_VIDEO_FORMAT, NVM_LEN_SCART_VIDEO_FORMAT, &value);

    return (status);
}


/*******************************************************************************
 *
 *  Function Name : GetNvScartVideoFormat
 *  Description   :
 *
 *  Parameters    : *vcr_video_format Pointer to the VCR scart format
 *                  *tv_video_format  Pointer to the TV scart format
 *  Changes       :
 *  Returns       : Status of nvram read
 *
 ******************************************************************************/

STATUS GetNvScartVideoFormat (SCART_VIDEO_FORMATS *vcr_video_format, SCART_VIDEO_FORMATS *tv_video_format)
{
    UBYTE value;
    STATUS status;

    /* read it */
    status = NVM_ReadDataFromCoreArea(NVM_SCART_VIDEO_FORMAT, NVM_LEN_SCART_VIDEO_FORMAT, &value);

    if (status == OK)
    {
        /* and get the tv format from the bottom */
        *tv_video_format  = (SCART_VIDEO_FORMATS)(value & 0x0f);
        /* get the vcr format from the top */
        *vcr_video_format = (SCART_VIDEO_FORMATS)((value & 0xf0) / 16);
    }

    return (status);
}


/******************************************************************************
*******************************************************************************
*                                                                             *
* L N B   C O N F I G U R A T I O N                                           *
*                                                                             *
******************************************************************************/


/*******************************************************************************
 *
 *  Function Name : SetNvConfigLNB
 *  Description   : Stores the LNB_CONFIG in Nvram
 *
 *  Parameters    : LNB_CONFIG config
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/

STATUS SetNvConfigLNB( LNB_CONFIG config )
{
    UBYTE value;
    STATUS status;
    DLD_PL_NEW_LNB_CONFIG dld_new_lnb_config;

    /*If this is a FDLD box*/
    if(ForegroundDownloadMode() == TRUE)
    {
        /* Set payload*/
        memcpy((char*)&dld_new_lnb_config.lnb, (char*)&config, sizeof(LNB_CONFIG));

        /* Notify FDLD support task that lnb config changed */
        OSQEasyPost((void *)&dld_new_lnb_config, sizeof(DLD_PL_NEW_LNB_CONFIG),
                    DLD_EV_QUEUE, SVM_TASK, DLD_TASK, DLD_EV_NEW_LNB_CONFIG);
    }

    /* write lo1 to NVRam */
    status = NVM_WriteDataToCoreArea(NVM_LNB_LO, NVM_LEN_LNB_LO,(UBYTE *)&config.lo1);

    if ( status == OK)
    {
        /* write lo2 to NVRam */
        status = NVM_WriteDataToCoreArea(NVM_LNB_LO2, NVM_LEN_LNB_LO2, (UBYTE *)&config.lo2);

        if (status == OK)
        {
            /* write sw_point to NVRam */
            status = NVM_WriteDataToCoreArea(NVM_LNB_SWITCH_POINT, NVM_LEN_LNB_SWITCH_POINT,
                                   (UBYTE *)&config.sw_point);

            if (status == OK)
            {
                /* write invert to NVRam */
                value = (config.invert ) ? 1 : 0;
                status = NVM_WriteDataToCoreArea(NVM_LNB_SPECTRUM_INVERT, NVM_LEN_LNB_SPECTRUM_INVERT,
                                       &value);
                if (status == OK)
                {
                    /* write polarisation_mode to NVRam */
                    value =  (UBYTE )config.polarisation_mode;
                    status = NVM_WriteDataToCoreArea( NVM_LNB_POL_MODE,NVM_LEN_LNB_POL_MODE, &value);
                }
            }
        }
    }

    return(status);
}


/***
****************************************************************************
 *

 *  Description   : Retrieves the LNB_CONFIG in Nvram
 *
 *  Parameters    : LNB_CONFIG config
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/

STATUS GetNvConfigLNB( LNB_CONFIG *config )
{
    LNB_CONFIG config_data;
    STATUS status = OK;
    UBYTE value;

    /* read lo1 from NVRam */
    status = NVM_ReadDataFromCoreArea(NVM_LNB_LO, NVM_LEN_LNB_LO,(UBYTE *)&config_data.lo1);
    if (status == OK)
    {
        /* read lo2 from NVRam */
        status = NVM_ReadDataFromCoreArea(NVM_LNB_LO2, NVM_LEN_LNB_LO2,(UBYTE *) &config_data.lo2);
        if (status == OK)
        {
            /* read sw_point from NVRam */
            status = NVM_ReadDataFromCoreArea(NVM_LNB_SWITCH_POINT, NVM_LEN_LNB_SWITCH_POINT,
                                  (UBYTE *)&config_data.sw_point);
            if (status == OK)
            {
                /* read invert from NVRam */
                status = NVM_ReadDataFromCoreArea(NVM_LNB_SPECTRUM_INVERT, NVM_LEN_LNB_SPECTRUM_INVERT,
                                      &value);

                config_data.invert = (value) ? TRUE :FALSE;
                if (status == OK)
                {
                    /* read polarisation_mode from NVRam */
                    status = NVM_ReadDataFromCoreArea(NVM_LNB_POL_MODE, NVM_LEN_LNB_POL_MODE, &value);
                    config_data.polarisation_mode = (POLARISATION_MODES)value;
                }
            }
        }
    }

    /* copy local config data into return structure */
    if (status == OK)
    {
        config->lo1 = config_data.lo1;
        config->lo2 = config_data.lo2;
        config->sw_point = config_data.sw_point;
        config->invert = config_data.invert;
        config->polarisation_mode = config_data.polarisation_mode;
    }

    return(status);
}


/*******************************************************************************
 *
 *  Function Name : GetNvChannelNumber
 *  Description   : Read the channel Number from CORE NVRAM
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/

STATUS GetNvChannelNumber (UBYTE *channel)
{
    return(NVM_ReadDataFromCoreArea(NVM_UHF_CH, NVM_LEN_UHF_CH, channel)); /* read from NVM */
}


/*******************************************************************************
 *
 *  Function Name : GetChannelNumber
 *  Description   : Read the cached (from ENGINE NVRAM)Channel Number
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/

STATUS GetChannelNumber (UBYTE *channel)
{
    *channel  = core_nvram_params.channelnumber;
    return(OK);
}


/*******************************************************************************
 *
 *  Function Name : SetChannelNumber
 *  Description   : Update the channel number in cache
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/

STATUS SetChannelNumber (UBYTE channel)
{
    DLD_PL_NEW_CHANNEL_NUMBER dld_new_channel_number;

    /*If this is a FDLD box*/
    if(ForegroundDownloadMode() == TRUE)
    {
        /* Set payload*/
        dld_new_channel_number.channel_number = channel;

        /* Notify FDLD support task that channel no changed */
        OSQEasyPost((void *)&dld_new_channel_number, sizeof(DLD_PL_NEW_CHANNEL_NUMBER),
                    DLD_EV_QUEUE, SVM_TASK, DLD_TASK, DLD_EV_NEW_CHANNEL_NUMBER);
    }

    core_nvram_params.channelnumber = channel;

    return(OK);
}


/*******************************************************************************
 *
 *  Function Name : GetNvChannelMode
 *  Description   : Read the line standard bitmask from CORE NVRAM
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/

STATUS GetNvChannelMode (CHANNEL_MODE *channel_mode)
{
    UBYTE value;
    STATUS status;

    status = NVM_ReadDataFromCoreArea(NVM_VHF_UHF_TYPE, NVM_LEN_VHF_UHF_TYPE,&value); /*read from NVM*/
    *channel_mode = (CHANNEL_MODE)value;
    return( status );
}


/*******************************************************************************
 *
 *  Function Name : GetChannelMode
 *  Description   : Read the cached (from ENGINE NVRAM) line standard bitmask
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/

STATUS GetChannelMode (CHANNEL_MODE *channel_mode)
{
    *channel_mode  = core_nvram_params.channelmode;
    return(OK);
}


/*******************************************************************************
 *
 *  Function Name : SetChannelMode
 *  Description   : Update the channel mode in cache
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/

STATUS SetChannelMode (CHANNEL_MODE channel_mode)
{
    UBYTE value;
    DLD_PL_NEW_CHANNEL_MODE dld_new_channel_mode;

    value = (UBYTE)channel_mode;

    /*If this is a FDLD box*/
    if(ForegroundDownloadMode() == TRUE)
    {
        /* Set payload*/
        dld_new_channel_mode.channel_mode = value;

        /* Notify FDLD support task that channel mode changed */
        OSQEasyPost((void *)&dld_new_channel_mode, sizeof(DLD_PL_NEW_CHANNEL_MODE),
                    DLD_EV_QUEUE, SVM_TASK, DLD_TASK, DLD_EV_NEW_CHANNEL_MODE);
    }

    core_nvram_params.channelmode = (CHANNEL_MODE)value;

    return(OK);
}

/*******************************************************************************
 *
 *  Function Name : SetDefaultVolume
 *  Description   : Update the default stb volume in cache
 *
 *  Parameters    : UBYTE left_level and right_level volume levels
 *  Changes       :
 *  Returns       : OK, NOT_OK, NVRAM_WRITE_FAIL
 *
 ******************************************************************************/

STATUS SetDefaultVolume (BYTE left_level,BYTE right_level)
{
    core_nvram_params.volumelevelleft  = left_level;
    core_nvram_params.volumelevelright = right_level;

    return(OK);
}


/*******************************************************************************
 *
 *  Function Name : GetNvDefaultVolume
 *  Description   : Read the default stb volume from CORE NVRAM
 *
 *  Parameters    : UBYTE volume_level
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/

STATUS GetNvDefaultVolume(BYTE *left_level,BYTE *right_level)
{
    STATUS status;

    status = NVM_ReadDataFromCoreArea(NVM_LEFT_VOLUME_LEVEL,NVM_LEN_LEFT_VOLUME_LEVEL,(UBYTE *)left_level);

    if (status == OK)
    {
        status = NVM_ReadDataFromCoreArea(NVM_RIGHT_VOLUME_LEVEL,NVM_LEN_RIGHT_VOLUME_LEVEL,
                              (UBYTE *)right_level);
    }

    return(status);
}

/*******************************************************************************
 *
 *  Function Name : GetDefaultVolume
 *  Description   : Read the cached (from ENGINE NVRAM) default stb volume
 *
 *  Parameters    : UBYTE volume_level
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/

STATUS GetDefaultVolume(BYTE *left_level,BYTE *right_level)
{
    *left_level  = core_nvram_params.volumelevelleft;
    *right_level = core_nvram_params.volumelevelright;
    return (OK);
}


/*******************************************************************************
 *
 *  Function Name : GetNvAllowedLineStandards
 *  Description   : Read the line standard bitmask from CORE NVRAM
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/

STATUS GetNvAllowedLineStandards(UBYTE *mask)
{
    STATUS status;

    /* get current mask */
    status = NVM_ReadDataFromCoreArea(NVM_LINE_STANDARD, NVM_LEN_LINE_STANDARD, mask);
    return(status);
}

/*******************************************************************************
 *
 *  Function Name : GetAllowedLineStandards
 *  Description   : Read the cached (from ENGINE NVRAM) line standard bitmask
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/

STATUS GetAllowedLineStandards(UBYTE *mask)
{
    /* get current mask */
    *mask = core_nvram_params.allowedlinestd;
    return(OK);
}

/*******************************************************************************
 *
 *  Function Name : UpdateAllowedLineStandards
 *  Description   : Update the line standard bitmask in cache
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/


STATUS UpdateAllowedLineStandards(UBYTE *mask)
{
    core_nvram_params.allowedlinestd = *mask;
    return(OK);
}

/*******************************************************************************
 *
 *  Function Name : SetNvChannelFrequency
 *  Description   : Sets the current vision frequency - used by the boot code
 *
 *  Parameters    : ULONG vision_carrier
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/

STATUS SetNvChannelFrequency( ULONG vision_carrier )
{
    return(NVM_WriteDataToCoreArea(NVM_BOOT_VISION_CARRIER, NVM_LEN_BOOT_VISION_CARRIER,
                         (UBYTE *)&vision_carrier));
}



/*******************************************************************************
 *
 *  Function Name : GetNvAntiTapingParams
 *  Description   : Gets macrovision anti-taping parameters from NVRAM
 *
 *  Parameters    : OUT: ANTI_TAPING_PARAMS
 *  Changes       :
 *  Returns       : OK, NOT_OK
 *
 ******************************************************************************/

STATUS GetNvAntiTapingParams(ANTI_TAPING_PARAMS *macrovision_version)
{
    STATUS status;
    UBYTE anti_taping_id;

    /* get the version of macrovision */
    status = NVM_ReadDataFromCoreArea(NVM_ANTI_TAPING_VERSION, NVM_LEN_ANTI_TAPING_VERSION, &anti_taping_id);

    /* if anti_taping_id is neither MACROVISION_V6 or MACROVISION_V7 */
    if ( (anti_taping_id != (UBYTE)MACROVISION_V6) && (anti_taping_id != (UBYTE)MACROVISION_V7) )
    {
        status = NOT_OK;
    }

    /* copy macrovision version 6 or version 7 parameters */
    if (status == OK)
    {
        macrovision_version->anti_taping_id = (ANTI_TAPING_METHODS)anti_taping_id;

        status = NVM_ReadDataFromCoreArea(NVM_ANTI_TAPING_PARAMS, NVM_LEN_ANTI_TAPING_PARAMS,
                              (UBYTE *)&macrovision_version->parameters);

        /* copy out the extra macrovision v7 data */
        if (anti_taping_id == (UBYTE)MACROVISION_V7)
        {
                status = NVM_ReadDataFromCoreArea(NVM_ANTI_TAPING_PARAMS_EXTRA, NVM_LEN_ANTI_TAPING_PARAMS_EXTRA,
                              &macrovision_version->parameters.macrovision_data_version_7[14]);
        }
    }

    return(status);
}


/*******************************************************************************
 *
 *  Function Name : SetNvStartupOperatingMode
 *  Description   : Set NVRAM startup mode (for boot after dld purposes)
 *
 *  Parameters    : OUT: OPERATING_MODE*
 *  Changes       :
 *  Returns       : OK, NOT_OK
 *
 ******************************************************************************/
STATUS SetNvStartupOperatingMode(OPERATING_MODES operating_mode)
{
    STATUS status;
    UBYTE value = (UBYTE) operating_mode;

    /* BEGIN_IRIS_LIVE_FIX_NVRAM_CPU_SPIKE */
    /* PURPOSE: Workaround to avoid AV jerk caused by NVRAM drivers CPU spike */
#if defined(DAI_UPDATE_NVRAM_BEFORE_SERVICE_START) || defined(IRIS_LIVE_FIX_NVRAM_CPU_SPIKE)
    UBYTE current_op_mode = 0;

    if (NORMAL_MODE == operating_mode)
    {
        status = NVM_ReadDataFromCoreArea(NVM_DLD_STARTUP_OP_MODE, NVM_LEN_DLD_STARTUP_OP_MODE,
                                  (UBYTE *)&current_op_mode);
    }
#endif
    /* END_IRIS_LIVE_FIX_NVRAM_CPU_SPIKE */

    status = NVM_WriteDataToCoreArea(NVM_DLD_STARTUP_OP_MODE, NVM_LEN_DLD_STARTUP_OP_MODE,
                                  (UBYTE *)&value);

    /* BEGIN_IRIS_LIVE_FIX_NVRAM_CPU_SPIKE */
    /* PURPOSE: Workaround to avoid AV jerk caused by NVRAM drivers CPU spike */
#if defined(DAI_UPDATE_NVRAM_BEFORE_SERVICE_START) || defined(IRIS_LIVE_FIX_NVRAM_CPU_SPIKE)
    /* eepromwrite driver thread holds the nearly 70% CPU and this is affecting the live data injection for 700ms.
     * When come out from standby observing initial AV jerk becuase of CPU load and AV drifted for 600ms.
     * So added delay to complete the NVRAM write first and then start the live AV only in standby out scenario.
     */
    if ((STANDBY_MODE == current_op_mode) &&
        (NORMAL_MODE == operating_mode))
    {
        /* 1sec sleep to complete the NVRAM update in driver */
        usleep (1000 * 1000);
    }
#endif
    /* END_IRIS_LIVE_FIX_NVRAM_CPU_SPIKE */

    return (status);
}

/*******************************************************************************
 *
 *  Function Name : GetNvStartupOperatingMode
 *  Description   : Get NVRAM startup mode (for boot after dld purposes)
 *
 *  Parameters    : OUT: OPERATING_MODE*
 *  Changes       :
 *  Returns       : OK, NOT_OK
 *
 ******************************************************************************/
STATUS GetNvStartupOperatingMode(OPERATING_MODES *operating_mode)
{
    STATUS status;
    UBYTE ubyte_op_mode;

    status = NVM_ReadDataFromCoreArea(NVM_DLD_STARTUP_OP_MODE, NVM_LEN_DLD_STARTUP_OP_MODE,
                              (UBYTE *)&ubyte_op_mode);

    /*Convert from UBYTE to OPERATING_MODES enum*/
    switch (ubyte_op_mode)
    {
        case 0:
            *operating_mode = NORMAL_MODE;
            break;
        case 1:
            *operating_mode = STANDBY_MODE;
            break;
        case 2:
            *operating_mode = SHUTDOWN_MODE;
            break;
        default:
            *operating_mode = NORMAL_MODE;
            break;
    }

    return (status);
}
