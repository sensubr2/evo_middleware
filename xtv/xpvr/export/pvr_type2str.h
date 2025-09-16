/*****************************************************************************\
  Copyright (C) 2004  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose:
	Set of functions for converting of variable different types to string.
  ===========================================================================
  \File       : pvr_type2str.h (copied parts from type2str.h from Xutils)
  \Created    : October 10, 2007
  \Author     : D.Feldstern
\*****************************************************************************/

#ifndef _PVR_TYPE_2_STR_H_
#define _PVR_TYPE_2_STR_H_

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include "type2str.h"

/* project include files */

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

#define LIVE_STAT_PREFIX_LEN			(sizeof("E_LIVE_STATE_")-1)
#define PANEL_XCON_STATUS_PREFIX_LEN	(sizeof("PANEL_XCON_STATUS_")-1)
#define PANEL_SIGNAL_STATUS_PREFIX_LEN	(sizeof("PANEL_SIGNAL_STATUS_")-1)
#define PANEL_TUNER_PREFIX_LEN			(sizeof("PANEL_TUNER_")-1)
#define PANEL_XCON_TYPE_PREFIX_LEN		(sizeof("PANEL_XCON_TYPE_")-1)
#define PANEL_MSG_PREFIX_LEN			(sizeof("PANEL_MSG_")-1)
#define PANEL_EVENT_PREFIX_LEN			(sizeof("PANEL_EVENT_")-1)

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

#ifdef TYPE_TO_STRING_ON

PUBFUNC char *TYPE2STR_XlocatorFile(_in_ const XLOCATOR_FILE *xlocatorFile,
										_out_ XSTRING str );
/*!<
\Description: generate debug string representing file reference.
\Parameters:
\- xlocatorFile : Pointer to the paramater to convert
\- str : The string
\Returns: str
\*---------------------------------------------------------------------------*/

/* === from live.c === */
PUBFUNC char *TYPE2STR_LiveState( _in_ /*LIVE_STATE*/int value );
/*!<
  \Description: returns the name of the enum in the paramater
  \Parameters:
      \- value : The paramater to convert
  \Returns: The string
\*---------------------------------------------------------------------------*/

PUBFUNC char *TYPE2STR_RecordInternalState( _in_ /*E_INTERNAL_REC*/ int value ); /* as in E_XCATALOG_PROP_INTERNAL_RECORD_STATUS */
/*!<
  \Description: returns the name of the enum in the paramater
  \Parameters:
      \- value : The paramater to convert
  \Returns: The string
\*---------------------------------------------------------------------------*/
PUBFUNC char *TYPE2STR_RecordState( _in_ /*RECORD_STATE*/ int value ); /* as in E_XCATALOG_PROP_RECORD_STATE */
/*!<
  \Description: returns the name of the enum in the paramater
  \Parameters:
      \- value : The paramater to convert
  \Returns: The string
\*---------------------------------------------------------------------------*/
PUBFUNC char *TYPE2STR_XpvrXconType( _in_ /*XPVR_XCON_TYPE*/ int value );
/*!<
  \Description: returns the name of the enum in the paramater
  \Parameters:
      \- value : The paramater to convert
  \Returns: The string
\*---------------------------------------------------------------------------*/

PUBFUNC char *TYPE2STR_XpvrXconStatus( _in_ /*XPVR_XCON_STATUS*/ int value );
/*!<
  \Description: returns the name of the enum in the paramater
  \Parameters:
      \- value : The paramater to convert
  \Returns: The string
\*---------------------------------------------------------------------------*/


/* === from pvp_fsm.c === */
/*
	PUBFUNC char *PANEL_STATE_2_STR( _in_ int value );
	PUBFUNC char *PANEL_EVENT_2_STR( _in_ int value );
*/
/* === from pvp_gen.c === */
PUBFUNC char *TYPE2STR_PanelXconStatus( _in_ /*PANEL_XCON_STATUS*/int value );
/*!<
  \Description: returns the name of the enum in the paramater
  \Parameters:
      \- value : The paramater to convert
  \Returns: The string
\*---------------------------------------------------------------------------*/
PUBFUNC char *TYPE2STR_PanelSignalStatus( _in_ /*PANEL_SIGNAL_STATUS*/int value );
/*!<
  \Description: returns the name of the enum in the paramater
  \Parameters:
      \- value : The paramater to convert
  \Returns: The string
\*---------------------------------------------------------------------------*/
PUBFUNC char *TYPE2STR_PanelTuner( _in_ /*PANEL_TUNER*/int value );
/*!<
  \Description: returns the name of the enum in the paramater
  \Parameters:
      \- value : The paramater to convert
  \Returns: The string
\*---------------------------------------------------------------------------*/
PUBFUNC char *TYPE2STR_PanelXconType( _in_ /*PANEL_XCON_TYPE*/int value );
/*!<
  \Description: returns the name of the enum in the paramater
  \Parameters:
      \- value : The paramater to convert
  \Returns: The string
\*---------------------------------------------------------------------------*/
PUBFUNC char *TYPE2STR_PanelMsgType( _in_ /*PANEL_MSG_TYPE*/int value );
/*!<
  \Description: returns the name of the enum in the paramater
  \Parameters:
      \- value : The paramater to convert
  \Returns: The string
\*---------------------------------------------------------------------------*/
/* === from pvp_rec.c === */
PUBFUNC char *TYPE2STR_PanelEventStatus( _in_ /*PANEL_EVENT_STATUS*/int value );
/*!<
  \Description: returns the name of the enum in the paramater
  \Parameters:
      \- value : The paramater to convert
  \Returns: The string
\*---------------------------------------------------------------------------*/
/* === from psctype.c === */
PUBFUNC char *TYPE2STR_Xmsg( _in_ const XMSG *msg );
/*!<
  \Description: convert message type to string. Note: str must be bigger then 35
  \Parameters:
      \- msg : Pointer to message to convert
  \Returns: The string
\*---------------------------------------------------------------------------*/
PUBFUNC char *TYPE2STR_XeventStatus( _in_ const XEVENT_STATUS event_stat );
/*!<
  \Description: convert the value of the enum to string
  \Parameters:
      \- event_stat : The paramater to convert
  \Returns: The string
\*---------------------------------------------------------------------------*/
PUBFUNC char *TYPE2STR_XrecordReason( _in_ const XRECORD_REASON reason );
/*!<
  \Description: convert the value of the enum to string
  \Parameters:
      \- reason : The paramater to convert
  \Returns: The string
\*---------------------------------------------------------------------------*/

/* hmm...
PKGFUNC XSTATUS CRID_ToString( _in_ XCRID_ID value, _out_ XCHAR *str );
*/

#else /* TYPE_TO_STRING_ON */

/* functions that return char * , in of one param */

#define TYPE2STR_LiveState(value)   ("\0")
#define TYPE2STR_RecordState(value)   ("\0")
#define TYPE2STR_RecordInternalState(value)   ("\0")
#define TYPE2STR_XpvrXconType(value)   ("\0")
#define TYPE2STR_XpvrXconStatus(value)   ("\0")
#define TYPE2STR_PanelXconStatus(value)   ("\0")
#define TYPE2STR_PanelSignalStatus(value)   ("\0")
#define TYPE2STR_PanelTuner(value)   ("\0")
#define TYPE2STR_PanelXconType(value)   ("\0")
#define TYPE2STR_PanelMsgType(value)   ("\0")
#define TYPE2STR_PanelEventStatus(value)   ("\0")
#define TYPE2STR_Xmsg(msg)   ("\0")
#define TYPE2STR_XeventStatus(event_stat)   ("\0")
#define TYPE2STR_XrecordReason(reason)   ("\0")

#endif /* TYPE_TO_STRING_ON */

#endif /* _PVR_TYPE_2_STR_H_ */
/* EOF */

