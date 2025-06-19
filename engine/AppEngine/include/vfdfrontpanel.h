/******************************************************************************
*           Copyright (c) 2006       : NDS - News Digital Systems             *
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
*  File Name           :  ledfrontpanel.h                                     *
*  Author              :  Kalyanasundaram G                                   *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Module that enables STB to use VFD display          *
*                         functionality                                       *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*                                                                             *
*                                                                             *
******************************************************************************/
#ifdef FEATURE_VFD_FRONTPANEL
#ifndef _VFD_FRONT_PANEL_H_
#define _VFD_FRONT_PANEL_H_

typedef struct vfd_item_info
{
    USHORT text[MAX_FRONT_PANEL_ALPHA_NUMERIC_LENGTH];  /*text payload */
    UBYTE text_alignment;                                   /* text alignment */
    USHORT text_length;
    TIME_FORMAT time_format;                                        /* time format */
    UBYTE time_alignment;                                   /* time alignment */
} VFD_ITEM_INFO;

typedef struct vfd_front_panel_dev_info
{
    ULONG   supported_charset;  /*!< bit fields of the supported charset */
    UBYTE   num_of_rows;        /*!< Number of rows in the device */
    UBYTE   num_units_in_row;   /*!< Number of text units which can be displayed in a row */
    UBYTE   alignment;
    BOOLEAN in_use_flage;
    UBYTE   time_format;
    USHORT  next_string[MAX_FRONT_PANEL_ALPHA_NUMERIC_LENGTH];
    UBYTE   str_len;
    UBYTE   cur_state;
    UBYTE   next_state;
    TIMEUTIL_TIMER vfd_timer;
    VFD_ITEM_INFO item_info;
} VFD_FRONT_PANEL_DEV_INFO;

/*******************************************************************************
 *  Function Name : VFDFrontPanel_Init
 *  Description   : Initialise the display
 *
 *  Parameters    : IN: BOOLEAN
 *  Changes       : N/A
 *  Returns       : None
 ******************************************************************************/
STATUS VFDFrontPanel_Init(FRONT_PANEL_FP *vfd_fp);

/*******************************************************************************
 *  Function Name : VFDFrontPanel_Handler
 *  Description   : Initialise the display
 *
 *  Parameters    : IN: BOOLEAN
 *  Changes       : N/A
 *  Returns       : None
 ******************************************************************************/
STATUS VFDFrontPanel_Handler(_in_ ULONG event,_in_ void *payload);


/*******************************************************************************
 *  Function Name : ENGAPIVfdDisplayTransitionStateListenerHandler
 *  Description   : Initialise the display
 *
 *  Parameters    : IN: BOOLEAN
 *  Changes       : N/A
 *  Returns       : None
 ******************************************************************************/
void ENGAPIVfdDisplayTransitionStateListenerHandler(
    _in_ fpDisplayTransitionListenerCallBk clbkFunc);

#endif /* _VFD_FRONT_PANEL_H_ */
#endif /* FEATURE_VFD_FRONTPANEL */

