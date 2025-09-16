/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: Play http streaming module API

  ===========================================================================
  VSS file:    $Workfile: playhttp.h $    $Revision: 0 $
  VSS last change:    $Author: ruchid $    $Date: 09/01/2017

\*****************************************************************************/

#ifndef _PLAYHTTP_H_
#define _PLAYHTTP_H_


/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
/* project include files */
#include "uplayer.h"
#include "uplugin.h"
#include "type.h"
#include "apitype.h"
#include "content_util.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

#define PLAYHTTP_MAX_HANDLES_NUM   (5)

typedef XULONG	PLAYHTTP_HANDLE;

/* error codes */
#define PLAYHTTP_MODULE 112
#define PLAYHTTP_ERR_NOT_FOUND   X_ERR_CREATE(PLAYHTTP_MODULE, XSTATUS_NO_MATCH, "playhttp streaming: no matching handle found")
#define PLAYHTTP_ERR_ALREADY_RUNNING   X_ERR_CREATE(PLAYHTTP_MODULE, XSTATUS_CONNECTION_IS_USED, "playhttp streaming: is already running")
#define PLAYHTTP_ERR_PARAM_ERROR   X_ERR_CREATE(PLAYHTTP_MODULE, XSTATUS_INVALID_PARAMS, "playhttp streaming: bad parameters")
#define PLAYHTTP_ERR_NOT_RUNNING   X_ERR_CREATE(PLAYHTTP_MODULE, XSTATUS_CONNECTION_ISNT_USED, "playhttp: connection is not running")


#define PLAYHTTP_HANDLE_ILLEGAL   (0)

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC XSTATUS PlayHttp_Init( void );
/*!<
  \Description: Initialize the playhttp streaming module
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS PlayHttp_Term( _in_ XBOOL IsTerm, _in_ XRECORD_REASON StopRecReason );
/*!<
  \Description: Terminate the playhttp streaming module MUST NOT BE CALLED UNDER PSC CONTEXT !!!!!!
  \Returns: XSTATUS_OK on successful completion
            other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS PlayHttp_Notify(_in_ E_PSC_EVENT event, _in_ PSC_EVENT_DATA * pEventData );
/*!<
  \Description: Notify the playhttp streaming module about an event
  \Parameters:
  \- event : event
  \- eventData : event data
  \Returns: XSTATUS_OK on successful completion
            other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS PlayHttp_ReceiveMsg ( _in_ XMSG *msg );
/*!<
  \Description: Notify the playhttp streaming module about a received message
  \Parameters:
  \- msg : received message
  \Returns: XSTATUS_OK on successful completion
            other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XBOOL PlayHttp_IsInUse ( _in_ XCONNECTION xconn );
/*!<
  \Description: To check if the xconnection is used for recorded content http streaming 
  or not
  \Parameters:
  \- xconnection : xconnection 
  \Returns: XTRUE if given xconnection is used for reorded content http streaming
            XFALSE otherwise (may be for RB streaming)
\*===========================================================================*/

PUBFUNC XSTATUS PlayHttpIsFileUsedByAnyOtherActiveXcon(
                                        _in_ XCONNECTION    current_xcon,
                                        _in_ XCHAR          *file_name,
                                        _out_ XBOOL          *isused,
                                        _out_ XCONNECTION   *used_xconn);

#ifdef XTVSER_FEATURE_PVR_WITH_DRM
PUBFUNC XSTATUS PlayHttp_GetLicense( _in_ XCONNECTION xcon,_out_ XCONN_EXT_INFO *xconn_ext_info );
/*!<
  \Description: To get the license identifier for drm http streaming
  \Parameters :
  \- xconnection : xconnection 
  \Returns: XSTATUS_OK on successful completion
            other XSTATUS value if error occured
\*===========================================================================*/

PUBFUNC XSTATUS PlayHttp_GetEncryptionType( _in_ XCONNECTION xcon,_out_ XCONN_EXT_INFO *xconn_ext_info );
/*!<
  \Description: To get the encryption type of the recorded content
  \Parameters:
  \- xconnection : xconnection 
  \Returns : XSTATUS_OK on successful completion
            other XSTATUS value if error occured
\*===========================================================================*/

PUBFUNC XSTATUS PlayHttp_FindByXcon(_in_  XCONNECTION xcon,
                         _in_  PLAYHTTP_HANDLE prev_playHttp_handle,
                        _out_ PLAYHTTP_HANDLE * pplayHttp_handle);

PUBFUNC STATUS PlayHttpSetPosition(_in_  PLAYER_SESSION_HANDLE pHandle,
                                _in_  PLAYER_OFFSET pos_origin,
                                _in_  XLONG  pos_in_ms);

PUBFUNC STATUS PlayHttpGetPosition(_in_  _in_  PLAYER_SESSION_HANDLE pHandle,
                                             _out_ XLONG  *pPosition_in_ms);

PUBFUNC STATUS PlayHttpGetSpeed ( PLAYER_SESSION_HANDLE pHandle, LONG *speed );

PUBFUNC XSTATUS PlayHttp_GetFileName(_in_  PLAYHTTP_HANDLE httpPlay_handle,
                                    _out_ XUCHAR  *pFile_name);

#endif

PUBFUNC XSTATUS PlayHttp_GetProgram(_in_  PLAYHTTP_HANDLE playhhtp_handle,
                                          _out_ XPROGRAM_ID *pProg_id);
PUBFUNC XSTATUS PlayHttp_UpdateRBProgId(_in_  PLAYHTTP_HANDLE playhhtp_handle,
                                          _out_ XPROGRAM_ID pProg_id);

#endif /* _PLAYHTTP_H_ */

