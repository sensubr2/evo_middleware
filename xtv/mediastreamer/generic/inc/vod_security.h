/*****************************************************************************\
  Copyright (C) 2004  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: Vod Security filter header file.
  This filter is in charge of:
  Making sure that content will pass through the demux/descrambler only if
  the correct CW is loaded into the descrambler. In VOD this is done directly
  with the Verifier.

  ===========================================================================
  VSS file:    $Workfile: srcdisk.h $    $Revision: 5 $
  VSS last change:    $Author: Ymirsky $    $Date: 5/31/04 9:39a $    $Modtime: 5/24/04 8:42a $

\*****************************************************************************/

#ifndef VOD_SECURITY_H
#define VOD_SECURITY_H


/*****************************************************************************\
  \Include files
\*****************************************************************************/

/* system include files */


/* project include files */
#include "srcpush.hpp"
#include "destpush.hpp"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/


/* upcast macros */
#define VOD_SECURITY_UPCAST_FILTER(p_this) (&(p_this)->filter)
#define VOD_SECURITY_UPCAST_SRC_PUSH(p_this) (&(p_this)->src_push)
#define VOD_SECURITY_UPCAST_DEST_PUSH(p_this) (&(p_this)->dest_push)


/* security tap states */
typedef enum _TAP_STATE
{
    E_TAP_STATE_INVALID = 0,
    E_TAP_STATE_CLEAR,
    E_TAP_STATE_IN_RANGE,
    E_TAP_STATE_WAIT_CW,
    E_TAP_STATE_WAIT_CW_CLOSING,
    E_TAP_STATE_STALLING_READ_NEEDED,
    E_TAP_STATE_LAST
} TAP_STATE;

/* vod security filter */
struct _VOD_SECURITY_FILTER;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC MS_STATUS VOD_SECURITY_Init(void);
/*!<
  \Description: Initialize the vod_security class.
  \Parameters:
  \Returns: MS_STATUS_OK, MS_STATUS_ERROR
  \*===========================================================================*/

/*===========================================================================*/
PUBFUNC void VOD_SECURITY_Term(void);
/*!<
  \Description: Terminates the VOD_SECURITY class.
  \*===========================================================================*/

/*===========================================================================*/
PUBFUNC MS_STATUS VOD_SECURITY_DeclareMemory(int num_instances);
/*!<
  \Description: Uses Memory Manager to declare any additional memory required by
		filter, e.g. for dynamic allocation of polymorphic objects.
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC MS_STATUS VOD_SECURITY_Construct(_in_ VOD_SECURITY_FILTER  *p_this,
					 _in_ ITEM                 *p_item);
/*!<
  \Description: Initialize a newly created vod_security object.
  \Parameters:
  \- p_this : Pointer to this filter
  \Returns: MS_STATUS_OK, MS_STATUS_ERROR
  \*===========================================================================*/

/*===========================================================================*/
PUBFUNC void VOD_SECURITY_Destruct(_in_ VOD_SECURITY_FILTER *p_this);
/*!<
  \Description: cleanup vod_security object before deletion.
  \Parameters:
  \- p_this : the filter object to close.
  \Returns: void
  \*===========================================================================*/

/*===========================================================================*/
PUBFUNC void VOD_SECURITY_SetSpeed(_in_ VOD_SECURITY_FILTER 	*p_this,
				   _in_ int32_t             	 speed);
/*!<
  \Description: cleanup vod_security object before deletion.
  \Parameters:
  \- p_this : the filter object to close.
  \- speed : the speed to set
  \Returns: void
  \*===========================================================================*/

/*===========================================================================*/
PUBFUNC void VOD_SECURITY_SetPosition(_in_  VOD_SECURITY_FILTER  *p_this,
				      _in_  XI64                 offset,
				      _in_  MS_REF_POINT         ref_point);
/*!<
  \Description: Asks the transition controller to change the position to the
  specified time offset.
  \Parameters:
  \- p_this : Pointer to this object
  \- offset : The position measured in time from the specified reference point.
  \- ref_point : Reference point from which the specified time offset will
  be calculated.
\*===========================================================================*/

#endif /* VOD_SECURITY_H */
