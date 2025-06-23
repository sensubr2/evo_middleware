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
*  Task/Module Name    :  Hour glass management
*  File Name           :  apphour.c
*  Author              :  James Wilson
*  Originated          :
*
*  Description         :  Implementation of APPMGR Hour Glass management routines
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.3  $$Author:   HallC  $$Date:   Jun 15 2005 13:57:56  $
*
******************************************************************************/
#include <string.h>

#include "type.h"
#if API >= 40
#include "xtvtypes.h"
#endif
#include "hditype.h"
#include "apitype.h"
#include "apigui.h"
#include "apigfx.h"
#include "device.h"
#include "apisvm.h"
#include "apisienq.h"
#include "apiscrmn.h"
#include "api_cmm.h"
#include "appmgr.h"
#include "applog.h"

#if (defined _DEBUG  || defined WIN32)
    #define APPMGR_DBG(params)  APPMGR_HOURGLASS_DBG(params)
#else
    #define APPMGR_DBG(params)
#endif

#define DEFAULT_SHOW_HOURGLASS_DELAY_SECS   (4)
#define DEFAULT_LOADING_HOURGLASS_X			(48)
#define DEFAULT_LOADING_HOURGLASS_Y			(52)

/* FILE PROTOTYPES */
STATUS NewHourGlassBitmap(void);

/* MODULE GLOBALS */
extern TAG gOSDFgArea;
extern TAG gOSDBgArea;

/* 1-1 mapping of bitmap data to palette entries for 256 colour bitmaps */
static const UBYTE CM_DirectMap[] ={
    255,1,2,3,4,5,6,7,8,9,10,\
    11,12,13,14,15,16,17,18,19,\
    20,21,22,23,24,25,26,27,28,29,\
    30,31,32,33,34,35,36,37,38,39,\
    40,41,42,43,44,45,46,47,48,49,\
    50,51,52,53,54,55,56,57,58,59,\
    60,61,62,63,64,65,66,67,68,69,\
    70,71,72,73,74,75,76,77,78,79,\
    80,81,82,83,84,85,86,87,88,89,\
    90,91,92,93,94,95,96,97,98,99,\
    100,101,102,103,104,105,106,107,108,109,\
    110,111,112,113,114,115,116,117,118,119,\
    120,121,122,123,124,125,126,127,128,129,\
    130,131,132,133,134,135,136,137,138,139,\
    140,141,142,143,144,145,146,147,148,149,\
    150,151,152,153,154,155,156,157,158,159,\
    160,161,162,163,164,165,166,167,168,169,\
    170,171,172,173,174,175,176,177,178,179,\
    180,181,182,183,184,185,186,187,188,189,\
    190,191,192,193,194,195,196,197,198,199,\
    200,201,202,203,204,205,206,207,208,209,\
    210,211,212,213,214,215,216,217,218,219,\
    220,221,222,223,224,225,226,227,228,229,\
    230,231,232,233,234,235,236,237,238,239,\
    240,241,242,243,244,245,246,247,248,249,\
    250,251,252,253,254,255};

/* Hourglas is a w=25, h=42 bitmap, noncompressed=1092*/
static const UBYTE _DefaultHourglasData[] = {
    0x10,0x10,0x10,0x10,0x10,0x10,0x10,0x10,0x10,0x10,
    0x10,0x10,0x10,0x10,0x10,0x10,0x10,0x10,0x10,0x10,
    0x10,0x10,0x10,0x10,0x10,0x10,0x10,0x10,0x10,0x10,
    0x10,0x10,0x10,0x10,0x10,0x10,0x10,0x10,0x10,0x10,
    0x10,0x10,0x10,0x10,0x10,0x10,0x10,0x10,0x10,0x10,
    0x10,0x10,0x10,0x66,0xbc,0xbc,0xbc,0xbc,0xbc,0xbc,
    0xbc,0xbc,0xbc,0xbc,0xbc,0xbc,0xbc,0xbc,0xbc,0xbc,
    0x66,0x10,0x10,0x10,0x10,0x10,0x10,0x10,0x66,0xe7,
    0xe7,0xe7,0xe7,0xe7,0xe7,0xe7,0xe7,0xe7,0xe7,0xe7,
    0xe7,0xe7,0xe7,0xe7,0xe7,0x91,0x10,0x10,0x10,0x10,
    0x10,0x10,0x10,0x3b,0x66,0x66,0x66,0x66,0x66,0x66,
    0x66,0x66,0x66,0x66,0x66,0x66,0x66,0x66,0x66,0x66,
    0x3b,0x10,0x10,0x10,0x10,0x3b,0x10,0x10,0x10,0x10,
    0x10,0x10,0x10,0x10,0x10,0x10,0x10,0x10,0x10,0x10,
    0x10,0x10,0x10,0x10,0x10,0x10,0x10,0x10,0x10,0x3b,
    0x66,0x3b,0x10,0x3b,0x91,0x91,0x91,0x91,0x91,0x91,
    0x91,0x91,0x91,0x91,0x91,0x91,0x91,0x91,0x91,0x91,
    0x3b,0x10,0x3b,0x66,0x91,0xbc,0x3b,0x10,0x66,0xe7,
    0xe7,0xe7,0xe7,0xe7,0xe7,0xe7,0xe7,0xe7,0xe7,0xe7,
    0xe7,0xe7,0xe7,0xe7,0xe7,0x91,0x10,0x3b,0xbc,0xe7,
    0xbc,0x3b,0x10,0x66,0xe7,0xe7,0xe7,0xe7,0xe7,0xe7,
    0xe7,0xe7,0xe7,0xe7,0xe7,0xe7,0xe7,0xe7,0xe7,0xe7,
    0x91,0x10,0x3b,0xbc,0xe7,0xbc,0x3b,0x10,0x66,0xe7,
    0xe7,0xe7,0xbc,0xbc,0xe7,0xe7,0xbc,0xbc,0xe7,0xe7,
    0xbc,0xbc,0xe7,0xe7,0xe7,0x66,0x10,0x3b,0xbc,0xbc,
    0xbc,0x3b,0x10,0x66,0xe7,0xe7,0xe7,0x3b,0x3b,0xe7,
    0xe7,0x3b,0x3b,0xe7,0xe7,0x3b,0x3b,0xbc,0xe7,0xe7,
    0x66,0x10,0x3b,0xbc,0xbc,0xbc,0x3b,0x10,0x66,0xe7,
    0xe7,0xe7,0x66,0x3b,0x66,0x91,0x3b,0x3b,0x91,0x66,
    0x3b,0x66,0xbc,0xe7,0xe7,0x91,0x10,0x3b,0xbc,0xbc,
    0xbc,0x3b,0x10,0x91,0xe7,0xe7,0xe7,0xe7,0x91,0x3b,
    0x3b,0xbc,0xbc,0x3b,0x3b,0x91,0xe7,0xe7,0xe7,0xe7,
    0x91,0x10,0x3b,0xbc,0xbc,0xbc,0x3b,0x10,0x3b,0xbc,
    0xe7,0xe7,0xe7,0xe7,0x66,0x3b,0x91,0x91,0x3b,0x66,
    0xe7,0xe7,0xe7,0xe7,0xbc,0x3b,0x10,0x3b,0xbc,0xbc,
    0xbc,0x3b,0x10,0x10,0x3b,0xbc,0xe7,0xe7,0xe7,0xe7,
    0x91,0x3b,0x3b,0x91,0xe7,0xe7,0xe7,0xe7,0xbc,0x3b,
    0x10,0x10,0x3b,0xbc,0xbc,0xbc,0x91,0x3b,0x10,0x10,
    0x3b,0xbc,0xe7,0xe7,0xe7,0xe7,0x66,0x66,0xe7,0xe7,
    0xe7,0xe7,0xbc,0x3b,0x10,0x10,0x3b,0x91,0xbc,0xbc,
    0xbc,0xbc,0x91,0x3b,0x10,0x10,0x3b,0xbc,0xe7,0xe7,
    0xe7,0xe7,0xe7,0xe7,0xe7,0xe7,0xbc,0x3b,0x10,0x10,
    0x3b,0x91,0xbc,0xbc,0xbc,0xbc,0xe7,0xbc,0x91,0x3b,
    0x10,0x10,0x3b,0xbc,0xe7,0xe7,0xbc,0xbc,0xe7,0xe7,
    0xbc,0x3b,0x10,0x10,0x3b,0x91,0xbc,0xe7,0xbc,0xbc,
    0xbc,0xbc,0xbc,0xbc,0x91,0x3b,0x10,0x10,0x3b,0xe7,
    0xe7,0x3b,0x3b,0xe7,0xe7,0x3b,0x10,0x10,0x3b,0x91,
    0xbc,0xbc,0xbc,0xbc,0xbc,0xbc,0xbc,0xbc,0xe7,0xbc,
    0x91,0x3b,0x10,0x10,0x3b,0x91,0x66,0x66,0x91,0x66,
    0x10,0x10,0x3b,0x91,0xbc,0xe7,0xbc,0xbc,0xbc,0xbc,
    0xbc,0xbc,0xbc,0xbc,0xbc,0xbc,0x91,0x3b,0x10,0x10,
    0x3b,0xbc,0xe7,0x3b,0x10,0x10,0x3b,0x91,0xbc,0xbc,
    0xbc,0xbc,0xbc,0xbc,0xbc,0xbc,0xbc,0xbc,0xbc,0xbc,
    0xe7,0xbc,0x66,0x10,0x10,0x10,0xe7,0xe7,0x10,0x10,
    0x10,0x66,0xbc,0xe7,0xbc,0xbc,0xbc,0xbc,0xbc,0xbc,
    0xbc,0xbc,0xbc,0xbc,0xbc,0xbc,0x91,0x3b,0x10,0x10,
    0x3b,0xe7,0xe7,0x66,0x10,0x10,0x3b,0x91,0xbc,0xbc,
    0xbc,0xbc,0xbc,0xbc,0xbc,0xbc,0xbc,0xbc,0xe7,0xbc,
    0x91,0x3b,0x10,0x10,0x3b,0xbc,0xe7,0xe7,0xbc,0x3b,
    0x10,0x10,0x3b,0x91,0xbc,0xe7,0xbc,0xbc,0xbc,0xbc,
    0xbc,0xbc,0xbc,0xbc,0x91,0x3b,0x10,0x10,0x3b,0xbc,
    0xe7,0xe7,0xe7,0xe7,0xbc,0x66,0x10,0x10,0x3b,0x91,
    0xbc,0xbc,0xbc,0xbc,0xbc,0xbc,0xe7,0xbc,0x91,0x3b,
    0x10,0x10,0x3b,0xbc,0xe7,0xe7,0x66,0x66,0xe7,0xe7,
    0xbc,0x3b,0x10,0x10,0x3b,0x91,0xbc,0xe7,0xbc,0xbc,
    0xbc,0xbc,0x91,0x3b,0x10,0x10,0x3b,0xbc,0xe7,0xe7,
    0xbc,0x3b,0x3b,0xbc,0xe7,0xe7,0xbc,0x66,0x10,0x10,
    0x3b,0x91,0xbc,0xbc,0xbc,0xbc,0x66,0x3b,0x10,0x10,
    0x3b,0xbc,0xe7,0xe7,0xe7,0xe7,0xbc,0xbc,0xe7,0xe7,
    0xe7,0xe7,0xbc,0x3b,0x10,0x10,0x3b,0x66,0xbc,0xbc,
    0xbc,0x3b,0x10,0x10,0x3b,0xbc,0xe7,0xe7,0xe7,0xe7,
    0xe7,0xe7,0xe7,0xe7,0xe7,0xe7,0xe7,0xe7,0xbc,0x66,
    0x10,0x10,0x3b,0xbc,0xbc,0xbc,0x3b,0x10,0x3b,0xbc,
    0xe7,0xe7,0xe7,0xe7,0xe7,0xe7,0x66,0x3b,0xe7,0xe7,
    0xe7,0xe7,0xe7,0xe7,0xbc,0x3b,0x10,0x3b,0xbc,0xbc,
    0xbc,0x3b,0x10,0x91,0xe7,0xe7,0xe7,0xe7,0xe7,0xe7,
    0x66,0x3b,0x3b,0x66,0xe7,0xe7,0xe7,0xe7,0xe7,0xe7,
    0x91,0x10,0x3b,0xbc,0xbc,0xbc,0x3b,0x10,0x66,0xe7,
    0xe7,0xe7,0xe7,0xe7,0x66,0x3b,0xbc,0xbc,0x3b,0x3b,
    0xe7,0xe7,0xe7,0xe7,0xe7,0x91,0x10,0x3b,0xbc,0xbc,
    0xbc,0x3b,0x10,0x66,0xe7,0xe7,0xe7,0xbc,0x66,0x3b,
    0x3b,0xbc,0xbc,0x3b,0x3b,0x66,0xbc,0xe7,0xe7,0xe7,
    0x66,0x10,0x3b,0xbc,0xbc,0xbc,0x3b,0x10,0x66,0xe7,
    0xe7,0xe7,0x66,0x10,0xbc,0xbc,0x3b,0x3b,0xbc,0xbc,
    0x3b,0x3b,0xe7,0xe7,0xe7,0x66,0x10,0x3b,0xbc,0xbc,
    0xbc,0x3b,0x10,0x91,0xe7,0xe7,0x91,0x3b,0x3b,0xbc,
    0xbc,0x66,0x66,0xbc,0xbc,0x66,0x3b,0x66,0xe7,0xe7,
    0x91,0x10,0x3b,0xbc,0xe7,0xbc,0x3b,0x10,0x91,0xe7,
    0x66,0x3b,0xbc,0xe7,0x66,0x3b,0xbc,0xbc,0x3b,0x3b,
    0xbc,0xbc,0x3b,0x66,0xe7,0xbc,0x10,0x3b,0xbc,0xe7,
    0x66,0x3b,0x10,0x66,0x66,0x10,0x10,0x66,0x91,0x10,
    0x10,0x66,0x66,0x10,0x10,0x91,0x66,0x10,0x10,0x66,
    0x66,0x10,0x3b,0x66,0x66,0x10,0x10,0x10,0x10,0x10,
    0x10,0x10,0x10,0x10,0x10,0x10,0x10,0x10,0x10,0x10,
    0x10,0x10,0x10,0x10,0x10,0x10,0x10,0x10,0x10,0x10,
    0x10,0x10,0x10,0x3b,0x66,0x66,0x66,0x66,0x66,0x66,
    0x66,0x66,0x66,0x66,0x66,0x66,0x66,0x66,0x66,0x66,
    0x3b,0x10,0x10,0x10,0x10,0x10,0x10,0x10,0x66,0xe7,
    0xe7,0xe7,0xe7,0xe7,0xe7,0xe7,0xe7,0xe7,0xe7,0xe7,
    0xe7,0xe7,0xe7,0xe7,0xe7,0x91,0x10,0x10,0x10,0x10,
    0x10,0x10,0x10,0x66,0xbc,0xbc,0x91,0x91,0x91,0x91,
    0x91,0x91,0x91,0x91,0x91,0x91,0x91,0x91,0xbc,0xbc,
    0x66,0x10,0x10,0x10,0x10,0x10,0x10,0x10,0x10,0x10,
    0x10,0x10,0x10,0x10,0x10,0x10,0x10,0x10,0x10,0x10,
    0x10,0x10,0x10,0x10,0x10,0x10,0x10,0x10,0x10,0x10,
    0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
    0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
    0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
    0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
    0x00,0x00
};
static const BITMAP HourGlassBitmap = {25, 42, BPP8, BMP_CMPR_NONE, _DefaultHourglasData};

static const BITMAP_IMAGE f_BMDefaultHourGlass = {
    BITMAP_IMAGE_NDS_PREFIX_TYPE,
    BITMAP_IMAGE_NDS_BITMAP_TYPE,
    CM_DirectMap,
    SF_1_1,
    (BITMAP *)&HourGlassBitmap};

static USHORT   f_usDefaultHourGlassXPos = DEFAULT_LOADING_HOURGLASS_X;
static USHORT   f_usDefaultHourGlassYPos = DEFAULT_LOADING_HOURGLASS_Y;
static UBYTE    f_ubDefaultHourGlassTimeout = DEFAULT_SHOW_HOURGLASS_DELAY_SECS;
static UBYTE    *f_pubDefaultHourGlassBitmap = (UBYTE *)&f_BMDefaultHourGlass;
static ULONG    f_ulDefaultHourGlassBitmapSize = 0;

static USHORT	f_usHourGlassWidth = 0;
static USHORT	f_usHourGlassHeight = 0;
static USHORT	f_usHourGlassXPos = 0;
static USHORT	f_usHourGlassYPos = 0;
static USHORT	f_usHourGlassOffscreenXPos = (USHORT)-1;
static USHORT	f_usHourGlassOffscreenYPos = (USHORT)-1;
static UBYTE	f_ubNumHourGlassWaitSecs = 0;
static UBYTE    f_ubNumSecsElapsed = 0;
static UBYTE    *f_pubHourGlassBitmap = NULL;

static UBYTE    f_flags=0;

#define HOURGLASS_ACTIVE_FLAG           (0x01)
#define SET_ACTIVE_FLAG                 (f_flags|=HOURGLASS_ACTIVE_FLAG)
#define CLEAR_ACTIVE_FLAG               (f_flags&=~HOURGLASS_ACTIVE_FLAG)
#define GET_ACTIVE_FLAG                 (f_flags&HOURGLASS_ACTIVE_FLAG)

#define HOURGLASS_TIMER_EXPIRED_FLAG    (0x02)
#define SET_TIMER_EXPIRED_FLAG          (f_flags|=HOURGLASS_TIMER_EXPIRED_FLAG)
#define CLEAR_TIMER_EXPIRED_FLAG        (f_flags&=~HOURGLASS_TIMER_EXPIRED_FLAG)
#define GET_TIMER_EXPIRED_FLAG          (f_flags&HOURGLASS_TIMER_EXPIRED_FLAG)

#define HOURGLASS_SAVED_IMAGE_FLAG      (0x04)
#define SET_SAVED_IMAGE_FLAG            (f_flags|=HOURGLASS_SAVED_IMAGE_FLAG)
#define CLEAR_SAVED_IMAGE_FLAG          (f_flags&=~HOURGLASS_SAVED_IMAGE_FLAG)
#define GET_SAVED_IMAGE_FLAG            (f_flags&HOURGLASS_SAVED_IMAGE_FLAG)

#define HOURGLASS_SHOWN_FLAG            (0x08)
#define SET_SHOWN_FLAG                  (f_flags|=HOURGLASS_SHOWN_FLAG)
#define CLEAR_SHOWN_FLAG                (f_flags&=~HOURGLASS_SHOWN_FLAG)
#define GET_SHOWN_FLAG                  (f_flags&HOURGLASS_SHOWN_FLAG)

#define HOURGLASS_DYNAMIC_BITMAP_FLAG   (0x10)
#define SET_DYNAMIC_BITMAP_FLAG         (f_flags|=HOURGLASS_DYNAMIC_BITMAP_FLAG)
#define CLEAR_DYNAMIC_BITMAP_FLAG       (f_flags&=~HOURGLASS_DYNAMIC_BITMAP_FLAG)
#define GET_DYNAMIC_BITMAP_FLAG         (f_flags&HOURGLASS_DYNAMIC_BITMAP_FLAG)

/*****************************************************************************
*
* Function Name :   DrawHourGlass
* Description   :   Draw or clear the loading hourglass on the screen
*
* Parameters    :   bDraw = TRUE to draw or FALSE to clear
* Changes       :
* Returns       :   STATUS
*
*****************************************************************************/
static STATUS DrawHourGlass(BOOLEAN bDraw)
{
    STATUS status=OK;
    APPMGR_ENTRY_DBG(("DrawHourGlass"));

	APPMGR_DBG(("DrawHourGlass (%s) -> Active=%s, Timer expired=%s, Saved image=%s, Shown=%s, off=%d,%d",
                            (bDraw ? "TRUE" : "FALSE"),
                            (GET_ACTIVE_FLAG?"TRUE":"FALSE"),
                            (GET_TIMER_EXPIRED_FLAG ? "TRUE" : "FALSE"),
                            (GET_SAVED_IMAGE_FLAG ? "TRUE" : "FALSE"),
                            (GET_SHOWN_FLAG ? "TRUE" : "FALSE"),
                            f_usHourGlassOffscreenXPos, f_usHourGlassOffscreenYPos));

    if (f_pubHourGlassBitmap != NULL)
    {
        /* Only draw the image if it has been requested - i.e. don't redraw if it wasn't onscreen in the first place */
        if (bDraw && GET_ACTIVE_FLAG && !GET_SAVED_IMAGE_FLAG && !GET_SHOWN_FLAG)
        {
            /* Display the image */
            if (GET_TIMER_EXPIRED_FLAG)
            {
                /* Check that we have a valid off-screen area already allocated */
                if ((f_usHourGlassOffscreenXPos != (USHORT)-1) && (f_usHourGlassOffscreenYPos != (USHORT)-1))
                {
                    /* copy the screen image to the offscreen area */
                    status = APICopyPixels(gOSDFgArea, f_usHourGlassXPos, f_usHourGlassYPos,
                                           f_usHourGlassWidth, f_usHourGlassHeight,
                                           gOSDBgArea, f_usHourGlassOffscreenXPos, f_usHourGlassOffscreenYPos);
                    SET_SAVED_IMAGE_FLAG;
                    status |= APIDrawImage(gOSDFgArea, f_usHourGlassXPos, f_usHourGlassYPos,
                                           f_pubHourGlassBitmap, 0);
                    SET_SHOWN_FLAG;

                    APPMGR_DBG(("DrawHourGlass (%s) -> Hourglass displayed", (bDraw ? "TRUE" : "FALSE")));
                }
                else
                {
                    APPMGR_DBG(("DrawHourGlass (%s) -> Request ignored as off-screen bitmap is invalid!", (bDraw ? "TRUE" : "FALSE")));
                    status=ERROR;
                }
            }
        }
        else if (!bDraw && GET_SHOWN_FLAG)
        {
            /* Hide the image */
            if (GET_SAVED_IMAGE_FLAG)
            {
                /* copy the screen image back from the offscreen area */
                status = APICopyPixels(gOSDBgArea,
                                       f_usHourGlassOffscreenXPos, f_usHourGlassOffscreenYPos,
                                       f_usHourGlassWidth, f_usHourGlassHeight,
                                       gOSDFgArea,
                                       f_usHourGlassXPos, f_usHourGlassYPos);
                CLEAR_SAVED_IMAGE_FLAG;
                CLEAR_SHOWN_FLAG;

                APPMGR_DBG(("DrawHourGlass -> Hourglass hidden"));
            }
            else
            {
                APPMGR_DBG(("DrawHourGlass -> request ignored"));
            }
        }
        else
        {
            APPMGR_DBG(("DrawHourGlass -> Request ignored (Shown=%s)", (GET_SHOWN_FLAG ? "TRUE" : "FALSE")));
        }
    }
    else
    {
        APPMGR_DBG(("DrawHourGlass -> Request ignored as hour glass bitmap is NULL!"));
    }

    APPMGR_EXIT_DBG(("DrawHourGlass"));
    return(status);
}

/*****************************************************************************
*
* Function Name :   APPMGRConfigureHourGlass
* Description   :   Configure (or disable) the hourglass loading indicator
*
* Parameters    :   pubHourGlassBitmap:     Hourglass bitmap image (or NULL to use default)
*                   ulBitmapSize:           Size (in bytes) of the supplied bitmap image
*                   ubNumSecsBeforeShow:    Number of seconds to wait during loading before showing hourglass
*                   usXpos:                 X coordinate of top-left of displayed hourglass
*                   usYpos:                 Y coordinate of top-left of displayed hourglass
*                   bSetAsDefault:          Use the supplied parameters as the default hour glass parameters
*                   bCopyBitmap:            Set to TRUE to have AppMgr copy the data (as in the case of downloaded images)
*
* Changes       :
* Returns       :   STATUS
*
*****************************************************************************/
STATUS APPMGRConfigureHourGlass(UBYTE   *pubHourGlassBitmap,
                                ULONG   ulBitmapSize,
                                UBYTE   ubNumSecsBeforeShow,
                                USHORT  usXpos,
                                USHORT  usYpos,
                                BOOLEAN bSetAsDefault,
                                BOOLEAN bCopyBitmap)
{

    APPMGR_ENTRY_DBG(("APPMGRConfigureHourGlass"));

    DrawHourGlass(FALSE); /* We're about to overwrite the coordinates that would be used for removing
                             the old hourglass, so remove it first.  In practice, these coordinates
                             always seem to be unchanged, so this call may not be strictly necessary,
                             but it's probably best to be cautious. */

    if (GET_DYNAMIC_BITMAP_FLAG && (f_pubHourGlassBitmap != NULL))
    {
        APPMGR_DBG(("APPMGRConfigureHourGlass -> freeing existing bitmap"));

        /* Free any previous dynamic bitmap image that was copied */
        APIFree (f_pubHourGlassBitmap);
        f_pubHourGlassBitmap = NULL;
        CLEAR_DYNAMIC_BITMAP_FLAG;
    }

    if (pubHourGlassBitmap == NULL)
    {
        APPMGR_DBG(("APPMGRConfigureHourGlass -> reverting to default"));

        /* Revert to default hour glass */
        f_pubHourGlassBitmap = f_pubDefaultHourGlassBitmap;
        f_ubNumHourGlassWaitSecs = f_ubDefaultHourGlassTimeout;
        f_usHourGlassXPos = f_usDefaultHourGlassXPos;
        f_usHourGlassYPos = f_usDefaultHourGlassYPos;
    }
    else
    {
        APPMGR_DBG(("APPMGRConfigureHourGlass -> using supplied hourglass bitmap"));

        /* Take a copy of supplied bitmap */
        if (bCopyBitmap)
        {
            f_pubHourGlassBitmap = APIMalloc((size_t)ulBitmapSize);
            if (f_pubHourGlassBitmap != NULL)
            {
                memcpy (f_pubHourGlassBitmap, pubHourGlassBitmap, (size_t)ulBitmapSize);
                SET_DYNAMIC_BITMAP_FLAG;
            }
        }
        else
        {
            f_pubHourGlassBitmap = pubHourGlassBitmap;
        }
        f_ubNumHourGlassWaitSecs = ubNumSecsBeforeShow;
        f_usHourGlassXPos = usXpos;
        f_usHourGlassYPos = usYpos;
    }
    if (bSetAsDefault)
    {
        APPMGR_DBG(("APPMGRConfigureHourGlass -> updating defaults"));

		if (pubHourGlassBitmap != NULL)
             {
			if((f_pubDefaultHourGlassBitmap != NULL) &&
		       (f_pubDefaultHourGlassBitmap != (UBYTE *)&f_BMDefaultHourGlass)
		      )
			{

				/* Free the existing memory,if it is not default bitmap */
				APIFree (f_pubDefaultHourGlassBitmap);
			}

			f_pubDefaultHourGlassBitmap = APIMalloc((size_t)ulBitmapSize);

			if( f_pubDefaultHourGlassBitmap != NULL)
			{
				/* Copy the Bit map for using it at next time */
				memcpy (f_pubDefaultHourGlassBitmap, pubHourGlassBitmap, (size_t)ulBitmapSize);
			}
			else
			{
				/* Memory failed set the System Bit map for using it at next time */
				f_pubDefaultHourGlassBitmap = (UBYTE *)&f_BMDefaultHourGlass;
			}
	    }

        /* Update the global hour glass parameters to those specified */
        f_usDefaultHourGlassXPos = usXpos;
        f_usDefaultHourGlassYPos = usYpos;
        f_ubDefaultHourGlassTimeout = ubNumSecsBeforeShow;
        /*f_pubDefaultHourGlassBitmap = pubHourGlassBitmap;*/
        f_ulDefaultHourGlassBitmapSize = ulBitmapSize;
    }

    NewHourGlassBitmap();

    APPMGR_EXIT_DBG(("APPMGRConfigureHourGlass"));

    return OK;
}

/*****************************************************************************
*
* Function Name :   APPMGRHourGlassSecondTick
* Description   :   Called by the host application (e.g EPG) every second
*
* Parameters    :   none
*
* Changes       :
* Returns       :   STATUS
*
*****************************************************************************/
STATUS APPMGRHourGlassSecondTick(void)
{
    APPMGR_ENTRY_DBG(("APPMGRHourGlassSecondTick"));
    if (GET_ACTIVE_FLAG)
    {
        APPMGR_DBG(("APPMGRHourGlassSecondTick -> num_ticks=%d, Wait time=%d, Expired flag=%s", f_ubNumSecsElapsed, f_ubNumHourGlassWaitSecs, (GET_TIMER_EXPIRED_FLAG ? "TRUE" : "FALSE")));

        if (f_ubNumSecsElapsed >= f_ubNumHourGlassWaitSecs)
        {
            SET_TIMER_EXPIRED_FLAG;
            DrawHourGlass(TRUE);
        }
        else
        {
            f_ubNumSecsElapsed++;
        }
    }

    APPMGR_EXIT_DBG(("APPMGRHourGlassSecondTick"));

    return OK;
}

/*****************************************************************************
*
* Function Name :   APPMGRShowHourGlass
* Description   :   Show or hide the hour glass indicator.
*
* Parameters    :   bShow : Set to TRUE to show the hour glass, or FALSE to hide
*
* Changes       :
* Returns       :   STATUS
*
*****************************************************************************/
STATUS APPMGRShowHourGlass(BOOLEAN bShow)
{
    APPMGR_ENTRY_DBG(("APPMGRShowHourGlass"));

#ifdef FEATURE_DISABLE_INTERACTIVE_HOURGLASS

    bShow = FALSE;

#endif /* INTERACTIVE_HOURGLASS_DISABLED */

    APPMGR_DBG(("APPMGRShowHourGlass (%s)", (bShow ? "show" : "hide")));

	if (bShow)
	{
		/* Mark the hour glass as being active */
		SET_ACTIVE_FLAG;
	}
	else
	{
		/* Mark the hour glass as being idle */
		CLEAR_ACTIVE_FLAG;

		/* Hide the image */
		DrawHourGlass(FALSE);
        f_ubNumSecsElapsed = 0;
        CLEAR_TIMER_EXPIRED_FLAG;
	}

    APPMGR_EXIT_DBG(("APPMGRShowHourGlass"));
    return OK;
}

static BOOLEAN AreaIntersect(USHORT x1, USHORT y1, USHORT w1, USHORT h1, USHORT x2, USHORT y2, USHORT w2, USHORT h2)
{
	BOOLEAN ret=FALSE;

      APPMGR_ENTRY_DBG(("AreaIntersect"));

	/* SteveT's attempt at an intersect algorithm... I'm sure there's an easier way! */
	/* Basically, test whether one horizontal and one vertical line from each rectangle intersect */
	if (
			(
				((x1>=x2) && (x1<=(x2+w2)))
				|| ((x2>=x1) && (x2<=(x1+w1)))
			)
			&&
			(
				((y1>=y2) && (y1<=(y2+h2)))
				|| ((y2>=y1) && (y2<=(y1+h1)))
			)
		)
	{
		ret = TRUE;
	}

      APPMGR_EXIT_DBG(("AreaIntersect"));

	return(ret);
}

/*****************************************************************************
*
* Function Name :   APPMGRHideHourGlassArea
* Description   :   Clear the hourglass on the screen if it falls within the given area
*
* Parameters    :   x, y, width, height - coordinates and size of area
* Changes       :
* Returns       :   STATUS - OK if hourglass hidden, ERROR otherwise
*
*****************************************************************************/
STATUS APPMGRHideHourGlassArea(USHORT x, USHORT y, USHORT width, USHORT height)
{
	STATUS ret=ERROR;

      APPMGR_ENTRY_DBG(("APPMGRHideHourGlassArea"));

	if (f_pubHourGlassBitmap)
	{
        APPMGR_DBG(("APPMGRHideHourGlassArea -> %d,%d,%d,%d - ",x,y,width,height));

        if (AreaIntersect(f_usHourGlassXPos, f_usHourGlassYPos, f_usHourGlassWidth, f_usHourGlassHeight,
							x, y, width, height))
		{
            APPMGR_DBG(("APPMGRHideHourGlassArea -> HIT!"));
            ret = DrawHourGlass(FALSE);
		}
        else
        {
            APPMGR_DBG(("APPMGRHideHourGlassArea -> MISS"));
        }
	}

      APPMGR_EXIT_DBG(("APPMGRHideHourGlassArea"));

	return(ret);
}

STATUS NewHourGlassBitmap(void)
{
    STATUS status;

    BOOLEAN bRedraw = (BOOLEAN)(GET_ACTIVE_FLAG && GET_SHOWN_FLAG);

    APPMGR_ENTRY_DBG(("NewHourGlassBitmap"));

    /* Free the current off-screen area */
    APPMGRRelinquishOffScreenHourGlassArea();

    /* Calculate dimensions of new bitmap */
    if (f_pubHourGlassBitmap != NULL)
    {
        status = APIGetImageSize(f_pubHourGlassBitmap, 0,
                                 &f_usHourGlassWidth, &f_usHourGlassHeight);

        APPMGR_DBG(("NewHourGlassBitmap -> Status of APIGetImageSize = %d", status));

        if (status != OK)
        {
            APPMGR_ERROR_DBG(("NewHourGlassBitmap -> APIGetImageSize failed !"));
            f_usHourGlassWidth = 0;
            f_usHourGlassHeight = 0;
        }
    }

    /* acquire new off-screen area */
    if (gOSDBgArea)
    {
        status = APIGetFreeOffscreenPosition(gOSDBgArea, f_usHourGlassWidth, f_usHourGlassHeight,
                                             &f_usHourGlassOffscreenXPos, &f_usHourGlassOffscreenYPos);

        APPMGR_DBG(("NewHourGlassBitmap -> Status of APIGetFreeOffscreenPosition = %d", status));

        if (status==OK)
        {
            CLEAR_SAVED_IMAGE_FLAG;
            if (bRedraw)
            {
                DrawHourGlass(TRUE);
            }
        }
        else
        {
			APPMGR_ERROR_DBG(("NewHourGlassBitmap -> APIGetFreeOffscreenPosition failed !"));
            f_usHourGlassOffscreenXPos=(USHORT)-1;
            f_usHourGlassOffscreenYPos=(USHORT)-1;
        }
    }

    APPMGR_EXIT_DBG(("NewHourGlassBitmap"));

    return OK;
}

/*****************************************************************************
*
* Function Name :   APPMGRRelinquishOffScreenHourGlassArea
* Description   :   Inform the App Manager that the off-screen area is about to become
*                   invalid. Called by the iTV engine if the off-screen area is about
*                   to be cleared.
*
* Parameters    :   none
*
*
* Changes       :
* Returns       :   STATUS
*
*****************************************************************************/
STATUS APPMGRRelinquishOffScreenHourGlassArea(void)
{

    APPMGR_ENTRY_DBG(("APPMGRRelinquishOffScreenHourGlassArea"));
    /* Free the current off-screen bitmap as the engine is about to do something nasty to the
       off-screen OSD area */
    if ((f_usHourGlassOffscreenXPos!=(USHORT)-1) && (f_usHourGlassOffscreenYPos!=(USHORT)-1))
    {
        DrawHourGlass (FALSE);
        APPMGR_DBG(("APPMGRRelinquishOffScreenHourGlassArea -> calling APIReleaseOffscreenPosition"));
        APIReleaseOffscreenPosition(gOSDBgArea, f_usHourGlassWidth, f_usHourGlassHeight,
                                    f_usHourGlassOffscreenXPos, f_usHourGlassOffscreenYPos);
        f_usHourGlassOffscreenXPos = (USHORT)-1;
        f_usHourGlassOffscreenYPos = (USHORT)-1;
        CLEAR_SAVED_IMAGE_FLAG;
    }

    APPMGR_EXIT_DBG(("APPMGRRelinquishOffScreenHourGlassArea"));
    return OK;
}

/*****************************************************************************
*
* Function Name :   APPMGRRegainOffScreenHourGlassArea
* Description   :   Inform the App Manager that the off-screen area is valid again
*                   following a call to APPMGRRelinquishOffScreenHourGlassArea()
*
* Parameters    :   none
*
*
* Changes       :
* Returns       :   STATUS
*
*****************************************************************************/
STATUS APPMGRRegainOffScreenHourGlassArea(void)
{
    STATUS status = ERROR;

    APPMGR_ENTRY_DBG(("APPMGRRegainOffScreenHourGlassArea"));

    /* Free the current off-screen bitmap as the engine is about to do something nasty to the
       off-screen OSD area */
    if ((f_usHourGlassOffscreenXPos==(USHORT)-1) && (f_usHourGlassOffscreenYPos==(USHORT)-1))
    {
        status = APIGetFreeOffscreenPosition(gOSDBgArea, f_usHourGlassWidth, f_usHourGlassHeight,
                                             &f_usHourGlassOffscreenXPos, &f_usHourGlassOffscreenYPos);

        APPMGR_DBG(("APPMGRRegainOffScreenHourGlassArea -> Status of APIGetFreeOffscreenPosition = %d", status));
    }

    APPMGR_EXIT_DBG(("APPMGRRegainOffScreenHourGlassArea"));

    return status;
}

/*****************************************************************************
*
* Function Name :   APPMGRGetHourGlassParameters
* Description   :   Get the current operating value of the hour glass
*
* Parameters    :   pusX - current X co-ordinate of hour glass bitmap
*               :   pusY - current X co-ordinate of hour glass bitmap
*               :   pubTimeout - current timeout value of hour glass
*
* Changes       :
* Returns       :   STATUS
*
*****************************************************************************/
STATUS APPMGRGetHourGlassParameters(USHORT *pusX, USHORT *pusY, UBYTE *pubTimeout)
{
    STATUS ret = ERROR;

    APPMGR_ENTRY_DBG(("APPMGRGetHourGlassParameters"));

    if ((pusX != NULL) && (pusY != NULL) && (pubTimeout != NULL))
    {
        *pusX = f_usHourGlassXPos;
        *pusY = f_usHourGlassYPos;
        *pubTimeout = f_ubNumHourGlassWaitSecs;
        ret = OK;
    }

    APPMGR_EXIT_DBG(("APPMGRGetHourGlassParameters"));
    return ret;
}

/*****************************************************************************
*
* Function Name :   APPMGRSetHourGlassParameters
* Description   :   Set the current operating value of the hour glass
*
* Parameters    :   usX - new X co-ordinate of hour glass bitmap
*               :   usY - new X co-ordinate of hour glass bitmap
*               :   ubTimeout - new timeout value of hour glass
*
* Changes       :
* Returns       :   STATUS
*
*****************************************************************************/
STATUS APPMGRSetHourGlassParameters(USHORT usX, USHORT usY, UBYTE ubTimeout)
{

    APPMGR_ENTRY_DBG(("APPMGRSetHourGlassParameters"));

    DrawHourGlass(FALSE); /* remove any old hourglass now, as that relies on knowing the old coordinates */

    f_usHourGlassXPos = usX;
    f_usHourGlassYPos = usY;
    f_ubNumHourGlassWaitSecs = ubTimeout;

    APPMGR_EXIT_DBG(("APPMGRSetHourGlassParameters"));

    return OK;
}

/*****************************************************************************
*
* Function Name :   APPMGRIsHourGlassVisible
* Description   :   Determine if the hour glass is currently visible
*
* Parameters    :   none
*
* Changes       :
* Returns       :   BOOLEAN - TRUE if hour glass is visible, FALSE otherwise
*
*****************************************************************************/
BOOLEAN APPMGRIsHourGlassVisible(void)
{
    return (BOOLEAN)GET_SHOWN_FLAG;
}

/*****************************************************************************
*
* Function Name :   APPMGRIsHourGlassActive
* Description   :   Determine if the hour glass is currently active.  Note
*                   that being active doesn't imply the hourglass is yet
*                   visible, as it only gets shown after a delay.
*
* Parameters    :   none
*
* Changes       :
* Returns       :   BOOLEAN - TRUE if hour glass is active, FALSE otherwise
*
*****************************************************************************/
BOOLEAN APPMGRIsHourGlassActive(void)
{
    return (BOOLEAN)GET_ACTIVE_FLAG;
}

/*****************************************************************************
*
* Function Name :   APPMGRRevertToDefaultHourGlass
* Description   :   Revert the current hour glass bitmap, location & timeout to the
*                   default values
*
* Parameters    :   none
*
* Changes       :
* Returns       :   STATUS
*
*****************************************************************************/
STATUS APPMGRRevertToDefaultHourGlass(void)
{
    STATUS status = ERROR;

    APPMGR_ENTRY_DBG(("APPMGRRevertToDefaultHourGlass"));

    status = APPMGRConfigureHourGlass(f_pubDefaultHourGlassBitmap,
                                    f_ulDefaultHourGlassBitmapSize,
                                    f_ubDefaultHourGlassTimeout,
                                    f_usDefaultHourGlassXPos,
                                    f_usDefaultHourGlassYPos,
                                    FALSE,
                                    FALSE);

    APPMGR_DBG(("APPMGRRevertToDefaultHourGlass -> Status of APPMGRConfigureHourGlass = %d", status));

    APPMGR_EXIT_DBG(("APPMGRRevertToDefaultHourGlass"));

    return status;
}
