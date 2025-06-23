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
*  Project Name:        AppEngine                                             *
*  Task/Module Name    :                                                      *
*  File Name           :  frontpanel.h                                        *
*  Author              :  Kalyanasundaram G                                   *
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

#ifndef _FRONT_PANEL_H_
#define _FRONT_PANEL_H_

#define MAX_FRONT_PANEL_ALPHA_NUMERIC_LENGTH    (50)
#define MAX_NUM_OF_TEXT_DISPLAY_DEVICE_SUPPORT  (1)

#define FP_MAX_DISPLAY_ITEMS            2

typedef enum front_panel_item_type
{
    FP_DISPLAY_ITEM_TYPE_INVALID = 0,
    FP_DISPLAY_ITEM_TYPE_TEXT,
    FP_DISPLAY_ITEM_TYPE_TIME
} FRONT_PANEL_ITEM_TYPE;

typedef enum front_panel_state
{
    FP_STATE_BLANK = 0,
    FP_STATE_CURRENT_TIME,
    FP_STATE_ALPHANUMERIC,
    FP_STATE_TEXT_AND_CUR_TIME,
    FP_STATE_PULSE, /*Added for FP_LED_BREATH_SUPPORT feature in centaur 7271 target*/
    FP_STATE_BLINK, /*LED/LED strip can blink for UI actions-centaur 7271 target*/
    FP_STATE_INVALID
} FRONT_PANEL_STATE;

typedef enum front_panel_type
{
    LED_FRONT_PANEL = 0,
    VFD_FRONT_PANEL = 1,
    MAX_FRONT_PANEL_TYPE,
    FP_TYPE_INVALID = 0xFF
} FRONT_PANEL_TYPE;

typedef enum display_alignment
{
    ALIGN_LEFT = 0x01,
    ALIGN_CENTRE,
    ALIGN_RIGHT
} DISPLAY_ALIGNMENT;

typedef enum time_format
{
    HOURS_FORMAT_12 = 0,
    HOURS_FORMAT_24 = 1
} TIME_FORMAT;

typedef struct item_text_info
{
    USHORT  *text;  /* Text to display */
    USHORT  length; /* length of the text data */
}ITEM_TEXT_INFO;

typedef struct display_item_info
{
    USHORT          type;               /* Type of data */
    union
    {
        ITEM_TEXT_INFO  text_info;      /* Text payload */
        TIME_FORMAT time_format;        /* Time format */
    } info;
    UBYTE           alignment;          /* Alignment for data */
}DISPLAY_ITEM_INFO;

typedef STATUS (*fpSetFrontPanelIndicator)(_in_ UBYTE indicator_type,
    _in_ BOOLEAN on);
typedef STATUS (*fpSetAlignment)(_in_ UBYTE alignment);
typedef STATUS (*fpDisplayBlank)(void);
typedef STATUS (*fpDisplayCurrentTime)(_in_ TIME_FORMAT format);
typedef STATUS (*fpDisplayAlphaNumericString)(_in_ USHORT *display_char,
    _in_ USHORT length);
typedef STATUS (*fpSetFrontPanelTransitionState)(_in_ LONG time_out,
    _in_ USHORT next_state);
typedef STATUS (*fpSetAlhaNumbericTimeoutString)(_in_ USHORT *display_char,
    _in_ USHORT length);

typedef void
    (*fpDisplayTransitionListenerCallBk)(UBYTE from, UBYTE to);
typedef STATUS (*fpDisplayItems)(_in_ DISPLAY_ITEM_INFO *display_info, _in_ LONG size);


typedef struct front_panel_fp
{
    fpSetFrontPanelIndicator          setFrontPanelIndicator;
    fpSetAlignment                    setAlignment;
    fpDisplayBlank                    displayBlank;
    fpDisplayCurrentTime              displayCurrentTime;
    fpDisplayAlphaNumericString       displayAlphaNumericString;
    fpSetFrontPanelTransitionState    setFrontPanelTransitionState;
    fpSetAlhaNumbericTimeoutString    setAlphaNumbericTimeoutString;
    fpDisplayItems          displayItems;
} FRONT_PANEL_FP;

/*******************External Functions Exposed************************/
void FrontPanel_Init(void);

/*********************************************************************/
/* Function: ENGAPIFrontPanel_SetFrontPanelIndicator                 */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*                                                                   */
/* Parameters:                                                       */
/*********************************************************************/

STATUS ENGAPIFrontPanel_SetFrontPanelIndicator(_in_ USHORT fp_type,
    _in_ UBYTE indicator_type, _in_ BOOLEAN on);

/*********************************************************************/
/* Function: ENGAPIFrontPanel_SetAlignment                           */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*                                                                   */
/* Parameters:                                                       */
/*********************************************************************/

STATUS ENGAPIFrontPanel_SetAlignment(_in_ USHORT fp_type, _in_ UBYTE alignment);

/*********************************************************************/
/* Function: ENGAPIFrontPanel_DisplayBlank                           */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*                                                                   */
/* Parameters:                                                       */
/*********************************************************************/

STATUS ENGAPIFrontPanel_DisplayBlank(_in_ USHORT fp_type);

/*********************************************************************/
/* Function: ENGAPIFrontPanel_DisplayCurrentTime                     */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*                                                                   */
/* Parameters:                                                       */
/*********************************************************************/

STATUS ENGAPIFrontPanel_DisplayCurrentTime(_in_ USHORT fp_type,
    _in_ TIME_FORMAT format);

/*********************************************************************/
/* Function: ENGAPIFrontPanel_DisplayAlphaNumericString              */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*                                                                   */
/* Parameters:                                                       */
/*********************************************************************/

STATUS ENGAPIFrontPanel_DisplayAlphaNumericString(_in_ USHORT fp_type,
    _in_ USHORT *display_char, USHORT length);

/*********************************************************************/
/* Function: ENGAPIFrontPanel_SetFrontPanelTransitionState           */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*                                                                   */
/* Parameters:                                                       */
/*********************************************************************/

STATUS ENGAPIFrontPanel_SetFrontPanelTransitionState(_in_ USHORT fp_type,
    _in_ LONG time_out, _in_ USHORT next_state);

/*********************************************************************/
/* Function: ENGAPIFrontPanel_SetAlhaNumericTimeoutString            */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*                                                                   */
/* Parameters:                                                       */
/*********************************************************************/

STATUS ENGAPIFrontPanel_SetAlhaNumericTimeoutString(_in_ USHORT fp_type,
    _in_ USHORT *display_char, _in_ USHORT str_len);

/*********************************************************************/
/* Function:         ENGAPIFrontPanel_DisplayItems                                              */
/*                                                                                                  */
/* Description:    Displays the given items onto front panel
*               An item can be a text or time                                   */
/*                                                                                                  */
/* Returns:         Status if display was success or not                                                                            */
/*                                                                                                  */
/* Parameters:    Pointer to display item info structure, number of items               */
/*********************************************************************/

STATUS ENGAPIFrontPanel_DisplayItems (_in_ USHORT fp_type,  _in_
            DISPLAY_ITEM_INFO *display_info, _in_ LONG size);

/***************************************************************************/
/* Function:     ENGAPIFrontPanel_IsDisplayEnabled                         */
/*                                                                         */
/* Description:  Checks if the front panel display setting for luminosity  */
/*               is enabled. The API returns the front panel display       */ 
/*               configuration stored in NVRAM. If the NVRAM get fails,    */
/*               default configuration defined is returned. Currently this */
/*               configuration is applicable for the seven segment display */
/*               in standby                                                */
/*                                                                         */
/* Returns:      Front panel setting. By default it returns TRUE           */
/*                                                                         */
/* Parameters:   None                                                      */
/***************************************************************************/
BOOLEAN ENGAPIFrontPanel_IsDisplayEnabled(void);

/***************************************************************************/
/* Function:     ENGAPIFrontPanel_EnableDisplay                            */
/*                                                                         */
/* Description:  Sets the nvram field for the front panel display setting  */
/*               for luminosit. The configuration is used to enable/disable*/
/*               the frontpannel display in standby. Currently this is     */
/*               supported only for Seven segment front pannel display     */
/* Returns:      Status                                                    */
/*                                                                         */
/* Parameters:   Boolean to set front panel configuration from application */
/***************************************************************************/
STATUS ENGAPIFrontPanel_EnableDisplay(_in_ BOOLEAN is_enabled);

#endif /* _FRONT_PANEL_H_ */

