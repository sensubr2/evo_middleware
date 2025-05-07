/*****************************************************************************
*  Copyright (c) 2001  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in DigiMedia Vision Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Xtv
*  Task/Module Name    : Service Monitor
*  File Name           : fav_hndl.c
*  Author              : Chris Power
*  Originated          : 22/8/01
*
*  Description         : This file contains the X048 interface implementations
*                      : to read and write favourite auido and subtitle
*                      : languages used by record functionality to NVRam.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.9  $$Author:   dharmendrap  $$Date:   Jul 04 2007 14:52:56  $
*
******************************************************************************/

/* ANSI includes */
#include <string.h>

/* General includes */
#include "type.h"
#include "xtvtypes.h"

/* HDI includes */
#include "hditype.h"
#include "hdinvram.h"

/* API includes */
#include "apitype.h"
#include "apinvram.h"

/* Intermodule includes */
#include "tv_core.h"
#include "nvmcore.h"

#ifdef EXTENDED_NVRAM_SUPPORTED
#include "core_env.h"
#else
#include "core_nv.h"
#endif /* EXTENDED_NVRAM_SUPPORTED */

/* Intramodule includes */
#include "fav_hndl.h"

/* arrays to store NVRam data, these are duplicates of NVRam
   to allow fast access to the data for searching purposes */
UBYTE f_fav_audio_langs_str[MAX_LANGUAGES_LEN];
UBYTE f_fav_subtitle_langs_str[MAX_LANGUAGES_LEN];

XDATA g_fav_audio_langs;
XDATA g_fav_subtitle_langs;

static void CopyDataToSearchArray(USHORT langs_len, UBYTE *p_string, USHORT fav_type);



/*******************************************************************************
 *
 *  Function Name : WriteFavouritesToNvRam
 *  Description   : This function will write a favourites string to NVRam
 *                : Note that it is assumed that all language codes are written
 *                : to NVRam in lower case, no checking is done for this, and
 *                : so it is the responsibility of the application designer to
 *                : ensure that all characters are lower case.
 *
 *  Parameters    : const XCDATA *langs         IN
 *                : USHORT fav_type             IN
 *
 *  Changes       : langs
 *  Returns       : XSTATUS
 *
 ******************************************************************************/
XSTATUS WriteFavouritesToNvRam(const XCDATA *langs, USHORT fav_type)
{
    UBYTE langs_len;
    USHORT offset_num, length_num, offset_dat;

    if(langs->length % ISO639_LANG_CODE_LEN)
    {
        /* the wrong LENGTH of data has been passed in for what we need */
        return(XSTATUS_PARAM_ERROR);
    }
    else
    {
        if(langs->length > MAX_LANGUAGES_LEN)
        {
            langs_len = MAX_LANGUAGES_LEN;
        }
        else
        {
            langs_len = (UBYTE)langs->length;
        }

        /* Get NVRAM offsets depending on fav_type: audio or subtitles */
        if (fav_type == AUDIO_LANGS)
        {
            offset_num = NVM_RECORD_NUM_FAV_AUDIO;
            length_num = NVM_LEN_RECORD_NUM_FAV_AUDIO;
            offset_dat = NVM_RECORD_FAV_AUDIO;
        }
        else
        {
            offset_num = NVM_RECORD_NUM_FAV_SUBTITLES;
            length_num = NVM_LEN_RECORD_NUM_FAV_SUBTITLES;
            offset_dat = NVM_RECORD_FAV_SUBTITLES;
        }


        /* write data passed to NVRam */
        /* first store the number of language codes stored */
        if(NVM_WriteDataToCoreArea(offset_num, length_num, &langs_len) == OK)
        {
            if(langs_len > 0)
            {
                /* store the actual language codes */
                (void)NVM_WriteDataToCoreArea(offset_dat, langs_len, (UBYTE *)langs->data);
            }

            /* write the information to our arrays for
               quick access by search algorithms */
            CopyDataToSearchArray(langs_len, (UBYTE *)langs->data, fav_type);

            return(XSTATUS_OK);
        }
    }
    return(XSTATUS_ERROR);
}


/*******************************************************************************
 *
 *  Function Name : ReadFavouritesFromNvRam
 *  Description   : This function will read a favourites string from NVRam
 *
 *  Parameters    : XCDATA *langs         OUT
 *                : USHORT fav_type       IN
 *
 *  Changes       : langs
 *  Returns       : XSTATUS
 *
 ******************************************************************************/
XSTATUS ReadFavouritesFromNvRam(XDATA *langs, USHORT fav_type)
{
    USHORT offset_num, length_num, offset_dat;
    UBYTE lang_len;

    if(langs == NULL)
    {
        /* should point to a buffer to receive codes, error if not */
        return(XSTATUS_PARAM_ERROR);
    }
    else
    {
        /* Assign offset and length depending on the type: audio or subtitles */
        if (fav_type == AUDIO_LANGS)
        {
            offset_num = NVM_RECORD_NUM_FAV_AUDIO;
            length_num = NVM_LEN_RECORD_NUM_FAV_AUDIO;
            offset_dat = NVM_RECORD_FAV_AUDIO;
        }
        else
        {
            offset_num = NVM_RECORD_NUM_FAV_SUBTITLES;
            length_num = NVM_LEN_RECORD_NUM_FAV_SUBTITLES;
            offset_dat = NVM_RECORD_FAV_SUBTITLES;
        }

        /* read the number of items stored from NVRAM */
        if(NVM_ReadDataFromCoreArea(offset_num, length_num, &lang_len) == OK)
        {
            /* check the string is present */
            langs->length = (USHORT)(lang_len);
            if (langs->length > MAX_LANGUAGES_LEN)
            {
                langs->length = MAX_LANGUAGES_LEN;
            }
            if(langs->length > 0)
            {
                /* only read the string if it is there */
                (void)NVM_ReadDataFromCoreArea(offset_dat, langs->length, langs->data);
            }
            return(XSTATUS_OK);
        }
    }
    return(XSTATUS_ERROR);
}


/*******************************************************************************
 *
 *  Function Name : CopyDataToSearchArray
 *  Description   : This function will copy the new favourites languages to
 *                : globally available buffers, these buffers are for searching
 *                : purposes, and are to be updated whenever th favoutite
 *                : languages in NVRam is changed.  This is necassary to reduce
 *                : NVRam access calls to a minimum.
 *
 *  Parameters    : USHORT langs_len            IN
 *                : UBYTE *p_string             IN
 *                : USHORT fav_type             IN
 *
 *  Changes       : g_fav_subtitle_langs OR g_fav_audio_langs
 *  Returns       : void
 *
 ******************************************************************************/
static void CopyDataToSearchArray(USHORT langs_len, UBYTE *p_string, USHORT fav_type)
{
    XDATA *xdata;

    if(p_string != NULL)
    {
        switch(fav_type)
        {
            case SUBTITLE_LANGS:
                xdata = &g_fav_subtitle_langs;
                break;
            case AUDIO_LANGS:
                xdata = &g_fav_audio_langs;
                break;
            default:
                return;
        }

        if(xdata->data != NULL)
        {
            memcpy(&xdata->data[0],
                   p_string,
                   langs_len);

            xdata->length = langs_len;
        }
    }
}


/*******************************************************************************
 *
 *  Function Name : InitialiseFavouritesSearchArrays
 *  Description   : This function will copy the favourites languages from NVRam
 *                : to globally available buffers, these buffers are for searching
 *                : purposes, and are to be updated whenever the favoutite
 *                : languages in NVRam is changed.  This is necassary to reduce
 *                : NVRam access calls to a minimum.
 *                : This function is called when the global arrays are fouund
 *                : to be uninitialised, this is signalled by their length's
 *                : being 0
 *
 *  Parameters    : void
 *
 *  Changes       : g_fav_subtitle_langs AND g_fav_audio_langs
 *  Returns       : void
 *
 ******************************************************************************/
void InitialiseFavouritesSearchArrays(void)
{
    g_fav_audio_langs.data = &f_fav_audio_langs_str[0];
    g_fav_audio_langs.length = 0;

    g_fav_subtitle_langs.data = &f_fav_subtitle_langs_str[0];
    g_fav_subtitle_langs.length = 0;

    ReadFavouritesFromNvRam(&g_fav_audio_langs, AUDIO_LANGS);

    ReadFavouritesFromNvRam(&g_fav_subtitle_langs, SUBTITLE_LANGS);
}

