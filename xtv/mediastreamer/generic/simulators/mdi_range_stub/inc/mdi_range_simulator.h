/*****************************************************************************\
  Copyright (C) 2004  : NDS Ltd.
 
  P R O P R I E T A R Y        C O N F I D E N T I A L
 
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
 
  ===========================================================================
  \Purpose: Simulator for the RequestPlaybackRange API of the MDI.
            Enables testing the security filter 

 
  ===========================================================================
  VSS file:    $Workfile:  $    $Revision:  $
  VSS last change:    $Author:  $    $Date:  $    $Modtime:  $
 
\*****************************************************************************/

#ifndef MDI_RANGE_SIMULATOR_H
#define MDI_RANGE_SIMULATOR_H


/*****************************************************************************\
  \Include files
\*****************************************************************************/

/* system include files */

/* project include files */
#include "meta_def.h"
#include "meta_rpl.h"
#include "meta_mst.h" /* api for media streamer - includes 
			 MetaConvertPacketToTime */
#include "meta_srv.h"
#include "ms_types.h"


/*****************************************************************************\
  \Definitions
\*****************************************************************************/

   
/*****************************************************************************\
    \Functions prototypes
\*****************************************************************************/

PUBFUNC META_STATUS RANGE_SIMULATOR_MetaRequestPlaybackRange(
    META_CONTEXT           contextHandle,
    META_PACKET_NUM        rangeStart,
    META_PACKET_NUM        rangeLength);

PUBFUNC META_STATUS RANGE_SIMULATOR_MetaSetPlaybackPacketNumber	(
    META_CONTEXT           contextHandle,
    META_PACKET_NUM	   packetNumber);

PUBFUNC META_STATUS RANGE_SIMULATOR_MetaRegPlayRangeNotify(
    META_FN_RANGE_NOTIFY   fnRangeNotify);

PUBFUNC META_STATUS RANGE_SIMULATOR_Init(void);

PUBFUNC void RANGE_SIMULATOR_MetaStartPlayback(void);
#endif /* MDI_RANGE_SIMULATOR_H */ 
