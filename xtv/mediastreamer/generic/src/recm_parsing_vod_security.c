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
The request to prepare a CW is not generated in this filter, rather it is
generated upstream as soon as data is read from the IP stack and the need is
recognized.
The filter runs in three modes(states):
1. Clear - Until the filter is notified that stream is scrambled it is a simple
pass-through filter that does not intefere with the streaming.
2. Automatic - All preparing & applying of CWs is done by the verifier and
the filter does not intefere with streaming, but if a SetSpeed/Position command
is issued the filter notifies the verifier of the new position/speed and enters
manual mode.
3. Manual - The filter is in charge of monitoring all packets in order to make
sure that the correct CWs are prepared & applied before the content enters
the descramblers. In case of odd-odd transitions, the filter also makes sure
that the previous content exits the descrambler before applying the CW for the
next content.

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


typedef enum _TAP_EV_TAG
{
    E_TAP_EV_INVALID_TAG = 0,
    E_TAP_EV_DATA_WAS_READ_TAG,
    E_TAP_EV_SET_SPEED_TAG,
    E_TAP_EV_READ_NEEDED_TAG,
    E_TAP_EV_CANCEL_READ_NEEDED_TAG,
    E_TAP_EV_LAST_TAG
} TAP_EV_TAG;

typedef struct _TAP_EV_DATA_WAS_READ
{
    MS_STATUS                          	 ms_status;
    const SRC_PUSH_DATA_WAS_READ_INFO 	*p_info;
} TAP_EV_DATA_WAS_READ;

typedef struct _TAP_EV_READ_NEEDED
{
    const DEST_PUSH_READ_NEEDED_INFO 	*p_info;
} TAP_EV_READ_NEEDED;

typedef struct _TAP_EVENT
{
    TAP_EV_TAG tag;
    union
    {
	TAP_EV_DATA_WAS_READ 	data_was_read;
	TAP_EV_READ_NEEDED 		read_needed;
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

static XI64 NumPacketsInKp;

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

/* jobs */
/* Printing functions */
/* printing functions are not compiled in non_debug version */
#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)
PRVFUNC const char *TapStateToString(_in_ TAP_ST vod_security_read_state);
PRVFUNC const char *PrepStateToString(_in_ PREP_ST  vod_security_slot_state);
#endif /* end of if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE) */

/*****************************************************************************\
\Functions bodies
\*****************************************************************************/


/*===========================================================================*/
PUBFUNC MS_STATUS VOD_SECURITY_Init(void)
{
    XDEBUG_DEFINE_FUNC_INFO("VOD_SECURITY_Init");
    MS_STATUS ms_status = MS_STATUS_OK;
    XDEBUG_TRACE3_0("");

    FilterVt.filter_attach = FilterAttach;
    FilterVt.filter_detach = FilterDetach;
    FilterVt.filter_get_dest = FilterGetDest;
    FilterVt.filter_get_source = FilterGetSource;
    FilterVt.filter_destruct = FilterDestruct;
    FilterVt.filter_command = FilterCommand;

    SrcPushVt.source_push_attach_dest = SrcPushAttachDest;
    SrcPushVt.source_push_detach_dest = SrcPushDetachDest;
    SrcPushVt.source_push_get_filter = SrcPushGetFilter;
    SrcPushVt.source_push_command = SrcPushCommand;
    SrcPushVt.source_push_query_prop = SrcPushQueryProp;
    SrcPushVt.source_push_set_threshold = SrcPushSetThreshold;
    SrcPushVt.source_push_data_was_read = SrcPushDataWasRead;
    SrcPushVt.source_push_empty_buffers_done = SrcPushEmptyBuffersDone;


    DestPushVt.dest_push_attach_source = DestPushAttachSource;
    DestPushVt.dest_push_detach_source = DestPushDetachSource;
    DestPushVt.dest_push_get_filter = DestPushGetFilter;
    DestPushVt.dest_push_command = DestPushCommand;
    DestPushVt.dest_push_query_prop = DestPushQueryProp;
    DestPushVt.dest_push_read_needed = DestPushReadNeeded;
    DestPushVt.dest_push_cancel_read_needed = DestPushCancelReadNeeded;
    DestPushVt.dest_push_empty_buffers = DestPushEmptyBuffers;

/* register job handlers */
#if 0
/* Shali : not referenced */
XDEBUG_EXIT_POINT:
#endif
    return ms_status;
}

/*===========================================================================*/
PUBFUNC void VOD_SECURITY_Term(void)
{
}

/*===========================================================================*/
PUBFUNC MS_STATUS VOD_SECURITY_Construct(
    _in_ VOD_SECURITY_FILTER   	*p_this,
    _in_ const ITEM           	*p_item)
{
    XDEBUG_DEFINE_FUNC_INFO("VOD_SECURITY_Construct");

    XDEBUG_TRACE3_1("IN p_this= %p\n", p_this);

/* initialize fields */
    memset(p_this, 0, sizeof(VOD_SECURITY_FILTER));

    p_this->filter.p_vt = &FilterVt;
    p_this->src_push.p_vt = &SrcPushVt;
    p_this->dest_push.p_vt = &DestPushVt;
    /* Shali : no such filter. needed to be added to filter.h , remove for now.
       p_this->filter.type = E_MS_FILTER_TYPE_VOD_SECURITY;
    */

/* initialize state machines */
    p_this->tap_state = E_TAP_ST_CLEAR;
    p_this->prep_state = E_PREP_ST_IDLE;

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
/*
 * Invalid query
 */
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
    event.tag = E_TAP_EV_DATA_WAS_READ_TAG;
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
    TAP_EVENT event;

    MS_ASSERT(p_command->tag > E_DEST_CMD_UNDEF_TAG &&
		  p_command->tag < E_DEST_CMD_LAST_TAG);

    switch (p_command->tag)
    {
	case E_DEST_CMD_SET_SPEED_TAG:
/* setup event */
	    event.tag = E_TAP_EV_SET_SPEED_TAG;
/* send event to fsm */
	    TapFsm(p_this, &event);
	    break;
	case E_DEST_CMD_SRC_REACHED_EDGE_OF_FILE:
	case E_DEST_CMD_NEW_PACKET_OFFSET_TAG:
	case E_DEST_CMD_SEND_PMT_DATA:
	case E_DEST_CMD_SEEK_WRITE_TAG:
	case E_DEST_CMD_UNDEF_TAG:
	case E_DEST_CMD_LAST_TAG:
	case E_DEST_CMD_STREAMING_MODE:
	    MS_ASSERT_ZERO("Unexpected Command");
	    break;
    }

/* TBD: do we want to pass the command on? */
    DESTPUSH_Command(p_this->p_attached_dest,
		     VOD_SECURITY_UPCAST_SRC_PUSH(p_this),
		     p_command);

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
    MS_STATUS       	ms_status = MS_STATUS_OK;
    TAP_EVENT 	event;

/* setup event */
    event.tag = E_TAP_EV_READ_NEEDED_TAG;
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
    event.tag = E_TAP_EV_CANCEL_READ_NEEDED_TAG;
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

/* TBD: since the buffer is being flushed all preparing and prepared
   ranges are probably not relevant any more, how should this be handled? */

/* pass the command on */
    DESTPUSH_EmptyBuffers(p_this->p_attached_dest,
			  VOD_SECURITY_UPCAST_SRC_PUSH(p_this));
}


/*---------------------------------------------------------------------------*/
PRVFUNC void SendReadNeeded(_in_ VOD_SECURITY_FILTER *p_this)
/*!<
  \Description: flags that a read is in progress, and sends ReadNeeded to
  dest.
  \Parameters:
  \- p_this : pointer to this filter
  \Returns: MS_STATUS_OK, MS_STATUS_ERROR
  \*---------------------------------------------------------------------------*/
{
/* flag that a read_needed has been sent */
    p_this->is_read_in_progress = XTRUE;

/* either way, pass on downstream */
    DESTPUSH_ReadNeeded(p_this->p_attached_dest,
			VOD_SECURITY_UPCAST_SRC_PUSH(p_this),
			&p_this->read_needed_info);
}

PRVFUNC void TapFsm(_in_ VOD_SECURITY_FILTER 	*p_this,
		    _in_ TAP_EVENT 		*p_event)
{
    XDEBUG_DEFINE_FUNC_INFO("TapFsm");


}


/*---------------------------------------------------------------------------*/
PRVFUNC void TapFsmChangeState(_in_ VOD_SECURITY_FILTER *p_this,
			       _in_ TAP_ST         	 new_state)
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
PRVFUNC void PrepFsmChangeState(_in_ VOD_SECURITY_FILTER   	*p_this,
				_in_  PREP_ST        	        new_state)
/*!<
  \Description: Change the prep fsm state
  \Parameters:
  \- p_this : pointer to this filter
  \- new_state : state to change to
  \Returns:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("PrepFsmChangeState");

    XDEBUG_TRACE2_2("from %s to %s",
		    PrepFsmStateToString(p_this->prep_state),
		    PrepFsmStateToString(new_state));

    p_this->prep_state = new_state;
}

/* printing functions are not compiled in non_debug version */
#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)
/*---------------------------------------------------------------------------*/
const char *TapStateToString(_in_ TAP_ST tap_state)
/*!<
  \Description: returns a string representation of the TAP_STATE
  \Parameters:
  \- tap_state: The tap state
  \Returns: a string matching the vod security tap state
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("TapStateToString");

    switch(tap_state)
    {
	case E_TAP_ST_INVALID:
	    return "E_TAP_ST_INVALID";
	case E_TAP_ST_CLEAR:
	    return "E_TAP_ST_CLEAR";
	case E_TAP_ST_AUTOMATIC:
	    return "E_TAP_ST_AUTOMATIC";
	case E_TAP_ST_WAIT_DIFFERENT_RECM:
	    return "E_TAP_ST_WAIT_DIFFERENT_RECM";
	case E_TAP_ST_WAIT_FINISH_OLD_DATA:
	    return "E_TAP_ST_WAIT_FINISH_OLD_DATA";
	case E_TAP_ST_WAIT_CW_PREPARED:
	    return "E_TAP_ST_WAIT_CW_PREPARED";
	case E_TAP_ST_LAST:
	    return "E_TAP_ST_LAST";

    }
    MS_ASSERT_ZERO("Invalid TAP_ST to print");
    return "Illegal TAP_ST";
}

/*---------------------------------------------------------------------------*/
const char *PrepStateToString(_in_ PREP_ST prep_state)
/*!<
  \Description: returns a string representation of a PREP_STATE
  \Parameters:
  \- prep_state: a PREP_STATE
  \Returns: a string matching the vod_security prep state
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("PrepStateToString");

    switch(prep_state)
    {
	case E_PREP_ST_INVALID:
	    return "E_PREP_ST_INVALID";
	case E_PREP_ST_IDLE:
	    return "E_PREP_ST_IDLE";
	case E_PREP_ST_PREPARING:
	    return "E_PREP_ST_PREPARING";
	case E_PREP_ST_PREPARING_B4_CANCEL:
	    return "E_PREP_ST_PREPARING_B4_CANCEL";
	case E_PREP_ST_LAST:
	    return "E_PREP_ST_LAST";
    }

    MS_ASSERT_ZERO("Invalid PREP_ST to print");
    return "Illegal PREP_ST";
}

#endif /* end of if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE) */
