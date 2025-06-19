/******************************************************************************
*           Copyright (c) 2009       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  AppEngine                                           *
*  Task/Module Name    :                                                      *
*  File Name           :  frontpanel.c                                        *
*  Author              :  nitinr/Kalyanasundaram G                                   *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with front panel display          *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*                                                                             *
******************************************************************************/

/* API includes */
#include "type.h"
#include "device.h"
#include "xtv1_037.h"

#include "apitype.h"
#include "apigui.h"
#include "apisvm.h"

#include "apisienq.h"

/* AppEngine includes */
#include "memcfg.h"
#include "appbase.h"
#include "frontpanel.h"
#include "vfdfrontpanel.h"
#include "sevensegmentdisplay.h"
#include "ledfrontpanel.h"

#include "api_ffs.h"
#include "memcfg.h"

#include "locator.h"
#include "psclite_nvram.h"
#include "storage_api.h"

#include "apiprov.h"
#include "apiinit.h"
#include "apiofs.h"
#include "client_cfg.h"
#include "applog.h"

#if (defined _DEBUG || defined WIN32)
    #define EPGE_DBG(params) EPGE_FRONT_PANEL_DBG(params)
#else
    #define EPGE_DBG(params)
#endif


static FRONT_PANEL_FP f_front_panel_fp[MAX_FRONT_PANEL_TYPE];

/* Initialize the front panel function pointers */
void FrontPanel_Init(void)
{
    STATUS status = ERROR;
    DISPLAY_ITEM_INFO display_info = {0};
    EPGE_ENTRY_DBG((" DisplayController_Init "));

#ifdef FEATURE_VFD_FRONTPANEL
    VFDFrontPanel_Init(&f_front_panel_fp[VFD_FRONT_PANEL]);
#endif
    LEDFrontPanel_Init(&f_front_panel_fp[LED_FRONT_PANEL]);
    
    status = CLIENT_FrontPanelDisplayInfo(&display_info);
    if(status == OK)
    { 
        if(display_info.type == FP_DISPLAY_ITEM_TYPE_TEXT)
        {
            ENGAPIFrontPanel_DisplayAlphaNumericString(LED_FRONT_PANEL, display_info.info.text_info.text,
                                                   display_info.info.text_info.length);
        }
        else if(display_info.type == FP_DISPLAY_ITEM_TYPE_TIME)
        {
            ENGAPIFrontPanel_DisplayCurrentTime(LED_FRONT_PANEL, display_info.info.time_format);
        }
    }
    else
    {
        EPGE_ERROR_DBG(("FrontPanel_Init...CLIENT_FrontPanelDisplayInfo returning error"));
    }
    
    EPGE_EXIT_DBG(("DisplayController_Init"));
}

/* Set the front panel indicator */
STATUS ENGAPIFrontPanel_SetFrontPanelIndicator(_in_ USHORT fp_type,
    _in_ UBYTE indicator_type, _in_ BOOLEAN on)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIFrontPanel_SetFrontPanelIndicator"));

    if (fp_type >= MAX_FRONT_PANEL_TYPE)
    {
        EPGE_ERROR_DBG(("ENGAPIFrontPanel_SetFrontPanelIndicator...Invalid param"));
        return status;
    }

    if (f_front_panel_fp[fp_type ].setFrontPanelIndicator)
    {
        status = f_front_panel_fp[fp_type].setFrontPanelIndicator(
            indicator_type, on);
    }
    else
    {
        EPGE_DBG(("ENGAPIFrontPanel_SetFrontPanelIndicator - Not supported"));
    }

    EPGE_EXIT_DBG(("ENGAPIFrontPanel_SetFrontPanelIndicator"));
    return status;
}

/* Set the front panel alignment */
STATUS ENGAPIFrontPanel_SetAlignment(_in_ USHORT fp_type, _in_ UBYTE alignment)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG((" ENGAPIFrontPanel_SetAlignment "));

    if (fp_type >= MAX_FRONT_PANEL_TYPE)
    {
        EPGE_ERROR_DBG(("ENGAPIFrontPanel_SetAlignment...Invalid param"));
        return status;
    }

    if (f_front_panel_fp[fp_type].setAlignment)
        status = f_front_panel_fp[fp_type].setAlignment(alignment);
    else
        EPGE_DBG(("ENGAPIFrontPanel_SetAlignment - Not supported"));

    EPGE_EXIT_DBG(("ENGAPIFrontPanel_SetAlignment"));
    return status;
}

/* Display the alpha numeric string on front panel */
STATUS ENGAPIFrontPanel_DisplayAlphaNumericString(_in_ USHORT fp_type,
    _in_ USHORT *display_char, USHORT length)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG((" ENGAPIFrontPanel_DisplayAlphaNumericString "));
    if (fp_type >= MAX_FRONT_PANEL_TYPE)
    {
        EPGE_ERROR_DBG(("ENGAPIFrontPanel_DisplayAlphaNumericString Invalid param"));
        return status;
    }

    if (f_front_panel_fp[fp_type ].displayAlphaNumericString)
    {
        status = f_front_panel_fp[fp_type].displayAlphaNumericString(
            display_char, length);
    }
    else
    {
        EPGE_DBG(("ENGAPIFrontPanel_DisplayAlphaNumericString - Not supported"));
    }

    EPGE_EXIT_DBG(("ENGAPIFrontPanel_DisplayAlphaNumericString"));
    return status;
}

/* Display current time  */
STATUS ENGAPIFrontPanel_DisplayCurrentTime(_in_ USHORT fp_type,
    _in_ TIME_FORMAT format)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG((" ENGAPIFrontPanel_DisplayCurrentTime "));

    if (fp_type >= MAX_FRONT_PANEL_TYPE)
    {
        EPGE_ERROR_DBG(("ENGAPIFrontPanel_DisplayCurrentTime Invalid param"));
        return status;
    }

    if (f_front_panel_fp[fp_type].displayCurrentTime)
    {
        status = f_front_panel_fp[fp_type].displayCurrentTime(format);
    }
    else
    {
        EPGE_DBG(("ENGAPIFrontPanel_DisplayCurrentTime - Not supported"));
    }

    EPGE_EXIT_DBG(("ENGAPIFrontPanel_DisplayCurrentTime"));
    return status;
}

/* Clear the front panel device */
STATUS ENGAPIFrontPanel_DisplayBlank(_in_ USHORT fp_type)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG((" ENGAPIFrontPanel_DisplayBlank "));

    if (fp_type >= MAX_FRONT_PANEL_TYPE)
    {
        EPGE_ERROR_DBG(("ENGAPIFrontPanel_DisplayBlank Invalid param"));
        return status;
    }

    if (f_front_panel_fp[fp_type].displayBlank)
        status = f_front_panel_fp[fp_type].displayBlank( );
    else
        EPGE_DBG(("ENGAPIFrontPanel_DisplayBlank - Not supported"));

    EPGE_EXIT_DBG(("ENGAPIFrontPanel_DisplayBlank"));
    return status;
}

/* To change the front panel transition state */
STATUS ENGAPIFrontPanel_SetFrontPanelTransitionState(_in_ USHORT fp_type,
    _in_ LONG time_out, _in_ USHORT next_transitoin)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG((" ENGAPIFrontPanel_SetFrontPanelTransitionState "));

    if (fp_type >= MAX_FRONT_PANEL_TYPE)
    {
        EPGE_ERROR_DBG(("ENGAPIFrontPanel_SetFrontPanelTransitionState Invalid param"));
        return status;
    }

    if (f_front_panel_fp[fp_type ].setFrontPanelTransitionState)
    {
        status = f_front_panel_fp[fp_type].setFrontPanelTransitionState(
            time_out, next_transitoin);
    }
    else
    {
        EPGE_DBG(("ENGAPIFrontPanel_SetFrontPanelTransitionState - Not supported"));
    }

    EPGE_EXIT_DBG(("ENGAPIFrontPanel_SetFrontPanelTransitionState"));
    return status;
}

/* To set the alpha numeric timeout string */
STATUS ENGAPIFrontPanel_SetAlhaNumericTimeoutString(_in_ USHORT fp_type,
    _in_ USHORT *display_char, _in_ USHORT str_len)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG((" ENGAPIFrontPanel_SetAlhaNumericTimeoutString "));

    if (fp_type >= MAX_FRONT_PANEL_TYPE)
    {
        EPGE_ERROR_DBG(("ENGAPIFrontPanel_SetAlhaNumericTimeoutString Invalid param"));
        return status;
    }

    if (f_front_panel_fp[fp_type ].setAlphaNumbericTimeoutString)
    {
        status = f_front_panel_fp[fp_type].setAlphaNumbericTimeoutString(
            display_char, str_len);
    }
    else
    {
        EPGE_DBG(("ENGAPIFrontPanel_SetAlhaNumericTimeoutString - Not supported"));
    }

    EPGE_EXIT_DBG(("ENGAPIFrontPanel_SetAlhaNumericTimeoutString"));
    return status;
}

STATUS ENGAPIFrontPanel_DisplayItems (_in_ USHORT fp_type,  _in_ DISPLAY_ITEM_INFO *display_info,
                                                    _in_ LONG num_items)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG((" ENGAPIFrontPanel_DisplayItems "));

    if ((fp_type >= MAX_FRONT_PANEL_TYPE) || (NULL == display_info))
    {
        EPGE_ERROR_DBG(("ENGAPIFrontPanel_DisplayItems : Invalid display type param"));
        return status;
    }

    if (f_front_panel_fp[fp_type].displayItems)
    {
        status = f_front_panel_fp[fp_type].displayItems(display_info, num_items);
    }
    else
    {
        EPGE_DBG(("ENGAPIFrontPanel_DisplayItems - Not supported"));
    }

    EPGE_EXIT_DBG(("ENGAPIFrontPanel_DisplayItems"));
    return status;
}

BOOLEAN ENGAPIFrontPanel_IsDisplayEnabled(void)
{

    STATUS status = ERROR;
    BOOLEAN is_enabled = TRUE;
    NVRAM_GENERAL_SETTINGS_EX general_settings = {0};
    
    EPGE_ENTRY_DBG((" ENGAPIFrontPanel_IsDisplayEnabled "));

    status =  STORAGE_API_GetGeneralSettingsEx(&general_settings);
    if (status == OK)
    {
        is_enabled = general_settings.frontpanel_config;
        EPGE_DBG(("ENGAPIFrontPanel_IsDisplayEnabled: nvram front panel config is [%d]", is_enabled));
    }
    else 
    {
        is_enabled = CLIENT_GetFrontPanelDisplaySetting();
    }
    
    EPGE_DBG(("ENGAPIFrontPanel_IsDisplayEnabled status[%d]", status));
    EPGE_EXIT_DBG(("ENGAPIFrontPanel_IsDisplayEnabled"));
    return is_enabled;

}

STATUS ENGAPIFrontPanel_EnableDisplay(_in_ BOOLEAN is_enabled)
{

    STATUS status = ERROR;
    NVRAM_GENERAL_SETTINGS_EX general_settings = {0};
    
    EPGE_ENTRY_DBG((" ENGAPIFrontPanel_IsDisplayEnabled "));
        status = STORAGE_API_GetGeneralSettingsEx(&general_settings);

        if (status == OK)
        {
            general_settings.frontpanel_config = is_enabled; 
            status = STORAGE_API_PutGeneralSettingsEx(&general_settings);
            EPGE_DBG(("ENGAPIFrontPanel_IsDisplayEnabled: front panel config is [%d]", is_enabled));
        }
    
    EPGE_DBG(("ENGAPIFrontPanel_IsDisplayEnabled status[%d]", status));
    EPGE_EXIT_DBG(("ENGAPIFrontPanel_IsDisplayEnabled"));
    return status;

}


