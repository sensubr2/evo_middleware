/*****************************************************************************
*  Copyright (c) 1995 - 2004  : NDS Limited
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this code and related documentation is vested in
*  NDS Limited and may not be used except in accordance with the terms
*  of the licence that you have entered into with NDS Limited. Use of
*  this material without an express licence from NDS Limited shall be
*  an infringement of copyright and any other intellectual property
*  rights that may be incorporated with this material.
******************************************************************************
*
*  Project Name        :    iEngine
*  Task/Module Name    :    Legacygraphics
*  File Name           :    davinci2.c
*  Author              :    Mans Rullgard
*  Creation Date       :    05/2006
*
*  Description         :    DaVinci2 API emulation
*                      :
*
******************************************************************************
*
*  Modification History
*  --------------------
*
*  $Revision:   1.27  $$Author:   relixj  $$Date:   Aug 01 2007 11:10:58  $
*
******************************************************************************/
#include <sys/mman.h>
#include <sys/time.h>
#include <string.h>
#include "type.h"

#include "device.h"
#include "apitype.h"
#include "xtvtypes.h"
#include "apisvm.h"
#include "apihdtv.h"
#include "api_cmm.h"
#include "apigui.h"
#include "api_dvci.h"
#include "davinciapi.h"
#include "legacygraphics.h"
#include "api_dvci.h"
#include "apigfx.h"
#include "apigui32.h"
#include "davinciheap.h"
#include "davinci_canvascache.h"

/* These interfaces are Davinci 2 interfaces that are used by the HTML Engine
   to provide support for Dynamic Graphics. This involves use of the Davinci
   graphics library whilst HTML/JS interactive is running.

   For legacy builds that use Davinci 2, the HTML Engine must call
   APIDavinci_SetConfigParam() to configure Davinci to release control of the
   OSD. This will prevent Davinci from resetting the visible screen area (and
   setting the palette) when APIDavinci_StartEngine() or
   APIDavinci_CloseDownEngine() are called. This behaviour is required to
   prevent any OSD objects that have already been rendered by the HTML Engine
   from being cleared or rendered in the wrong colour.

   For builds that use Davinci 3, the Davinci graphics library is always
   running i.e. it is started up once and never shutdown. Therefore
   APIDavinci_SetConfigParam() can simply be stubbed and
   APIDavinci_StartEngine()/APIDavinci_CloseDownEngine() do not actually need
   to do anything. */

typedef struct _image
{
    TAG             imageTAG;    /* Tag for the Animated image */
    struct _image   *next;

}IMAGE_ID_INFO;

static IMAGE_ID_INFO *fImageList = NULL;

static STATUS addImage(TAG imageTAG );
static STATUS removeImage(TAG imageTAG );
static BOOLEAN isImageTAGExist(TAG imageTAG);
static STATUS expandFontNames(FONT_NAME_LIST *fontNames, FONT_NAME_LIST **result);
#ifdef FEATURE_ANIMAGIK
#include "davincianimagik.h"
#endif

/* ************************************************************************* */

#define UNICODE_CHINESE_START_CHAR 0x4E00
#define UNICODE_CHINESE_END_CHAR 0x9FFF

#define isRangeSupported(charToCheck) ((charToCheck >= UNICODE_CHINESE_START_CHAR) && (charToCheck <= UNICODE_CHINESE_END_CHAR))

/* ************************************************************************* */

typedef struct tagOSDConfig
{
    TAG     tag;
    /* CQ8624: daVinci graphics library corrupts OSD Area global palette pointer
               Added field to preseve area palette pointer. */

    OSDYUVCOLOUR    *savedPalettePointer;
} OSDConfig;

static
OSDConfig       osdArea[2]={{0},{0}};
static ULONG config_param = 0;
static STATUS verifyImageParams(DavinciImageData *imageParams);


extern void clearAllGraphicObjects (void); /* 674312 */

STATUS contigMsync(DavinciCanvas *canvas, char* functionName)
{
    STATUS davinci_status  = ERR_DAVINCI_OK;

#ifdef GRAPHICS_ENABLE_MSYNC_ONLY_FOR_SW_CALL
    struct timeval t1  = {0};
    struct timeval t2  = {0};
    size_t size        = 0;
    LONG   CanvasWidth = 0;
    LONG   CanvasHeight= 0;
    uintptr_t address  = NULL;

    if(NULL == canvas)
    {
        davinci_status = ERR_DAVINCI_BADPARAM;
    }
    else
    {
        davinci_status = daVinci2D_GetCanvasContigMemoryAddress(canvas, &address);
        if(ERR_DAVINCI_OK == davinci_status)
        {
             davinci_status = daVinci2D_GetRealCanvasDimensions(canvas, &CanvasWidth, &CanvasHeight);
             if(ERR_DAVINCI_OK != davinci_status)
             {
                  DBG((CVR_ERR, MOD_DV3, "APIDavinci_GetRealCanvasDimensions Failed status = 0x%X\n", davinci_status));
             }
        }
        else
        {
            DBG((CVR_ERR, MOD_DV3, "daVinci2D_GetCanvasContigMemoryAddress Failed status = 0x%X\n", davinci_status));
        }
        DBG((CVR_API, MOD_DV3, "contigMsync called from[%s] for Canvas Width[%d] Height[%d]\n",
                                        functionName, CanvasWidth, CanvasHeight));
    }

    if(ERR_DAVINCI_OK == davinci_status)
    {
         DBG((CVR_API, MOD_DV3, "Msync() elapsed time started =%ld.\n",
                       (gettimeofday(&t1, NULL))==0?t1.tv_usec:-1));
         size = CanvasWidth * CanvasHeight * 4;
         size += address & 0xfff;
         int ret = msync(address & 0xfffffff000, size, MS_SYNC);
         if(ret < 0)
         {
            DBG((CVR_ERR, MOD_DV3, "Failed to do msync[result:%d \n", ret));
            davinci_status = ERR_DAVINCI_BADPARAM;
         }
         /* compute and print the elapsed time in millisec */
         DBG((CVR_API, MOD_DV3, "Msync() elapsed time diff =%ld.\n",
                       (gettimeofday(&t2, NULL))==0?(t2.tv_usec-t1.tv_usec):-1));
    }
#endif
    return davinci_status;
}

STATUS APIDavinci_CloseDownEngine()
{
    uint32_t  osdformat = 0;
    config_param = 0;
    if( (osdArea[0].savedPalettePointer != NULL) &&
    (osdArea[1].savedPalettePointer != NULL))
    {
        /* CQ8624: daVinci graphics library corrupts OSD Area global palette pointer
        Restore area palette pointers, saved when engine started */

        APISetAreaPalette( osdArea[0].tag, osdArea[0].savedPalettePointer );
        APISetAreaPalette( osdArea[1].tag, osdArea[1].savedPalettePointer );
    }
    /* CQ-249459 , do not close the Graphics Engine completley , hence when we start engine 2 time we dont have
    to do complete start engine */

#ifndef GRAPHICS_ALWAYS_ACTIVE
    osdArea[0].savedPalettePointer = NULL;
    osdArea[1].savedPalettePointer = NULL;
    clearAllGraphicObjects();
#endif
    daVinci3_GetOSDFormat(LGClientID, &osdformat);
    APIDavinci_SetPixelFormat((UBYTE *)"VISIBLE_SCREEN", osdformat); /*Set to default value of pixel format for onscreen */
    APIDavinci_SetPixelFormat((UBYTE *)"OFF_SCREEN", osdformat); /*Set to default value of pixel format for offscreen */
    return OK;
}

STATUS APIDavinci_SetPalette(ULONG *palette)
{
    return daVinci3_SetPaletteRange(LGClientID, 1, 255, (uint32_t*)palette);
}

STATUS APIDavinci_CreateCanvas(UBYTE *driverType, LONG x, LONG y,
                               LONG width, LONG height,
                               DavinciCanvas **returnResult)
{
    return daVinci3_CreateCanvas(LGClientID, (char *)driverType, x, y, width, height,
                                 (hDavinciCanvas *)returnResult);
}

STATUS APIDavinci_DestroyCanvas(DavinciCanvas **canvas)
{
    return daVinci3_DestroyCanvas(LGClientID, (hDavinciCanvas *)canvas);
}

STATUS APIDavinci_GetRealCanvasDimensions(DavinciCanvas *canvas, LONG *width, LONG *height)
{
    STATUS status = ERR_DAVINCI_BADPARAM;
    if(canvas != NULL)
    {
        status = daVinci3_GetRealCanvasDimensions(LGClientID, canvas,
                                            (int32_t*)width, (int32_t*)height);
    }
    return status;
}

STATUS APIDavinci_FillRect(DavinciCanvas *canvas, LONG x, LONG y,
                           LONG width, LONG height)
{
    STATUS status = ERR_DAVINCI_BADPARAM;
    if(canvas != NULL)
    {
        status = daVinci3_FillRect(LGClientID, canvas, x, y, width, height);
    }
    return status;
}

STATUS APIDavinci_DrawRect(DavinciCanvas *canvas, LONG x, LONG y,
                           LONG width, LONG height)
{
    STATUS status = ERR_DAVINCI_BADPARAM;
    if(canvas != NULL)
    {
        status = daVinci3_DrawRect(LGClientID, canvas, x, y, width, height);
    }
    return status;
}

STATUS APIDavinci_ClearRect(DavinciCanvas *canvas, LONG x, LONG y,
                            LONG width, LONG height)
{
    STATUS status = ERR_DAVINCI_BADPARAM;
    if(canvas != NULL)
    {
        status = daVinci3_ClearRect(LGClientID, canvas, x, y, width, height);
    }
    return status;
}

STATUS APIDavinci_DrawLine(DavinciCanvas *canvas, LONG x1, LONG y1,
                           LONG x2, LONG y2)
{
    STATUS status = ERR_DAVINCI_BADPARAM;
    if(canvas != NULL)
    {
        status = daVinci3_DrawLine(LGClientID, canvas, x1, y1, x2, y2);
    }
    return status;
}

STATUS APIDavinci_SetGraphicColorRGBA(DavinciCanvas *canvas, ULONG rgba)
{
    STATUS status = ERR_DAVINCI_BADPARAM;
    if(canvas != NULL)
    {
        status = daVinci3_SetGraphicColorARGB(LGClientID, canvas, rgba);
    }
    return status;
}

STATUS APIDavinci_SetBrushColorRGBA(DavinciCanvas *canvas, ULONG rgba)
{
    STATUS status = ERR_DAVINCI_BADPARAM;
    if(canvas != NULL)
    {
        status = daVinci3_SetBrushColorARGB(LGClientID, canvas, rgba);
    }
    return status;
}

STATUS APIDavinci_SetTextColorRGBA(DavinciCanvas *canvas, ULONG rgba)
{
    STATUS status = ERR_DAVINCI_BADPARAM;
    if(canvas != NULL)
    {
        status = daVinci3_SetTextColorARGB(LGClientID, canvas, rgba);
    }
    return status;
}

STATUS APIDavinci_SetConfigParam(ULONG param)
{
    config_param = param;
    return ERR_DAVINCI_OK;
}

STATUS APIDavinci_CreateFont(UBYTE *name, LONG size, DavinciFont **font)
{
    STATUS err = ERR_DAVINCI_NOMEM;
    uint16_t *name16 = LGExpandText(name);
    DBG((CVR_API, MOD_DV3, "APIDavinci_CreateFont"));
    if(name16 != NULL)
    {
        err = daVinci3_CreateFont(LGClientID, name16, size, (void**)font);
        daVinciHEAP_free((void *)name16);
    }

    DBG((CVR_API, MOD_DV3, "APIDavinci_CreateFont - status:0x%0X", err));
	return err;
}

STATUS APIDavinci_CreateFontEx(FONT_NAME_LIST *fontNames,ULONG fontStyle, ULONG pointSize, UBYTE charSet, DavinciFont **font)
{
    STATUS err = ERR_DAVINCI_OK;
    FONT_NAME_LIST    *tempFontName;
    static FONT_NAME_LIST *fontNameList = NULL;
    DBG((CVR_API, MOD_DV3, "APIDavinci_CreateFontEx"));

    if(fontNames != NULL)
    {
        err = expandFontNames(fontNames, &fontNameList);
    }

    if(err == ERR_DAVINCI_OK)
        err = daVinci3_CreateFontEx( LGClientID,(void *)fontNameList, fontStyle, pointSize, charSet, (void **)font);

    while (fontNameList != NULL)
    {
        tempFontName = fontNameList;
        fontNameList = fontNameList->next;
        daVinciHEAP_free((void *)tempFontName->name);
        daVinciHEAP_free((void *)tempFontName);
    }
    DBG((CVR_API, MOD_DV3, "APIDavinci_CreateFontEx - status:0x%0X", err));
	return err;
}


static STATUS expandFontNames(FONT_NAME_LIST *fontNames, FONT_NAME_LIST **result)
{
    STATUS errorCode = ERR_DAVINCI_OK;
    FONT_NAME_LIST    *tempFontName;
    FONT_NAME_LIST *fontNameList = NULL;

    DBG((CVR_API, MOD_FON, "expandFontNames- Enter \n"));
    while(fontNames != NULL)
    {
        if(fontNames->name[0] == '\0')
        {
            DBG((CVR_ERR, MOD_FON, "expandFontNames - NULL input string - BAD PARAM \n"));
            errorCode = ERR_DAVINCI_BADPARAM;
            break;
        }
        tempFontName = (FONT_NAME_LIST *)daVinciHEAP_allocate(sizeof(FONT_NAME_LIST),DAVINCI_HEAP_USER_LEGACY);

        if(tempFontName == NULL)
        {
            DBG((CVR_FRQ, MOD_FON, " expandFontNames - meemory allocation failed \n"));
            errorCode = ERR_DAVINCI_NOMEM;
            break;
        }
        tempFontName->name  = (UBYTE *)LGExpandText((const UBYTE * )fontNames->name);

        if(tempFontName->name == NULL)
        {
            DBG((CVR_FRQ, MOD_FON, " expandFontNames - meemory allocation failed \n"));
            daVinciHEAP_free((void *)tempFontName);
            errorCode = ERR_DAVINCI_NOMEM;
            break;
        }

        if(fontNameList == NULL)
        {
            fontNameList = tempFontName;
            fontNameList->next = NULL;
        }
        else
        {
            tempFontName->next = fontNameList;
            fontNameList = tempFontName;

        }
        fontNames = fontNames->next;
    }

    if (errorCode != ERR_DAVINCI_OK)
    {
        while(fontNameList != NULL)
        {
            tempFontName = fontNameList;
            fontNameList = fontNameList->next;
            daVinciHEAP_free((void *)tempFontName->name);
            daVinciHEAP_free((void *)tempFontName);
        }
    }
    *result = fontNameList;
    DBG((CVR_API, MOD_FON, "expandFontNames- Exit errorCode = %x \n",errorCode));
    return errorCode ;
}

STATUS APIDavinci_CreateFontV1(FontData *fontData)
{
    FONT_NAME_LIST *fontNameList = NULL;
    FONT_NAME_LIST *fontName = NULL;
    FontData inputFontData = {0};
    STATUS errorCode = ERR_DAVINCI_OK;

    DBG((CVR_API, MOD_FON, "APIDavinci_CreateFontV1 - Enter"));

    if (fontData == NULL)
    {
        errorCode = ERR_DAVINCI_BADPARAM;
        return errorCode;
    }
    /* Since the input names are expanded , it is better to avoid updating
       input argument , hence make a copy of input data and update the name list */
    memcpy((void*)&inputFontData, fontData, sizeof(FontData));
    if(fontData->fontNames != NULL)
    {
         DBG((CVR_FRQ, MOD_FON,"APIDavinci_CreateFontV1-NameList not Null \n"));
         errorCode = expandFontNames(fontData->fontNames, &fontNameList);
         inputFontData.fontNames = fontNameList;
    }
    if( errorCode == ERR_DAVINCI_OK)
    {
        errorCode = daVinci3_CreateFontV1(LGClientID, &inputFontData);
    }
    while(fontNameList != NULL)
    {
        fontName = fontNameList;
        fontNameList = fontNameList->next;
        daVinciHEAP_free((void *)fontName->name);
        daVinciHEAP_free((void *)fontName);
    }
    DBG((CVR_API, MOD_FON, "APIDavinci_CreateFontV1 - Exit errorCode = %x \n", errorCode));
    return errorCode;
}
STATUS APIDavinci_DestroyFont(DavinciFont **font)
{
    return daVinci3_DestroyFont(LGClientID, (void**)font);
}

STATUS APIDavinci_SetFont(DavinciCanvas *canvas, DavinciFont *font)
{
    STATUS status = ERR_DAVINCI_BADPARAM;
    if(canvas != NULL)
    {
        status = daVinci3_SetFont(LGClientID, canvas, font);
    }
    return status;
}
STATUS APIDavinci_SetFontEx(DavinciCanvas *canvas, DavinciFont **fontlist, LONG Size)
{
    STATUS status = ERR_DAVINCI_BADPARAM;
    if(canvas != NULL && fontlist != NULL && fontlist[0] != NULL)
    {
        status = daVinci3_SetFontEx(LGClientID, canvas, (hDavinciFont *)fontlist, Size);
    }
    return status;
}

STATUS APIDavinci_SetUnicodeRange(DavinciCanvas *canvas, DavinciFontUnicodeRangeInfo* unicodeRangeInfo)
{
    STATUS status = ERR_DAVINCI_BADPARAM;
    DBG((CVR_API, MOD_FON, "APIDavinci_SetUnicodeRange - Entry "));
    if(canvas != NULL )
    {
        status = daVinci3_SetUnicodeRange(LGClientID, canvas, unicodeRangeInfo);
    }
    DBG((CVR_API, MOD_FON, "APIDavinci_SetUnicodeRange - Exit status = %x \n", status));
    return status;
}

STATUS APIDavinci_mapScripts(DavinciFont *fontReference, LONG *scriptList , LONG listSize )
{
    STATUS status = ERR_DAVINCI_BADPARAM;
    if(fontReference != NULL && scriptList != NULL)
    {
        status = daVinci3_mapScripts(LGClientID, fontReference, (int32_t *)scriptList, listSize);
    }
    return status;
}
STATUS APIDavinci_GetScriptId(UBYTE *isoString, LONG *scriptId)
{
    STATUS status = ERR_DAVINCI_BADPARAM;
    if(isoString != NULL && scriptId != NULL)
    {
        status = daVinci3_getScriptId(LGClientID, (char *)isoString, (int32_t *)scriptId);
    }
    return status;
}
STATUS APIDavinci_GetMaxNumberOfScalableFonts(USHORT *num)
{
    STATUS status = ERR_DAVINCI_BADPARAM;
    if(num != NULL)
    {
        status = daVinci3_getMaxNumberOfScalableFonts(LGClientID, num);
    }
    return status;
}
STATUS APIDavinci_DrawText(DavinciCanvas *canvas, UBYTE *string, LONG x, LONG y)
{
    uint16_t *string16 = NULL;
    STATUS status = ERR_DAVINCI_BADPARAM;

    if ( canvas != NULL )
    {
        string16 = LGExpandText(string);

        if ( string16 != NULL )
        {
            status = daVinci3_DrawText(LGClientID, canvas, string16, x, y);
            daVinciHEAP_free((void *)string16);
            string16 = NULL;
        }
    }

    return status;
}

STATUS APIDavinci_DrawTextFitWidth(DavinciCanvas *canvas, UBYTE *string, LONG x, LONG y, ULONG fitwidth, UBYTE *suffix)

{
    uint16_t *string16 = NULL;
    uint16_t *suffix16 = NULL;
    STATUS err = ERR_DAVINCI_NOMEM;

    if ( canvas != NULL && string != NULL && suffix != NULL )
    {
        string16 = LGExpandText(string);

        if ( string16 != NULL)
        {
            suffix16 = LGExpandText(suffix);

            if ( suffix16 != NULL )
            {
                err = daVinci3_DrawTextFitWidth(LGClientID, canvas, string16, x, y, fitwidth, suffix16);

                daVinciHEAP_free ((void *)suffix16 );
                suffix16 = NULL;
            }

            daVinciHEAP_free ((void *)string16 );
            string16 = NULL;
        }
    }





    return err;
}

/* ***************************************************************************

  (API) Trig.

*************************************************************************** */

#define TRIG_FP_RATIO 15

static const
LONG sineTable[360] = {
    0,571,1143,1714,2285,2855,3425,3993,4560,5126,5690,
    6252,6812,7371,7927,8480,9032,9580,10125,10668,
    11207,11743,12275,12803,13327,13848,14364,14876,
    15383,15886,16383,16876,17364,17846,18323,18794,
    19260,19720,20173,20621,21062,21497,21926,22347,
    22762,23170,23571,23964,24351,24730,25101,25465,
    25821,26169,26509,26841,27165,27481,27788,28087,
    28377,28659,28932,29196,29451,29697,29935,30163,
    30381,30591,30791,30982,31164,31336,31498,31651,
    31794,31928,32051,32165,32270,32364,32449,32523,
    32588,32643,32688,32723,32748,32763,32768,32763,
    32748,32723,32688,32643,32588,32523,32449,32364,
    32270,32165,32051,31928,31794,31651,31498,31336,
    31164,30982,30791,30591,30381,30163,29935,29697,
    29451,29196,28932,28659,28377,28087,27788,27481,
    27165,26841,26509,26169,25821,25465,25101,24730,
    24351,23964,23571,23170,22762,22347,21926,21497,
    21062,20621,20173,19720,19260,18794,18323,17846,
    17364,16876,16384,15886,15383,14876,14364,13848,
    13327,12803,12275,11743,11207,10668,10125,9580,
    9032,8480,7927,7371,6812,6252,5690,5126,4560,
    3993,3425,2855,2285,1714,1143,571,0,-571,-1143,
    -1714,-2285,-2855,-3425,-3993,-4560,-5126,-5690,
    -6252,-6812,-7371,-7927,-8480,-9032,-9580,-10125,
    -10668,-11207,-11743,-12275,-12803,-13327,-13848,
    -14364,-14876,-15383,-15886,-16383,-16876,-17364,
    -17846,-18323,-18794,-19260,-19720,-20173,-20621,
    -21062,-21497,-21926,-22347,-22762,-23170,-23571,
    -23964,-24351,-24730,-25101,-25465,-25821,-26169,
    -26509,-26841,-27165,-27481,-27788,-28087,-28377,
    -28659,-28932,-29196,-29451,-29697,-29935,-30163,
    -30381,-30591,-30791,-30982,-31164,-31336,-31498,
    -31651,-31794,-31928,-32051,-32165,-32270,-32364,
    -32449,-32523,-32588,-32643,-32688,-32723,-32748,
    -32763,-32768,-32763,-32748,-32723,-32688,-32643,
    -32588,-32523,-32449,-32364,-32270,-32165,-32051,
    -31928,-31794,-31651,-31498,-31336,-31164,-30982,
    -30791,-30591,-30381,-30163,-29935,-29697,-29451,
    -29196,-28932,-28659,-28377,-28087,-27788,-27481,
    -27165,-26841,-26509,-26169,-25821,-25465,-25101,
    -24730,-24351,-23964,-23571,-23170,-22762,-22347,
    -21926,-21497,-21062,-20621,-20173,-19720,-19260,
    -18794,-18323,-17846,-17364,-16876,-16384,-15886,
    -15383,-14876,-14364,-13848,-13327,-12803,-12275,
    -11743,-11207,-10668,-10125,-9580,-9032,-8480,
    -7927,-7371,-6812,-6252,-5690,-5126,-4560,-3993,
    -3425,-2855,-2285,-1714,-1143,-571
};

/**
 * Get the sine() of an angle, scaled up by an internal value as returned from
 * APIDavinci_GetTrigMathScale().
 *
 * @param   angle           Angle to query, specified in degrees.
 * @param   returnResult    Pointer to return value storage.
 * @return  A status code.
 *
 * @status  Complete.
 */
STATUS APIDavinci_GetSine( LONG angle, LONG *returnResult )
{
    STATUS rc = ERR_DAVINCI_BADPARAM;
    if ( returnResult != NULL )
    {
        while ( angle < 0 ) angle+=360;
        *returnResult = sineTable[ angle % 360 ];
        rc = OK;
    }
    return rc;
}

/**
 * Get the co-sine() of an angle, scaled up by an internal value as
 * returned from APIDavinci_GetTrigMathScale().
 *
 * @param   angle           Angle to query, specified in degrees.
 * @param   returnResult    Pointer to return value storage.
 * @return  A status code.
 *
 * @status  Complete.
 */
STATUS APIDavinci_GetCoSine( LONG angle, LONG *returnResult )
{
    return APIDavinci_GetSine( angle + 90, returnResult );
}

/**
 * Get the value used to scale up trig values such as Sine() and CoSine().
 *
 * @param   returnResult    Pointer to return result.
 * @return  A status code.
 *
 * @status  Complete.
 */
STATUS APIDavinci_GetTrigMathScale( LONG *returnResult )
{
    STATUS rc = ERR_DAVINCI_BADPARAM;
    if ( returnResult != NULL )
    {
        *returnResult = ( 1 << TRIG_FP_RATIO );
        rc = OK;
    }
    return rc;
}

/**
 * Get an integer approximation of the square root of a given number.
 *
 * @param   number      Number to root.
 * @param   returnResult    Pointer to return result.
 * @return  A status code. This is OK, or ERROR (if the number was -ve)
 *
 * @status  Complete.
 */
STATUS APIDavinci_GetApproxSQRT( LONG number, LONG *returnResult )
{
    STATUS  rc  =   ERROR;
    if ( number > 0 )
    {
        ULONG   val = (ULONG)number, temp, g = 0, b = 0x08000, bshft = 15;
        do
        {
            if ( val >= ( temp = (((g<<1)+b)<<bshft--)))
            {
                g+=b;
                val-=temp;
            }
        } while ( b >>= 1 );
        *returnResult = (LONG)g;
        rc = OK;
    }

    return rc;
}

/**
 * Create a new graphics canvas which is an exact clone of an existing one. The new
 * canvas shares the same video memory as the original, and as a duplicate set of attributes
 * such as colors, current font, and clipping boundary.
 *
 * @param   canvas          Graphics canvas to clone.
 * @param   returnResult    Pointer to return result, which on success will be the new
 *                          graphics context handle.
 * @return  A status code.
 *
 * @status  Implemented.
 */
STATUS APIDavinci_CloneCanvas( DavinciCanvas *source, DavinciCanvas **returnResult )
{
    STATUS  rc  =   ERR_DAVINCI_BADPARAM;
    if ( (source!=NULL) && ( returnResult != NULL ) )
    {
        /* copy source canvas struct, bump driver reference count, link to canvas list.
           If a font is registered, bump its ref count too. */
        rc = daVinci3_CloneCanvas(LGClientID,source, (hDavinciCanvas *)returnResult);

    }
    return rc;
}

/**
 * Create a graphics context from the given driver and initialise its contents with the image data
 * as supplied.
 *
 * @param   driverName      The driver to use to construct the new canvas. Currently this must
 *                          be the "DYNAMIC_MEMORY" device driver.
 * @param   imageData       Pointer to the Raw binary data which makes the image file.
 * @param   imageDataLen    Number of bytes pointed to by 'imageData'.
 * @param   returnResult    Pointer to return result which, on success, will be the new graphics handle.
 *
 * @return  A status code.
 *
 * @status  Implemented.
 */
STATUS APIDavinci_CreateCanvasFromImageData( UBYTE *driverName, UBYTE *imageData, LONG imageDataLen, DavinciCanvas **returnResult )
{
    STATUS  rc  =   ERROR;
    if ( ( driverName == NULL ) || ( imageData == NULL ) ||( returnResult == NULL ) )
    {
        rc = ERR_DAVINCI_BADPARAM;
    } else {
        rc = daVinci3_CreateCanvasFromImageData(LGClientID, (char *)driverName, imageData, imageDataLen, (hDavinciCanvas *)returnResult);
        if( !rc  && (*returnResult)->imageTAG != NULL)
        {
            /* Animated GIF */
            addImage((*returnResult)->imageTAG);

        }
    }
    return rc;
}


/**
 * Create a graphics context of the given dimensions from the given driver and initialise its contents with the
 * image data as supplied.
 *
 * @param   driverName      The driver to use to construct the new canvas. Currently this must
 *                          be the "DYNAMIC_MEMORY" device driver.
 * @param   imageData       Pointer to the Raw binary data which makes the image file.
 * @param   imageDataLen    Number of bytes pointed to by 'imageData'.
 * @param   canvasWidth     Width of the canvas to be created.
 * @param   canvasHeight    Height of the canvas to be created.
 * @param   returnResult    Pointer to return result which, on success, will be the new graphics handle.
 *
 * @return  A status code.
 *
 * @status  Implemented.
 */

STATUS APIDavinci_CreateCanvasFromImageDataEx(UBYTE *driverName,
                                                                                                   UBYTE *imageData,
                                                                                                   LONG imageDataLen,
                                                                                                   LONG canvasWidth,
                                                                                                   LONG canvasHeight,
                                                                                                   DavinciCanvas **returnResult )
{
    STATUS  rc = ERROR;
    rc = daVinci3_CreateCanvasFromImageDataEx( LGClientID, (char *)driverName,
				imageData, imageDataLen, canvasWidth, canvasHeight, (hDavinciCanvas *)returnResult);
    return rc;
}


/**
 * Offset the current graphics origin.
 *
 * @param    canvas        Canvas whose origin is to move.
 * @param    dx            signed displacement for X origin.
 * @param    dy            signed displacement for Y origin.
 * @return    a status code.
 *
 * @status    Complete.
 */
STATUS APIDavinci_TranslateCanvasOrigin( DavinciCanvas *canvas, LONG dx, LONG dy )
{
    STATUS rc = ERR_DAVINCI_BADPARAM;
    if ( canvas != NULL )
    {
        rc = daVinci3_TranslateCanvasOrigin(LGClientID, canvas, dx, dy);
    }
    return rc;
}

/**
 * Reset the current clipping rect, for a surface.
 * @param    canvas    Graphics canvas to operate on.
 * @return    A status code.
 *
 * @status    Implemented.        We may have a problem if we create a canvas width Zero width or height.
 */
STATUS APIDavinci_ResetClipArea( DavinciCanvas *canvas )
{
    STATUS rc = ERR_DAVINCI_BADPARAM;
    if ( canvas != NULL )
    {
        rc = daVinci3_ResetClipArea(LGClientID, canvas);
    }
    return rc;
}

/**
 * Modify a canvas's clip area. If there is a clip area present, the new one will be the
 * intersection between the current one and the specified bounds. If there is no clip
 * present, the clip will be set to the intersection between the device bounds and the
 * specified.
 *
 * @param    canvas        Canvas to operate on.
 * @param    x            X coordinate of the top-left pixel of the clip bound.
 * @param    y            Y coordinate of the top-left pixel of the clip bound.
 * @param    w            width of the clip bound.
 * @param    h            height of the clip bound.
 *
 * @return    A status code.
 *
 * @status    Unimplemented.
 */
STATUS APIDavinci_IntersectClipArea( DavinciCanvas *canvas, LONG x, LONG y, LONG w, LONG h )
{
    STATUS status = ERR_DAVINCI_BADPARAM;
    if ( canvas != NULL )
    {
        status = (daVinci3_IntersectClipArea(LGClientID, canvas, x, y, w, h ));
    }
    return status;

}

/**
 * Set the current clip area relative to the user origin.
 *
 * @param        canvas        Graphic canvas to query.
 * @param        x            Describes clip are relative to user origin.
 * @param        y            Describes clip are relative to user origin.
 * @param        w            Describes clip are relative to user origin.
 * @param        h            Describes clip are relative to user origin.
 * @return        A status code.
 *
 * @status    Implemented.
 */
STATUS APIDavinci_SetClip( DavinciCanvas *canvas, LONG x, LONG y, LONG w, LONG h )
{
    STATUS rc = ERR_DAVINCI_BADPARAM;
    if ( canvas != NULL )
    {
        rc = daVinci3_SetClip(LGClientID, canvas, x, y, w, h);
    }
    return rc;
}

/**
 * Get the current clip area relative to the user origin. If there is a user clip area set, the
 * return results will reflect the requested clip area regardless of device bounds. If there is
 * no user clip area, the return results reference an "effective" clip area against device bounds
 * (again relative to the user origin.)
 *
 * @param        canvas        Graphic canvas to query.
 * @param        x            Pointer to X return result.
 * @param        y            Pointer to Y return result.
 * @param        w            Pointer to W return result.
 * @param        h            Pointer to H return result.
 * @param        present        Pointer to BOOLEAN return. The result will be TRUE if there was
 *                            a user clip area specified. FALSE if the returned area is against
 *                            device bounds (no user clip).
 * @return        A status code.
 *
 * @status    Implemented.
 */
STATUS APIDavinci_GetClip( DavinciCanvas *canvas, LONG *x, LONG *y, LONG *w, LONG *h, BOOLEAN *present )
{
    STATUS rc = ERR_DAVINCI_BADPARAM;
    if ( canvas != NULL )
    {
            rc = daVinci3_GetClip(LGClientID, canvas,(int32_t *) x,(int32_t *) y,(int32_t *) w,(int32_t *) h,(int32_t *) present);
    }
    return rc;
}

/**
 * Set the current line width for the given canvas.
 *
 * @param   canvas      A graphics canvas.
 * @param   width       Width of line primitives when rendering. Must be > 0.
 *
 * @return  a status code
 *
 * @status  Complete.
 */
STATUS APIDavinci_SetLineWidth( DavinciCanvas *canvas, LONG width )
{
    STATUS rc = ERR_DAVINCI_BADPARAM;
    if ( ( canvas != NULL ) && ( width > 0 ) )
    {
        rc = daVinci3_SetLineWidth(LGClientID, canvas, width);
    }
    return rc;
}

/**
 * Get the current line width setting for the given canvas.
 *
 * @param   canvas          Graphics canvas to query.
 * @param   returnResult    Pointer to return result for width.
 * @return  A status code.
 *
 * @status  Complete.
 */
STATUS APIDavinci_GetLineWidth( DavinciCanvas *canvas, LONG *returnResult )
{
    STATUS rc = ERR_DAVINCI_BADPARAM;
    if ( ( canvas != NULL ) && ( returnResult != NULL ) )
    {
        rc = daVinci3_GetLineWidth(LGClientID, canvas,(int32_t *) returnResult);
    }
    return rc;
}

/**
 * Get the current line graphic color setting for the given canvas. Note that a
 * returned RGBA might not have the same value as a color which was previously
 * set. This is due to "closest color" matching when using a 256 color display.
 *
 * @param   canvas          Graphics canvas to query.
 * @param   returnResult    Pointer to return result for color.
 * @return  A status code.
 *
 * @status  Complete.
 */
STATUS APIDavinci_GetGraphicColorRGBA( DavinciCanvas *canvas, ULONG *returnResult )
{
    STATUS rc = ERR_DAVINCI_BADPARAM;
    if ( ( canvas != NULL ) && ( returnResult != NULL ) )
    {
        rc = daVinci3_GetGraphicColorARGB(LGClientID, canvas, (uint32_t *)returnResult);
    }
    return rc;
}

/**
 * Get the current graphics brush color setting for the given canvas. Note that a
 * returned RGBA might not have the same value as a color which was previously
 * set. This is due to "closest color" matching when using a 256 color display.
 *
 * @param   canvas          Graphics canvas to query.
 * @param   returnResult    Pointer to return result for color.
 * @return  A status code.
 *
 * @status  Complete.
 */
STATUS APIDavinci_GetBrushColorRGBA( DavinciCanvas *canvas, ULONG *returnResult )
{
    STATUS rc = ERR_DAVINCI_BADPARAM;
    if ( ( canvas != NULL ) && ( returnResult != NULL ) )
    {
        rc = daVinci3_GetBrushColorARGB(LGClientID, canvas, (uint32_t *)returnResult);
    }
    return rc;
}

/**
 * Get the current text color setting for the given canvas. Note that a
 * returned RGBA might not have the same value as a color which was previously
 * set. This is due to "closest color" matching when using a 256 color display.
 *
 * @param   canvas          Graphics canvas to query.
 * @param   returnResult    Pointer to return result for color.
 * @return  A status code.
 *
 * @status  Complete.
 */
STATUS APIDavinci_GetTextColorRGBA( DavinciCanvas *canvas, ULONG *returnResult )
{
    STATUS rc = ERR_DAVINCI_BADPARAM;
    if ( ( canvas != NULL ) && ( returnResult != NULL ) )
    {
        rc = daVinci3_GetTextColorARGB(LGClientID, (hDavinciCanvas)canvas, (uint32_t *)returnResult);
    }
    return rc;
}

/**
 * Set the current text shadow color for a Canvas using a 32 bit RGBA color value.
 *
 * @param   canvas      Davinci Canvas Handle
 * @param   rgba        32 bit color value.
 *
 * @return  Status code.
 *
 * @status  Complete.
 */
STATUS APIDavinci_SetTextShadowColorRGBA( DavinciCanvas *canvas, ULONG rgba )
{
    STATUS rc = ERR_DAVINCI_BADPARAM;
    if ( canvas != NULL )
    {
        rc = daVinci3_SetTextShadowColorARGB(LGClientID, canvas, rgba);
    }
    return rc;
}

/**
 * Get the current text shadow color setting for the given canvas. Note that a
 * returned RGBA might not have the same value as a color which was previously
 * set. This is due to "closest color" matching when using a 256 color display.
 *
 * @param    canvas            Graphics canvas to query.
 * @param    returnResult    Pointer to return result for color.
 * @return    A status code.
 *
 * @status    Complete.
 */
STATUS APIDavinci_GetTextShadowColorRGBA( DavinciCanvas *canvas, ULONG *returnResult )
{
    STATUS rc = ERR_DAVINCI_BADPARAM;
    if ( ( canvas != NULL ) && ( returnResult != NULL ) )
    {
        rc = daVinci3_GetTextShadowColorARGB(LGClientID, canvas, (uint32_t *)returnResult);
    }
    return rc;
}

/**
 * Set the current text-background color for a Canvas using a 32 bit RGBA color value.
 * This color is only used when text mode is set to OPAQUE.
 *
 * @param    canvas        Davinci Canvas Handle
 * @param    rgba        32 bit color value.
 *
 * @return    Status code.
 *
 * @status    Complete.
 */
STATUS APIDavinci_SetTextBackColorRGBA( DavinciCanvas *canvas, ULONG rgba )
{
    STATUS rc = ERR_DAVINCI_BADPARAM;
    if ( canvas != NULL )
    {
        rc = daVinci3_SetTextBackColorARGB(LGClientID, canvas, rgba);
    }
    return rc;
}

/**
 * Get the current text background color setting for the given canvas. Note that a
 * returned RGBA might not have the same value as a color which was previously
 * set. This is due to "closest color" matching when using a 256 color display.
 *
 * @param    canvas            Graphics canvas to query.
 * @param    returnResult    Pointer to return result for color.
 * @return    A status code.
 *
 * @status    Complete.
 */
STATUS APIDavinci_GetTextBackColorRGBA( DavinciCanvas *canvas, ULONG *returnResult )
{
    STATUS rc = ERR_DAVINCI_BADPARAM;
    if ( ( canvas != NULL ) && ( returnResult != NULL ) )
    {
        rc = daVinci3_GetTextBackColorARGB(LGClientID, canvas, (uint32_t *)returnResult);
    }
    return rc;
}

/**
 * Set the current text rendering mode.
 *
 * @param    canvas        Graphics canvas.
 * @param    mode        Text render mode.
 *
 * @return    A status code.
 *
 * @status    Complete.
 */
STATUS APIDavinci_SetTextMode( DavinciCanvas *canvas, ULONG mode )
{
    STATUS rc = ERR_DAVINCI_BADPARAM;
    if ( canvas != NULL )
    {
        rc = daVinci3_SetTextMode(LGClientID, canvas, mode);
    }
    return rc;
}

/**
 * Get the current text rendering mode.
 *
 * @param    canvas            Graphics canvas.
 * @param    returnResult    Pointer to return result.
 *
 * @return    A status code.
 *
 * @status    Complete.
 */
STATUS APIDavinci_GetTextMode( DavinciCanvas *canvas, ULONG *returnResult )
{
    STATUS rc = ERR_DAVINCI_BADPARAM;
    if ( ( canvas != NULL ) && ( returnResult != NULL ) )
    {
        rc = daVinci3_GetTextMode(LGClientID, canvas, (uint32_t *)returnResult);
    }
    return rc;
}

/**
 * Set the current graphics XOR render color.
 *
 * @param    canvas        Davinci Canvas Handle
 * @param    rgba        32 bit color value.
 *
 * @return    Status code.
 *
 * @status    Complete.
 */
STATUS APIDavinci_SetXORMode( DavinciCanvas *canvas, ULONG rgba )
{
    STATUS rc = ERR_DAVINCI_BADPARAM;
    if ( canvas != NULL )
    {
        rc = daVinci3_SetXORMode(LGClientID, canvas, rgba);
    }
    return rc;
}

/**
 * Disable any active XOR rendering.
 *
 * @param    canvas        Davinci Canvas Handle
 *
 * @return    Status code.
 *
 * @status    Complete.
 */
STATUS APIDavinci_UnsetXORMode( DavinciCanvas *canvas )
{
    STATUS rc = ERR_DAVINCI_BADPARAM;
    if ( canvas != NULL )
    {
        rc = daVinci3_UnsetXORMode(LGClientID, canvas);
    }
    return rc;
}

/**
 * Render set of lines from a list of vertices in the current graphic color, using the
 * current line width settings.
 *
 * @param    nPoints        The number of vertices in the render list.
 * @param    xData        Array of vertex X coordinates.
 * @param    yData        Array of vertex Y coordinates.
 * @param    bClose        TRUE if a final line should be draw between the last and first vertex to
 *                        close a polygon. FALSE to render the list as is.
 * @return    A status code.
 *
 * @status    Complete.
 */
STATUS APIDavinci_DrawPolyLine( DavinciCanvas *canvas, LONG nPoints, LONG *xData, LONG *yData, BOOLEAN bClose )
{
    STATUS rc = ERR_DAVINCI_BADPARAM;
    if ( ( canvas != NULL ) && ( xData != NULL ) && ( yData != NULL ) && ( nPoints >= 0 ) )
    {
        rc = daVinci3_DrawPolyLine(LGClientID, (hDavinciCanvas ) canvas, nPoints,(int32_t *) xData,(int32_t *) yData, bClose);
    }
    return rc;
}

/* ***************************************************************************

  (API) Arcs and Curves

*************************************************************************** */

/**
 * Draws the outline of a circular or elliptical arc covering the specified rectangle.
 *
 * The resulting arc begins at startAngle and extends for arcAngle degrees,
 * using the current graphic color.
 *
 * Angles are interpreted such that 0 degrees is at the 3o'clock position.
 * A positive value indicates a counter-clockwise rotation while a negative value
 * indicates a clockwise rotation.
 *
 * The center of the arc is the center of the rectangle whose origin x,y - and whose
 * size is specified by the width and height arguments.
 *
 *
 * The angles are specified relative to the non-square extents of the bounding rectangle
 * such that 45 degrees always falls on the line from the center of the ellipse to the
 * upper right corner of the bounding rectangle. As a result, if the bounding rectangle is
 * noticeably longer in one axis than the other, the angles to the start and end of the
 * arc segment will be skewed farther along the longer axis of the bounds.
 *
 * @param        x            the X coordinate of the upper-left corner of the arc to be drawn.
 * @param       y            the Y coordinate of the upper-left corner of the arc to be drawn.
 * @param       width        the width of the arc to be drawn.
 * @param       height        the height of the arc to be drawn.
 * @param       startAngle    the beginning angle.
 * @param       arcAngle    the angular extent of the arc, relative to the start angle.
 *
 * @return        a status code.
 *
 * @status    Implemented - should be okay but needs some testing.
 */
STATUS APIDavinci_DrawArc( DavinciCanvas *canvas, LONG x, LONG y, LONG width, LONG height, LONG startAngle, LONG arcAngle )
{
    STATUS rc = ERR_DAVINCI_BADPARAM;

    if ( canvas != NULL )
    {
        rc = daVinci3_DrawArc(LGClientID, canvas, x, y, width, height, startAngle, arcAngle);
    }
    return rc;
}

/**
 * Draws a filled circular or elliptical arc covering the specified rectangle.
 *
 * The resulting arc begins at startAngle and extends for arcAngle degrees,
 * using the current graphic color.
 *
 * Angles are interpreted such that 0 degrees is at the 3o'clock position.
 * A positive value indicates a counter-clockwise rotation while a negative value
 * indicates a clockwise rotation.
 *
 * The center of the arc is the center of the rectangle whose origin x,y - and whose
 * size is specified by the width and height arguments.
 *
 *
 * The angles are specified relative to the non-square extents of the bounding rectangle
 * such that 45 degrees always falls on the line from the center of the ellipse to the
 * upper right corner of the bounding rectangle. As a result, if the bounding rectangle is
 * noticeably longer in one axis than the other, the angles to the start and end of the
 * arc segment will be skewed farther along the longer axis of the bounds.
 *
 * @param        x            the X coordinate of the upper-left corner of the arc to be drawn.
 * @param       y            the Y coordinate of the upper-left corner of the arc to be drawn.
 * @param       width        the width of the arc to be drawn.
 * @param       height        the height of the arc to be drawn.
 * @param       startAngle    the beginning angle.
 * @param       arcAngle    the angular extent of the arc, relative to the start angle.
 *
 * @return        a status code.
 *
 * @status    Implemented - should be okay but needs some testing.
 */
STATUS APIDavinci_FillArc( DavinciCanvas *canvas, LONG x, LONG y, LONG width, LONG height, LONG startAngle, LONG arcAngle )
{
    STATUS rc = ERR_DAVINCI_BADPARAM;

    if ( canvas != NULL )
    {
        rc = daVinci3_FillArc(LGClientID, canvas, x, y, width, height, startAngle, arcAngle);
    }
    return rc;
}

/* ***************************************************************************

  (API) Polygon Rendering

*************************************************************************** */

/**
 * Render a solid polygon in the current brush color. The coordinates for the vertices must
 * be specified in a continuous order (clockwise or counter clockwise), and the resulting
 * polygon must be "convex".
 *
 * @param    canvas        Graphics context.
 * @param    nPoints        number of points in polygon.
 * @param    xData        X Coordinates for vertices.
 * @param    yData        Y Coordinates for vertices.
 * @return    A status code.
 *
 * @status    Implemented - should be okay but needs some testing.
 */
STATUS APIDavinci_DrawPolygon( DavinciCanvas *canvas, LONG nPoints, LONG *xData, LONG *yData )
{
    STATUS    rc    =    ERR_DAVINCI_BADPARAM;

    if ( (canvas!=NULL) && ( xData !=NULL ) && ( yData !=NULL ) )
    {
        rc = daVinci3_DrawPolygon(LGClientID, canvas, nPoints, (int32_t *)xData,(int32_t *) yData);
    }
    return rc;
}

/**
 * Get the current font associated with a graphics canvas. The reference count
 * will be incremented to indicate that an active reference to the font exists.
 *
 * @param   IN  : canvas    Graphics canvas.
 * @param   OUT : font      Font.
 * @return  A status code.
 *
 * @status  OK if successful or ERR_DAVINCI_BADPARAM otherwise.
 */
STATUS APIDavinci_GetFont( DavinciCanvas *canvas, DavinciFont **font )
{
    STATUS rc = ERR_DAVINCI_BADPARAM;

    if ( (canvas != NULL) && ( font != NULL ) )
    {
        rc = daVinci3_GetFont(LGClientID, canvas, (hDavinciFont *)font);
    }

    return rc;
}


/**
 * Get the character encoding of the given font..
 *
 * @param    IN  : font        Font handle whose encoding is to be found
 * @param    OUT : result      Pointer to return result that holds 1 byte character encoding value.
 * @return   A status code.
 *
 * @status   OK if successful or ERR_DAVINCI_BADPARAM/ERR_DAVINCI_NOFONT otherwise.
 */
STATUS APIDavinci_GetFontCharacterEncoding( DavinciFont *font, UBYTE *result )
{
    STATUS rc = ERR_DAVINCI_BADPARAM;

    if (font != NULL && result != NULL)
    {
        rc = daVinci3_GetFontCharacterEncoding(LGClientID, (hDavinciFont)font, result);
    }

    return rc;
}

/**
 * Get the font engine used for the given font..
 *
 * @param    IN  : font        Font handle whose engine type is to be found
 * @param    OUT : result      Pointer to return result that holds type of the font.
 *
 * @return   A status code.
 *
 * @status   OK if successful or ERR_DAVINCI_BADPARAM/ERR_DAVINCI_NOFONT otherwise.
 */
STATUS APIDavinci_GetFontEngineType( DavinciFont *font, ULONG *result )
{
    STATUS rc = ERR_DAVINCI_BADPARAM;

    if (font != NULL && result != NULL)
    {
        uint32_t local_result = 0;
        rc = daVinci3_GetFontEngineType(LGClientID, (hDavinciFont)font, &local_result);
        *result = (ULONG)local_result;
    }

    return rc;
}


/**
 * Get the character encoding type of the font currently selected in the given canvas.
 *
 * @param   IN  : canvas    Graphics canvas.
 * @param   OUT : result    Pointer to return result that holds 1 byte character encoding value.
 * @return  A status code.
 *
 * @status  OK if successful or ERR_DAVINCI_BADPARAM/ERR_DAVINCI_NOFONT otherwise.
 */

STATUS APIDavinci_GetCurrentFontCharacterEncoding( DavinciCanvas *canvas, UBYTE *result )
{
	STATUS status = ERR_DAVINCI_BADPARAM;
	if(canvas != NULL && result != NULL )
	{
		if( canvas->currentFont != NULL && canvas->currentFont->nativeFont != (FontTag)NULL)
		{
			status = daVinci3_GetFontCharacterEncoding(LGClientID, (hDavinciFont)(canvas->currentFont), result);
		}
		else
		{
			status = ERR_DAVINCI_NOFONT;
		}
	}
	return status;
}

/******************************************************************************************/
/**
 * Copies an area of the component by a distance specified by
 * <code>dx</code> and <code>dy</code>. From the point specified
 * by <code>x</code> and <code>y</code>, this method
 * copies downwards and to the right.  To copy an area of the
 * component to the left or upwards, specify a negative value for
 * <code>dx</code> or <code>dy</code>.
 * If a portion of the source rectangle lies outside the bounds
 * of the canvas <code>CopyArea</code> will be unable to copy all
 * the associated pixels.
 * @param       x the <i>x</i> coordinate of the source rectangle.
 * @param       y the <i>y</i> coordinate of the source rectangle.
 * @param       width the width of the source rectangle.
 * @param       height the height of the source rectangle.
 * @param       dx the horizontal distance to copy the pixels.
 * @param       dy the vertical distance to copy the pixels.
 *
 * @return        A status code.
 *
 * @status    Stub.
 */
STATUS APIDavinci_CopyArea( DavinciCanvas *canvas, LONG x, LONG y, LONG width, LONG height, LONG dx, LONG dy )
{
/* sujay */
    LONG    x2, y2, dx1, dy1, dx2, dy2;
    STATUS status = ERR_DAVINCI_BADPARAM;

    /*java marquee fix
           CQ:00277718 Application Crasher when loading a marquee Interactive application*/
    if( canvas != NULL )
    {
        x2 = x + width - 1;
        y2 = y + height - 1;
        dx1 = x + dx;
        dy1 = y + dy;
        dx2 = dx1 + width - 1;
        dy2 = dy1 + height - 1;

        status = APIDavinci_Blit( canvas, dx1, dy1, dx2, dy2,
                                 canvas, x, y, x2, y2,
                                 0, BLITMODE_NO_TRANSPARENT );
    }
    return status;
}

STATUS APIDavinci_Blit(DavinciCanvas *canvas, LONG dx1, LONG dy1, LONG dx2, LONG dy2,
                        DavinciCanvas *source, LONG sx1, LONG sy1, LONG sx2, LONG sy2,
                        ULONG blitParam, ULONG blitMode )
{
    STATUS status = ERR_DAVINCI_BADPARAM;

    if( source != NULL && canvas != NULL)
    {
        status = daVinci3_Blit(  LGClientID,canvas, dx1, dy1, dx2, dy2,
                        (DavinciCanvas *) source, sx1, sy1, sx2, sy2,
                        blitParam, blitMode );
    }
    return status;

}

STATUS APIDavinci_Blit_Ext(DavinciCanvas *canvas,
                       LONG dx1, LONG dy1, LONG dx2, LONG dy2,
                       DavinciCanvas *source,
                       LONG sx1, LONG sy1, LONG sx2, LONG sy2,
                       ULONG blitParam, ULONG blitMode, TAG *imageTAG)
{
    STATUS status = ERR_DAVINCI_BADPARAM;
    if( source != NULL && canvas != NULL)
    {
        if ( source->imageTAG ) /* If Animated Image */
        {
            UBYTE *driverName = NULL;

            LONG swidth = sx2-sx1+1;
            LONG sheight = sy2-sy1+1;
            LONG dwidth = dx2-dx1+1;
            LONG dheight = dy2-dy1+1;

            daVinci3_GetCanvasDriverName(LGClientID, canvas,&driverName);

            if( (strcmp( (char *)driverName,  "OSD1") == 0) || (strcmp( (char *)driverName,  "VISIBLE_SCREEN") == 0))
            {
                if ( (swidth==dwidth) && ( sheight == dheight ) )
                {
                    /*  No Scaling of Animated Image */
                    status =  APIGifSetDisplayParameters(  osdArea[0].tag , (TAG) source->imageTAG,(USHORT) dx1, (USHORT)dy1, 0, 0 );
                }else{
                    /*  Scaling of Animated Image */
                    status =  APIGifSetDisplayParameters(  osdArea[0].tag , (TAG) source->imageTAG,(USHORT) dx1, (USHORT)dy1, (USHORT)dwidth, (USHORT)dheight );
                }
            }
            else if ( (strcmp( (char *)driverName, "OSD1_OFFSCREEN") == 0) || (strcmp( (char *)driverName, "OFF_SCREEN") == 0) )
            {
                if ( (swidth==dwidth) && ( sheight == dheight ) )
                {
                    /*  No Scaling of Animated Image */
                    status =  APIGifSetDisplayParameters(  osdArea[1].tag , (TAG) source->imageTAG,(USHORT) dx1, (USHORT)dy1, 0, 0 );
                }else{
                    /*  Scaling of Animated Image */
                    status =  APIGifSetDisplayParameters(  osdArea[1].tag , (TAG) source->imageTAG,(USHORT) dx1, (USHORT)dy1, (USHORT)dwidth, (USHORT)dheight );
                }
            }
            else
            {
                status = ERR_DAVINCI_BADPARAM;
            }

            /* If Everything is OK,Display the First Frame */
            if (status == OK)
            {
                status = APIGifShow( (TAG) source->imageTAG);
            }
            else
            {
                    /* Error occured during scaling/no-scaling animated GIF , or the feature itself not supported
                         hence return */

                    *imageTAG = NULL ;
                    return ( status) ;
             }

            if(imageTAG)
            {
                *imageTAG =  source->imageTAG;
            }


         }else{

            if(imageTAG)
            {
                *imageTAG =  0; /* If the Image is not a AnimatedGif Do a normal blit and set imageTAG as zero */
            }
            status = daVinci3_Blit(LGClientID, canvas, dx1, dy1, dx2, dy2,
                             source, sx1, sy1, sx2, sy2, blitParam, blitMode);

        }
    }

    return status;
}

/************************************************************************/
/*                          Get the GIF Status                                                                     */
/************************************************************************/
/**
 * Function:    APIDavinci_GetAnimationStatus
 *
 * Description: Gets the status of the animation.
 *
 * @param   imageTAG  tag for the Animated Image.
 *
 * @return  A status code OK or ERROR.
 *
 * status   STUB
 */

STATUS APIDavinci_GetAnimationStatus( TAG imageTAG,USHORT *imageOperationStatus,USHORT *imageFrameNo )
{

    STATUS status = ERROR;
    if ( isImageTAGExist(imageTAG) )
    {
        status = APIGifGetAnimationStatus( imageTAG,imageOperationStatus, imageFrameNo);
    }
    return status;
}

/*****************************************************************************

  (API) HandleImageOperations

*************************************************************************** */
/**
 * Function:    APIDavinci_GifShow
 *
 * Description: Always shows only first frame of the Animated Image.
 *
 * @param   imageTAG  tag for the Animated Image.
 *
 * @return  A status code OK or ERROR.
 */
STATUS APIDavinci_GifShow( TAG imageTAG )
{
    STATUS status = ERROR;

    if ( isImageTAGExist(imageTAG) )
    {
        status  =   APIGifShow( imageTAG );
    }
    return status;
}
/**
 * Function:    APIDavinci_GifHide
 *
 * Description: Hides the image, i.e. clears the image from the screen.
 *
 * @param   imageTAG  tag for the Animated Image.
 *
 * @return  A status code OK or ERROR.
 */
STATUS APIDavinci_GifHide( TAG imageTAG )
{
    STATUS status = ERROR;

    if ( isImageTAGExist(imageTAG) )
    {
        status  =   APIGifHide( imageTAG );
    }
    return status;
}

/**
 * Function:    APIDavinci_GifStart
 *
 * Description: To start animating the image.
 *
 * @param   imageTAG  tag for the Animated Image.
 *
 * @return  A status code OK or ERROR.
 */
STATUS APIDavinci_GifStart( TAG imageTAG, BOOLEAN anim_infinite )
{
    STATUS status = ERROR;

    if ( isImageTAGExist(imageTAG) )
    {
        status  =   APIGifStart( imageTAG, anim_infinite );
    }
    return status;
}

/**
 * Function:    APIDavinci_GifStop
 *
 * Description: image tag of the gif to be stopped.
 *
 * @param   imageTAG  tag for the Animated Image.
 *
 * @return  A status code OK or ERROR.
 */
STATUS APIDavinci_GifStop( TAG imageTAG )
{

    STATUS status = OK;

    if ( isImageTAGExist(imageTAG) )
    {
        status  =   APIGifStop( imageTAG );
    }
    return status;
}

/**
 * Function:    APIDavinci_GifDestroy
 *
 * Description: image tag of the image to be stopped.
 *
 * @param   This function sends the message to destroy the image memory contents.
 *
 * @return  A status code OK or ERROR.
 */
STATUS APIDavinci_GifDestroy( TAG imageTAG )
{
    STATUS status = ERROR;

    if ( isImageTAGExist(imageTAG) )
    {

        /* If Application explicitly removes any Animated image */
      status = removeImage( imageTAG );

    }
    return status;
}

/***********************************************************************************************/

/* Animated Image List maintained for keeping track of number of image objects drawn so far.   */

/***********************************************************************************************/

/**
 * Function:    addImage
 *
 * Description: Adds the image tag of the animated GIF to the list, fImageList.
 *
 * @return  A status code OK or ERROR based on successful or failure respectively
 */
static STATUS addImage(TAG imageTAG )
{
    STATUS          status = ERROR;
    IMAGE_ID_INFO   *image_info;

    /* Allocate memory for the list entry */
    image_info = (IMAGE_ID_INFO *)daVinciHEAP_allocate(sizeof(IMAGE_ID_INFO),DAVINCI_HEAP_USER_LEGACY);

    if((imageTAG != NULL) && (image_info != NULL))
    {
        status = OK;
        image_info->imageTAG = imageTAG;

        if(fImageList == NULL)
        {
            /* First Image */
            fImageList = image_info;
            image_info->next = NULL;
        }
        else
        {
            /* Added the new image at the beginning of the fImageList */
            image_info->next = fImageList;
            fImageList = image_info;
        }
    }
    return status;
}

/**
 * Function:    removeImage
 *
 * Description: Calls GIF API to Destroy the animated GIF corresponding to the imageTAG given and
 *              removes the image tag of the animated GIF from the list, fImageList
 */
static STATUS removeImage(TAG imageTAG)
{
    IMAGE_ID_INFO *temp_image_info = NULL, *prev_image_info = NULL;
    STATUS status = ERROR;

    if(( imageTAG != 0) && (imageTAG != NULL) && (fImageList != NULL))
    {
        /* if first image object to be deleted*/

        if (fImageList->imageTAG == imageTAG)
        {
            APIGifDestroy(fImageList->imageTAG);

            temp_image_info = fImageList->next;
            daVinciHEAP_free((void*)fImageList);
            fImageList = temp_image_info;
        }
        else
        {
            prev_image_info = fImageList; /* Search from the second element in the list */
            temp_image_info = fImageList->next;
            /* Search for the imageTAG in the list and delete the item from the list */
            while (temp_image_info != NULL)
            {
                if(temp_image_info->imageTAG == imageTAG)
                {
                    APIGifDestroy(temp_image_info->imageTAG);

                    prev_image_info->next = temp_image_info->next;
                    daVinciHEAP_free((void *)temp_image_info);
                    break;
                }
                prev_image_info = temp_image_info;
                temp_image_info = temp_image_info->next;
            }
        }
        status = OK;
    }

    return status;
}

/**
 * Function:    APIDavinci_RemoveAllAnimImage
 *
 * Description: called when engine is shutting down so that all the images
 *              which are not destroyed by the application will be destroyed.
 *
 * @param   void.
 *
 * @return  void
 */
void   APIDavinci_RemoveAllAnimImage()
{

    IMAGE_ID_INFO *temp_image_info = NULL;

    while( fImageList != NULL )
    {

        APIGifDestroy(fImageList->imageTAG);

        temp_image_info = fImageList;
        fImageList = fImageList->next;
        daVinciHEAP_free((void *)temp_image_info);

        temp_image_info = NULL;

    }
}

/**
 * Function:    isImageTAGExist
 *
 * Description: Checks whether the given image tag exist in the list of animated GIFs, fImageList
 *
 * @return  TRUE if imageTAG exists in the list, or else FALSE is returned.
 */
static BOOLEAN isImageTAGExist( TAG imageTAG )
{
    BOOLEAN isImageTAGValid ;

    IMAGE_ID_INFO *item = fImageList;

    while(item &&((ULONG)(item->imageTAG) != (ULONG)imageTAG))
    {
        item = item->next;
    }

    isImageTAGValid = item ? TRUE : FALSE;

    return isImageTAGValid;
}

/**
 * Exchange OSD areas such that the offscreen one becomes visible, and the on screen becomes
 * offscreen. Canvas objects are not modified, therefore a canvas which is created for offscreen
 * will still be offscreen after the flip.
 */
STATUS APIDavinci_ScreenFlip( void )
{
    return daVinci3_ScreenFlip(LGClientID);
}

/**
 * Get the pixel width of a string.
 *
 * @param    font        Font handle that should be used to size the text.
 * @param    string        Text string to size.
 * @param    result        Pointer to return result.
 * @return    A status code.
 *
 * @status    Implemented.
 */
STATUS APIDavinci_FontStringWidth( DavinciFont *font, UBYTE *string, LONG *result )
{
    STATUS rc = ERR_DAVINCI_BADPARAM;
    uint16_t *string16 = NULL, *tempString16 = NULL;
    uint32_t engineType = 0;
    int32_t charWidth = 0;

    if ((font!=NULL) && (string != NULL) && (result != NULL))
    {
        tempString16 = string16 = LGExpandText(string);

        if (string16 != NULL)
        {
            rc = daVinci3_GetFontEngineType(LGClientID, (hDavinciFont)font, &engineType);

            if ((rc == ERR_DAVINCI_OK) && (engineType == TYPE_SINOTYPE_FONT))
            {
                while (tempString16[0] != 0)
                {
                    if (isRangeSupported(tempString16[0]))
                    {
                        result[0] += font->fontFormatProperties.pointSize;
                    }
                    else
                    {
                        daVinci3_FontCharWidth(LGClientID, font, tempString16[0], &charWidth);
                        result[0] += charWidth;
                    }

                    tempString16++;
                }

                rc = ERR_DAVINCI_OK;
            }
            else
            {
                rc = daVinci3_FontStringWidth(LGClientID, font,string16, (int32_t *)result);
            }

            daVinciHEAP_free((void *)string16);
            string16 = NULL;
        }
    }

    return rc;
}

/**
 * Get the pixel width of a string.
 *
 * @param    canvas        [IN]Handle to the canvas for which the string to be calculated
 * @param    string        [IN]Text string for which the width and height should be calculated.
 * @param    width         [OUT]Pointer to the integer pointer for which the calculated width has to be assigned
 * @param    height        [OUT]Pointer to the integer pointer for which the calculated height has to be assigned
 * @return    A status code.
 *
 * @status    Implemented.
 */
STATUS APIDavinci_FontStringDimension(DavinciCanvas *canvas, UBYTE *string, LONG *width, LONG *height)
{
    STATUS rc = ERR_DAVINCI_BADPARAM;
    uint16_t *string16 = NULL;

    if ((canvas != NULL) && (string != NULL) && (width != NULL) && (height != NULL))
    {
        string16 = LGExpandText(string);
        if (string16 != NULL)
        {
            rc = daVinci3_FontStringDimension(LGClientID, canvas, string16, (int32_t *)width, (int32_t *)height);
            daVinciHEAP_free ((void *)string16);
            string16 = NULL;
        }
    }

    return rc;
}

/**
 * Change the styling associated with a font. Note than any changes made will affect ALL users
 * of this font object.
 *
 * @param   font            Font handle to modify.
 * @param   stylesToAdd     Mask of any new font styles to add.
 * @param   stylesToRemove  Mask of any font styles to remove.
 * @param   newSize         New Size to apply to a font. (0 means leave it alone!)
 * @return  A status code.
 *
 * @status  Complete.
 */
STATUS APIDavinci_ModifyFontStyle( DavinciFont *font, LONG stylesToAdd, LONG stylesToRemove, LONG newSize )
{
    STATUS rc = ERR_DAVINCI_BADPARAM;
    if ( font != NULL )
    {
        rc = daVinci3_ModifyFontStyle(LGClientID, font, stylesToAdd, stylesToRemove, newSize);
    }
    return rc;
}

/* ***************************************************************************

  (API) Color Pixel Testing

*************************************************************************** */

/**
 * Set the variance allowed for color elements when doing a test for color equivilance.
 *
 * The default color allowance rules for a new unique canvas, are set to match the
 * closest color matching rules and are probably sufficient for all apps.
 *
 * @param    canvas        Graphic object.
 * @param    red        Range allowed for difference in RED component to match positive.
 * @param    green    Range allowed for difference in GREEN component to match positive.
 * @param    blue    Range allowed for difference in BLUE component to match positive.
 * @param    alpha    Range allowed for difference in ALPHA component to match positive.
 * @return    A status code.
 */
STATUS APIDavinci_SetColorTestAllowance( DavinciCanvas *canvas, UBYTE red, UBYTE green, UBYTE blue, UBYTE alpha )
{
    STATUS    rc    =    ERR_DAVINCI_BADPARAM;
    if ( canvas != NULL )
    {
        rc = daVinci3_SetColorTestAllowance(LGClientID, canvas, red, green, blue, alpha);
    }
    return rc;
}

/**
 * Get the variance allowed for color elements when doing a test for color equivilance.
 *
 * @param    canvas        Graphic object.
 * @param    red        Pointer to result, receives range allowed for difference in RED component to match positive.
 * @param    green    Pointer to result, receives range allowed for difference in GREEN component to match positive.
 * @param    blue    Pointer to result, receives range allowed for difference in BLUE component to match positive.
 * @param    alpha    Pointer to result, receives range allowed for difference in ALPHA component to match positive.
 * @return    A status code.
 */
STATUS APIDavinci_GetColorTestAllowance( DavinciCanvas *canvas, UBYTE *red, UBYTE *green, UBYTE *blue, UBYTE *alpha )
{
    STATUS    rc    =    ERR_DAVINCI_BADPARAM;
    if ( canvas != NULL )
    {
        rc = daVinci3_GetColorTestAllowance(LGClientID, canvas, red, green, blue, alpha);
    }
    return rc;
}

/**
 * Check to see if the given pixel coordinates fall within the current clip bounds of a canvas.
 *
 * @param    canvas        Graphic object.
 * @param    x            Origin biased, X coordinate to test.
 * @param    y            Origin biased, Y coordinate to test.
 * @param    result        Pointer to result. Set to TRUE if the coordinates are valid.
 * @return    A status code.
 */
STATUS APIDavinci_PixelVisible( DavinciCanvas *canvas, LONG x, LONG y, BOOLEAN *result )
{
    STATUS    status    =    ERR_DAVINCI_BADPARAM;
    if ( ( canvas != NULL ) && ( result != NULL ) )
    {
        status = daVinci3_PixelVisible(LGClientID, canvas, x, y, (int32_t *)result);

    }
    return status;
}

/**
 * Get the actual RGBA value for a given pixel. If the coordinates are offscreen, 0 is
 * returned. The actual RGBA pixel value may not be identical to the requested color
 * for a draw operation. The color used depends on any available palette entry (closest match).
 *
 * Therefore, to compare pixel values, the APIDavinci_TestPixel() routine should be used
 * and the allowable variance in color components set using APIDavinci_SetColorTestAllowance().
 *
 * @param    canvas        Graphic object.
 * @param    x            Origin biased, X coordinate to test.
 * @param    y            Origin biased, Y coordinate to test.
 * @param    result        Pointer to result. Set to TRUE if the coordinates are valid.
 * @return    A status code.
 */
STATUS APIDavinci_GetPixel( DavinciCanvas *canvas, LONG x, LONG y, ULONG *result )
{
    STATUS    status    =    ERR_DAVINCI_BADPARAM;
    if ( ( canvas != NULL ) && ( result != NULL ) )
    {
        status = daVinci3_GetPixel(LGClientID, canvas, x, y, (uint32_t *)result);
    }
    return status;
}

/**
 * Using color matching allowances, check to see if a canvas pixel at given coordinates can
 * be assumed to be a match for the supplied RGBA color value.
 */
STATUS APIDavinci_TestPixel( DavinciCanvas *canvas, LONG x, LONG y, ULONG rgba, BOOLEAN *result )
{
    STATUS    status    =    ERR_DAVINCI_BADPARAM;
    if ( ( canvas != NULL ) && ( result != NULL ) )
    {
        status = daVinci3_TestPixel(LGClientID, canvas, x, y, rgba, (int32_t *)result);
    }
    return status;
}

/* ***************************************************************************

  (API) Color mapping.

*************************************************************************** */

/**
 * Remap the colors used in a canvas.
 *
 * @param canvas        Canvas object to color remap.
 * @param numEntires    Number of colors to remap.
 * @param table            An array consisting of <n> pairs of colors, specified
 *                        as 32bit ARGB values. The first of the pair is a current
 *                        source color, the second item of a pair is the color to
 *                        change to.
 */
STATUS APIDavinci_RemapCanvas( DavinciCanvas *canvas, ULONG numEntries, ULONG *table )
{
    STATUS    status    =    ERR_DAVINCI_BADPARAM;
    if ( canvas != NULL )
    {
        status = daVinci3_RemapCanvas(LGClientID, canvas, (uint32_t)numEntries, (uint32_t*)table);
    }
    return status;
}

/*
 * Function:    APIDavinci_FillFontMetrics
 * Description: Returns the font data
 * status       STUB
 */
STATUS APIDavinci_FillFontMetrics( DavinciFont *font, DavinciFontMetrics *metrics )
{
	return daVinci3_FillFontMetrics(LGClientID,(hDavinciFont)font, (DaVinciFontMetrics *)metrics);
}

/**
 * Function:    APIGettheError
 * Description: Returns the error data
 * status       STUB
 */

STATUS APIGettheError(UBYTE **o_Errorbuf)
{
    /* Check to see if its an image error else return ERR_DAVINCI_BADPARAM */
    return OK;
}

/*****************************************************************************
*
* Function Name : APIDavinci_FillCanvasWithBitmapData
* Description   : Fills a given Canvas structure with the bitmap image data
*                 provided. The dimensions of the supplied Canvas must match
*                 that of the supplied bitmap.
*
* Arguments     : IN: canvas     - Pointer to the Canvas
*                 IN: imageData  - Pointer to the bitmap image data. The
*                                  following colour depths are supported:
*                                  BPP1, BPP8
*                 IN: palette    - Pointer to a YUVA colour palette
*                 IN: numColours - Number of colour entries in palette
* Modifies      :
* Returns       : OK if successful
*                 ERR_DAVINCI_BADPARAM if the parameters provided are invalid
* Status        : STUB
*
*****************************************************************************/
STATUS APIDavinci_FillCanvasWithBitmapData(DavinciCanvas *canvas, BITMAP *bitmap, OSDYUVCOLOUR *palette, UBYTE numColours)
{
    STATUS rc;

    if ((canvas == NULL) || (bitmap == NULL) || (palette == NULL) || (numColours == 0))
    {
        rc = ERR_DAVINCI_BADPARAM;
    }
    else
    {
        rc = OK;
    }
    return rc;
}

/**
 * Get palette id for the current palette. Initially this id is set to 0.
 * ID is increamented each time a palette is changed.
 *
 * @param     paletteID
 *
 *
 * @return    An API status code.
 * Status     STUB
 */
STATUS APIDavinci_GetPaletteID( UBYTE *paletteID )
{
    *paletteID = 0;
    return OK;
}

/**
 * Retrieves the width and height of the supplied JPEG image.
 *
 * @param imageData     JPEG Image buffer to be decoded
 * @param imageDataLen  Size of the image buffer
 * @param width         Pointer where the retrieved width will be stored
 * @param height        Pointer where the retrieved height will be stored
 *
 * @return STATUS       OK/ERROR
 *
 * status               STUB
 */
 /*sujay */
STATUS APIDavinci_GetJPEGImageSize(const UBYTE *imageData, ULONG imageDataLen, USHORT *width, USHORT *height)
{
    STATUS rc = OK;

    if(width != NULL && height != NULL)
    {
        int w=0,h=0;
        rc = daVinci3_GetImageSize(LGClientID,(UBYTE *) imageData, imageDataLen, &w, &h);
        if ( rc != ERR_DAVINCI_IMAGE_DECODE)
        {
            *width  = (USHORT)w;
            *height = (USHORT)h;
        }
        else
        {
            *width  = 0 ;
            *height = 0 ;
        }
    }

    return rc ;
}

/**
 * Scales the buffer given and render the decoded buffer to the specified area.
 *
 * @param hw_area_tag     Tag to the area on which the image should be rendered (VISIBLE or OFFSCREEN)
 * @param source              Buffer to be scaled.
 * @param sx                    X co-ordinate of the source image
 * @param sy                    Y co-ordinate of the source image
 * @param sw                   Width of the source image
 * @param sh                    Height of the source image
 * @param dx                    X co-ordinate of the destination image
 * @param dy                    Y co-ordinate of the destination image
 * @param dw                   Width of the destination image
 * @param dh                    Height of the destination image
 * @param bytesPerPixel      Number of bytes that make up a Pixel
 *
 * @return STATUS       OK/ERROR
 *
 * @status                   STUB
 */
STATUS APIDavinci_ScaleAndBlitBuffer(  TAG sourcetag,TAG desttag, LONG sx, LONG sy, LONG sw, LONG sh,
                     LONG dx, LONG dy, USHORT dw, USHORT dh)
{
    STATUS rc                 = OK;

    hDavinciCanvas src_hcanvas = (hDavinciCanvas)LGGetCanvas(sourcetag );
    hDavinciCanvas dst_hcanvas = (hDavinciCanvas)LGGetCanvas( desttag);

    daVinci3_ScaleAndBlitBuffer(LGClientID,src_hcanvas, dst_hcanvas, sx, sy, sw, sh, dx, dy, dw, dh);
    return rc;
}

/**
 * Decodes the JPEG image and render the decoded buffer to the specified area.
 *
 * @param area_tag      Tag to the area on which the image should be rendered (VISIBLE or OFFSCREEN)
 * @param x             X co-ordinate for positioning the image
 * @param y             Y co-ordinate for positioning the image
 * @param imageData     JPEG Image buffer to be decoded
 * @param imageDataLen  Size of the image buffer
 * @param color_depth   Color depth to be used for decoding (8bit, 16bit etc)
 * @param palette       Pointer to the Palette that will be used by the decoder
 *                      for down-converting the color depth to 8 bit.
 *
 * @return STATUS       OK/ERROR
 *
 * @status              STUB
 */
STATUS APIDavinci_DecodeAndBlitJPEG(TAG area_tag, USHORT x, USHORT y,
                            const UBYTE *imageData, ULONG imageDataLen,
                            COLOUR_DEPTH color_depth, OSDYUVCOLOUR *palette,
                            USHORT width, USHORT height)
{
    STATUS rc                 = OK;
    hDavinciCanvas hcanvas = NULL;
    DAVINCI_DECL;
    int32_t srcwidth=0, srcheight=0;
    UBYTE bScale = 0;
    USHORT destX = x;
    USHORT destY = y;
    DavinciCanvas *tempCanvas= NULL;
    DBG((CVR_API, MOD_DV3, "APIDavinci_DecodeAndBlitJPEG"));
    hcanvas = (hDavinciCanvas) LGGetCanvas(area_tag);
    rc = daVinci3_GetImageSize(LGClientID, (UBYTE *)imageData, imageDataLen, &srcwidth, &srcheight);/* Bala - BUILD */
    if(rc != ERR_DAVINCI_OK)
    {
        return rc;
    }

    if((srcwidth != width || srcheight != height) &&
        (srcwidth > 0) && (srcheight > 0))
    {
        rc = APIDavinci_CreateCanvas((UBYTE *)"DYNAMIC_MEMORY",  0, 0,
                                srcwidth, srcheight,
                                &tempCanvas);
        if(rc != OK)
        {
            return rc;
        }

        bScale = 1;
        x = 0;
        y = 0;
    }

    if(tempCanvas != NULL)
    {
        int32_t status = ERR_DAVINCI_OK;
        status = daVinci3_DrawImage(LGClientID, tempCanvas, (UBYTE *)imageData, imageDataLen, /* Bala - BUILD */
                               x,y, 0, 0, BLITMODE_NO_TRANSPARENT);
        if(status != ERR_DAVINCI_OK)
        {
            APIDavinci_DestroyCanvas(&tempCanvas);
            tempCanvas = NULL;
            bScale = 0;
        }
    }
    else
    {

        DAVINCI(daVinci3_DrawImage(LGClientID, hcanvas, (UBYTE *)imageData, imageDataLen, /* Bala - BUILD */
                               x,y, 0, 0, BLITMODE_NO_TRANSPARENT));
    }

    if((bScale == 1) && (tempCanvas != NULL))
    {
        rc = daVinci3_ScaleAndBlitBuffer(LGClientID,(hDavinciCanvas *)tempCanvas,hcanvas,0,0,srcwidth,srcheight,destX,destY,width,height);
    }

    if(tempCanvas != NULL )
        APIDavinci_DestroyCanvas(&tempCanvas);

    DBG((CVR_API, MOD_DV3, "APIDavinci_DecodeAndBlitJPEG - status:0x%0X", davinci_rc));
	return davinci_rc;

    return rc;
}

/**
 * Read an image from a given area and return a Byte Array.
 *
 * @param area_tag      Tag to the area on which the image should be rendered (VISIBLE or OFFSCREEN)
 * @param x             X co-ordinate for positioning the image
 * @param y             Y co-ordinate for positioning the image
 * @param width         Width of the image
 * @param height        Height of the image
 * @param pixelBuffer   Return Parameter contains the Byte Array
 *
 * @return STATUS       OK/ERROR
 *
 * @status              STUB
 */
STATUS APIDavinci_ReadImageFromArea(TAG area_tag, USHORT x, USHORT y,
                                    USHORT width, USHORT height, UBYTE* pixelBuffer)
{
    return OK;
}

/*************************************************************
 * Function    : APIDavinci_SetGOBitmapInfo
 *
 * Description : Set the Graphic Object bitmap to the canvas.
 *               This set/get API is introduced to avoid DavinciCanvas structure
 *               coupling in other components.
 *
 * @param        canvas - the canvas to which the GraphicObjectBitmapData should be associated.
 * @param        goBitmapInfo -  the GraphicObjectBitmapData pointer.
 *
 * @return     OK
 *
 *************************************************************/
STATUS APIDavinci_SetGOBitmapInfo(DavinciCanvas *canvas, GraphicObjectBitmapData *goBitmapInfo)
{
    STATUS status = ERR_DAVINCI_BADPARAM;
    if(canvas != NULL)
    {
        canvas->goBitmapInfo = goBitmapInfo;
        status = ERR_DAVINCI_OK;
    }
    return status;
}

/*************************************************************
 * Function    : APIDavinci_GetGOBitmapInfo
 *
 * Description : Get the Graphic Object bitmap associated with the canvas.
 *               This set/get API is introduced to avoid DavinciCanvas structure
 *               coupling in other components.
 *
 * @param        canvas - the canvas whose GraphicObjectBitmapData should be retrieved.
 * @param        goBitmapInfo -  the GraphicObjectBitmapData pointer to be filled.
 *
 * @return     OK
 *
 *************************************************************/
STATUS APIDavinci_GetGOBitmapInfo(DavinciCanvas *canvas, GraphicObjectBitmapData **goBitmapInfo)
{
    STATUS status = ERR_DAVINCI_BADPARAM;
    if(canvas != NULL)
    {
        *goBitmapInfo = canvas->goBitmapInfo;
         status = ERR_DAVINCI_OK;
    }
    return status;
}

/* Hi Definition */
/*************************************************************
 * Function    : APIDavinci_SetInputResolution
 *
 * Description : Set the Input resolution in which the screen is designed.
 *
 * @param        resolution - the resolution in which the input has to be set.
 *
 * @return      OK/ERROR
 *
 *************************************************************/
STATUS APIDavinci_SetInputResolution(ULONG resolution)
{
    STATUS status = OK;

     switch(resolution)
    {
        case DR_720X480I:
        case DR_720X480P:
            resolution = GRAPHICS_RESOLUTION_SD_NTSC;
            break;

        case DR_720X576I:
        case DR_720X576P:
            resolution = GRAPHICS_RESOLUTION_SD_PAL;
            break;

        case DR_1280X720P:
            resolution = GRAPHICS_RESOLUTION_HD_720p;
            break;

        case DR_1920X1080I:
            resolution = GRAPHICS_RESOLUTION_HD_1080i;
            break;

        case DR_640X480P:
            DBG((CVR_FRQ, MOD_DV3, "APIDavinci_SetInputResolution:: DR_640X480P is not supported by graphics\n"));
            status = FEATURE_NOT_SUPPORTED;
            break;

        default:
            DBG((CVR_FRQ, MOD_DV3, "APIDavinci_SetInputResolution:: Unknown Input Resolution\n"));
            status = ILLEGAL_PARAMETER;
            break;
    }

    if(status == OK)
    {
        if((status = daVinci3_SetInputResolution(LGClientID, resolution)) == OK)
        {
#ifdef CDI_IMPLEMENTATION
#ifdef GRAPHICS_NATIVE_FP
            status = daVinciFingerPrintRender();
#endif
            status = LGFreeAllOSDAreas();
#endif
        }
    }

    return status;
}

/*************************************************************
 * Function    : APIDavinci_SetOutputResolution
 *
 * Description : Set the Output resolution in which the output is expected.
 *
 * @param        resolution - the resolution in which the output has to be set.
 *
 * @return      OK/ERROR
 *
 *************************************************************/
STATUS APIDavinci_SetOutputResolution(ULONG resolution)
{
    STATUS status = OK;

    DBG((CVR_API, MOD_DV3, "APIDavinci_SetOutputResolution[0x%0X]", resolution));

    switch(resolution)
    {
        case DR_720X480I:
        case DR_720X480P:
            resolution = GRAPHICS_RESOLUTION_SD_NTSC;
            break;

        case DR_720X576I:
        case DR_720X576P:
            resolution = GRAPHICS_RESOLUTION_SD_PAL;
            break;

        case DR_1280X720P:
            resolution = GRAPHICS_RESOLUTION_HD_720p;
            break;

        case DR_1920X1080I:
        case DR_1920X1080P:
            resolution = GRAPHICS_RESOLUTION_HD_1080i;
            break;

        case DR_3840X2160P:
            resolution = GRAPHICS_RESOLUTION_HD_ULTRAP;
            break;

        case DR_640X480P:
            DBG((CVR_FRQ, MOD_DV3, "APIDavinci_SetOutputResolution:: DR_640X480P is not supported by graphics\n"));
            status = FEATURE_NOT_SUPPORTED;
            break;

        default:
            DBG((CVR_FRQ, MOD_DV3, "APIDavinci_SetOutputResolution:: Unknown Output Resolution\n"));
            status = ILLEGAL_PARAMETER;
            break;
    }

    if(status == OK)
        return daVinci3_SetOutputResolution(LGClientID, resolution);

    DBG((CVR_API, MOD_DV3, "APIDavinci_SetOutputResolution - status:0x%0X", status));
    return status;
}

/************************************************************************
*
* Function Name:     APIDavinci_GetCurrentOSDWidth
*
* Input Parameters:  None
*
* Output Parameters: Current input resolution width.
*
* Description:       This function returns the watching input resolution width.
*
*************************************************************************/

USHORT APIDavinci_GetCurrentOSDWidth()
{
    return daVinci3_GetCurrentOSDWidth();
}

/************************************************************************
*
* Function Name:     APIDavinci_GetCurrentOSDHeight
*
* Input Parameters:  None
*
* Output Parameters: Current input resolution Height.
*
* Description:       This function returns the watching input resolution height.
*
*************************************************************************/

USHORT APIDavinci_GetCurrentOSDHeight()
{
    return daVinci3_GetCurrentOSDHeight();
}

/************************************************************************
*
* Function Name:     APIDavinci_GetOSDFormat
*
* Input Parameters:  Pointer to get the OSD Format.
*
* Output Parameters:  Appropriate Error Code.
*
* Description:       This function returns the OSD Format.
*
*************************************************************************/

ULONG APIDavinci_GetOSDFormat( ULONG *osdformat)
{
    ULONG status;
     status = daVinci3_GetOSDFormat(LGClientID,(void *)osdformat);
	return status;
}

/************************************************************************
*
* Function Name:     APIDavinci_ConvertTrueColortoSystemColor
*
* Input Parameters:  Canvas: 	Pointer to the Canvas Properties.
				   argb :		The True color in ARGB8888 Format.
				   SysColor: 	Pointer to hold the System color
*
* Output Parameters:  Appropriate Error Code.
*
* Description:       It will convert the True color to the System color.
*
*************************************************************************/

STATUS APIDavinci_ConvertTrueColortoSystemColor(DavinciCanvas *canvas, ULONG argb, ULONG *SysColor  )
{
    STATUS status;
    status = ( USHORT )daVinci3_ConvertTrueColortoSystemColor(LGClientID,(void *)canvas,argb,( void *)SysColor);
    return status;
}


/************************************************************************
*
* Function Name:     APIDavinci_OnscreenLock
*
* Input Parameters:  Time to wait for the Lock in Ticks.
*
* Output Parameters:  Appropriate Error Code.
*
* Description:       It locks the Onscrren Canvas and Canvas data will not be Visible until its not Unlocked.
*
*************************************************************************/

STATUS APIDavinci_OnscreenLock( USHORT timeout)
{
    STATUS status;
    status = ( USHORT ) daVinci3_OnscreenLock(LGClientID,timeout);
	return status;
}

/************************************************************************
*
* Function Name:     APIDavinci_OnscreenUnlock
*
* Input Parameters:  None.
*
* Output Parameters:  Appropriate Error Code.
*
* Description:       It will Unlock the Onscreen Canvas.
*
*************************************************************************/

STATUS APIDavinci_OnscreenUnlock( void)
{
    STATUS status;
    status = ( USHORT )daVinci3_OnscreenUnlock(LGClientID);
	return status;
}

/************************************************************************
*
* Function Name     : APIDavinci_GetStillPlaneStatus
*
* Output Parameters :  Gets the currrent still plane status
*
* Description       :  This API gets the currrent still plane status
*
*************************************************************************/

STATUS APIDavinci_GetStillPlaneStatus(BOOLEAN *still_plane_status)
{
    STATUS rc = OK;

    rc = daVinci3_GetStillPlaneEnableStatus(LGClientID, (BOOLEAN *)still_plane_status);

    return rc;
}

/************************************************************************
*
* Function Name     : APIDavinci_ShadeRect
*
* Description       : This API shades the rectangular area with the
                      given solid color
*
*************************************************************************/


STATUS APIDavinci_ShadeRect(DavinciCanvas *canvas, LONG x, LONG y,
                           LONG width, LONG height)
{
    STATUS status = ERR_DAVINCI_BADPARAM;
    if(canvas != NULL)
    {
        status = daVinci3_ShadeRect(LGClientID, canvas, x, y, width, height);
    }
    return status;
}

/************************************************************************
*
* Function Name: APIDavinci_LinkFont
*
* @param: CORE_FONT: Pointer to the Core Font structure.
*
* @return: OK/ERR_DAVINCI_BADPARAM.
*
* Description: It will link the core font to obtain the
*              reference of the font via the Create Font.
*              Currently this API is trigger by the application manager.
*
*************************************************************************/
STATUS APIDavinci_LinkFont(CORE_FONT *font)
{
    STATUS rc = ERR_DAVINCI_BADPARAM;

    DBG((CVR_API, MOD_DV3, "APIDavinci_LinkFont"));

    if(NULL == font)
    {
        DBG((CVR_ERR, MOD_DV3, "APIDavinci_LinkFont - NULL Core Font"));
        rc = ERR_DAVINCI_BADPARAM;
    }
    else
    {
        rc = LGLinkFont(font);
    }

    DBG((CVR_API, MOD_DV3, "APIDavinci_LinkFont - status:0x%0X", rc));
    return rc;
}

/************************************************************************
*
* Function Name:     APIDavinci_UnLinkFont
*
* Input Parameters:  CORE_FONT: Pointer to the Core Font structure.
*
* Output Parameters:  Appropriate Error Code.
*
* Description: It will unlink the core font, so the create font will not get this CORE FONT reference
*              Currently this API is trigger by the application manager.
*
*************************************************************************/
STATUS APIDavinci_UnLinkFont(CORE_FONT *font)
{
    STATUS rc = ERR_DAVINCI_BADPARAM;

    DBG((CVR_API, MOD_DV3, "APIDavinci_UnLinkFont"));

    if(NULL == font)
    {
        DBG((CVR_ERR, MOD_DV3, "APIDavinci_UnLinkFont - NULL Core Font"));
        rc = ERR_DAVINCI_BADPARAM;
    }
    else
    {
        rc = LGUnLinkFont(font);
    }

    DBG((CVR_API, MOD_DV3, "APIDavinci_UnLinkFont - status:0x%0X", rc));
    return rc;
}

/* API to register the font */
STATUS APIDavinci_RegisterFont(UBYTE *name,CORE_FONT *font,UBYTE pt,UBYTE dynamic)
{
    STATUS rc = OK;
    DBG((CVR_API, MOD_DV3, "APIRegisterFont"));
        /* Register with Graphics */
    rc = LGRegisterFont(name, font, pt, dynamic, FONTSTYLE_PLAIN, NULL);

    DBG((CVR_API, MOD_DV3, "APIRegisterFont - status:0x%0X", rc));
	return rc;
}

STATUS APIDavinci_RegisterFontEx(UBYTE *name,CORE_FONT *font,UBYTE pt,UBYTE dynamic,ULONG fontStyle,UBYTE *fontFamily)
{
    STATUS rc = OK;
    DBG((CVR_API, MOD_DV3, "APIDavinci_RegisterFontEx"));

        /* Register with Graphics */
    rc = LGRegisterFont(name, font, pt, dynamic, fontStyle, fontFamily);

    DBG((CVR_API, MOD_DV3, "APIDavinci_RegisterFontEx - status:0x%0X", rc));
	return rc;
}
/* API to Unregister all dynamic fonts */
STATUS APIDavinci_UnregisterAllDynamicFonts()
{
    STATUS rc = OK;
    DBG((CVR_API, MOD_DV3, "APIUnregisterFont"));
   /* Un register all dynamic fonts with graphics*/
    rc = LGUnregisterAllDynamicFonts();

    DBG((CVR_API, MOD_DV3, "APIUnregisterFont - status:0x%0X", rc));
	return rc;

}

/************************************************************************************************************************************
 *                                                                                                                                  *
 *                                                                                                                                  *
 *  Function Name : APIDavinci_UnregisterFont                                                                                    *
 *                                                                                                                                  *
 *  Description   : API to unregister static/dynamic font                                              *
 *  Parameters   :                                                                                                                 *
 *                  1> The data for unregistering the font will be provided by CORE_FONT structure.                                                            *
 *  Returns        : Returns appropriate Davinci Error Code                                                                          *
 *                                                                                                                                  *
 *
 *                                                                                                                                  *
 ************************************************************************************************************************************/
STATUS APIDavinci_UnregisterFont( CORE_FONT *coreFont)
{
	STATUS rc = ERR_DAVINCI_BADPARAM;
	DBG((CVR_API, MOD_DV3, "APIUnregisterFont"));
	/*Validating the input data*/
	if( (coreFont != NULL) && ( coreFont->font_ptr.generic_font != (void *)NULL ) )
	{
   		/* Un register single dynamic font with graphics*/
    		rc = LGUnregisterFont( coreFont);
	}

    	DBG((CVR_API, MOD_DV3, "APIUnregisterFont - status:0x%0X", rc));
	return rc;
}

/************************************************************************************************************************************
 *                                                                                                                                  *
 *                                                                                                                                  *
 *  Function Name : APIDavinci_GetSurfaceMemory                                                                                     *
 *                                                                                                                                  *
 *  Description   : API to get the surface memory pointer for the input canvas passed                                               *
 *  Parameters    :                                                                                                                 *
 *                  1> in   the canvas whose memory poiter is requested                                                             *
 *                  2> out  the memory associated with the input canvas                                                             *
 *  Returns       : Returns appropriate Davinci Error Code                                                                          *
 *                                                                                                                                  *
 *  Disclaimer:If application is using this API to get the surface memory. Internally this API locks the memory and give the        *
 *  associated pointer to application. If the canvas is onscreen, it is the responsibility of application to release memory  by     *
 *  calling APIDavinci_ReleaseSurfaceMemory  and update the onscreen content to primary  by calling APIDavinci_UpdateSurface        *
 *  as refresh task is blocked due to locking of onscreen canvas.                                                                   *
 *                                                                                                                                  *
 ************************************************************************************************************************************/

STATUS APIDavinci_GetSurfaceMemory(DavinciCanvas *pCanvas, UBYTE **pSurfaceMem)
{
    STATUS status = ERR_DAVINCI_BADPARAM;
    if(pCanvas != NULL)
    {
        status = daVinci3_GetSurfaceMemory(LGClientID, (hDavinciCanvas)pCanvas, pSurfaceMem);
    }
    return status;
}

/************************************************************************************************************************************
 *                                                                                                                                  *
 *  Function Name : APIDavinci_ReleaseSurfaceMemory                                                                                 *
 *                                                                                                                                  *
 *  Description   : API to unlock the canvas  that was locked by APIDavinci_GetSurfaceMemory                                        *
 *  Parameters    :                                                                                                                 *
 *                  1> in   the surface whose pixel format needs to be changed                                                      *
 *                  2> in   the  pixel format to be set                                                                             *
 *  Returns       : Returns appropriate Davinci Error Code                                                                          *
 *                                                                                                                                  *
 ************************************************************************************************************************************/

STATUS APIDavinci_ReleaseSurfaceMemory(DavinciCanvas *pCanvas)
{
    STATUS status = ERR_DAVINCI_BADPARAM;
    if(pCanvas != NULL)
    {
        status = daVinci3_ReleaseSurfaceMemory(LGClientID, (hDavinciCanvas)pCanvas);
    }
    return status;
}

/************************************************************************************************************************************
 *                                                                                                                                  *
 *  Function Name : APIDavinci_UpdateSurface                                                                                        *
 *                                                                                                                                  *
 *  Description   : API to flush the contents of the canvas to the display device.                                                  *
 *                  The updation is applicable only for OnScreen surface.                                                           *
 *  Parameters    :                                                                                                                 *
 *                  1> in   the onscreen or offscreen canvas                                                                        *
 *                  2> in   x,y,w,h the area parameter to be updated                                                                *
 *  Returns       : Returns appropriate Davinci Error Code                                                                          *
 *                                                                                                                                  *
 ************************************************************************************************************************************/

STATUS APIDavinci_UpdateSurface(DavinciCanvas *pCanvas, LONG x, LONG y, LONG w, LONG h)
{
    STATUS status = ERR_DAVINCI_BADPARAM;
    if(pCanvas != NULL)
    {
        status = daVinci3_UpdateSurface(LGClientID, (hDavinciCanvas *)pCanvas, x, y, w, h);
    }
    return status;
}


/************************************************************************************************************************************
 *                                                                                                                                  *
 *  Function Name : APIDavinci_SetPixelFormat                                                                                       *
 *                                                                                                                                  *
 *  Description   : This function is to support pixel format on CDI platform with latest drivers.                                   *
 *                  The supported pixel formats are                                                                                 *
 *                  PIXEL_FORMAT_ARGB_8888_PACKED_PREMULT   (0x00004000U)                                                           *
 *                  PIXEL_FORMAT_ARGB_8888_PACKED           (0x00000002U)                                                           *
 *                  The  above defines are present in Graphics.h in cdi/include.                                                    *
 *                                                                                                                                  *
 *  Parameters    :                                                                                                                 *
 *                  1> in   the surface whose pixel format needs to be changed                                                      *
 *                  2> in   the  pixel format to be set                                                                             *
 *  Returns       : Returns appropriate Davinci Error Code                                                                          *
 *                                                                                                                                  *
 ************************************************************************************************************************************/

STATUS APIDavinci_SetPixelFormat(UBYTE *driverType, ULONG  pixelFormat )
{
     return daVinci3_SetPixelFormat(LGClientID,driverType,  pixelFormat );

}
/*******************************************************************************
 *                                                                                                                                       *
 *  Function Name : APIDavinci_CopyPixels                                                                            *
 *                                                                                                                                       *
 *  Description   : This function is to provide a generic  copy between Bitmap and Canvases       *
 *                                                                                                                                       *
 *                                                                                                                                       *
 *  Parameters    : 1> in   the Source Structure to Read                                                          *
 *                  2> in   the Destination Structure to write                                                           *
 *                  The structure is defined as                                                                               *
 *                                                                                                                                       *
 *                   typedef struct davinci_blit_param                                                                    *
 *                   {                                                                                                                  *
 *                       SHORT                       x;      Note-x,y,width,height represents the area to be *
 *                                                                 used for update                                               *
 *                       SHORT                       y;                                                                            *
 *                       USHORT                      width;                                                                     *
 *                       USHORT                      height;                                                                    *
 *                       DavinciBufferType           buffer_type;                                                         *
 *                       DavinciMemoryBuffer         memory_buffer;                                                 *
 *                   }DavinciBlitParam;                                                                                         *
 *  Assumption    : The Copy Area width and height should be within srcbounds. The copy area  *
 *                         is same for both source and destination                                                     *
 *  Returns       : Returns appropriate Davinci Error Code                                                        *
 *                                                                                                                                       *
 ******************************************************************************/
STATUS APIDavinci_CopyPixels(DavinciBlitParam *src, DavinciBlitParam *dst)
{
    return daVinci3_CopyPixels( LGClientID, src, dst);
}

/************************************************************************************************************************************
 *                                                                                                                                  *
 *  Function Name : APIDavinci_GetFreeMemory                                                                                        *
 *                                                                                                                                  *
 *  Description   : This API shall be used to get the available free memory.                                                        *
 *  Parameters    :                                                                                                                 *
 *                  @free_cmm(Output) -  Gives the available free memory                                                            *
  *  Returns       : Returns appropriate Davinci Error Code                                                                         *
 *                                                                                                                                  *
 ************************************************************************************************************************************/

STATUS APIDavinci_GetFreeMemory(ULONG * free_cmm)
{

	return daVinci3_GetFreeMemory(LGClientID,(uint32_t *)free_cmm);
}

/************************************************************************************************************************************
 *                                                                                                                                  *
 *  Function Name : APIDavinci_GetTotalMemory                                                                                       *
 *                                                                                                                                  *
 *  Description   : This API shall be used to get the total cmm memory.                                                             *
 *  Parameters    :                                                                                                                 *
 *                  @total_cmm(Output) -  Gives the total cmm memory                                                                *
  *  Returns       : Returns appropriate Davinci Error Code                                                                         *
 *                                                                                                                                  *
 ************************************************************************************************************************************/

STATUS APIDavinci_GetTotalMemory(ULONG * total_cmm)
{

	return daVinci3_GetTotalMemory(LGClientID, (uint32_t *)total_cmm);
}

/************************************************************************************************************************************
 *                                                                                                                                  *
 *  Function Name : APIDavinci_GetUnfragMemory                                                                                      *
 *                                                                                                                                  *
 *  Description   : This API shall be used to get the unfragment memory.                                                            *
 *  Parameters    :                                                                                                                 *
 *                  @unfrag_memory(Output) - Gives the unfragmented cmm memory                                                      *
  *  Returns       : Returns appropriate Davinci Error Code                                                                         *
 *                                                                                                                                  *
 ************************************************************************************************************************************/

STATUS APIDavinci_GetUnfragMemory(ULONG *unfrag_memory)
{

	return daVinci3_GetUnfragMemory(LGClientID, (uint32_t *)unfrag_memory);
}

/************************************************************************************************************************************
 *                                                                                                                                  *
 *  Function Name : APIDavinci_EnableOSDOutput                                                                                      *
 *                                                                                                                                  *
 *  Description   : This API shall be used to configure the OSD output behavior.                                                    *
 *  Parameters    :                                                                                                                 *
 *                  @osdOutput(Input) -  Possible Values are :                                                                      *
 *                                       CONFIGURE_OSD_OUTPUT_PORT_SD,                                                              *
 *                                       CONFIGURE_OSD_OUTPUT_PORT_HD                                                               *
 *                  @enable(Input)    -  Possible Values are :                                                                      *
 *                                       TRUE,                                                                                      *
 *                                       FALSE.                                                                                     *
 *  Returns       : Returns appropriate Davinci Error Code                                                                          *
 *                                                                                                                                  *
 ************************************************************************************************************************************/

STATUS APIDavinci_EnableOSDOutput (LONG osdOutput, UBYTE enable)
{
    STATUS rc = ERR_DAVINCI_BADPARAM;
    DBG((CVR_API, MOD_DV3, "APIDavinci_EnableOSDOutput"));

    rc = ( STATUS ) daVinci3_EnableOSDOutput ( LGClientID, osdOutput, enable );

    DBG((CVR_API, MOD_DV3, "APIDavinci_EnableOSDOutput - status:0x%0X", rc));
	return rc;
}

/************************************************************************************************************************************
 *                                                                                                                                  *
 *  Function Name : APIDavinci_IsOSDOutputEnabled                                                                                   *
 *                                                                                                                                  *
 *  Description   : This API shall be used to configure the OSD output behavior.                                                    *
 *  Parameters    :                                                                                                                 *
 *                  @osdOutput(Input) -  Possible Values are :                                                                      *
 *                                       CONFIGURE_OSD_OUTPUT_PORT_SD,                                                              *
 *                                       CONFIGURE_OSD_OUTPUT_PORT_HD                                                               *
 *                  @IsEnabled(Output) - Possible Values are :                                                                      *
 *                                       TRUE,                                                                                      *
 *                                       FALSE.                                                                                     *
 *  Returns       : Returns appropriate Davinci Error Code                                                                          *
 *                                                                                                                                  *
 ************************************************************************************************************************************/

STATUS APIDavinci_IsOSDOutputEnabled (LONG osdOutput, UBYTE * isEnabled)
{
    STATUS rc = ERR_DAVINCI_BADPARAM;
    DBG((CVR_API, MOD_DV3, "APIDavinci_IsOSDOutputEnabled"));

    rc = ( STATUS ) daVinci3_IsOSDOutputEnabled ( LGClientID, osdOutput, (int8_t *)isEnabled );

    DBG((CVR_API, MOD_DV3, "APIDavinci_IsOSDOutputEnabled - status:0x%0X", rc));
	return rc;
}

/************************************************************************************************************************************
 *  Function Name : APIDavinci_GetImageInfo                                                                                        *
 *  Description   : This API is used to get the image info from given image data                                                    *
 *  Parameters    :                                                                                                                 *
 *                  @imageData(Input)                                                                                               *
 *                                                                                                                                  *
 *                  @imageDataLen(Input) - Length of image data                                                                     *
 *                                                                                                                                  *
 *                  @imageInfo(output) - Contains image information(imagetype, width, height...)
 *
 *  Returns       : Returns appropriate Davinci Error Code                                                                          *
 ************************************************************************************************************************************/
STATUS APIDavinci_GetImageInfo(UBYTE *imageData, LONG imageDataLen, DavinciImageInfo *imageInfo)
{
    STATUS  rc = ERR_DAVINCI_BADPARAM;
    if ( (imageData != NULL) && (imageInfo != NULL) )
    {
        rc = daVinci3_GetImageInfo(LGClientID, imageData, imageDataLen, imageInfo);
    }
    return rc;
}

STATUS APIDavinci_CreatePlane(DavinciPlaneParams *planeParams, void **planeID)
{
    STATUS rc = ERR_DAVINCI_BADPARAM;
    if (planeParams != NULL ||planeID != NULL)
    {
        rc = daVinci3_CreatePlane(LGClientID, planeParams, planeID);
    }
    return rc;
}

STATUS APIDavinci_DestroyPlane(void *planeID)
{
    STATUS  rc = ERR_DAVINCI_BADPARAM;
    if (planeID != NULL)
    {
        rc = daVinci3_DestroyPlane(LGClientID, planeID);
    }
    return rc;
}

STATUS APIDavinci_SetVisibility(void *planeID, BOOLEAN visibility)
{
    STATUS  rc = ERR_DAVINCI_BADPARAM;
    if (planeID != NULL)
    {
        rc = daVinci3_SetVisibility(LGClientID, planeID, visibility);
    }
    return rc;
}

STATUS APIDavinci_SetZOrder(void *planeID, LONG zOrder)
{
    STATUS  rc = ERR_DAVINCI_BADPARAM;
    if (planeID != NULL)
    {
        rc = daVinci3_SetZOrder(LGClientID, planeID, zOrder);
    }
    return rc;
}

STATUS APIDavinci_SetGlobalAlpha(void *planeID, UBYTE globalAlpha)
{
    STATUS  rc = ERR_DAVINCI_BADPARAM;
    if (planeID != NULL)
    {
        rc = daVinci3_SetGlobalAlpha(LGClientID, planeID, globalAlpha);
    }
    return rc;
}

STATUS APIDavinci_SetPosition(void *planeID, SHORT x, SHORT y)
{
    STATUS  rc = ERR_DAVINCI_BADPARAM;
    if (planeID != NULL)
    {
        rc = daVinci3_SetPosition(LGClientID, planeID, x, y);
    }
    return rc;
}

STATUS APIDavinci_BringToFront(void *planeID, LONG *newZOrder)
{
    STATUS  rc = ERR_DAVINCI_BADPARAM;
    if (planeID != NULL && newZOrder != NULL)
    {
        rc = daVinci3_BringToFront(LGClientID, planeID, (int32_t *)newZOrder);
    }
    return rc;
}

STATUS APIDavinci_SendToBack(void *planeID, LONG *newZOrder)
{
    STATUS  rc = ERR_DAVINCI_BADPARAM;
    if (planeID != NULL && newZOrder != NULL)
    {
        rc = daVinci3_SendToBack(LGClientID, planeID, (int32_t *)newZOrder);
    }
    return rc;
}

STATUS APIDavinci_SetPlaneColor(void *planeID, ULONG color)
{
    STATUS  rc = ERR_DAVINCI_BADPARAM;
    if (planeID != NULL)
    {
        rc = daVinci3_SetPlaneColor(LGClientID, planeID, color);
    }
    return rc;
}
STATUS APIDavinci_MakePlaneFreezable(void *planeID,  BOOLEAN enable)
{
    STATUS  rc = ERR_DAVINCI_BADPARAM;
    if (planeID != NULL)
    {
        rc = daVinci3_MakePlaneFreezable(LGClientID, planeID, enable);
    }
    return rc;
}
STATUS APIDavinci_FreezePlane(void *planeID)
{
    STATUS  rc = ERR_DAVINCI_BADPARAM;
    if (planeID != NULL)
    {
        rc = daVinci3_FreezePlane(LGClientID, planeID);
    }
    return rc;
}
STATUS APIDavinci_UnFreezePlane(void *planeID)
{
    STATUS  rc = ERR_DAVINCI_BADPARAM;
    if (planeID != NULL)
    {
        rc = daVinci3_UnFreezePlane(LGClientID, planeID);
    }
    return rc;
}
STATUS APIDavinci_GetPlaneParameters(void *planeID, DavinciPlaneParams *outPlaneParams)
{
    STATUS  rc = ERR_DAVINCI_BADPARAM;
    rc = daVinci3_GetPlaneParameters(LGClientID, planeID, outPlaneParams);
    return rc;
}

STATUS APIDavinci_GetOnScreenPlaneID(void **planeID)
{
    STATUS  rc = ERR_DAVINCI_BADPARAM;
    rc = daVinci3_GetPlaneIDFromSurfacePlaneName(LGClientID, (uint8_t *)"VISIBLE_SCREEN", planeID);
    return rc;
}

STATUS APIDavinci_CreateCachedCanvasFromImageData( UBYTE *driverName, UBYTE *imageData, LONG imageDataLen, ULONG cachePartitionID, ULONG cacheID, ULONG cachePriority, DavinciCanvas **returnResult )
{
    STATUS rc = ERR_DAVINCI_BADPARAM;
    DBG((CVR_API, MOD_CHE, "%s Enter", __FUNCTION__));
    if ( ( driverName == NULL ) || ( imageData == NULL ) ||( returnResult == NULL ))
    {
        DBG((CVR_ERR, MOD_CHE, "%s driverName or imageData or returnResult is NULL", __FUNCTION__));
        return ERR_DAVINCI_BADPARAM;
    }

    if((cachePriority > 0) && (cachePartitionID >= GRAPHICS_MAX_CACHE_PARTITIONS))
    {
        DBG((CVR_ERR, MOD_CHE, "%s cachePartitionID[%d] crossess the limit ",__FUNCTION__,cachePartitionID));
        return ERR_DAVINCI_BADPARAM;
    }
    if ((cachePriority > 0) && (DavinciCanvasCache_getTotalSize(cachePartitionID) > 0 ))
    {
        DavinciCacheImageData cacheImageData = {0};
		cacheImageData.driverName = driverName;
		cacheImageData.imageData = imageData;
		cacheImageData.imageDataLen = imageDataLen;
		cacheImageData.cachePartitionID = cachePartitionID;
		cacheImageData.cacheID = cacheID;
		cacheImageData.cachePriority = cachePriority;
		cacheImageData.returnResult = returnResult;
		cacheImageData.imageType = DAVINCI_CACHE_IMAGE_TYPE_ID;
		DBG((CVR_API, MOD_CHE, "cacheImageData.driverName = %s\n",cacheImageData.driverName));
		DBG((CVR_API, MOD_CHE, "cacheImageData.imageData = %d \n",cacheImageData.imageData));
		DBG((CVR_API, MOD_CHE, "cacheImageData.imageDataLen = %d\n",cacheImageData.imageDataLen));
		DBG((CVR_API, MOD_CHE, "cacheImageData.cachePartitionID = %d\n",cacheImageData.cachePartitionID));
		DBG((CVR_API, MOD_CHE, "cacheImageData.cacheID = %d\n",cacheImageData.cacheID));
		DBG((CVR_API, MOD_CHE, "cacheImageData.cachePriority = %d\n",cacheImageData.cachePriority));
		DBG((CVR_API, MOD_CHE, "cacheImageData.imageType = %d\n",cacheImageData.imageType));
		DBG((CVR_ERR, MOD_CHE, "%s Decoding and caching the image", __FUNCTION__));
        rc = daVinci3_CreateCachedCanvasFromImageData(LGClientID, &cacheImageData);
    }
    else
    {
        DBG((CVR_ERR, MOD_CHE, "%s Decoding and not caching the image", __FUNCTION__));
        rc = daVinci3_CreateCanvasFromImageData(LGClientID, (char *)driverName, imageData, imageDataLen, (hDavinciCanvas *)returnResult);
    }
	DBG((CVR_API, MOD_CHE, "%s Exit rc = %d",__FUNCTION__, rc));
    return rc;
}
/*APIDavinci_CreateCachedCanvasFromImageDataWithPaletteInfo:
 * Takes an extra parameter 'palleteSource' which specifies the palette to use while decoding- System palette or image palette.
 */
STATUS APIDavinci_CreateCachedCanvasFromImageDataWithPaletteInfo( UBYTE *driverName, UBYTE *imageData, LONG imageDataLen, ULONG cachePartitionID, ULONG cacheID, ULONG cachePriority, UBYTE palleteSource, DavinciCanvas **returnResult )
{
    STATUS rc = ERROR;
    DBG((CVR_API, MOD_DV3, " ENTRY APIDavinci_CreateCachedCanvasFromImageDataWithPaletteInfo"));
    if ( ( driverName == NULL ) || ( imageData == NULL ) ||( returnResult == NULL ) )
    {
         DBG((CVR_ERR, MOD_DV3, " Bad Parameter for APIDavinci_CreateCachedCanvasFromImageDataWithPaletteInfo"));
         return ERR_DAVINCI_BADPARAM;
    }
    if((cachePriority > 0) && (cachePartitionID >= GRAPHICS_MAX_CACHE_PARTITIONS))
    {
        DBG((CVR_ERR, MOD_DV3, "%s cachePartitionID[%d] crossess the limit ",__FUNCTION__, cachePartitionID));
        return ERR_DAVINCI_BADPARAM;
    }
    if ((cachePriority > 0) && (DavinciCanvasCache_getTotalSize(cachePartitionID) > 0 ))
    {
        rc = daVinci3_CreateCachedCanvasFromImageDataWithPaletteInfo(LGClientID, (char *)driverName, imageData, imageDataLen, cachePartitionID, cacheID, cachePriority, palleteSource, (hDavinciCanvas *)returnResult);
        DBG((CVR_FRQ, MOD_DV3, "After daVinci3_CreateCachedCanvasFromImageDataWithPaletteInfo:: status=%d",rc));
    }
    else
    {
        rc = daVinci3_CreateCanvasFromImageDataWithPaletteInfo(LGClientID, (char *)driverName, imageData, imageDataLen, palleteSource, (hDavinciCanvas *)returnResult);
        DBG((CVR_FRQ, MOD_DV3, "After daVinci3_CreateCanvasFromImageDataWithPaletteInfo:: status=%d",rc));
    }
    DBG((CVR_API, MOD_DV3, " EXIT APIDavinci_CreateCachedCanvasFromImageDataWithPaletteInfo"));
    return rc;
}



STATUS APIDavinci_CreateCachedCanvasFromImageDataEx(DavinciCacheImageData *cacheImageData)
{
    STATUS rc = ERROR;

    DBG((CVR_API, MOD_CHE, "%s Enter",__FUNCTION__));
    if ( ( cacheImageData->driverName == NULL ) || ( cacheImageData->imageData == NULL ) ||( cacheImageData->returnResult == NULL ))
    {
        DBG((CVR_ERR, MOD_CHE, "APIDavinci_CreateCachedCanvasFromImageDataEx driverName or imageData or returnResult is NULL"));
        return ERR_DAVINCI_BADPARAM;
    }

	if (cacheImageData->imageType >= DAVINCI_CACHE_IMAGE_TYPE_MAX)
	{
	    DBG((CVR_ERR, MOD_CHE, " Wrong imageType = %d ", cacheImageData->imageType));
	    return ERR_DAVINCI_BADPARAM;
	}

    if((cacheImageData->cachePriority > 0) && (cacheImageData->cachePartitionID >= GRAPHICS_MAX_CACHE_PARTITIONS))
    {
        DBG((CVR_ERR, MOD_CHE, " Wrong cachePartitionID = %d ", cacheImageData->cachePartitionID));
        return ERR_DAVINCI_BADPARAM;
    }

    if ((cacheImageData->cachePriority > 0) && (DavinciCanvasCache_getTotalSize(cacheImageData->cachePartitionID) > 0))
    {
        DBG((CVR_FRQ, MOD_CHE, "Entering daVinci3_CreateCachedCanvasFromImageData"));
        rc = daVinci3_CreateCachedCanvasFromImageData(LGClientID, (hDavinciCacheImageData*)cacheImageData);
    }
    else
    {
        DBG((CVR_FRQ, MOD_CHE, "Entering daVinci3_CreateCanvasFromImageData"));
        rc = daVinci3_CreateCanvasFromImageData(LGClientID, (char *)cacheImageData->driverName, cacheImageData->imageData, cacheImageData->imageDataLen, (hDavinciCanvas)cacheImageData->returnResult);
    }
	DBG((CVR_API, MOD_CHE, "%s Exit rc = %x ",__FUNCTION__, rc));
    return rc;
}

STATUS APIDavinci_GetCachedCanvas(CachedCanvasIdentifier *attributes,
											DavinciCanvas **returnResult)
{
    STATUS rc = ERROR;
    DBG((CVR_API, MOD_CHE, "%s Enter", __FUNCTION__));
	if((attributes == NULL) || (returnResult == NULL))
	{
        DBG((CVR_ERR, MOD_CHE, "APIDavinci_GetCachedCanvas attributes or returnResult is NULL"));
        return ERR_DAVINCI_BADPARAM;
	}
	rc = daVinci3_GetCachedCanvas(LGClientID, (hCachedCanvasIdentifier)attributes, (hDavinciCanvas*)returnResult);
	DBG((CVR_API, MOD_CHE, "%s Exit rc = %x ",__FUNCTION__, rc));
    return rc;
}

STATUS APIDavinci_PurgeCanavsCache(ULONG cacheID[], ULONG listSize)
{
    DavinciCacheImageList cacheImageList ={0};
	STATUS  rc = ERR_DAVINCI_BADPARAM;
    DBG((CVR_API, MOD_CHE, "%s Enter", __FUNCTION__));
	if ((cacheID == NULL) && (listSize != 0))
	{
	    DBG((CVR_ERR, MOD_CHE, "%s cacheID == NULL listSize != 0",__FUNCTION__));
	    return ERR_DAVINCI_BADPARAM;
	}
	if ((cacheID != NULL) && (listSize == 0))
	{
	    DBG((CVR_ERR, MOD_CHE, "%s cacheID != NULL listSize == 0 ",__FUNCTION__));
	    return ERR_DAVINCI_BADPARAM;
	}
	if ((cacheID == NULL) && (listSize == 0))
	{
	    cacheImageList.listType = DAVINCI_CACHE_IMAGE_LIST_PARTITION_ID;
	}
	else
	{
	    cacheImageList.listType = DAVINCI_CACHE_IMAGE_LIST_ID;
	}
	cacheImageList.imageList = cacheID;
	cacheImageList.imageListSize = listSize;
	cacheImageList.partitionId = 0 ;
	DBG((CVR_API, MOD_CHE, "cacheImageList.listType = %d\n",cacheImageList.listType));
	DBG((CVR_API, MOD_CHE, "cacheImageList.imageList = %d\n",cacheImageList.imageList));
	DBG((CVR_API, MOD_CHE, "cacheImageList.imageListSize = %d\n",cacheImageList.imageListSize));
	DBG((CVR_API, MOD_CHE, "cacheImageList.partitionId = %d\n",cacheImageList.partitionId));
	rc = (STATUS)daVinci3_PurgeCanvasCache(LGClientID, (hDavinciCacheImageList)&cacheImageList);
	DBG((CVR_API, MOD_CHE, "%s Exit rc = %d\n",__FUNCTION__, rc));
    return rc ;

}

STATUS APIDavinci_PurgeCanavsCacheEx(DavinciCacheImageList *cacheImageList)
{
    STATUS rc = ERROR;
    DBG((CVR_API, MOD_CHE, "%s Enter",__FUNCTION__));

	if ( cacheImageList == NULL)
	{
	   DBG((CVR_ERR, MOD_CHE, " cacheImageList NULL \n"));
	}
	if(cacheImageList->imageListSize == 0)
	{
	    DBG((CVR_ERR, MOD_CHE, "Wrong imageListSize = %d",cacheImageList->imageListSize));
	    return ERR_DAVINCI_BADPARAM;
	}
	if(cacheImageList->listType >= DAVINCI_CACHE_IMAGE_LIST_MAX)
	{
	    DBG((CVR_ERR, MOD_CHE, "Wrong listType = %d",cacheImageList->listType));
	    return ERR_DAVINCI_BADPARAM;
	}
	rc = (STATUS)daVinci3_PurgeCanvasCache(LGClientID, (hDavinciCacheImageList*)cacheImageList);
	DBG((CVR_API, MOD_CHE, "APIDavinci_PurgeCanavsCacheEx Exit",rc));
    return rc;
}

/**
 * Decode the provided image asynchronously on to the dynamic canvas.
 *
 * @param   imageRequestData Pointer containing the request data.
 * @param   requestID        unique requestID
 *
 * @return  A status code.
 *
 * @status  Implemented.
 */
STATUS APIDavinci_AsyncImageDecodeOnCanvas(
                                        AsyncImageRequestData* imageRequestData,
                                        ULONG *requestID)
{
    STATUS  rc = ERR_DAVINCI_BADPARAM;
    if((imageRequestData != NULL) && (requestID != NULL))
    {
        rc = daVinci3_AsyncImageDecodeOnCanvas(LGClientID,
                                (hDavinciAsyncImageDecodeData)imageRequestData,
                                (uint32_t *)requestID);
    }
    return rc;
}

/**
 * Cancel the decode operation.
 *
 * @param   requestId unique identifier for the async imade decode request.
 *
 * @return  A status code.
 *
 * @status  Implemented.
 */
STATUS APIDavinci_AsyncImageDecodeCancel(ULONG requestId)
{
    return (STATUS)daVinci3_AsyncImageDecodeCancel(LGClientID, requestId);
}

STATUS APIDavinci_SetTextAttributes(DavinciCanvas *canvas, TextAttributesArgs *textAttributes)
{
    return (STATUS)daVinci3_SetTextAttributes(LGClientID, canvas, textAttributes);
}

STATUS APIDavinci_GetTextAttributes(DavinciCanvas *canvas, TextAttributesArgs *textAttributes)
{
    return (STATUS)daVinci3_GetTextAttributes(LGClientID, canvas, textAttributes);
}
/******************************************************************************************
 *  Function Name : APIDavinci_BeginBatchBlit                                             *
 *  Description   : This API is used to begin the batch blit                              *
 *  Parameters    : None                                                                  *
 *  Returns       : Returns appropriate Davinci Error Code                                *
 ******************************************************************************************/

STATUS APIDavinci_BeginBatchBlit(void)
{
    STATUS  rc = ERR_DAVINCI_BADPARAM;

    DBG((CVR_API, MOD_DV3, "APIDavinci_BeginBatchBlit"));

    rc = daVinci3_BeginBatchBlit(LGClientID);

    DBG((CVR_API, MOD_DV3, "APIDavinci_BeginBatchBlit - status:0x%0X", rc));
    return rc;
}

/********************************************************************************************
 *  Function Name : APIDavinci_EndBatchBlit                                                 *
 *  Description   : This API is used to end the batch blitand render the list               *
 *  Parameters    : None                                                                    *
 *  Returns       : Returns appropriate Davinci Error Code                                  *
 ********************************************************************************************/

STATUS APIDavinci_EndBatchBlit(void)
{
    STATUS  rc = ERR_DAVINCI_BADPARAM;

    DBG((CVR_API, MOD_DV3, "APIDavinci_EndBatchBlit"));
    rc = daVinci3_EndBatchBlit(LGClientID);

    DBG((CVR_API, MOD_DV3, "APIDavinci_EndBatchBlit - status:0x%0X", rc));
    return rc;
}

STATUS APIDavinci_GetFontStringWidth( DavinciFont *font, UBYTE *string, USHORT *stringWidth)
{
    STATUS rc = ERR_DAVINCI_BADPARAM;
    uint16_t *string16 = NULL, *tempString16 = NULL;
    uint32_t engineType = 0;
    int32_t charWidth = 0;
    int count = 0, stringLenght = 0;

    if ((font!=NULL) && (string != NULL) && (stringWidth != NULL))
    {
        stringLenght = strlen((char *)string);
        string16 = daVinciHEAP_allocate((stringLenght * sizeof(uint16_t) + 2),DAVINCI_HEAP_USER_LEGACY);
        if(string16 == NULL)
        {
            return ERR_DAVINCI_FAILED;
        }

        for(count = 0; count < stringLenght; count++)
        {
            string16[count] = string[count];
        }
        string16[count] = '\0';
        tempString16 = string16;
        if(stringWidth != NULL)
        rc = daVinci3_GetFontEngineType(LGClientID, (hDavinciFont)font, &engineType);
        if ((rc == ERR_DAVINCI_OK) && (engineType == TYPE_SINOTYPE_FONT))
        {
            while (tempString16[0] != 0)
            {
                if (isRangeSupported(tempString16[0]))
                {
                    stringWidth[0] += (USHORT)font->fontFormatProperties.pointSize;
                }
                else
                {
                    daVinci3_FontCharWidth(LGClientID, font, tempString16[0], &charWidth);
                    stringWidth[0] += charWidth;
                }
                tempString16++;
            }
            rc = ERR_DAVINCI_OK;
        }
        else
        {
            int32_t result;
            rc = daVinci3_FontStringWidth(LGClientID, font,string16, &result);
            *stringWidth = result;
        }
        daVinciHEAP_free((void *)string16);
        string16 = NULL;
    }
    return rc;
}

STATUS APIDavinci_ApplyFontStyle( DavinciFont *font, FontFormatProperties *fontFormatProperties)
{
    STATUS rc = ERR_DAVINCI_BADPARAM;
    if ( font != NULL )
    {
        rc = daVinci3_ApplyFontStyle(LGClientID, font, fontFormatProperties);
    }
    return rc;
}


STATUS APIDavinci_InvalidateOSD(void)
{
    STATUS  rc = ERR_DAVINCI_BADPARAM;

    DBG((CVR_API, MOD_DV3, "APIDavinci_InvalidateOSD - Enter"));

    rc = daVinci3_InvalidateOSD(LGClientID);

    DBG((CVR_API, MOD_DV3, "APIDavinci_InvalidateOSD - Exit"));
    return rc;
}
#ifdef ENABLE_GRAPHICS_PROFILING
void APIDavinci_EnableGraphicsProfiling(void)
{
    DBG((CVR_API, MOD_DV3, "APIDavinci_EnableGraphicsProfiling - Enter"));
    daVinci3_EnableGraphicsProfiling();
    DBG((CVR_API, MOD_DV3, "APIDavinci_EnableGraphicsProfiling - Exit"));
}

void APIDavinci_DisableGraphicsProfiling(void)
{
    DBG((CVR_API, MOD_DV3, "APIDavinci_DisableGraphicsProfiling - Enter"));
    daVinci3_DisableGraphicsProfiling();
    DBG((CVR_API, MOD_DV3, "APIDavinci_DisableGraphicsProfiling - Exit"));
}

void APIDavinci_PrintGraphicsProfilingData(void)
{
    DBG((CVR_API, MOD_DV3, "APIDavinci_PrintGraphicsProfilingData - Enter"));
    daVinci3_PrintGraphicsProfilingData();
    DBG((CVR_API, MOD_DV3, "APIDavinci_PrintGraphicsProfilingData - Exit"));
}

void APIDavinci_ClearGraphicsProfilingData(void)
{
    DBG((CVR_API, MOD_DV3, "APIDavinci_ClearGraphicsProfilingData - Enter"));
    daVinci3_ClearGraphicsProfilingData();
    DBG((CVR_API, MOD_DV3, "APIDavinci_ClearGraphicsProfilingData - Exit"));
}
#endif

BOOLEAN APIDavinci_IsProfilingSupported(void)
{
    DBG((CVR_API, MOD_DV3, "APIDavinci_IsProfilingSupported - Enter"));
    #ifdef ENABLE_GRAPHICS_PROFILING
       DBG((CVR_API, MOD_DV3, "APIDavinci_IsProfilingSupported - Graphics profiling supported"));
       return TRUE;
    #else
       DBG((CVR_API, MOD_DV3, "APIDavinci_IsProfilingSupported - Graphics profiling not supported"));
       return FALSE;
    #endif
}

STATUS APIDavinci_CopyToStillplane(DavinciCanvas *canvas, LONG sX, LONG sY, LONG sW, LONG sH,
    LONG dX, LONG dY, LONG dW, LONG dH, LONG globalAlpha, LONG blitMode)
{
    return (STATUS)daVinci3_BlitOnStillplane(LGClientID, canvas, sX, sY, sW, sH, dX, dY, dW, dH, globalAlpha);
}

STATUS APIDavinci_SetStillPlaneZOrder(STILLPLANE_ZORDER zOrder)
{
    return (STATUS)daVinci3_SetStillPlaneZOrder(LGClientID, zOrder);
}

/*******************************************************************************
 *  Function Name : APIDavinci_GetGraphicsMemory                                                               *
 *                                                                                                                                       *
 *  Description      : This API shall be used to get the start address of the  netfront partition from*
 *                           contig mem.                                                                                           *
 *  Parameters    :                                                                                                                *
 *                       @memClientID(Input)     -This enum value will indicate the specific client.       *
 *                       @pGraphicsMem(Output) -Pointer containing the start address of the netfront  *
 *                                 partition from contig mem.In case if  allocation fails or if the size is not *
 *                                 defined by the  project it will be returned as NULL and the STATUS will  *
 *                                 be not ok.                                                                                        *
 *                                                                                                                                       *
 *  Returns       : Returns appropriate Davinci Error Code                                                        *
 *                                                                                                                                       *
 ******************************************************************************/

STATUS APIDavinci_GetGraphicsMemory(DavinciGraphicsMemoryClient memClientID,
                                    DavinciGraphicsMemory* pGraphicsMem)
{
    STATUS  rc = ERR_DAVINCI_FAILED;

    DBG((CVR_API, MOD_DV3, " ENTRY APIDavinci_GetGraphicsMemory"));

    if(NULL == pGraphicsMem)
    {
        DBG((CVR_ERR, MOD_DV3, "APIDavinci_GetGraphicsMemory - NULL POINTER EXIT with status ERR_DAVINCI_BADPARAM"));
        return ERR_DAVINCI_BADPARAM;
    }

    rc = daVinci3_GetGraphicsMemory(LGClientID, memClientID, pGraphicsMem);

    DBG((CVR_API, MOD_DV3, "APIDavinci_GetGraphicsMemory - status:0x%0X", rc));
    return rc;
}

/************************************************************************************************************************************
 *                                                                                                                                  *
 *  Function Name : APIDavinci_DecodeImageOnClientBuffer                                                                                             *
 *                                                                                                                                  *
 *  Description   : This function is to provide a generic  interface to decode iframe on client specific buffer                                         *
 *                                                                                                                                  *
 * In future this API can be extended to support decoding of all types of image on client buffer                                                                                                                         *
 *  Parameters    : 1> in   the Source Structure to Read                                                                            *
 * typedef struct davinci_image_data
   {
		    DavinciBufferType bufftype;
		    DavinciMemoryBuffer buff;
		    DavinciRect destRect; -->
		    The co-ordinate location on buffer where the decoded image to be copied.
            The width and height for which the decoded image to be copied
            ( NOTE:: currently this is not in use , for future)
		    UBYTE *imageData --> Compressed image for decoding
		    LONG imageDataLen --> Length of the compressed image
		}DavinciImageData;                                                                                           *
 *  Returns       : Returns appropriate Davinci Error Code                                                                          *
 *                                                                                                                                  *
 ************************************************************************************************************************************/
STATUS APIDavinci_DecodeImageOnClientBuffer(DavinciImageData *imageParams)
{
	STATUS  rc = ERR_DAVINCI_FAILED;

	DBG((CVR_API, MOD_DV3, " ENTRY APIDavinci_DecodeImage"));
	rc = verifyImageParams(imageParams);
    if(rc != ERR_DAVINCI_OK)
    {
        DBG((CVR_ERR, MOD_DV3, "BAD PARAMETERS",rc));
		return rc;
    }
	rc = daVinci3_DecodeImageOnClientBuffer(LGClientID, imageParams);
	DBG((CVR_API, MOD_DV3, "APIDavinci_DecodeImage - status:0x%0X", rc));
	return rc;
}

STATUS verifyImageParams(DavinciImageData *imageParams)
{
    DavinciImageInfo imageInfo = {0};
    DBG((CVR_API, MOD_DV3, " verifyImageParams Enter"));
	if(imageParams == NULL)
	{
	    DBG((CVR_ERR, MOD_DV3, "verifyImageParams imageParams is NULL"));
	    return ERR_DAVINCI_BADPARAM;
	}
	if(imageParams->bufftype != DAVINCI_BUFFER_TYPE_BITMAP_GRAPHICS_MEM)
	{
	    DBG((CVR_ERR, MOD_DV3, "verifyImageParams buffer type not supported %d",imageParams->bufftype));
	    return ERR_DAVINCI_BADPARAM;
	}
	if(imageParams->buff.bitmap == NULL)
	{
	    DBG((CVR_ERR, MOD_DV3, "verifyImageParams input buff is NULL bitmap = %p ",imageParams->buff.bitmap));
		return ERR_DAVINCI_BADPARAM;
	}
	if(imageParams->buff.bitmap->buffer == NULL)
	{
	    DBG((CVR_ERR, MOD_DV3, "verifyImageParams input buff is NULL bitmap->buffer =%p",imageParams->buff.bitmap->buffer));
		return ERR_DAVINCI_BADPARAM;
	}
	if((imageParams->imageData == NULL) || (imageParams->imageDataLen == 0))
	{
	    DBG((CVR_ERR, MOD_DV3, "verifyImageParams improper image imageData = %p imageDataLen =%d",imageParams->imageData, imageParams->imageDataLen));
		return ERR_DAVINCI_BADPARAM;
	}
	if(APIDavinci_GetImageInfo(imageParams->imageData, imageParams->imageDataLen, &imageInfo) != ERR_DAVINCI_OK)
	{
	   DBG((CVR_ERR, MOD_DV3, "verifyImageParams APIDavinci_GetImageInfo failed"));
	   return ERR_DAVINCI_BADPARAM;
	}
	if(imageParams->buff.bitmap->width < imageInfo.width)
	{
	    DBG((CVR_ERR, MOD_DV3, "verifyImageParams buffer width not enough width =%d",imageParams->buff.bitmap->width));
		return ERR_DAVINCI_BADPARAM;
	}
	if(imageParams->buff.bitmap->height < imageInfo.height)
	{
	    DBG((CVR_ERR, MOD_DV3, "verifyImageParams buffer height not enough height =%d",imageParams->buff.bitmap->height));
		return ERR_DAVINCI_BADPARAM;
	}
	DBG((CVR_API, MOD_DV3, " verifyImageParams success Exit"));
	return ERR_DAVINCI_OK;
}

STATUS APIDavinci_GetGlobalPaletteIndexForColor(ULONG argb, ULONG *paletteIndex)
{
	STATUS  rc = ERR_DAVINCI_FAILED;

	DBG((CVR_API, MOD_DV3, " ENTRY APIDavinci_GetGlobalPaletteIndexForColor"));
	/* no option left other than typecasting the pointer */
	rc = daVinci3_GetGlobalPaletteIndexForColor(LGClientID, argb, (uint32_t*)paletteIndex);
	DBG((CVR_API, MOD_DV3, "APIDavinci_GetGlobalPaletteIndexForColor - status:0x%0X", rc));
	return rc;
}

STATUS APIDavinci_GetCanvasType(DavinciCanvas* canvas, UBYTE** canvasType)
{
	STATUS status = ERR_DAVINCI_BADPARAM;

	DBG((CVR_API, MOD_DV3, " ENTRY APIDavinci_GetCanvasType"));
	if ( canvas != NULL )
	{
		status = daVinci3_GetCanvasType(LGClientID, canvas, canvasType);
		DBG((CVR_FRQ, MOD_DV3, "After APIDavinci_GetCanvasType:: status=%d",status));
	}
	DBG((CVR_API, MOD_DV3, " EXIT APIDavinci_GetCanvasType"));
	return status;
}

STATUS APIDavinci_GetCanvasName(DavinciCanvas* canvas, UBYTE** canvasName)
{
	STATUS status = ERR_DAVINCI_BADPARAM;

	DBG((CVR_API, MOD_DV3, " ENTRY APIDavinci_GetCanvasName"));
	if ( canvas != NULL )
	{
		status = daVinci3_GetCanvasName(LGClientID, canvas, canvasName);
		DBG((CVR_FRQ, MOD_DV3, "After APIDavinci_GetCanvasName"));
	}
	DBG((CVR_API, MOD_DV3, " EXIT APIDavinci_GetCanvasName:: status=%d",status));
	return status;
}

STATUS APIDavinci_GetCanvasPosition(DavinciCanvas *canvas, LONG *xcoord, LONG *ycoord)
{
    STATUS status = ERR_DAVINCI_BADPARAM;
	DBG((CVR_API, MOD_DV3, " ENTRY APIDavinci_GetCanvasPosition"));
    if(canvas != NULL)
    {
        status = daVinci3_GetCanvasPosition(LGClientID, canvas,
                                            (int32_t*)xcoord, (int32_t*)ycoord);
		DBG((CVR_FRQ, MOD_DV3, "After APIDavinci_GetCanvasPosition:: status=%d",status));
    }
	DBG((CVR_API, MOD_DV3, " EXIT APIDavinci_GetCanvasPosition"));
    return status;
}
STATUS APIDavinci_SetSDOutputArea(USHORT x, USHORT y, USHORT width, USHORT height)
{
    STATUS status = ERR_DAVINCI_BADPARAM;

    DBG((CVR_API, MOD_DV3, " ENTRY APIDavinci_SetSDOutputArea"));

    status = daVinci3_SetSDOutputArea(LGClientID, x, y, width, height);

    DBG((CVR_FRQ, MOD_DV3, "After APIDavinci_SetSDOutputArea:: status[%d]", status));

    DBG((CVR_API, MOD_DV3, " EXIT APIDavinci_SetSDOutputArea"));
    return status;
}
/*****************************************************************************
 *  Function Name : APIDavinci_SetSDSafeAreaPercentage             *
 *                                                                           *
 *  Description   : This API shall be used to set the SD safe area with the given*
 *                          safe area percentage.                           *
 *  Parameters    : @sdSafeAreaPercentage                                      *
 *                                                                           *
 *  Returns       : Returns appropriate Davinci Error Code                   *
 *                                                                           *
 ******************************************************************************/
STATUS APIDavinci_SetSDSafeAreaPercentage(USHORT sdSafeAreaPercentage)
{
    STATUS status = ERR_DAVINCI_BADPARAM;

    DBG((CVR_API, MOD_DV3, " ENTRY APIDavinci_SetSDSafeAreaPercentage"));

    status = daVinci3_SetSDSafeAreaPercentage(LGClientID, sdSafeAreaPercentage);

    DBG((CVR_FRQ, MOD_DV3, "After APIDavinci_SetSDSafeAreaPercentage:: status[%d], sdSafeAreaPercentage %d", status, sdSafeAreaPercentage));

    DBG((CVR_API, MOD_DV3, " EXIT APIDavinci_SetSDSafeAreaPercentage"));
    return status;
}
/*****************************************************************************
 *  Function Name : APIDavinci_GetSDSafeAreaPercentage             *
 *                                                                           *
 *  Description   : This API shall be used to get the SD safe area percentage.                           *
 *  Parameters    : @sdSafeAreaPercentage                                      *
 *                                                                           *
 *  Returns       : Returns appropriate Davinci Error Code                   *
 *                                                                           *
 ******************************************************************************/
STATUS APIDavinci_GetSDSafeAreaPercentage(USHORT *sdSafeAreaPercentage)
{
    STATUS status = ERR_DAVINCI_BADPARAM;
    DBG((CVR_API, MOD_DV3, " ENTRY APIDavinci_GetSDSafeAreaPercentage"));
    if(sdSafeAreaPercentage != NULL)
    {
        status = daVinci3_GetSDSafeAreaPercentage(LGClientID, sdSafeAreaPercentage);
        DBG((CVR_FRQ, MOD_DV3, "After APIDavinci_GetSDSafeAreaPercentage:: sdSafeAreaPercentage %d", *sdSafeAreaPercentage));
    }
    DBG((CVR_FRQ, MOD_DV3, "After APIDavinci_GetSDSafeAreaPercentage:: status[%d]", status));
    DBG((CVR_API, MOD_DV3, " EXIT APIDavinci_GetSDSafeAreaPercentage"));
    return status;
}
/*****************************************************************************
 *  Function Name : APIDavinci_SetHDSafeAreaPercentage             *
 *                                                                           *
 *  Description   : This API shall be used to set the HD safe area with the given*
 *                          safe area percentage.                           *
 *......................HDMI does not have safe area concept, but some Tv`s are cropping display area.*
 *......................so this provision gives user to set his desired safe area through user setting...*
 *  Parameters    : @hdSafeAreaPercentage                                      *
 *                                                                           *
 *  Returns       : Returns appropriate Davinci Error Code                   *
 *                                                                           *
 ******************************************************************************/
STATUS APIDavinci_SetHDSafeAreaPercentage(USHORT hdSafeAreaPercentage)
{
    STATUS status = ERR_DAVINCI_BADPARAM;

    DBG((CVR_API, MOD_DV3, " ENTRY APIDavinci_SetHDSafeAreaPercentage"));

    status = daVinci3_SetHDSafeAreaPercentage(LGClientID, hdSafeAreaPercentage);

    DBG((CVR_FRQ, MOD_DV3, "After APIDavinci_SetHDSafeAreaPercentage:: status[%d], hdSafeAreaPercentage %d", status, hdSafeAreaPercentage));

    DBG((CVR_API, MOD_DV3, " EXIT APIDavinci_SetHDSafeAreaPercentage"));
    return status;
}
/*****************************************************************************
 *  Function Name : APIDavinci_GetHDSafeAreaPercentage             *
 *                                                                           *
 *  Description   : This API shall be used to get the HD safe area percentage.                           *
 *......................HDMI does not have safe area concet, but some Tv`s are cropping display area.*
 *......................so this provision gives user to set his desired safe area through user setting...*
 *  Parameters    : @hdSafeAreaPercentage                                      *
 *                                                                           *
 *  Returns       : Returns appropriate Davinci Error Code                   *
 *                                                                           *
 ******************************************************************************/
STATUS APIDavinci_GetHDSafeAreaPercentage(USHORT *hdSafeAreaPercentage)
{
    STATUS status = ERR_DAVINCI_BADPARAM;
    DBG((CVR_API, MOD_DV3, " ENTRY APIDavinci_GetHDSafeAreaPercentage"));
    if(hdSafeAreaPercentage != NULL)
    {
        status = daVinci3_GetHDSafeAreaPercentage(LGClientID, hdSafeAreaPercentage);
        DBG((CVR_FRQ, MOD_DV3, "After APIDavinci_GetHDSafeAreaPercentage:: hdSafeAreaPercentage %d", *hdSafeAreaPercentage));
    }
    DBG((CVR_FRQ, MOD_DV3, "After APIDavinci_GetHDSafeAreaPercentage:: status[%d]", status));
    DBG((CVR_API, MOD_DV3, " EXIT APIDavinci_GetHDSafeAreaPercentage"));
    return status;
}

STATUS APIDavinci_SetFingerprintSafeArea(FingerprintSafeArea *safeArea)
{
    STATUS rc = ERR_DAVINCI_OK;
    DBG((CVR_API, MOD_DV3, " APIDavinci_SetFingerprintSafeArea Entry"));
    if(NULL == safeArea)
    {
        DBG((CVR_ERR, MOD_DV3, "APIDavinci_SetFingerprintSafeArea - safeArea NULL POINTER EXIT with status ERR_DAVINCI_BADPARAM"));
        return ERR_DAVINCI_BADPARAM;
    }
    rc = daVinci3_SetFingerprintSafeArea(LGClientID,safeArea);
    DBG((CVR_API, MOD_DV3, "APIDavinci_SetFingerprintSafeArea exit status=%d ",rc));
    return rc;
}

STATUS APIDavinci_GetFontID(DavinciFont *fontReference, LONG* fontID)
{
    STATUS rc = ERR_DAVINCI_BADPARAM;
    DBG((CVR_API, MOD_FON, "APIDavinci_GetFontID - Entry \n"));
    if(fontReference != NULL)
    {
        rc = daVinci3_GetFontID(LGClientID, fontReference, (int32_t*)fontID);
        DBG((CVR_FRQ, MOD_FON, "After APIDavinci_GetFontID:: font id=[%d]", *fontID));
    }
    DBG((CVR_API, MOD_FON, "APIDavinci_GetFontID - Exit status = %d \n", rc));
    return rc;
}

STATUS APIDavinci_GetMultiFontStringDimension( DavinciMultifontInfo* multifontInfo, UBYTE *string, LONG *width, LONG *height)
{
    STATUS rc = ERR_DAVINCI_BADPARAM;
    uint16_t *string16 = NULL;
    DBG((CVR_API, MOD_FON, "APIDavinci_GetMultiFontStringDimension - Entry \n"));
    if ((multifontInfo->fontArray !=NULL) && (string != NULL) && (width != NULL) && (height != NULL))
    {
        string16 = LGExpandText(string);

        if (string16 != NULL)
        {
            rc = daVinci3_GetMultiFontStringDimension(LGClientID, multifontInfo,string16, (int32_t *)width, (int32_t *)height);
            DBG((CVR_FRQ, MOD_FON, "After APIDavinci_GetMultiFontStringDimension:: status=[%d]", rc));
            daVinciHEAP_free((void *)string16);
            string16 = NULL;
        }
    }
    DBG((CVR_API, MOD_FON, "APIDavinci_GetMultiFontStringDimension - Exit status = %x \n", rc));
    return rc;
}

/************************************************************************************************************************************
 *                                                                                                                                  *
 *  Function    : APIDavinci_BlitData                                                                                               *
 *                                                                                                                                  *
 *  Description : This API shall be used to blit the data from source to the                                                        *
 *                destination canvas. The source can be canvas, image or surface.                                                   *
 *  Parameters  :                                                                                                                   *
 *                @src(Input) - The source can be canvas, image or surface.                                                         *
 *                @dst(Input) - The destination canvas where data has to be blitted.                                                *
 *                @dstOpArea(Input) - The destination area where data has to be blitted.                                            *
 *                @blitParam(Input) - The blitter parameter to determine alpha.                                                     *
 *                @blitMode(Input) - This determines the mode of Blitter operation.                                                 *
 *                                                                                                                                  *
 *  Returns     : Returns appropriate Davinci Error Code                                                                            *
 *
 *  Usage       : This API can be used by Application to create bookmarks by copying
 *                the video surface data. The user can create, edit or delete these
 *                bookmarks according to the convenience.
 *                                                                                                                                  *
 ************************************************************************************************************************************/

STATUS APIDavinci_BlitData(DavinciBlitDataParams *src,
                            DavinciCanvas *dst,
                            DavinciRect *dstOpArea,
                            ULONG blitParam,
                            ULONG blitMode)
{
    STATUS status = ERR_DAVINCI_FAILED;

    DBG((CVR_API, MOD_DV3,"Enter"));
    DBG((CVR_FRQ, MOD_DV3,"Source: Type[%d] Area[%d %d %d %d]",
        src->type, src->opArea.x, src->opArea.y, src->opArea.width, src->opArea.height));
    DBG((CVR_FRQ, MOD_DV3,"Dest: Canvas Pointer[%d] Area[%d %d %d %d]",
        dst, dstOpArea->x, dstOpArea->y, dstOpArea->width, dstOpArea->height));

    if((src == NULL) || (dst == NULL) || (dstOpArea == NULL) || (blitParam < 0))
    {
        DBG((CVR_ERR, MOD_DV3,"Error: Invalid Input Parameters"));
        return status;
    }

    status = daVinci3_BlitFromSurfaceToCanvas(LGClientID, src, dst, dstOpArea,blitParam, blitMode);
    if(status != ERR_DAVINCI_OK)
    {
        DBG((CVR_ERR, MOD_DV3,"Error: Blit from surface to canvas FAILED"));
    }

    DBG((CVR_API, MOD_DV3,"Exit: status = %d", status));
    return status;
}

#ifdef DV3_IMAGE_LOGGER
/*******************************************************************************
 *  Function Name : APIDavinci_CaptureOSD                                                                         *
 *                                                                                                                                       *
 *  Description      : This API shall be used to capture the OSD screen and write into the give file *
 *                                                                                                                                       *
 *  Parameters    :                                                                                                                *
 *                       @fileName - Name of the file to be created                                                   *
 *                       @x,y,width,height - Location which has to be captured                                   *
 *                                                                                                                                       *
 *  Returns       : Returns appropriate Davinci Error Code                                                        *
 *                                                                                                                                       *
 ******************************************************************************/
STATUS APIDavinci_CaptureOSD(UBYTE *fileName, USHORT x, USHORT y, USHORT width, USHORT height)
{
    STATUS rc = ERR_DAVINCI_BADPARAM;

    DBG((CVR_API, MOD_DV3, "APIDavinci_CaptureOSD - Entry  x[%d] y[%d] w[%d] h[%d] ", x, y, width, height));

    if(fileName == NULL)
    {
        DBG((CVR_ERR, MOD_DV3, "APIDavinci_CaptureOSD - NULL POINTER EXIT with status ERR_DAVINCI_BADPARAM"));
        return ERR_DAVINCI_BADPARAM;
    }

    rc = daVinci3_CaptureOSD(LGClientID, fileName, x , y, width, height);

    DBG((CVR_API, MOD_FON, "APIDavinci_CaptureOSD - Exit status = %d \n", rc));
    return rc;
}


/*******************************************************************************
 *  Function Name : APIDavinci_CompareImage                                                                     *
 *                                                                                                                                       *
 *  Description      : This API shall be used to compare the OSD screen with the ref image          *
 *                                                                                                                                       *
 *  Parameters    :                                                                                                               *
 *                       @fileName - Name of the ref file with which the OSd screen has to be            *
 *                                          compared                                                                               *
 *                       @x,y,width,height - Location which has to be captured                                   *
 *                       @tolerance          - percentage value to be considered                                  *
 *                                                                                                                                       *
 *  Returns       : Returns appropriate Davinci Error Code                                                        *
 *                                                                                                                                       *
 ******************************************************************************/
STATUS APIDavinci_CompareImage(UBYTE *fileName, USHORT x, USHORT y, USHORT width, USHORT height, USHORT tolerance, BOOLEAN *compareStatus)
{
    STATUS rc = ERR_DAVINCI_BADPARAM;

    DBG((CVR_API, MOD_DV3, "APIDavinci_CompareImage - Entry \n"));

    if((fileName == NULL) || (compareStatus == NULL))
    {
        DBG((CVR_ERR, MOD_DV3, "APIDavinci_CompareImage - NULL POINTER EXIT with status ERR_DAVINCI_BADPARAM"));
        return ERR_DAVINCI_BADPARAM;
    }

    rc = daVinci3_CompareImage(LGClientID, fileName, x , y, width, height, tolerance, compareStatus);

    DBG((CVR_API, MOD_DV3, "APIDavinci_CompareImage - Exit status = %d \n", rc));
    return rc;
}

#endif

/*******************************************************************************
 *  Function Name : APIDavinci_UpdateFontScriptList                                                              *
 *                                                                                                                                       *
 *  Description      : It updates the mapping scripts to fonts in DV3 and the same is updated in   *
  *                           fontengine also for the given list of fontnames.                                        *
 *                                                                                                                                       *
 *  Parameters    :                                                                                                               *
 *                       @fontNames      list of fontnames                                                                *
 *                                                                                                                                       *
 *  Returns       : Returns appropriate Davinci Error Code                                                        *
 *                                                                                                                                       *
 *******************************************************************************/
STATUS APIDavinci_UpdateFontScriptList(FONT_NAME_LIST *fontNames)
{
    STATUS err = ERR_DAVINCI_OK;
    FONT_NAME_LIST *fontNameListInUSHORT = NULL, *tempFontName = NULL;
    DBG((CVR_API, MOD_DV3, "APIDavinci_UpdateFontScriptList"));
    if(fontNames != NULL)
    {
        err = expandFontNames(fontNames, &fontNameListInUSHORT);
        if(err == ERR_DAVINCI_OK && fontNameListInUSHORT)
        {
            err = daVinci3_UpdateFontScriptList(LGClientID, (hFontNameList)fontNameListInUSHORT);
            while (fontNameListInUSHORT != NULL)
            {
                tempFontName = fontNameListInUSHORT;
                fontNameListInUSHORT = fontNameListInUSHORT->next;
                daVinciHEAP_free((void *)tempFontName->name);
                daVinciHEAP_free((void *)tempFontName);
            }
        }
        else
        {
            DBG((CVR_ERR, MOD_DV3, "APIDavinci_UpdateFontScriptList - fontNameListInUSHORT 0X%X, status %X", fontNameListInUSHORT, err));
        }
    }
    else
    {
        err = ERR_DAVINCI_BADPARAM;
        DBG((CVR_ERR, MOD_DV3, "APIDavinci_UpdateFontScriptList - NULL POINTER EXIT with status ERR_DAVINCI_BADPARAM"));
    }
    DBG((CVR_API, MOD_DV3, "APIDavinci_UpdateFontScriptList - status:0x%0X", err));
    return err;
}

/*****************************************************************************
 *  Function Name : APIDavinci_HDOSDFlip                                     *
 *  Description   : This API shall be used to post HD OSD flip event to Graphics refresh task   *
 *  Parameters    : @enable -  signifies whether to enable or disable flip                         *
 *  Returns       : Returns appropriate Davinci Error Code                   *
 ******************************************************************************/
STATUS APIDavinci_HDOSDFlip(UBYTE enable)
{
    STATUS err = ERR_DAVINCI_OK;
    DBG((CVR_API, MOD_DV3, "APIDavinci_HDOSDFlip, enable [%d]", enable));
    err = daVinci3_HDOSDFlip(LGClientID, enable);
    DBG((CVR_API, MOD_DV3, "APIDavinci_HDOSDFlip - status:0x%0X", err));
    return err;
}
/*Stubbing below three APIs for enzbb1 (Android DTH) target in case of Droid build*/
#ifdef DISABLE_DROID_GRAPHICS
STATUS APIDavinci_GetColourDepth(COLOUR_DEPTH * colourDepth)
{

    STATUS rc = OK;
    *colourDepth = TWO_FIVE_SIX_COLOURS;
    return rc;
}

STATUS APIDavinci_GetInputResolution(USHORT * resolution)
{

    STATUS rc = OK;
    return rc;
}

STATUS APIDavinci_StartEngine(TAG osd1,TAG osd2)
{
    STATUS rc = OK;
    
    return rc;
}
#else /*DISABLE_DROID_GRAPHICS*/
STATUS APIDavinci_GetColourDepth(COLOUR_DEPTH *colourDepth)
{

    STATUS status;
    uint32_t osdformat;
    status = daVinci3_GetOSDFormat(LGClientID,&osdformat);

    switch(osdformat)
    {
        case DAVINCI_PIXEL_FORMAT_RGB565_PACKED:
        case DAVINCI_PIXEL_FORMAT_ARGB1555_PACKED:
        case DAVINCI_PIXEL_FORMAT_ARGB4444_PACKED:
        case DAVINCI_PIXEL_FORMAT_ABGR4444_PACKED:
#ifdef GRAPHICS_OSD_PIXEL_FORMAT_RGBA4444
        case DAVINCI_PIXEL_FORMAT_RGBA4444_PACKED:
#endif
            *colourDepth = SIXTEEN_BIT_COLOURS;
            break;

        case DAVINCI_PIXEL_FORMAT_ARGB32_PACKED:
        case DAVINCI_PIXEL_FORMAT_ARGB32_PACKED_PREMULT:
        case DAVINCI_PIXEL_FORMAT_AYUV:
            *colourDepth = THIRTYTWO_BIT_COLOURS;
            break;
        case DAVINCI_PIXEL_FORMAT_CLUT8:
            *colourDepth = TWO_FIVE_SIX_COLOURS;
            break;
        default:
            break;
    }

    return status;
}

/************************************************************************
*
* Function Name     : APIDavinci_GetInputResolution
*
* Input Parameters  :  Dispaly width, height and return status references.
*
* Output Parameters :  STATUS
*
* Description       :  gets the watching display resolution (OSD).
*
*************************************************************************/

STATUS APIDavinci_GetInputResolution(USHORT* resolution)
{

    STATUS rc = OK;
    rc = daVinci3_GetInputResolution(LGClientID, resolution);

    switch(*resolution)
    {
    case GRAPHICS_RESOLUTION_SD_NTSC:
        *resolution = DR_720X480P;
        break;

    case GRAPHICS_RESOLUTION_SD_PAL:
        *resolution = DR_720X576P;
        break;

    case GRAPHICS_RESOLUTION_HD_720p:
        *resolution = DR_1280X720P;
        break;

    case GRAPHICS_RESOLUTION_HD_1080i:
        *resolution = DR_1920X1080I;
        break;

    default:
        DBG((CVR_FRQ, MOD_DV3, "APIDavinci_GetInputResolution:: Unknown Input Resolution\n"));
        rc = NOT_OK;
        break;
    }

    return rc;
}

STATUS APIDavinci_StartEngine(TAG osd1, TAG osd2)
{
    if(config_param == 0)
    {
        /* Configuring DV3 to support old transparency handling for PNGs - Nishanth */
        APIConfigureGraphics(DAVINCI_FEATURE_DEFAULT_MODE);

        APIClearArea(osd1, 0);
    }
        osdArea[0].tag =  osd1;
        APIGetAreaPalette(osd1, &(osdArea[0].savedPalettePointer) );


    /* CQ8624: daVinci graphics library corrupts OSD Area global palette pointer
                                   Save area palette pointers, to restore later */
       osdArea[1].tag =  osd2;
       APIGetAreaPalette(osd2, &(osdArea[1].savedPalettePointer) );

    /* Resetting to the default palette before loading Java apps */
    APIDavinci_SetPalette(NULL);
#ifdef FEATURE_ANIMAGIK
    daVinciAnimagik_CreateDefaultClient();
#endif /*FEATURE_ANIMAGIK*/
    return OK;
}

#endif


