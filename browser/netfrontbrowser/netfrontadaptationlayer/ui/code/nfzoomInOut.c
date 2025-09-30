
/*****************************************************************************
*  Copyright (c) 2000  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  Netfront Browser
*  Task/Module Name    :  Netfront Zoom -In/Out
*  File Name           :  nfzoomInOut.c
*  Author              :  vinodm
*
*  Description         :
*
******************************************************************************
*
*TO INFO : this is using EZBFront_onPaintRect
*
******************************************************************************/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stddef.h>

#include "type.h"
#include "device.h"
#if API >= 40
#include "xtvtypes.h"
#endif
#include "hditype.h"
#include "apitype.h"
#include "apigui.h"
#include "api_cmm.h"
#include "device.h"
#include "apisvm.h"
#include "apisienq.h"
#include "apiofs.h"
#include "apiinit.h"
#include "apicagen.h"
#include "apicaprv.h"
#include "apievent.h"
#include "apigfx.h"

#include "appmgr.h"
#include "api_dvci.h"
#include "api_ieng.h"

#include "appevent.h"
#include "dialogUI.h"
#include "nfengine_intf.h"
#include "nfengine_inc.h"


#include "netappdef.h"
#include "apigui32.h"
#include "nfzoomInOut.h"



#ifdef ENABLE_CONTEXTUAL_ZOOM

#define ZOOM_IMAGE_COR_X           (5 + NF_PANEL_XPOS)
#define ZOOM_IMAGE_COR_Y           (5 + NF_PANEL_YPOS)
#define ZOOM_IMAGE_MOVE_COR_X      (50)
#define ZOOM_IMAGE_MOVE_COR_Y      (50)

#define ZOOM_INDEX_NORMAL          (2)
/*Panel scroll amount and image scroll amount should same*/
#define PANE_SCROLL_AMOUNT_HORIZONTAL (ZOOM_IMAGE_MOVE_COR_X)
#define PANE_SCROLL_AMOUNT_VERTICAL   (ZOOM_IMAGE_MOVE_COR_Y)

#define WEB_PAGE_DONE    (100)




static STATUS DispalyZoomInOutImageToOnscreen(int srcX,int srcY,int destX,int destY);
static STATUS handleRightKey(void);
static STATUS handleLeftKey(void);
static STATUS handleDownKey(void);
static STATUS handleUpKey(void);
static STATUS handleSelectKey(void);
static STATUS DestroyContextualZoomResource(void);


static void   Zoom(slim_int zoom_level);
static void   zoomPanel(void);
static void   doScrollVerification(void);
static void   adjustScrolling(LONG tar_x,LONG tar_y);


static DavinciCanvas *f_zoomInOutImg   = NULL;


static int   f_zoomInOutHeight = 0;
static int   f_zoomInOutWidth  = 0;

static int   f_zoomImgXpos     = ZOOM_IMAGE_COR_X;
static int   f_zoomImgYpos     = ZOOM_IMAGE_COR_Y;
static int   f_zoomLevel       = ZOOM_INDEX_NORMAL;

static int   f_scroll_x        = 0;
static int   f_scroll_y        = 0;


static BOOLEAN  f_zoom          = TRUE;
static BOOLEAN  f_isBrowserZoom = FALSE;
static BOOLEAN  f_isSelectAllow = TRUE;
static BOOLEAN  f_isShowIcon    = TRUE;

/*Virtual Onscreen area tag and canvas*/
static OSDAREA       f_osd_area      = { NF_PANEL_XPOS, NF_PANEL_YPOS, NF_PANEL_SD_WIDTH, NF_PANEL_SD_HEIGHT, NULL /* Palette should not be changed, so passing NULL*/, TWO_FIVE_SIX_COLOURS } ;
static TAG           f_tag           = 0;
static DavinciCanvas *f_vonScreen    = NULL;

/*Page loading percentage*/
static slim_int f_percent = 0;

/*Zoom Ratio*/
static slim_int f_zoom_ratios[] = {50, 75, 100, 125, 150, 175}; /* Supported ZOOM ratios mentioned in the document */



static int   f_DocWidth  = 0;
static int   f_DocHeight = 0;
static TRect f_view_r    = {0};




BOOLEAN GetBrowserZoomEnable(void)
{
    return f_isBrowserZoom ;
}

/*****************************************************************************
*
* Function Name :   ShowZoomInOutImage
* Description   :   Display the Zoom icon
* Parameters    :   zoom type
* Changes       :
* Returns       :   OK :  if successful
*
*****************************************************************************/
STATUS ShowZoomInOutImage(ZOOM_TYPE zType)
{
    STATUS status  = ERROR;
    UBYTE *imgData = NULL;
    ULONG *imgLen  = 0;

    if(zType == ZOOM_TYPE_IN)
    {
        f_zoom  = TRUE;
        imgData = NetfrontGetZoomInImage();
        imgLen  = ZOOM_IN_IMAGE_SIZE;
    }
    else
    {
        f_zoom  = FALSE;
        imgData = NetfrontGetZoomOutImage();
        imgLen  = ZOOM_OUT_IMAGE_SIZE;
    }
    if(f_percent == WEB_PAGE_DONE)
    {
        USHORT input_resolution = 0;
        USHORT width = NF_PANEL_SD_WIDTH, height = NF_PANEL_SD_HEIGHT;
        APIDavinci_GetInputResolution(&input_resolution);
        if(input_resolution == DR_1280X720P )
        {
            width             = NF_PANEL_HD_WIDTH;
            height            = NF_PANEL_HD_HEIGHT;
            f_osd_area.width  = width;
            f_osd_area.height = height;
        }


        status   = APIRequestArea(&f_osd_area, &f_tag, DV_AREA_TYPE_VIRTUAL_ON);
        status  |= APIDavinci_CreateCanvasFromImageData("DYNAMIC_MEMORY",imgData, imgLen, &f_zoomInOutImg);
        status  |= APIDavinci_CreateCanvas((UBYTE *)"VIRTUAL_ONSCREEN", 0,0, width, height, &f_vonScreen);
        status  |= APIShowArea(f_tag, TRUE);

        if(status == OK)
        {
            status = APIDavinci_GetRealCanvasDimensions(f_zoomInOutImg,&f_zoomInOutWidth,&f_zoomInOutHeight);
            if(status == OK)
            {
                f_zoomImgXpos   = ZOOM_IMAGE_COR_X;
                f_zoomImgYpos   = ZOOM_IMAGE_COR_Y;

                status = DispalyZoomInOutImageToOnscreen(0,0,ZOOM_IMAGE_COR_X,ZOOM_IMAGE_COR_Y);
                if(status == OK)
                {
                    NF_ENGINE_DATA_TYPE_SPanel* ipanel = NULL;
                    TBrowserPane* pane = NULL;

                    ipanel = (NF_ENGINE_DATA_TYPE_SPanel *)slim_handle_lock(f_hezpanel);
                    pane = TBrowserWindow_RootPane(ipanel->bw);

                    f_isBrowserZoom = TRUE;
                    f_isSelectAllow = TRUE;



                    f_isShowIcon    = TRUE;
                    f_scroll_x      = 0;
                    f_scroll_y      = 0;
                    TBrowserWindow_SetFocusX(TBrowserPane_BrowserWindow(pane), pane, slim_nil, 0, 0, SLIM_FLAG_NONE);
                    doScrollVerification();

                }
                else
                {
                    APIDavinci_DestroyCanvas(&f_zoomInOutImg);
                    f_zoomInOutImg = NULL;
                }

            }
            else
            {
                APIDavinci_DestroyCanvas(&f_zoomInOutImg);
                f_zoomInOutImg = NULL;
            }
        }
    }

    return status;
}

/*****************************************************************************
*
* Function Name :   ZoomInOutKeyHandler
* Description   :   handle the key event once zoom Icon is displayed on view port
* Parameters    :   ULONG : event
*                   void * : payload
* Changes       :
* Returns       :   OK :  if consume the event
*
*****************************************************************************/
STATUS ZoomInOutKeyHandler(ULONG event, void *payload)
{
    STATUS status = STATUS_DEFER_DEFAULT;

    switch(event)
    {

        case EV_IR_KEY_LEFT:
            status = handleLeftKey();
        break;
        case EV_IR_KEY_RIGHT:
             status = handleRightKey();
        break;
        case EV_IR_KEY_UP:
            status = handleUpKey();
        break;
        case EV_IR_KEY_DOWN:
            status = handleDownKey();
        break;
        case EV_IR_KEY_SELECT:
            status = handleSelectKey();
        break;
        case EV_IR_KEY_CANCEL:
            status = NFZOOMINOUT_Finalize();
        break;
        case EV_IR_KEY_ZERO:
        case EV_IR_KEY_ONE:
        case EV_IR_KEY_TWO:
        case EV_IR_KEY_THREE:
        case EV_IR_KEY_FOUR:
        case EV_IR_KEY_FIVE:
        case EV_IR_KEY_SIX:
        case EV_IR_KEY_SEVEN:
        case EV_IR_KEY_EIGHT:
        case EV_IR_KEY_NINE:
             status = OK;

    }
    if(status != OK)
    {
      NFZOOMINOUT_Finalize();
    }
    return status;

}

/*****************************************************************************
*
* Function Name :   PanelZoomLoadSetPercentage
* Description   :   Set the percentage
* Parameters    :   slim_int : percentage
*
* Changes       :
* Returns       :   void
*
*****************************************************************************/

void PanelZoomLoadSetPercentage(slim_int percentage)
{
    f_percent = percentage;
}

/*****************************************************************************
*
* Function Name :   PanelZoomSetShowIcon
* Description   :   set the info of page i.e. page making has been done fron NF3 engine
* Parameters    :   BOOLEAN : zoom icon can be dispalyed now
*
* Changes       :
* Returns       :   void
*
*****************************************************************************/
void PanelZoomSetShowIcon(BOOLEAN showIcon)
{
    f_isShowIcon = showIcon;
}


/*****************************************************************************
*
* Function Name :   adjustScrolling
* Description   :   Scroll page to bring the zoom area into view port rectangle
* Parameters    :   int tar_x : target x co-ordinate that need to bring into view port area
*                   int tar_y : target y co-ordinate that need to bring into view port area
* Changes       :
* Returns       :   void
*
*****************************************************************************/


static void adjustScrolling(LONG tar_x,LONG tar_y)
{

    LONG tmpx =0, tmpy=0;
    NF_ENGINE_DATA_TYPE_SPanel* ipanel;
    TBrowserPane* pane;
    LONG dx =0,dy =0;

    ipanel = (NF_ENGINE_DATA_TYPE_SPanel *)slim_handle_lock(f_hezpanel);
    pane = TBrowserWindow_RootPane(ipanel->bw);
    slim_handle_unlock(f_hezpanel);

    TBrowserWindow_SetFocusX(TBrowserPane_BrowserWindow(pane), pane, slim_nil, 0, 0, SLIM_FLAG_NONE);
    tmpy = pane->fPageLayout.fDisplayTop + f_view_r.fHeight;
    tmpx = pane->fPageLayout.fDisplayLeft + f_view_r.fWidth;

    if(tar_x < pane->fPageLayout.fDisplayLeft || tar_x > tmpx)
    {
        if(tar_x < 0)
        {
            tar_x = 0;
        }

        if(tar_x >=0 && tar_x < pane->fPageLayout.fDisplayLeft)
        {
            dx = tar_x - pane->fPageLayout.fDisplayLeft ;
        }
        else if(tar_x >= pane->fPageLayout.fDisplayLeft && tar_x <= (pane->fPageLayout.fDisplayLeft + f_view_r.fWidth))
        {
            dx = 0;
        }
        else
        {
            dx = tar_x - tmpx ;
        }
    }

    if(tar_y < pane->fPageLayout.fDisplayTop || tar_y > tmpy)
    {
        if(tar_y < 0)
        {
            tar_x = 0;
        }

        if(tar_y >= 0 && tar_y < pane->fPageLayout.fDisplayTop)
        {
            dy = tar_y - pane->fPageLayout.fDisplayTop ;
        }
        else if(tar_y >= pane->fPageLayout.fDisplayTop && tar_y <= (pane->fPageLayout.fDisplayTop + f_view_r.fHeight))
        {
            dy = 0;
        }
        else
        {
            dy = tar_y - tmpy ;
        }
    }

    NF_ENGINE_API_Panel_scrollBy(NetfrontPanel_GetContentPanel(), dx, dy);
    doScrollVerification();
}


/*****************************************************************************
*
* Function Name :   ContextualZoomScrollPane
* Description   :   scroll the Panel to reach at zoom location
*
* Parameters    :   void
*
* Changes       :
* Returns       :   void
*
*****************************************************************************/

void ContextualZoomScrollPane(void)
{
    LONG x = 0, y = 0;


    if(f_isBrowserZoom == TRUE && f_percent == WEB_PAGE_DONE)
    {
        x = (f_scroll_x * f_zoom_ratios[f_zoomLevel]) / f_zoom_ratios[ ZOOM_INDEX_NORMAL];
        y = (f_scroll_y * f_zoom_ratios[f_zoomLevel]) / f_zoom_ratios[ ZOOM_INDEX_NORMAL];
        adjustScrolling(x, y);
    }

}

/*****************************************************************************
*
* Function Name :   DispalyZoomInOutImageToOnscreen
* Description   :   display the zoom icon at perticuler cordinate
*
* Parameters    :   source & destination co-ordinate
*                   int srcX  : source X co-odinate
*                   int srcY  : source Y co-odinate
*                   int destX : destination X co-odinate
*                   int destY : destination Y co-odinate
*
* Changes       :
* Returns       :   void
*
*****************************************************************************/


static STATUS DispalyZoomInOutImageToOnscreen(int srcX,int srcY,int destX,int destY)
{
    STATUS status = ERROR;
    APIClearArea(f_tag, 0);
    APIShowArea(f_tag, TRUE);
    status = APIDavinci_Blit(f_vonScreen, destX, destY,
                             destX + f_zoomInOutWidth,destY + f_zoomInOutHeight,
                             f_zoomInOutImg, srcX, srcY,
                             srcX + f_zoomInOutWidth,srcY + f_zoomInOutHeight,
                             0,
                             0);

    return status;
}

/*****************************************************************************
*
* Function Name :   doScrollVerification
* Description   :   Calculate location (x,y) of data  into document.
*
* Parameters    :   void
*
* Changes       :
* Returns       :   void
*
*****************************************************************************/

static void doScrollVerification(void)
{
    NF_ENGINE_DATA_TYPE_SPanel* ipanel = NULL;
    TBrowserPane* pane = NULL;
    TRect view_r = {0};

    ipanel = (NF_ENGINE_DATA_TYPE_SPanel *)slim_handle_lock(f_hezpanel);
    pane = TBrowserWindow_RootPane(ipanel->bw);
    TBrowserPane_WindowViewRect(pane, &view_r);
    TBrowserPane_WindowViewRect(pane, &f_view_r);

    f_DocWidth = pane->fPageLayout.fDocumentWidth;
    f_DocHeight= pane->fPageLayout.fDocumentHeight;

    f_scroll_y = pane->fPageLayout.fDisplayTop + f_zoomImgYpos;
    f_scroll_x = pane->fPageLayout.fDisplayLeft + f_zoomImgXpos;

    slim_handle_unlock(f_hezpanel);

}


/*****************************************************************************
*
* Function Name :   handleRightKey
* Description   :   perform right key action
*
* Parameters    :   void
*
* Changes       :
* Returns       :   STATUS
*
*****************************************************************************/

static STATUS handleRightKey(void)
{

    STATUS status = ERROR;
    BOOLEAN addSrAmt = TRUE;
    if((f_zoomImgXpos + f_zoomInOutWidth) < f_view_r.fWidth)
    {

        f_zoomImgXpos += ZOOM_IMAGE_MOVE_COR_X;
        f_scroll_x    += PANE_SCROLL_AMOUNT_HORIZONTAL;
        addSrAmt       = FALSE;
    }

    if((f_zoomImgXpos + f_zoomInOutWidth) >= f_view_r.fWidth)
    {
        f_zoomImgXpos = f_view_r.fWidth - f_zoomInOutWidth ;
        if(f_scroll_x < f_DocWidth)
        {
            if(addSrAmt == TRUE)
            {
                f_scroll_x += PANE_SCROLL_AMOUNT_HORIZONTAL;
            }

        }
        else
        {
            f_scroll_x = f_DocWidth;

        }
        APIEnableVideoPlane(FALSE);
        NF_ENGINE_API_Panel_scrollBy(NetfrontPanel_GetContentPanel(), PANE_SCROLL_AMOUNT_HORIZONTAL, 0);
        doScrollVerification();
        VideoWindow_RestoreState();

    }

    status = DispalyZoomInOutImageToOnscreen(0, 0, f_zoomImgXpos, f_zoomImgYpos);
    return status;
}


/*****************************************************************************
*
* Function Name :   handleLeftKey
* Description   :   perform left key action
*
* Parameters    :   void
*
* Changes       :
* Returns       :   STATUS
*
*****************************************************************************/

static STATUS handleLeftKey(void)
{
    STATUS status    = ERROR;
    BOOLEAN redSrAmt = TRUE;

    if((f_zoomImgXpos + f_zoomInOutWidth) > f_view_r.fX)
    {
        f_zoomImgXpos   -= ZOOM_IMAGE_MOVE_COR_X;
        f_scroll_x      -= PANE_SCROLL_AMOUNT_HORIZONTAL;
        if(f_scroll_x < 0 )
        {
            f_scroll_x = 0;
        }
        redSrAmt         = FALSE;
    }
    if(f_zoomImgXpos <= f_view_r.fX)
    {
        f_zoomImgXpos = f_view_r.fX;
        if(f_scroll_x >= f_view_r.fX)
        {
            if(redSrAmt == TRUE)
            {
                f_scroll_x  -= PANE_SCROLL_AMOUNT_HORIZONTAL;
            }
            if(f_scroll_x <= f_view_r.fX)
            {
                f_scroll_x = f_view_r.fX;
            }

            APIEnableVideoPlane(FALSE);
            NF_ENGINE_API_Panel_scrollBy(NetfrontPanel_GetContentPanel(), -PANE_SCROLL_AMOUNT_HORIZONTAL, 0);

            doScrollVerification();
            VideoWindow_RestoreState();
        }

    }

    status = DispalyZoomInOutImageToOnscreen(0, 0, f_zoomImgXpos, f_zoomImgYpos);
    return status;
}

/*****************************************************************************
*
* Function Name :   handleDownKey
* Description   :   perform down key action
*
* Parameters    :   void
*
* Changes       :
* Returns       :   STATUS
*
*****************************************************************************/

static STATUS handleDownKey(void)
{
    STATUS status    = ERROR;
    BOOLEAN addSrAmt = TRUE;
    if((f_zoomImgYpos + f_zoomInOutHeight) < f_view_r.fHeight)
    {
        f_zoomImgYpos += ZOOM_IMAGE_MOVE_COR_Y;
        f_scroll_y    += PANE_SCROLL_AMOUNT_VERTICAL;
        addSrAmt       = FALSE;
    }
    if((f_zoomImgYpos + f_zoomInOutHeight) >= f_view_r.fHeight)
    {
        f_zoomImgYpos = f_view_r.fHeight - f_zoomInOutHeight;//NF_PANEL_SD_HEIGHT + NF_PANEL_YPOS - f_zoomInOutHeight;
        if(f_scroll_y < f_DocHeight)
        {
            if(addSrAmt == TRUE)
            {
                f_scroll_y += PANE_SCROLL_AMOUNT_VERTICAL;
            }
        }
        else
        {
            f_scroll_y = f_DocHeight;
        }

        APIEnableVideoPlane(FALSE);
        NF_ENGINE_API_Panel_scrollBy(NetfrontPanel_GetContentPanel(), 0, PANE_SCROLL_AMOUNT_VERTICAL);

        doScrollVerification();
        VideoWindow_RestoreState();
    }

    status = DispalyZoomInOutImageToOnscreen(0, 0, f_zoomImgXpos, f_zoomImgYpos);
    return status;
}

/*****************************************************************************
*
* Function Name :   handleUpKey
* Description   :   perform up key action
*
* Parameters    :   void
*
* Changes       :
* Returns       :   STATUS
*
*****************************************************************************/

static STATUS handleUpKey(void)
{
    STATUS  status   = ERROR;
    BOOLEAN redSrAmt = TRUE;
    if(f_zoomImgYpos > f_view_r.fY)
    {
        f_zoomImgYpos  -= ZOOM_IMAGE_MOVE_COR_Y;
        f_scroll_y     -= PANE_SCROLL_AMOUNT_VERTICAL;
        if(f_scroll_y < 0)
        {
            f_scroll_y = 0;
        }
        redSrAmt        = FALSE;
    }

    if(f_zoomImgYpos <= f_view_r.fY)
    {
        f_zoomImgYpos = f_view_r.fY;
        if(f_scroll_y >= f_view_r.fY)
        {
            if(redSrAmt == TRUE)
            {
                f_scroll_y -= PANE_SCROLL_AMOUNT_VERTICAL;
            }
            if(f_scroll_y <= f_view_r.fY)
            {
                f_scroll_y = 0;
            }

            APIEnableVideoPlane(FALSE);
            NF_ENGINE_API_Panel_scrollBy(NetfrontPanel_GetContentPanel(), 0, -PANE_SCROLL_AMOUNT_VERTICAL);
            doScrollVerification();
            VideoWindow_RestoreState();
        }

    }


    status = DispalyZoomInOutImageToOnscreen(0, 0, f_zoomImgXpos, f_zoomImgYpos);
    return status;

}

/*****************************************************************************
*
* Function Name :   handleSelectKey
* Description   :   perform select key action
*
* Parameters    :   void
*
* Changes       :
* Returns       :   STATUS
*
*****************************************************************************/


static STATUS handleSelectKey(void)
{
    STATUS status = OK;
    if(f_isSelectAllow == TRUE )
    {

        f_isShowIcon  = FALSE;
        zoomPanel();

    }

    return status;
}

/*****************************************************************************
*
* Function Name :   Zoom
* Description   :   zoom-in/out the Panel
*
* Parameters    :   slim_int : index of zoom ratio
*
* Changes       :
* Returns       :   void
*
*****************************************************************************/

static void Zoom(slim_int zoom_level)
{
    doScrollVerification();
    NF_ENGINE_API_Panel_setMag(f_hezpanel, f_zoom_ratios[zoom_level], 100);
}

/*****************************************************************************
*
* Function Name :   zoomPanel
* Description   :   maintain the index of zoom In/Out index of Panel
*
* Parameters    :   void
* Changes       :
* Returns       :   void
*
*****************************************************************************/

static void zoomPanel(void)
{

    if(f_zoom == TRUE)
    {
        if(f_zoomLevel < 5)
        {
            f_zoomLevel++;
            Zoom(f_zoomLevel);
        }
        if(f_zoomLevel >= 5)
        {
            f_isSelectAllow = FALSE;
            f_zoomLevel = 5;
        }

    }
    else
    {
        if(f_zoomLevel > 0)
        {
            f_zoomLevel--;
            Zoom(f_zoomLevel);
        }
        if(f_zoomLevel <= 0)
        {
            f_isSelectAllow = FALSE;
            f_zoomLevel = 0;
        }
    }
}

static STATUS DestroyContextualZoomResource(void)
{
    STATUS status = OK;
    f_zoom = TRUE;
    f_isBrowserZoom = FALSE;
    APIDavinci_DestroyCanvas(&f_vonScreen);
    APIFreeOSDArea(f_tag);
    if(f_zoomInOutImg != NULL)
    {
        APIDavinci_DestroyCanvas(&f_zoomInOutImg);
        f_zoomInOutImg = NULL;
    }
    return status;
}

STATUS	NFZOOMINOUT_Finalize(void)
{
	STATUS	status = STATUS_DEFER_DEFAULT;
	
	if ( TRUE == GetBrowserZoomEnable())
	{	
		status	=	DestroyContextualZoomResource();
	}	
	return status;
}
#endif /*end of ENABLE_CONTEXTUAL_ZOOM */
