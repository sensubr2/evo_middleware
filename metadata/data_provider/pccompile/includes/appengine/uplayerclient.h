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
*  Task/Module Name    :  unified player related interfaces                   *
*  File Name           :  uplayerclient.h                                     *
*  Author              :  Guruprasad Jois                                     *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with XTV Unified Player           *
*                                                                             *
*                      :                                                      *
******************************************************************************/
#ifdef FEATURE_CONTENT_STREAMING

#ifndef _UPLAYERCLIENT_H_
#define _UPLAYERCLIENT_H_

#define ILLEGAL_SESSION_HANDLE  (0xffff)

/*****************************************************************************/
/* Function: XPLAYERCLIENT_StartSession                                      */
/*                                                                           */
/* Description:  function to start the content streaming from STB            */
/*                 to companion device                                       */
/*                                                                           */
/* Parameters _in_ PLAYER_SESSION_START_PARAM start_param                    */
/*              _out_ session_handle -- Handle for this streaming session    */
/*                                                                           */
/* Returns:      PLAYER_STATUS_OK if success                                 */
/*               else other player errors                                    */
/*                                                                           */
/*****************************************************************************/
STATUS UPLAYERCLIENT_StartSession(_in_ PLAYER_SESSION_START_PARAM *start_param,
    _out_ PLAYER_SESSION_HANDLE *session_handle);

/*****************************************************************************/
/* Function: XPLAYERCLIENT_StopSession                                       */
/*                                                                           */
/* Description:  function to stop the content streaming from STB             */
/*                 to companion device                                       */
/*                                                                           */
/* Parameters: _in_ session_handle -- Handle for the session which should be */
/*                                    stopped                                */
/*              _in_ stop_reason   -- Reason for stopping the streaming      */
/*                                                                           */
/* Returns:      PLAYER_STATUS_OK if success                                 */
/*               else other player errors                                    */
/*                                                                           */
/*****************************************************************************/
STATUS UPLAYERCLIENT_StopSession(_in_ PLAYER_SESSION_HANDLE session_handle,
    _in_ PLAYER_ERROR_REASON stop_reason);

#endif

#endif /* FEATURE_CONTENT_STREAMING */

