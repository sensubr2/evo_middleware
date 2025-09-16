/******************************************************************************\

  Copyright (C) 2007: NDS Ltd.

  P R O P R I E T A R Y   C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published, adapted,
  or reproduced in any form or disclosed or issued to any third party

  ==============================================================================
  Module Name   	: ppc_source_key.c
  Originated by  	: Moshe Pfeffer
  Origination Date  : 12/2007
  ==============================================================================
  \Implementation Details: This module implements the PPC Source Key
  API. It is part of the PPC Framework. A source key represents a set of
  data items which refer to external entities being monitored
  by PPC Services. The role of the PPC Source Key is to isolate the data items
  referring to monitored external entities from the event processing which occurs
  in connection with events from those entities.

  The source key thus serves a dual role in the PPC Framework:

  (1) it identifies external entities subject to (or potentially subject to)
	  monitoring by the PPC (example: a prog_id identifies a download).

  (2) it helps to match events that occur against existing monitors so that those
      monitors may be: stopped or notified, as dictated by their configuration.
	  (example: download progress includes a prog_id which helps identify existing
	  monitors of the particular download.)

  (See PpcEVENT).

 \******************************************************************************/
/******************************************************************************\
  \Include files
\******************************************************************************/
#include "ppc_source_key.h"

/*****************************************************************************\
  Definitions
\*****************************************************************************/
XDEBUG_DEFINE_FILE("PPC_SOURCE_KEY", PVR)

/******************************************************************************\
  \Variables
\******************************************************************************/

/******************************************************************************\
  \Constants
\******************************************************************************/

/******************************************************************************\
  \Function prototypes
\******************************************************************************/

/******************************************************************************\
  \Function bodies
\******************************************************************************/

/**************************************************************************/
/*----------------------------------------------------------------------------*\
  External functions
\*----------------------------------------------------------------------------*/
PKGFUNC void PpcSourceKey_KeyInit(
				PPC_SOURCE_KEY *source_key)
{
	XDEBUG_DEFINE_FUNC("PpcSourceKey_KeyInit")
	source_key->prog_id			= XPROGRAM_ID_ILLEGAL;
	source_key->monitor_handle	= PPC_MONITOR_HANDLE_ILLEGAL;
}

/*----------------------------------------------------------------------------*/

PKGFUNC void PpcSourceKey_SetProgId(
				PPC_SOURCE_KEY *source_key,
				XPROGRAM_ID prog_id)
{
	source_key->prog_id = prog_id;
	return;
}

/*----------------------------------------------------------------------------*/

PKGFUNC void PpcSourceKey_SetMonitorHandle(
				PPC_SOURCE_KEY *source_key,
				PPC_MONITOR_HANDLE monitor_handle)
{
	source_key->monitor_handle = monitor_handle;
	return;
}

/*----------------------------------------------------------------------------*/

PKGFUNC XPROGRAM_ID PpcSourceKey_GetProgId(
				PPC_SOURCE_KEY source_key)
{
	return source_key.prog_id;
}

/*----------------------------------------------------------------------------*/

PKGFUNC PPC_MONITOR_HANDLE PpcSourceKey_GetMonitorHandle(
				PPC_SOURCE_KEY source_key)
{
	return source_key.monitor_handle;
}

/*----------------------------------------------------------------------------*/

PKGFUNC XBOOL PpcSourceKey_IsSame(PPC_SOURCE_KEY key1, PPC_SOURCE_KEY key2)
{
	return ((key1.monitor_handle == key2.monitor_handle) &&
			(key1.prog_id == key2.prog_id) ) ?
						XTRUE : XFALSE;
}
		
