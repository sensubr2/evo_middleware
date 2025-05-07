/*****************************************************************************
*  Copyright (c) 2008 : NDS Ltd
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  Core version 4.0
*  Task/Module Name    :  Subtitle - STB Decoding
*  File Name           :  ttml_if.c
*  Author              :  Anjali
*  Originated          :  20/11/2017
*
*  Description         :  Interfacing APIs to the TTML Player
*                      :
*
******************************************************************************/

/* ANSI includes */
#include <string.h>

/*General  Include */
#include "ucos.h"

/* HDI includes */
#include "type.h"
#include "hditype.h"
#include "hdievent.h"

/* API includes */
#include "apitype.h"
#include "apigui.h"
#include "apievent.h"
#include "api_cmm.h"
#include "apirtc.h"
#include "apixdbg.h"

/* Intrer module includes */
#include "rtc.h"
#include "coretask.h"
#include "coredbg.h"
#include "pes.h"

/* Intra module includes */
#include "fusion2core.h"
#include "cappres_subt_track.h"
#include "cappres_horizontal_subt_demux.h"
#include "cappres_horizontal_subt_TTML.h"

#include "gfx_common.h"
#include "ttml_sub_if.h"

/* ttml event queue */
OS_EVENT *TTML_EV_QUEUE;

uint32_t g_client_cookie = 0;
static SYSTEMUTIL_THR_Mutex_t          s_mutex = SYSTEMUTIL_THR_MUTEX_INITIALIZER;
static SYSTEMUTIL_THR_Mutex_t          display_mutex = SYSTEMUTIL_THR_MUTEX_INITIALIZER;

typedef struct DisplayContextTag
{
    GFX_PixelFormat     pixelFormat;
    BOOLEAN             transparent;
}  DisplayContext;

typedef enum
{
    NONE = 0,
    TTML,
    SMPTE
}  NetworkPlaybackSubtitleType;

/* line spacing for text drawing */
#define GC_LINE_SPACING (1)

#define NUM_DISPLAY_CONTEXT 1
#define NUM_DISPLAY_OBJECT 1



static DisplayContext                       g_context[NUM_DISPLAY_CONTEXT];
static CAPPRES_DISPLAY_Object g_display[NUM_DISPLAY_OBJECT];

static CAPPRES_SUBT_TRACK_Player  g_horizontal_subt_player;

static void* Hori_SubtclientTTMLPageCreate(void*   aDisplayContext,int32_t aNbBitmap);
static void  Hori_SubtclientTTMLPageDestroy(void*   aDisplayContext,void*  aPage);
static void  Hori_SubtclientTTMLBitmapCreate(void*   aDisplayContext,void* aPage,int32_t x,int32_t y,uint16_t w,uint16_t h,int32_t** aPtrData,int32_t* aNbrBytePerLine);
static void  Hori_SubtclientTTMLPageSwapCurrent(void*   aDisplayContext,void*  aCurrentPage,void*    aNewPage);

static TAG                                  g_ttml_osd_tarea = NULL;

typedef struct TTML_RepositionInfo_Tag
{
    OSD_WINDOW app_exclusive_area;
    NetworkPlaybackSubtitleType subtitle_type;
    USHORT regionOriginalX;
    USHORT regionOriginalY;
    USHORT regionOriginalWidth;
    USHORT regionOriginalHeight;
    USHORT regionRePositionedY;
    USHORT rowHeight;
    USHORT lastLineY;/* This is the y coordinate of the last line with text */
} TTML_RepositionInfo;

static TTML_RepositionInfo g_ttml_reposition_info = {0};

void SetTtmlOSDAreaTag (TAG ttml_osd_tarea);
TAG GetTtmlOSDAreaTag (void);

typedef struct CAPPRES_TTML_DisplayBitmap
{
  void*              bmpdesc;
}  *CAPPRES_TTML_DisplayBitmap;

static STATUS RepositionToExcludeAppExclusiveArea(TAG area_tag)
{
    STATUS status = OK;
    USHORT curr_screen_width = 0;
    USHORT curr_screen_height = 0;

    GetSubtitleScreenDimension(&curr_screen_width, &curr_screen_height);

    /* Check Whether the app exclusive area is in the bottom half of the screen. Also check if there is any region overlap. */
    if( (g_ttml_reposition_info.app_exclusive_area.y > (curr_screen_height / 2) ) && ( (g_ttml_reposition_info.regionOriginalY + g_ttml_reposition_info.regionOriginalHeight) > g_ttml_reposition_info.app_exclusive_area.y) )
    {
        TTML_SUB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"RepositionToExcludeAppExclusiveArea", "PF banner up case, Reposition NEEDED. region y=%u, height=%u", g_ttml_reposition_info.regionOriginalY, g_ttml_reposition_info.regionOriginalHeight));

        /* This is player banner invoked case. Reposition the subtitle to not overlap with PF banner area. */
        if(g_ttml_reposition_info.subtitle_type == SMPTE)
        {
            g_ttml_reposition_info.regionRePositionedY = g_ttml_reposition_info.app_exclusive_area.y - g_ttml_reposition_info.regionOriginalHeight;

            TTML_SUB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"RepositionToExcludeAppExclusiveArea", "SMPTE: new y = %u", g_ttml_reposition_info.regionRePositionedY));
        }
        else if(g_ttml_reposition_info.subtitle_type == TTML)
        {
            g_ttml_reposition_info.regionRePositionedY = g_ttml_reposition_info.app_exclusive_area.y - (g_ttml_reposition_info.lastLineY + g_ttml_reposition_info.rowHeight + GC_LINE_SPACING);

            TTML_SUB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"RepositionToExcludeAppExclusiveArea", "TTML: new y = %u", g_ttml_reposition_info.regionRePositionedY));
        }

        TTML_SUB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"RepositionToExcludeAppExclusiveArea", "PF banner up case, Repositioning TTML subtitles with  x,new_y = %u,%u.", g_ttml_reposition_info.regionOriginalX, g_ttml_reposition_info.regionRePositionedY));

        status = RePositionTtmlDisplayRegion(area_tag, g_ttml_reposition_info.regionOriginalX, g_ttml_reposition_info.regionRePositionedY);
        if(OK != status)
        {
            g_ttml_reposition_info.regionRePositionedY = g_ttml_reposition_info.regionOriginalY;
            TTML_SUB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"RepositionToExcludeAppExclusiveArea", "### ERROR TTML repositioning failed with status - %d", status ));
        }
    }

    return status;
}

/* If app_exclusive_area = 0,0,0,0, then re-position the subtitles to original position,
else re-position  the subtitles to exclude the app exclusive area. */
STATUS TtmlHandleAppExclusiveArea(OSD_WINDOW *app_exclusive_area)
{
    STATUS status = OK;
    TAG area_tag = NULL;

    TTML_SUB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"TtmlHandleAppExclusiveArea", "Entered"));

    (void)SYSTEMUTIL_THR_MutexLock(&display_mutex);

    memcpy(&g_ttml_reposition_info.app_exclusive_area, app_exclusive_area, sizeof(OSD_WINDOW) ); 

    area_tag = GetTtmlOSDAreaTag();
    if( NULL != area_tag)
    {
        TTML_SUB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"TtmlHandleAppExclusiveArea", "SMPTE/TTML DISPLY IN PROGRESS"));

        if( (app_exclusive_area->width == 0) || (app_exclusive_area->height == 0) )
        {
            /* This is player banner dismissed case. Reposition the subtitle back to its original location */
            if( (g_ttml_reposition_info.regionRePositionedY !=0) && (g_ttml_reposition_info.regionRePositionedY != g_ttml_reposition_info.regionOriginalY) )
            {
                TTML_SUB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"TtmlHandleAppExclusiveArea", "SMPTE/TTML PF banner dismissal  case. Reposition needed. new_y(regon origional Y) = %u", g_ttml_reposition_info.regionOriginalY ));

                status = RePositionTtmlDisplayRegion(area_tag, g_ttml_reposition_info.regionOriginalX, g_ttml_reposition_info.regionOriginalY);
                if(OK == status)
                {
                    g_ttml_reposition_info.regionRePositionedY = g_ttml_reposition_info.regionOriginalY;
                }
                else
                {
                    TTML_SUB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"TtmlHandleAppExclusiveArea", "### ERROR TTML repositioning failed with status - %d", status ));
                }
            }
        }
        else
        {
            status = RepositionToExcludeAppExclusiveArea(area_tag);
        }
    }

    (void)SYSTEMUTIL_THR_MutexUnlock(&display_mutex);

    return status;
}

void EraseTtmlPage (void*   aDisplayContext)
{
    STATUS   status = NOT_OK;
    TAG area_tag = NULL;

    TTML_SUB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"EraseTtmlPage", "Entered"));

    (void)SYSTEMUTIL_THR_MutexLock(&display_mutex);

    area_tag = GetTtmlOSDAreaTag();
    if(NULL != area_tag)
    {
        status = EraseTtmlDisplayPage(area_tag);
        SetTtmlOSDAreaTag (NULL);
    }

    (void)SYSTEMUTIL_THR_MutexUnlock(&display_mutex);

    TTML_SUB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"EraseTtmlPage", "Exiting : status = %d", status));
}

STATUS GetImageDimension(uint8_t *imageData, uint32_t imageDataLength, uint16_t *aWidth, uint16_t *aHeight)
{
    return ReadDimensionFromImageHeader(imageData, imageDataLength, aWidth, aHeight);
}

void DrawTtmlImage(USHORT originX, USHORT originY,
                        USHORT regionWidth, USHORT regionHeight,
                        bool isDefaultRegion,
                        uint8_t *imageData, uint32_t imageDataSize,
                        uint32_t bgColor)
{
    STATUS   status = NOT_OK;
    TTML_Page DisplayPage = {0};
    TAG area_tag = NULL;

    memset(&DisplayPage,0,sizeof(TTML_Page));
    DisplayPage.originX = (USHORT)originX;
    DisplayPage.originY = (USHORT)originY;
    DisplayPage.regionWidth = (USHORT)regionWidth;
    DisplayPage.regionHeight = (USHORT)regionHeight;
    DisplayPage.isDefaultRegion = isDefaultRegion;
    /*Before creating new display region, make sure that the previously created OSD region is deleted */

    (void)SYSTEMUTIL_THR_MutexLock(&display_mutex);

    area_tag = GetTtmlOSDAreaTag();
    if(NULL != area_tag)
    {
        status = EraseTtmlDisplayPage(area_tag);
        TTML_SUB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"DrawTtmlImage", "EraseTtmlDisplayPage return status = %d", status));
        SetTtmlOSDAreaTag (NULL);
    }
    status = CreateTtmlImageRegion(&DisplayPage, &area_tag);
    TTML_SUB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"DrawTtmlImage", "CreateTtmlRegion return status = %d", status));

    if(NULL != area_tag)
    {
        SetTtmlOSDAreaTag(area_tag);

        g_ttml_reposition_info.subtitle_type = SMPTE;
        g_ttml_reposition_info.regionOriginalX = DisplayPage.originX;
        g_ttml_reposition_info.regionOriginalY = DisplayPage.originY;
        g_ttml_reposition_info.regionOriginalWidth = DisplayPage.regionWidth;
        g_ttml_reposition_info.regionOriginalHeight = DisplayPage.regionHeight;

        status = DisplayTtmlImage(area_tag, imageData, imageDataSize, bgColor);

        if(OK == status)
        {
            RepositionToExcludeAppExclusiveArea(area_tag);
        }

    }
    else
    {
        TTML_SUB_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"DrawTtmlImage", "CreateTtmlRegion failed!!!!!!!"));
    }

    (void)SYSTEMUTIL_THR_MutexUnlock(&display_mutex);

    TTML_SUB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"DrawTtmlImage", "exit status = %d", status));
}

void DrawTtmlPage(void*   aDisplayContext,
                    CAPPRES_HORI_SUBT_TTML_BITMAP_INFO_P pDisplayInfo,
                    uint32_t bitmap_count,
                    USHORT totalRows)
{
    STATUS   status = NOT_OK;
    TAG area_tag = NULL;
    TTML_Page DisplayPage = {0};
    USHORT line_draw_count = 0;
    USHORT num_row = 0;

    USHORT Bitmap_Xpos = 0U;
    USHORT PrevRowIndex = 0U;
    USHORT RowStart_Xpos= 0U;
    USHORT RowStart_Ypos = 0U;
    USHORT row_height;

    USHORT region_w = 0;
    USHORT region_h = 0;
    USHORT total_height_required = 0;

    TTML_SUB_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"DrawTtmlPage", "Entered. : bitmap_count = %d, totalRows = %d", bitmap_count, totalRows));

    TTML_SUB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"DrawTtmlPage", "pDisplayInfo->originX = %d, pDisplayInfo->originY = %d, pDisplayInfo->regionWidth = %d, pDisplayInfo->regionHeight = %d, pDisplayInfo->FontColor = 0X%x, pDisplayInfo->BackgroundColor = 0X%x, pDisplayInfo->textAlignment = %d, pDisplayInfo->displayAlignment = %d, pDisplayInfo->subtStringSize = %d, pDisplayInfo->subtString =%s, pDisplayInfo->isDefaultRegion = %d", pDisplayInfo->originX, pDisplayInfo->originY,  pDisplayInfo->regionWidth, pDisplayInfo->regionHeight, pDisplayInfo->FontColor, pDisplayInfo->BackgroundColor, pDisplayInfo->textAlignment, pDisplayInfo->displayAlignment, pDisplayInfo->subtStringSize, pDisplayInfo->subtString, pDisplayInfo->isDefaultRegion));

    memset(&DisplayPage,0,sizeof(TTML_Page));
    DisplayPage.originX = (USHORT)pDisplayInfo->originX;
    DisplayPage.originY = (USHORT)pDisplayInfo->originY;
    DisplayPage.regionWidth = (USHORT)pDisplayInfo->regionWidth;
    DisplayPage.regionHeight = (USHORT)pDisplayInfo->regionHeight;

    DisplayPage.isDefaultRegion = pDisplayInfo->isDefaultRegion;
    DisplayPage.FontColor = (unsigned int)pDisplayInfo->FontColor;
    DisplayPage.fontSize = pDisplayInfo->fontSize;
    DisplayPage.BackgroundColor = (unsigned int)pDisplayInfo->BackgroundColor;
    DisplayPage.subtString =  pDisplayInfo->subtString;
    DisplayPage.subtStringSize = pDisplayInfo->subtStringSize;
    DisplayPage.isOutlined = pDisplayInfo->isOutlinePresent;
    DisplayPage.OutlineColor = pDisplayInfo->textOutLine.Color;
    DisplayPage.OutlineThickness = pDisplayInfo->textOutLine.Thickness;
    DisplayPage.OutlineBlurRadius = pDisplayInfo->textOutLine.BlurRadius;

    (void)SYSTEMUTIL_THR_MutexLock(&display_mutex);

    /*Before creating new display region, mMake sure that the previously created OSD region is deleted */
    area_tag = GetTtmlOSDAreaTag();
    if(NULL != area_tag)
    {
        status = EraseTtmlDisplayPage(area_tag);
        TTML_SUB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"DrawTtmlPage", "EraseTtmlDisplayPage return status = %d", status));
        SetTtmlOSDAreaTag (NULL);
    }

    if(bitmap_count > 0)
    {
        num_row = totalRows;
        GetTTMLRowHeight(DisplayPage.isOutlined, DisplayPage.OutlineThickness, DisplayPage.fontSize, &row_height);

        total_height_required = (num_row * row_height) + ( (num_row - 1) * GC_LINE_SPACING);
        if(total_height_required > DisplayPage.regionHeight)
        {
            TTML_SUB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"DrawTtmlPage", "========= Region height specified in xml is less. Can't fit all the rows. ========= "));
        }

        TTML_SUB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"DrawTtmlPage","pDisplayInfo->RowIndex = %d, num_row = %d", pDisplayInfo->RowIndex, num_row));

        /* Below call will create the osd region */
        status = CreateTtmlRegion(&DisplayPage, &area_tag, num_row);

        if(NULL != area_tag)
        {
            SetTtmlOSDAreaTag (area_tag);
            region_w = DisplayPage.regionWidth;
            region_h = DisplayPage.regionHeight;

            g_ttml_reposition_info.subtitle_type = TTML;
            g_ttml_reposition_info.regionOriginalX = DisplayPage.originX;
            g_ttml_reposition_info.regionOriginalY = DisplayPage.originY;
            g_ttml_reposition_info.regionOriginalWidth = DisplayPage.regionWidth;
            g_ttml_reposition_info.regionOriginalHeight = DisplayPage.regionHeight;
            g_ttml_reposition_info.rowHeight = row_height;

            PrevRowIndex = num_row;

            for (;bitmap_count > 0U;--bitmap_count )
            {
                uint32_t RowSize = 0U;
                uint32_t RowIndex = 0U;
                uint32_t LayoutWidth = 0U;

                RowSize = pDisplayInfo->RowSize;
                RowIndex = pDisplayInfo->RowIndex;
                LayoutWidth = pDisplayInfo->LayoutWidth;

                if (PrevRowIndex != RowIndex)
                {
                    switch(pDisplayInfo->textAlignment)
                    {
                        case TEXTALIGN_CENTER:
                        {
                            RowStart_Xpos=  ((region_w - RowSize) /2U);
                        }
                        break;

                        case TEXTALIGN_LEFT:
                        {
                            RowStart_Xpos = 0;
                        }
                        break;

                        case TEXTALIGN_RIGHT:
                        {
                            RowStart_Xpos = (region_w - RowSize);
                        }
                        break;

                        default:
                        {
                            TTML_SUB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"DrawTtmlPage", "### ERROR never comes here"));
                        }
                        break;
                    }

                    if(pDisplayInfo->displayAlignment == DISPLAYALIGN_AFTER)
                    {
                        RowStart_Ypos = region_h - ((num_row - RowIndex ) * row_height) - ((num_row - (RowIndex + 1)) * GC_LINE_SPACING);//to display last string at the bottom of region(Bottom aligned display of subtitles)
                    }
                    else if(pDisplayInfo->displayAlignment == DISPLAYALIGN_BEFORE)
                    {
                        RowStart_Ypos =   row_height * RowIndex + (RowIndex * GC_LINE_SPACING);//To display 1st row at start of the region(Top aligned display of subtitles)
                    }
                    else if(pDisplayInfo->displayAlignment == DISPLAYALIGN_CENTER)
                    {
                        RowStart_Ypos = ( (DisplayPage.regionHeight - total_height_required) / 2) + (row_height * RowIndex + (RowIndex * GC_LINE_SPACING));// Center aligned display of subtitles in The given region.)
                    }
                    else
                    {
                        TTML_SUB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"DrawTtmlPage", "### ERROR : Unsupported display alignment value. Should not come here"));
                    }

                    PrevRowIndex = RowIndex;
                }
                Bitmap_Xpos = RowStart_Xpos +  (RowSize - LayoutWidth);

                DisplayPage.subtString =  pDisplayInfo->subtString;
                DisplayPage.subtStringSize = pDisplayInfo->subtStringSize;
                DisplayPage.FontColor = (unsigned int)pDisplayInfo->FontColor;
                DisplayPage.BackgroundColor = (unsigned int)pDisplayInfo->BackgroundColor;
                DisplayPage.StringXpos = Bitmap_Xpos;
                DisplayPage.RowStartYpos = RowStart_Ypos;
                DisplayPage.StringWidth = LayoutWidth;
                DisplayPage.StringHeight = row_height;

                DisplayPage.isOutlined = pDisplayInfo->isOutlinePresent;
                DisplayPage.OutlineColor = pDisplayInfo->textOutLine.Color;
                DisplayPage.OutlineThickness = pDisplayInfo->textOutLine.Thickness;
                DisplayPage.OutlineBlurRadius = pDisplayInfo->textOutLine.BlurRadius;

                TTML_SUB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"DrawTtmlPage", "Going to call DrawTtmlRows()::: pDisplayInfo->RowSize = %d, pDisplayInfo->LayoutWidth = %d, pDisplayInfo->StringSize = %d,  pDisplayInfo->RowIndex = %d", pDisplayInfo->RowSize, pDisplayInfo->LayoutWidth, pDisplayInfo->StringSize, pDisplayInfo->RowIndex));

               TTML_SUB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"DrawTtmlPage", "Going to call DrawTtmlRows(); RowStart_Ypos = %d, bitmap_count = %d, RowIndex=%d\n", RowStart_Ypos, bitmap_count, RowIndex));

                if(line_draw_count == 0)
                {
                    g_ttml_reposition_info.lastLineY = RowStart_Ypos;
                }

                status = DrawTtmlRows(area_tag, &DisplayPage, (USHORT)RowIndex);
                line_draw_count++;

                TTML_SUB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"DrawTtmlPage", "DrawTtmlRows() returned with status - %d for row %d", status, RowIndex));

                pDisplayInfo--;//it will point to the previous string now
            }

            status = RepositionToExcludeAppExclusiveArea(area_tag);
        }
        else
        {
            TTML_SUB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"DrawTtmlPage", "### ERROR NULL area tag!!!!!! CreateTtmlRegion() failed with status - %d", status));
        }
    }/* (bitmap_count != 0 end */

    (void)SYSTEMUTIL_THR_MutexUnlock(&display_mutex);

    TTML_SUB_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE,"DrawTtmlPage", "Exit"));
}


/* Note: Below functions poniters are needed to initialize cappres ttml player, but no need to implement these functions since the display logic inside cappres is modified */
static void* Hori_SubtclientTTMLPageCreate(void*   aDisplayContext,int32_t aNbBitmap)
{
    return NULL;
}

static void  Hori_SubtclientTTMLPageDestroy(void*   aDisplayContext,void*  aPage)
{
}

static void  Hori_SubtclientTTMLBitmapCreate(void*   aDisplayContext,void* aPage,int32_t x,int32_t y,uint16_t w,uint16_t h,int32_t** aPtrData,int32_t* aNbrBytePerLine)
{
}

static void  Hori_SubtclientTTMLPageSwapCurrent(void*   aDisplayContext,void*  aCurrentPage,void*    aNewPage)
{

}

SYSTEM_STATUS CAPPROC_DELIVER_EnableCaptionDelivery(uint32_t streamHandle,
                                                     CAPPROC_DELIVER_DATA_TRANSFER transfer_func,
                                                     CAPPROC_CLIENT_COOKIE client_cookie,
                                                     CAPPROC_DELIVER_REQUEST_HANDLE *handle)
{
  TTML_SUB_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"CAPPROC_DELIVER_EnableCaptionDelivery", "Entered"));

    /* EnableCaptionDelivery() will be called from PlayerStart(). there mutex is used. So no need to use here. */
//  (void)SYSTEMUTIL_THR_MutexLock(&s_mutex);
/*
  g_streamHandle  = streamHandle; //not used
  g_transfer_func = transfer_func; //not used
*/
  g_client_cookie = client_cookie;
  *handle = 1; /* Just put 1. It is not used */

//  (void)SYSTEMUTIL_THR_MutexUnlock(&s_mutex);

  TTML_SUB_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "CAPPROC_DELIVER_EnableCaptionDelivery", "Exit"));
  return CAPPRES_STATUS_OK;
}

SYSTEM_STATUS CAPPROC_DELIVER_DisableCaptionDelivery(CAPPROC_DELIVER_REQUEST_HANDLE tag)
{
  TTML_SUB_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"CAPPROC_DELIVER_DisableCaptionDelivery", "Entered"));

  /* DisableCaptionDelivery() will be called from PlayerStop(). there mutex is used. So no need to use here. */
 // (void)SYSTEMUTIL_THR_MutexLock(&s_mutex);

/*
  g_streamHandle  = 0; //not used
  g_transfer_func = NULL; //not used
*/
  g_client_cookie = 0;

  //(void)SYSTEMUTIL_THR_MutexUnlock(&s_mutex);

    TTML_SUB_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "CAPPROC_DELIVER_DisableCaptionDelivery", "Exit"));
  return CAPPRES_STATUS_OK;
}

/****************************************************************************
 *
 * Function Name: GetTTMLSubtScreenDimension()
 *
 * Description  : This is used to get the screen dimension for creating
 *                subtitle graphic object.
 *
 * Parameters   : *screen_width[OUT]  - screen width
 *                *screen_height[OUT] - screen height
 *
 * Returns      : None.
 *
 ***************************************************************************/
void GetTTMLSubtScreenDimension(uint32_t *screen_width, uint32_t *screen_height)
{
    USHORT curr_screen_width = 0;
    USHORT curr_screen_height = 0;

    TTML_SUB_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"GetTTMLSubtScreenDimension", "Entered"));

    GetSubtitleScreenDimension(&curr_screen_width, &curr_screen_height);

    if((NULL != screen_width) && (NULL != screen_height))
    {
        *screen_width = (uint32_t)curr_screen_width;
        *screen_height = (uint32_t)curr_screen_height;

        TTML_SUB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetTTMLSubtScreenDimension", "*screen_width = %d, *screen_height = %d", *screen_width, *screen_height));
    }

    TTML_SUB_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "GetTTMLSubtScreenDimension", "Exit"));
}

SYSTEM_STATUS GetTTMLSubStringWidth(char *SubtString, uint32_t SubtStringLen, uint32_t fontSize, bool isOutlined, int8_t OutlineThickness, uint32_t *subt_string_width)
{
    STATUS   status = NOT_OK;
    USHORT string_width = 0;
    SYSTEM_STATUS    ret_status = CAPPRES_STATUS_OK;

    TTML_SUB_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"GetTTMLSubStringWidth", "Entered"));

    status = GetSubStringWidth((unsigned char*)SubtString, (USHORT)SubtStringLen, fontSize, isOutlined, (UBYTE)OutlineThickness, &string_width);

    if((NULL != subt_string_width) && (status == OK))
    {
        *subt_string_width = (uint32_t)string_width;

        TTML_SUB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetTTMLSubStringWidth", "subt_string_width = %d", *subt_string_width));
    }
    else
    {
        ret_status = CAPPRES_STATUS_ERROR;
        TTML_SUB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetTTMLSubStringWidth", "ERROR GetSubStringWidth failed OR subt_string_width is NULL"));
    }

    TTML_SUB_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "GetTTMLSubStringWidth", "Exit"));
    return ret_status;
}

/*******************************************************************************
 *
 *  Function Name : TtmlPlayerStart
 *  Description   : An interface function for the Core to start TTML subtitle Player.
 *
 *  Parameters    : None.
 *  Changes       :
 *  Returns       : Nothing.
 *
 ******************************************************************************/
void TtmlPlayerStart ()
{
    SYSTEM_STATUS status;
    static CAPPRES_SUBT_TRACK_PlayerStartParamBag stPlayerStartParamBag;

    TTML_SUB_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"TtmlPlayerStart", "Entered"));

    (void)SYSTEMUTIL_THR_MutexLock(&s_mutex);

    g_display ->pageCreate       = Hori_SubtclientTTMLPageCreate;
    g_display ->pageDestroy      = Hori_SubtclientTTMLPageDestroy;
    g_display ->bitmapCreate     = Hori_SubtclientTTMLBitmapCreate;
    g_display ->pageSwapCurrent  = Hori_SubtclientTTMLPageSwapCurrent;
    g_display ->displayContext   = g_context;

    CAPPRES_SUBT_TRACK_PlayerStart_InitParamBag(&stPlayerStartParamBag);
    CAPPRES_SUBT_TRACK_PlayerStart_SetParamBagPixelFormat(&stPlayerStartParamBag, GFX_PIXEL_FORMAT_CLUT8);
    CAPPRES_SUBT_TRACK_PlayerStart_SetParamBagDisplayObj(&stPlayerStartParamBag, g_display);
    CAPPRES_SUBT_TRACK_PlayerStart_SetParamBagStreamType(&stPlayerStartParamBag, CAPPRES_SUBT_TRACK_STREAM_TYPE_TTML);

    /* Initialize the library */
    status = CAPPRES_SUBT_TRACK_Init ();
    if(!(SYSTEM_STATUS_IS_OK (status)))
    {
        TTML_SUB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"TtmlPlayerStart", "ERROR CAPPRES_SUBT_TRACK_Init() failed"));
    }
    else
    {

        /* Start the TTML Player */
        status = CAPPRES_SUBT_TRACK_PLAYER_Start(&g_horizontal_subt_player, &stPlayerStartParamBag);
        if(!(SYSTEM_STATUS_IS_OK (status)))
        {
            TTML_SUB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"TtmlPlayerStart", "### ERROR Can't Start the TTML subtitle player"));
        }
        else
        {
            TTML_SUB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"TtmlPlayerStart", "TTML subtitle Player started successfully!"));
        }
    }

    (void)SYSTEMUTIL_THR_MutexUnlock(&s_mutex);

    TTML_SUB_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "TtmlPlayerStart", "Exit"));
}

/*******************************************************************************
 *
 *  Function Name : TtmlPlayerStop
 *  Description   : An interface function for the Core to stop TTML Player.
 *
 *  Parameters    : None
 *  Changes       :
 *  Returns       : Nothing.
 *
 ******************************************************************************/
void TtmlPlayerStop ( void )
{
    TTML_SUB_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"TtmlPlayerStop", "Entered"));

    (void)SYSTEMUTIL_THR_MutexLock(&s_mutex);

    CAPPRES_SUBT_TRACK_PLAYER_Stop(g_horizontal_subt_player);
    g_horizontal_subt_player = NULL;
    CAPPRES_SUBT_TRACK_Term();
    g_client_cookie = 0;

    TTML_SUB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"TtmlPlayerStop", "TTML Player stopped successfully!"));

    (void)SYSTEMUTIL_THR_MutexUnlock(&s_mutex);

    TTML_SUB_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "TtmlPlayerStop", "Exit"));
}

/*******************************************************************************
 *
 *  Function Name : TtmlClearBuffer
 *  Description   : An interface function for the Core to reset TTML event manager and clear cappress buffer.
 *
 *  Parameters    : None
 *  Changes       :
 *  Returns       : Nothing.
 *
 ******************************************************************************/
void TtmlClearBuffer ( void )
{
    ClockValue stc = {0};
    UBYTE aPes;
    uint32_t data_len = 0;

    TTML_SUB_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"TtmlClearBuffer", "Entered"));

    (void)SYSTEMUTIL_THR_MutexLock(&s_mutex);

    /* signal cappress to stop display, reset the event manager and thus clear CWB array */
    TTML_SUB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"TtmlClearBuffer", "Going to clear cappress buffer, g_client_cookie = %d", g_client_cookie));

    CAPPRES_HORI_SUBT_DemuxCallback_p(&aPes, data_len, stc, g_client_cookie, CAPPROC_DELIVER_FLAG_RESET_OCCURRED); //2 ==> CAPPROC_DELIVER_FLAG_RESET_OCCURRED

    TTML_SUB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"TtmlClearBuffer", "After clearing cappress buffer, g_client_cookie = %d", g_client_cookie));

    (void)SYSTEMUTIL_THR_MutexUnlock(&s_mutex);

    TTML_SUB_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "TtmlClearBuffer", "Exit"));
}

/*******************************************************************************
 *
 *  Function Name : TtmlCallbackFromPESTask
 *  Description   : An interface API for sending the TTML PES data from PES task to TTML module.
 *
 *  Parameters    : UBYTE* IN : The start pointer of the PES data.
 *                  ULONG IN  : The length of the PES data received
 *  Changes       :
 *  Returns       : Nothing.
 *
 ******************************************************************************/
void TtmlCallbackFromPESTask(UBYTE*  aPes,ULONG data_len)
{
    PCR PCR_data_structure;
    UBYTE *PCR_data = PCR_data_structure.pcr_value;
    HDI_STATUS hdi_status;

    ClockValue stc = {0};

    TTML_SUB_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"TtmlCallbackFromPESTask", "Entered"));

    (void)SYSTEMUTIL_THR_MutexLock(&s_mutex);

    hdi_status = PesGetPcr(&PCR_data_structure);
    if (hdi_status == OK)
    {
        stc.high = (Int32) (PCR_data[4] & 0x01);

        stc.low = (Card32) ( (((ULONG)PCR_data[3]) << 24 )
                                | (((ULONG)PCR_data[2]) << 16 )
                                | (((ULONG)PCR_data[1]) << 8 )
                                | ((ULONG)PCR_data[0]));
    }

    /* send this pes data to player */
    //printf("\n%s:%s:%d: Passing PES data to CAPPRES: stc.high = 0x%x, stc.low = 0x%x, g_client_cookie = %d\n", __FILE__, __FUNCTION__, __LINE__, stc.high, stc.low,g_client_cookie);
    CAPPRES_HORI_SUBT_DemuxCallback_p(aPes, (uint32_t)(data_len), stc, g_client_cookie, CAPPROC_DELIVER_FLAG_NONE); //0 ==> CAPPROC_DELIVER_FLAG_NONE

    (void)SYSTEMUTIL_THR_MutexUnlock(&s_mutex);

    TTML_SUB_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "TtmlCallbackFromPESTask", "Exit"));
}
/*******************************************************************************
 *
 *  Function Name : TtmlPauseSubtitles
 *  Description   : An interface API to inform cappres whether to present or not the subtitles when PTS expires.
 *
 *  Parameters    :
 *        bool IN : flag which indicates whether to present or not the subtitles
 *  Changes       :
 *  Returns       : Nothing.
 *
 ******************************************************************************/
void TtmlPauseSubtitles(bool is_sub_paused)
{
    CAPPRES_Event   event;
    SYSTEM_STATUS               status    = CAPPRES_STATUS_OK;

    TTML_SUB_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"TtmlPauseSubtitles", "Entered"));

    TTML_SUB_DBG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE, "TtmlPauseSubtitles", "is_sub_paused: %d", is_sub_paused));

    if(TRUE == is_sub_paused)
    {
        event.type      =     (int)CAPPRES_HORI_PLAYER_EventStopSubtitles;
    }
    else
    {
        event.type      =     (int)CAPPRES_HORI_PLAYER_EventStartSubtitles;
    }

    status = TTML_IF_PostEvent(TTML_EV_QUEUE, &event);

    if(CAPPRES_STATUS_OK != status)
    {
        TTML_SUB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"TtmlPauseSubtitles", "ERROR Posting pause/resume event to TTML Task Failed"));
    }

    TTML_SUB_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "TtmlPauseSubtitles", "Exit"));
}

/*******************************************************************************
 *
 *  Function Name : TtmlUpdatePlaybackBufferedStatus
 *  Description   : An interface API to inform cappres about the player buffered status.
 *
 *  Parameters    :
 *        bool IN : flag which indicates whether the player is in underflow state
 *                  or has been recovered from underflow
 *  Changes       :
 *  Returns       : Nothing.
 *
 ******************************************************************************/
void TtmlUpdatePlaybackBufferedStatus (bool buffered_status)
{
    CAPPRES_Event   event;
    SYSTEM_STATUS   status    = CAPPRES_STATUS_OK;

    TTML_SUB_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"TtmlUpdatePlaybackBufferedStatus", "Entered"));

    TTML_SUB_DBG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE, "TtmlUpdatePlaybackBufferedStatus", "buffered_status: %d", buffered_status));

    if(TRUE == buffered_status)
    {
        event.type = (int)CAPPRES_HORI_PLAYER_EventHandleUnderflow;
    }
    else
    {
        event.type = (int)CAPPRES_HORI_PLAYER_EventHandleUnderflowRecovery;
    }

    status = TTML_IF_PostEvent(TTML_EV_QUEUE, &event);
    if(CAPPRES_STATUS_OK != status)
    {
        TTML_SUB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"TtmlUpdatePlaybackBufferedStatus", "ERROR Posting underflow/underflow recovery event to TTML Task Failed"));
    }

    TTML_SUB_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "TtmlUpdatePlaybackBufferedStatus", "Exit"));
}


/*******************************************************************************
 *
 *  Function Name : SetTtmlOSDAreaTag
 *  Description   : function to store the OSD area TAG locally.
 *
 *  Parameters    : TAG IN  : The osd area TAG
 *  Changes       :
 *  Returns       : Nothing.
 *
 ******************************************************************************/
void SetTtmlOSDAreaTag (TAG ttml_osd_tarea)
{
    g_ttml_osd_tarea = ttml_osd_tarea;
}

/*******************************************************************************
 *
 *  Function Name : GetTtmlOSDAreaTag
 *  Description   : function to get the OSD area tag stored locally
 *
 *  Parameters    : Nothing
 *  Changes       :
 *  Returns       : OSD area TAG.
 *
 ******************************************************************************/
TAG GetTtmlOSDAreaTag (void)
{
    return g_ttml_osd_tarea;
}

/********** TTML Memory Interfaces**********/

/*******************************************************************************
 *
 *  Function Name : TTML_IF_Malloc
 *  Description   : An interface function to allocate memory for the TTML decoder.
 *
 *  Parameters    : size_t IN : The size of memory required
 *  Changes       :
 *  Returns       : the start address of the allocated memory block.
 *
 ******************************************************************************/
void* TTML_IF_Malloc(size_t size)
{
    void *alloc_ptr;

    alloc_ptr = APIPseudoMalloc( size);
    if (NULL == alloc_ptr)
    {
     TTML_SUB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"TTML_IF_Malloc", "APIPseudoMalloc failed"));
    }
    else
    {
        /* initialize to zero */
        memset( alloc_ptr,0,size);
    }
    return alloc_ptr;
}

/*******************************************************************************
 *
 *  Function Name : TTML_IF_Realloc
 *  Description   : An interface function to re-allocate memory for the TTML decoder.
 *
 *  Parameters    : void * IN : the start address of the previously allocated block
 *                  size_t IN : the size to be allocated newly
 *  Changes       :
 *  Returns       : the start address of the newly allocated memory block.
 *
 ******************************************************************************/
void* TTML_IF_Realloc(void *ptr,size_t newsize)
{
    void *alloc_ptr;

    alloc_ptr = APIPseudoRealloc(ptr, newsize);

    if (NULL == alloc_ptr)
    {
     TTML_SUB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"TTML_IF_Realloc", "APIPseudoMalloc failed"));
    }
    else
    {
        /* initialize to zero */
        memset( alloc_ptr,0,newsize);
    }
    return alloc_ptr;
}

/*******************************************************************************
 *
 *  Function Name : TTML_IF_Free
 *  Description   : An interface function to de-allocate memory allocated by the TTML decoder.
 *
 *  Parameters    : void * IN : the start address of the allocated block
 *  Changes       :
 *  Returns       : Nothing.
 *
 ******************************************************************************/
void TTML_IF_Free(void *ptr)
{
    APIPseudoFree(ptr);
}

/*******************************************************************************
 *
 *  Function Name : TTML_IF_PostEvent
 *  Description   : An interface function for posting an event to the message queue
 *
 *  Parameters    : OS_EVENT * IN: the event queue to which the message to be posted
 *                  CAPPRES_Event * IN: a pointer to the event to be posted into the message queue
 *  Changes       :
 *  Returns       : SYSTEM_STATUS
 *
 ******************************************************************************/
SYSTEM_STATUS TTML_IF_PostEvent ( OS_EVENT *ev_queue, CAPPRES_Event* anEvent)
{
   OS_STATUS    status;
   SYSTEM_STATUS    ret_status = CAPPRES_STATUS_OK;

   status = OSQEasyPost (anEvent, sizeof(*anEvent), ev_queue,
                    OSGetTaskID(), TTML_TASK, (ULONG)anEvent->type);
    if (OK != status )
    {
          TTML_SUB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"TTML_IFPostEvent", "Couldn't Post the message\n"));
          ret_status = CAPPRES_STATUS_ERROR;
    }
    return ret_status;
}

/*******************************************************************************
 *
 *  Function Name : TTML_IF_GetEvent
 *  Description   : An interface function for getting an event from the message queue
 *
 *  Parameters    : OS_EVENT * IN: the event queue from which the messaea to be received
 *                  CAPPRES_Event * OUT: a pointer to the event received from the queue
 *  Changes       :
 *  Returns       : SYSTEM_STATUS
 *
 ******************************************************************************/
SYSTEM_STATUS TTML_IF_GetEvent( OS_EVENT *ev_queue, CAPPRES_Event* anEvent)
{
    OSMsg *msg;
    UBYTE error;
    SYSTEM_STATUS status = CAPPRES_STATUS_OK;

    msg = OSQPend(ev_queue,OS_NO_TIMEOUT, &error);
    if (OS_NO_ERR != error)
    {
       status = CAPPRES_STATUS_ERROR;
    }
    else
    {
      memcpy(anEvent, msg->msg_pl, sizeof(CAPPRES_Event));
      OSFreeMsgBuffer(msg);
    }
    return status;
}

/*******************************************************************************
 *
 *  Function Name : pes_get_pts
 *  Description   : It gets the PTS data from the given PES packet. The implementation is taken from the french driver code.
 *
 * Parameters     : const unsigned char*  IN: start address of the PES packet
 *                  size_t                IN: size of the PES packet
 *                  size_t             * OUT: the high word (32 bit) of the PTS data
 *                  size_t             * OUT: the low word (32 bit) of the PTS data
 *  Returns       : int
 *
 ******************************************************************************/
CAPPRES_APIDEF(int)
pes_get_pts( const unsigned char*  pes_packet,
             size_t                pes_packet_len,
             size_t               *aPTS_hi,
             size_t               *aPTS_lo )
{
  const unsigned char*  p = pes_packet + 6;

  *aPTS_hi = (size_t)INVALID_SYNC_PTS;
  *aPTS_lo = (size_t)INVALID_SYNC_PTS;

 /*
  *  technical note on encoding PTS in PES packets
  *
  *  if we write the PTS as:
 *
  *    PTS.hi = 0000000000000000000000000000000a
  *    PTS.lo = bbbbbbbbccccccccddddddddeeeeeeee
 *
  *  p[3] = ....abb.
  *  p[4] = bbbbbbcc
  *  p[5] = ccccccd.
  *  p[6] = ddddddde
  *  p[7] = eeeeeee.
 *
  */

  if ( pes_packet_len < (size_t)9 )
    {goto BadPacket;}

  if ( p[1] & (unsigned char)0x80 )
{

    if ( p[2] < (unsigned char)5 )
      {goto BadPacket;}

    *aPTS_hi = ((size_t) p[3] & (size_t)8) >> 3;

    *aPTS_lo = ( ((size_t)(p[3] & (unsigned int)0x06) << 29) |
                 ((size_t) p[4]         << 22) |
                 ((size_t)(p[5] & (unsigned int)0xFE) << 14) |
                 ((size_t) p[6]         <<  7) |
                 ((size_t)(p[7] & (unsigned int)0xFE) >>  1) );
  }
  return 0;

BadPacket:
  return -1;
}

SYSTEM_STATUS TTML_IF_HasEvents( OS_EVENT *ev_queue, bool* has_events)
{
    OS_STATUS ret = NOT_OK;
    SYSTEM_STATUS ret_status = CAPPRES_STATUS_ERROR;
    UBYTE event_count;

    ret = OSQGetQueueEntryCount(ev_queue, &event_count);

    if (OS_NO_ERR == ret)
    {
        if (event_count  != 0)
        {
            *has_events = TRUE;
        }
        else
        {
            *has_events = FALSE;
        }

        ret_status = CAPPRES_STATUS_OK;
    }

    return ret_status;
}

STATUS GetSegmentTimelineFromPts(Int64 pesPTS, Int64 *seg_start_time)
{
    return ActionGetTtmlSegTimeline(pesPTS,seg_start_time);
}
