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
*  File Name           :  vfdfrontpanel.c                                     *
*  Author              :  nitinr/Kalyanasundaram G                                   *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with VFD front panel display      *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*                                                                             *
******************************************************************************/

/* System common headers */
#include <string.h>     /* To remove error C2183: translation unit is empty */

#include <time.h>

/* API includes */
#include "type.h"
#include "device.h"
#include "xtv1_037.h"

#include "apitype.h"
#include "apirtc.h"
#include "apisvm.h"

/* AppEngine includes */
#include "apigui.h"
#include "memcfg.h"
#include "appbase.h"
#include "frontpanel.h"
#include "vfdfrontpanel.h"
#include "applog.h"

#if (defined _DEBUG || defined WIN32)
    #define EPGE_DBG(params) EPGE_VFDFP_DBG(params)
#else
    #define EPGE_DBG(params)
#endif


#define FRONT_PANEL_INSTANCE    0
#define DISPLAY_TIME_OR_TEXT  1
#define DISPLAY_TIME_AND_TEXT  2


static DEVICE_NO f_cur_dev = FRONT_PANEL_INSTANCE;
static VFD_FRONT_PANEL_DEV_INFO f_vfd_dev_info[MAX_NUM_OF_TEXT_DISPLAY_DEVICE_SUPPORT];

static fpDisplayTransitionListenerCallBk NotifyVFDTransitionStateHandler = NULL;

extern USHORT GetCurrentTimeString(_in_ TIME_FORMAT format,
 _out_ UBYTE *time_str);
extern USHORT FrontPanel_GetOffset(UBYTE alignment, UBYTE cols, USHORT str_len);
extern STATUS Convert_Unicode_to_DVBString( UBYTE *ascii, USHORT *unicode,
    USHORT len);

static STATUS VFDFrontPanel_SetFrontPanelIndicator(_in_ UBYTE indicator_type,
    _in_ BOOLEAN on);
static STATUS VFDFrontPanel_SetAlignment(_in_ UBYTE alignment);
static STATUS VFDFrontPanel_DisplayBlank(void);
static STATUS VFDFrontPanel_DisplayCurrentTime(_in_ TIME_FORMAT format);
static STATUS VFDFrontPanel_DisplayAlphaNumericString(_in_ USHORT *display_char,
    _in_ USHORT length);
static STATUS VFDFrontPanel_SetFrontPanelTransitionState(_in_ LONG time_out,
    _in_ USHORT next_state);
static STATUS VFDFrontPanel_SetAlhaNumbericTimeoutString(
    _in_ USHORT *display_char, _in_ USHORT str_len);
static STATUS DisplayItems (  _in_ DISPLAY_ITEM_INFO *display_item_info,
                                            _in_ LONG num_items);


static STATUS DisplayCurrentTime(TIME_FORMAT format, BOOLEAN reset);
static STATUS TimerProc(_in_ TIMEUTIL_TIMER *timer);
static STATUS DisplayText(UBYTE *buffer, USHORT str_len);
static void ResetFrontPanelInfo(void);
static STATUS UpdateFrontPanel(void);
static STATUS DisplayTextAndTime (VFD_ITEM_INFO *info, BOOLEAN reset);



/*********************External Functions exposed*****************************/

void ENGAPIVfdDisplayTransitionStateListenerHandler(
    _in_ fpDisplayTransitionListenerCallBk clbkFunc)
{
    NotifyVFDTransitionStateHandler = clbkFunc;
    EPGE_DBG(("ENGAPIVfdDisplayTransitionStateListenerHandler [%x]", clbkFunc));
}

/* Initialise the vfd display function pointer */
STATUS VFDFrontPanel_Init(FRONT_PANEL_FP *vfd_fp)
{
    STATUS status = ERROR;
    USHORT counter = 0;
    DEVICE_NO num_devices = 0;
    DEVICE_CAPABILITY device_capability = {0};

    EPGE_ENTRY_DBG(("VFDFrontPanel_Init"));

    vfd_fp->setFrontPanelIndicator = VFDFrontPanel_SetFrontPanelIndicator;
    vfd_fp->setAlignment = VFDFrontPanel_SetAlignment;
    vfd_fp->displayBlank = VFDFrontPanel_DisplayBlank;
    vfd_fp->displayCurrentTime = VFDFrontPanel_DisplayCurrentTime;
    vfd_fp->displayAlphaNumericString = VFDFrontPanel_DisplayAlphaNumericString;
    vfd_fp->setFrontPanelTransitionState =
        VFDFrontPanel_SetFrontPanelTransitionState;
    vfd_fp->setAlphaNumbericTimeoutString =
        VFDFrontPanel_SetAlhaNumbericTimeoutString;
    vfd_fp->displayItems = DisplayItems;

    status = APIGetNumOfDevices(DEVICE_TEXTDISPLAY, &num_devices);

    if (status != OK)
    {
        EPGE_DBG(("VFDFrontPanel_Init...Get APIGetNumOfDevices() Failed"));
        goto Exit;
    }

    for (counter=0; ((counter < num_devices) &&
    (counter < MAX_NUM_OF_TEXT_DISPLAY_DEVICE_SUPPORT)); ++counter)
    {
        f_vfd_dev_info[counter].in_use_flage = FALSE;

        status |= APIGetDeviceCapability(DEVICE_TEXTDISPLAY,
        counter, &device_capability);

        if (status != OK)
        {
            EPGE_DBG(("VFDFrontPanel_Init GetDeviceCap failed"));
            break;
        }

        f_vfd_dev_info[counter].num_of_rows =
        device_capability.device_info.text_info.num_of_rows;
        f_vfd_dev_info[counter].num_units_in_row =
        device_capability.device_info.text_info.num_units_in_row;
        f_vfd_dev_info[counter].supported_charset =
        device_capability.device_info.text_info.supported_charset;
        f_vfd_dev_info[counter].alignment = (UBYTE)ALIGN_LEFT;
        f_vfd_dev_info[counter].time_format = (UBYTE)CLIENT_GetFrontPanelTimeDisplayFormat();
        f_vfd_dev_info[counter].in_use_flage = TRUE;
        f_vfd_dev_info[counter].cur_state = FP_STATE_INVALID;
        memset((void*)(&f_vfd_dev_info[counter].item_info), 0, sizeof(VFD_ITEM_INFO));

        EPGE_DBG(("VFDFrontPanel_Init Instance[%d] Row[%d] char_set[%x]",
        counter, f_vfd_dev_info[counter].num_units_in_row,
        f_vfd_dev_info[counter].supported_charset));
    }

Exit:

    EPGE_EXIT_DBG(("VFDFrontPanel_Init"));
    return status;
}

/****************Functions Internal To AppEngine ******************************/

/* Display Control handler */
STATUS VFDFrontPanel_Handler(_in_ ULONG event,_in_ void *payload)
{
    EPGE_ENTRY_DBG(("VFDFrontPanel_Handler"));

    if (f_vfd_dev_info[f_cur_dev].cur_state == FP_STATE_CURRENT_TIME)
    {
        DisplayCurrentTime(f_vfd_dev_info[f_cur_dev].time_format, FALSE);
    }
    else if (f_vfd_dev_info[f_cur_dev].cur_state == FP_STATE_TEXT_AND_CUR_TIME)
    {
        DisplayTextAndTime (&f_vfd_dev_info[f_cur_dev].item_info, FALSE);
    }
    else
    {
        EPGE_DBG(("VFDFrontPanel_Handler : Handler called in wrong state"));
    }

    EPGE_EXIT_DBG(("VFDFrontPanel_Handler"));
    return STATUS_CONTINUE;
}

/********************* Static methods   ***********************/

static STATUS VFDFrontPanel_SetFrontPanelIndicator(_in_ UBYTE indicator_type,
    _in_ BOOLEAN on)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("VFDFrontPanel_SetFrontPanelIndicator"));
    status = APISetFrontPanelIndicator(indicator_type, on);
    EPGE_EXIT_DBG(("VFDFrontPanel_SetFrontPanelIndicator: Return Status = %u",
        status));

    return status;
}

static STATUS VFDFrontPanel_SetAlignment(_in_ UBYTE alignment)
{
    f_vfd_dev_info[f_cur_dev].alignment = alignment;
    return OK;
}

/* Display blank charater on vfd front panel display controller */
static STATUS VFDFrontPanel_DisplayBlank(void)
{
    EPGE_ENTRY_DBG(("VFDFrontPanel_DisplayBlank"));

    ResetFrontPanelInfo();
    APIClearFrontPanelText(f_cur_dev);

    f_vfd_dev_info[f_cur_dev].cur_state = FP_STATE_BLANK;

    EPGE_EXIT_DBG(("VFDFrontPanel_DisplayBlank"));
    return OK;
}

/* Display current time on vfd front panel controller */
static STATUS VFDFrontPanel_DisplayCurrentTime(_in_ TIME_FORMAT format)
{
    STATUS status;
    UBYTE old_state;

    EPGE_ENTRY_DBG(("VFDFrontPanel_DisplayCurrentTime"));
    old_state = f_vfd_dev_info[f_cur_dev].cur_state;
    status = DisplayCurrentTime(format, TRUE);

    EPGE_EXIT_DBG(("VFDFrontPanel_DisplayCurrentTime"));
    return status;
}

/* Display alpha numeric string on vfd front panel controller */
static STATUS VFDFrontPanel_DisplayAlphaNumericString(_in_ USHORT *display_char,
    _in_ USHORT str_len)
{
    STATUS status = ERROR;
    UBYTE dvbString[MAX_FRONT_PANEL_ALPHA_NUMERIC_LENGTH] = {0};

    EPGE_ENTRY_DBG(("VFDFrontPanel_DisplayAlphaNumericString"));

    if (!display_char || !str_len)
    {
        EPGE_DBG(("VFDFrontPanel_DisplayAlphaNumericString...Invalid Param"));
        goto Exit;
    }

    ResetFrontPanelInfo();

    if ((f_vfd_dev_info[f_cur_dev].supported_charset & CHARSET_ISO_8859_015)
        != CHARSET_ISO_8859_015)
    {
        EPGE_DBG(("VFDFrontPanel_DisplayAlphaNumericString...CharSet Not Supported"));
        goto Exit;
    }

    status = Convert_Unicode_to_DVBString(dvbString, display_char, str_len);
    APIClearFrontPanelText(f_cur_dev);
    DisplayText(&dvbString[1], str_len);



    f_vfd_dev_info[f_cur_dev].cur_state = FP_STATE_ALPHANUMERIC;

    status = OK;

Exit:

    EPGE_EXIT_DBG(("VFDFrontPanel_DisplayAlphaNumericString"));
    return status;
}

static STATUS VFDFrontPanel_SetFrontPanelTransitionState(_in_ LONG time_out,
    _in_ USHORT next_state)
{
    EPGE_ENTRY_DBG(("VFDFrontPanel_SetFrontPanelTransitionState"));

    if (time_out >= 0)
    {
        f_vfd_dev_info[f_cur_dev].next_state      = next_state;
        f_vfd_dev_info[f_cur_dev].vfd_timer.delay = (ULONG)time_out;
        f_vfd_dev_info[f_cur_dev].vfd_timer.timer_proc = TimerProc;
        TIMEUTIL_SetTimer(&f_vfd_dev_info[f_cur_dev].vfd_timer);
    }

    EPGE_EXIT_DBG(("VFDFrontPanel_SetFrontPanelTransitionState"));
    return OK;
}

static STATUS VFDFrontPanel_SetAlhaNumbericTimeoutString(_in_ USHORT *string,
    USHORT str_len)
{
    USHORT length = MAX_FRONT_PANEL_ALPHA_NUMERIC_LENGTH;

    EPGE_ENTRY_DBG(("VFDFrontPanel_SetAlhaNumbericTimeoutString"));
    str_len = (str_len * sizeof(USHORT) < MAX_FRONT_PANEL_ALPHA_NUMERIC_LENGTH)?
        str_len : (length/sizeof(USHORT));
    memcpy((void *)f_vfd_dev_info[f_cur_dev].next_string, (void *)string,
        (str_len * sizeof(USHORT)));
    f_vfd_dev_info[f_cur_dev].str_len = str_len;

    EPGE_EXIT_DBG(("VFDFrontPanel_SetAlhaNumbericTimeoutString"));
    return OK;
}

static STATUS DisplayItems (  _in_ DISPLAY_ITEM_INFO *display_item_info,
                                        _in_ LONG num_items)
{
    DISPLAY_ITEM_INFO *cur_display_item_info = display_item_info;
    VFD_ITEM_INFO vfd_item_info;
    USHORT count= 0;
    USHORT valid_items = 0;
    FRONT_PANEL_ITEM_TYPE item_type_text = FP_DISPLAY_ITEM_TYPE_INVALID;
    FRONT_PANEL_ITEM_TYPE item_type_time = FP_DISPLAY_ITEM_TYPE_INVALID;
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("DisplayItems"));

    /* Limit items to max supported */
    if(FP_MAX_DISPLAY_ITEMS < num_items)
    {
        num_items = FP_MAX_DISPLAY_ITEMS;
        EPGE_DBG(("DisplayItems : limiting items to max supported "));
    }
    /* Extract display info for each item */
    for (count=0; count < num_items; count++)
    {
        /* Extract text display info */
        if(FP_DISPLAY_ITEM_TYPE_TEXT == cur_display_item_info->type)
        {
            memcpy((void *)vfd_item_info.text,
                (void *)cur_display_item_info->info.text_info.text,
                (cur_display_item_info->info.text_info.length * sizeof(USHORT)));
            vfd_item_info.text_length = cur_display_item_info->info.text_info.length;
            vfd_item_info.text_alignment = cur_display_item_info->alignment;
            item_type_text = FP_DISPLAY_ITEM_TYPE_TEXT;
            valid_items++;
        }
        /* Extract time display info */
        else if(FP_DISPLAY_ITEM_TYPE_TIME == cur_display_item_info->type)
        {
            vfd_item_info.time_format = cur_display_item_info->info.time_format;
            vfd_item_info.time_alignment = cur_display_item_info->alignment;
            item_type_time = FP_DISPLAY_ITEM_TYPE_TIME;
            valid_items++;
        }
        cur_display_item_info++;
    }

    switch (valid_items)
    {
        case DISPLAY_TIME_OR_TEXT:
            /* only time needs to be displayed */
            if (item_type_time == FP_DISPLAY_ITEM_TYPE_TIME)
            {
                VFDFrontPanel_SetAlignment (vfd_item_info.time_alignment);
                status = VFDFrontPanel_DisplayCurrentTime (vfd_item_info.time_format);
            }
            /* only text needs to be displayed */
            else if (item_type_text == FP_DISPLAY_ITEM_TYPE_TEXT)
            {
                VFDFrontPanel_SetAlignment (vfd_item_info.text_alignment);
                status = VFDFrontPanel_DisplayAlphaNumericString (vfd_item_info.text,
                                                vfd_item_info.text_length);
            }
            break;

        case DISPLAY_TIME_AND_TEXT:
            /* time and text needs to be displayed */
            if ((item_type_time == FP_DISPLAY_ITEM_TYPE_TIME) &&
                        (item_type_text == FP_DISPLAY_ITEM_TYPE_TEXT))
            {
                APIClearFrontPanelText(f_cur_dev);
                status = DisplayTextAndTime (&vfd_item_info, TRUE);
                /* Store the item info in VFD item info. This will be used on timer update */
                memcpy ((void*)&f_vfd_dev_info[f_cur_dev].item_info, (void*)&vfd_item_info, sizeof(VFD_ITEM_INFO));
            }
            break;

        default:
            EPGE_DBG(("DisplayItems : invalid items to display "));
            break;
    }

    EPGE_DBG(("DisplayItems : status = [%d]  ", status));
    EPGE_EXIT_DBG(("DisplayItems"));
    return status;
}

static STATUS DisplayCurrentTime(TIME_FORMAT format, BOOLEAN reset)
{
    STATUS status = ERROR;
    UBYTE time_str[MAX_FRONT_PANEL_ALPHA_NUMERIC_LENGTH] = {0};
    USHORT str_len;

    if (reset)
        ResetFrontPanelInfo();

    APIClearFrontPanelText(f_cur_dev);
    str_len = GetCurrentTimeString(format, time_str);

    if (!str_len)
        return status;

    DisplayText(time_str, str_len);
    f_vfd_dev_info[f_cur_dev].time_format = format;
    f_vfd_dev_info[f_cur_dev].cur_state = FP_STATE_CURRENT_TIME;
    status = OK;

    return status;
}

static void ResetFrontPanelInfo(void)
{
    f_vfd_dev_info[f_cur_dev].next_state = FP_STATE_INVALID;
    f_vfd_dev_info[f_cur_dev].str_len = 0;
    TIMEUTIL_ClearTimer(&f_vfd_dev_info[f_cur_dev].vfd_timer);
}

static STATUS UpdateFrontPanel(void)
{
    FRONT_PANEL_STATE previous_state = f_vfd_dev_info[f_cur_dev].cur_state;
    switch (f_vfd_dev_info[f_cur_dev].next_state)
    {
        case FP_STATE_BLANK:
            VFDFrontPanel_DisplayBlank();
            break;
        case FP_STATE_CURRENT_TIME:
            VFDFrontPanel_DisplayCurrentTime(f_vfd_dev_info[f_cur_dev].time_format);
            break;
        case FP_STATE_ALPHANUMERIC:
            if (f_vfd_dev_info[f_cur_dev].str_len != 0)
            {
                VFDFrontPanel_DisplayAlphaNumericString(
                f_vfd_dev_info[f_cur_dev].next_string,
                f_vfd_dev_info[f_cur_dev].str_len);
            }
            break;
        case FP_STATE_TEXT_AND_CUR_TIME:
            if (f_vfd_dev_info[f_cur_dev].str_len != 0)
            {
                memcpy((void*)f_vfd_dev_info[f_cur_dev].item_info.text,
                    (void*)f_vfd_dev_info[f_cur_dev].next_string,
                        (f_vfd_dev_info[f_cur_dev].str_len * sizeof(USHORT)));
                f_vfd_dev_info[f_cur_dev].item_info.text_length = f_vfd_dev_info[f_cur_dev].str_len;
                APIClearFrontPanelText(f_cur_dev);
                DisplayTextAndTime (&f_vfd_dev_info[f_cur_dev].item_info, TRUE);
            }
            break;
        default:
            break;
    }
    if (NotifyVFDTransitionStateHandler)
    NotifyVFDTransitionStateHandler(previous_state,
    f_vfd_dev_info[f_cur_dev].cur_state);

    return OK;
}

static STATUS DisplayText(UBYTE *buffer, USHORT str_len)
{
    STATUS status = ERROR;
    FP_TEXT_INFO fptext_info = {0};
    UBYTE offset;

    offset = FrontPanel_GetOffset(f_vfd_dev_info[f_cur_dev].alignment,
        f_vfd_dev_info[f_cur_dev].num_units_in_row, str_len);
    fptext_info.char_set = CHARSET_ISO_8859_015;
    fptext_info.row_index = 0;
    fptext_info.offset = offset;
    fptext_info.text_length =
        ((offset + str_len) < f_vfd_dev_info[f_cur_dev].num_units_in_row) ?
         str_len : (f_vfd_dev_info[f_cur_dev].num_units_in_row - offset);
    fptext_info.p_text = buffer;

    status = APIDisplayFrontPanelText(f_cur_dev, &fptext_info);

    return status;
}

static STATUS TimerProc(_in_ TIMEUTIL_TIMER *timer)
{
    UpdateFrontPanel();
    return OK;
}

static STATUS DisplayTextAndTime (VFD_ITEM_INFO *info, BOOLEAN reset)
{
    UBYTE dvbString[MAX_FRONT_PANEL_ALPHA_NUMERIC_LENGTH] = {0};
    UBYTE time_str[MAX_FRONT_PANEL_ALPHA_NUMERIC_LENGTH] = {0};
    USHORT time_str_len = 0;
    STATUS status = ERROR;

    if(TRUE == reset)
    {
        ResetFrontPanelInfo();
    }

    /* Displaying text related info first. If text is null or length is 0 dont update text */
    if (info->text && info->text_length)
    {
        /* Convert unicode string to DVB string */
        status = Convert_Unicode_to_DVBString(dvbString, (USHORT*)info->text, info->text_length);
        /* first set the alignment and then resue existing code to display text */
        f_vfd_dev_info[f_cur_dev].alignment = info->text_alignment;
        status = DisplayText(&dvbString[1], info->text_length);
    }

    /* Displaying time related info next */

    /* first set the time alignment */
    f_vfd_dev_info[f_cur_dev].alignment = info->time_alignment;
    time_str_len = GetCurrentTimeString(info->time_format, time_str);
    if (time_str_len)
    {
        status = DisplayText(time_str, time_str_len);
        f_vfd_dev_info[f_cur_dev].time_format = info->time_format;
        f_vfd_dev_info[f_cur_dev].cur_state = FP_STATE_TEXT_AND_CUR_TIME;
    }
    else
    {
        status = ERROR;
    }

    return status;
}

