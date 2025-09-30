/*****************************************************************************
*  Copyright (c) 1997-2000  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  NDS Browser
*  Task/Module Name    :  Dynamic Font Manager
*  File Name           :  fontman.c
*  Author              :  Steve Taylor
*
*  Description         :  This module handles register/unregistering fonts,
*                      :  and requests for fonts.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.58.1.0  $$Author:   sujayb  $$Date:   Feb 09 2007 10:25:10  $
*
******************************************************************************/

#include <string.h> /* for strcmp */
#include <ctype.h> /* for toupper */
#include <stdlib.h> /* for abs */

#include "brow_cfg.h"

#include "type.h"
#if API >= 40
#include "xtvtypes.h"
#endif
#include "apitype.h"
#include "apiofs.h"
#include "apigui.h"
#include "api_ieng.h"

#include "jsapi.h"

#include "brow_lib.h"

#include "frame.h"
#include "browser.h"
#include "contobj.h"
#include "fontman.h"
#include "htmlpars.h"
#include "htmltext.h"

#include "device.h"
#include "apisvm.h"
#include "apisienq.h"
#include "appmgr.h"

/* Font registration */
typedef struct tagDownloadedFont_List
{
    CONTENT_OBJ *content_obj;
    struct tagDownloadedFont_List *next;
} DOWNLOADED_FONT_LIST;

static DOWNLOADED_FONT_LIST *f_DownloadedFonts = NULL;

#ifdef FFS_SUPPORTED
#define SRC_IS_FFS_FILE(filename)  (strstr((char *)filename, ".T2K") || strstr((char *)filename, ".t2k") || \
									strstr((char *)filename, ".TTF") || strstr((char *)filename, ".ttf") || \
									strstr((char *)filename, ".FFS") || strstr((char *)filename, ".ffs"))
#define MAX_FFS_FACE_NAME   (80)
static STATUS Fontman_RegisterDownloadedFFSFont(FRAME *frame, CONTENT_OBJ *fontobj);
#endif

/*****************************************************************************
*
* Function Name :   CalculateFontLineSpacing
* Description   :   Calculate font line spacing, given font format
*
* Parameters    :   Font format
* Changes       :
* Returns       :   Font line spacing
*
*****************************************************************************/
UBYTE CalculateFontLineSpacing(FONT_FORMAT_TRUECOLOUR *pFontFormat)
{
    UBYTE ret=0;

    if (pFontFormat && pFontFormat->core_font)
    {
        if (pFontFormat->core_font->font_type == TYPE_BM_FONT)
        {
            /* SteveT: bit of a hack at the mo'... */
            ret = (UBYTE)((pFontFormat->core_font->font_ptr.bm_font->lines * 12)/ 10);
        }
        else if (pFontFormat->core_font->font_type == TYPE_DOUBLE_BYTE_BM_FONT)
        {
            /* SteveT: bit of a hack at the mo'... */
            if (pFontFormat->core_font->font_ptr.unicode_bm_font->bm_font_page[0])
            {
                ret = (UBYTE)((pFontFormat->core_font->font_ptr.unicode_bm_font->bm_font_page[0]->lines * 12)/ 10);
            }
            else
            {
                ret = (UBYTE)((pFontFormat->point_size * 13)/ 10);
            }
        }
        else
        {
            /* SteveT: bit of a hack at the mo'... */
            ret = (UBYTE)((pFontFormat->point_size * 13)/ 10);
        }
    }

    return (ret);
}

/*****************************************************************************
*
* Function Name :   Fontman_LoadFont
* Description   :   Load a font from the OFS
*
* Parameters    :   Current frame and source URL
* Changes       :
* Returns       :   status
*
*****************************************************************************/
STATUS Fontman_LoadFont(FRAME *frame, UBYTE *src)
{
    STATUS status=OK;
    BOOLEAN bFoundFont=FALSE;
	UBYTE full_name[MAX_HREF+1];

#if defined(FFS_SUPPORTED)
    if (frame)
    {
        DOWNLOADED_FONT_LIST *plist = f_DownloadedFonts;

		ResolveURL(frame, src, full_name);

        /* check to see whether we already have this font registered (by checking the font URL) */
        while (plist)
        {
            if (plist->content_obj)
            {
                if (!strcmp((char *)full_name, (char *)plist->content_obj->szSrc))
                {
                    bFoundFont = TRUE;
                    break; /* out of the while loop */
                }
            }
            plist = plist->next;
        }

        if (!bFoundFont)
        {
		    if (SRC_IS_FFS_FILE(src))
		    {
			    CONTENT_OBJ *content_obj;

			    content_obj = RequestContentObject(full_name, CT_DOWNLOADEDFONT);
			    if (content_obj!=NULL) /* have actually found reference */
			    {
				    content_obj->frame = frame;
				    status = STATUS_DEFER_DEFAULT; /* continue decoding HTML later */
			    }
		    }
        }
    }
#endif /* defined(FFS_SUPPORTED)*/

    return (status);
}

/*****************************************************************************
*
* Function Name :   Fontman_RegisterDownloadedFont
* Description   :   Register a font loaded from the OFS
*
* Parameters    :   Current frame and font content object
* Changes       :
* Returns       :   status
*
*****************************************************************************/
STATUS Fontman_RegisterDownloadedFont(FRAME *frame, CONTENT_OBJ *fontobj)
{
	STATUS status=ERROR;

	if (frame && fontobj && fontobj->szSrc)
	{
#ifdef FFS_SUPPORTED
		if (SRC_IS_FFS_FILE(fontobj->szSrc))
		{
			status = Fontman_RegisterDownloadedFFSFont(frame, fontobj);
			return (status);
		}
#endif
	}

	return(status);
}

#ifdef FFS_SUPPORTED
/*****************************************************************************
*
* Function Name :   Fontman_RegisterDownloadedFFSFont
* Description   :   Register a FFS font loaded from the OFS
*
* Parameters    :   Current frame and font content object
* Changes       :
* Returns       :   status
*
*****************************************************************************/
static STATUS Fontman_RegisterDownloadedFFSFont(FRAME *frame, CONTENT_OBJ *fontobj)
{
    STATUS  status = ERROR;
    BOOLEAN registeredFont=FALSE;
    UBYTE   FaceName[MAX_FFS_FACE_NAME];
    UBYTE   *pFName=NULL;
	USHORT	name_len = 0;

#if defined(OUTPUT_FONT_INFO) && defined(OUTPUT_DEBUG_INFO)
    DEBUG_OutputDebugString("Fontman_RegisterDownloadedFFSFont(%s, %s) %s\n", (frame ? (char *)frame->szSrc : "NULL"), (fontobj ? (char *)fontobj->szSrc : "NULL"), ((fontobj && fontobj->data_available) ? "" : "NOT FOUND"));
#endif

    if (frame && fontobj && fontobj->data_available)
    {
	    SplitURL(fontobj->szSrc, NULL, NULL, NULL, NULL, &pFName, NULL, NULL);
		/* We now have the pathname of the font - strip any directories and extensions to give the font name */
		if (pFName)
		{
			UBYTE *p = pFName;
			UBYTE *q;
			while ((q = (UBYTE *)strchr((char *)p, (int)'/')) != NULL)
			{
				p = q+1;
			}
			q = (UBYTE *)strchr((char *)p, (int)'.');
			if (q)
			{
				*q = '\0';
			}

			APIStrLen( p, &name_len );
			if ( name_len < MAX_FFS_FACE_NAME )
			{
				APIStrCpy(FaceName, p);
				status = OK;
			}
            BROWSER_free(pFName);
		}
		else
		{
			APIStrLen( fontobj->szSrc, &name_len );
			if ( name_len < MAX_FFS_FACE_NAME )
			{
				APIStrCpy(FaceName, fontobj->szSrc);
				status = OK;
			}
		}

		if ( status == OK )
		{
			/* Register with App Manager (for subsequent font lookup) */
			status = APPMGRRegisterFont(NULL,
										fontobj->data,
										fontobj->size,
										(UBYTE *)FaceName,
										TRUE,
										GetCurrentCharset(),    /* Assume language charset and visible charset are the same */
										GetCurrentCharset(),
										0, /* point size */
										TYPE_FFS_FONT);
			if (status == OK)
			{
				/* Fill in the linked list of downloaded fonts, so that this font
				   can be unregistered and free'd */
				DOWNLOADED_FONT_LIST *plist;
				/* Create a new list element */
				plist = BROWSER_malloc (sizeof(DOWNLOADED_FONT_LIST));
				if (plist != NULL)
				{
					/* Fill it in */
					plist->content_obj = fontobj;
					/* Link it to the head of the list */
					plist->next = f_DownloadedFonts;
					f_DownloadedFonts = plist;
					registeredFont=TRUE;
				}
				else
				{
					Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"Fontman_RegisterDownloadedFFSFont plist");
				}
			}
			else
			{
	#if defined(OUTPUT_FONT_INFO) && defined(OUTPUT_DEBUG_INFO)
				DEBUG_OutputDebugString("Fontman_RegisterDownloadedFFSFont: APPMGRRegisterFont(...) returned 0x%X\n",status);
	#endif
			}

			if (!registeredFont)
			{
				/* Failed to register the font with the App Manager, so free it as we
				   can't use it. */
				FreeContentObject(fontobj);
				fontobj = NULL;
			}
		} else {
			Browser_ReportError(ERROR_UNKNOWN, (UBYTE*)"Fontman_RegisterDownloadedFFSFont() font name too long");
		}
    }

    /* continue decoding the HTML in the frame */
    TriggerHTML(frame);

    return(OK);
}
#endif /* FFS_SUPPORTED */


/*****************************************************************************
*
* Function Name :   Fontman_UnregisterAllDownloadedFonts
* Description   :   Unregister all fonts loaded from the OFS
*
* Parameters    :   None
* Changes       :
* Returns       :
*
*****************************************************************************/
void Fontman_UnregisterAllDownloadedFonts(void)
{
    DOWNLOADED_FONT_LIST *plist = f_DownloadedFonts;
    DOWNLOADED_FONT_LIST *next_plist;

    /* Free the OFS objects associated with the downloaded fonts and
       delete the linked list elements as we go. */
    while (plist)
    {
        next_plist = plist->next;
        if (plist->content_obj != NULL)
        {
            FreeContentObject(plist->content_obj);
            plist->content_obj = NULL;
        }
        BROWSER_free(plist);
        plist = next_plist;
    }
    f_DownloadedFonts = NULL;
    /* Now free any dynamic fonts created within the app manager */
    APPMGRUnregisterAllDynamicFonts();
}

