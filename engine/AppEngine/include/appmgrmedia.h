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
*  Task/Module Name    :  Application utility                                 *
*  File Name           :  Appmgrmedia.h                                       *
*  Author              :  BharathiS                                           *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Wrapper to isolate AppMgr structures                *
*                         and macros  from AppEngine                          *
*                                                                             *
*******************************************************************************
*  Last Modification                                                          *
*  -------------------------------------------------------                    *
*  $Revision: 1.0    $$Author:   VijayP  $$Date:                            $ *
******************************************************************************/

#include "type.h"
#include "apitype.h"

/*****************************************************************************
* Function Name :   iADKMediaCreatePlayer
* Description   :   Creates the Media player
*
* Parameters    :
* Changes       :
* Returns       :   status
*
*****************************************************************************/
STATUS iADKMediaCreatePlayer(ULONG opId, void *data);

/*****************************************************************************
* Function Name :   iADKMediaDestroyPlayer
* Description   :   Destroys the VOD player
*
* Parameters    :
* Changes       :
* Returns       :   status
*
*****************************************************************************/
STATUS iADKMediaDestroyPlayer(ULONG opId, void *data);

/*****************************************************************************
* Function Name :   iADKMediaSetSessionParameters
* Description   :   Set player session parameters
*
* Parameters    :   opId - Operation ID
*                   data - Pointer to data being set.
* Returns       :   status
*
*****************************************************************************/
STATUS iADKMediaSetSessionParameters(ULONG opId, void *data);

/*****************************************************************************
* Function Name :   iADKMediaStartPlayerSession
* Description   :   start player session
*
* Parameters    :
* Changes       :
* Returns       :   status
*
*****************************************************************************/
STATUS iADKMediaStartPlayerSession(ULONG opId, void *data);

/*****************************************************************************
* Function Name :   iADKMediaCreatePlayerSessionEx
* Description   :   Get session handle
*
* Parameters    :
* Changes       :
* Returns       :   status
*
*****************************************************************************/
STATUS iADKMediaCreatePlayerSessionEx(ULONG opId, void *data);

/*****************************************************************************
* Function Name :   iADKMediaDestroyPlayerSession
* Description   :   Destroys the VOD session
*
* Parameters    :
* Changes       :
* Returns       :   status
*
*****************************************************************************/
STATUS iADKMediaDestroyPlayerSession(ULONG opId, void *data);

/*****************************************************************************
* Function Name :   iADKMediaStartPlay
* Description   :   Starts playing from the Media server
*
* Parameters    :
* Changes       :
* Returns       :   status
*
*****************************************************************************/
STATUS iADKMediaStartPlay(ULONG opId, void *data);

/*****************************************************************************
* Function Name :   iADKMediaStopPlay
* Description   :   Stops playback
*
* Parameters    :
* Changes       :
* Returns       :   status
*
*****************************************************************************/
STATUS iADKMediaStopPlay(ULONG opId, void *data);

/*****************************************************************************
* Function Name :   iADKMediaSetPosition
* Description   :   Sets the position in the stream to play from
*
* Parameters    :
* Changes       :
* Returns       :   status
*
*****************************************************************************/
STATUS iADKMediaSetPosition(ULONG opId, void *data);

/*****************************************************************************
* Function Name :   iADKMediaSetSpeed
* Description   :   Sets the speed at which the stream should be played
*
* Parameters    :
* Changes       :
* Returns       :   status
*
*****************************************************************************/
STATUS iADKMediaSetSpeed(ULONG opId, void *data);

/*****************************************************************************
* Function Name :   iADKMediaGetPosition
* Description   :   Gets the current stream position
*
* Parameters    :
* Changes       :
* Returns       :   status
*
*****************************************************************************/
STATUS iADKMediaGetPosition(ULONG opId, void *data);

/*****************************************************************************
* Function Name :   iADKMediaGetDuration
* Description   :   Gets the current stream duration
*
* Parameters    :
* Changes       :
* Returns       :   status
*
*****************************************************************************/
STATUS iADKMediaGetDuration(ULONG opId, void *data);


/*****************************************************************************
* Function Name :   iADKMediaGetSpeed
* Description   :   Gets the stream speed
*
* Parameters    :
* Changes       :
* Returns       :   status
*
*****************************************************************************/
STATUS iADKMediaGetSpeed(ULONG opId, void *data);

/*****************************************************************************
* Function Name :   iADKMediaGetPlayerStreamStatus
* Description   :   Gets the status of stream
*
* Parameters    :   
* Changes       :
* Returns       :   status
*
*****************************************************************************/
STATUS iADKMediaGetPlayerStreamStatus(ULONG opId, void *data);

/*****************************************************************************
* Function Name :   iADKMediaGetPlayerErrorGroupCode
* Description   :   Get the group code for give error.
*
* Parameters    :
* Changes       :
* Returns       :   status
*
*****************************************************************************/
STATUS iADKMediaGetPlayerErrorGroupCode(ULONG opId, void *data);

/*****************************************************************************
* Function Name :   iADKMediaUpdatePlaybackInfo
* Description   :   To update the HTTP playback to Stream module 
*                   for state maintenance.
*
* Parameters    :
* Changes       :
* Returns       :   status
*
*****************************************************************************/
STATUS iADKMediaUpdatePlaybackInfo(ULONG opId, void *data);

