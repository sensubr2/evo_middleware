/*****************************************************************************\
Copyright (C) 2003  : NDS Ltd.

P R O P R I E T A R Y        C O N F I D E N T I A L

The copyright of this document is vested in NDS Ltd. without whose prior
written permission its contents must not be published,adapted
or reproduced in any form or disclosed or issued to any third party.

===========================================================================
\Implementation details: This filter implements Src_Push and Dest_Push
interfaces. It functions as a 'security tap' to stall read_needed requests
if the appropriate CW is not prepared & applied yet.
During the regular VOD streaming all CW preperation is done by the Verifier,
we interact with the Verifier only during speed/position transitions.

Upon receiving a SetSpeed/Position command, the filter asks the verifier to
prepare the appropriate CW for the new speed/position. If a read needed
request arrives before the CW is ready, it is stalled, until CW is ready.

===========================================================================
VSS file:    $Workfile: $    $Revision: $
VSS last change:    $Author: $    $Date: $    $Modtime: $

\*****************************************************************************/

/* #define XDEBUG_CONFIG_COMPILE_LEVEL 6 */

/*****************************************************************************\
\Include files
\*****************************************************************************/
/* system include files */
#include <string.h>
#include <stddef.h>

/* project include files */
/* #include verifier header */
#include "ms_xdebug.h"
#include "ms_types.h"
#include "srcpush.h"
#include "destpush.h"
#include "item_mgr.h"
#include "item.h"
#include "graphs.h"
#include "config_mgr.h"
#include "vod_security.h"
#include "ms_common.hpp"

/*****************************************************************************\
\Definitions
\*****************************************************************************/

#define VOD_SECURITY_DOWNCAST_FILTER(p_filter) \
(VOD_SECURITY_FILTER*)(((char *)(p_filter)) \
-offsetof(VOD_SECURITY_FILTER, filter))

#define VOD_SECURITY_DOWNCAST_SRC_PUSH(p_src_push) \
(VOD_SECURITY_FILTER*)(((char *)(p_src_push)) \
-offsetof(VOD_SECURITY_FILTER, src_push))

#define VOD_SECURITY_DOWNCAST_DEST_PUSH(p_dest_push) \
(VOD_SECURITY_FILTER*)(((char *)(p_dest_push)) \
-offsetof(VOD_SECURITY_FILTER, dest_push))

#define IS_CONTAINED(p_contained, p_container) \
(XI64GE(&(p_contained)->low, &(p_container)->low)&& \
(!XI64GR(&(p_contained)->high, &(p_container)->high)))


typedef enum _TAP_EVENT_TAG
{
    E_TAP_EVENT_INVALID_TAG = 0,
    E_TAP_EVENT_SET_SPEED_TAG,
    E_TAP_EVENT_SET_POS_TAG,
    E_TAP_EVENT_READ_NEEDED_TAG,
    E_TAP_EVENT_CANCEL_READ_NEEDED_TAG,
    E_TAP_EVENT_DATA_WAS_READ_TAG,
    E_TAP_EVENT_CW_READY_TAG,
    E_TAP_EVENT_VERIFIER_SESSION_OPENED,
    E_TAP_EVENT_CLOSE_VERIFIER_SESSION,
    E_TAP_EVENT_LAST_TAG
} TAP_EVENT_TAG;

typedef struct _TAP_EVENT_DATA_WAS_READ
{
    MS_STATUS                          	 ms_status;
    const SRC_PUSH_DATA_WAS_READ_INFO 	*p_info;
} TAP_EVENT_DATA_WAS_READ;

typedef struct _TAP_EVENT_READ_NEEDED
{
    const DEST_PUSH_READ_NEEDED_INFO 	*p_info;
} TAP_EVENT_READ_NEEDED;

typedef struct _TAP_EVENT_SET_SPEED
{
    int32_t       speed;
} TAP_EVENT_SET_SPEED;

typedef struct _TAP_EVENT_SET_POSITION
{
    XI64           offset;
    MS_REF_POINT   ref_point;
} TAP_EVENT_SET_POSITION;

typedef struct _TAP_EVENT
{
    TAP_EVENT_TAG 	tag;
    union
    {
	TAP_EVENT_DATA_WAS_READ data_was_read;
	TAP_EVENT_READ_NEEDED 	read_needed;
	TAP_EVENT_SET_POSITION  set_position;
	TAP_EVENT_SET_SPEED     set_speed;
    } u;
} TAP_EVENT;


/*****************************************************************************\
\Constants
\*****************************************************************************/
/* XDEBUG file id - for filtering of debug output for this source file */
XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_MS_VOD_SECURITY_FILE_ID, "VOD_SECURITY");

/*****************************************************************************\
\Variables
\*****************************************************************************/

static MS_FILTER_VIRTUAL_TABLE     FilterVt;
static MS_SRC_PUSH_VIRTUAL_TABLE   SrcPushVt;
static MS_DEST_PUSH_VIRTUAL_TABLE  DestPushVt;

/*****************************************************************************\
\Functions prototypes
\*****************************************************************************/


/*****************************************************************************\
\Filter interface implementation
\*****************************************************************************/
PRVFUNC void FilterAttach(_in_ MS_FILTER           *p_filter,
			  _in_ ITEM                *p_item,
			  _in_ ATTACH_FILTER_TYPE  type,
			  _in_ void                *p_other);

PRVFUNC void FilterDetach(_in_ MS_FILTER   *p_filter,
			  _in_ ITEM        *p_item,
			  _in_ ATTACH_FILTER_TYPE  type);

PRVFUNC MS_FILTER *FilterGetSource(_in_ MS_FILTER    *p_filter,
				   _in_ ITEM         *p_item);

PRVFUNC MS_FILTER *FilterGetDest(_in_ MS_FILTER   *p_filter,
				 _in_ ITEM        *p_item);

PRVFUNC void FilterDestruct (_in_ MS_FILTER *p_filter);

PRVFUNC void FilterCommand(_in_ MS_FILTER *p_filter,
			   _in_ CMD       *p_cmd);

/*****************************************************************************\
\SrcPush interface implementation
\*****************************************************************************/

PRVFUNC void SrcPushAttachDest(_in_ MS_SRC_PUSH     *p_src_push,
			       _in_ ITEM            *p_item,
			       _in_ MS_DEST_PUSH    *p_attached_dest);

PRVFUNC void SrcPushDetachDest(_in_ MS_SRC_PUSH     *p_src_push,
			       _in_ ITEM            *p_item);

PRVFUNC MS_FILTER *SrcPushGetFilter(_in_  MS_SRC_PUSH    *p_src_push);

PRVFUNC void SrcPushCommand(_in_ MS_SRC_PUSH       *p_src_push,
			    _in_ MS_DEST_PUSH      *p_caller,
			    _in_ const SRC_CMD     *p_command);

PRVFUNC void SrcPushQueryProp(_in_ MS_SRC_PUSH     *p_src_push,
			      _in_ MS_DEST_PUSH    *p_caller,
			      _in_ SRC_PUSH_QUERY  *p_query);

PRVFUNC void SrcPushSetThreshold(_in_ MS_SRC_PUSH   *p_src_push,
				 _in_ MS_DEST_PUSH  *p_caller,
				 _in_ XULONG        num_bytes);

PRVFUNC void SrcPushDataWasRead(
    _in_ MS_SRC_PUSH                  		*p_src_push,
    _in_ MS_DEST_PUSH                 		*p_caller,
    _in_ MS_STATUS                     		 ms_status,
    _in_ const SRC_PUSH_DATA_WAS_READ_INFO 	*p_info);

PRVFUNC void SrcPushEmptyBuffersDone(
    _in_ MS_SRC_PUSH  				*p_src_push,
    _in_ MS_DEST_PUSH 				*p_caller,
    _in_ MS_STATUS     				 ms_status);

/*****************************************************************************\
\Dest Push interface implementation
\*****************************************************************************/

PRVFUNC void DestPushAttachSource( _in_ MS_DEST_PUSH   *p_dest_push,
				   _in_ ITEM           *p_item,
				   _in_ MS_SRC_PUSH    *p_src);

PRVFUNC void DestPushDetachSource(_in_ MS_DEST_PUSH    *p_dest_push,
				  _in_ ITEM            *p_item);

PRVFUNC MS_FILTER *DestPushGetFilter(_in_  MS_DEST_PUSH  *p_dest_push);

PRVFUNC void DestPushCommand(_in_ MS_DEST_PUSH      *p_dest_push,
			     _in_ MS_SRC_PUSH       *p_caller,
			     _in_ const DEST_CMD    *p_command);

PRVFUNC void DestPushQueryProp(_in_ MS_DEST_PUSH    *p_dest_push,
			       _in_ MS_SRC_PUSH     *p_caller,
			       _in_ DEST_QUERY      *p_query);

PRVFUNC void DestPushReadNeeded(
    _in_ MS_DEST_PUSH                     *p_dest_push,
    _in_ MS_SRC_PUSH                      *p_caller,
    _in_ const DEST_PUSH_READ_NEEDED_INFO *p_info);

PRVFUNC void DestPushCancelReadNeeded(_in_ MS_DEST_PUSH     *p_dest_push,
				      _in_ MS_SRC_PUSH      *p_caller);

PRVFUNC void DestPushEmptyBuffers(_in_ MS_DEST_PUSH  *p_dest_push,
				  _in_ MS_SRC_PUSH   *p_caller);

/*****************************************************************************\
\Internal private functions prototypes
\*****************************************************************************/
/* tap fsm */
PRVFUNC void TapFsm(_in_ VOD_SECURITY_FILTER 	*p_this,
		    _in_ TAP_EVENT 		*p_event);

PRVFUNC void HandleTapEventVerifierSessionOpened(_in_ VOD_SECURITY_FILTER  *p_this);

PRVFUNC void HandleTapEventSetSpeed(_in_ VOD_SECURITY_FILTER 	*p_this,
				    _in_ TAP_EVENT_SET_SPEED	*p_set_speed);

PRVFUNC void HandleTapEventSetPosition(
    _in_ VOD_SECURITY_FILTER 	*p_this,
    _in_ TAP_EVENT_SET_POSITION 	*p_set_position);

PRVFUNC void HandleTapEventReadNeeded(
    _in_ VOD_SECURITY_FILTER 	*p_this,
    _in_ TAP_EVENT_READ_NEEDED 	*p_read_needed);

PRVFUNC void HandleTapEventCancelReadNeeded(_in_ VOD_SECURITY_FILTER 	*p_this);

PRVFUNC void HandleTapEventDataWasRead(
    _in_ VOD_SECURITY_FILTER 		*p_this,
    _in_ TAP_EVENT_DATA_WAS_READ 	*p_data_was_read);

PRVFUNC void HandleTapEventCwReady(_in_ VOD_SECURITY_FILTER  *p_this);

PRVFUNC void HandleTapEventCloseVerifierSession(_in_ VOD_SECURITY_FILTER  *p_this);

PRVFUNC void TapFsmChangeState(_in_ VOD_SECURITY_FILTER *p_this,
			       _in_ TAP_STATE         	 new_state);

/* generic private functions */
PRVFUNC void SendReadNeeded(_in_ VOD_SECURITY_FILTER 			*p_this,
			    _in_ const DEST_PUSH_READ_NEEDED_INFO 	*p_read_needed_info);

PRVFUNC void StoreReadNeeded(_in_ VOD_SECURITY_FILTER 			*p_this,
			     _in_ const DEST_PUSH_READ_NEEDED_INFO 	*p_read_needed_info);

PRVFUNC void SendCancelReadNeeded(_in_ VOD_SECURITY_FILTER 	*p_this);

PRVFUNC void SendStoredDataWasRead(_in_ VOD_SECURITY_FILTER 	*p_this);

PRVFUNC void SendDataWasRead(_in_ VOD_SECURITY_FILTER 			*p_this,
			     _in_ MS_STATUS              	 	 ms_status,
			     _in_ const SRC_PUSH_DATA_WAS_READ_INFO 	*p_info);

PRVFUNC void SendVerifierSessionClosed(_in_ VOD_SECURITY_FILTER *p_this);

PRVFUNC void SendSpeedCommand(_in_ VOD_SECURITY_FILTER *p_this, _in_ int speed);

PRVFUNC void PrepareCw(_in_ VOD_SECURITY_FILTER *p_this);

/* PRVFUNC void VerifierSessionOpenedCallback(_in_ VOD_SECURITY_FILTER *p_this); */

PRVFUNC void CwPreparedCallBack(_in_ VOD_SECURITY_FILTER *p_this);

/* jobs handlers */
PRVFUNC void HandleCloseVerifierSessionJob(
    uint32_t        job_id,
    JOB_OPERATION   operation,
    void           *p_user_data);


/* Printing functions */
/* printing functions are not compiled in non_debug version */
#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)
PRVFUNC const char 	*TapStateToString(_in_ TAP_STATE      tap_state);
#endif
#if (XDEBUG_CONFIG_COMPILE_LEVEL >= XDEBUG_LEVEL_TRACE2)
PRVFUNC const char 	*TapEventToString(_in_ TAP_EVENT_TAG  event_tag);
#endif /* end of if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE) */

/*****************************************************************************\
\Functions bodies
\*****************************************************************************/


/*===========================================================================*/
PUBFUNC MS_STATUS VOD_SECURITY_Init(void)
{
    XDEBUG_DEFINE_FUNC_INFO("VOD_SECURITY_Init");
    MS_STATUS 	ms_status = MS_STATUS_OK;
    XDEBUG_TRACE3_0("");

    FilterVt.filter_attach     = FilterAttach;
    FilterVt.filter_detach     = FilterDetach;
    FilterVt.filter_get_dest   = FilterGetDest;
    FilterVt.filter_get_source = FilterGetSource;
    FilterVt.filter_destruct   = FilterDestruct;
    FilterVt.filter_command    = FilterCommand;

    SrcPushVt.source_push_attach_dest 	     = SrcPushAttachDest;
    SrcPushVt.source_push_detach_dest 	     = SrcPushDetachDest;
    SrcPushVt.source_push_get_filter 	     = SrcPushGetFilter;
    SrcPushVt.source_push_command 	     = SrcPushCommand;
    SrcPushVt.source_push_query_prop 	     = SrcPushQueryProp;
    SrcPushVt.source_push_set_threshold      = SrcPushSetThreshold;
    SrcPushVt.source_push_data_was_read      = SrcPushDataWasRead;
    SrcPushVt.source_push_empty_buffers_done = SrcPushEmptyBuffersDone;


    DestPushVt.dest_push_attach_source = DestPushAttachSource;
    DestPushVt.dest_push_detach_source 	    = DestPushDetachSource;
    DestPushVt.dest_push_get_filter 	    = DestPushGetFilter;
    DestPushVt.dest_push_command 	    = DestPushCommand;
    DestPushVt.dest_push_query_prop 	    = DestPushQueryProp;
    DestPushVt.dest_push_read_needed 	    = DestPushReadNeeded;
    DestPushVt.dest_push_cancel_read_needed = DestPushCancelReadNeeded;
    DestPushVt.dest_push_empty_buffers 	    = DestPushEmptyBuffers;

    /* register job handlers */
    ITEM_RegisterFilterJobHandler(MS_JOB_ID_CLOSE_VERIFIER_SESSION,
				  E_MS_FILTER_TYPE_VOD_SECURITY,
				  HandleCloseVerifierSessionJob);

    return ms_status;
}

/*===========================================================================*/
PUBFUNC void VOD_SECURITY_Term(void)
{
}

/*===========================================================================*/
PUBFUNC MS_STATUS VOD_SECURITY_DeclareMemory(int num_instances)
{
    /* This filter has no additional allocations */
    return MS_STATUS_OK;
}

/*===========================================================================*/
PUBFUNC MS_STATUS VOD_SECURITY_Construct(_in_ VOD_SECURITY_FILTER  *p_this,
					 _in_ ITEM                 *p_item)
{
    XDEBUG_DEFINE_FUNC_INFO("VOD_SECURITY_Construct");

    XDEBUG_TRACE3_1("IN p_this= %p\n", p_this);

    /* initialize fields */
    memset(p_this, 0, sizeof(VOD_SECURITY_FILTER));

    p_this->filter.p_vt = &FilterVt;
    p_this->src_push.p_vt = &SrcPushVt;
    p_this->dest_push.p_vt = &DestPushVt;
    p_this->filter.type = E_MS_FILTER_TYPE_VOD_SECURITY;
    p_this->p_item = p_item;

    /* initialize state machines */
    p_this->tap_state = E_TAP_STATE_CLEAR;

    return MS_STATUS_OK;
}

/*===========================================================================*/
PUBFUNC void VOD_SECURITY_Destruct(VOD_SECURITY_FILTER *p_this)
{
    XDEBUG_DEFINE_FUNC_INFO("VOD_SECURITY_Destruct");

    XDEBUG_TRACE3_1("p_this= %p\n", p_this);
    memset(p_this, 0, sizeof(*p_this));

    return;
}


/*===========================================================================*/
PUBFUNC void VOD_SECURITY_SetSpeed(_in_ VOD_SECURITY_FILTER 	*p_this,
				   _in_ int32_t 		 speed)
{
    TAP_EVENT event;

    /* setup event */
    event.tag = E_TAP_EVENT_SET_SPEED_TAG;
    event.u.set_speed.speed = speed;
    /* send event to fsm */
    TapFsm(p_this, &event);
}


/*===========================================================================*/
PUBFUNC void VOD_SECURITY_SetPosition(_in_ VOD_SECURITY_FILTER 	*p_this,
				      _in_ XI64 		 offset,
				      _in_ MS_REF_POINT          ref_point)
{
    TAP_EVENT event;

    /* setup event */
    event.tag = E_TAP_EVENT_SET_POS_TAG;
    event.u.set_position.offset = offset;
    event.u.set_position.ref_point = ref_point;
    /* send event to fsm */
    TapFsm(p_this, &event);
}


/**************************   PRIVATE FUNCS       ****************************/


/*---------------------------------------------------------------------------*/
PRVFUNC void FilterAttach(_in_ MS_FILTER           *p_filter,
			  _in_ ITEM        *p_item,
			  _in_ ATTACH_FILTER_TYPE  type,
			  _in_ void                *p_other)
{
    XDEBUG_DEFINE_FUNC_INFO("FilterAttach");
    VOD_SECURITY_FILTER* p_this = VOD_SECURITY_DOWNCAST_FILTER(p_filter);
    MS_FILTER *p_other_filter;
    MS_DEST_PUSH *p_other_dest_push;
    MS_SRC_PUSH *p_other_src_push;

    switch (type) {
	case E_ATTACH_DEST_FILTER:
	    p_other_filter = (MS_FILTER*)p_other;
	    FILTER_AttachFilter(
		p_other, p_item, E_ATTACH_SOURCE_PUSH,
		(void*)VOD_SECURITY_UPCAST_SRC_PUSH(p_this));
	    break;
	case E_ATTACH_DEST_PUSH:
	    p_other_dest_push = (MS_DEST_PUSH*)p_other;
	    DESTPUSH_AttachSource(p_other_dest_push, p_item,
				  VOD_SECURITY_UPCAST_SRC_PUSH(p_this));
	    break;
	case E_ATTACH_SOURCE_FILTER:
	    p_other_filter = (MS_FILTER*)p_other;
	    FILTER_AttachFilter(
		p_other, p_item, E_ATTACH_DEST_PUSH,
		(void*)VOD_SECURITY_UPCAST_DEST_PUSH(p_this));
	    break;
	case E_ATTACH_SOURCE_PUSH:
	    p_other_src_push = (MS_SRC_PUSH*)p_other;
	    SRCPUSH_AttachDest(p_other_src_push, p_item,
			       VOD_SECURITY_UPCAST_DEST_PUSH(p_this));
	    break;

	case E_ATTACH_SOURCE_PULL:
	case E_ATTACH_DEST_PULL:
	case E_ATTACH_COPIER:
	    MS_ASSERT_ZERO("invalid attach filter type");
	    break;
    }
    return;
}


/*===========================================================================*/
PRVFUNC void FilterDetach(_in_ MS_FILTER           *p_filter,
			  _in_ ITEM                *p_item,
			  _in_ ATTACH_FILTER_TYPE  type)
{
    XDEBUG_DEFINE_FUNC_INFO("FilterDetach");
    VOD_SECURITY_FILTER *p_this = VOD_SECURITY_DOWNCAST_FILTER(p_filter);

    switch (type) {
	case E_ATTACH_DEST_FILTER:
	    SRCPUSH_DetachDest(VOD_SECURITY_UPCAST_SRC_PUSH(p_this),
			       p_item);
	    break;
	case E_ATTACH_SOURCE_FILTER:
	    DESTPUSH_DetachSource(VOD_SECURITY_UPCAST_DEST_PUSH(p_this),
				  p_item);
	    break;

	case E_ATTACH_SOURCE_PULL:
	case E_ATTACH_DEST_PULL:
	case E_ATTACH_SOURCE_PUSH:
	case E_ATTACH_DEST_PUSH:
	case E_ATTACH_COPIER:
	    MS_ASSERT_ZERO("invalid detach filter type");
	    break;
    }
    return;
}


/*---------------------------------------------------------------------------*/
PRVFUNC MS_FILTER *FilterGetSource(_in_ MS_FILTER    *p_filter,
				   _in_ ITEM         *p_item)
{
    XDEBUG_DEFINE_FUNC_INFO("FilterGetSource");

    VOD_SECURITY_FILTER *p_this = VOD_SECURITY_DOWNCAST_FILTER(p_filter);

    XDEBUG_TRACE3_2("IN p_this= %p, p_item= %p \n", p_this, p_item);

    return SRCPUSH_GetFilter(p_this->p_attached_src);
}

/*---------------------------------------------------------------------------*/
PRVFUNC MS_FILTER *FilterGetDest   (MS_FILTER    *p_filter,
				    ITEM         *p_item)
{
    XDEBUG_DEFINE_FUNC_INFO("FilterGetDest");

    VOD_SECURITY_FILTER *p_this = VOD_SECURITY_DOWNCAST_FILTER(p_filter);

    XDEBUG_TRACE3_2("IN p_this= %p, p_item= %p \n", p_this, p_item);
    return DESTPUSH_GetFilter(p_this->p_attached_dest);
}

/*---------------------------------------------------------------------------*/
PRVFUNC void FilterDestruct (_in_ MS_FILTER *p_filter)
/*!<
  \Description: See in Filter.h
  \Parameters:
  \- p_filter :
  \- p_item :
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    VOD_SECURITY_Destruct(VOD_SECURITY_DOWNCAST_FILTER(p_filter));
    return;
}

/*---------------------------------------------------------------------------*/
PRVFUNC void FilterCommand(_in_ MS_FILTER *p_filter,
			   _in_ CMD       *p_cmd)
{
    XDEBUG_DEFINE_FUNC_INFO("FilterCommand");

    VOD_SECURITY_FILTER *p_this = VOD_SECURITY_DOWNCAST_FILTER(p_filter);

    MS_ASSERT(p_cmd->type >= E_CMD_TYPE_INVALID &&
		  p_cmd->type <= E_CMD_TYPE_LAST);

    switch (p_cmd->type)
    {
	case E_CMD_TYPE_SOURCE:
	    SrcPushCommand(VOD_SECURITY_UPCAST_SRC_PUSH(p_this),
			   NULL,
			   &p_cmd->data.src_cmd);
	    break;
	case E_CMD_TYPE_DEST:
	    DestPushCommand(VOD_SECURITY_UPCAST_DEST_PUSH(p_this),
			    NULL,
			    &p_cmd->data.dest_cmd);
	    break;
	case E_CMD_TYPE_INVALID:
	case E_CMD_TYPE_LAST:
	    MS_ASSERT_ZERO("unknown command type");
	    break;
    }
    return;
}

/*****************************************************************************\
\SrcPush interface implementation
\*****************************************************************************/

/*---------------------------------------------------------------------------*/
PRVFUNC void SrcPushAttachDest(_in_ MS_SRC_PUSH  *p_src_push,
			       _in_ ITEM         *p_item,
			       _in_ MS_DEST_PUSH *p_attached_dest)
/*!<
  \Description: See in srcpush.h
  \Parameters:
  \- p_src_push :
  \- p_item :
  \- p_attached_dest :
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("SrcPushAttachDest");

    VOD_SECURITY_FILTER *p_this = VOD_SECURITY_DOWNCAST_SRC_PUSH(p_src_push);

    XDEBUG_TRACE3_3("IN p_src_push = 0x%x, p_item = 0x%x, "
		    "p_attached_dest= 0x%x\n", p_src_push, p_item,
		    p_attached_dest);

    p_this->p_attached_dest = p_attached_dest;

    return;
}

/*---------------------------------------------------------------------------*/
PRVFUNC void SrcPushDetachDest(_in_ MS_SRC_PUSH   *p_src_push,
			       _in_ ITEM          *p_item)
/*!<
  \Description: See in srcpush.h
  \Parameters:
  \- p_src_push :
  \- p_item :
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("SrcPushDetachDest");

    VOD_SECURITY_FILTER *p_this = VOD_SECURITY_DOWNCAST_SRC_PUSH(p_src_push);

    XDEBUG_TRACE3_2("IN p_src_push = 0x%x, p_item = 0x%x\n", p_src_push,
		    p_item);

    p_this->p_attached_dest = XNULL;

    return;
}

/*---------------------------------------------------------------------------*/
PRVFUNC MS_FILTER *SrcPushGetFilter(_in_  MS_SRC_PUSH    *p_src_push)
/*!<
  \Description: See in srcpush.h
  \Parameters:
  \- p_src_push :
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    VOD_SECURITY_FILTER *p_this = VOD_SECURITY_DOWNCAST_SRC_PUSH(p_src_push);

    return VOD_SECURITY_UPCAST_FILTER(p_this);
}

/*---------------------------------------------------------------------------*/
PRVFUNC void SrcPushCommand(_in_ MS_SRC_PUSH    *p_src_push,
			    _in_ MS_DEST_PUSH   *p_caller,
			    _in_ const SRC_CMD  *p_command)
/*!<
  \Description: See in srcpush.h
  \Parameters:
  \- p_src_push :
  \- p_caller :
  \- command :
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("SrcPushCommand");
    VOD_SECURITY_FILTER *p_this = VOD_SECURITY_DOWNCAST_SRC_PUSH(p_src_push);

    XDEBUG_TRACE3_3("IN p_src_push = 0x%x, p_caller = 0x%x, "
		    "p_command->tag = %d\n",
		    p_src_push, p_caller, p_command->tag);

    MS_ASSERT(p_command->tag > E_SRC_CMD_UNDEF_TAG &&
		  p_command->tag < E_SRC_CMD_LAST_TAG);

    switch(p_command->tag)
    {
	case E_SRC_CMD_FRAME_PROCESSED_TAG:
	case E_SRC_CMD_DEST_FINISHED_CONSUMING_DATA_TAG:
	    /* nothing to be done besides passing them on */
	    break;

	case E_SRC_CMD_FILE_READY:
	case E_SRC_CMD_SET_POSITION_TAG:
	case E_SRC_CMD_REMUX_RESET:
	case E_SRC_CMD_HIT_ME:
	case E_SRC_CMD_UNDEF_TAG:
	case E_SRC_CMD_LAST_TAG:
	case E_SRC_CMD_FRAME_DECODED:
	    /* all the rest should not occur */
	    MS_ASSERT_ZERO("unexpected command");
	    break;
    }

    /* all commands are passed on to source */
    SRCPUSH_Command(p_this->p_attached_src,
		    VOD_SECURITY_UPCAST_DEST_PUSH(p_this),
		    p_command);

    return;
}


/*---------------------------------------------------------------------------*/
PRVFUNC void SrcPushQueryProp(_in_ MS_SRC_PUSH     *p_src_push,
			      _in_ MS_DEST_PUSH    *p_caller,
			      _in_ SRC_PUSH_QUERY  *p_query)
/*!<
  \Description: See in srcpush.h
  \Parameters:
  \- p_src_push :
  \- p_caller :
  \- p_query :
  \Returns: void
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("SrcPushQueryProp");
    VOD_SECURITY_FILTER *p_this = VOD_SECURITY_DOWNCAST_SRC_PUSH(p_src_push);

    MS_ASSERT(p_query->tag > E_SRC_PUSH_QUERY_TAG_INVALID &&
		  p_query->tag < E_SRC_PUSH_QUERY_TAG_LAST);

    switch(p_query->tag)
    {
	case E_SRC_PUSH_QUERY_TAG_BUFFER:
	case E_SRC_PUSH_QUERY_TAG_READ_REQUIREMENTS:
	    /* passing on to source */
	    SRCPUSH_QueryProp(p_this->p_attached_src,
			      VOD_SECURITY_UPCAST_DEST_PUSH(p_this),
			      p_query);
	    break;

	case E_SRC_PUSH_QUERY_TAG_INVALID:
	case E_SRC_PUSH_QUERY_TAG_LAST:
	    /* 	     Invalid query */
	    MS_ASSERT_ZERO("Invalid query in VOD_SECURITY");
	    break;
    }
    return;
}

/*---------------------------------------------------------------------------*/
PRVFUNC void SrcPushSetThreshold(_in_ MS_SRC_PUSH  *p_src_push,
				 _in_ MS_DEST_PUSH *p_caller,
				 _in_ XULONG       num_bytes)
/*!<
  \Description: See in srcpush.h
  \Parameters:
  \- p_src_push :
  \- p_caller :
  \- p_num_packets :
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    VOD_SECURITY_FILTER *p_this = VOD_SECURITY_DOWNCAST_SRC_PUSH(p_src_push);
    /* pass on to source */
    SRCPUSH_SetThreshold(p_this->p_attached_src,
			 VOD_SECURITY_UPCAST_DEST_PUSH(p_this),
			 num_bytes);
    return;
}

/*---------------------------------------------------------------------------*/
PRVFUNC void SrcPushDataWasRead(
    _in_ MS_SRC_PUSH                       *p_src_push,
    _in_ MS_DEST_PUSH                      *p_caller,
    _in_ MS_STATUS                          ms_status,
    _in_ const SRC_PUSH_DATA_WAS_READ_INFO *p_info)
/*!<
  \Description: See in srcpush.h
  \Parameters:
  \- p_src_push :
  \- p_caller :
  \- p_bytes_read :
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    TAP_EVENT event;
    VOD_SECURITY_FILTER *p_this = VOD_SECURITY_DOWNCAST_SRC_PUSH(p_src_push);

    /* setup event */
    event.tag = E_TAP_EVENT_DATA_WAS_READ_TAG;
    event.u.data_was_read.ms_status = ms_status;
    event.u.data_was_read.p_info = p_info;
    /* send event to fsm */
    TapFsm(p_this, &event);
}

/*---------------------------------------------------------------------------*/
PRVFUNC void SrcPushEmptyBuffersDone(
    _in_ MS_SRC_PUSH  				*p_src_push,
    _in_ MS_DEST_PUSH 				*p_caller,
    _in_ MS_STATUS      			 ms_status)
/*!<
  \Description: See in srcpush.h
  \Parameters:
  \- p_src_push :
  \- p_caller :
  \- p_bytes_read :
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("SrcPushEmptyBuffersDone");
    VOD_SECURITY_FILTER *p_this = VOD_SECURITY_DOWNCAST_SRC_PUSH(p_src_push);

    XDEBUG_TRACE3_0("");

    /* send event up stream */
    SRCPUSH_EmptyBuffersDone(p_this->p_attached_src,
			     VOD_SECURITY_UPCAST_DEST_PUSH(p_this),
			     ms_status);
}

/*****************************************************************************\
\DestPush interface implementation
\*****************************************************************************/


/*---------------------------------------------------------------------------*/
PRVFUNC void DestPushAttachSource( _in_ MS_DEST_PUSH   *p_dest_push,
				   _in_ ITEM           *p_item,
				   _in_ MS_SRC_PUSH    *p_attached_src)
/*!<
  \Description: See in destpush.h
  \Parameters:
  \- p_dest_push :
  \- p_item :
  \- p_attached_src
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("DestPushAttachSource");
    VOD_SECURITY_FILTER *p_this = VOD_SECURITY_DOWNCAST_DEST_PUSH(p_dest_push);

    XDEBUG_TRACE3_3("IN p_dest_push = 0x%x, p_item = 0x%x,"
		    " p_attached_src= 0x%x\n", p_dest_push, p_item,
		    p_attached_src);

    p_this->p_attached_src = p_attached_src;

    return;
}

/*---------------------------------------------------------------------------*/
PRVFUNC void DestPushDetachSource(_in_ MS_DEST_PUSH    *p_dest_push,
				  _in_ ITEM            *p_item)
/*!<
  \Description: See in destpush.h
  \Parameters:
  \- p_dest_push :
  \- p_item :
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    VOD_SECURITY_FILTER *p_this = VOD_SECURITY_DOWNCAST_DEST_PUSH(p_dest_push);

    p_this->p_attached_src = XNULL;
    return;
}

/*---------------------------------------------------------------------------*/
PRVFUNC MS_FILTER *DestPushGetFilter(_in_  MS_DEST_PUSH  *p_dest_push)
/*!<
  \Description: See in destpush.h
  \Parameters:
  \- p_dest_push :
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    VOD_SECURITY_FILTER *p_this = VOD_SECURITY_DOWNCAST_DEST_PUSH(p_dest_push);
    return VOD_SECURITY_UPCAST_FILTER(p_this);
}

/*---------------------------------------------------------------------------*/
PRVFUNC void DestPushCommand(_in_  MS_DEST_PUSH     *p_dest_push,
			     _in_  MS_SRC_PUSH      *p_caller,
			     _in_  const DEST_CMD   *p_command)
/*!<
  \Description: See in destpush.h
  \Parameters:
  \- p_dest_push :
  \- p_caller :
  \- command :
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("DestPushCommand");

    VOD_SECURITY_FILTER *p_this = VOD_SECURITY_DOWNCAST_DEST_PUSH(p_dest_push);

    MS_ASSERT(p_command->tag > E_DEST_CMD_UNDEF_TAG &&
		  p_command->tag < E_DEST_CMD_LAST_TAG);

    switch (p_command->tag)
    {
	case E_DEST_CMD_SET_SPEED_TAG:
	    /* do nothing besides pass it on (outside the switch) */
	    DESTPUSH_Command(p_this->p_attached_dest,
			     VOD_SECURITY_UPCAST_SRC_PUSH(p_this),
			     p_command);
	    break;
	case E_DEST_CMD_SRC_REACHED_EDGE_OF_FILE:
	case E_DEST_CMD_NEW_PACKET_OFFSET_TAG:
	case E_DEST_CMD_SEND_PMT_DATA:
	case E_DEST_CMD_STREAMING_MODE:
	case E_DEST_CMD_UNDEF_TAG:
	case E_DEST_CMD_LAST_TAG:
	    MS_ASSERT_ZERO("Unexpected Command");
	    break;
    }

    return;
}


/*---------------------------------------------------------------------------*/
PRVFUNC void DestPushQueryProp(_in_ MS_DEST_PUSH    *p_dest_push,
			       _in_ MS_SRC_PUSH    *p_caller,
			       _in_ DEST_QUERY     *p_query)
/*!<
  \Description: See in destpush.h
  \Parameters:
  \- p_dest_push :
  \- p_caller :
  \- p_query :
  \Returns: void
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("DestPushQueryProp");

    VOD_SECURITY_FILTER *p_this = VOD_SECURITY_DOWNCAST_DEST_PUSH(p_dest_push);

    MS_ASSERT(p_query->tag > E_DEST_QUERY_TAG_INVALID &&
		  p_query->tag < E_DEST_QUERY_TYPE_LAST);

/* pass on to destination */
    DESTPUSH_QueryProp(p_this->p_attached_dest,
		       VOD_SECURITY_UPCAST_SRC_PUSH(p_this),
		       p_query);
    return;
}


/*---------------------------------------------------------------------------*/
PRVFUNC void DestPushReadNeeded(
    _in_ MS_DEST_PUSH                     *p_dest_push,
    _in_ MS_SRC_PUSH                      *p_caller,
    _in_ const DEST_PUSH_READ_NEEDED_INFO *p_info)
/*!<
  \Description: See in destpush.h
  \Parameters:
  \- p_this :
  \- p_caller :
  \- p_info :
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("DestPushReadNeeded");

    VOD_SECURITY_FILTER *p_this   =
	VOD_SECURITY_DOWNCAST_DEST_PUSH(p_dest_push);
    TAP_EVENT 	event;

/* setup event */
    event.tag = E_TAP_EVENT_READ_NEEDED_TAG;
    event.u.read_needed.p_info = p_info;
/* send event to fsm */
    TapFsm(p_this, &event);
}

/*---------------------------------------------------------------------------*/
PRVFUNC void DestPushCancelReadNeeded(_in_ MS_DEST_PUSH     *p_dest_push,
				      _in_ MS_SRC_PUSH      *p_caller)
/*!<
  \Description: See in destpush.h
  \Parameters:
  \- p_this :
  \- p_caller :
  \- p_info :
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("DestPushCancelReadNeeded");
    TAP_EVENT event;
    VOD_SECURITY_FILTER *p_this   =
	VOD_SECURITY_DOWNCAST_DEST_PUSH(p_dest_push);
    XDEBUG_TRACE3_0("");


/* setup event */
    event.tag = E_TAP_EVENT_CANCEL_READ_NEEDED_TAG;
/* send event to fsm */
    TapFsm(p_this, &event);
}

/*---------------------------------------------------------------------------*/
PRVFUNC void DestPushEmptyBuffers(_in_ MS_DEST_PUSH  *p_dest_push,
				  _in_ MS_SRC_PUSH   *p_caller)
/*!<
  \Description: See in destpush.h
  \Parameters:
  \- p_this :
  \- p_caller :
  \- p_info :
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("DestPushEmptyBuffers");
    VOD_SECURITY_FILTER *p_this = VOD_SECURITY_DOWNCAST_DEST_PUSH(p_dest_push);

    XDEBUG_TRACE3_0("");

    /* pass the command on */
    DESTPUSH_EmptyBuffers(p_this->p_attached_dest,
			  VOD_SECURITY_UPCAST_SRC_PUSH(p_this));
}


/*---------------------------------------------------------------------------*/
PRVFUNC void SendReadNeeded(
    _in_ VOD_SECURITY_FILTER 			*p_this,
    _in_ const DEST_PUSH_READ_NEEDED_INFO 	*p_read_needed_info)
/*!<
  \Description: Sends ReadNeeded to dest.
  \Parameters:
  \- p_this : pointer to this filter
  \- p_read_needed_info : pointer to read needed info
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("SendReadNeeded");
    XDEBUG_TRACE3_1("p_this = %p", p_this);

    DESTPUSH_ReadNeeded(p_this->p_attached_dest,
			VOD_SECURITY_UPCAST_SRC_PUSH(p_this),
			p_read_needed_info);
}

/*---------------------------------------------------------------------------*/
PRVFUNC void StoreReadNeeded(
    _in_ VOD_SECURITY_FILTER 			*p_this,
    _in_ const DEST_PUSH_READ_NEEDED_INFO 	*p_read_needed_info)
/*!<
  \Description: Store ReadNeeded for future use.
  \Parameters:
  \- p_this : pointer to this filter
  \- p_read_needed_info : pointer to read needed info
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("StoreReadNeeded");

    XDEBUG_WARN1_1("p_this = %p, stalling read needed...", p_this);
    p_this->read_needed_info = *p_read_needed_info;
}


/*---------------------------------------------------------------------------*/
PRVFUNC void SendCancelReadNeeded(_in_ VOD_SECURITY_FILTER 	*p_this)
/*!<
  \Description: Sends ReadNeeded to dest.
  \Parameters:
  \- p_this : pointer to this filter
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("SendCancelReadNeeded");
    XDEBUG_TRACE3_1("p_this = %p", p_this);

    DESTPUSH_CancelReadNeeded(p_this->p_attached_dest,
			      VOD_SECURITY_UPCAST_SRC_PUSH(p_this));
}

/*---------------------------------------------------------------------------*/
PRVFUNC void SendStoredDataWasRead(_in_ VOD_SECURITY_FILTER 	*p_this)
/*!<
  \Description: Sends data was read for all of stored data.
  \Parameters:
  \- p_this : pointer to this filter
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("SendStoredDataWasRead");
    SRC_PUSH_DATA_WAS_READ_INFO data_was_read_info;

    XDEBUG_TRACE3_1("p_this = %p", p_this);

    data_was_read_info.processing_done = XTRUE;
    data_was_read_info.bytes_read =
	DESTINATION_HEADER_GET_TOTAL_BYTES(p_this->read_needed_info.header);

    SendDataWasRead(p_this, MS_STATUS_OK, &data_was_read_info);
}

/*---------------------------------------------------------------------------*/
PRVFUNC void SendDataWasRead(_in_ VOD_SECURITY_FILTER 			*p_this,
			     _in_ MS_STATUS              	 	 ms_status,
			     _in_ const SRC_PUSH_DATA_WAS_READ_INFO 	*p_info)
/*!<
  \Description: Sends data was read for all of stored data.
  \Parameters:
  \- p_this : pointer to this filter
  \- ms_status : status of read
  \- p_info : pointer to data was read info
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("SendDataWasRead");

    XDEBUG_TRACE3_1("p_this = %p", p_this);

    SRCPUSH_DataWasRead(p_this->p_attached_src,
			VOD_SECURITY_UPCAST_DEST_PUSH(p_this),
			ms_status,
			p_info);
}

/*---------------------------------------------------------------------------*/
PRVFUNC void SendVerifierSessionClosed(_in_ VOD_SECURITY_FILTER   *p_this)
/*!<
  \Description: Sends 'job done' for the close verifier session job.
  \Parameters:
  \- p_this : pointer to this filter
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("SendVerifierSessionClosed");

    XDEBUG_TRACE3_1("p_this = %p", p_this);
    ITEM_JobUndone(p_this->p_item, MS_JOB_ID_CLOSE_VERIFIER_SESSION);
}

/*---------------------------------------------------------------------------*/
PRVFUNC void TapFsm(_in_ VOD_SECURITY_FILTER 	*p_this,
		    _in_ TAP_EVENT 		*p_event)
/*!<
  \Description: The main (tap) finite state machine
  \Parameters:
  \- p_this : pointer to this filter
  \- p_event : pointer to event
  \Returns: MS_STATUS_OK, MS_STATUS_ERROR
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("TapFsm");

    XDEBUG_TRACE2_2("received event %s, at state %s",
		    TapEventToString(p_event->tag),
		    TapStateToString(p_this->tap_state));

    switch (p_event->tag)
    {
	case E_TAP_EVENT_SET_SPEED_TAG:
	    HandleTapEventSetSpeed(p_this, &p_event->u.set_speed);
	    break;

	case E_TAP_EVENT_SET_POS_TAG:
	    HandleTapEventSetPosition(p_this, &p_event->u.set_position);
	    break;

	case E_TAP_EVENT_READ_NEEDED_TAG:
	    HandleTapEventReadNeeded(p_this, &p_event->u.read_needed);
	    break;

	case E_TAP_EVENT_CANCEL_READ_NEEDED_TAG:
	    HandleTapEventCancelReadNeeded(p_this);
	    break;

	case E_TAP_EVENT_DATA_WAS_READ_TAG:
	    HandleTapEventDataWasRead(p_this, &p_event->u.data_was_read);
	    break;

	case E_TAP_EVENT_CW_READY_TAG:
	    HandleTapEventCwReady(p_this);
	    break;

	case E_TAP_EVENT_VERIFIER_SESSION_OPENED:
	    HandleTapEventVerifierSessionOpened(p_this);
	    break;

	case E_TAP_EVENT_CLOSE_VERIFIER_SESSION:
	    HandleTapEventCloseVerifierSession(p_this);
	    break;

	case E_TAP_EVENT_INVALID_TAG:
	case E_TAP_EVENT_LAST_TAG:
	    MS_ASSERT_ZERO("invalid event");
	    break;
    }
}


/* /\*---------------------------------------------------------------------------*\/ */
/* PRVFUNC void VerifierSessionOpenedCallback(_in_ VOD_SECURITY_FILTER *p_this) */
/* /\*!< */
/*   \Description: This function is called if a session with the verifier has */
/*   been opened. */
/*   \Parameters: */
/*   \- p_this : pointer to this filter */
/*   \Returns: */
/*   \*---------------------------------------------------------------------------*\/ */
/* { */
/*     XDEBUG_DEFINE_FUNC_INFO("VerifierSessionOpenedCallback"); */
/*     TAP_EVENT event; */

/*     XDEBUG_TRACE1_1("p_this = %p", p_this); */

/*     event.tag = E_TAP_EVENT_VERIFIER_SESSION_OPENED; */
/*     TapFsm(p_this, &event); */
/* } */

/*---------------------------------------------------------------------------*/
PRVFUNC void HandleTapEventSetSpeed(_in_ VOD_SECURITY_FILTER 	*p_this,
				    _in_ TAP_EVENT_SET_SPEED	*p_set_speed)
/*!<
  \Description: Set Speed event handler
  \Parameters:
  \- p_this : pointer to this filter
  \- p_set_speed : pointer to set_speed event
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleTapEventSetSpeed");

    XDEBUG_TRACE2_3("p_this = %p, speed = %d, state = %s",
		    p_this, p_set_speed->speed,
		    TapStateToString(p_this->tap_state));

    switch(p_this->tap_state)
    {
	case E_TAP_STATE_CLEAR:
	    SendSpeedCommand(p_this, p_set_speed->speed);
	    ITEM_SetSpeedDone(p_this->p_item, p_set_speed->speed,
			      MS_STATUS_OK);
	    /* ignore */
	    break;

	case E_TAP_STATE_IN_RANGE:
	    MS_ASSERT("scrambled set speed not supported yet");
	    ITEM_SetSpeedDone(p_this->p_item, p_set_speed->speed,
			      MS_STATUS_ERROR);
	    /* change state */
	    TapFsmChangeState(p_this, E_TAP_STATE_WAIT_CW);
	    /* request verifier to prepare control word */
	    PrepareCw(p_this);
	    break;

	case E_TAP_STATE_WAIT_CW:
	case E_TAP_STATE_WAIT_CW_CLOSING:
	case E_TAP_STATE_STALLING_READ_NEEDED:
	    XDEBUG_ERR1_1("event not expected at state %s",
			  TapStateToString(p_this->tap_state));
	    MS_ASSERT_ZERO("event not expected");
	    break;

	case E_TAP_STATE_INVALID:
	case E_TAP_STATE_LAST:
	    MS_ASSERT_ZERO("invalid state");
	    break;
    }
}

/*---------------------------------------------------------------------------*/
PRVFUNC void HandleTapEventSetPosition(
    _in_ VOD_SECURITY_FILTER 	*p_this,
    _in_ TAP_EVENT_SET_POSITION *p_set_position)
/*!<
  \Description: Set position event handler
  \Parameters:
  \- p_this : pointer to this filter
  \- p_set_position : pointer to set_position event
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleTapEventSetPosition");
    XDEBUG_TRACE2_5("p_this = %p, offset = (%d, %u), ref_point = %d, state = %s",
		    p_this, XI64Hi(&p_set_position->offset),
		    XI64Low(&p_set_position->offset),
		    p_set_position->ref_point,
		    TapStateToString(p_this->tap_state));

    MS_ASSERT(p_set_position->ref_point == MS_REF_POINT_START);

    switch(p_this->tap_state)
    {
	case E_TAP_STATE_CLEAR:
	    /* ignore */
	    ITEM_SetPositionDone(p_this->p_item, p_set_position->offset,
				 MS_STATUS_OK);
	    break;

	case E_TAP_STATE_IN_RANGE:
	    MS_ASSERT("scrambled set position not supported yet");
	    ITEM_SetPositionDone(p_this->p_item, p_set_position->offset,
				 MS_STATUS_ERROR);
	    /* change state */
	    TapFsmChangeState(p_this, E_TAP_STATE_WAIT_CW);
	    /* request verifier to prepare control word */
	    PrepareCw(p_this);
	    break;

	case E_TAP_STATE_WAIT_CW:
	case E_TAP_STATE_WAIT_CW_CLOSING:
	case E_TAP_STATE_STALLING_READ_NEEDED:
	    XDEBUG_ERR1_1("event not expected at state %s",
			  TapStateToString(p_this->tap_state));
	    MS_ASSERT_ZERO("event not expected");
	    break;

	case E_TAP_STATE_INVALID:
	case E_TAP_STATE_LAST:
	    MS_ASSERT_ZERO("invalid state");
	    break;
    }
}

/*---------------------------------------------------------------------------*/
PRVFUNC void PrepareCw(_in_ VOD_SECURITY_FILTER *p_this)
/*!<
  \Description: Ask verifier to prepare cw according to giver speed position.
  \Parameters:
  \- p_this : pointer to this filter
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("PrepareCw");

    XDEBUG_WARN1_0("temporarily this function does not call the verifier"
		   ", instead it simply calls CwPreparedCallBack");
    /* TODO: implement this function properly */
    CwPreparedCallBack(p_this);
}

/*---------------------------------------------------------------------------*/
PRVFUNC void CwPreparedCallBack(_in_ VOD_SECURITY_FILTER *p_this)
/*!<
  \Description: Callback from verifier noitifying that CW is ready.
  \Parameters:
  \- p_this : pointer to this filter
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("CwPreparedCallBack");
    TAP_EVENT event;

    XDEBUG_WARN1_0("this function was not really called by the verifier");
    /* TODO: implement this function properly */

    /* send event to fsm */
    event.tag = E_TAP_EVENT_CW_READY_TAG;
    TapFsm(p_this, &event);
}

/*---------------------------------------------------------------------------*/
PRVFUNC void HandleTapEventReadNeeded(_in_ VOD_SECURITY_FILTER 	 *p_this,
				      _in_ TAP_EVENT_READ_NEEDED *p_read_needed)
/*!<
  \Description: Read Needed event handler
  \Parameters:
  \- p_this : pointer to this filter
  \- p_event : pointer to the event
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleTapEventReadNeeded");

    XDEBUG_TRACE2_5("p_this = %p, first_packet_number = (%ld, %lu), "
		    "ssrc = %lu, state = %s",
		    p_this,
		    XI64Hi(&p_read_needed->p_info->header.first_packet_number),
		    XI64Low(&p_read_needed->p_info->header.first_packet_number),
		    p_read_needed->p_info->header.ssrc,
		    TapStateToString(p_this->tap_state));

    switch(p_this->tap_state)
    {
	case E_TAP_STATE_CLEAR:
	case E_TAP_STATE_IN_RANGE:
	    SendReadNeeded(p_this, p_read_needed->p_info);
	    break;

	case E_TAP_STATE_WAIT_CW:
	    /* change state to stalling staten */
	    TapFsmChangeState(p_this, E_TAP_STATE_STALLING_READ_NEEDED);
	    /* store the read needed request */
	    StoreReadNeeded(p_this, p_read_needed->p_info);
	    break;

	case E_TAP_STATE_WAIT_CW_CLOSING:
	case E_TAP_STATE_STALLING_READ_NEEDED:
	    XDEBUG_ERR1_1("event not expected at state %s",
			  TapStateToString(p_this->tap_state));
	    MS_ASSERT_ZERO("event not expected");
	    break;

	case E_TAP_STATE_INVALID:
	case E_TAP_STATE_LAST:
	    MS_ASSERT_ZERO("invalid state");
	    break;
    }
}

/*---------------------------------------------------------------------------*/
PRVFUNC void HandleTapEventCancelReadNeeded(_in_ VOD_SECURITY_FILTER 	*p_this)
/*!<
  \Description: Cancel Read Needed event handler
  \Parameters:
  \- p_this : pointer to this filter
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleTapEventCancelReadNeeded");

    XDEBUG_TRACE2_2("p_this = %p, state = %s", p_this,
		    TapStateToString(p_this->tap_state));

    switch(p_this->tap_state)
    {
	case E_TAP_STATE_CLEAR:
	case E_TAP_STATE_IN_RANGE:
	case E_TAP_STATE_WAIT_CW:
	    SendCancelReadNeeded(p_this);
	    break;

	case E_TAP_STATE_STALLING_READ_NEEDED:
	    /* change state back to non-stalling state */
	    TapFsmChangeState(p_this, E_TAP_STATE_WAIT_CW);
	    /* send data was read on all of stalled data */
	    SendStoredDataWasRead(p_this);
	    break;

	case E_TAP_STATE_WAIT_CW_CLOSING:
	    XDEBUG_ERR1_1("event not expected at state %s",
			  TapStateToString(p_this->tap_state));
	    MS_ASSERT_ZERO("event not expected");
	    break;

	case E_TAP_STATE_INVALID:
	case E_TAP_STATE_LAST:
	    MS_ASSERT_ZERO("invalid state");
	    break;
    }
}

/*---------------------------------------------------------------------------*/
PRVFUNC void HandleTapEventDataWasRead(
    _in_ VOD_SECURITY_FILTER 		*p_this,
    _in_ TAP_EVENT_DATA_WAS_READ 	*p_data_was_read)
/*!<
  \Description: Data Was Read event handler
  \Parameters:
  \- p_this : pointer to this filter
  \- p_data_was_read : pointer to the data was read event
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleTapEventDataWasRead");

    switch(p_this->tap_state)
    {
	case E_TAP_STATE_CLEAR:
	case E_TAP_STATE_IN_RANGE:
	case E_TAP_STATE_WAIT_CW:
	case E_TAP_STATE_STALLING_READ_NEEDED:
	    SendDataWasRead(p_this, p_data_was_read->ms_status,
			    p_data_was_read->p_info);
	    break;

	case E_TAP_STATE_WAIT_CW_CLOSING:
	    XDEBUG_ERR1_1("event not expected at state %s",
			  TapStateToString(p_this->tap_state));
	    MS_ASSERT_ZERO("event not expected");
	    break;

	case E_TAP_STATE_INVALID:
	case E_TAP_STATE_LAST:
	    MS_ASSERT_ZERO("invalid state");
	    break;
    }
}

/*---------------------------------------------------------------------------*/
PRVFUNC void HandleTapEventCwReady(_in_ VOD_SECURITY_FILTER  *p_this)
/*!<
  \Description: Data Was Read event handler
  \Parameters:
  \- p_this : pointer to this filter
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleTapEventCwReady");
    XDEBUG_TRACE1_1("p_this = %p", p_this);

    switch(p_this->tap_state)
    {
	case E_TAP_STATE_WAIT_CW:
	    /* change state to cw ready */
	    TapFsmChangeState(p_this, E_TAP_STATE_IN_RANGE);
	    break;

	case E_TAP_STATE_STALLING_READ_NEEDED:
	    /* change state to cw ready */
	    TapFsmChangeState(p_this, E_TAP_STATE_IN_RANGE);
	    /* stop stalling the read needed */
	    SendReadNeeded(p_this, &p_this->read_needed_info);
	    /* clean up read needed info struct */
	    memset(&p_this->read_needed_info, 0,
		   sizeof(p_this->read_needed_info));
	    break;

	case E_TAP_STATE_WAIT_CW_CLOSING:
	    /* change state to cw ready */
	    TapFsmChangeState(p_this, E_TAP_STATE_LAST);
	    /* send closed verifier session job completed */
	    SendVerifierSessionClosed(p_this);
	    break;

	case E_TAP_STATE_CLEAR:
	case E_TAP_STATE_IN_RANGE:
	    XDEBUG_ERR1_1("event not expected at state %s",
			  TapStateToString(p_this->tap_state));
	    MS_ASSERT_ZERO("event not expected");
	    break;

	case E_TAP_STATE_INVALID:
	case E_TAP_STATE_LAST:
	    MS_ASSERT_ZERO("invalid state");
	    break;
    }
}

/*---------------------------------------------------------------------------*/
PRVFUNC void HandleTapEventVerifierSessionOpened(_in_ VOD_SECURITY_FILTER  *p_this)
/*!<
  \Description: Verifier session opened event handler. This event tells us that
  the stream is scrambled.
  \Parameters:
  \- p_this : pointer to this filter
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleTapEventVerifierSessionOpened");
    XDEBUG_TRACE1_1("p_this = %p", p_this);

    switch(p_this->tap_state)
    {
	case E_TAP_STATE_CLEAR:
	    /* change state */
	    TapFsmChangeState(p_this, E_TAP_STATE_WAIT_CW);
	    /* request verifier to prepare control word */
	    PrepareCw(p_this);
	    break;

	case E_TAP_STATE_IN_RANGE:
	case E_TAP_STATE_WAIT_CW:
	case E_TAP_STATE_STALLING_READ_NEEDED:
	case E_TAP_STATE_WAIT_CW_CLOSING:
	    XDEBUG_ERR1_1("event not expected at state %s",
			  TapStateToString(p_this->tap_state));
	    MS_ASSERT_ZERO("event not expected");
	    /* send closed verifier session job completed,
	       in order to release the graph engine */
	    SendVerifierSessionClosed(p_this);
	    break;

	case E_TAP_STATE_INVALID:
	case E_TAP_STATE_LAST:
	    MS_ASSERT_ZERO("invalid state");
	    /* send closed verifier session job completed,
	       in order to release the graph engine */
	    SendVerifierSessionClosed(p_this);
	    break;
    }
}

/*---------------------------------------------------------------------------*/
PRVFUNC void HandleTapEventCloseVerifierSession(_in_ VOD_SECURITY_FILTER  *p_this)
/*!<
  \Description: Close verifier session event handler. If a CW is preparing it
  waits for it to finish, otherwise the job is considered done immediately.
  \Parameters:
  \- p_this : pointer to this filter
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleTapEventCloseVerifierSession");
    XDEBUG_TRACE1_1("p_this = %p", p_this);

    switch(p_this->tap_state)
    {
	case E_TAP_STATE_CLEAR:
	case E_TAP_STATE_IN_RANGE:
	    /* chage to last state */
	    TapFsmChangeState(p_this, E_TAP_STATE_LAST);
	    /* send closed verifier session job completed */
	    SendVerifierSessionClosed(p_this);
	    break;

	case E_TAP_STATE_WAIT_CW:
	    /* change state to cw ready */
	    TapFsmChangeState(p_this, E_TAP_STATE_WAIT_CW_CLOSING);
	    break;

	case E_TAP_STATE_STALLING_READ_NEEDED:
	case E_TAP_STATE_WAIT_CW_CLOSING:
	    XDEBUG_ERR1_1("event not expected at state %s",
			  TapStateToString(p_this->tap_state));
	    MS_ASSERT_ZERO("event not expected");
	    /* send closed verifier session job completed,
	       in order to release the graph engine */
	    SendVerifierSessionClosed(p_this);
	    break;

	case E_TAP_STATE_INVALID:
	case E_TAP_STATE_LAST:
	    MS_ASSERT_ZERO("invalid state");
	    /* send closed verifier session job completed,
	       in order to release the graph engine */
	    SendVerifierSessionClosed(p_this);
	    break;
    }
}



/*---------------------------------------------------------------------------*/
PRVFUNC void TapFsmChangeState(_in_ VOD_SECURITY_FILTER *p_this,
			       _in_ TAP_STATE         	 new_state)
/*!<
  \Description: Change the Tap fsm state
  \Parameters:
  \- p_this : pointer to this filter
  \- new_state : state to change to
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("TapFsmChangeState");

    XDEBUG_TRACE2_2("from %s, to %s",
		    TapStateToString(p_this->tap_state),
		    TapStateToString(new_state));
    p_this->tap_state = new_state;
}


/*---------------------------------------------------------------------------*/
PRVFUNC void HandleCloseVerifierSessionJob(
    uint32_t        job_id,
    JOB_OPERATION   operation,
    void           *p_user_data)
/*!<
  \Description: Handles the MS_JOB_ID_CLOSE_VERIFIER_SESSION job
  \Parameters:
  \- job_id : ID of the job
  \- operation : determines whether the caller request to do or undo the job
  \- p_user_data : Pointer to user data which must be pointer to this filter.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleCloseVerifierSessionJob");
    TAP_EVENT event;

    VOD_SECURITY_FILTER  *p_this = (VOD_SECURITY_FILTER*)p_user_data;

    MS_ASSERT(job_id == MS_JOB_ID_CLOSE_VERIFIER_SESSION);
    MS_ASSERT(operation == E_JOB_OPERATION_UNDO);

    event.tag = E_TAP_EVENT_CLOSE_VERIFIER_SESSION;
    TapFsm(p_this, &event);
}

/*---------------------------------------------------------------------------*/
PRVFUNC void SendSpeedCommand(_in_ VOD_SECURITY_FILTER *p_this, _in_ int speed)
/*!<
  \Description: Sends a DESTPUSH setspeed command
  \Parameters:
  \- p_this: pointer to this filter
  \- speed: new speed
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleNetRxNfySpeedChanged");
    DEST_CMD command;

    /* this doesn't go through the fsm */
    command.tag = E_DEST_CMD_SET_SPEED_TAG;
    command.data.set_speed_data.p_item = p_this->p_item;
    command.data.set_speed_data.is_key_frame = XFALSE; /* no i-frames in vod */
    command.data.set_speed_data.key_frame_per_sec = 0; /* no i-frames in vod */
    command.data.set_speed_data.display_slave_mode = false;

    /* The only decoder speeds supported in VOD are 1000 (for any speed playback),
       and 0 (for pause) */
    if (speed == 0)
    {
	command.data.set_speed_data.speed = 0;
    }
    else
    {
	command.data.set_speed_data.speed = 1000;
    }

    XDEBUG_TRACE1_1("Sending speed change: speed is %d", speed);

    /* send change speed command onto dest */
    DESTPUSH_Command(p_this->p_attached_dest,
		     VOD_SECURITY_UPCAST_SRC_PUSH(p_this), &command);
    return;
}


/* printing functions are not compiled in non_debug version */
#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)
/*---------------------------------------------------------------------------*/
PRVFUNC const char *TapStateToString(_in_ TAP_STATE tap_state)
/*!<
  \Description: returns a string representation of the TAP_STATEATE
  \Parameters:
  \- tap_state: The tap state
  \Returns: a string matching the vod security tap state
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("TapStateToString");

    switch(tap_state)
    {
	case E_TAP_STATE_INVALID:
	    return "E_TAP_STATE_INVALID";
	case E_TAP_STATE_CLEAR:
	    return "E_TAP_STATE_CLEAR";
	case E_TAP_STATE_IN_RANGE:
	    return "E_TAP_STATE_IN_RANGE";
	case E_TAP_STATE_WAIT_CW:
	    return "E_TAP_STATE_WAIT_CW";
	case E_TAP_STATE_WAIT_CW_CLOSING:
	    return "E_TAP_STATE_WAIT_CW_CLOSING";
	case E_TAP_STATE_STALLING_READ_NEEDED:
	    return "E_TAP_STATE_STALLING_READ_NEEDED";
   	case E_TAP_STATE_LAST:
	    return "E_TAP_STATE_LAST";

    }
    MS_ASSERT_ZERO("Invalid TAP_STATE to print");
    return "Illegal TAP_STATE";
}
#endif


/* printing functions are not compiled in non_debug version */
#if (XDEBUG_CONFIG_COMPILE_LEVEL >= XDEBUG_LEVEL_TRACE2)
/*---------------------------------------------------------------------------*/
PRVFUNC const char *TapEventToString(_in_ TAP_EVENT_TAG event_tag)
/*!<
  \Description: returns a string representation of the TAP_EVENT_TAG
  \Parameters:
  \- event_tag : the event that occured
  \Returns: a string matching the vod security tap event
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("TapEventToString");

    switch(event_tag)
    {
	case E_TAP_EVENT_INVALID_TAG:
	    return "E_TAP_EVENT_INVALID_TAG";
	case E_TAP_EVENT_VERIFIER_SESSION_OPENED:
	    return "E_TAP_EVENT_VERIFIER_SESSION_OPENED";
	case E_TAP_EVENT_SET_SPEED_TAG:
	    return "E_TAP_EVENT_SET_SPEED_TAG";
	case E_TAP_EVENT_SET_POS_TAG:
	    return "E_TAP_EVENT_SET_POS_TAG";
	case E_TAP_EVENT_READ_NEEDED_TAG:
	    return "E_TAP_EVENT_READ_NEEDED_TAG";
	case E_TAP_EVENT_CANCEL_READ_NEEDED_TAG:
	    return "E_TAP_EVENT_CANCEL_READ_NEEDED_TAG";
	case E_TAP_EVENT_DATA_WAS_READ_TAG:
	    return "E_TAP_EVENT_DATA_WAS_READ_TAG";
	case E_TAP_EVENT_CW_READY_TAG:
	    return "E_TAP_EVENT_CW_READY_TAG";
	case E_TAP_EVENT_CLOSE_VERIFIER_SESSION:
	    return "E_TAP_EVENT_CLOSE_VERIFIER_SESSION";
	case E_TAP_EVENT_LAST_TAG:
	    return "E_TAP_EVENT_LAST_TAG";
    }

    MS_ASSERT_ZERO("Invalid TAP_EVENT to print");
    return "Illegal TAP_EVENT";
}

#endif /* end of if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE) */
