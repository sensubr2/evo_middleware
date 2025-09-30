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
*  Task/Module Name    :  Image handler
*  File Name           :  image.c
*  Author              :  Peter Rogers
*
*  Description         :
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.155.1.4  $$Author:   nishanthcv  $$Date:   Apr 20 2007 20:48:28  $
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
#include "apievent.h"
#include "apiscrmn.h"
#include "apiofs.h"
#include "apigui.h"
#include "apigui32.h"
#include "api_ieng.h"
#include "api_dvci.h"

#include "device.h"
#include "apisvm.h"
#include "apisienq.h"
#include "appmgr.h"

#include "jsapi.h"

#include "brow_lib.h"

#include "contobj.h"
#include "frame.h"
#include "browser.h"
#include "link.h"
#include "htmltag.h"
#include "page.h"
#include "image.h"
#include "iframe.h"
#include "actobj.h"
#ifdef FORMS_INCLUDED
#include "form.h"
#endif
#include "css.h"
#include "table.h"

#include "javascr.h"
#include "video.h"
#include "bpalette.h"

BOOLEAN g_RenderingIFrameImage=FALSE;
BOOLEAN g_bLoadingImage = FALSE;

#define IMAGE_FLAG_CREATED_BY_BROWSER   (USHORT)(0x01)
#define IMAGE_FLAG_IS_MPEG_IFRAME       (USHORT)(0x02)
#define IMAGE_FLAG_DATA_AVAILABLE       (USHORT)(0x04)

#define INVALID_IMAGE_COORDINATE              (0xFFFF)

typedef struct _DUPLICATE_REQUEST_
{
    USHORT x,y;
    USHORT src_width, src_height;
    TAG area;
    TAG obj_tag;
    struct _DUPLICATE_REQUEST_ *next;
} DUPLICATE_REQUEST;

typedef struct tagUnknownImage
{
    IMAGE_ALIGN image_align;
    JSObject *jsobjImage;
    CONTENT_OBJ *content_obj;
} UNKNOWN_IMAGE;

typedef struct tagNAMED_IMAGE_REQUEST_LIST {
    FRAME *frame;
    JSObject *jsobjImage;
    UBYTE *szSrc;
    struct tagNAMED_IMAGE_REQUEST_LIST *next;
} NAMED_IMAGE_REQUEST_LIST;

typedef struct _IMAGE_REQUEST_LIST_ {
    TAG    tag;
    UBYTE  *szSrc;
    FRAME  *frame;
    struct _IMAGE_REQUEST_LIST_ *next;
    DUPLICATE_REQUEST *duplicates;
    UNKNOWN_IMAGE *unknown_image;
} IMAGE_REQUEST_LIST;

typedef struct {
    const UBYTE magic[4];       /* byte value of magic number */
    const UBYTE offset;         /* offset from start of image file to start of number */
    const UBYTE size;           /* size of number in bytes */
    const BITMAP_TYPE bmtype;   /* resolved format type to be returned */
} MAGIC_NUMBERS;

static const MAGIC_NUMBERS fzImgMagicNumbers[] =
{
    {{ 'P', 'N', 'G', 0x00 },   1, 3, BM_PNG },
    {{ 0x00, 0x00, 0x01, 0xb3 },0, 4, BM_MPEGIFRAME },
    {{ 0xFF, 0xD8, 0x00, 0x00}, 0, 2, BM_JPEG },    /* image type JPEG supported  - nishanthcv@nds.com */
    {{ 'G', 'I', 'F', 0x00 },   0, 3, BM_GIF },     /* put GIF at end since not often supported */
};
#define MAGIC_NUMBER_LIST_SIZE  (4) /* Modified from (3) to (4) as JPEG is added - nishanthcv@nds.com */


static NAMEDIMAGELIST *f_namedImageList = NULL;
static NAMED_IMAGE_REQUEST_LIST *f_namedImageRequestList = NULL;

static IMAGE_REQUEST_LIST *f_imageRequestListHead=NULL;

static BOOLEAN f_bRedrawHourglass = FALSE;

static void RenderMultipleImages(IMAGE_REQUEST_LIST *req, CONTENT_OBJ *bm_file, TAG area_tag, USHORT x, USHORT y);
static TAG AddBitmapObject( USHORT width, USHORT height, USHORT border, IMAGE_ALIGN align, TAG_TYPE tagtype );
static STATUS RenderBitmap(CONTENT_OBJ *bm_file, TAG obj, IMAGE_REQUEST_LIST *request);
static void SaveImgSrc(FRAME *frame, TAG tag, UBYTE *src_name, JSObject *obj);
static JSObject *CreateNamedImageObject(FRAME *frame, TAG area, UBYTE *szJsName, UBYTE *szSrc, USHORT border, TAG img_obj);
static STATUS UpdateNamedImageObject(JSObject *obj, USHORT x, USHORT y, USHORT width, USHORT height, TAG img_obj);
static STATUS SetNamedImageSrc(UBYTE *szNewSrc, NAMEDIMAGELIST *dest);
static void ProcessNamedImageRequestList(void);
static STATUS RequestImageObject(FRAME *frame, UBYTE *full_name, CONTENT_TYPE img_type,
                                 TAG obj_tag, JSObject *jsobjImage, IMAGE_ALIGN align);
extern STATUS APIDavinci_GetColourDepth(COLOUR_DEPTH *colourDepth);
extern STATUS APIDeleteObject_TrueColour(TAG obj);




/*****************************************************************************
*
* Function Name : Image_LoadingImage
* Description   : Are we waiting for an image to load?
*
*
* Parameters    : frame - optional reference to a frame to determine whether
*                         the frame has requested any images to be loaded
*
* Changes       :
* Returns       :
*
*****************************************************************************/
BOOLEAN Image_LoadingImage(FRAME *frame)
{
    BOOLEAN bLoadingImage = FALSE;
    IMAGE_REQUEST_LIST *requestEntry = f_imageRequestListHead;


    /* If we are provided with a frame reference then check to
       see whether any entries in the image request list are
       associated with this frame.  If not then the frame's
       content object did not request any images */
    if (frame)
    {
        while (requestEntry)
        {
            if (requestEntry->frame == frame)
            {
                bLoadingImage = TRUE;
                break;
            }

            requestEntry = requestEntry->next;
        }
    }
    else
    {
        if (g_bLoadingImage || f_imageRequestListHead)
        {
            bLoadingImage = TRUE;
        }
    }

    return bLoadingImage;
}

/*****************************************************************************
*
* Function Name :   Image_HandleDecodeStatus
* Description   :   Called to report image decode status
*
*
* Parameters    :
* Changes       :
* Returns       :
*
*****************************************************************************/
STATUS Image_HandleDecodeStatus(ULONG event, void *payload)
{
    STATUS ret_status = OK;
#if defined(STILLPLANE_SUPPORTED)

    STATUS iframestatus = ERROR;

    if (event==EV_DRAW_STILL_PICT_STATUS)
    {
        iframestatus = IFrame_HandleDecodeStatus(event, payload);

        /* JamesW, 18/7/01 : Only allow exit from the browser if the I-Frame decoding flag is clear. This
           flasg is checked in Browser_CanExit() and fixes CQ3249 (it is possible to exit the browser when
           an I-Frame is in the process of being rendered). The exact problem that this fixes is that an
           I-Frame could be requested by the browser and before the I-Frame was rendered, the browser is
           exited. The I-Frame would then be displayed by the iPG. */

        /* CQ_3869: Check the status before clearing the I-Frame decoding
           flag; if the status is STATUS_DEFER_DEFAULT then further images
           were found in the pending I-frame list and the next I-frame
           is currently being decoded */
        if (iframestatus != STATUS_DEFER_DEFAULT) /* OK or ERROR basically... */
        {
            g_RenderingIFrameImage=FALSE;
        }

        Browser_SetStatus(BROWSER_WORKING);
    }

    /* When all images for this frame have been rendered, start rendering of the next frame */
    if ((f_imageRequestListHead==NULL) && (iframestatus != OK))
    {
        TriggerNextFrame();
    }
    else
    {
        Browser_SetStatus(BROWSER_IDLE);
    }
#endif

#ifdef FEATURE_OVERLAY_APP
    if (Browser_IsOverlayApplication() == TRUE)
    {
        /* In case of Overlay Application Allow EPG to handle the event also */
        ret_status = STATUS_DEFER_DEFAULT;
    }
#endif /* FEATURE_OVERLAY_APP */

    return ret_status;
}

/*****************************************************************************
*
* Function Name :   Image_TriggerImage
* Description   :   Called when data has been received for image rendering.
*                   If there are any more to render, will trigger request.
*                   For each image request made, a list of duplicate requests is
*                   tagged onto the original request resulting in only one OFS
*                   request being made.
* Parameters    :
* Changes       :
* Returns       :
*
*****************************************************************************/
STATUS Image_TriggerImage(FRAME *frame, CONTENT_OBJ *content_obj)
{
    STATUS status;
    IMAGE_REQUEST_LIST *request = f_imageRequestListHead;
    NAMEDIMAGELIST *namedImage = f_namedImageList;

    if(content_obj)
    {
        /* Scan the list of images that have been requested and render the correct one */
        while ((request!=NULL) && (strcmp((char *)request->szSrc,(char *)content_obj->szSrc)))
        {
            request = request->next;
        }

        if ((request != NULL) && (content_obj->data != NULL))
        {
            status = RenderBitmap(content_obj, request->tag, request);

            /* CQ10872 WG : Check the named image request list to see if we need to flag
               that data is now available for this image */
            if (status == OK)
            {
                while (namedImage != NULL)
                {
                    if (namedImage->img_obj == request->tag)
                    {
                        namedImage->flags |= IMAGE_FLAG_DATA_AVAILABLE;
                        break;
                    }
                    namedImage = namedImage->next;
                }
            }
        }
        /* CQ53082 WG : Ensure we free any content object if we can't find a record
           of the request. This could occur if JS issued an image load request for
           a frame that was subsequently removed by JS e.g. location.replace(...) */
        else
        {
            FreeContentObject(content_obj);
            content_obj = NULL;
        }

        if (request != NULL)
        {
            /* Clear the request from the image request list */
            Image_ClearRequest(request->szSrc);
        }
    }

    if (frame)
    {
        while(frame->first_image)
        {
            IMAGE *tmp = frame->first_image;

            RequestImageObject(frame, tmp->szSrc, CT_IMAGE_KNOWN_SIZE,
                                 tmp->tagObj, tmp->jsobjImage, IA_TEXT /*ignored*/);

            BROWSER_free(tmp->szSrc);
            tmp->szSrc = NULL;
            if (frame->last_image == frame->first_image)
            {
                frame->last_image = tmp->next;
            }
            frame->first_image = tmp->next;
            BROWSER_free(tmp);
            tmp = NULL;
        }
    }

    /* render any pending requests for image rollovers */
    if (f_namedImageRequestList)
    {
        ProcessNamedImageRequestList();
    }
    /* CQ8543 WG : Check the image request list regardless of whether we have
       just processed any pending requests for image rollovers.  Otherwise we
       could get stuck in a BROWSER_WORKING state. */
    if (f_imageRequestListHead==NULL)
    {
        /* Now trigger the next frame */
        g_bLoadingImage = FALSE;
        TriggerNextFrame();
    }
    return(OK);
}

/*****************************************************************************
*
* Function Name :   RenderMultipleImages
* Description   :   Called when an image has been rendered. Renders any
*                   dusplicates of the image that have been requested.
*
* Parameters    :   src, The image that has just finished rendering.
* Changes       :
* Returns       :   none.
*
*****************************************************************************/
static void RenderMultipleImages(IMAGE_REQUEST_LIST *req, CONTENT_OBJ *bm_file, TAG area_tag, USHORT x, USHORT y)
{
    OSDOBJFORMAT_TRUECOLOUR *object_format=NULL;
    USHORT obj_width=0, obj_height=0, border_width=0, obj_x = 0, obj_y = 0;
    USHORT copy_width=0, copy_height=0;
    USHORT org_width = 0, org_height = 0;
    STATUS status=OK;


    status = APIGetOSDObjectSize(req->tag, &org_height, &org_width);

    if (req->duplicates != NULL)
    {
        DUPLICATE_REQUEST *dr,*prev_dr;
        dr = req->duplicates;

        while (dr != NULL)
        {
            /* ST 080801: CQ3649 */
            /* Work out the size and format of the duplicate image from it's tag */
            status = APIGetOSDObjectSize(dr->obj_tag, &obj_height, &obj_width);
            status |= APIGetOSDObjectFormatTrueColour(dr->obj_tag, (const OSDOBJFORMAT_TRUECOLOUR**)&object_format);

            status |= APIGetOSDObjectPos(dr->obj_tag, &obj_x, &obj_y);

            if ((status==OK) && object_format)
            {


                /* CQ19081 WG : Ensure we substract just a single border width from the image
                   width and height as only a single border width will have been added to the
                   width and height when the image object was added using AddBitmapObject().
                   Unfortunately changing AddBitmapObject() to add 2 * border width to width
                   and height does not work because of assumptions made by the layout code i.e.
                   this causes images to be rendered with a 2 pixel blank boundary between the
                   bottom and right edges of the image and any anchor highlight. */
                /* Store the original height and width for re-rendering image */
                copy_height = obj_height;
                copy_width  = obj_width;

                obj_height -= object_format->border_width;
                obj_width -= object_format->border_width;

                obj_height = (obj_height > dr->src_height ? dr->src_height : obj_height);
                obj_width = (obj_width > dr->src_width ? dr->src_width : obj_width);

                /* CQ2218: Show hourglass only during object load time */
                if (APPMGRIsHourGlassVisible() && ((dr->area==tarea) || (area_tag==tarea)))
                {
                    if (APPMGRHideHourGlassArea(dr->x, dr->y,
                                                    (USHORT)(obj_width+border_width),
                                                    (USHORT)(obj_height+border_width))==OK)
                    {
                        f_bRedrawHourglass=TRUE;
                    }
                    else if (APPMGRHideHourGlassArea(x, y,
                                                    (USHORT)(obj_width+border_width),
                                                    (USHORT)(obj_height+border_width))==OK)
                    {
                        /* CQ8924 poss corruption if we don't check BOTH src & dest */
                        f_bRedrawHourglass=TRUE;
                    }
                }

                if(copy_width != org_width || copy_height != org_height)
                {
                    status = Image_DrawBitmap(area_tag, bm_file, obj_x, obj_y,
                                                copy_width, copy_height,
                                                object_format->border_width);

                    prev_dr = dr;
                    dr = dr->next;
                    BROWSER_free (prev_dr);
                    prev_dr = NULL;
                    continue;
                }
                else
                {

                    APICopyPixels(area_tag, x, y,
                                 (USHORT)(obj_width + border_width), (USHORT)(obj_height + border_width),
                                 dr->area, dr->x, dr->y);
                }
            }

            prev_dr = dr;
            dr = dr->next;
            BROWSER_free (prev_dr);
            prev_dr = NULL;
        }
        req->duplicates = NULL;
    }
}

/*****************************************************************************
*
* Function Name :   Image_AddBitmap
* Description   :   Prepare to draw a bitmap in the given position
*
* Parameters    :
* Changes       :
* Returns       :
*
*****************************************************************************/
STATUS Image_AddBitmap(FRAME *frame, UBYTE *src_name, UBYTE *lowres_src_name,
                       UBYTE *alt_text, UBYTE *js_name, USHORT width, USHORT height,
                       USHORT border, IMAGE_ALIGN align, BOOLEAN form_item,
                       JSObject *jsobjImage)
{
    TAG tag=NULL;
    UBYTE full_name[MAX_HREF+1];
    STATUS status=ERROR;
    URL_SCHEME_TYPE url_type;
    JSObject *jsobj = NULL;
    USHORT src_name_length;

    if (src_name != NULL)
    {
        src_name_length = (USHORT)strlen((char *)src_name);

        /* CQ10713 WG : Check that we are not about to blow our source name buffer */
        if (src_name_length <= MAX_HREF)
        {
            APIGetURLSchemeType(src_name, &url_type);

            if (url_type==URL_SCHEME_TV)
            {
#ifdef VIDEOPLANE_SUPPORTED
                Image_AddVideoObject( width, height, border, align);
#endif
                status = OK;
            }
            else if (SRC_IS_MPEG_FILE(src_name))
            {
#ifdef STILLPLANE_SUPPORTED
                if (!g_bKeepOriginalStillPlaneImage && (width!=0) && (height!=0))
                {
                    /* If we are not showing full screen video */
                    if (!Video_IsShowingFullScreen())
                    {
                        if (IFrame_ValidateSize(width, height))
                        {
                            width+=border;
                            height+=border;
                            tag = AddBitmapObject( width, height, border, align, TT_IFRAMEIMAGE );
                            /* store src_name for use when drawing associate with object TAG */
                            if( tag )
                            {
                                if( g_bAnchorOn ) /* need to refer back to this */
                                {
                                    AddLinkElement(tag);
                                }

                                ResolveURL(frame, src_name, full_name);

                                if (js_name && !jsobjImage)
                                {
                                    jsobj = CreateNamedImageObject(frame, tarea, js_name, full_name,
                                                                    (USHORT)(g_bAnchorOn ? border : 0), tag);
                                }
                                else
                                {
                                    jsobj = jsobjImage;
                                }

                                SaveImgSrc(frame, tag, full_name, jsobj);
                                status = OK;
                            }
                            else
                            {
#ifdef REPORT_WARNINGS
                                Browser_ReportWarning("Failed to display MPEG image (%s): AddBitmapObject returned NULL - probably a size failure\n", src_name);
#endif
                            }
                        }
                    }
#ifdef REPORT_WARNINGS
                    else
                    {
                        Browser_ReportWarning("Unable to draw images of type .mpg when showing full screen video.\n");
                    }
#endif
                }
#else /* STILLPLANE_SUPPORTED */
                /* Still frame images not supported - try the lowres image (if supplied) */
                if (lowres_src_name)
                {
                    status = Image_AddBitmap(frame, lowres_src_name, NULL, alt_text, js_name, width, height, border, align, form_item, jsobjImage);
                }
                else
                {
                    /* Display the alternate text instead */
                    if (alt_text)
                    {
                        BrowserDrawText(alt_text);
                    }
                    status = OK;
                }
#endif /* STILLPLANE_SUPPORTED */
            }
            else if ( width != 0 && height != 0 && form_item == FALSE )
            {
                ResolveURL(frame, src_name, full_name);

                if (jsobjImage)
                {
                    USHORT x, y;
                    STATUS retstatus;

                    retstatus = APIGetFreeOffscreenPosition(bg_area, width, height, &x, &y);
                    if (retstatus == OK)
                    {
                        OSDOBJ_TRUECOLOUR_C obj = { OSDOBJ_TYPE_GENERIC_TRUECOLOUR };

                        obj.x = x;
                        obj.y = y;
                        obj.width = width;
                        obj.height = height;
                        obj.format = GetCurrentObjectFormat();

                        /* create a temporary offscreen object */
                        APICreateObject_TrueColour(&obj, &tag);
                        if (tag)
                        {
                            APISetOSDObjectArea( tag, bg_area);
                        }

                        /* If the image is a named image, or has been drawn on the offscreen area, update size/pos info */
                        UpdateNamedImageObject(jsobjImage, x, y, width, height, tag);
                    }
#ifdef REPORT_WARNINGS
                    else
                    {
                        Browser_ReportWarning("Failed to get offscreen buffer for image : APIGetFreeOffscreenPosition(%d, %d) failed (%d)\n",
                            width, height, retstatus);
                    }
#endif
                }
                else
                {
                    tag = AddBitmapObject( width, height, border, align, TT_IMAGE );
                    if (tag)
                    {
                        if( g_bAnchorOn ) /* need to refer back to this */
                        {
                            AddLinkElement(tag);
                        }
                    }
                    else
                    {
#ifdef REPORT_WARNINGS
                        Browser_ReportWarning("Failed to display image (%s) - probably a size failure\n", src_name);
#endif
                    }
                }

                if (js_name && !jsobjImage)
                {
                    jsobj = CreateNamedImageObject(frame, tarea, js_name, full_name, (USHORT)(g_bAnchorOn ? border : 0), tag);
                }
                else
                {
                    jsobj = jsobjImage;
                }

                if (tag)
                {
                    /* store src_name for use when drawing associate with object TAG */
                    SaveImgSrc(frame, tag, full_name, jsobj);
                    status = OK;
                }
            }
            else /* Image of unknown size */
            {
                ResolveURL(frame, src_name, full_name);

                if (!form_item && js_name && !jsobjImage)
                {
                    jsobj = CreateNamedImageObject(frame, tarea, js_name, full_name, (USHORT)(g_bAnchorOn ? border : 0), NULL);
                }
                else
                {
                    jsobj = jsobjImage;
                }

                status = RequestImageObject(frame, full_name, ((form_item == FALSE) ? CT_IMAGE_UNKNOWN_SIZE : CT_IMAGE_BUTTON),
                                                 NULL, jsobj, align);
            }
        }
#ifdef REPORT_WARNINGS
        else /* src_name_length <= MAX_HREF */
        {
            Browser_ReportWarning("Image filename exceeds maximum permitted length (%d bytes)", MAX_HREF);
        }
#endif
    }

    return status;
}

static TAG Image_CreateOffscreenObj(JSObject *jsobj, USHORT x, USHORT y,
                                    USHORT width, USHORT height)
{

    OSDOBJ_TRUECOLOUR_C obj = { OSDOBJ_TYPE_GENERIC_TRUECOLOUR };
    TAG tag = NULL;
    STATUS st;

    obj.x = x;
    obj.y = y;
    obj.width = width;
    obj.height = height;
    obj.format = GetCurrentObjectFormat();

    /* create a temporary offscreen object */
    st = APICreateObject_TrueColour(&obj, &tag);
    if (st == OK)
    {
        APISetOSDObjectArea( tag, bg_area);
    }
    return tag;
}
/*****************************************************************************
*
* Function Name :   Image_DisplayBitmap
* Description   :   Draw a bitmap which had unknown size when it was requested
*
* Parameters    :
* Changes       :
* Returns       :
*
*****************************************************************************/
void Image_DisplayBitmap( FRAME *frame, CONTENT_OBJ *content_obj )
{
    TAG tag=NULL;
    USHORT width = 0;
    USHORT height = 0;
    BITMAP_TYPE bmp_type;
    IMAGE_REQUEST_LIST *rl = f_imageRequestListHead;
    NAMEDIMAGELIST *namedimage=NULL;
    STATUS status;

    /* Look up the requested unknown image in the list */
    while (rl)
    {
        if (rl->unknown_image
            && (rl->unknown_image->content_obj == content_obj))
        {
            break; /* out of the while loop */
        }
        rl = rl->next;
    }

    if (rl)
    {
        bmp_type = Image_GetBitmapType( content_obj );

        if ( bmp_type == BM_GIF )
        {
#ifdef GIF_SUPPORTED
            APIGetImageSize( content_obj->data, content_obj->size, &width, &height );
#endif
        }
        else if ( bmp_type == BM_PNG )
        {
#ifdef PNG_SUPPORTED
            APIGetImageSize( content_obj->data, content_obj->size, &width, &height );
#endif
        }
        else if ( bmp_type == BM_JPEG )
        {
            /* Calling the iEngine API to get the width and height of the JPEG - nishanthcv@nds.com */
            APIDavinci_GetJPEGImageSize(content_obj->data, content_obj->size, &width, &height);
        }

        if ((width!=0) && (height!=0))
        {
            if (rl->unknown_image->jsobjImage)
            {
                namedimage = GetNamedImageForJsObject(rl->unknown_image->jsobjImage);
            }

            /* if the image has already been positioned, it doesn't need to be recreated */
            /* ST 080801: CQ3648 - x && y equal to zero is invalid */
            if (namedimage && ((namedimage->x != INVALID_IMAGE_COORDINATE && namedimage->y != INVALID_IMAGE_COORDINATE)
                && namedimage->width && namedimage->height))
            {
                /* The image placeholder exists - find the tag... */
                SCREEN_TAG *scr_tag = frame->first_tag;

                while (scr_tag)
                {
                    if ((scr_tag->type == TT_IMAGE) && (scr_tag->width == (namedimage->width + namedimage->border)))
                    {
                        /* Try this tag to see whether it is the one we are looking for... */
                        USHORT obj_x, obj_y;

                        APIGetOSDObjectPos(scr_tag->tag, &obj_x, &obj_y);

                        if ((obj_x == namedimage->x) && (obj_y == namedimage->y))
                        {
                            tag = scr_tag->tag;
                            break; /* out of the while loop */
                        }
                    }
                    scr_tag = scr_tag->next;
                }
                if (tag == NULL && namedimage->area == bg_area)
                {
                    tag = Image_CreateOffscreenObj(namedimage->jsobjImage,
                                                   namedimage->x,
                                                   namedimage->y,
                                                   namedimage->width,
                                                   namedimage->height);
                    rl->tag = tag;
            }
            }
            else if (namedimage && (namedimage->area == bg_area))
            {
                USHORT x, y;
                STATUS retstatus;

                retstatus = APIGetFreeOffscreenPosition(bg_area, width, height, &x, &y);
                if (retstatus == OK)
                {
                    tag = Image_CreateOffscreenObj(rl->unknown_image->jsobjImage, x, y, width, height);
                    rl->tag = tag;

                    /* If the image is a named image, or has been drawn on the offscreen area, update size/pos info */
                    UpdateNamedImageObject(rl->unknown_image->jsobjImage, x, y, width, height, tag  /* Tag */);
                }
#ifdef REPORT_WARNINGS
                else
                {
                    Browser_ReportWarning("Failed to get offscreen buffer for image : APIGetFreeOffscreenPosition(%d, %d) failed (%d)\n",
                                            width, height, retstatus);
                }
#endif
            }
            else
            {
                tag = AddBitmapObject( width, height, 0, rl->unknown_image->image_align, TT_IMAGE );
                if (tag)
                {
                    rl->tag = tag;

                    if (content_obj->content_type == CT_IMAGE_UNKNOWN_SIZE)
                    {
                        if( g_bAnchorOn ) /* need to refer back to this */
                        {
                            AddLinkElement(tag);
                        }
                        if (rl->unknown_image->jsobjImage)
                        {
                            USHORT x, y;
                            APIGetOSDObjectPos(tag, &x, &y);

                            /* If the image is a named image, or has been drawn on the offscreen area, update size/pos info */
                            UpdateNamedImageObject(rl->unknown_image->jsobjImage, x, y, width, height, tag);
                        }
                    }
                    else
                    {
#ifdef FORMS_INCLUDED
                        FinishImageButton( tag );
#endif
                    }
                }
                else
                {
#ifdef REPORT_WARNINGS
                    Browser_ReportWarning("Failed to display image (%s) : AddBitmapObject returned NULL - probably a size failure\n",
                                                rl->unknown_image->content_obj->szSrc);
#endif
                }
            }
        }

        /* store src_name for use when drawing associate with object TAG */
        if(tag)
        {
            status = RenderBitmap(content_obj, tag, rl);

            /* CQ10872 WG : If this is a named image then flag that data is now available */
            if (status == OK)
            {
                if (namedimage != NULL)
                {
                    namedimage->flags |= IMAGE_FLAG_DATA_AVAILABLE;
                }
            }
        }
        else
        {
            /* Free the content object because it will not be rendered and
               therefore no reference will be stored to it to free memory later */
            FreeContentObject(content_obj);
            content_obj = NULL;
        }

        if (rl->unknown_image)
        {
            BROWSER_free(rl->unknown_image);
            rl->unknown_image = NULL;
        }

        /* Clear the request from the image request list */
        Image_ClearRequest(rl->szSrc);
    }

    /* CQ5207 - ensure that image loading status is correct */
    g_bLoadingImage = (f_imageRequestListHead ? TRUE : FALSE);

    /* render any pending requests for image rollovers */
    if (f_namedImageRequestList)
    {
        ProcessNamedImageRequestList();
    }

    /* CQ5207 - if we aren't loading any images, try the next frame */
    if (!g_bLoadingImage)
    {
        TriggerNextFrame();
    }
}

/*****************************************************************************
*
* Function Name :   AddBitmapObject
* Description   :   Adds a general object to draw the bitmap border with
*
* Parameters    :   width  - width of bitmap must be non zero
*                   height - height of bitmap must be non zero
                    border - pel width of space around image
*                   align  - Alignment of bitmap
*                   tagtype - Whether it is TT_IMAGE or TT_VIDEO (special image type)
* Returns       :   TAG
*
*****************************************************************************/
static TAG AddBitmapObject( USHORT width, USHORT height, USHORT border, IMAGE_ALIGN align, TAG_TYPE tagtype )
{
    TAG tag = NULL;
    SHORT y_offset;
    USHORT height_offset = 0, width_offset=0;
    OSDOBJ_TRUECOLOUR_C bm_obj = { OSDOBJ_TYPE_GENERIC_TRUECOLOUR };
    OSDOBJFORMAT_TRUECOLOUR  *normal_format;
    static OSDOBJFORMAT_TRUECOLOUR nohighlight[9];
    static OSDOBJFORMAT_TRUECOLOUR highlight[9];

    /* CQ9514 WG : Ensure the width and height of the object are non zero */
    if ((width != 0) && (height != 0))
    {
        y_offset = (SHORT)GetCurrentLineSpacing();

        normal_format = GetCurrentObjectFormat();
        if((align == IA_TOP) || (align == IA_LEFT) || (align == IA_RIGHT))
        {
            y_offset = 0;
        }
        else if(align == IA_BOTTOM)
        {
            y_offset = (SHORT)height - (SHORT)(y_offset==0 ? DEFAULT_LINE_SPACING : y_offset);
        }
        else  /* default is middle */
        {
            y_offset =((SHORT)height - (SHORT)(y_offset==0 ? DEFAULT_LINE_SPACING : y_offset))/2;
        }

        if (border)
        {
            height_offset += border;
            width_offset += border;
        }

        /* set space to allow for highlight format border width,  */
        /*   but actually use normal format for now */
        bm_obj.width = width + width_offset;
        bm_obj.height = height  + height_offset;
        if (g_bAnchorOn)
        {
            memcpy (&highlight[border], normal_format, sizeof (*normal_format));
            highlight[border].border_width = (UBYTE)border;
            bm_obj.format = &highlight[border];
        }
        else
        {
            memcpy (&nohighlight[border], normal_format, sizeof (*normal_format));
            nohighlight[border].border_width = (UBYTE)border;
            bm_obj.format = &nohighlight[border];
        }

        tag = AddObject(&bm_obj, y_offset, align, tagtype, border);
    }
    return tag;
}

/*****************************************************************************
*
* Function Name :   RenderBitmap
* Description   :   Render the bitmap (and any duplicates)
*
* Parameters    :   content object, image tag, image request list item
* Changes       :
* Returns       :   STATUS
*
*****************************************************************************/
static STATUS RenderBitmap(CONTENT_OBJ *bm_file, TAG obj, IMAGE_REQUEST_LIST *request)
{
    USHORT obj_x, obj_y;
    USHORT obj_width, obj_height;
    OSDOBJFORMAT_TRUECOLOUR *object_format;
    TAG image_area;
    STATUS status = OK;

    BITMAP_TYPE bmtype = Image_GetBitmapType(bm_file);

    APIGetOSDObjectPos(obj, &obj_x, &obj_y);
    APIGetOSDObjectFormatTrueColour(obj, (const OSDOBJFORMAT_TRUECOLOUR **)&object_format);
    APIGetOSDObjectSize(obj, &obj_height, &obj_width);
    APIGetOSDObjectArea(obj, &image_area);

    obj_height -= (USHORT)(object_format->border_width * 2);
    obj_width -= (USHORT)(object_format->border_width * 2);

    /* CQ2218: Show hourglass only during object load time */
    f_bRedrawHourglass=FALSE;
    if (APPMGRIsHourGlassVisible() && (image_area==tarea))
    {
        if (APPMGRHideHourGlassArea(obj_x, obj_y, obj_width, obj_height)==OK)
        {
            f_bRedrawHourglass=TRUE;
        }
    }

    status = Image_DrawBitmap(image_area, bm_file, obj_x, obj_y, obj_width, obj_height, object_format->border_width);
    if (status==OK)
    {
        /* Now the image has been drawn, check for duplicates in the page which can simply be copied */
        if (request->duplicates)
        {
            RenderMultipleImages(request, bm_file, image_area, obj_x, obj_y);
        }

        if (bg_area && (image_area==bg_area))
        {
            /* delete the temporary offscreen object */
            APIDeleteObject_TrueColour(request->tag);
        }
    }

    if (f_bRedrawHourglass)
    {
        Browser_ShowHourGlass(TRUE);
        f_bRedrawHourglass=FALSE;
    }

    if (bmtype != BM_MPEGIFRAME)
    {
        /* MPEG I-Frame images are displayed asynchronously - therefore the data must be free on decode event */
        FreeContentObject(bm_file);
    }

    return(status);
}

/*****************************************************************************
*
* Function Name :   Image_DrawBitmap
* Description   :   Display a bitmap on the screen in the given position
*
*
* Parameters    :
* Changes       :
* Returns       :
*
*****************************************************************************/
STATUS Image_DrawBitmap(TAG area, CONTENT_OBJ *imgobj, USHORT x, USHORT y, USHORT width, USHORT height, USHORT border)
{
    STATUS status=ERROR;

    if (imgobj->data)
    {
        BITMAP_TYPE bmtype = Image_GetBitmapType(imgobj);

        switch(bmtype)
        {
        case BM_GIF:
        case BM_PNG:
            {
                if (bmtype==BM_GIF)
                {
#ifdef GIF_SUPPORTED
                    status = APIDrawImage(area, x, y, imgobj->data, imgobj->size);
#else /* GIF_SUPPORTED */
                    status = STATUS_DEFER_DEFAULT; /* not an error, but not success either... */
#ifdef REPORT_WARNINGS
                    Browser_ReportWarning("GIF Images not supported\n");
#endif
#endif /* GIF_SUPPORTED */
                }

                if (bmtype==BM_PNG)
                {
#ifdef PNG_SUPPORTED
                    status = APIDrawImage(area, x, y, imgobj->data, imgobj->size);
#else /* PNG_SUPPORTED */
                    status = STATUS_DEFER_DEFAULT; /* not an error, but not success either... */
#ifdef REPORT_WARNINGS
                    Browser_ReportWarning("PNG Images not supported\n");
#endif
#endif /* PNG_SUPPORTED */
                }

                if ((status!=OK) && (status!=STATUS_DEFER_DEFAULT))
                {
#ifdef REPORT_WARNINGS
                    Browser_ReportWarning("Failed to render image : Draw %s returned %d\n", (bmtype==BM_PNG ? "PNG" : "GIF"), status);
#endif
                }
            }
            break;

        case BM_JPEG:
            {
                OSDYUVCOLOUR *currentPalette;
                COLOUR_DEPTH   colourDepth;

                status = APIGetAreaPalette(area, &currentPalette);

                status =APIDavinci_GetColourDepth(&colourDepth);

                status = APIDavinci_DecodeAndBlitJPEG(area, x, y, imgobj->data, imgobj->size,
                                              colourDepth, currentPalette,
                                              width, height);

            #ifdef REPORT_WARNINGS
                if(status != OK)
                {
                    Browser_ReportWarning("Failed to render image (%s) : Draw JPEG returned %d\n", imgobj->szSrc, status);
                }
            #endif

            }
            break;

        case BM_MPEGIFRAME:
#ifdef STILLPLANE_SUPPORTED
            if (border)
            {
                y+=border;
            }
            status = IFrame_DisplayIFrameImage(imgobj, x, y, width, height, border);
#endif
            break;

        /* Unsupported image format encountered */
        case BM_UNKNOWN:
#ifdef REPORT_WARNINGS
            {
                UBYTE *szFilename = NULL;

                /* Output a warning */
                szFilename = (UBYTE *)strrchr((char *)imgobj->szSrc, '/');
                if (szFilename && *(szFilename++))
                {
                    Browser_ReportWarning("Unsupported image format (%s)\n", szFilename);
                }
            }
#endif
            break;

        default:
            /* Ignore the bitmap - don't know what type it is */
            break;
        }
    }

    return status;
}

/*****************************************************************************
*
* Function Name :   SaveImgSrc
* Description   :   Allocate and store src against object tag
*
* Parameters    :
* Changes       :
* Returns       :
*
*****************************************************************************/
static void SaveImgSrc(FRAME *frame, TAG tag, UBYTE *src_name, JSObject *obj)
{
    IMAGE *new_img;

    new_img = (IMAGE *)BROWSER_malloc(sizeof(IMAGE));
    if(new_img)
    {
        memset(new_img, 0, sizeof(IMAGE));
        new_img->szSrc = (UBYTE *)BROWSER_malloc(strlen((char *)src_name) + 1);
        if (new_img->szSrc)
        {
            strcpy((char *)new_img->szSrc, (char *)src_name);
        }
        else
        {
            Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"SaveImgSrc szSrc");
        }
        new_img->jsobjImage = obj;
        new_img->tagObj = tag;
        new_img->next = NULL;
        if (!frame->first_image)
        {
            new_img->prev=NULL;
            frame->first_image=new_img; /* this is the first image - save this pointer */
        }
        else
        {
            new_img->prev=frame->last_image; /* link this into the list */
            frame->last_image->next=new_img;
        }
        frame->last_image=new_img;
    }
    else
    {
        Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"SaveImgSrc new_img");
    }
}

/*****************************************************************************
*
* Function Name :   Image_ClearSrc
* Description   :   Clear all image data for the frame
*
* Parameters    :   frame
* Changes       :
* Returns       :
*
*****************************************************************************/
void Image_ClearSrc(FRAME *frame)
{
    IMAGE *img = frame->first_image;
    IMAGE *tmpimg;

    while (img)
    {
        tmpimg=img->next;
        if (img->szSrc)
        {
            BROWSER_free(img->szSrc);
            img->szSrc = NULL;
        }
        BROWSER_free(img);
        img=tmpimg;
    }
    frame->first_image=NULL;
    frame->last_image=NULL;
}

/*****************************************************************************
*
* Function Name :   Image_GetBitmapType
* Description   :   Returns the type of bitmap (e.g. PNG, GIF etc.) based on the
*                   predefined list of magic numbers.
*
* Parameters    :   image data
* Changes       :
* Returns       :
*
*****************************************************************************/

BITMAP_TYPE Image_GetBitmapType(CONTENT_OBJ *imgobj)
{
    BITMAP_TYPE bmtype = BM_UNKNOWN;
    UBYTE i;

    if (imgobj && imgobj->data && (imgobj->size>=4))
    {
        for (i=0;i<MAGIC_NUMBER_LIST_SIZE;i++)
        {
            if (!memcmp((imgobj->data+fzImgMagicNumbers[i].offset),
                        fzImgMagicNumbers[i].magic,
                        fzImgMagicNumbers[i].size))
            {
                bmtype = fzImgMagicNumbers[i].bmtype;
                break;
            }

        }
    }

    return bmtype;
}

/*****************************************************************************
*
* Function Name :   Image_ClearFrame
* Description   :   Clear frame of the current image data
*
*
* Parameters    :   None
* Changes       :
* Returns       :
*
*****************************************************************************/
void Image_ClearFrame(FRAME *frame)
{
    IMAGE_REQUEST_LIST *rl=f_imageRequestListHead;
    IMAGE_REQUEST_LIST *prev_rl, *tmp_rl;
    DUPLICATE_REQUEST *dr,*prev_dr;
    NAMED_IMAGE_REQUEST_LIST *namedimagerequestlist = f_namedImageRequestList;
    NAMED_IMAGE_REQUEST_LIST *prevnamedreq = NULL;
    NAMED_IMAGE_REQUEST_LIST *nextnamedreq;

    /* Clear all named images in this frame */
    Image_ClearNamedImage(frame, NULL);

    while (namedimagerequestlist)
    {
        if (namedimagerequestlist->frame == frame)
        {
            if (namedimagerequestlist->szSrc)
            {
                BROWSER_free(namedimagerequestlist->szSrc);
                namedimagerequestlist->szSrc = NULL;
            }
            if (prevnamedreq)
            {
                prevnamedreq->next = namedimagerequestlist->next;
            }
            nextnamedreq = namedimagerequestlist->next;
            if (namedimagerequestlist == f_namedImageRequestList)
            {
                f_namedImageRequestList = nextnamedreq;
            }
            BROWSER_free(namedimagerequestlist);
            namedimagerequestlist = nextnamedreq;
        }
        else
        {
            prevnamedreq = namedimagerequestlist;
            namedimagerequestlist = namedimagerequestlist->next;
        }
    }

    IFrame_ClearFrame(frame);

    /* Scan the requested images list and clear all requests for this frame */
    prev_rl = NULL;
    while (rl != NULL)
    {
        if (rl->frame == frame)
        {
            /* Clear this request since it is for the current frame */
            if (prev_rl)
            {
                prev_rl->next = rl->next;
            }
            else
            {
                f_imageRequestListHead = rl->next;
            }
            dr = rl->duplicates;
            while (dr != NULL)
            {
                prev_dr = dr;
                dr = dr->next;
                BROWSER_free (prev_dr);
                prev_dr = NULL;
            }
            rl->duplicates = NULL;
            tmp_rl = rl;
            rl = rl->next;
            BROWSER_free(tmp_rl->szSrc);
            tmp_rl->szSrc = NULL;
            if (tmp_rl->unknown_image)
            {
                BROWSER_free(tmp_rl->unknown_image);
                tmp_rl->unknown_image = NULL;
            }
            BROWSER_free(tmp_rl);
            tmp_rl = NULL;
        }
        else
        {
            prev_rl = rl;
            rl = rl->next;
        }
    }
}

/*****************************************************************************
*
* Function Name :   Image_ClearAll
* Description   :   Clear all of the current image data
*
*
* Parameters    :   None
* Changes       :
* Returns       :
*
*****************************************************************************/
void Image_ClearAll(void)
{
    NAMED_IMAGE_REQUEST_LIST *savednamedimagerequestlist = NULL;

    /* Clear all named images in all frames */
    Image_ClearNamedImage(NULL, NULL);
    f_namedImageList = NULL;

    while (f_namedImageRequestList)
    {
        if (f_namedImageRequestList->szSrc)
        {
            BROWSER_free(f_namedImageRequestList->szSrc);
            f_namedImageRequestList->szSrc = NULL;
        }
        savednamedimagerequestlist = f_namedImageRequestList;
        f_namedImageRequestList = f_namedImageRequestList->next;
        BROWSER_free(savednamedimagerequestlist);
        savednamedimagerequestlist = NULL;
    }
}

/*****************************************************************************
*
* Function Name :   Image_ClearNamedImage
* Description   :   Clear namedimage from f_namedImageList as it has been destroyed
*
*
* Parameters    :   frame = FRAME * or NULL to reference all frames
*               :   jsobjImage = JS image object or NULL to reference all objects (e.g. remove all)
* Changes       :
* Returns       :
*
*****************************************************************************/
void Image_ClearNamedImage(FRAME *frame, JSObject *jsobjImage)
{
    NAMEDIMAGELIST *namedimagelist = f_namedImageList;
    NAMEDIMAGELIST *prevnamed = NULL;
    NAMEDIMAGELIST *nextnamed;

    while (namedimagelist)
    {
        /* If the frame is NULL it matches all frames, otherwise check for matching frame */
        /* If the jsobjImage is NULL it matches all namedimages, otherwise check for matching JS image object */
        if ((!frame || (namedimagelist->frame == frame))
            && (!jsobjImage || (namedimagelist->jsobjImage == jsobjImage)))
        {
            if (namedimagelist->jsobjImage)
            {
                if (namedimagelist->flags & IMAGE_FLAG_CREATED_BY_BROWSER)
                {
                    JS_ClearScope(g_JavascriptContext, namedimagelist->jsobjImage);
                    JS_RemoveRoot(g_JavascriptContext, &namedimagelist->jsobjImage);
                }
                namedimagelist->jsobjImage = NULL;
            }
            if (namedimagelist->szSrc)
            {
                BROWSER_free(namedimagelist->szSrc);
                namedimagelist->szSrc = NULL;
            }
            if (prevnamed)
            {
                prevnamed->next = namedimagelist->next;
            }
            nextnamed = namedimagelist->next;
            if (namedimagelist == f_namedImageList)
            {
                f_namedImageList = nextnamed;
            }
            if (namedimagelist->area == bg_area)
            {
                APIReleaseOffscreenPosition(namedimagelist->area, namedimagelist->width, namedimagelist->height,
                                            namedimagelist->x, namedimagelist->y);
            }
            BROWSER_free(namedimagelist);
            namedimagelist = nextnamed;

            if (jsobjImage)
            {
                /* Since we've found what we were looking for, we can quit now */
                break; /* out of the while loop */
            }
        }
        else
        {
            prevnamed = namedimagelist;
            namedimagelist = namedimagelist->next;
        }
    }
}

/*****************************************************************************
*
* Function Name : Image_ClearRequest
* Description   : Clears a particular image request from the image request
*                 list
*
* Parameters    : UBYTE * -  URL of request to clear
* Changes       : f_imageRequestListHead
* Returns       :
*
*****************************************************************************/
void Image_ClearRequest(UBYTE *szSrc)
{
    IMAGE_REQUEST_LIST *nextRequest = NULL;
    IMAGE_REQUEST_LIST *lastRequest = NULL;
    DUPLICATE_REQUEST *duplicates = NULL;

    /* Must be entries in the image request list */
    if (szSrc != NULL && f_imageRequestListHead != NULL)
    {
        nextRequest = f_imageRequestListHead;

        do
        {
            /* NOTE: All requests within the image request list
               will have an associated URL */
            if (!strcmp((char *)nextRequest->szSrc, (char *)szSrc))
            {
                /* Re-arrange image request list to bypass the
                   request we are clearing */
                if (lastRequest)
                {
                    lastRequest->next = nextRequest->next;
                }
                else
                {
                    f_imageRequestListHead = nextRequest->next;
                }

                /* Clean any duplicates */
                while (nextRequest->duplicates)
                {
                    duplicates = nextRequest->duplicates->next;
                    BROWSER_free(nextRequest->duplicates);
                    nextRequest->duplicates = duplicates;
                }

                /* Clean source URL */
                BROWSER_free(nextRequest->szSrc);
                nextRequest->szSrc = NULL;

                /* Clean unknown image structure */
                if (nextRequest->unknown_image)
                {
                    BROWSER_free(nextRequest->unknown_image);
                    nextRequest->unknown_image = NULL;
                }

                /* Clean request structure */
                BROWSER_free(nextRequest);
                nextRequest = NULL;

                /* Break out of loop */
                break;
            }
            lastRequest = nextRequest;
            nextRequest = nextRequest->next;
        }
        while (nextRequest != NULL);
    }
    if (f_imageRequestListHead == NULL)
    {
        /* JamesW - clear this flag if no more images to render. CQ4438 */
        g_bLoadingImage = FALSE;
    }
}

/*****************************************************************************
*
* Function Name :   CreateNamedImageObject
* Description   :   Add a named Javascript Image object
*
*
* Parameters    :
* Changes       :
* Returns       :
*
*****************************************************************************/
static JSObject *CreateNamedImageObject(FRAME *frame, TAG area, UBYTE *szJsName, UBYTE *szSrc, USHORT border, TAG img_obj)
{
    JSObject *retobj = NULL;

    NAMEDIMAGELIST *namedimage;

    namedimage = BROWSER_malloc(sizeof(NAMEDIMAGELIST));
    if (namedimage)
    {
        memset(namedimage, 0, sizeof(NAMEDIMAGELIST));
        namedimage->frame = frame;
        namedimage->jsobjImage = CreateJSImageObject(g_JavascriptContext, frame, szJsName, szSrc);
        if (namedimage->jsobjImage)
        {
            JS_AddRoot(g_JavascriptContext, &namedimage->jsobjImage);
            namedimage->flags |= IMAGE_FLAG_CREATED_BY_BROWSER;
            retobj = namedimage->jsobjImage;
        }
        namedimage->area = area;

        /* CQ9244 WG : Flag that this as an MPEG I-frame image */
        if (SRC_IS_MPEG_FILE(szSrc))
        {
            namedimage->flags |= IMAGE_FLAG_IS_MPEG_IFRAME;
        }

        namedimage->szSrc = BROWSER_malloc(strlen((char *)szSrc) + 1);
        if (namedimage->szSrc != NULL)
        {
            strcpy((char *)namedimage->szSrc, (char *)szSrc);
        }
        else
        {
            Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"AddJSImageObject namedimage->szSrc");
        }
        /* x, y, width, height will be set when the image has been decoded */
        namedimage->x = INVALID_IMAGE_COORDINATE;
        namedimage->y = INVALID_IMAGE_COORDINATE;
        namedimage->width = 0;
        namedimage->height = 0;

        /* Save the border width which will need to be subtracted from the actual width/heigth later */
        namedimage->border = border;

        namedimage->img_obj = img_obj;

        /* insert at the head of the list */
        namedimage->next = f_namedImageList;
        f_namedImageList = namedimage;
    }
    else
    {
        Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"AddJSImageObject namedimage");
    }

    return(retobj);
}

/*****************************************************************************
*
* Function Name :   UpdateNamedImageObject
* Description   :   Update details for the named Javascript Image object
*
*
* Parameters    :
* Changes       :
* Returns       :
*
*****************************************************************************/
static STATUS UpdateNamedImageObject(JSObject *obj, USHORT x, USHORT y, USHORT width, USHORT height, TAG img_obj)
{
    STATUS status=OK;

    if (obj)
    {
        NAMEDIMAGELIST *namedimage = GetNamedImageForJsObject(obj);

        if (namedimage != NULL)
        {
            namedimage->x = x;
            namedimage->y = y;
            namedimage->width = width - namedimage->border;
            namedimage->height = height - namedimage->border;
            namedimage->img_obj = img_obj;
        }
    }
    else
    {
        status = ERROR;
    }

    return(status);
}

/*****************************************************************************
*
* Function Name :   Image_ChangeNamedImageObjectSrc
* Description   :   Change source for the named Javascript Image object
*
* Parameters    :
* Changes       :
* Returns       :
*
*****************************************************************************/
STATUS Image_ChangeNamedImageObjectSrc(FRAME *frame, JSObject *jsobjImage, UBYTE *szNewSrc)
{
    STATUS          status           = OK;
    NAMEDIMAGELIST *namedimage       = f_namedImageList;
    NAMEDIMAGELIST *dest             = NULL;
    NAMEDIMAGELIST *src              = NULL;
    BOOLEAN         bRedrawHourglass = FALSE;
    USHORT          obj_x            = 0;
    USHORT          obj_y            = 0;

    if (!g_bLoadingImage)
    {
        while(namedimage)
        {
            if (namedimage->jsobjImage == jsobjImage)
            {
                dest = namedimage;
            }
            /* CQ10872 WG : Ensure that data is available for any source image whose pixels we may copy */
            if (namedimage->flags & IMAGE_FLAG_DATA_AVAILABLE)
            {
                /*JamesW (NDS) 7/6/00, only do strcmp() if src not already set */
                if ((src==NULL) && namedimage->szSrc && szNewSrc && !strcmp((char *)namedimage->szSrc, (char *)szNewSrc))
                {
                    /* CQ9244 WG : Due to MPEG I-Frame images being rendered on the still plane
                       we cannot copy their pixels from one portion of the screen to the other.
                       Therefore only set the source image if it is NOT an MPEG I-Frame. */
                    if (!(namedimage->flags & IMAGE_FLAG_IS_MPEG_IFRAME))
                    {
                        src = namedimage;
                    }
                }
            }
            if (src && dest)
            {
                break; /* out of the while loop */
            }
            namedimage = namedimage->next;
        }

        if (src && dest && dest->area==bg_area)
        {
            /* ST080801: CQ3648 */
            /* If we have got here without an offscreen position, which may be because the image is copied */
            /* from the main screen area, we need to allocate one now */
            if ((dest->x == INVALID_IMAGE_COORDINATE) && (dest->y == INVALID_IMAGE_COORDINATE))
            {
                if (APIGetFreeOffscreenPosition(bg_area, dest->width, dest->height, &dest->x, &dest->y)!=0)
                {
                    /* Currently this image is on the screen, and its now being replaced with a different
                    image. This is attempting to put this image in offscreen, so the image can be re-used.
                    If we cannot allocate offscreen area, then the NAMEDIMAGELIST item "src" is no longer
                    valid */
                    src = NULL;
                }
            }
        }

        if (src && dest)
        {
            /* CQ2218 - must hide the hourglass if it is shown while we copy the image */
            if (APPMGRIsHourGlassVisible() && ((dest->area == tarea) || (src->area == tarea)))
            {
                if (APPMGRHideHourGlassArea(dest->x, dest->y, src->width, src->height)==OK)
                {
                    bRedrawHourglass = TRUE;
                }
                else if (APPMGRHideHourGlassArea(src->x, src->y, src->width, src->height)==OK)
                {
                    /* CQ8924 poss corruption if we don't check BOTH src & dest */
                    f_bRedrawHourglass=TRUE;
                }
            }
            /* CQ19106 WG : Copy the source image to the destination image if the destination
               image has either an x or y coordinate and a valid width and height set */
            /* If source width different from destination width, do not copy. Instead do scaling
             */
            if ((src->width != dest->width) || (src->height != dest->height))
            {
                /* Read from Source Area.
                Then Scale and blit to the destination area. */
                status = APIGetOSDObjectPos(namedimage->img_obj, &obj_x, &obj_y);



                if (status == OK)
                {


                    status |= APIDavinci_ScaleAndBlitBuffer(src->area, dest->area,
                                              src->x, src->y, src->width, src->height,
                                               dest->x, dest->y, dest->width, dest->height); /* BytesPerPixel to be done */
                }



            }
            else
            {
                if (((dest->x != INVALID_IMAGE_COORDINATE) || (dest->y != INVALID_IMAGE_COORDINATE))
                    && (dest->width != 0) && (dest->height != 0))
                {
                    status = APICopyPixels(src->area, src->x, src->y,
                                           src->width, src->height,
                                           dest->area, dest->x, dest->y);
                }
            }

            /* CQ10872 WG : Flag that data is available for this image */
            dest->flags |= IMAGE_FLAG_DATA_AVAILABLE;

            /* CQ2218 - must hide the hourglass if it is shown while we copy the image */
            if (bRedrawHourglass)
            {
                Browser_ShowHourGlass(TRUE);
            }

            if (szNewSrc)
            {
                status |= SetNamedImageSrc(szNewSrc, dest);
            }
        }
        else if (jsobjImage && frame && bg_area)
        {
            if (!dest)
            {
                status = Image_CreateNewNamedImage((USHORT)(src?src->width:0), (USHORT)(src?src->height:0),
                                                    frame, jsobjImage, szNewSrc);
            }
            else
            {
                status = SetNamedImageSrc(szNewSrc, dest);
                status |= UpdateNamedImageObject(jsobjImage, dest->x, dest->y,
                                                (USHORT)(dest->width + dest->border),
                                                (USHORT)(dest->height + dest->border),
                                                dest->img_obj);
            }

            /* If this is a regular image, then request the new image and it will replace the current one when loaded */
            if (dest && dest->img_obj)
            {
                status |= RequestImageObject(frame, szNewSrc, CT_IMAGE_KNOWN_SIZE,
                                                 dest->img_obj, (dest ? dest->jsobjImage : NULL), IA_TEXT/*ignored*/);
            }
            else
            {
                /* Setting width=height=0 tricks the browser into loading a new "unknown size" image */
                status |= Image_AddBitmap(  frame, szNewSrc, NULL, NULL, NULL,
                                            0,0, /* width, height */
                                            (USHORT)(dest ? dest->border : 0), IA_LEFT,
                                            FALSE, (dest ? dest->jsobjImage : NULL));
            }
        }
        else
        {
            /* source or destination image not found */
            status = ERROR;
        }
    }
    else
    {
        /* the browser is busy, so queue up the request for later... */
        NAMED_IMAGE_REQUEST_LIST *nirl = NULL;
        NAMED_IMAGE_REQUEST_LIST *nirl_end = NULL;
        nirl = BROWSER_malloc(sizeof(NAMED_IMAGE_REQUEST_LIST));
        if (nirl)
        {
            nirl->frame = frame;
            nirl->szSrc = BROWSER_malloc(strlen((char *)szNewSrc)+1);
            if (nirl->szSrc)
            {
                strcpy((char *)nirl->szSrc, (char *)szNewSrc);
                nirl->jsobjImage = jsobjImage;

                nirl_end = f_namedImageRequestList;

                /* find the end of the queue */
                while(nirl_end && nirl_end->next)
                {
                    nirl_end = nirl_end->next;
                }

                /* put the request at the end of the queue */
                nirl->next = NULL;
                if (nirl_end)
                {
                    nirl_end->next = nirl;
                }
                else
                {
                    f_namedImageRequestList = nirl;
                }
            }
            else
            {
                BROWSER_free(nirl);
                Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"Image_ChangeNamedImageObjectSrc nirl->szSrc");
                status = ERROR;
            }
        }
        else
        {
            Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"Image_ChangeNamedImageObjectSrc nirl");
            status = ERROR;
        }
    }
    return(status);
}

/*****************************************************************************
*
* Function Name :   Image_CreateNewNamedImage
* Description   :   Create a new named Javascript Image object
*
* Parameters    :
* Changes       :
* Returns       :
*
*****************************************************************************/
STATUS Image_CreateNewNamedImage(USHORT width, USHORT height, FRAME *frame, JSObject *jsobjImage, UBYTE *szNewSrc)
{
    STATUS status=OK;
    NAMEDIMAGELIST *namedimage;

    /* create a new offscreen bitmap - caused by JavaScript calling "new Image()" */
    namedimage = BROWSER_malloc(sizeof(NAMEDIMAGELIST));
    if (namedimage)
    {
        memset(namedimage, 0, sizeof(NAMEDIMAGELIST));
        namedimage->frame = frame;
        namedimage->jsobjImage = jsobjImage;
        namedimage->area = bg_area;

        if (szNewSrc != NULL)
        {
            /* CQ9244 WG : Flag that this as an MPEG I-frame image */
            if (SRC_IS_MPEG_FILE(szNewSrc))
            {
                namedimage->flags |= IMAGE_FLAG_IS_MPEG_IFRAME;
            }

            namedimage->szSrc = BROWSER_malloc(strlen((char *)szNewSrc) + 1);
            if (namedimage->szSrc != NULL)
            {
                strcpy((char *)namedimage->szSrc, (char *)szNewSrc);
            }
            else
            {
                Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"Image_CreateNewNamedImage namedimage->szSrc");
                status = ERROR;
            }
        }

        /* x, y will be set when the image has been decoded (unless the image is found on the screen already...) */
        namedimage->x = INVALID_IMAGE_COORDINATE;
        namedimage->y = INVALID_IMAGE_COORDINATE;

        namedimage->width = width;
        namedimage->height = height;
        namedimage->border = 0;

        namedimage->img_obj = NULL;

        /* insert at the head of the list */
        namedimage->next = f_namedImageList;
        f_namedImageList = namedimage;
    }
    else
    {
        Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"Image_CreateNewNamedImage namedimage");
        status = ERROR;
    }

    return(status);
}

/*****************************************************************************
*
* Function Name :   SetNamedImageSrc
* Description   :   Set/update the source URL of a named Javascript Image object
*
* Parameters    :
* Changes       :
* Returns       :
*
*****************************************************************************/
static STATUS SetNamedImageSrc(UBYTE *szNewSrc, NAMEDIMAGELIST *dest)
{
    STATUS status = OK;
    UBYTE *szNewDestURL;

    /* replace the source url in the list */
    if (dest->szSrc)
    {
        BROWSER_free(dest->szSrc);
    }
    dest->szSrc = NULL;
    szNewDestURL = BROWSER_malloc(strlen((char *)szNewSrc)+1);
    if (szNewDestURL)
    {
        strcpy((char *)szNewDestURL, (char *)szNewSrc);
        dest->szSrc = szNewDestURL;

        /* CQ9244 WG : Flag whether this as an MPEG I-frame image */
        if (SRC_IS_MPEG_FILE(szNewSrc))
        {
            dest->flags |= IMAGE_FLAG_IS_MPEG_IFRAME;
        }
        else
        {
            dest->flags &= ~IMAGE_FLAG_IS_MPEG_IFRAME;
        }
    }
    else
    {
        Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"SetNamedImageSrc szNewDestURL");
        status = ERROR;
    }

    return status;
}

/*****************************************************************************
*
* Function Name :   ProcessNamedImageRequestList
* Description   :   Process the pending update list of named Javascript Image objects
*
* Parameters    :
* Changes       :
* Returns       :
*
*****************************************************************************/
static void ProcessNamedImageRequestList(void)
{
    NAMED_IMAGE_REQUEST_LIST *tmp = NULL;

    while(f_namedImageRequestList && !g_bLoadingImage)
    {
        tmp = f_namedImageRequestList;
        f_namedImageRequestList = f_namedImageRequestList->next;

        Image_ChangeNamedImageObjectSrc(tmp->frame,
                                        tmp->jsobjImage,
                                        tmp->szSrc);
        BROWSER_free(tmp->szSrc);
        BROWSER_free(tmp);
    }
}

#ifdef VIDEOPLANE_SUPPORTED
/*****************************************************************************
*
* Function Name :   Image_AddVideoObject
* Description   :   Prepare to draw a video window in the given position
*
* Parameters    :
* Changes       :
* Returns       :
*
*****************************************************************************/

STATUS Image_AddVideoObject(USHORT width, USHORT height, USHORT border, IMAGE_ALIGN align)
{
    TAG tag;

    /* Not actually an image, but embedded tv picture */
    tag = AddBitmapObject( width, height, border, align, TT_VIDEO);
    if (tag)
    {
        if( g_bAnchorOn ) /* need to refer back to this */
        {
            AddLinkElement(tag);
        }
    }
    else
    {
#ifdef REPORT_WARNINGS
        Browser_ReportWarning("Failed to display tv: image - probably a size failure\n");
#endif
    }
    return(OK);
}

#endif /* VIDEOPLANE_SUPPORTED */

/*****************************************************************************
*
* Function Name :   RequestImageObject
* Description   :   Common code used to request loading image objects
*
* Parameters    :
* Changes       :
* Returns       :
*
*****************************************************************************/
static STATUS RequestImageObject(FRAME *frame, UBYTE *full_name, CONTENT_TYPE img_type,
                                 TAG obj_tag, JSObject *jsobjImage, IMAGE_ALIGN align)
{
    STATUS status = ERROR;
    CONTENT_OBJ *new_content_obj;
    IMAGE_REQUEST_LIST *rl=f_imageRequestListHead;
    BOOLEAN found_dup=FALSE;

    /* Don't add MPEG files (still frames) to the duplicate list as they are handled in a totally different
       manner to normal bitmaps */
    if (!SRC_IS_MPEG_FILE(full_name))
    {
        while ((rl != NULL) )
        {
            if (strcmp((char *)rl->szSrc,(char *)full_name) == 0)
            {
                /* Found that the image has already been requested. Fill in the duplicates list for this request */
                DUPLICATE_REQUEST *dr;
                USHORT x,y;
                TAG image_area;

                APIGetOSDObjectPos((obj_tag ? obj_tag : rl->tag), &x, &y);
                APIGetOSDObjectArea((obj_tag ? obj_tag : rl->tag), &image_area);

                dr = BROWSER_malloc (sizeof(DUPLICATE_REQUEST));
                if (dr != NULL)
                {
                    memset(dr, 0, sizeof(DUPLICATE_REQUEST));
                    dr->x = x;
                    dr->y = y;
                    dr->area = image_area;
                    /* Save the destination tag so we can retrieve the size and format */
                    dr->obj_tag = (obj_tag ? obj_tag : rl->tag);
                    /* Save the source image size for when we copy it later */
                    APIGetOSDObjectSize((rl->tag ? rl->tag : obj_tag), &dr->src_height, &dr->src_width);
                    dr->next = NULL;

                    /* If the image is a named image, or has been drawn on the offscreen area, update size/pos info */
                    if (jsobjImage || (image_area==bg_area))
                    {
                        USHORT width,height;
                        APIGetOSDObjectSize(dr->obj_tag, &height, &width);

                        UpdateNamedImageObject(jsobjImage, x, y, width, height, obj_tag);
                    }
                }
                if (rl->duplicates)
                {
                    DUPLICATE_REQUEST *plist=rl->duplicates;
                    while (plist->next)
                    {
                        plist = plist->next;
                    }
                    plist->next = dr;
                }
                else
                {
                    rl->duplicates = dr;
                }

                found_dup=TRUE;
                break; /* out of the while loop */
            }
            rl = rl->next;
        }
    }
    if (found_dup)
    {
        status = OK;
    }
    else
    {
        new_content_obj = RequestContentObject( full_name, img_type);
        if ( new_content_obj != NULL )
        {
            IMAGE_REQUEST_LIST *request;

            new_content_obj->frame = frame;
            g_bLoadingImage = TRUE;

            /* create a new item */
            request = BROWSER_malloc(sizeof(IMAGE_REQUEST_LIST));
            if (request)
            {
                memset(request, 0, sizeof(IMAGE_REQUEST_LIST));
                request->tag = obj_tag;
                request->frame = frame;
                request->duplicates = NULL;
                request->szSrc = (UBYTE *)BROWSER_malloc(strlen((char *)full_name)+1);
                if (request->szSrc)
                {
                    strcpy ((char *)request->szSrc,(char *)full_name);

                    request->next = NULL;
                    if (f_imageRequestListHead==NULL)
                    {
                        f_imageRequestListHead = request;
                    }
                    else
                    {
                        IMAGE_REQUEST_LIST *entry=f_imageRequestListHead;
                        /* skip to the end of the list */
                        while (entry->next)
                        {
                            entry = entry->next;
                        }
                        entry->next = request;
                    }
                    status = OK;
                }
                else
                {
                    Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"RequestImageObject: request->szSrc");
                }
            }
            else
            {
                Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"RequestImageObject: request");
            }

            if (status == OK)
            {
                if (img_type == CT_IMAGE_KNOWN_SIZE)
                {
                    TAG image_area;

                    APIGetOSDObjectArea(obj_tag, &image_area);

                    /* If the image is a named image, or has been drawn on the offscreen area, update size/pos info */
                    if (jsobjImage || (image_area==bg_area))
                    {
                        USHORT x,y;
                        USHORT width,height;

                        APIGetOSDObjectPos(obj_tag, &x, &y);
                        APIGetOSDObjectSize(obj_tag, &height, &width);

                        UpdateNamedImageObject(jsobjImage, x, y, width, height, obj_tag);
                    }
                }
                else
                {
                    UNKNOWN_IMAGE *unknown_image;
                    unknown_image = BROWSER_malloc(sizeof(UNKNOWN_IMAGE));
                    if (unknown_image)
                    {
                        memset(unknown_image, 0, sizeof(UNKNOWN_IMAGE));
                        unknown_image->image_align = align;
                        unknown_image->content_obj = new_content_obj;
                        unknown_image->jsobjImage = jsobjImage;

                        if (request)
                        {
                            request->unknown_image = unknown_image;
                        }

                        status = STATUS_DEFER_DEFAULT;
                    }
                    else
                    {
                        Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"Image_AddBitmap: unknown_image");
                        status = OK;
                    }
                }
            }
        }
    }
    return(status);
}

/*****************************************************************************
*
* Function Name : GetNamedImageForJsObject
* Description   : Gets the named image entry (from the named image list) for
*                 a given JS image object
*
* Arguments     : IN: obj - JS image object
* Modifies      :
* Returns       : Pointer to the named image entry
*
*****************************************************************************/
NAMEDIMAGELIST *GetNamedImageForJsObject(JSObject *obj)
{
    NAMEDIMAGELIST *entry = f_namedImageList;

    while (entry != NULL)
    {
        if (entry->jsobjImage == obj)
        {
            break;
        }
        entry = entry->next;
    }
    return entry;
}


