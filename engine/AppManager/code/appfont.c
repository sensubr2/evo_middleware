/*****************************************************************************
*  Copyright (c) 2002  : NDS Ltd
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  NDS Application Manager
*  Task/Module Name    :  Font management
*  File Name           :  appfont.c
*  Author              :  James Wilson
*  Originated          :
*
*  Description         :  Implementation of APPMGR Font management routines
*
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.18  $$Author:   amitavam  $$Date:   Oct 17 2006 11:44:08  $
*
******************************************************************************/

#include "type.h"
#if API >= 40
#include "xtvtypes.h"
#endif
#include "hditype.h"
#include "apitype.h"
#include "apigui.h"
#include "device.h"
#include "apisvm.h"
#include "apisienq.h"
#include "api_cmm.h"
#include "appmgr.h"
#include <string.h>
#include <stdlib.h>
#include <ctype.h>
#include <stdio.h>
#include "api_dvci.h"

#include "applog.h"
#include "appmgr_mutex.h"

#if (defined _DEBUG  || defined WIN32)
    #define APPMGR_DBG(params)  APPMGR_FONT_DBG(params)
#else
    #define APPMGR_DBG(params)
#endif

#define MAX_MODIFY_TEXT_BUFFER_FN   (10)

#define MAX_CONVERT_TEXT_BUFFER_FN  (5)


/***********************************/
/* Font matching score definitions */
/***********************************/

/* Fonts are selected by scanning through the list of registered fonts
   and assigning a score for each entry based on which font properties are
   matched against those specified in a required font format.  Properties
   that have a greater influence on font selection cause a higher score to
   be assigned when matched.  These scores are defined below. */

/* This is the sum of all scores for a set of matches that constitute a
   perfect font match i.e. a font face name match; character set match
   and pointsize match. */
#define APPFONT_PERFECT_MATCH   (APPFONT_FACENAME_FULL_MATCH + APPFONT_CHARSET_MATCH + APPFONT_POINTSIZE_MATCH)

/* Scores for individual matches (ordered most important first).  Each
   score should be greater than the sum of all scores specified below its
   entry in the list below.  It is important to note that for each font
   either a character set match; an ANSI character set match or a close
   character set match may occur i.e. not more than one of these matches
   can occur for a particular font. */
#define APPFONT_FACENAME_FULL_MATCH     (32)    /* Full font face name match */
#define APPFONT_FACENAME_PARTIAL_MATCH  (16)    /* Partial font face name match */
#define APPFONT_CHARSET_MATCH           (8)     /* Character set match */
#define APPFONT_ANSI_CHARSET_MATCH      (4)     /* ANSI character set match */
#define APPFONT_CLOSE_CHARSET_MATCH     (2)     /* Close character set match */
#define APPFONT_POINTSIZE_MATCH         (1)     /* Font point size match */


/* Font registration */
typedef struct tagRegisteredFont_List
{
    CORE_FONT *font;
    struct  tagRegisteredFont_List *prev;
    struct  tagRegisteredFont_List *next;
    UBYTE   *szFontFaceName;
    UBYTE   pointSize;
    UBYTE   languageCharSet;
    UBYTE   visibleCharSet;
    ULONG   usageCount;
    BOOLEAN dynamic;            /* TRUE if font is created within App Manager. */
    BOOLEAN duplicate;          /* Only for dynamic fonts. TRUE if this font is a copy
                                   of a dynamic font (i.e. a different point size) */
} REGISTERED_FONT_LIST;

typedef struct _tag_ModifyTextBufferFnList
{
    UBYTE charset;
    BOOLEAN bPostWordWrap;
    APPMGR_MODIFY_TEXT_BUFFER_FN ModifyTextBufferFn;
} MODIFY_TEXT_BUFFER_FN;

typedef struct _tag_ConvertTextBufferFnList
{
    UBYTE fromCharset;
    UBYTE toCharset;
    APPMGR_CONVERT_TEXT_BUFFER_FN convertTextBufferFn;
} CONVERT_TEXT_BUFFER_FN;

/* FILE PROTOTYPES */
static CORE_FONT *CreateFont(CORE_FONT *font, UBYTE *faceName, UBYTE point_size, UBYTE charset);
static void       RemoveFont(CORE_FONT *font);
static BOOLEAN    IsCharset8Bit(UBYTE charset);
static BOOLEAN    IsCharsetUnicode(UBYTE charset);
static CORE_FONT *createNewDynamicFont(APP_FONT *app_font);
static BOOLEAN IsScalableFont(CORE_FONT *font);
static BOOLEAN IsBitmapFont(CORE_FONT *font);
static void unRegisterFontFromCore(REGISTERED_FONT_LIST *currentFont);

/* FILE GLOBALS */
static REGISTERED_FONT_LIST  *f_RegisteredFonts = NULL;
static REGISTERED_FONT_LIST  *f_pLastRegisteredFont = NULL;
static MODIFY_TEXT_BUFFER_FN  f_ModifyTextBufferFn[MAX_MODIFY_TEXT_BUFFER_FN];
static CONVERT_TEXT_BUFFER_FN f_ConvertTextBufferFn[MAX_CONVERT_TEXT_BUFFER_FN];
static UBYTE                  f_NumModifyTextBufferFn = 0;
static UBYTE                  f_NumConvertTextBufferFn = 0;
/* EPG defined callback for setting the subtitle font  */
static APPMGR_SUBTITLE_FONT_CALLBACK              f_SetSubtitleFont = NULL;


static BOOLEAN IsCharsetUnicode(UBYTE charset)
{
    BOOLEAN ret;

    APPMGR_ENTRY_DBG(("IsCharsetUnicode"));

    switch(charset)
    {
        case CHARSET_UNICODE:
            ret = TRUE;
            break;
        case CHARSET_ANSI:
        case CHARSET_8859:
        default:
            ret = FALSE;
            break;
    }
	APPMGR_DBG(("IsCharsetUnicode -> charset = %d", charset));

    APPMGR_EXIT_DBG(("IsCharsetUnicode"));

    return(ret);
}

static BOOLEAN IsCharset8Bit(UBYTE charset)
{
    BOOLEAN ret;

    APPMGR_ENTRY_DBG(("IsCharset8Bit"));

    switch(charset)
    {
        case CHARSET_ANSI:
        case CHARSET_CYRILLIC:
        case CHARSET_ARABIC:
        case CHARSET_GREEK:
        case CHARSET_HEBREW:
        case CHARSET_LATIN5:
        case CHARSET_8859:
        case CHARSET_REVERSED_HEBREW:
            ret = TRUE;
            break;
        case CHARSET_UNICODE:
        case CHARSET_GB2312:
        default:
            ret = FALSE;
            break;
    }

	APPMGR_DBG(("IsCharset8Bit -> charset = %d", charset));
    APPMGR_EXIT_DBG(("IsCharset8Bit"));

    return(ret);
}

/*****************************************************************************
*
* Function Name :   CreateFont
* Description   :   Create a new font of the designated face, size and style
*
* Parameters    :   Base font, pointsize and charset
* Changes       :
* Returns       :   Pointer to new font
*
*****************************************************************************/
static CORE_FONT *CreateFont(CORE_FONT *font, UBYTE *faceName, UBYTE point_size, UBYTE charset)
{
    CORE_FONT *fnt = NULL;

    REGISTERED_FONT_LIST *pfl = f_RegisteredFonts;

    APPMGR_ENTRY_DBG(("CreateFont"));
    APPMGR_DBG(("CreateFont -> FaceName = %s, point size = %d, charset = %d", faceName, point_size, charset));

    /* Check list to see if we already have this font */
    while(pfl)
    {
        if ((pfl->dynamic) && (pfl->font) && (pfl->font->font_ptr.generic_font == font->font_ptr.generic_font) && (pfl->pointSize == point_size))
        {
            fnt = pfl->font;
            pfl->usageCount++;
            APPMGR_DBG(("CreateFont -> using existing font, usage count = %d", pfl->usageCount));
            break; /* out of the while loop */
        }
        pfl = pfl->next;
    }

    if (!fnt)
    {
        if ( IsBitmapFont(font))
        {
            fnt = font;
        }
        else
        {
            if (IsScalableFont(font))
            {
                /* create a brand new font */
                APPMGR_DBG(("CreateFont -> creating new font"));
                fnt = APIMalloc(sizeof(CORE_FONT));
                if (fnt != NULL)
                {
                    fnt->font_type = font->font_type;
                    fnt->font_ptr.generic_font = font->font_ptr.generic_font;

                    /* insert at the start of the list */
                    pfl = APIMalloc(sizeof(REGISTERED_FONT_LIST));
                    if (pfl != NULL)
                    {
                        pfl->prev = NULL;
                        pfl->next = f_RegisteredFonts;
                        if (f_RegisteredFonts)
                        {
                            f_RegisteredFonts->prev = pfl;
                        }
                        pfl->font = fnt;
                        pfl->pointSize = point_size;
                        pfl->languageCharSet = charset;
                        pfl->usageCount = 1;
                        pfl->dynamic = TRUE;
                        pfl->duplicate = TRUE;
                        pfl->szFontFaceName = APIMalloc(strlen((char *)faceName) + 1 );
                        if (pfl->szFontFaceName != NULL)
                        {
                            strcpy ((char *)pfl->szFontFaceName, (char *)faceName);
                        }
                        f_RegisteredFonts = pfl;
                    }
                    else
                    {
                        APIFree(fnt);
                        fnt = NULL;

                        APPMGR_ERROR_DBG(("CreateFont -> Memory allocation failed for font list creation"));
                    }
                }
                else
                {
                    APPMGR_ERROR_DBG(("CreateFont -> Memory allocation failed for font"));
                }
            }
        }
    }

    APPMGR_EXIT_DBG(("CreateFont"));

    return fnt;
}

/*****************************************************************************
*
* Function Name :   RemoveFont
* Description   :   Remove a dynamically created font
*
* Parameters    :   None
* Changes       :
* Returns       :
*
*****************************************************************************/
static void RemoveFont(CORE_FONT *font)
{
    REGISTERED_FONT_LIST *pfl = f_RegisteredFonts;

    APPMGR_ENTRY_DBG(("RemoveFont"));

    while (pfl)
    {
        if ((pfl->font == font) && (pfl->dynamic))
        {
            if (pfl->usageCount)
            {
                pfl->usageCount--;
            }
            APPMGR_DBG(("RemoveFont -> usage count = %d", pfl->usageCount));
            if (pfl->usageCount == 0)
            {
                if (pfl->prev)
                {
                    pfl->prev->next = pfl->next;
                }
                if (pfl->next)
                {
                    pfl->next->prev = pfl->prev;
                }
                if (f_RegisteredFonts == pfl)
                {
                    f_RegisteredFonts = pfl->next;
                }
                if (IsScalableFont(pfl->font))
                {
                    APIFree(pfl->font);
                    pfl->font = NULL;
                }

                if ( pfl->szFontFaceName != NULL )
                {
                    APIFree( pfl->szFontFaceName );
                }

                APIFree(pfl);
            }
            break; /* out of the while loop */
        }
        pfl = pfl->next;
    }

    APPMGR_EXIT_DBG(("RemoveFont"));
}

/*****************************************************************************
*
* Function Name :   createNewDynamicFont
* Description   :   Create a new CORE_FONT structure and fill it in based on
*                   the parameters supplied
*
* Parameters    :   IN  : data              - Pointer to font data
*                   IN  : size              - Length of font data, for FFS files
*                   IN  : language_charset  - The language charset implemented by this font (e.g. CHARSET_ARABIC)
*                   IN  : font_type         - The CORE type of this font
*
* Returns       :   OK, ERROR
*
*****************************************************************************/
static CORE_FONT *createNewDynamicFont(APP_FONT *app_font)


{
    	CORE_FONT *core_font = NULL;
	UBYTE font_type = 0;
	ULONG size = 0;
	UBYTE language_charset = 0;

	APPMGR_ENTRY_DBG(("createNewDynamicFont"));

	if(app_font != NULL)
	{
		font_type = app_font->font_type;
		size = app_font->coreFontSize;
		language_charset = app_font->langCharset;


		core_font = APIMalloc(sizeof(CORE_FONT));
		if (core_font != NULL)
		{
			if (font_type == TYPE_FFS_FONT)
			{
				core_font->font_ptr.ffs_font = APIMalloc(sizeof(FFS_FONT));
				if (core_font->font_ptr.ffs_font != NULL)
				{
					core_font->font_ptr.ffs_font->length = size;
					core_font->font_ptr.ffs_font->ffs = app_font->coreFontData;
					core_font->font_ptr.ffs_font->font_index = 0;
					core_font->font_ptr.ffs_font->platform_id = 3;
					core_font->font_ptr.ffs_font->platform_specific_id = 1;

					core_font->char_set = (UBYTE)language_charset;
					core_font->font_type = TYPE_FFS_FONT;
				}
				else
				{
					/* APIMalloc of font struct failed for FFS font */
					APPMGR_DBG(("createNewDynamicFont -> Memory allocation failed for FFS font"));
					APIFree(core_font);
					core_font = NULL;
				}
			}
			else if (font_type == TYPE_PANORAMA_FONT)
			{
				core_font->font_ptr.pano_font = APIMalloc(sizeof(PANORAMA_FONT));
				if (core_font->font_ptr.pano_font != NULL)
				{
					core_font->font_ptr.pano_font->font_size = size;
					core_font->font_ptr.pano_font->font = app_font->coreFontData;
					core_font->font_ptr.pano_font->font_id = 0;
					core_font->font_ptr.pano_font->language_id = app_font->language_id;

					core_font->char_set = (UBYTE)language_charset;
					core_font->font_type = TYPE_PANORAMA_FONT;
				}
				else
				{
					/* APIMalloc of font struct failed for FFS font */
					APPMGR_DBG(("createNewDynamicFont -> Memory allocation failed for PANORAMA font"));
					APIFree(core_font);
					core_font = NULL;
				}
			}
			else if (font_type == TYPE_FFS_EXT_FONT)
			{
				core_font->font_ptr.ffs_ext_font = APIMalloc(sizeof(FFS_EXT_FONT));
				if (core_font->font_ptr.ffs_ext_font != NULL)
				{
					core_font->font_ptr.ffs_ext_font->length = size;
					core_font->font_ptr.ffs_ext_font->ffs = app_font->coreFontData;
					core_font->font_ptr.ffs_ext_font->font_index = 0;
					core_font->font_ptr.ffs_ext_font->platform_id = 3;
					core_font->font_ptr.ffs_ext_font->platform_specific_id = 1;
					core_font->char_set = (UBYTE)language_charset;
					core_font->font_type = TYPE_FFS_EXT_FONT;
					if(app_font->fontSpecficData != NULL)
					{
						core_font->font_ptr.ffs_ext_font->render_mode = *((UBYTE*)(app_font->fontSpecficData));
					}
					else
					{
						core_font->font_ptr.ffs_ext_font->render_mode = FFS_EXT_RENDERMODE_HEAVY;
					}
				}
				else
				{
					/* APIMalloc of font struct failed for FFS EXT font */
					APPMGR_DBG(("createNewDynamicFont -> Memory allocation failed for FFS EXT font"));
					APIFree(core_font);
					core_font = NULL;
				}
			}
			else if(font_type == TYPE_PANORAMA_EXT_FONT)
			{
				core_font->font_ptr.pano_font_ext = APIMalloc(sizeof(PANORAMA_PREPROCESSED_FONT));
				if(core_font->font_ptr.pano_font_ext != NULL)
				{
					core_font->font_ptr.pano_font_ext->font_size = size;
					core_font->font_ptr.pano_font_ext->font = app_font->coreFontData;
					core_font->font_ptr.pano_font_ext->font_id = 0;
					core_font->font_ptr.pano_font_ext->language_id = app_font->language_id;

					if(app_font->fontSpecficData != NULL)
					{
						core_font->font_ptr.pano_font_ext->pre_data = (PROCESSED_FONT_DATA*)app_font->fontSpecficData;
					}
					else
					{
						core_font->font_ptr.pano_font_ext->pre_data = NULL;
					}

					core_font->char_set = (UBYTE)language_charset;
					core_font->font_type = TYPE_PANORAMA_EXT_FONT;
				}
				else if(font_type == TYPE_SINOTYPE_FONT)
				{
					core_font->font_ptr.sino_type_font = APIMalloc(sizeof(SINOTYPE_FONT));
					if(core_font->font_ptr.sino_type_font != NULL)
					{
						core_font->font_ptr.sino_type_font->sino_type = app_font->coreFontData;
						if(app_font->fontSpecficData != NULL)
						{
							core_font->font_ptr.sino_type_font->render_mode = *((UBYTE*)(app_font->fontSpecficData));
						}
						else
						{
							core_font->font_ptr.sino_type_font->render_mode = 0;
						}
					}
				}
				else
				{
					/* APIMalloc of font struct failed for PANORAMA Preprocessed font */
					APPMGR_DBG(("createNewDynamicFont -> Memory allocation failed for PANORAMA Preprocessed font"));
					APIFree(core_font);
					core_font = NULL;
				}
			}
			else
			{
				core_font->char_set = (UBYTE)language_charset;
				core_font->font_type = font_type;
				core_font->font_ptr.generic_font = app_font->coreFontData;
			}
		}
	}
	else
	{
		APPMGR_DBG(("createNewDynamicFont -> invalid input"));
	}

    APPMGR_EXIT_DBG(("createNewDynamicFont"));

    return core_font;
} /* createNewDynamicFont */

/*****************************************************************************
*
* Function Name :   APPMGRRegisterFont
* Description   :   Register a font with the application manager. If font is supplied
*                   then data & size are ignored.
*                   Called by the IPG
*
* Parameters    :   IN  : font              - Pointer to existing CORE_FONT for static fonts
*                   IN  : data              - Pointer to font data
*                   IN  : size              - Length of font data, for FFS files
*                   IN  : font_face_name    - Font name - ignored for Truedoc
*                   IN  : dynamic           - TRUE is font is dynamic (downloaded)
*                   IN  : language_charset  - The language charset implemented by this font (e.g. CHARSET_ARABIC)
*                   IN  : visible_charset   - The visible charset used when rendering test in this font (e.g. CHARSET_UNICODE)
*                   IN  : point_size        - Point size the font implements, 0 for scaleable
*                   IN  : font_type         - The CORE type of this font
*
* Returns       :   OK, ERROR
*
*****************************************************************************/
STATUS APPMGRRegisterFont (CORE_FONT *font,
                           UBYTE *data,
                           ULONG size,
                           UBYTE *font_face_name,
                           BOOLEAN dynamic,
                           UBYTE language_charset,
                           UBYTE visible_charset,
                           UBYTE point_size,
                           UBYTE font_type)
{
    STATUS status = ERROR;
    APP_FONT appFont;

    APPMGR_ENTRY_DBG(("APPMGRRegisterFont"));

    appFont.coreFont = font;
    appFont.coreFontData = data;
    appFont.coreFontSize = size;
    appFont.fontName = font_face_name;
    appFont.dynamicRegister =   dynamic;
    appFont.langCharset = language_charset;
    appFont.visibleCharset = visible_charset;
    appFont.pointSize = point_size;
    appFont.font_type = font_type;
    appFont.fontFamily = font_face_name;
    appFont.fontStyle = FONTSTYLE_PLAIN;
    appFont.fontSpecficData = NULL;

    status = APPMGRRegisterFontEx(&appFont);

    APPMGR_DBG(("APPMGRRegisterFont -> status =  %d", status));
    APPMGR_EXIT_DBG(("APPMGRRegisterFont"));
    return status;
}

/*****************************************************************************
*
* Function Name :   APPMGRUnregisterAllDynamicFonts
* Description   :   Unregister all dynamic fonts with the application manager.
*                   Note that ALL dynamic fonts are unregistered, regardless of
*                   whether they ae in use or not. The iTV engine must ensure
*                   that this routine is only called on shutdown.
*                   Called by iTV Engine
*
* Parameters    :   nil
*
* Returns       :   OK, ERROR
*
*****************************************************************************/
STATUS APPMGRUnregisterAllDynamicFonts (void)
{
    REGISTERED_FONT_LIST *plist = f_RegisteredFonts;
    REGISTERED_FONT_LIST *next_plist;
    STATUS status=ERROR;

    APPMGR_ENTRY_DBG(("APPMGRUnregisterAllDynamicFonts"));

    /*Unregister all dynamic fonts with graphics */
    APIDavinci_UnregisterAllDynamicFonts();
    /*Unregister all dynamic fonts with AppManager */
    while (plist)
    {
        next_plist = plist->next;

#ifdef FEATURE_EPG_FREEZE_ON_ITV_TRANSITION
        /*
         *  In case of EPG Freeze, EPG Heap is cached. Font objects will
         *  be still alive and has the reference to dynamically requested
         *  scalable font. Hence we cannot unregister all dynamic fonts.
         *  Unregister the dynamic fonts which are not referenced or used
         *  by any object.
         */
        if ((plist->dynamic == TRUE) && (plist->usageCount == 0))
#else
        if (plist->dynamic)
#endif /* FEATURE_EPG_FREEZE_ON_ITV_TRANSITION */
        {
            if (plist->prev)
            {
                plist->prev->next = plist->next;
            }
            if (plist->next)
            {
                plist->next->prev = plist->prev;
            }
            #ifndef FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION
            if (plist->szFontFaceName)
            {
                APIFree(plist->szFontFaceName);
                plist->szFontFaceName = NULL;
            }
            #endif
            if (f_RegisteredFonts == plist)
            {
                f_RegisteredFonts = plist->next;
            }
            if (f_pLastRegisteredFont == plist)
            {
                f_pLastRegisteredFont = plist->prev;
            }

		unRegisterFontFromCore(plist);

            if (plist->font != NULL)
            {
                APIFree(plist->font);
                plist->font = NULL;
            }

            APIFree(plist);
        }
        plist = next_plist;
    }

    APPMGR_EXIT_DBG(("APPMGRUnregisterAllDynamicFonts"));

    return (status);
}

static void unRegisterFontFromCore(REGISTERED_FONT_LIST *currentFont)
{
        if (currentFont != NULL && !currentFont->duplicate)
        {
            /* Only unregister this font if it is dynamic and NOT a duplicate.
               dynamic  duplicate
                  1         1           Font is duplicate of RAM based dynamic font
                  1         0           Font is RAM based non duplicate, so unregister
                  0         1           Font is duplicate of FLASH based font
                  0         0           Font is FLASH based, never unregister
            */
               if (currentFont->font != NULL)
               {
                   #ifdef FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION
                   if (currentFont->dynamic && currentFont->szFontFaceName)
                   {
               		APIUnregisterDynamicFont(currentFont->szFontFaceName);
			   APIFree(currentFont->szFontFaceName);
			   currentFont->szFontFaceName = NULL;
	            }
                   #else
                      APIUnregisterFont(currentFont->font);
                   #endif
                if (currentFont->font->font_type == TYPE_FFS_FONT)
                {
                    if (currentFont->font->font_ptr.ffs_font != NULL)
                    {
                        APIFree (currentFont->font->font_ptr.ffs_font);
                        currentFont->font->font_ptr.ffs_font = NULL;
                    }
                }
                else if (currentFont->font->font_type == TYPE_PANORAMA_FONT)
                {
                    if (currentFont->font->font_ptr.pano_font != NULL)
                    {
                        APIFree (currentFont->font->font_ptr.pano_font);
                        currentFont->font->font_ptr.pano_font = NULL;
                    }
                }
               else if (currentFont->font->font_type == TYPE_FFS_EXT_FONT)
                {
                    if (currentFont->font->font_ptr.ffs_ext_font != NULL)
                    {
                        APIFree (currentFont->font->font_ptr.ffs_ext_font);
                        currentFont->font->font_ptr.ffs_ext_font = NULL;
                    }
                }
                else if(currentFont->font->font_type == TYPE_PANORAMA_EXT_FONT)
                {
                    if(currentFont->font->font_ptr.pano_font_ext != NULL)
                    {
                        APIFree(currentFont->font->font_ptr.pano_font_ext);
                        currentFont->font->font_ptr.pano_font_ext = NULL;
                    }
                }
            }
        }
}

/*****************************************************************************
*
* Function Name :   APPMGRRequestFont
* Description   :   Request a font from the application manager
*                   Called by iTV Engine
*
* Parameters    :   IN     : szFontFaceName - Optional face name of the requested font
*                   IN     : charset        - character set of the requested font
*                   IN/OUT : pFontFormat    - additional font parameters for request.
*                                             parameters updated with selected font details and
*                                             core_font field set on return (if successful)
*
*
* Returns       :   OK, ERROR
*
*****************************************************************************/
STATUS APPMGRRequestFont(UBYTE *szFontFaceName, UBYTE charset, FONT_FORMAT *pFontFormat)
{
    STATUS status = ERROR;
    REGISTERED_FONT_LIST *plist = f_RegisteredFonts;
    REGISTERED_FONT_LIST *pBestFitFont = NULL;
    UBYTE *szUpperFontName = NULL;
    BOOLEAN bCloserPointSizeMatch;
    USHORT bestFitScore = 0;
    UBYTE score;
    size_t compareLength;
    size_t storedLength;
    size_t inLength = 0;
    size_t i;

    APPMGR_ENTRY_DBG(("APPMGRRequestFont"));

    APPMGR_DBG(("APPMGRRequestFont(%s, %d, %d)", (szFontFaceName ? (char *)szFontFaceName : "NULL"), pFontFormat->point_size, charset));

    if ((plist != NULL) && (pFontFormat != NULL))
    {
        if (szFontFaceName != NULL)
        {
            if (*szFontFaceName != '\0')
            {
                inLength = strlen((char *)szFontFaceName);
                szUpperFontName = APIMalloc(inLength + 1);

                if (szUpperFontName != NULL)
                {
                    for (i = 0; i < inLength; i++)
                    {
                        szUpperFontName[i] = (UBYTE)toupper(szFontFaceName[i]);
                    }
                    szUpperFontName[inLength] = '\0';
                }
            }
        }

        do
        {
            /* Reset the current font score and whether we have had a closer
               point size match than the last best fit font */
            score = 0;
            bCloserPointSizeMatch = FALSE;

            /* Font name match */
            if (szUpperFontName != NULL)
            {
                if (plist->szFontFaceName && *plist->szFontFaceName)
                {
                    if (!strcmp((char *)szUpperFontName, (char *)plist->szFontFaceName))
                    {
                        score += APPFONT_FACENAME_FULL_MATCH;
                    }
                    else
                    {
                        /* Find the shortest length between the given name and the stored name for comparison */
                        storedLength = strlen((char *)plist->szFontFaceName);
                        compareLength = ((inLength < storedLength) ? inLength : storedLength);

                        if (compareLength &&
                            (!strncmp((char *)szUpperFontName, (char *)plist->szFontFaceName, compareLength)))
                        {
                            score += APPFONT_FACENAME_PARTIAL_MATCH;
                        }
                    }
                }
            }

            /* Character set match */
            if (plist->languageCharSet == charset)
            {
                score += APPFONT_CHARSET_MATCH;
            }
            /* Looking for a non unicode font and we have a ANSI character set match */
            else if (!IsCharsetUnicode(charset) && (plist->languageCharSet == CHARSET_ANSI))
            {
                score += APPFONT_ANSI_CHARSET_MATCH;
            }
            /* Close character set match */
            else if ((IsCharset8Bit(plist->languageCharSet) && IsCharset8Bit(charset))
                   ||(IsCharsetUnicode(plist->languageCharSet) && IsCharsetUnicode(charset))
                    )
            {
                score += APPFONT_CLOSE_CHARSET_MATCH;
            }

            /* Point size match */
            if ( (plist->pointSize == pFontFormat->point_size)
               || IsScalableFont(plist->font)
               )
            {
                score += APPFONT_POINTSIZE_MATCH;
            }
            /* If we currently have a best match font */
            else if (pBestFitFont != NULL)
            {
                /* Closer point size match than last best match */
                if (abs(plist->pointSize - pFontFormat->point_size) <
                    abs(pBestFitFont->pointSize - pFontFormat->point_size))
                {
                    bCloserPointSizeMatch = TRUE;
                }
            }

            /* Stop looking if we have a perfect match */
            if (score == APPFONT_PERFECT_MATCH)
            {
                pBestFitFont = plist;
                break;
            }
            /* Set this font as the best fit font if it has a higher score or if the score
               matches the last best fit score but we have a closer point size match or if
               we have not yet found a best fit font */
            else if ((score > bestFitScore)
                   ||((score == bestFitScore) && bCloserPointSizeMatch)
                   ||(pBestFitFont == NULL)
                    )
            {
                bestFitScore = score;
                pBestFitFont = plist;
            }

            plist = plist->next;
        }
        while (plist != NULL);

        if (pBestFitFont != NULL)
        {
            pFontFormat->core_font = CreateFont(pBestFitFont->font, pBestFitFont->szFontFaceName, pFontFormat->point_size, charset);
            pFontFormat->core_font->char_set = pBestFitFont->font->char_set;

            if (!IsScalableFont(pBestFitFont->font))
            {
                /* If this isn't a scaleable font then fill in the point size of the actual
                font being returned. (Scaleable fonts have a font size of 0 until they are used
                and then an instance of the font in the requested size is created) */
                pFontFormat->point_size = pBestFitFont->pointSize;
            }

            if (pFontFormat->core_font)
            {
                pFontFormat->line_spacing = 0; /* to disable word wrapping in the Core */

                APPMGR_DBG(("APPMGRRequestFont -> returning font (%s[%d], %d)",
                                  pBestFitFont->szFontFaceName,
                                  pFontFormat->core_font->font_type,
                                  pFontFormat->point_size));
            }
            status = OK;
        }
    }

    if (szUpperFontName != NULL)
    {
        APIFree(szUpperFontName);
    }
    APPMGR_DBG(("APPMGRRequestFont: returning status = %d", status));

    APPMGR_EXIT_DBG(("APPMGRRequestFont"));

    return status;
}

/*****************************************************************************
*
* Function Name :   APPMGRReleaseFont
* Description   :   Release a previously requested font
*                   Called by iTV Engine
*
* Parameters    :   IN  : font - The font to release
*
* Returns       :   OK, ERROR
*
*****************************************************************************/
STATUS APPMGRReleaseFont(CORE_FONT *font)
{
    STATUS status=ERROR;
    REGISTERED_FONT_LIST *plist = f_RegisteredFonts;

    APPMGR_ENTRY_DBG(("APPMGRReleaseFont"));

    /* find the font in the registered fonts list and decrement its usage count */

    while (plist)
    {

        if ((plist->font == font) ||
            (IsScalableFont(font) && (plist->font->font_type == font->font_type) && (plist->font->font_ptr.generic_font == font->font_ptr.generic_font)))
        {
            APPMGR_DBG(("APPMGRReleaseFont -> Releasing font (%s, %d)", plist->szFontFaceName, (plist->pointSize ? plist->pointSize : 0)));
            /* free the font */
            RemoveFont(font);
            status = OK;
            break; /* out of the while loop */
        }
        plist = plist->next;
    }

    APPMGR_DBG(("APPMGRReleaseFont -> status = %d", status));

    APPMGR_EXIT_DBG(("APPMGRReleaseFont"));

    return (status);
}

/*****************************************************************************
*
* Function Name :   APPMGRGetNumberFonts
* Description   :   Get the number of fonts known about by the application manager
*                   Called by iTV Engine
*
* Parameters    :   OUT : count - number of fonts
*
* Returns       :   OK, ERROR
*
*****************************************************************************/
STATUS APPMGRGetNumberFonts(USHORT *count)
{
    STATUS status;
    REGISTERED_FONT_LIST *plist = f_RegisteredFonts;

    APPMGR_ENTRY_DBG(("APPMGRGetNumberFonts"));

    if (count != NULL)
    {
        *count=0;
        while (plist != NULL)
        {
            (*count)++;
            plist=plist->next;
        }
        status = OK;
    }
    else
    {
        status = ERROR;
    }

    APPMGR_DBG(("APPMGRGetNumberFonts -> status = %d", status));

    APPMGR_EXIT_DBG(("APPMGRGetNumberFonts"));

    return status;
}

/*****************************************************************************
*
* Function Name :   APPMGRGetFontDetails
* Description   :   Get the details of the specified font
*                   Called by iTV Engine
*
* Parameters    :   IN  : index - font index to get details of (from 0 to n-1)
*                   OUT : pointSize - point size of the specified font
*                   OUT : charSet - character set of the specified font
*                   OUT : fontFaceName - face name of the specified font
*
* Returns       :   OK, ERROR
*
*****************************************************************************/
STATUS APPMGRGetFontDetails(USHORT font_index, UBYTE *pointSize, UBYTE *charSet, UBYTE **fontFaceName)
{
    STATUS status = ERROR;
    REGISTERED_FONT_LIST *plist = f_RegisteredFonts;
    USHORT count=0;

    LOCK_APPMGR_MUTEX;
    APPMGR_ENTRY_DBG(("APPMGRGetFontDetails"));

    if ((pointSize != NULL) && (charSet != NULL) && (fontFaceName != NULL))
    {
        while (plist != NULL)
        {
            if (count == font_index)
            {
                *pointSize = plist->pointSize;
                *charSet = plist->languageCharSet;
                *fontFaceName = plist->szFontFaceName;
                status = OK;
                break;
            }
            plist = plist->next;
            count++;
        }
    }

    APPMGR_DBG(("APPMGRGetFontDetails -> status = %d", status));

    APPMGR_EXIT_DBG(("APPMGRGetFontDetails"));
    UNLOCK_APPMGR_MUTEX;

    return status;
}


/*****************************************************************************
*
* Function Name :   APPMGRRegisterTextModifierFn
* Description   :   Register a text modifier function with the application manager
*                   Called by IPG
*
* Parameters    :   IN : charset        - API character set (e.g. CHARSET_UNICODE)
*                   IN : bPostWordWrap  - TRUE = modify after wordwrap, FALSE = modify before wordwrap
*                   IN : modifyTextBufferFn - function to perform text modification
*
* Returns       :   STATUS
*
*****************************************************************************/
STATUS APPMGRRegisterTextModifierFn(UBYTE charset,
                                    BOOLEAN bPostWordWrap,
                                    APPMGR_MODIFY_TEXT_BUFFER_FN modifyTextBufferFn)
{
    STATUS status=ERROR;

    APPMGR_ENTRY_DBG(("APPMGRRegisterTextModifierFn"));

    if (f_NumModifyTextBufferFn < MAX_MODIFY_TEXT_BUFFER_FN)
    {
        f_ModifyTextBufferFn[f_NumModifyTextBufferFn].charset = charset;
        f_ModifyTextBufferFn[f_NumModifyTextBufferFn].bPostWordWrap = bPostWordWrap;
        f_ModifyTextBufferFn[f_NumModifyTextBufferFn].ModifyTextBufferFn = modifyTextBufferFn;

        f_NumModifyTextBufferFn++;

        status = OK;
    }

    APPMGR_DBG(("APPMGRRegisterTextModifierFn -> status = %d", status));

    APPMGR_EXIT_DBG(("APPMGRRegisterTextModifierFn"));

    return(status);
}

/*****************************************************************************
*
* Function Name :   APPMGRGetTextModifierFn
* Description   :   Obtain a text modifier function for the given character set
*                   Called by iTV Engine
*
* Parameters    :   IN  : charset        - API character set (e.g. CHARSET_UNICODE)
*                   OUT : pPreModifyTextBufferFn - function to perform pre word wrap text modification
*                   OUT : pPostModifyTextBufferFn - function to perform post word wrap text modification
*
* Returns       :   STATUS - OK if appropriate modifier function found, ERROR otherwise
*
*****************************************************************************/
STATUS APPMGRGetTextModifiers(UBYTE charset,
                              APPMGR_MODIFY_TEXT_BUFFER_FN *pPreModifyTextBufferFn,
                              APPMGR_MODIFY_TEXT_BUFFER_FN *pPostModifyTextBufferFn
                             )
{
    UBYTE count;

    APPMGR_ENTRY_DBG(("APPMGRGetTextModifiers"));

    for (count = 1; count<=f_NumModifyTextBufferFn; count++)
    {
        if (f_ModifyTextBufferFn[count-1].charset == charset)
        {
            if (f_ModifyTextBufferFn[count-1].bPostWordWrap)
            {
                *pPostModifyTextBufferFn = f_ModifyTextBufferFn[count-1].ModifyTextBufferFn;
            }
            else
            {
                *pPreModifyTextBufferFn = f_ModifyTextBufferFn[count-1].ModifyTextBufferFn;
            }
        }
    }

    APPMGR_EXIT_DBG(("APPMGRGetTextModifiers"));

    return(OK);
}

/*****************************************************************************
*
* Function Name :   APPMGRRegisterTextConversionFn
* Description   :   Register a text conversion function with the application manager
*                   Called by IPG
*
* Parameters    :   IN : fromCharset    - API character set of source (e.g. CHARSET_GB2312)
*                   IN : toCharset      - API character set converted to (e.g. UNICODE)
*                   IN : convertTextBufferFn - function to perform text conversion
*
* Returns       :   ERROR if no slots left, otherwise OK
*
*****************************************************************************/
STATUS APPMGRRegisterTextConversionFn(UBYTE fromCharset,
                                      UBYTE toCharset,
                                      APPMGR_CONVERT_TEXT_BUFFER_FN convertTextBufferFn)
{
    STATUS status = ERROR;

    APPMGR_ENTRY_DBG(("APPMGRRegisterTextConversionFn"));

    if (f_NumConvertTextBufferFn < MAX_CONVERT_TEXT_BUFFER_FN)
    {
        f_ConvertTextBufferFn[f_NumConvertTextBufferFn].fromCharset = fromCharset;
        f_ConvertTextBufferFn[f_NumConvertTextBufferFn].toCharset = toCharset;
        f_ConvertTextBufferFn[f_NumConvertTextBufferFn].convertTextBufferFn = convertTextBufferFn;
        f_NumConvertTextBufferFn++;
        status = OK;
    }

    APPMGR_DBG(("APPMGRRegisterTextConversionFn -> status = %d", status));

    APPMGR_EXIT_DBG(("APPMGRRegisterTextConversionFn"));

    return status;
}

/*****************************************************************************
*
* Function Name :   APPMGRGetTextModifierFn
* Description   :   Obtain a text conversion function for the given character set
*                   Called by iTV Engine
*
* Parameters    :   IN : fromCharset    - API character set of source (e.g. CHARSET_GB2312)
*                   IN : toCharset      - API character set required (e.g. UNICODE)
*                   OUT : convertTextBufferFn - function to perform text conversion
*
* Returns       :   STATUS - OK if appropriate modifier function found, ERROR otherwise
*
*****************************************************************************/
STATUS APPMGRGetTextConversionFn(UBYTE fromCharset,
                                 UBYTE toCharset,
                                 APPMGR_CONVERT_TEXT_BUFFER_FN *pConvertTextBufferFn)
{
    STATUS status = ERROR;
    UBYTE count;

    APPMGR_ENTRY_DBG(("APPMGRGetTextConversionFn"));

    if (pConvertTextBufferFn != NULL)
    {
        for (count = 0; count < f_NumConvertTextBufferFn; count++)
        {
            if ((f_ConvertTextBufferFn[count].fromCharset == fromCharset) &&
                (f_ConvertTextBufferFn[count].toCharset == toCharset))
            {
                *pConvertTextBufferFn = f_ConvertTextBufferFn[count].convertTextBufferFn;
                status = OK;
                break;
            }
        }
    }

    APPMGR_DBG(("APPMGRGetTextConversionFn -> status = %d", status));

    APPMGR_EXIT_DBG(("APPMGRGetTextConversionFn"));

    return status;
}


/*****************************************************************************
*
* Function Name :   APPMGRRegisterSetSubtitleFontCallback
*
* Description   :   API to register for subtitle font call back.
*
* Parameters    :   IN : APPMGR_SUBTITLE_FONT_CALLBACK call back function
* Returns       :   STATUS
*
*****************************************************************************/
STATUS APPMGRRegisterSetSubtitleFontCallback(APPMGR_SUBTITLE_FONT_CALLBACK subtitle_font_callback)
{
    f_SetSubtitleFont = subtitle_font_callback;

    return OK;
}

/*****************************************************************************
*
* Function Name :   APPMGRSetSubtitleFont
*
* Description   :   Sets the subtitle font value at run time.
*
* Parameters    :   IN : subtitle_font* subtitle font object.
* Returns       :   STATUS
*
*****************************************************************************/
STATUS APPMGRSetSubtitleFont(TAG subtitle_font)
{
    STATUS status = ERROR;

    APPMGR_ENTRY_DBG(("APPMGRSetSubtitleFont"));

    if (f_SetSubtitleFont != NULL && subtitle_font != NULL)
    {
        status = f_SetSubtitleFont((FONT *)subtitle_font);
    }

    APPMGR_DBG(("APPMGRSetSubtitleFont -> status = %d", status));

    APPMGR_EXIT_DBG(("APPMGRSetSubtitleFont"));

    return status;
}

/*****************************************************************************
*
* Function Name :   IsBitmapFont
* Description   :   Checks if a font is fixed size bitpam font.
*
*
* Parameters    :   IN : font    - Core font.
*
* Returns       :   STATUS - TRUE if font is a bitmap font
*						   - FALSE if the font is not bitmap font.
*
*****************************************************************************/
static BOOLEAN IsBitmapFont(CORE_FONT *font)
{
    BOOLEAN retval = FALSE;

    APPMGR_ENTRY_DBG(("IsBitmapFont"));

    switch(font->font_type)
    {
    /* New bitmap font to be added here */
    case TYPE_BM_FONT:
    case TYPE_DOUBLE_BYTE_BM_FONT:
    case TYPE_BORAZONEFONT:
        retval = TRUE;
        break;
    }
    APPMGR_DBG(("IsBitmapFont -> font type = %d", font->font_type));
    APPMGR_EXIT_DBG(("IsBitmapFont"));

    return retval;
}
/*****************************************************************************
*
* Function Name :   IsScalableFont
* Description   :   Checks if a font is scalable font.
*
*
* Parameters    :   IN : font    - Core font.
*
* Returns       :   STATUS - TRUE if font is scalable
*						   - FALSE if the font is not scalable.
*
*****************************************************************************/
static BOOLEAN IsScalableFont(CORE_FONT *font)
{
    BOOLEAN retval = FALSE;

    APPMGR_ENTRY_DBG(("IsScalableFont"));

    switch(font->font_type)
    {
    /* New scalable font to be added here */
    case TYPE_SINOTYPE_FONT:
    case TYPE_FFS_FONT:
    case TYPE_FFS_EXT_FONT:
    case TYPE_PANORAMA_FONT:
    case TYPE_PANORAMA_EXT_FONT:
        retval = TRUE;
        break;
    }

    APPMGR_DBG(("IsScalableFont -> font type = %d", font->font_type));
    APPMGR_EXIT_DBG(("IsScalableFont"));

    return retval;
}

/*****************************************************************************
*
* Function Name :   APPMGRRegisterFontEx
* Description   :   Register a font with the application manager. If font is supplied
*                   then data & size are ignored.
*                   Called by the IPG
*
* Parameters    :   IN  : APP_FONT structure . Members are defined below
*                    coreFont         - Pointer to existing CORE_FONT for static fonts
*                    coreFontData     - Pointer to font data
*                    coreFontSize     - Length of font data, for FFS files
*                    fontName         - Font name - ignored for Truedoc
*                    dynamicRegister  - TRUE is font is dynamic (downloaded)
*                    langCharset      - The language charset implemented by this font (e.g. CHARSET_ARABIC)
*                    visibleCharset   - The visible charset used when rendering test in this font (e.g. CHARSET_UNICODE)
*                    pointSize        - Point size the font implements, 0 for scaleable
*                    font_type        - The CORE type of this font
*                    fontStyle        - The fontStyle supported for e.g Bold,Italic etc
*                    fontFamily       - The font Family of the font to search
* Returns       :   OK, ERROR
*
*****************************************************************************/
STATUS APPMGRRegisterFontEx (APP_FONT *app_font)
{
    STATUS      status;
    STATUS      ret_status = ERROR;
	
    UBYTE *p = NULL;
    UBYTE *q = NULL;
    UBYTE *temp_str = NULL;
	
    CORE_FONT   *core_font;
    CORE_FONT   *allocated_core_font=NULL;
    BOOLEAN     fontCreated = FALSE;
	void *core_font_data = NULL;

    APPMGR_ENTRY_DBG(("APPMGRRegisterFontEx"));

    /* Supplied with either a font pointer or data pointer and size */
    if (((app_font->coreFont!=NULL) || ((app_font->coreFontData!=NULL) && (app_font->coreFontSize!=0)))
        && app_font->fontName!= NULL
        && *(app_font->fontName))
    {


		REGISTERED_FONT_LIST *plist = f_RegisteredFonts;
		

		/* Convert the passed font name to upper case to match with stored copy*/
		temp_str = APIMalloc(strlen((char *)app_font->fontName)+1);
		if(temp_str != NULL)
		{
			strcpy((char *)temp_str, (char *)app_font->fontName);
			 q = (UBYTE *)temp_str;

			while (q && *q)
			{
				*q = (UBYTE)toupper(*q);
				q++;
			}
	

		        /* Check that the font isn't already registered */
		        while (plist != NULL)
		        {

					switch(app_font->font_type)
							{

								case TYPE_FFS_FONT:
									if((plist->font->font_ptr.ffs_font) != NULL)
									core_font_data = (void*)plist->font->font_ptr.ffs_font->ffs;
									break;

								case TYPE_PANORAMA_FONT:
									if((plist->font->font_ptr.pano_font) != NULL)
									core_font_data = (void*)plist->font->font_ptr.pano_font->font;
									break;

								case TYPE_FFS_EXT_FONT:
									if((plist->font->font_ptr.ffs_ext_font) != NULL)
									core_font_data = (void*)plist->font->font_ptr.ffs_ext_font->ffs;
									break;

								case TYPE_PANORAMA_EXT_FONT:
									if((plist->font->font_ptr.pano_font_ext) != NULL)
									core_font_data = (void*)plist->font->font_ptr.pano_font_ext->font;
									break;

								default:
									if((plist->font->font_ptr.generic_font) != NULL)
									core_font_data = plist->font->font_ptr.generic_font;
									break;

							}
		            if ((core_font_data == app_font->coreFontData) && plist->szFontFaceName && !strcmp((char *)plist->szFontFaceName, (char *)(temp_str))  && (app_font->langCharset==plist->languageCharSet))
		            {
		                /* already registered - not an error though? */
		                break; /* out of the while loop */
		            }
		            plist = plist->next;
					core_font_data = NULL;
		        }

		        APIFree(temp_str);
		}
		else
		{
			APPMGR_DBG(("APPMGRRegisterFontEx -> malloc failed!!!!"));
		}
		
        if (plist==NULL) /* font not already registered */
        {
            plist = APIMalloc(sizeof(REGISTERED_FONT_LIST));
            if (plist != NULL)
            {
                plist->szFontFaceName = APIMalloc(strlen((char *)app_font->fontName)+1);
                if (plist->szFontFaceName != NULL)
                {
                    if (app_font->coreFont == NULL)
                    {                        
			            core_font = createNewDynamicFont(app_font);

						if (core_font != NULL)
                        {
                            APPMGR_DBG(("APPMGRRegisterFontEx -> dynamic font creation successful!!!"));
                            allocated_core_font = core_font;
                            fontCreated = TRUE;
                        }
                        else
                        {
                            APPMGR_ERROR_DBG(("APPMGRRegisterFontEx -> Memory not enough for createNewDynamicFont"));
                            APIFree(plist->szFontFaceName);
                            APIFree(plist);
                            plist = NULL;
                        }
                    }
                    else
                    {
                        /* Supplied font param is not NULL, so use it */
                        core_font = app_font->coreFont;
                        fontCreated = TRUE;
                    }
                    if (fontCreated)
                    {
                        /*
                        TODO : The call to APIRegisterFont() should be done for all fonts and the
                        calling application need not worry about it. Currently the iADK and iPG
                        call the API directly, which confuses the CORE. For now only call for
                        dynamic fonts (downloaded by browser/JVM).
                        */
                         status = OK;
			#ifdef FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION
			#ifndef WIN32
                         core_font->Corefont_name = app_font->fontName;
			 core_font->FontData = app_font->coreFontData;
		         core_font->FontSize = app_font->coreFontSize;
			#endif  /*End of WIN32 */ 
			#endif /* End of FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION */
                         status = APIRegisterFont(core_font);
                         /*Registering with graphics*/
                         status = APIDavinci_RegisterFontEx(app_font->fontName,core_font,app_font->pointSize,(UBYTE)app_font->dynamicRegister,app_font->fontStyle,app_font->fontFamily);

                        if (status == OK)
                        {
                            APPMGR_DBG(("APPMGRRegisterFontEx -> APIDavinci_RegisterFontEx successful !!!"));

                            strcpy((char *)plist->szFontFaceName, (char *)app_font->fontName);
#ifndef FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION	                            
                            /* convert face name to upper case */
                            p = (UBYTE *)plist->szFontFaceName;
                            while (p && *p)
                            {
                                *p = (UBYTE)toupper(*p);
                                p++;
                            }
#endif
                            plist->font = core_font;
                            plist->pointSize = app_font->pointSize;
                            plist->languageCharSet = app_font->langCharset;
                            plist->visibleCharSet = app_font->visibleCharset;
                            plist->usageCount = 0;
                            plist->dynamic = app_font->dynamicRegister;
                            plist->duplicate = FALSE;   /* This is the 1st instance of this font, so it
                                                           cannot be a duplicate */
                            /* add the new font to the end of the registered fonts list */
                            plist->next = NULL;
                            if (f_pLastRegisteredFont && f_RegisteredFonts)
                            {
                                f_pLastRegisteredFont->next = plist;
                                plist->prev = f_pLastRegisteredFont;
                            }
                            else
                            {
                                plist->prev = NULL;
                                f_RegisteredFonts = plist;
                            }
                            f_pLastRegisteredFont = plist;
                            ret_status = OK;
                        }
                        else
                        {
                            APPMGR_ERROR_DBG(("APPMGRRegisterFontEx -> APIRegisterFont failed"));

                            if (allocated_core_font != NULL)
                            {
                                APIFree(allocated_core_font);
                                allocated_core_font = NULL;
                            }
                            APIFree(plist->szFontFaceName);
                            APIFree(plist);
                            plist = NULL;
                        }
                    }
                }
                else
                {
                    APPMGR_ERROR_DBG(("APPMGRRegisterFontEx -> Memory allocation failure for font"));
                    APIFree(plist);
                    plist = NULL;
                }
            }
            else
            {
                APPMGR_ERROR_DBG(("APPMGRRegisterFontEx -> Memory allocation failure for font list creation"));
            }
        }
    }

    APPMGR_EXIT_DBG(("APPMGRRegisterFontEx"));
    return (ret_status);
}

/*****************************************************************************
*
* Function Name :   APPMGRUnRegisterFont
* Description   :   De register already registered font
*                   Called by iTV Engine
*
* Parameters    :   IN  : font - The font to release
*
* Returns       :   OK, ERROR
*
*****************************************************************************/
STATUS APPMGRUnRegisterFont (APP_FONT *app_font)
{
    STATUS status=ERROR;
    REGISTERED_FONT_LIST *plist = f_RegisteredFonts;
	void *core_font_data = NULL;
	UBYTE       *q = NULL;
	UBYTE *temp_str = NULL;


    APPMGR_ENTRY_DBG(("APPMGRUnRegisterFont"));


    if(NULL != app_font)
    {

			/* Convert the passed font name to upper case to match with stored copy*/
			temp_str = APIMalloc(strlen((char *)app_font->fontName)+1);

			if(temp_str != NULL)
			{
			
				strcpy((char *)temp_str, (char *)app_font->fontName);
				 q = (UBYTE *)temp_str;

				while (q && *q)
				{
					*q = (UBYTE)toupper(*q);
					q++;
				}

				/* find the font in the registered fonts list and remove it */
				while (plist != NULL)
				{
					switch(app_font->font_type)
					{

						case TYPE_FFS_FONT:
							if((plist->font->font_ptr.ffs_font) != NULL)
							core_font_data = (void*)plist->font->font_ptr.ffs_font->ffs;
							break;

						case TYPE_PANORAMA_FONT:
							if((plist->font->font_ptr.pano_font) != NULL)
							core_font_data = (void*)plist->font->font_ptr.pano_font->font;
							break;

						case TYPE_FFS_EXT_FONT:
							if((plist->font->font_ptr.ffs_ext_font) != NULL)
							core_font_data = (void*)plist->font->font_ptr.ffs_ext_font->ffs;
							break;

						case TYPE_PANORAMA_EXT_FONT:
							if((plist->font->font_ptr.pano_font_ext) != NULL)
							core_font_data = (void*)plist->font->font_ptr.pano_font_ext->font;
							break;

						default:
							if((plist->font->font_ptr.generic_font) != NULL)
							core_font_data = plist->font->font_ptr.generic_font;
							break;

					}

					if ((plist->font == app_font->coreFont)||((core_font_data == app_font->coreFontData) && (plist->szFontFaceName)
						&& !strcmp((char *)plist->szFontFaceName, (char *)(temp_str))&& (plist->languageCharSet == app_font->langCharset)))
				    {
						APPMGR_DBG(("APPMGRUnRegisterFont -> found font..."));


						status = APIDavinci_UnregisterFont(plist->font);

						if(status == OK)
							{
								unRegisterFontFromCore(plist);
								status = APPMGRReleaseFont(plist->font);
							}
						break;
				    }
				    plist = plist->next;
					core_font_data = NULL;
				}
				APIFree(temp_str);
			}
			else
			{
				APPMGR_DBG(("APPMGRUnRegisterFont -> malloc failed"));
			}

    }
    APPMGR_DBG(("APPMGRUnRegisterFont -> status = %d", status));

    APPMGR_EXIT_DBG(("APPMGRUnRegisterFont"));

    return status;
}

#ifdef ITV_EXCLUSIVE_FONT
/*****************************************************************************
*
* Function Name :   APPMGRRemoveStaticFont
* Description   :   Removes static font's node from Appmanager and delinks the
*                   node from graphics list. 
*
* Parameters    :   IN  : name - Font name
*
* Returns       :   OK, ERROR
*
*****************************************************************************/
STATUS APPMGRRemoveStaticFont(UBYTE *name)
{
	STATUS status = ERROR;
	REGISTERED_FONT_LIST *plist = f_RegisteredFonts;
	char *ucasename = NULL;
	ULONG len = 0; 
	ULONG i = 0;

    APPMGR_ENTRY_DBG(("APPMGRRemoveStaticFont"));
	if(name)
	{
		len = strlen ((char *)name);
		ucasename = APIMalloc(len + 1);
		if(ucasename)
		{
			while(name[i] != '\0')
			{
				ucasename[i] = toupper(name[i]);
				i++;
			}
			ucasename[i] = '\0';
			
			while (plist != NULL)
		    	{				
				if(plist->dynamic == FALSE && (!strcmp(ucasename, (char *)plist->szFontFaceName)))
				{
					/*Remove from the list*/
					if(plist == f_RegisteredFonts) /*Remove from head*/
					{
						f_RegisteredFonts = plist->next;
					}
					else
					{
						if(plist->next)/*Last node*/
						{
							plist->next->prev = plist->prev;
						}
						plist->prev->next = plist->next;
					}
					
					/* Unlink the font node from graphics */			
					status = APIDavinci_UnLinkFont(plist->font);
					if(status == OK)
					{
						APIUnregisterFont(plist->font);
						APIFree(plist->szFontFaceName);
						APIFree(plist);
					}
					break;
				}
				plist = plist->next;
		   	}
			APIFree(ucasename);
		}
	}
	APPMGR_DBG(("APPMGRRemoveStaticFont status[%d]",status));
	APPMGR_EXIT_DBG(("APPMGRRemoveStaticFont"));
	return status;
}

/*****************************************************************************
*
* Function Name :   APPMGRAddStaticFont
* Description   :   Adds static font's node to Appmanager and links the
*                   node back in graphics list. 
*
* Parameters    :   IN  : client_font - client font
*
* Returns       :   OK, ERROR
*
*****************************************************************************/
STATUS APPMGRAddStaticFont (CLIENT_FONT_EX *client_font)
{
    	STATUS  status = ERROR;
    	STATUS  ret_status = ERROR;	
	UBYTE *p = NULL;
	char *ucasename = NULL;
	ULONG len = 0; 
	ULONG i = 0;	    
    	BOOLEAN     fontCreated = FALSE;
    	ULONG core_font_size  = 0;
    	APP_FONT app_font = {0};
   	CORE_FONT *core_font = NULL;
    	UBYTE *core_font_data = NULL;
	const void* app_font_data = NULL;
	
    	APPMGR_ENTRY_DBG(("APPMGRAddStaticFont"));

   	core_font = client_font->core_font;
    	if (core_font->font_type == TYPE_FFS_FONT)
    	{
    		core_font_data = (UBYTE *)core_font->font_ptr.ffs_font->ffs;
    		core_font_size = core_font->font_ptr.ffs_font->length;
    	}
    	else if (core_font->font_type == TYPE_FFS_EXT_FONT)
    	{
    		core_font_data = (UBYTE *)core_font->font_ptr.ffs_ext_font->ffs;
        	core_font_size = core_font->font_ptr.ffs_ext_font->length;
    	}
    	else
    	{
    		core_font_data = (UBYTE *)core_font->font_ptr.generic_font;
        	core_font_size = 0;
    	}
    	app_font.coreFont        		= core_font;
    	app_font.coreFontData    	= core_font_data;
    	app_font.coreFontSize    	= core_font_size;
    	app_font.fontName        	= client_font->font_face_name;
    	app_font.dynamicRegister 	= client_font->dynamicRegister;
    	app_font.langCharset     	= client_font->charset;
    	app_font.visibleCharset  	= core_font->char_set;
    	app_font.pointSize      		= client_font->point_size;
    	app_font.font_type       		= core_font->font_type;
    	app_font.fontStyle       		= client_font->fontStyle;
    	app_font.fontFamily      		= client_font->fontFamily;

	APPMGR_DBG(("APPMGRAddStaticFont -> fontName = [%s] pointSize[%d] dynamic[%d]  font_type[%d]", app_font.fontName,app_font.pointSize,app_font.dynamicRegister, app_font.font_type));
	
    	if (((app_font.coreFont!=NULL) || ((app_font.coreFontData!=NULL) && (app_font.coreFontSize!=0)))
        && app_font.fontName!= NULL && *(app_font.fontName))
    	{
		REGISTERED_FONT_LIST *plist = f_RegisteredFonts;
		
		/* Convert the passed font name to upper case to match with stored copy*/
		len = strlen((char *)app_font.fontName);
		ucasename = APIMalloc(len + 1);
		if( ucasename )
		{
			while(app_font.fontName[i] != '\0')
			{
				ucasename[i] = toupper((char)app_font.fontName[i]); 
				i++;
			}
			ucasename[i] = '\0';
			
			while (plist != NULL)
		    	{
				switch(app_font.font_type)
				{
					case TYPE_FFS_FONT:
						if((plist->font->font_ptr.ffs_font != NULL) && (app_font.coreFont->font_ptr.ffs_font != NULL))
						{
							core_font_data = (UBYTE*)plist->font->font_ptr.ffs_font->ffs;
							app_font_data = app_font.coreFont->font_ptr.ffs_font->ffs;
						}
						break;
					case TYPE_PANORAMA_FONT:
						if((plist->font->font_ptr.pano_font != NULL) && (app_font.coreFont->font_ptr.pano_font != NULL))
						{
							core_font_data = (UBYTE*)plist->font->font_ptr.pano_font->font;
							app_font_data = app_font.coreFont->font_ptr.pano_font->font;
						}
						break;
					case TYPE_FFS_EXT_FONT:
						if((plist->font->font_ptr.ffs_ext_font != NULL) && (app_font.coreFont->font_ptr.ffs_ext_font != NULL))
						{
							core_font_data = (UBYTE*)plist->font->font_ptr.ffs_ext_font->ffs;
							app_font_data = app_font.coreFont->font_ptr.ffs_ext_font->ffs;
						}
						break;
					case TYPE_PANORAMA_EXT_FONT:
						if((plist->font->font_ptr.pano_font_ext != NULL) && (app_font.coreFont->font_ptr.pano_font_ext != NULL))
						{
							core_font_data = (UBYTE*)plist->font->font_ptr.pano_font_ext->font;
							app_font_data = app_font.coreFont->font_ptr.pano_font_ext->font;
						}
						break;
					default:
						if((plist->font->font_ptr.generic_font != NULL) && (app_font.coreFont->font_ptr.generic_font != NULL))
						{
							core_font_data = (UBYTE*)plist->font->font_ptr.generic_font;
							app_font_data = app_font.coreFont->font_ptr.generic_font;
						}
						break;
				}
			 	/* Check that the font isn't already registered */
		        	if ((core_font_data == app_font_data) && plist->szFontFaceName && !strcmp((char *)plist->szFontFaceName, (char *)(ucasename))  && (app_font.langCharset==plist->languageCharSet))
		        	{
		        		APPMGR_DBG(("APPMGRAddStaticFont -> Font is already registered"));
		            		/* already registered - not an error though */
					ret_status = OK;
		            		break; /* out of the while loop */
		       	}
		        	plist = plist->next;
			 	core_font_data = NULL;
		    	}
		    	APIFree(ucasename);
		}
		else
		{
			APPMGR_DBG(("APPMGRAddStaticFont -> malloc failed!!!!"));
		}

		/* Create new node, font not already registered */
        	if (plist == NULL) 
	        {
	            plist = APIMalloc(sizeof(REGISTERED_FONT_LIST));
	            if (plist != NULL)
	            {
	                plist->szFontFaceName = APIMalloc(strlen((char *)app_font.fontName)+1);
	                if (plist->szFontFaceName != NULL)
	                {
	                    if (app_font.coreFont == NULL)
	                    {                        
	                        APPMGR_ERROR_DBG(("APPMGRAddStaticFont -> app_font->coreFont is NULL"));
	                        APIFree(plist->szFontFaceName);
	                        APIFree(plist);
	                        plist = NULL;
	                    }
	                    else
	                    {
	                        core_font = app_font.coreFont;
	                        fontCreated = TRUE;
	                    }
						
	                    if (fontCreated)
	                    {
	                    	status = OK;
	            			status = APIRegisterFont(core_font);
	                        /* Linking the font node back in graphics */
							status = APIDavinci_LinkFont(core_font);
					
	                        	if (status == OK)
	                        	{
	                            	APPMGR_DBG(("APPMGRAddStaticFont -> APIDavinci_RegisterFontEx successful !!!"));
	                            	strcpy((char *)plist->szFontFaceName, (char *)app_font.fontName);
                        
	                            	/* convert face name to upper case */
	                            	p = (UBYTE *)plist->szFontFaceName;
	                            	while (p && *p)
	                            	{
	                               		*p = (UBYTE)toupper(*p);
	                                		p++;
	                            	}
	                           		plist->font = core_font;
	                            	plist->pointSize = app_font.pointSize;
	                            	plist->languageCharSet = app_font.langCharset;
	                            	plist->visibleCharSet = app_font.visibleCharset;
	                            	plist->usageCount = 0;
	                            	plist->dynamic = app_font.dynamicRegister;
	                            	plist->duplicate = FALSE;   /* This is the 1st instance of this font, so it cannot be a duplicate */
	                            	/* Add the new font to the end of the registered fonts list */
	                            	plist->next = NULL;
	                            	if (f_pLastRegisteredFont && f_RegisteredFonts)
	                            	{
	                                		f_pLastRegisteredFont->next = plist;
	                                		plist->prev = f_pLastRegisteredFont;
	                            	}
	                            	else
	                            	{
	                                		plist->prev = NULL;
	                                		f_RegisteredFonts = plist;
	                            	}
	                            	f_pLastRegisteredFont = plist;
	                            	ret_status = OK;
	                        	}
	                        	else
	                        	{
	                            	APPMGR_ERROR_DBG(("APPMGRAddStaticFont -> APIRegisterFont failed"));
	                            	APIFree(plist->szFontFaceName);
	                            	APIFree(plist);
	                            	plist = NULL;
	                        	}
	                    }
	                }
	                else
	                {
	                    APPMGR_ERROR_DBG(("APPMGRAddStaticFont -> Memory allocation failure for font"));
	                    APIFree(plist);
	                    plist = NULL;
	                }
	            }
	            else
	            {
	                APPMGR_ERROR_DBG(("APPMGRAddStaticFont -> Memory allocation failure for font list creation"));
	            }
	        }
    	}
	APPMGR_DBG(("APPMGRAddStaticFont status[%d]",ret_status));
    	APPMGR_EXIT_DBG(("APPMGRAddStaticFont"));
    	return ret_status;
}
#endif /* ITV_EXCLUSIVE_FONT */


