/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details:

  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $

\*****************************************************************************/


/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */

/* project include files */
extern "C" {
#include "ms_xdebug.h"
}
#include "filter.hpp"

using namespace MSCPP;

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/* XDEBUG file id - for filtering of debug output for this source file */
XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_MS_filter_FILE_ID, "Filter");

/*****************************************************************************\
  \Constants
\*****************************************************************************/

/*****************************************************************************\
  \Variables
\*****************************************************************************/

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/* Note: Constructor assumes we use custom "new" function that clears memory */
MS_FILTER::MS_FILTER(TRACE_ASSOCIATION *p_parent)
{
    SetParentTraceAssociation(p_parent);
    
    m_async_callback = NULL;
    m_p_async_callback_user_data = NULL;
    m_num_items = 0;
    m_type = E_MS_FILTER_TYPE_UNDEFINED;
}

/*===========================================================================*/
MS_FILTER_TYPE MS_FILTER::GetType()
{
    return m_type;
}

/*===========================================================================*/
uint32_t MS_FILTER::GetNumItemRefs()
{
    return m_num_items;
}

/*===========================================================================*/
void MS_FILTER::IncrementRefCount()
{
    ++m_num_items;
}

/*===========================================================================*/
void MS_FILTER::DecrementRefCount()
{
    --m_num_items;
}

/*===========================================================================*/
void MS_FILTER::StoreAsyncCallback(
    _in_ FILTER_ASYNC_CALLBACK  callback,
    _in_ void                  *p_user_data)
{
    XDEBUG_DEFINE_FUNC_INFO("StoreAsyncCallback");
    
    XDEBUG_ASSERT(m_async_callback == NULL);
    
    /* store the callback and the user data */
    m_async_callback = callback;
    m_p_async_callback_user_data = p_user_data;
}


/*===========================================================================*/
void MS_FILTER::RaiseAsyncCallback(MS_STATUS result)
{
    XDEBUG_DEFINE_FUNC_INFO("RaiseAsyncCallback");

    XDEBUG_ASSERT(m_async_callback != NULL);
    if (m_async_callback != NULL)
    {
	/* save the callback */
	FILTER_ASYNC_CALLBACK callback = m_async_callback;

	/* invalidate the callback for next call (which can be stored in the 
	   context of invoking this callback). */
	m_async_callback = NULL;

	/* invoke the callback */
	callback(m_p_async_callback_user_data, result);
    }
}


#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)
/*===========================================================================*/
const char * MS_FILTER::TypeToString(_in_ MS_FILTER_TYPE type)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("FILTER_TypeToString");

    MS_ASSERT((type > E_MS_FILTER_TYPE_UNDEFINED) && (type < E_MS_FILTER_TYPE_LAST));

    switch (type)
    {
	case E_MS_FILTER_TYPE_REMUX:
	    return "E_MS_FILTER_TYPE_REMUX";
	case E_MS_FILTER_TYPE_TRANSCODER:
	    return "E_MS_FILTER_TYPE_TRANSCODER";
	case E_MS_FILTER_TYPE_TRANSCODER_EOF_SYNC:
	    return "E_MS_FILTER_TYPE_TRANSCODER_EOF_SYNC";
	case E_MS_FILTER_TYPE_SOFT_RASP:
	    return "E_MS_FILTER_TYPE_SOFT_RASP";
	case E_MS_FILTER_TYPE_DISK_SRC:
	    return "E_MS_FILTER_TYPE_DISK_SRC";
	case E_MS_FILTER_TYPE_NET_SRC:
	    return "E_MS_FILTER_TYPE_NET_SRC";
	case E_MS_FILTER_TYPE_TEE:
	    return "E_MS_FILTER_TYPE_TEE";
	case E_MS_FILTER_TYPE_POSITIONER:
	    return "E_MS_FILTER_TYPE_POSITIONER";
	case E_MS_FILTER_TYPE_NET_TRICK:
	    return "E_MS_FILTER_TYPE_NET_TRICK";
	case E_MS_FILTER_TYPE_SPLCPULLNTO1:
	    return "E_MS_FILTER_TYPE_SPLCPULLNTO1";
	case E_MS_FILTER_TYPE_SPLCPUSH1TON:
	    return "E_MS_FILTER_TYPE_SPLCPUSH1TON";
	case E_MS_FILTER_TYPE_SPLCPUSHNTO1:
	    return "E_MS_FILTER_TYPE_SPLCPUSHNTO1";
	case E_MS_FILTER_TYPE_PUSH2PULL:
	    return "E_MS_FILTER_TYPE_PUSH2PULL";
	case E_MS_FILTER_TYPE_BUFFERPUMP:
	    return "E_MS_FILTER_TYPE_BUFFERPUMP";
	case E_MS_FILTER_TYPE_DEMUXINP:
	    return "E_MS_FILTER_TYPE_DEMUXINP";
	case E_MS_FILTER_TYPE_SECURITY:
	    return "E_MS_FILTER_TYPE_SECURITY";
	case E_MS_FILTER_TYPE_POSITION_TRACKER:
	    return "E_MS_FILTER_TYPE_POSITION_TRACKER";
	case E_MS_FILTER_TYPE_CAMM_SECURITY:
	    return "E_MS_FILTER_TYPE_CAMM_SECURITY";
	case E_MS_FILTER_TYPE_VOD_SECURITY:
	    return "E_MS_FILTER_TYPE_VOD_SECURITY";
	case E_MS_FILTER_TYPE_DISK_DEST:
	    return "E_MS_FILTER_TYPE_DISK_DEST";
	case E_MS_FILTER_TYPE_INDEXING_SYNC:
	    return "E_MS_FILTER_TYPE_INDEXING_SYNC";
	case E_MS_FILTER_TYPE_NET_DEST:
	    return "E_MS_FILTER_TYPE_NET_DEST";
	case E_MS_FILTER_TYPE_DISPLAY:
	    return "E_MS_FILTER_TYPE_DISPLAY";
	case E_MS_FILTER_TYPE_PACER:
	    return "E_MS_FILTER_TYPE_PACER";
	case E_MS_FILTER_TYPE_PULL_PACER:
	    return "E_MS_FILTER_TYPE_PULL_PACER";
	case E_MS_FILTER_TYPE_PULL_NET_SRC:
	    return "E_MS_FILTER_TYPE_PULL_NET_SRC";
	case E_MS_FILTER_TYPE_PULL_HORIZONTAL_NET_SRC:
	    return "E_MS_FILTER_TYPE_PULL_HORIZONTAL_NET_SRC";
	case E_MS_FILTER_TYPE_STREAMING_SYNC:
	    return "E_MS_FILTER_TYPE_STREAMING_SYNC";
	case E_MS_FILTER_TYPE_DECODER_SYNC:
	    return "E_MS_FILTER_TYPE_DECODER_SYNC";
	case E_MS_FILTER_TYPE_REPEATER:
	    return "E_MS_FILTER_TYPE_REPEATER";
	case E_MS_FILTER_TYPE_ABRSRC_SYNC:
	    return "E_MS_FILTER_TYPE_ABRSRC_SYNC";
	case E_MS_FILTER_TYPE_ABRSRC_ASYNC:
		return "E_MS_FILTER_TYPE_ABRSRC_ASYNC";
	case E_MS_FILTER_TYPE_FT_SRC:
	    return "E_MS_FILTER_TYPE_FT_SRC";
	case E_MS_FILTER_TYPE_BDL:
		return "E_MS_FILTER_TYPE_BDL";
	case E_MS_FILTER_TYPE_DIAGNOSTIC:
	    return "E_MS_FILTER_TYPE_DIAGNOSTIC";
    case E_MS_FILTER_TYPE_BUFF_DEST:
            return "E_MS_FILTER_TYPE_BUFF_DEST";
	case E_MS_FILTER_TYPE_UC_PARSER:
	    return "E_MS_FILTER_TYPE_UC_PARSER";
	case E_MS_FILTER_TYPE_DECODER_WRITER:
	    return "E_MS_FILTER_TYPE_DECODER_WRITER";
	case E_MS_FILTER_TYPE_ESP:
	    return "E_MS_FILTER_TYPE_ESP";
	case E_MS_FILTER_TYPE_INJECTION_LIMITER:
	    return "E_MS_FILTER_TYPE_INJECTION_LIMITER";
	case E_MS_FILTER_TYPE_DTT:
	    return "E_MS_FILTER_TYPE_DTT";
	case E_MS_FILTER_TYPE_HUB:
	    return "E_MS_FILTER_TYPE_HUB";
	case E_MS_FILTER_TYPE_BLOB_INJECTOR:
	    return "E_MS_FILTER_TYPE_BLOB_INJECTOR";
	case E_MS_FILTER_TYPE_DRM_PUSH_FILTER:
	    return "E_MS_FILTER_TYPE_DRM_PUSH_FILTER";
	case E_MS_FILTER_TYPE_DRM_PULL_FILTER:
	    return "E_MS_FILTER_TYPE_DRM_PULL_FILTER";
	case E_MS_FILTER_TYPE_DRM_LICENSE_STORE_FILTER:
	    return "E_MS_FILTER_TYPE_DRM_LICENSE_STORE_FILTER";
	case E_MS_FILTER_TYPE_DRM_LICENSE_MGR_FILTER:
	    return "E_MS_FILTER_TYPE_DRM_LICENSE_MGR_FILTER";
	case E_MS_FILTER_TYPE_PMTINJECTOR:
	    return "E_MS_FILTER_TYPE_PMTINJECTOR";
	case E_MS_FILTER_TYPE_RANGE_LIMITER_FILTER:
	    return "E_MS_FILTER_TYPE_RANGE_LIMITER_FILTER";
	case E_MS_FILTER_TYPE_SW_DEMUX_RESTAMP_FILTER:
	    return "E_MS_FILTER_TYPE_SW_DEMUX_RESTAMP_FILTER";
	case E_MS_FILTER_TYPE_SW_TSP_FILTER:
	    return "E_MS_FILTER_TYPE_SW_TSP_FILTER";
	case E_MS_FILTER_TYPE_USB_CAM:
	    return "E_MS_FILTER_TYPE_USB_CAM";
	case E_MS_FILTER_TYPE_UNDEFINED:
	case E_MS_FILTER_TYPE_LAST:
	    return "BAD FILTER TYPE";
    }

    return NULL;
}

#endif

