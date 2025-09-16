/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details:

  ===========================================================================
  VSS file:    $Workfile: TVCoreWrapper.h $    $Revision:  $
  VSS last change:    $Author: Dbenkemo, Eorian $    $Date: 18/01/05 6:10p $    $Modtime:  $

\*****************************************************************************/

#ifndef _TVCOREWRAPPER_H_
#define _TVCOREWRAPPER_H_

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */

#include <string.h>

/* project include files */

#include "xtvtypes.h"
#include "tv_core.h"
#include "middleware.h"

#define SKY_SVL_ID               2

//extern XSTATUS XAPP_Debug ( _in_ XSTATUS status,  _in_ char * format, ...) ;


/*****************************************************************************\
  \Definitions
\*****************************************************************************/


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
XSTATUS XLOCATOR_WRAPPER( XLOCATOR_NULL null, 
                          XLOCATOR_EVENT event, 
                          XLOCATOR_FILE  file,
                          XLOCATOR_DECODER decoder, 
                          _out_ XLOCATOR *xlocator);
/*!<
  \Description: 
  \Parameters: 
      \- null : 
      \- event : 
      \- file : 
      \- decoder : 
      \- xlocator : 
  \Returns: 
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XLOCATOR_EVENT_WRAPPER(/* Sky */
                               XUCHAR  tag,
					                XUCHAR  event_id[2], 
					                XUCHAR  channel_key[2],
					                XUCHAR  service_list_id[2],
                               /* DTV */
					                XUCHAR  frequency_index,
				                   XUSHORT network,
                               XULONG  prog_object_id,
                               XULONG  channel_object_id,
                               XULONG  start_time,
	                            _out_ XLOCATOR_EVENT *xlocator_event);
/*!<
  \Description: returns XLOCATOR_EVENT according to its' definition in tv_core.h  
  \Parameters: 
      \- tag : 
      \- event_id[2] : 
      \- channel_key[2] : 
      \- service_list_id[2] : 
      \- frequency_index : 
      \- network : 
      \- prog_object_id : 
      \- channel_object_id : 
      \- start_time : 
      \- xlocator_event : 
  \Returns: 
\*===========================================================================*/

XSTATUS MW_EVENT_REF_WRAPPER (_in_ MWARE_SERVICE_REF service_ref, _in_ XTIME start_time, _in_ XUSHORT event_id, _out_ MW_EVENT_REF *mw_event_ref);
#ifdef JULIA_WORK
/*===========================================================================*/
XSTATUS MW_EVENT_REF_WRAPPER (/*Sky*/
                              XUSHORT channel_key,
                              XUSHORT svl_id,
                              XUSHORT reserved,
	                          XUSHORT event_id,
                              /* DTV*/
                              XUCHAR  frequency_index,
                              XUSHORT network,
                              XTIME   start_time,
                              _out_ MW_EVENT_REF *mw_event_ref);
/*!<
  \Description: 
  \Parameters: 
      \- channel_key : 
      \- svl_id : 
      \- reserved : 
      \- event_id : 
      \- frequency_index : 
      \- network : 
      \- start_time : 
      \- mw_event_ref : 
  \Returns: 
\*===========================================================================*/
#endif 
#endif /* _TVCOREWRAPPER_H_ */

