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
*  Task/Module Name    :  Background Image Handler
*  File Name           :  bg_image.h
*  Author              :  Steve Taylor
*
*  Description         :
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.47.2.2  $$Author:   sreenathr  $$Date:   Jun 22 2007 14:18:54  $
*
******************************************************************************/
#include <string.h>
#include <stdlib.h>

#include "brow_cfg.h"

#include "type.h"
#if API >= 40
#include "xtvtypes.h"
#endif
#include "apitype.h"

#include "device.h"

#ifdef BGIMAGES_SUPPORTED
#include "apigfx.h"
#endif
#include "apiofs.h"
#include "apigui.h"
#include "apigui32.h"

#include "apisvm.h"
#include "apisienq.h"
#include "appmgr.h"



#include "jsapi.h"

#include "api_ieng.h"

#include "contobj.h"
#include "frame.h"
#include "browser.h"
#include "htmltag.h"
#include "image.h"
#include "iframe.h"
#include "bg_image.h"
#include "bpalette.h"
#include "css.h"
#include "actobj.h"
#ifdef FORMS_INCLUDED
#include "form.h"
#endif
#include "table.h"
#include "htmlpars.h"
#include "video.h"



/* No video scale keyword for TV URIs */
#define TV_BG_NOVIDEOSCALE_KEYWORD      ("NOVIDEOSCALE")

#ifdef STILLPLANE_SUPPORTED
static UBYTE f_szIFrameFilename[MAX_HREF + 1]={0};
static BOOLEAN f_bBGIframeIsValid = FALSE;
#endif
static USHORT f_SavedX=0;
static USHORT f_SavedY=0;
static USHORT f_SavedWidth=0;
static USHORT f_SavedHeight=0;

#ifdef BGIMAGES_SUPPORTED
static IMAGE_TYPE image_background_type=0;

static STATUS TileBackgroundImage(FRAME *frame, CONTENT_OBJ *imgobj, BITMAP_TYPE bmtype);
static STATUS TileBitmap(USHORT image_width, USHORT image_height, USHORT x_start, USHORT y_start, USHORT width, USHORT height, CONTENT_OBJ *imgobj);

#endif /* BGIMAGES_SUPPORTED */

/*****************************************************************************
*
* Function Name :   BgImage_ReLoadBackgroundImage
* Description   :   Request that the background image be reloaded.
*
* Parameters    :   frame, background image URL
* Changes       :
* Returns       :
*
*****************************************************************************/
STATUS BgImage_ReLoadBackgroundImage(FRAME *frame, UBYTE *bg_url)
{
#ifdef STILLPLANE_SUPPORTED
    STATUS status = ILLEGAL_PARAMETER;

	if ( (frame != NULL) && ( bg_url != NULL ) )
	{
		if ( frame->parent == NULL )
		{
            /* CQ40105 WG : Only allow a background image to be loaded if we are
               already showing an I-frame or if we have full screen video showing */
			if ((frame->background == (UBYTE)TT_IFRAMEIMAGE) || Video_IsShowingFullScreen())
			{
		        UBYTE full_name[MAX_HREF+1];
		        CONTENT_OBJ *content_obj;

		        ResolveURL(frame, bg_url, full_name);

				status = ERROR;

				if (SRC_IS_MPEG_FILE(full_name))
				{
					content_obj = RequestContentObject(full_name, CT_BG_IMAGE);
					if (content_obj != NULL)
					{
					    content_obj->frame = frame;
						status = OK;
					}
				}
			}
#ifdef REPORT_WARNINGS
            else
            {
				Browser_ReportWarning("Failing attempt to load background image. Frame must have a background image or be showing full screen video.\n");
			}
#endif
		}
#ifdef REPORT_WARNINGS
        else
        {
			Browser_ReportWarning("Failing attempt to load background image. Frame is not a top-level frame.\n");
		}
#endif
	}
#else /* STILLPLANE_SUPPORTED */
	STATUS status = OK;
#endif

	return status;
}

/*****************************************************************************
*
* Function Name :   BgImage_LoadBackgroundImage
* Description   :   Request that the background image be loaded.
*                   If the image is not TV:, hide the video plane.
*
* Parameters    :   frame, background image URL
* Changes       :
* Returns       :
*
*****************************************************************************/
STATUS BgImage_LoadBackgroundImage(FRAME *frame, UBYTE *bg_url)
{
    STATUS status = OK;
    BOOLEAN bLoad = FALSE;

    if (frame)
    {
        UBYTE full_name[MAX_HREF+1];
        CONTENT_OBJ *content_obj;
		URL_SCHEME_TYPE url_type;

        ResolveURL(frame, bg_url, full_name);

		APIGetURLSchemeType(full_name, &url_type);

        if (url_type == URL_SCHEME_TV)
        {
            status = BgImage_SetTvBackground(frame, bg_url, TRUE);

            frame->bg_colour = TRANSP_COLOUR_INDEX;
            SetTextColours(frame->text_colour, frame->link_colour, frame->alink_colour, frame->bg_colour);
            ClearPage(TRANSP_COLOUR_INDEX, FALSE);
        }
	    else if (g_bKeepOriginalStillPlaneImage)
	    {
#ifdef STILLPLANE_SUPPORTED
        /* Clear the page to transparent so the I-Frame shows through */
            if (Video_IsShowingFullScreen())
            {
                Video_Hide(NULL);
            }
			frame->bg_colour = TRANSP_COLOUR_INDEX;
			SetTextColours(frame->text_colour, frame->link_colour, frame->alink_colour, frame->bg_colour);
    		ClearPage(TRANSP_COLOUR_INDEX, FALSE);
#endif
	    }
        else if (SRC_IS_MPEG_FILE(full_name))
        {
            /* Check whether full screen video is showing */
            if (Video_IsShowingFullScreen())
            {
                /* If this is the top level frame */
                if (frame->parent == NULL)
                {
                    /* Hide the video ready for displaying the iframe */
                    Video_Hide(NULL);
                }
                /* Otherwise we cannot draw a background iFrame in a child frame
                   when showing full screen video because the image would be rendered
                   on the still plane which is behind the video plane */
                else
                {
#ifdef REPORT_WARNINGS
                    /* Output a warning and return */
                    Browser_ReportWarning("Unable to draw background images of type .mpg when showing full screen video.\n");
#endif
                    return status;
                }
            }

#ifdef STILLPLANE_SUPPORTED
            /* Check that we haven't already decoded this I-Frame */
            if (f_bBGIframeIsValid && f_szIFrameFilename[0] && (!strcmp((char *)full_name, (char *)f_szIFrameFilename)))
            {
                IFrame_ShowStillPlane();
			    /* Clear the page to transparent so the I-Frame shows through */
			    frame->bg_colour = TRANSP_COLOUR_INDEX;
			    SetTextColours(frame->text_colour, frame->link_colour, frame->alink_colour, frame->bg_colour);
			    ClearPage(TRANSP_COLOUR_INDEX, FALSE);

				/* CQ17598 WG : Ensure that we flag this frame has an I-frame background */
                frame->background = (UBYTE)TT_IFRAMEIMAGE;
            }
            /* Check the size and position of the iFrame and flag to load if OK
               CQ78172: If this is the top level frame, we'll be displaying the iFrame full
               screen, so there's no need to check the size or position. */
            else if ((frame->parent == NULL)
                    || (IFrame_ValidateSize(frame->rect.width, frame->rect.height)
                        && IFrame_ValidatePos(frame->rect.x_start, frame->rect.y_start)))
            {
				/* Clear the page to transparent so the I-Frame shows through */
				frame->bg_colour = TRANSP_COLOUR_INDEX;
				SetTextColours(frame->text_colour, frame->link_colour, frame->alink_colour, frame->bg_colour);
				ClearPage(TRANSP_COLOUR_INDEX, FALSE);
                bLoad = TRUE;
		    }
            /* Otherwise clear the page with the frame background colour */
            else
#endif
            {
                ClearPage(frame->bg_colour, FALSE);
            }
        }
        /* Clear the page with the frame background colour and
           hide any full screen video */
        else
        {
            ClearPage(frame->bg_colour, FALSE);
            if (Video_IsShowingFullScreen())
            {
                Video_Hide(NULL);
            }
        }

        /* If we need to load the background image */
        if (bLoad)
        {
            content_obj = RequestContentObject(full_name, CT_BG_IMAGE);
            if (content_obj != NULL)
            {
                content_obj->frame = frame;

                /* continue decoding HTML later */
                status = STATUS_DEFER_DEFAULT;
            }
        }
        else
        {
			APPMGRRestoreUserMuteStatusIfRequired();
		}
    }

    return(status);
}


/*****************************************************************************
*
* Function Name :   BgImage_LoadTableBackgroundImage
* Description   :   Request that the table background image be loaded.
*
* Parameters    :   frame, background image URL
* Changes       :
* Returns       :
*
*****************************************************************************/
STATUS BgImage_LoadTableBackgroundImage(FRAME *frame, UBYTE *bg_url, USHORT width, USHORT height)
{
    STATUS status = OK;

#ifdef STILLPLANE_SUPPORTED
    if (frame)
    {
        UBYTE full_name[MAX_HREF+1];
        CONTENT_OBJ *content_obj = NULL;
        BOOLEAN bLoad = FALSE;

        ResolveURL(frame, bg_url, full_name);

        if (SRC_IS_MPEG_FILE(full_name))
        {
            if (Video_IsShowingFullScreen())
            {
#ifdef REPORT_WARNINGS
                Browser_ReportWarning("Unable to draw background images of type .mpg when showing full screen video.\n");
#endif
            }
            else
            {
                USHORT current_x, current_y;
                if (GetCurrentIFramePosition(&current_x, &current_y, IFRAME_IMAGE_X_ALIGNMENT, IFRAME_IMAGE_Y_ALIGNMENT)==OK)
                {
                    if (IFrame_ValidatePos(current_x, current_y))
                    {
                        f_SavedX = current_x;
                        f_SavedY = current_y;
                        f_SavedWidth = width;
                        f_SavedHeight = height;
                        bLoad = TRUE;
                    }
                }
            }
        }

        if (bLoad)
        {
            content_obj = RequestContentObject(full_name, CT_TABLE_IMAGE);
            if (content_obj!=NULL) /* have actually found reference */
            {
                content_obj->frame = frame;
                status = STATUS_DEFER_DEFAULT; /* continue decoding HTML later */
            }
        }
    }
#endif

    return(status);
}

/*****************************************************************************
*
* Function Name :   BgImage_DisplayBackgroundImage
* Description   :   Display the image in the frame background area.
*
* Parameters    :   frame, image
* Changes       :
* Returns       :
*
*****************************************************************************/
STATUS BgImage_DisplayBackgroundImage(FRAME *frame, CONTENT_OBJ *imgobj)
{
    STATUS status=ERROR;

    if (frame && imgobj)
    {
		if (imgobj->data != NULL)
		{
			BITMAP_TYPE bmtype = Image_GetBitmapType(imgobj);

			if (bmtype==BM_MPEGIFRAME)
			{
                if (imgobj->content_type == CT_BG_IMAGE)
                {
				    if (!frame->parent)
				    {
					    /* Draw still image full screen */
					    status = IFrame_DisplayIFrameImage(imgobj, g_AreaXStart, 0, 0, 0, 0);
				    }
				    else
				    {
					    /* Draw still image in frame */
					    status = IFrame_DisplayIFrameImage(imgobj, frame->rect.x_start, frame->rect.y_start, 0, 0, 0);
				    }
                }
                else
                {
                    /* Draw still image behind the table (well actually, just draw it starting at the current position and pray!) */
                    status = IFrame_DisplayIFrameImage(imgobj, f_SavedX, f_SavedY, f_SavedWidth, f_SavedHeight, 0);
                }

				if (status==OK)
				{
#ifdef STILLPLANE_SUPPORTED
					/* Save the I-Frame filename so we can choose not to redraw the same file - to save time */
					strcpy((char *)f_szIFrameFilename, (char *)imgobj->szSrc);
					f_bBGIframeIsValid = TRUE;
					frame->background = (UBYTE)TT_IFRAMEIMAGE;
#endif
					/* Defer decoding HTML until the I-Frame has been decoded and rendered */
					status = STATUS_DEFER_DEFAULT;
				}
				else
				{
					/* Invalidate the last background I-Frame filename */
					BgImage_InvalidateLastBgImage(TRUE);
				}
			}
			else
			{
#ifdef BGIMAGES_SUPPORTED
				status = TileBackgroundImage(frame, imgobj, bmtype);
#endif
			}
		}
		else
		{
			FreeContentObject (imgobj);	/* JamesW, the CORE has told us that it couldn't load the image data. So free the request. */
            imgobj = NULL;
		}
    }

    if ((status!=OK) && (status!=STATUS_DEFER_DEFAULT))
    {
        /* continue decoding the HTML in the frame */
        TriggerHTML(frame);
    }

    return(OK);
}

#ifdef BGIMAGES_SUPPORTED
/*****************************************************************************
*
* Function Name :   TileBackgroundImage
* Description   :   Tile the image in the frame background area.
*
* Parameters    :   frame, image
* Changes       :
* Returns       :
*
*****************************************************************************/
static STATUS TileBackgroundImage(FRAME *frame, CONTENT_OBJ *imgobj, BITMAP_TYPE bmtype)
{
    STATUS status=OK;
    USHORT width=0, height=0;
	BOOLEAN bRedrawHourglass=FALSE;

    if (bmtype==BM_PNG)
    {
#ifdef PNG_SUPPORTED
        APIGetImageSize( imgobj->data, imgobj->size, &width, &height );
#endif
    }
    else if (bmtype==BM_GIF)
    {
#ifdef GIF_SUPPORTED
        APIGetImageSize( imgobj->data, imgobj->size, &width, &height );
#endif
    }
    else
    {
        status = ERROR;
    }

    if ((status == OK) && (width!=0) && (height!=0) && (width<=(frame->rect.width)) && (height<=(frame->rect.height)))
    {
		/* CQ2218: Show hourglass only during object load time */
		if (APPMGRIsHourGlassVisible())
		{
			if (APPMGRHideHourGlassArea(frame->rect.x_start, frame->rect.y_start,
										imgobj->frame->rect.width, imgobj->frame->rect.height)==OK)
			{
				bRedrawHourglass=TRUE;
			}
		}

        /* Draw the image in the top left of the area */
        status = Image_DrawBitmap(tarea, imgobj, frame->rect.x_start, frame->rect.y_start, width, height, 0);
        if (status!=OK)
        {
            FreeContentObject(imgobj);
            imgobj = NULL;
            /* continue decoding the HTML in the frame */
            status = STATUS_CONTINUE;
        }
		else
		{
			TileBitmap(width, height, imgobj->frame->rect.x_start, imgobj->frame->rect.y_start,
						imgobj->frame->rect.width, imgobj->frame->rect.height, imgobj);
			FreeContentObject( imgobj );
		}

		/* CQ2218: Show hourglass only during object load time */
		if (bRedrawHourglass)
		{
			Browser_ShowHourGlass(TRUE);
		}

		if (status==OK)
		{
			/* continue decoding the HTML in the frame */
			TriggerHTML( frame );
		}
    }

    return(status);
}

/*****************************************************************************
*
* Function Name :   TileBitmap
* Description   :   Tile the image in the given area starting at the required coords
*
* Parameters    :   image width, image height, start x coord, start y coord, area width, area height, image
* Changes       :
* Returns       :
*
*****************************************************************************/
static STATUS TileBitmap(USHORT image_width, USHORT image_height, USHORT x_start, USHORT y_start, USHORT width, USHORT height, CONTENT_OBJ *imgobj)
{
   USHORT x,y;
   USHORT copy_width;
   USHORT copy_height;

   copy_width=((width-image_width)>image_width ? image_width : (width-image_width));

   /* blit the image across the width in increasing larger blocks */
   for (x = image_width; x<width; )
   {
      APICopyPixels(tarea, x_start, y_start, copy_width, image_height, tarea, (USHORT)(x + x_start), y_start);
      x+=copy_width;
      if((width - x)>(copy_width*2)) /* increase the copy width by a factor of 2 */
      {
         copy_width*=2;
      }
      else if ((width - x)<copy_width) /* decrease the copy width to the remaining space */
      {
         copy_width=(width-x);
      }
   }

   copy_height=((height-image_height)>image_height ? image_height : (height-image_height));

   /* now blit the whole width down the remaining height */
   for (y = image_height; y<height; )
   {
      APICopyPixels(tarea, x_start, y_start, width, copy_height, tarea, x_start, (USHORT)(y + y_start));
      y+=copy_height;
      if((height - y)>(copy_height*2)) /* increase the copy height by a factor of 2 */
      {
         copy_height*=2;
      }
      else if ((height - y)<copy_height) /* decrease the copy height to the remaining space */
      {
         copy_height=(height-y);
      }
   }

   return OK;
}
#endif /* BGIMAGES_SUPPORTED */

/*****************************************************************************
*
* Function Name :   BgImage_ReloadBgIframe
* Description   :   Reloads the image if there is an I-Frame image on the Still plane
*					which has been invalidated by a further small I-Frame image in a frame.
*
* Parameters    :
* Changes       :
* Returns       :
*
*****************************************************************************/
void BgImage_ReloadBgIframe(void)
{
#ifdef STILLPLANE_SUPPORTED
	if (!f_bBGIframeIsValid && (f_szIFrameFilename[0]!=0))
	{
		BgImage_LoadBackgroundImage(g_TopFrame, f_szIFrameFilename);
	}
#endif
}

/*****************************************************************************
*
* Function Name :   BgImage_InvalidateLastBgImage
* Description   :   Invalidate the last background filename as it has been corrupted
*
* Parameters    :
* Changes       :
* Returns       :
*
*****************************************************************************/
void BgImage_InvalidateLastBgImage(BOOLEAN bForgetFilename)
{
#ifdef STILLPLANE_SUPPORTED
    /* invalidate the last background image as it has been corrupted */
    f_bBGIframeIsValid = FALSE;
	if (bForgetFilename)
	{
		f_szIFrameFilename[0] = '\0';
	}
#endif
}

/*****************************************************************************
*
* Function Name : BgImage_GetBackgroundImageSrc
* Description   : Gets the URI of the current background image.  This will
*                 return an empty string if no background image exists.
*
* Parameters    :
* Changes       :
* Returns       : Background image URI string
*
*****************************************************************************/
UBYTE *BgImage_GetBackgroundImageSrc(void)
{
    return f_szIFrameFilename;
}

/*****************************************************************************
*
* Function Name : BgImage_SetTvBackground
* Description   : Sets a TV: background for a given frame
*
* Arguments     : IN: frame     - Pointer to the frame that will have its
*                                 background set to TV.
*                 IN: tvUri     - Pointer to the TV URI string. This is used
*                                 to determine whether the TV URI specifies
*                                 no video scaling i.e. "tv:novideoscale"
*                 IN: bClearOsd - Boolean flag that indicates whether the
*                                 frame's OSD area should be cleared
* Modifies      :
* Returns       : OK if successful
*
*****************************************************************************/
STATUS BgImage_SetTvBackground(FRAME *frame, UBYTE *tvUri, BOOLEAN bClearOsd)
{
    STATUS rc = ERROR;

    if ((frame != NULL) && (tvUri != NULL))
    {
        UBYTE *ptr;

        StringToUpper(tvUri);

        ptr = (UBYTE *)strstr((char *)tvUri, TV_BG_NOVIDEOSCALE_KEYWORD);

        /* No video scaling */
        if (ptr != NULL)
        {
            /* Set the input video window to match the
               position and size of the frame */
            Video_SetInputWindowFrame(frame);
        }

        if (!frame->parent)
        {
            rc = Video_ShowFullScreen(bClearOsd);
        }
        else
        {
            rc = Video_ShowWindow(frame, frame->rect.x_start, frame->rect.y_start, frame->rect.width, frame->rect.height, frame->bg_colour, bClearOsd);
        }
        if (rc==OK)
        {
            frame->background = (UBYTE)TT_VIDEO;
        }

    }
    return rc;
}
