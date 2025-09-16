/*****************************************************************************\
Copyright (C) 2003  : NDS Ltd.

P R O P R I E T A R Y        C O N F I D E N T I A L

The copyright of this document is vested in NDS Ltd. without whose prior
written permission its contents must not be published,adapted
or reproduced in any form or disclosed or issued to any third party.

===========================================================================
\Implementation details: This filter implements Src_Push and Dest_Push
interfaces. 


==========================================================================
VSS file:    $Workfile: $    $Revision: $
VSS last change:    $Author: $    $Date: $    $Modtime: $

\*****************************************************************************/

/*****************************************************************************\
\Include files
\*****************************************************************************/
/* system include files */
#include <string.h>
#include <stddef.h>

/* external include files */
#include "meta_def.h"

/* project include files */
#include "ms_xdebug.h"
#include "ms_utils.h" /* for MSUTILS_SplitHeader and xi64 constants */
#include "ms_types.h"
#include "srcpush.h"
#include "destpush.h"
#include "item_mgr.h"
#include "item.h"
#include "graphs.h"
#include "mdi_server.h"
#include "security.h"

/*****************************************************************************\
\Definitions
\*****************************************************************************/

#define DIAGNOSTIC_DOWNCAST_FILTER(p_filter) \
(DIAGNOSTIC_FILTER*)(((char *)(p_filter)) \
-offsetof(DIAGNOSTIC_FILTER, filter))

#define DIAGNOSTIC_DOWNCAST_SRC_PUSH(p_src_push) \
(DIAGNOSTIC_FILTER*)(((char *)(p_src_push)) \
-offsetof(DIAGNOSTIC_FILTER, src_push))

#define DIAGNOSTIC_DOWNCAST_DEST_PUSH(p_dest_push) \
(DIAGNOSTIC_FILTER*)(((char *)(p_dest_push)) \
-offsetof(DIAGNOSTIC_FILTER, dest_push))

#define IS_CONTAINED(p_contained, p_container) \
(XI64GE(&(p_contained)->low, &(p_container)->low)&& \
(!XI64GR(&(p_contained)->high, &(p_container)->high)))

typedef enum _DIAGNOSTIC_EVENT_TAG
{
    E_DIAGNOSTIC_EVENT_TAG_INVALID = 0,
    E_DIAGNOSTIC_EVENT_TAG_DATA_WAS_READ,
    E_DIAGNOSTIC_EVENT_TAG_READ_NEEDED,
    E_DIAGNOSTIC_EVENT_TAG_CANCEL_READ_NEEDED,
    E_DIAGNOSTIC_EVENT_TAG_NEW_PACKET_OFFSET, 
    E_DIAGNOSTIC_EVENT_TAG_RANGE_NOTIFY,
    E_DIAGNOSTIC_EVENT_TAG_LAST
} DIAGNOSTIC_EVENT_TAG;

typedef struct _DIAGNOSTIC_EVENT_DATA_WAS_READ
{
    MS_STATUS                    ms_status;
    SRC_PUSH_DATA_WAS_READ_INFO  info;
} DIAGNOSTIC_EVENT_DATA_WAS_READ;

typedef struct _DIAGNOSTIC_EVENT
{
    DIAGNOSTIC_EVENT_TAG tag;
    union
    {
	DIAGNOSTIC_EVENT_DATA_WAS_READ 	      *p_data_was_read;
	const DEST_PUSH_READ_NEEDED_INFO      *p_read_needed;
	const DEST_CMD_NEW_PACKET_OFFSET_DATA *p_new_packet_offset;
    } u;
} DIAGNOSTIC_EVENT;


/*****************************************************************************\
\Constants
\*****************************************************************************/
/* XDEBUG file id - for filtering of debug output for this source file */
XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_MS_DIAGNOSTIC_FILE_ID, "DIAGNOSTIC");

/* constant which the security uses are defined by MS Utils */
extern XI64 ms_zero64;
extern unsigned long ms_max_ulong;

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
\Functions bodies
\*****************************************************************************/


/*===========================================================================*/
PUBFUNC MS_STATUS DIAGNOSTIC_Init(void)
{
    XDEBUG_DEFINE_FUNC_INFO("DIAGNOSTIC_Init");

    XDEBUG_TRACE2_0("");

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

    return MS_STATUS_OK;
}

/*===========================================================================*/
PUBFUNC void DIAGNOSTIC_Term(void)
{
    XDEBUG_DEFINE_FUNC_INFO("DIAGNOSTIC_Term");
    XDEBUG_TRACE1_0("DIAGNOSTIC terminates ");       
}

/*===========================================================================*/
PUBFUNC MS_STATUS DIAGNOSTIC_Construct(
    _in_ DIAGNOSTIC_FILTER   	*p_this,
    _in_ ITEM              	*p_item)
{
    XDEBUG_DEFINE_FUNC_INFO("DIAGNOSTIC_Construct");
    
    XDEBUG_TRACE3_1("IN p_this= %p\n", p_this);
    
    /* initialize fields */
    memset(p_this, 0, sizeof(DIAGNOSTIC_FILTER));

    p_this->filter.p_vt = &FilterVt;
    p_this->src_push.p_vt = &SrcPushVt;
    p_this->dest_push.p_vt = &DestPushVt;
    p_this->filter.type = E_MS_FILTER_TYPE_DIAGNOSTIC;

    /* save pointer to item */
    p_this->p_item = p_item;

    return MS_STATUS_OK;
}

/*===========================================================================*/
PUBFUNC void DIAGNOSTIC_Destruct(DIAGNOSTIC_FILTER *p_this)
{
    XDEBUG_DEFINE_FUNC_INFO("DIAGNOSTIC_Destruct");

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
    DIAGNOSTIC_FILTER* p_this = DIAGNOSTIC_DOWNCAST_FILTER(p_filter);
    MS_FILTER *p_other_filter;
    MS_DEST_PUSH *p_other_dest_push;
    MS_SRC_PUSH *p_other_src_push;
    
    switch (type) {
	case E_ATTACH_DEST_FILTER:
	    p_other_filter = (MS_FILTER*)p_other;
	    FILTER_AttachFilter(
		p_other_filter, p_item, E_ATTACH_SOURCE_PUSH,
		(void*)DIAGNOSTIC_UPCAST_SRC_PUSH(p_this));
	    break;
	case E_ATTACH_DEST_PUSH:
	    p_other_dest_push = (MS_DEST_PUSH*)p_other;
	    DESTPUSH_AttachSource(p_other_dest_push, p_item,
				  DIAGNOSTIC_UPCAST_SRC_PUSH(p_this));
	    break;
	case E_ATTACH_SOURCE_FILTER:
	    p_other_filter = (MS_FILTER*)p_other;
	    FILTER_AttachFilter(
		p_other_filter, p_item, E_ATTACH_DEST_PUSH,
		(void*)DIAGNOSTIC_UPCAST_DEST_PUSH(p_this));
	    break;
	case E_ATTACH_SOURCE_PUSH:
	    p_other_src_push = (MS_SRC_PUSH*)p_other;
	    SRCPUSH_AttachDest(p_other_src_push, p_item,
			       DIAGNOSTIC_UPCAST_DEST_PUSH(p_this));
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
    DIAGNOSTIC_FILTER *p_this = DIAGNOSTIC_DOWNCAST_FILTER(p_filter);
    
    switch (type) {
	case E_ATTACH_DEST_FILTER:
	    SRCPUSH_DetachDest(DIAGNOSTIC_UPCAST_SRC_PUSH(p_this),
			       p_item);
	    break;
	case E_ATTACH_SOURCE_FILTER:
	    DESTPUSH_DetachSource(DIAGNOSTIC_UPCAST_DEST_PUSH(p_this),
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

    DIAGNOSTIC_FILTER *p_this = DIAGNOSTIC_DOWNCAST_FILTER(p_filter);

    XDEBUG_TRACE3_2("IN p_this= %p, p_item= %p \n", p_this, p_item);

    return SRCPUSH_GetFilter(p_this->p_attached_src);
}

/*---------------------------------------------------------------------------*/
PRVFUNC MS_FILTER *FilterGetDest   (MS_FILTER    *p_filter,
				    ITEM         *p_item)
{
    /* XDEBUG_DEFINE_FUNC_INFO("FilterGetDest"); */

    DIAGNOSTIC_FILTER *p_this = DIAGNOSTIC_DOWNCAST_FILTER(p_filter);

    /* XDEBUG_TRACE3_2("IN p_this= %p, p_item= %p \n", p_this, p_item); */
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
    DIAGNOSTIC_Destruct(DIAGNOSTIC_DOWNCAST_FILTER(p_filter));
    return;
}

/*---------------------------------------------------------------------------*/
PRVFUNC void FilterCommand(_in_ MS_FILTER *p_filter,
			   _in_ CMD       *p_cmd)
{
    XDEBUG_DEFINE_FUNC_INFO("FilterCommand");

    DIAGNOSTIC_FILTER *p_this = DIAGNOSTIC_DOWNCAST_FILTER(p_filter);

    MS_ASSERT((p_cmd->type >= E_CMD_TYPE_INVALID) &&
	      (p_cmd->type <= E_CMD_TYPE_LAST));

    switch (p_cmd->type)
    {
	case E_CMD_TYPE_SOURCE:
	    SrcPushCommand(DIAGNOSTIC_UPCAST_SRC_PUSH(p_this), 
			   NULL,
			   &p_cmd->data.src_cmd);
	    break;
	case E_CMD_TYPE_DEST:
	    DestPushCommand(DIAGNOSTIC_UPCAST_DEST_PUSH(p_this),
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

    DIAGNOSTIC_FILTER *p_this = DIAGNOSTIC_DOWNCAST_SRC_PUSH(p_src_push);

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

    DIAGNOSTIC_FILTER *p_this = DIAGNOSTIC_DOWNCAST_SRC_PUSH(p_src_push);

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
    DIAGNOSTIC_FILTER *p_this = DIAGNOSTIC_DOWNCAST_SRC_PUSH(p_src_push);

    return DIAGNOSTIC_UPCAST_FILTER(p_this);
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
    DIAGNOSTIC_FILTER *p_this = DIAGNOSTIC_DOWNCAST_SRC_PUSH(p_src_push);

    XDEBUG_TRACE3_3("IN p_src_push = 0x%x, p_caller = 0x%x, "
		    "p_command->tag = %d\n",
		    p_src_push, p_caller, p_command->tag);

    MS_ASSERT((p_command->tag > E_SRC_CMD_UNDEF_TAG) &&
	      (p_command->tag < E_SRC_CMD_LAST_TAG));
    
    switch(p_command->tag)
    {
	case E_SRC_CMD_FRAME_PROCESSED_TAG:
	case E_SRC_CMD_DEST_FINISHED_CONSUMING_DATA_TAG:
	    /* nothing to be done besides passing them on */
	    break;

	case E_SRC_CMD_SET_POSITION_TAG:
	case E_SRC_CMD_UNDEF_TAG:
	case E_SRC_CMD_LAST_TAG:
	    /* all the rest should not occur */
	    MS_ASSERT_ZERO("unexpected command");
	    break;
    }

    /* all commands are passed on to source */
    SRCPUSH_Command(p_this->p_attached_src,
		    DIAGNOSTIC_UPCAST_DEST_PUSH(p_this),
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
    DIAGNOSTIC_FILTER *p_this = DIAGNOSTIC_DOWNCAST_SRC_PUSH(p_src_push);

    MS_ASSERT((p_query->tag > E_SRC_PUSH_QUERY_TAG_INVALID) &&
	      (p_query->tag < E_SRC_PUSH_QUERY_TAG_LAST));

    switch(p_query->tag)
    {
	case E_SRC_PUSH_QUERY_TAG_BUFFER:
/* passing on to source */
	    SRCPUSH_QueryProp(p_this->p_attached_src,
			      DIAGNOSTIC_UPCAST_DEST_PUSH(p_this),
			      p_query);
	    break;

	case E_SRC_PUSH_QUERY_TAG_INVALID:
	case E_SRC_PUSH_QUERY_TAG_LAST:
/*
 * Invalid query
 */	    
	    MS_ASSERT_ZERO("Invalid query in DIAGNOSTIC");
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
    DIAGNOSTIC_FILTER *p_this = DIAGNOSTIC_DOWNCAST_SRC_PUSH(p_src_push);
/* pass on to source */
    SRCPUSH_SetThreshold(p_this->p_attached_src,
			 DIAGNOSTIC_UPCAST_DEST_PUSH(p_this),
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
    XDEBUG_DEFINE_FUNC_INFO("SrcPushDataWasRead");
    DIAGNOSTIC_FILTER *p_this = DIAGNOSTIC_DOWNCAST_SRC_PUSH(p_src_push);
    DIAGNOSTIC_EVENT event;
    DIAGNOSTIC_EVENT_DATA_WAS_READ data_was_read_event;

    XDEBUG_TRACE3_0("");
    
    /* passing on to source */
    SRCPUSH_DataWasRead(p_this->p_attached_src,
			DIAGNOSTIC_UPCAST_DEST_PUSH(p_this),
			ms_status,
			p_info);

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
    DIAGNOSTIC_FILTER *p_this = DIAGNOSTIC_DOWNCAST_SRC_PUSH(p_src_push);

    XDEBUG_TRACE3_0("");

/* send event up stream */
    SRCPUSH_EmptyBuffersDone(p_this->p_attached_src,
			     DIAGNOSTIC_UPCAST_DEST_PUSH(p_this),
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
    DIAGNOSTIC_FILTER *p_this = DIAGNOSTIC_DOWNCAST_DEST_PUSH(p_dest_push);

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
    DIAGNOSTIC_FILTER *p_this = DIAGNOSTIC_DOWNCAST_DEST_PUSH(p_dest_push);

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
    DIAGNOSTIC_FILTER *p_this = DIAGNOSTIC_DOWNCAST_DEST_PUSH(p_dest_push);
    return DIAGNOSTIC_UPCAST_FILTER(p_this);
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

    DIAGNOSTIC_FILTER *p_this = DIAGNOSTIC_DOWNCAST_DEST_PUSH(p_dest_push);
    DIAGNOSTIC_EVENT   security_event;

    MS_ASSERT((p_command->tag > E_DEST_CMD_UNDEF_TAG) &&
	      (p_command->tag < E_DEST_CMD_LAST_TAG));

    /* TBD: do we want to pass the command on? */       
    /*
      first pass the command ownwards 
       better to do this before handling the command so that 
       we will not get events related to the status before the command
       after we chagned our status
    */
    DESTPUSH_Command(p_this->p_attached_dest,
		     DIAGNOSTIC_UPCAST_SRC_PUSH(p_this),
		     p_command); 

    /* internal handling of the command */
    switch (p_command->tag)
    {
	case E_DEST_CMD_SET_SPEED_TAG:
	    /* keep record of updated speed */
	    p_this->is_forward =
		IS_FORWARD(p_command->data.set_speed_data);
	    break;

	case E_DEST_CMD_NEW_PACKET_OFFSET_TAG:
	    /* send event to fsm */
	    break;
	
	case E_DEST_CMD_SEND_PMT_DATA:
	    /* ignore */
	    break;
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

    DIAGNOSTIC_FILTER *p_this = DIAGNOSTIC_DOWNCAST_DEST_PUSH(p_dest_push);

    MS_ASSERT((p_query->tag > E_DEST_QUERY_TAG_INVALID) &&
	      (p_query->tag < E_DEST_QUERY_TYPE_LAST));

/* pass on to destination */
    DESTPUSH_QueryProp(p_this->p_attached_dest,
		       DIAGNOSTIC_UPCAST_SRC_PUSH(p_this),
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
    DIAGNOSTIC_FILTER *p_this = DIAGNOSTIC_DOWNCAST_DEST_PUSH(p_dest_push);
    DIAGNOSTIC_EVENT event;

    /* pass on the read needed */
    DESTPUSH_ReadNeeded(p_this->p_attached_dest,
			DIAGNOSTIC_UPCAST_SRC_PUSH(p_this),
			p_info);


    return;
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
    DIAGNOSTIC_FILTER *p_this = DIAGNOSTIC_DOWNCAST_DEST_PUSH(p_dest_push);
    DIAGNOSTIC_EVENT event;

    /* pass on CancelReadNeeded */
    DESTPUSH_CancelReadNeeded(p_this->p_attached_dest,
			      DIAGNOSTIC_UPCAST_SRC_PUSH(p_this));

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
    DIAGNOSTIC_FILTER *p_this = DIAGNOSTIC_DOWNCAST_DEST_PUSH(p_dest_push);

    XDEBUG_TRACE3_0("");
    
    /* pass the command on */
    DESTPUSH_EmptyBuffers(p_this->p_attached_dest,
			  DIAGNOSTIC_UPCAST_SRC_PUSH(p_this)); 
    return;
}


