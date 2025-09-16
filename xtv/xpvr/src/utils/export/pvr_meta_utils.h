/******************************************************************************\

  Copyright (C) 2007: NDS Ltd.

  P R O P R I E T A R Y   C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published, adapted,
  or reproduced in any form or disclosed or issued to any third party

  ==============================================================================
  Module Name   	: pvr_meta_utils.h
  Originated by  	: Nir Bukai
  Origination Date  : 03/2007
  ==============================================================================
  \Implementation Details: This module implements differnt metadata utils used by 
   pvr 
 \******************************************************************************/

#ifndef PVR_META_UTILS_
#define PVR_META_UTILS_

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include "xtvtypes.h"

/* project include files */
#include "meta_srv.h"


/*****************************************************************************\
  \Definitions
\*****************************************************************************/


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
/*===========================================================================*/
PUBFUNC XSTATUS PVR_META_CloseMetaSession(_in_ META_SESSION meta_session);
/*!<
  \Description: Closes a session with MDI
  \Parameters: meta_session - hadnle to the metadata session to be closed
  \Returns: XSTATUS_OK if ok, other if error
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS PVR_META_OpenMetaSession(_in_ XUCHAR* file_name,
                                         _in_out_ META_SESSION *pMeta_session);
/*!<
  \Description: Opens a session with MDI
  \Parameters:  file_name - the session is opened by directory.
                meta_session - hadnle to the mdi session.
  \Returns: XSTATUS_OK if ok, other if error
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS  PVR_META_KBytes2Time(
						_in_ META_SESSION meta_session,
						_in_ XULONG		KBytes,
						_out_ XDURATION	*pTime);
/*!<
  \Description: converts kbytes to time (in millisecnds).
  \Parameters:  meta_session - handle to the mdi session.
                KBytes - given size in kb.
                pTime - time in milliseconds represnting given size in kb.
  \Returns: XSTATUS_OK if ok, other if error.
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS PVR_META_Time2KBytes(
						_in_ META_SESSION meta_session,
						_in_ XDURATION	pvr_time,
						_out_ XULONG		*pKBytes);
/*!<
  \Description: converts time in millisecnds to kbytes.
  \Parameters:  meta_session - handle to the mdi session.
                time - given time in milliseconds
                pKBytes - kbytes represnting given time.
  \Returns: XSTATUS_OK if ok, other if error.
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS  PVR_META_Bytes2Time(
						_in_ META_SESSION meta_session,
						_in_ XI64		*bytes,
						_out_ XDURATION	*pTime);
/*!<
  \Description: converts bytes to time (in millisecnds).
  \Parameters:  meta_session - handle to the mdi session.
                bytes - given size in kb.
                pTime - time in milliseconds represnting given size in kb.
  \Returns: XSTATUS_OK if ok, other if error.
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS PVR_META_Time2Bytes(
						_in_ META_SESSION meta_session,
						_in_ XDURATION	pvr_time,
						_out_ XI64		*pBytes);
/*!<
  \Description: converts time in millisecnds to bytes.
  \Parameters:  meta_session - handle to the mdi session.
                time - given time in milliseconds
                pBytes - kbytes represnting given time.
  \Returns: XSTATUS_OK if ok, other if error.
\*===========================================================================*/

#endif /* PVR_META_UTILS_ */
/* EOF */

