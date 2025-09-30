/*****************************************************************************
*  Copyright (c) 2015       : CISCO
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in CISCO without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*  File Name           : vwss_sp_ref_devices_async_resp.h
*
*  Author              :
*  Originated          :
*
*  Description         : This file provides the interfaces to interact
*                        with the ref module

*
******************************************************************************/
#ifndef __VWSS_SP_REF_DEVICES_ASYNC_RESP__
#define __VWSS_SP_REF_DEVICES_ASYNC_RESP__

typedef struct _REF_DEVICES_ACTION_TEXT
{
    ULONG   action_number;     /* action number   */
    UBYTE   *msg_text;      /* msg text     */
}REF_DEVICES_ACTION_TEXT ;

typedef struct _REF_DEVICES_UI_DIALOG_TYPE
{
    ULONG   action_number;     /* action number   */
    UBYTE   *msg_text;      /* msg text     */
}REF_DEVICES_UI_DIALOG_TYPE ;


#define VWSS_REF_DEVICES_ACTION_TOTAL_NUM        10            /*Total number of actions*/
#define VWSS_REF_DEVICES_UI_DIALOG_TOTAL_NUM     5            /*Total number of action type*/


#define VWSS_REF_DEVICES_ACTION_TABLE   \
{    \
    { REMOTE_UI_DIALOG_POPUP_ACTION_NONE,                             (UBYTE *)"ACTION.NONE"  },\
    { REMOTE_UI_DIALOG_POPUP_ACTION_REWIND,                           (UBYTE *)"ACTION.REWIND"  },\
    { REMOTE_UI_DIALOG_POPUP_ACTION_STOP,                             (UBYTE *)"ACTION.STOP"},\
    { REMOTE_UI_DIALOG_POPUP_ACTION_FORWARD,                          (UBYTE *)"ACTION.FORWARD"      },\
    { REMOTE_UI_DIALOG_POPUP_ACTION_JUMPTOLIVE,                       (UBYTE *)"ACTION.JUMPTOLIVE"      },\
    { REMOTE_UI_DIALOG_POPUP_ACTION_PLAY,                             (UBYTE *)"ACTION.PLAY"     },\
    { REMOTE_UI_DIALOG_POPUP_ACTION_STANDBY,                          (UBYTE *)"ACTION.STANDBY"     },\
    { REMOTE_UI_DIALOG_POPUP_ACTION_CANCEL,                           (UBYTE *)"ACTION.CANCEL"     },\
    { REMOTE_UI_DIALOG_POPUP_ACTION_NEXT,                             (UBYTE *)"ACTION.NEXT"     },\
    { REMOTE_UI_DIALOG_POPUP_ACTION_PREVIOUS,                         (UBYTE *)"ACTION.PREVIOUS"     }\
}

#define VWSS_REF_DEVICES_UI_DIALOG_TABLE   \
{    \
    { REMOTE_UI_DIALOG_POPUP_ACTION_TYPE_NONE,                          (UBYTE *)"NONE"  },\
    { REMOTE_UI_DIALOG_POPUP_ACTION_TYPE_ACTION,                        (UBYTE *)"ACTION"  },\
    { REMOTE_UI_DIALOG_POPUP_ACTION_TYPE_NUMBER_ENTRY,                  (UBYTE *)"NUMBERENTRY"},\
    { REMOTE_UI_DIALOG_POPUP_ACTION_TYPE_EMAIL_ENTRY,                   (UBYTE *)"EMAILENTRY"      },\
    { REMOTE_UI_DIALOG_POPUP_ACTION_TYPE_TEXT_ENTRY,                    (UBYTE *)"TEXT"     }\
}




/******************************************************************************
*  Function Name : VWSS_SP_Ref_Devices_UpdateUIDialogAction
*****************************************************************************/
/*!
*  \brief          An interface to send EPG UI popup action data to VWS.
*
*  \param[IN]      ui_diaglog_payload : The payload included EPG message title, action and action string
*                  request_id : ID on which VWS process the payload and response back to CD app
*
*
*  \return         VWSS_API_STATUS_OK - Upon success.
*                  VWSS_API_STATUS_ERROR - Otherwise.
*
*  \pre            SP should be initialized.
*
*  \post           The Dialog action payload/failure sent as a JSON response to CD
*
*****************************************************************************/


SYSTEM_STATUS VWSS_SP_Ref_Devices_UpdateUIDialogAction(LONG request_id, UI_DIALOG_ACTION_PAYLOAD * ui_diaglog_payload);

#endif /* __VWSS_SP_REF_DEVICES_ASYNC_RESP__ */

