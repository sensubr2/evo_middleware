/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: RB streaming module API

  ===========================================================================
  VSS file:    $Workfile: rb_retainer.h $    $Revision: 0 $
  VSS last change:    $Author: mathus $    $Date: 06/18/13

\*****************************************************************************/

#ifndef _RBRETAINER_H_
#define _RBRETAINER_H_


/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */



/*****************************************************************************\
  \Definitions
\*****************************************************************************/
#if !defined(XPVR_FOLLOWME_RETAIN_DURATION)
#define XPVR_FOLLOWME_RETAIN_DURATION 30        /* default retain duration for follow me is 30 Minutes */
#endif

/*
RB Retainer sessions can be used by
STB (MW_MAX_SR), IPC (MAX_NUMBER_OF_VERTICAL_STREAMING_SESSIONS) and CDs (MAX_NUMBER_OF_HORIZONTAL_STREAMING_SESSIONS)
*/
#define RBRETAINER_MAX_SESSIONS    (MW_MAX_SR + MAX_NUMBER_OF_VERTICAL_STREAMING_SESSIONS + MAX_NUMBER_OF_HORIZONTAL_STREAMING_SESSIONS)

#define RETAIN_DURATION_DEFAULT             (30000)			/* retain duration for audio/substitle/resolution change is 30 Minutes */
#define RETAIN_DURATION_FOR_FOLLOW_ME       (XPVR_FOLLOWME_RETAIN_DURATION * MILI_PER_MIN)

#define FOLLOWME_POSITION_MAX               (0x7FFFFFFF)        /* The max size of the FOLLOWME_POSITION_MAX number(31 bit) */

/* Retain RB retainer operation types */
typedef enum RBRETAINER_OPERATION_TYPE_{
    RBRETAINER_OPERATION_TYPE_NONE,
    RBRETAINER_OPERATION_TYPE_FOLLOW_ME,     /* Retainer used for follow me */
    RBRETAINER_OPERATION_TYPE_AUDIO_SUBTITLE_RESOLUTION_CHANGE, /* Retainer used for audio/subtitle/resolution change */
    RBRETAINER_OPERATION_TYPE_LAST
} RBRETAINER_OPERATION_TYPE;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC XSTATUS RBRetainerInit(void);
/*!<
  \Description: Initialize the RB retain module

  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS RBRetainerTerm( _in_ XBOOL IsTerm, _in_ XRECORD_REASON StopRecReason );
/*!<
  \Description: Terminate the RB retain module

  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS RBRetainerStart (PLUGIN_SESSION_START_PARAM* st_param, PLAYER_SESSION_HANDLE* pHandle);
/*!<
  \Description: Start RB retaining

  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS RBRetainerNotify(_in_  E_PSC_EVENT event, _in_  PSC_EVENT_DATA * pEventData);
/*!<
  \Description: Notifiy RB retaining module about a change in PVR

  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS RBRetainerFindBySourceLocator (_in_ const XLOCATOR *p_locator,
                                                            _in_ RBRETAINER_OPERATION_TYPE type,
                                                            _out_ PLAYER_SESSION_HANDLE *pHandle);
/*!<
  \Description: Get RB retaining instance running on given source

  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS RBRetainerStop  (_in_ PLAYER_SESSION_HANDLE pHandle,_in_ PLAYER_STOP_MODE stop_mode, _in_ ULONG stop_error);
/*!<
  \Description: Stop RB retaining

  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

PUBFUNC XSTATUS RBRetainerReceiveMsg (_in_  XMSG *msg);


PUBFUNC XSTATUS RBRetainerGetFollowMePosition(_in_ XLOCATOR *pSrc, _out_ XDURATION *pFollowMePosition);
/*!<
  \Description: Get follow me position from RB

  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/



#endif /* _RBRETAINER_H_ */

