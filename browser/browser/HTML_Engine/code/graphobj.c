/*****************************************************************************
*  Copyright (c) 2000 - 2004 : NDS Ltd
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published, adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name     : HTML Engine
*  Task/Module Name : Graphic object
*  File Name        : graphobj.c
*  Author           : Will Gibson
*  Creation Date    : 05/08/2004
*
*  Description      : Handles the display and removal of graphic objects for
*                     the purpose of supporting subtitles and overt
*                     fingerprinting.
*
******************************************************************************
*
*  Modification History
*  --------------------
*
*  $Revision:   1.6.1.0  $$Author:   sujayb  $$Date:   Feb 09 2007 10:28:20  $
*
******************************************************************************/

#include <string.h>

#include "brow_cfg.h"

#ifdef SUBTITLE_FINGERPRINT_SUPPORTED

#include "type.h"
#if API >= 40
#include "xtvtypes.h"
#endif
#include "apitype.h"
#include "apigui.h"
#include "apigui32.h"
#include "apiscrmn.h"
#include "apiinit.h"
#include "api_cmm.h"
#include "apiofs.h"
#include "api_ieng.h"
#include "jsapi.h"

#include "graphobj.h"
#include "frame.h"
#include "browser.h"
#include "jsapi.h"
#include "contobj.h"
#include "bpalette.h"
#include "htmltag.h"
#include "css.h"
#include "javascr.h"
#include "api_dvci.h"

/* Initial palette checksum value */
#define INIT_CHECKSUM_VALUE     (5381)

/* Maximum number of subtitles supported at once */
#define MAX_SUBTITLES           (5)

/* Invalid OSD coordinate value */
#define INVALID_COORDINATE      (0xFFFF)

/* Invalid Finger Print Co-ordinate */
#define FINGER_PRINT_XY_INVALID  (0xFFFF)

/* Graphic object data slot. Stores details of the object and offscreen
   X and Y position of area that was copied offscreen just before the
   graphic object was displayed. */
typedef struct
{
    TAG tag;
    GRAPHIC_OBJ_TYPE type;
    GRAPHIC_OBJ_DATA data;
    USHORT offscreenX;
    USHORT offscreenY;
} GO_DATA;

/* Subtitle graphic object data. Stores graphic object slots for
   subtitles; the palette closest match lookup table and the
   checksum of the last subtitle palette that was received. */
typedef struct
{
    ULONG paletteChecksum;
    UBYTE paletteLookup[1 << BROWSER_BPP];
    GO_DATA slots[MAX_SUBTITLES];
} SUBTITLE_DATA;

static void DisplaySubtitle(TAG tag);
static void DisplaySubtitleCanvas(TAG tag);
static void DisplayFingerprint(TAG tag);
static void DisplayFingerprintCanvas(TAG tag);
static void RenderGraphicObject(UBYTE *data, USHORT x, USHORT y, USHORT w, USHORT h, UBYTE *pal, USHORT numColours, BPP bpp);
static STATUS SaveGOArea(GO_DATA *go);
static void RestoreGOArea(GO_DATA *go);
static GO_DATA *FindFreeSubtitleGO(void);
static GO_DATA *FindSubtitleGOByTag(TAG tag);
static void HideSubtitle(TAG tag);
static void HideAllSubtitles(void);
static void HideFingerprint(void);
static void FreeSubtitleData(void);
static void FreeFingerprintData(void);
static void GeneratePaletteLookup(OSDYUVCOLOUR *input, UBYTE *output, USHORT numColours);
static ULONG CalculateDataChecksum(UBYTE *data, USHORT length);

#ifdef MULTIPLE_GO_SUPPORTED
static void DisplaySubtitleEx(TAG tag);
static void RenderGraphicObjectEx(TAG area, UBYTE *data, USHORT x, USHORT y, USHORT w, USHORT h, UBYTE *pal, USHORT numColours, BPP bpp);
#endif /* MULTIPLE_GO_SUPPORTED ends */
/* Canvas for holding the Graphic object (FP/Subtitle) bitmap */
static DavinciCanvas *f_GO_OSD_Canvas = NULL;

/* Subtitle data */
static SUBTITLE_DATA *f_subtitleData = NULL;

/* Flag that indicates whether fingerprints are enabled */
static BOOLEAN f_bFingerprintsEnabled = TRUE;

/* Fingerprint graphic object data */
static GO_DATA *f_fingerprintGO = NULL;

/* Place holder for user specified fingerprint location.*/
static  USHORT f_u16UserFingerPrintX = FINGER_PRINT_XY_INVALID;
static  USHORT f_u16UserFingerPrintY = FINGER_PRINT_XY_INVALID;

/*****************************************************************************
*
* Function Name : InitGraphicObjects
* Description   : Initialises graphics objects
*
* Arguments     :
* Modifies      :
* Returns       : OK if successful
*
*****************************************************************************/
STATUS InitGraphicObjects(void)
{
    /* Claim control of the fullscreen OSD */
    STATUS status = OK; /*APISetCoreConfigParam(INTERACTIVE_APP_RUNNING, (TAG)TRUE);*/

    /* Fingerprints are enabled by default */
    f_bFingerprintsEnabled = TRUE;

    /* Set the default X and Y co-ordinates for Finger Print */
    f_u16UserFingerPrintX = FINGER_PRINT_XY_INVALID;
    f_u16UserFingerPrintY = FINGER_PRINT_XY_INVALID;

    return status;
}

/*****************************************************************************
*
* Function Name : CleanupGraphicObjects
* Description   : Frees all memory allocated for the handling of graphics
*                 objects
*
* Arguments     :
* Modifies      :
* Returns       : OK always
*
*****************************************************************************/
STATUS CleanupGraphicObjects(void)
{
    STATUS status = OK;

    /* Free all subtitle data */
    FreeSubtitleData();

    /* Free all fingerprint data */
    FreeFingerprintData();

    /* Free the FP Canvas on browser exit */
    if(f_GO_OSD_Canvas != NULL)
    {
        status = APIDavinci_DestroyCanvas(&f_GO_OSD_Canvas);
        if(status != OK)
        {
            #ifdef REPORT_WARNINGS
                Browser_ReportWarning("\n CleanupGraphicObjects -> APIDavinci_DestroyCanvas Failed");
            #endif
        }

        f_GO_OSD_Canvas = NULL;
    }

    return OK;
}


/*****************************************************************************
*
* Function Name : SetFingerPrintUserXY
* Description   : Sets the X and Y co-ordinates of the finger print Text.
*
* Arguments     : IN: s16UserGivenX - User Requested X-Coordinate for Finger Print.
*                 IN: s16UserGivenY - User Requested Y-Coordinate for Finger Print.
* Modifies      :
* Returns       : OK if successful or ERROR otherwise
*
*****************************************************************************/
STATUS SetFingerPrintUserXY(USHORT u16UserSpecifiedX, USHORT u16UserSpecifiedY)
{
  /*Copy to local static variables, Use the same, when core-API is called.*/
  f_u16UserFingerPrintX = u16UserSpecifiedX;
  f_u16UserFingerPrintY = u16UserSpecifiedY;
  return OK;
}


/*****************************************************************************
*
* Function Name : EnableGraphicObjects
* Description   : Enables/disables a particular type of graphic objects i.e.
*                 subtitles or fingerprinting
*
* Arguments     : IN: type    - Type of graphic objects to enable/disable. The
*                               following types are supported: SUBTITLE,
*                               FINGERPRINT
*                 IN: bEnable - Boolean flag that indicates whether to enable
*                               or disable the graphic objects. Set to TRUE
*                               to enable or FALSE otherwise.
* Modifies      :
* Returns       : OK if successful or ERROR otherwise
*
*****************************************************************************/
STATUS EnableGraphicObjects(GRAPHIC_OBJ_TYPE type, BOOLEAN bEnable)
{
    STATUS status = OK;

    if (type == SUBTITLE)
    {
        if((bEnable) && (f_subtitleData == NULL) )
        {
            /* Allocate memory for subtitle data */
            f_subtitleData = BROWSER_malloc(sizeof(SUBTITLE_DATA));

            if (f_subtitleData != NULL)
            {
                /* Initialise subtitle data slots */
                memset(f_subtitleData, 0, sizeof(SUBTITLE_DATA));
            }
            else
            {
                status = ERROR;
            }
        }

        if (status == OK)
        {
            /* Notify the Core that we wish to receive subtitle events */
            status = APISetCoreConfigParam(ENABLE_INTERACTIVE_APPS_SUBTITLES, (TAG)bEnable);
        }

        /* Free all subtitle data if we are either disabling subtitles or
           there was a problem allocating memory for subtitle data */
        if (!bEnable || (status == ERROR))
        {
            FreeSubtitleData();
        }
    }
    else if (type == FINGERPRINT)
    {
        f_bFingerprintsEnabled = bEnable;
    }
    return status;
}

/*****************************************************************************
*
* Function Name : DisplayGraphicObject
* Description   : Displays a graphic object. The graphic object can be either
*                 a subtitle or a fingerprint.
*
* Arguments     : IN: tag  - Identifier for graphic object
*                 IN: type - Type of graphic object. The following values are
*                            supported: SUBTITLE, FINGERPRINT.
* Modifies      :
* Returns       : OK always
*
*****************************************************************************/
STATUS DisplayGraphicObject(TAG tag, GRAPHIC_OBJ_TYPE type)
{
    if (type == SUBTITLE)
    {
        DisplaySubtitle(tag);
    }
    else if (type == FINGERPRINT)
    {
        DisplayFingerprint(tag);
    }
    else if (type == SUBTITLE_CANVAS)
    {
        DisplaySubtitleCanvas(tag);
    }
    else if (type == FINGERPRINT_CANVAS)
    {
        DisplayFingerprintCanvas(tag);
    }
#ifdef MULTIPLE_GO_SUPPORTED
    else if(type == COMPOSITE_GRAPHIC_OBJECT_TYPE)
    {
        DisplaySubtitleEx(tag);
    }
#endif /* MULTIPLE_GO_SUPPORTED ends */
    else
    {
        #ifdef REPORT_WARNINGS
            Browser_ReportWarning("\n DisplayGraphicObject -> unknown type of GO : %d ", type);
        #endif
    }
    return OK;
}

/*****************************************************************************
*
* Function Name : RemoveGraphicObject
* Description   : Removes a graphic object from view. The graphic object can
*                 be either a subtitle or a fingerprint.
*
* Arguments     : IN: tag - ID of graphic object
* Modifies      :
* Returns       : OK always
*
*****************************************************************************/
STATUS RemoveGraphicObject(TAG tag)
{
    /* If we are currently displaying a fingerprint that matches
       the graphic object ID provided */
    if ((f_fingerprintGO != NULL) &&
        (f_fingerprintGO->tag == tag))
    {
        /* Notify JavaScript that we are about to remove the fingerprint */
        JavaScriptHandleFingerprintNotify(FALSE);

        /* Free the fingerprint data. This will also hide the fingerprint. */
        FreeFingerprintData();
    }
    /* Otherwise attempt to hide a subtitle */
    else
    {
        HideSubtitle(tag);
    }

    return OK;
}

/*****************************************************************************
*
* Function Name : DisplaySubtitle
* Description   : Displays a given subtitle graphic object
*
* Arguments     : IN: tag - ID of subtitle
* Modifies      :
* Returns       :
*
*****************************************************************************/
static void DisplaySubtitle(TAG tag)
{
    GO_DATA *go = FindFreeSubtitleGO();

    if (go != NULL)
    {
        STATUS status = APIGetGraphicObjectData(tag, &(go->data));

        if (status == OK)
        {
            USHORT numColours = go->data.properties.num_colours;
            UBYTE *data;

            /* Store the identifier - this also marks the slot as used */
            go->tag = tag;

            /* Attempt to lock the CMM memory for the subtitle bitmap */
            status = APIMemoryLock(go->data.datatag, (void **)&data);

            if (status == OK)
            {
                OSDYUVCOLOUR *pal = (OSDYUVCOLOUR *)data;

                /* Generate a checksum for the palette */
                ULONG checksum = CalculateDataChecksum((UBYTE *)pal, (USHORT)(numColours * sizeof(OSDYUVCOLOUR)));

                /* Only generate the palette lookup table if the palette has
                   changed since the last subtitle */
                if (checksum != f_subtitleData->paletteChecksum)
                {
                    GeneratePaletteLookup(pal, f_subtitleData->paletteLookup, numColours);
                    f_subtitleData->paletteChecksum = checksum;
                }

                /* Copy for the area on screen where the subtitle will
                   be displayed to the offscreen area */
                status = SaveGOArea(go);

                /* Only display the subtitles if we were able to copy the graphic
                   object area to offscreen. */
                if (status == OK)
                {
                    /* Render the subtitle */
                    RenderGraphicObject(data + (sizeof(OSDYUVCOLOUR) * numColours),
                                        go->data.x,
                                        go->data.y,
                                        go->data.width,
                                        go->data.height,
                                        f_subtitleData->paletteLookup,
                                        numColours,
                                        go->data.properties.bits_per_pixel);
                }

                /* Free the CMM memory */
                APIMemoryRelease(&(go->data.datatag));
            }
        }
    }
}

/*****************************************************************************
*
* Function Name : DisplayFingerprint
* Description   : Displays a given fingerprint graphic object
*
* Arguments     : IN: tag - ID of fingerprint
* Modifies      : f_fingerprintGO
* Returns       :
*
*****************************************************************************/
static void DisplayFingerprint(TAG tag)
{
	if(f_fingerprintGO != NULL)
	{
		FreeFingerprintData();
	}
    /* If fingerprints are enabled and we are not already showing a fingerprint */
    if (f_bFingerprintsEnabled && (f_fingerprintGO == NULL))
    {
        GO_DATA *go = BROWSER_malloc(sizeof(GO_DATA));

        if (go != NULL)
        {
            STATUS status;

            memset(go, 0, sizeof(GO_DATA));

            /* Store the fingerprint ID */
            go->tag = tag;

            /* Get the Core graphic object data */
            status = APIGetGraphicObjectData(tag, &(go->data));

            if (status == OK)
            {
                USHORT numColours = go->data.properties.num_colours;

                /* Allocate memory for the palette lookup table */
                UBYTE *paletteLookup = BROWSER_malloc(numColours);

                /* Check whether user specified any co-ordinates. */
                if(FINGER_PRINT_XY_INVALID != f_u16UserFingerPrintX)
                {
                  /* User specified X and Y co-ordinates. */
                  go->data.x = f_u16UserFingerPrintX;
                  go->data.y = f_u16UserFingerPrintY;
                }

                if (paletteLookup != NULL)
                {
                    UBYTE *data;

                    /* Attempt to lock the CMM memory for the fingerprint bitmap data */
                    status = APIMemoryLock(go->data.datatag, (void **)&data);

                    if (status == OK)
                    {
                        OSDYUVCOLOUR *pal = (OSDYUVCOLOUR *)data;

                        /* Notify JavaScript that we are about to display a fingerprint */
                        JavaScriptHandleFingerprintNotify(TRUE);

                        /* Convert the supplied palette */
                        GeneratePaletteLookup(pal, paletteLookup, numColours);

                        /* Copy for the area on screen where the fingerprint will
                           be displayed to the offscreen area */
                        SaveGOArea(go);

                        /* Render the fingerprint regardless of whether we copied the
                           graphic object area to offscreen */
                        RenderGraphicObject(data + (sizeof(OSDYUVCOLOUR) * numColours),
                                            go->data.x,
                                            go->data.y,
                                            go->data.width,
                                            go->data.height,
                                            paletteLookup,
                                            numColours,
                                            go->data.properties.bits_per_pixel);

                        /* Free the CMM memory */
                        APIMemoryRelease(&(go->data.datatag));

                        /* Store a reference to the graphic object data */
                        f_fingerprintGO = go;
                    }
                    /* Free memory for the palette lookup table */
                    BROWSER_free(paletteLookup);
                }
                /* paletteLookup == NULL */
                else
                {
                    BROWSER_free(go);
                }
            }
            /* status != OK */
            else
            {
                BROWSER_free(go);
            }
        }
    }

}

/*****************************************************************************
*
* Function Name : DisplayFingerprintCanvas
* Description   : Displays a given fingerprint graphic object on a canvas
*
* Arguments     : IN: tag - ID of fingerprint
* Modifies      : f_fingerprintGO
* Returns       :
*
*****************************************************************************/
static void DisplayFingerprintCanvas(TAG tag)
{
	if(f_fingerprintGO != NULL)
	{
		FreeFingerprintData();
	}

    /* If fingerprints are enabled and we are not already showing a fingerprint */
    if (f_bFingerprintsEnabled && (f_fingerprintGO == NULL))
    {
        GO_DATA *go = BROWSER_malloc(sizeof(GO_DATA));

        if (go != NULL)
        {
            STATUS status;

            memset(go, 0, sizeof(GO_DATA));

            /* Store the fingerprint ID */
            go->tag = tag;
            go->type = FINGERPRINT_CANVAS;

            /* Get the Core graphic object data */
            status = APIGetGraphicObjectData(tag, &(go->data));
            if (status == OK)
            {
                /* Check whether user specified any co-ordinates. */
                if(FINGER_PRINT_XY_INVALID != f_u16UserFingerPrintX)
                {
					/* User specified X and Y co-ordinates. */
					go->data.x = f_u16UserFingerPrintX;
					go->data.y = f_u16UserFingerPrintY;
                }

                    /* Notify JavaScript that we are about to display a fingerprint */
                    JavaScriptHandleFingerprintNotify(TRUE);

                    /* Copy for the area on screen where the fingerprint will
					be displayed to the offscreen area */
                    SaveGOArea(go);

                if( f_GO_OSD_Canvas == NULL )
                {
                    status = APIDavinci_CreateCanvas((UBYTE *)"VISIBLE_SCREEN",
						0,
						0,
						APIDavinci_GetCurrentOSDWidth(),
						APIDavinci_GetCurrentOSDHeight() - 4,
    					&f_GO_OSD_Canvas);

                    if(status != OK)
                    {
                        #ifdef REPORT_WARNINGS
                            Browser_ReportWarning("\n DisplayFingerprintCanvas -> APIDavinci_CreateCanvas (VISIBLE CANVAS)Failed");
                        #endif

                    }

                }

                if(f_GO_OSD_Canvas != NULL)
                {
					/* Perform the blit */
					status = APIDavinci_Blit((DavinciCanvas *)f_GO_OSD_Canvas,
						go->data.x,
						go->data.y,
						((go->data.x + go->data.width)),
						((go->data.y + go->data.height)),
						(DavinciCanvas *)go->data.datatag,
						0,
						0,
						(go->data.width),
						(go->data.height),
						0,
						1);

        				if(status != OK)
        				{
                            #ifdef REPORT_WARNINGS
                                Browser_ReportWarning("\n DisplayFingerprintCanvas -> APIDavinci_Blit Failed");
                            #endif
        				}

						status = APIDavinci_DestroyCanvas((DavinciCanvas **)&go->data.datatag);
                        if(status != OK)
        				{
                            #ifdef REPORT_WARNINGS
                                Browser_ReportWarning("\n DisplayFingerprintCanvas -> APIDavinci_DestroyCanvas Failed");
                            #endif
        				}
                }

                /* Store a reference to the graphic object data */
                f_fingerprintGO = go;
            }
            else
            {
                #ifdef REPORT_WARNINGS
                    Browser_ReportWarning("\n DisplayFingerprintCanvas -> APIGetGraphicObjectData Failed");
                #endif
            }
        }
        else /*go != NULL*/
        {
            #ifdef REPORT_WARNINGS
                Browser_ReportWarning("\n DisplayFingerprintCanvas -> BROWSER_malloc Failed");
            #endif

            BROWSER_free(go);
        }
    }
}


/*****************************************************************************
*
* Function Name : DisplaySubtitle
* Description   : Displays a given subtitle graphic object
*
* Arguments     : IN: tag - ID of subtitle
* Modifies      :
* Returns       :
*
*****************************************************************************/
static void DisplaySubtitleCanvas(TAG tag)
{
    GO_DATA *go = FindFreeSubtitleGO();

    if (go != NULL)
    {
        STATUS status = APIGetGraphicObjectData(tag, &(go->data));

        if (status == OK)
        {
            /* Store the identifier - this also marks the slot as used */
            go->tag = tag;
            go->type = SUBTITLE_CANVAS;

                /* Copy for the area on screen where the subtitle will
                   be displayed to the offscreen area */
                status = SaveGOArea(go);

                /* Only display the subtitles if we were able to copy the graphic
                   object area to offscreen. */
			if( f_GO_OSD_Canvas == NULL )
                {
                    status = APIDavinci_CreateCanvas((UBYTE *)"VISIBLE_SCREEN",
						0,
						0,
						APIDavinci_GetCurrentOSDWidth(),
						APIDavinci_GetCurrentOSDHeight()-4,
						&f_GO_OSD_Canvas);

				if(status != OK)
                    {
                        #ifdef REPORT_WARNINGS
                            Browser_ReportWarning("\n DisplaySubtitleCanvas -> APIDavinci_CreateCanvas (VISIBLE CANVAS)Failed");
                        #endif
				}
			}

			if(f_GO_OSD_Canvas != NULL)
			{
				/* Perform the blit */
                status = APIDavinci_Blit((DavinciCanvas *)f_GO_OSD_Canvas,
                    go->data.x,
                    go->data.y,
                    ((go->data.x + go->data.width)),
                    ((go->data.y + go->data.height)),
                    (DavinciCanvas *)go->data.datatag,
                    0,
                    0,
                    (go->data.width),
                    (go->data.height),
                    0,
                    1);

                if(status != OK)
                {
                    #ifdef REPORT_WARNINGS
                        Browser_ReportWarning("\n DisplaySubtitleCanvas -> APIDavinci_Blit Failed");
                    #endif
                }

                status = APIDavinci_DestroyCanvas((DavinciCanvas **)&go->data.datatag);
                if(status != OK)
                {
                    #ifdef REPORT_WARNINGS
                        Browser_ReportWarning("\n DisplaySubtitleCanvas -> APIDavinci_DestroyCanvas Failed");
                    #endif
                }
			}
		}
		else
		{
            #ifdef REPORT_WARNINGS
                Browser_ReportWarning("\n DisplaySubtitleCanvas -> APIGetGraphicObjectData Failed");
            #endif
		}
	}
	else /*go != NULL*/
	{
        #ifdef REPORT_WARNINGS
            Browser_ReportWarning("\n DisplaySubtitleCanvas -> G0 == NULL ");
        #endif
	}
}

/*****************************************************************************
*
* Function Name : RenderGraphicObject
* Description   : Draws a graphic object to the screen.
*
* Arguments     : IN: data       - Pointer to image data. This must never be
*                                  NULL.
*                 IN: x          - X pixel coordinate
*                 IN: y          - Y pixel coordinate
*                 IN: w          - Width of image
*                 IN: h          - Height of image
*                 IN: pal        - Pointer to the palette entry lookup table.
*                                  This must never be NULL.
*                 IN: numColours - Number of image colours
*                 IN: bpp        - Bits per pixel
* Modifies      :
* Returns       :
*
*****************************************************************************/
static void RenderGraphicObject(UBYTE *data, USHORT x, USHORT y, USHORT w, USHORT h,
                                UBYTE *pal, USHORT numColours, BPP bpp)
{
    BITMAP bitmap;
    BITMAP_IMAGE image;

    /* Package up the bitmap */
    bitmap.width          = w;
    bitmap.height         = h;
    bitmap.bits_per_pixel = bpp;
    bitmap.compression    = BMP_CMPR_NONE;
    bitmap.data           = data;

    image.prefix_type = BITMAP_IMAGE_NDS_PREFIX_TYPE;
    image.bitmap_type = BITMAP_IMAGE_NDS_BITMAP_TYPE;
    image.colour_map  = pal;
    image.scale       = SF_1_1;
    image.bm          = &bitmap;

    /* Display the bitmap. NOTE: The size argument is not used by Core. */
    APIDrawImage(tarea, x, y, (UBYTE *)&image, 0);
}

/*****************************************************************************
*
* Function Name : SaveGOArea
* Description   : Copies pixels from the on-screen OSD area where a graphic
*                 object will be placed to the off-screen OSD area.
*
* Arguments     : IN/OUT: go - Pointer to the graphic object data. This must
*                              never be set to NULL. The off-screen X and Y
*                              coordinates will be set if pixels are
*                              successfully copied to the off-screen area.
*
* Modifies      :
* Returns       : OK if successful or FALSE otherwise
*
*****************************************************************************/
static STATUS SaveGOArea(GO_DATA *go)
{
    STATUS status = APIGetFreeOffscreenPosition(bg_area, go->data.width,
        go->data.height, &(go->offscreenX), &(go->offscreenY));

    if (status == OK)
    {
        /* If this fails then tough you're going to get some screen
           corruption anyway... */
        APICopyPixels(tarea, go->data.x, go->data.y, go->data.width,
            go->data.height, bg_area, go->offscreenX, go->offscreenY);
    }
    else
    {
        go->offscreenX = INVALID_COORDINATE;
    }
    return status;
}

/*****************************************************************************
*
* Function Name : RestoreGOArea
* Description   : Copies pixels that were placed in the off-screen OSD area
*                 for a given graphic object back to the on-screen OSD area
*
* Arguments     : IN: go - Pointer to the graphic object data. This must never
*                          be set to NULL.
*
* Modifies      :
* Returns       :
*
*****************************************************************************/
static void RestoreGOArea(GO_DATA *go)
{
    /* Only bother doing anything if we have successfully copied pixels
       to the off-screen area for this graphics object */
    if (go->offscreenX != INVALID_COORDINATE)
    {
        /* Copy pixels back to the on-screen area */
        APICopyPixels(bg_area, go->offscreenX, go->offscreenY, go->data.width,
            go->data.height, tarea, go->data.x, go->data.y);

        /* Release control of the off-screen position.

           WARNING: This assumes that the offscreen area is released in the
           same order that it was acquired i.e. the graphic object remove
           events are handled in the same order that the graphic object
           display events were received in. This shouldn't be a problem for
           the initial support of fingerprinting and subtitling where only
           one graphic object should be displayed at any one time. However,
           there may be a problem with future support for close captions if
           the initial caption is displayed for a longer period of time than
           subsequent captions.
        */
        APIReleaseOffscreenPosition(bg_area, go->data.width, go->data.height,
            go->offscreenX, go->offscreenY);
    }
}

/*****************************************************************************
*
* Function Name : FindFreeSubtitleGO
* Description   : Gets the first free subtitle graphic object data slot
*
* Arguments     :
* Modifies      : f_subtitleDataSlots
* Returns       : Pointer to the data slot or NULL if no such slot could be
*                 found
*
*****************************************************************************/
static GO_DATA *FindFreeSubtitleGO(void)
{
    GO_DATA *slot = NULL;

    if (f_subtitleData != NULL)
    {
        UBYTE i;

        for (i = 0; i < MAX_SUBTITLES; i++)
        {
            if (f_subtitleData->slots[i].tag == 0)
            {
                slot = &(f_subtitleData->slots[i]);
                break;
            }
        }
    }
    return slot;
}

/*****************************************************************************
*
* Function Name : FindSubtitleGOByTag
* Description   : Gets the subtitle graphic object data slot for a given
*                 graphic object tag
*
* Arguments     : IN: tag - Graphic object tag
* Modifies      :
* Returns       : Pointer to the data slot or NULL if no such slot could be
*                 found
*
*****************************************************************************/
static GO_DATA *FindSubtitleGOByTag(TAG tag)
{
    GO_DATA *slot = NULL;

    if (f_subtitleData != NULL)
    {
        UBYTE i;

        for (i = 0; i < MAX_SUBTITLES; i++)
        {
            if (f_subtitleData->slots[i].tag == tag)
            {
                slot = &(f_subtitleData->slots[i]);
                break;
            }
        }
    }
    return slot;
}

/*****************************************************************************
*
* Function Name : HideSubtitle
* Description   : Hides a subtitle and releases the off-screen area used to
*                 store the on-screen pixels that it was placed over
*
* Arguments     : IN: tag - ID of subtitle
* Modifies      :
* Returns       :
*
*****************************************************************************/
static void HideSubtitle(TAG tag)
{
    /* Search for a subtitle that matches the tag provided */
    GO_DATA *go = FindSubtitleGOByTag(tag);

    if (go != NULL)
    {
        /* Copy pixels from off-screen area to hide subtitle */
        RestoreGOArea(go);

        /* Set the tag to zero to allow the graphic object slot to be
           re-used for other subtitles */
        go->tag = 0;
    }
}

/*****************************************************************************
*
* Function Name : HideAllSubtitles
* Description   : Hides all subtitles that are currently being displayed
*
* Arguments     :
* Modifies      :
* Returns       :
*
*****************************************************************************/
static void HideAllSubtitles(void)
{
    if (f_subtitleData != NULL)
    {
        UBYTE i;

        /* Search through our subtitle graphics object data slots */
        for (i = 0; i < MAX_SUBTITLES; i++)
        {
            /* If this slot is used */
            if (f_subtitleData->slots[i].tag != 0)
            {
                /* Copy off-screen pixels back to on-screen area */
                RestoreGOArea(&(f_subtitleData->slots[i]));
            }
        }
    }
}

/*****************************************************************************
*
* Function Name : HideFingerprint
* Description   : Hides any fingerprint that is currently showing
*
* Arguments     :
* Modifies      : f_fingerprintGO
* Returns       :
*
*****************************************************************************/
static void HideFingerprint(void)
{
    if (f_fingerprintGO != NULL)
    {
        /* Copy pixels from off-screen area to hide fingerprint */
        RestoreGOArea(f_fingerprintGO);
    }
}

/*****************************************************************************
*
* Function Name : FreeSubtitleData
* Description   : Hides all subtitles and frees all memory allocated for the
*                 storage of subtitle data.
*
* Arguments     :
* Modifies      : f_subtitleData
* Returns       :
*
*****************************************************************************/
static void FreeSubtitleData(void)
{
    HideAllSubtitles();

    if (f_subtitleData != NULL)
    {
       UBYTE i;

        /* Freeup all the GO Tags  - only for dv3 */
        for (i = 0; i < MAX_SUBTITLES; i++)
        {
            if ( (f_subtitleData->slots[i].tag != 0) && (f_subtitleData->slots[i].type == SUBTITLE_CANVAS) )
            {
                APIDavinci_DestroyCanvas((DavinciCanvas **)&(f_subtitleData->slots[i].data.datatag));
            }
        }

        BROWSER_free(f_subtitleData);
        f_subtitleData = NULL;
    }
}

/*****************************************************************************
*
* Function Name : FreeFingerprintData
* Description   : Hides any fingerprint and frees all memory allocated for
*                 the storage of fingerprint data
*
* Arguments     :
* Modifies      : f_fingerprintGO
* Returns       :
*
*****************************************************************************/
static void FreeFingerprintData(void)
{
    HideFingerprint();

    if (f_fingerprintGO != NULL)
    {
        if(f_fingerprintGO->type == FINGERPRINT_CANVAS)
        {
    		APIDavinci_DestroyCanvas((DavinciCanvas **)&f_fingerprintGO->data.datatag);
        }

        BROWSER_free(f_fingerprintGO);
        f_fingerprintGO = NULL;
    }
}

/*****************************************************************************
*
* Function Name : GeneratePaletteLookup
* Description   : Generates a palette lookup table for a given YUVA palette
*                 that can be used to reference closest colour matched entries
*                 in the palette used by the HTML Engine.
*
* Arguments     : IN:  input      - Pointer to the YUVA palette. This must
*                                   never be set to NULL.
*                 OUT: output     - Pointer to the lookup table. This must
*                                   never be set to NULL.
*                 IN:  numColours - Number of entries in both the YUVA palette
*                                   and lookup table
* Modifies      :
* Returns       :
*
*****************************************************************************/
static void GeneratePaletteLookup(OSDYUVCOLOUR *input, UBYTE *output, USHORT numColours)
{
    USHORT i;
    OSDRGBCOLOUR rgb;

    /* For each YUV palette entry */
    for (i = 0; i < numColours; i++)
    {
        /* Convert to RGB */
        APIYuv2Rgb(&input[i], &rgb);

        /* Find a closest colour match in the currently loaded palette */
        output[i] = NearestColourRGBA(rgb.r, rgb.g, rgb.b, input[i].transp);
    }
}

/*****************************************************************************
*
* Function Name : CalculateDataChecksum
* Description   : Calculates a checksum for a given length of data
*
* Arguments     : IN: data   - Pointer to data
*                 IN: length - Length of data to determine checksum for
* Modifies      :
* Returns       : Checksum value
*
*****************************************************************************/
static ULONG CalculateDataChecksum(UBYTE *data, USHORT length)
{
    ULONG checksum = INIT_CHECKSUM_VALUE;
    ULONG i;

    for (i = 0; i < length; data++, i++)
    {
        checksum += (checksum << 5) + *data;
    }
    return checksum;
}


#ifdef MULTIPLE_GO_SUPPORTED
/*****************************************************************************
*
* Function Name : RenderGraphicObjectEx
* Description   : Draws a graphic object to the screen.
*
* Arguments     : IN: area       - Target OSD area tag.
*                 IN: data       - Pointer to image data. This must never be
*                                  NULL.
*                 IN: x          - X pixel coordinate
*                 IN: y          - Y pixel coordinate
*                 IN: w          - Width of image
*                 IN: h          - Height of image
*                 IN: pal        - Pointer to the palette entry lookup table.
*                                  This must never be NULL.
*                 IN: numColours - Number of image colours
*                 IN: bpp        - Bits per pixel
* Modifies      :
* Returns       :
*
*****************************************************************************/
static void RenderGraphicObjectEx(TAG area, UBYTE *data, USHORT x, USHORT y, USHORT w, USHORT h,
                                UBYTE *pal, USHORT numColours, BPP bpp)
{
    BITMAP bitmap;
    BITMAP_IMAGE image;

    /* Package up the bitmap */
    bitmap.width          = w;
    bitmap.height         = h;
    bitmap.bits_per_pixel = bpp;
    bitmap.compression    = BMP_CMPR_NONE;
    bitmap.data           = data;

    image.prefix_type = BITMAP_IMAGE_NDS_PREFIX_TYPE;
    image.bitmap_type = BITMAP_IMAGE_NDS_BITMAP_TYPE;
    image.colour_map  = pal;
    image.scale       = SF_1_1;
    image.bm          = &bitmap;

    /* Display the bitmap. NOTE: The size argument is not used by Core. */
    APIDrawImage(area, x, y, (UBYTE *)&image, 0);
}


/*****************************************************************************
*
* Function Name : DisplaySubtitleEx
* Description   : DisplaySubtitle extended to fix DBS subtitle wipe effects.
*
* Arguments     : IN: go_tag   - Pointer to subtitle data
*
* Returns       : None.
*
*****************************************************************************/
void DisplaySubtitleEx(void *go_tag)
{
	GO_DATA *go=NULL;
	GO_DATA *main_go[MAX_SUBTITLES]={NULL};

	USHORT tX[MAX_SUBTITLES],tY[MAX_SUBTITLES];
	BOOLEAN f_drawsubtitile[MAX_SUBTITLES]={FALSE};

	USHORT subtitleCount = 5;
	TAG tag;
	UBYTE irg;
	void *tags_store[MAX_SUBTITLES];

	/* Get number of available graphic objects.*/
	APIGetNumberOfGraphicObjects(go_tag, &subtitleCount);

	/* Get available graphic objects.*/
	APIGetTagsFromCompositeGraphicObject(go_tag, &subtitleCount, (TAG*)(&tags_store[0]));

	/* Draw all graphic objects on offscreen canvas to avoid wipe effects.*/
	for (irg = 0; irg < subtitleCount; irg++)
	{
		/* Find a free slot to store this subtitle.*/
		go = main_go[irg] = FindFreeSubtitleGO();

		if (go != NULL)
		{
			STATUS status;

			tag = tags_store[irg];

			/* Get subtitle data from core.*/
			status = APIGetGraphicObjectData(tag, &(go->data));

			if (status == OK)
			{
				USHORT numColours = go->data.properties.num_colours;
				UBYTE *data;

				/* Store the identifier - this also marks the slot as used */
				go->tag = tag;

				/* Attempt to lock the CMM memory for the subtitle bitmap */
				status = APIMemoryLock(go->data.datatag, (void **)&data);
				if (status == OK)
				{
					OSDYUVCOLOUR *pal = (OSDYUVCOLOUR *)data;

					/* Generate a checksum for the palette */
					ULONG checksum = CalculateDataChecksum((UBYTE *)pal, (USHORT)(numColours * sizeof(OSDYUVCOLOUR)));

					/* Only generate the palette lookup table if the palette has
					   changed since the last subtitle */
					if (checksum != f_subtitleData->paletteChecksum)
					{
						GeneratePaletteLookup(pal, f_subtitleData->paletteLookup, numColours);
						f_subtitleData->paletteChecksum = checksum;
					}

					/* Copy for the area on screen where the subtitle will
					be displayed to the offscreen area */
					status = SaveGOArea(go);

					/* Only display the subtitles if we were able to copy the graphic
					object area to offscreen. */
					if (status == OK)
					{
						/* Request offscreen area to draw current subtitle.*/
						status = APIGetFreeOffscreenPosition(bg_area,
										go->data.width,go->data.height,
										&tX[irg], &tY[irg]);

						if(status == OK)
						{
							/* Render the subtitle */
							RenderGraphicObjectEx(bg_area, data + (sizeof(OSDYUVCOLOUR) * numColours),
											tX[irg], tY[irg],go->data.width,go->data.height,
											f_subtitleData->paletteLookup, numColours,
											go->data.properties.bits_per_pixel);
							f_drawsubtitile[irg]=TRUE;
						}
						else
						{
							/* Render subtitle on visible screen. */
							RenderGraphicObjectEx(tarea, data + (sizeof(OSDYUVCOLOUR) * numColours),
								go->data.x, go->data.y,	go->data.width,	go->data.height,
								f_subtitleData->paletteLookup, numColours,
								go->data.properties.bits_per_pixel);
						}
					}
				}
			}
		}
	}

	for (irg = 0; irg < subtitleCount; irg++)
	{
		if(TRUE == f_drawsubtitile[irg])
		{
			go = main_go[irg];

			/* Copy subtitle area from off screen to visible screen.*/
			APICopyPixels(bg_area, tX[irg], tY[irg],
						go->data.width, go->data.height,
						tarea, go->data.x, go->data.y);

			/* Release offscreen area.*/
			APIReleaseOffscreenPosition(bg_area, go->data.width, go->data.height, tX[irg], tY[irg]);

			/* Free the CMM memory */
			APIMemoryRelease(&(go->data.datatag));
		}
	}
}
#endif /* #ifdef MULTIPLE_GO_SUPPORTED ends */

#endif /* SUBTITLE_FINGERPRINT_SUPPORTED */
