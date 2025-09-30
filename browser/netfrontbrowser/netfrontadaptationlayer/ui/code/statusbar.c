#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "type.h"
#include "hditype.h"
#if API >= 40
#include "xtvtypes.h"
#endif

#include "apitype.h"
#include "apigui.h"
#include "api_cmm.h"
#include "apitype.h"
#include "device.h"
#include "apisvm.h"
#include "apisienq.h"

#include "appmgr.h"
#include "davinciapi.h"
#include "api_dvci.h"

#include "nfengine_intf.h"
#include "nfengine_inc.h"


#include "netappdef.h"
#include "netfunctdec.h"
#include "netfrontui.h"

#include "netfrontdebug.h"

#ifdef ENABLE_STATUS_BAR

#define STATUS_BAR_OUTLINE      (0XFF2F4F4F)
#define STATUS_BAR_BACKGROUND   (0XFFC0C0C0)
#define STATUS_BAR_FONT_SIZE    (14)
#define STATUS_BAR_URL_LEN      (64)

static DavinciCanvas*   f_status_bar_canvas_on = NULL;
static DavinciCanvas*   f_status_bar_canvas_dy = NULL;
static slim_int         f_loading_state = 0;
static slim_int         f_percentage = 50;
static slim_char        f_panel_url[STATUS_BAR_URL_LEN + 1] = {0};
static DavinciFont*     f_status_bar_font = NULL;


extern USHORT APPBASE_Itoa(ULONG,UBYTE *,UBYTE);

void RefreshStatusBar(void)
{
    LONG width = 0;
    LONG height = 0;

    APIDavinci_GetRealCanvasDimensions(f_status_bar_canvas_on, &width, &height);
    APIDavinci_Blit(f_status_bar_canvas_on, 0, 0, width, height,
                    f_status_bar_canvas_dy, 0, 0, width, height,
                    0, 1);

    APIDavinci_DrawText(f_status_bar_canvas_on, f_panel_url, 50, 3);

    if (f_percentage < 100)
    {
        slim_char percentage_str[8] = {0};

        /* KRS - Temprovary - Need to remove since dependency on AppEngine */
        APPBASE_Itoa((ULONG)f_percentage, (UBYTE *)&percentage_str, 10);
        percentage_str[strlen(percentage_str)] = 37; /* "%" symbol */

        APIDavinci_DrawText(f_status_bar_canvas_on, "Loading...", 550, 3);
        APIDavinci_DrawText(f_status_bar_canvas_on, percentage_str, 630, 3);
    }
    else
    {
        APIDavinci_DrawText(f_status_bar_canvas_on, "Done", 550, 3);
    }
}


void CreateStatusBar(slim_int x, slim_int y, slim_int width, slim_int height)
{

    APIDavinci_CreateFont("Arial", STATUS_BAR_FONT_SIZE, &f_status_bar_font);

    APIDavinci_CreateCanvas("VISIBLE_SCREEN", x, y, width, height, &f_status_bar_canvas_on);
    APIDavinci_CreateCanvas("DYNAMIC_MEMORY", 0, 0, width, height, &f_status_bar_canvas_dy);

    APIDavinci_SetBrushColorRGBA(f_status_bar_canvas_dy, STATUS_BAR_BACKGROUND);
    APIDavinci_FillRect(f_status_bar_canvas_dy, 0, 0, width, height);

    APIDavinci_SetGraphicColorRGBA(f_status_bar_canvas_dy, STATUS_BAR_OUTLINE);
    APIDavinci_SetLineWidth(f_status_bar_canvas_dy, 3);
    APIDavinci_DrawRect(f_status_bar_canvas_dy, 0, 0, width, height);

    APIDavinci_SetFont(f_status_bar_canvas_on, f_status_bar_font);

    APIDavinci_Blit(f_status_bar_canvas_on, 0, 0, width, height,
                    f_status_bar_canvas_dy, 0, 0, width, height,
                    0, 1);

    APIDavinci_SetTextColorRGBA(f_status_bar_canvas_on, 0xff000000);

    RefreshStatusBar();
}

void RemoveStatusBar(void)
{
    if (f_status_bar_canvas_on != NULL)
        APIDavinci_DestroyCanvas(&f_status_bar_canvas_on);

    if (f_status_bar_canvas_dy != NULL)
        APIDavinci_DestroyCanvas(&f_status_bar_canvas_dy);

    if (f_status_bar_font != NULL)
        APIDavinci_DestroyFont(&f_status_bar_font);

    f_status_bar_canvas_on = NULL;
    f_status_bar_canvas_dy = NULL;
    f_status_bar_font = NULL;
}

void StatusBarLoadingStatus(slim_int loading_state)
{
    f_loading_state = loading_state;
    RefreshStatusBar();
}
void StatusBarSetURL(void)
{
    if ((f_hezpanel != NULL) && (NetfrontInit_GetStatus() == NETFRONT_BROWSER_WORKING))
    {
        TString      out_str;
        TBrowser*       browser         = NF_ENGINE_API_Front_getBrowser(nfc.engine_instance.appEzFront);
        TBrowserWindow* browser_window  = NF_ENGINE_API_Panel_getBrowserWindow(f_hezpanel);
        TBrowserPane*   browser_pane    = TBrowserWindow_RootPane(browser_window);

        TBrowser_PaneMakeURLReadableString(browser, browser_pane, TBrowserPane_InternalCharSet(browser_pane),
                                            SLIM_URL_READABLE_DEFAULT_NOIDN, &out_str);

        if (out_str != NULL)
        {
            memset(f_panel_url, 0, STATUS_BAR_URL_LEN + 1);
            strncpy(f_panel_url, TString_Lock(out_str), STATUS_BAR_URL_LEN);
            TString_Unlock(out_str);
        }

        RefreshStatusBar();
    }

}


void StatusBarSetPercentage(slim_int percentage)
{
    f_percentage = percentage;
    RefreshStatusBar();
}

#endif /*ENABLE_STATUS_BAR*/


