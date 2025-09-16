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
  the correct CW is loaded into the descrambler. In VOD this is done in
  conjunction with the Verifier; the verifier is in charge of regular smooth
  streaming and this filter helps out for a while every time that there was a 
  change of position or speed.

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
#include "meta_def.h"
#include "srcpush.h"
#include "destpush.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/


/* upcast macros */
#define VOD_SECURITY_UPCAST_FILTER(p_this) (&(p_this)->filter)
#define VOD_SECURITY_UPCAST_SRC_PUSH(p_this) (&(p_this)->src_push)
#define VOD_SECURITY_UPCAST_DEST_PUSH(p_this) (&(p_this)->dest_push)

#define MAX_PREPARED_CWS 4

/* security tap states */
typedef enum _TAP_ST
{
    E_TAP_ST_INVALID = 0,
    E_TAP_ST_CLEAR,
    E_TAP_ST_AUTOMATIC,
    E_TAP_ST_WAIT_DIFFERENT_RECM,
    E_TAP_ST_WAIT_FINISH_OLD_DATA,
    E_TAP_ST_WAIT_CW_PREPARED,
    E_TAP_ST_LAST
} TAP_ST;

/* verifier cw preparation states */
typedef enum _PREP_ST
{ 
    E_PREP_ST_INVALID = 0,
    E_PREP_ST_IDLE,
    E_PREP_ST_PREPARING,
    E_PREP_ST_PREPARING_B4_CANCEL,
    E_PREP_ST_LAST
} PREP_ST;

/* vod security filter */
typedef struct _VOD_SECURITY_FILTER
{
    MS_FILTER            	 filter;
    MS_SRC_PUSH     	 	 src_push;
    MS_DEST_PUSH    	 	 dest_push;
    MS_SRC_PUSH     		*p_attached_src;
    MS_DEST_PUSH    		*p_attached_dest;
    ITEM        		*p_item;
    TAP_ST       	 	 tap_state;    
    PREP_ST       	 	 prep_state;
    XBOOL        	 	 is_parsing;
    int      	 	 	 prepared_cws[MAX_PREPARED_CWS];
    /* read needed parameters, which may be kept for a while */
    DEST_PUSH_READ_NEEDED_INFO 	 read_needed_info;
    XBOOL                      	 is_read_in_progress;
} VOD_SECURITY_FILTER;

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
PUBFUNC MS_STATUS VOD_SECURITY_Construct(
    _in_ VOD_SECURITY_FILTER 	*p_this,
    _in_ const ITEM            	*p_item);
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

#endif /* VOD_SECURITY_H */
