/*
   Copyright (c) NDS Limited 2005
   P R O P R I E T A R Y  & C O N F I D E N T I A L
   The copyright of this code and related documentation together with
   any other associated intellectual property rights are vested in
   NDS Limited and may not be used except in accordance with the terms
   of the licence that you have entered into with NDS Limited.
   Use of this material without an express licence from NDS Limited
   shall be an infringement of copyright and any other intellectual
   property rights that may be incorporated with this material.
*/

/**
 *
 * @file   ms_port_common.c
 * @author Ariel Zentner
 * @date   Thu Oct 18 15:46:43 2007
 *
 * @brief  functions common to all ms_porting layers
 *
 *
 */

#include "ms_port.h"



/*===========================================================================*/
PUBFUNC const char *MS_PORT_GetThreadName(_in_ MS_PORT_THREAD_TYPE 	 thread_type)
{
    switch(thread_type)
    {
	case E_MS_PORT_THREAD_TYPE_INVALID:
	    return "invalid thread name";

	case E_MS_PORT_THREAD_TYPE_EVENT_MGR:
	    return "EVENT_MGR_THREAD";

	case E_MS_PORT_THREAD_TYPE_FS_WT:
	    return "FS_WT_THREAD";

	case E_MS_PORT_THREAD_TYPE_DEV_RES_WT:
	    return "DEV_RES_WT_THREAD";

	case E_MS_PORT_THREAD_TYPE_CDI_WT:
	    return "CDI_WT_THREAD";

	case E_MS_PORT_THREAD_TYPE_MDI_WT:
	    return "MDI_WT_THREAD";

	case E_MS_PORT_THREAD_TYPE_RANGE_MGR_WT :
	    return "RANGE_MGR_THREAD";

	case E_MS_PORT_THREAD_TYPE_RANGE_WT:
	    return "RANGE_THREAD";

	case E_MS_PORT_THREAD_TYPE_CLIENT_NFY:
	    return "CLIENT_NFY_THREAD";

	case E_MS_PORT_THREAD_TYPE_NETWORK:
	    return "NETWORK_THREAD";
	case E_MS_PORT_THREAD_TYPE_GENERAL:
	    return "E_MS_PORT_THREAD_TYPE_GENERAL";

	case E_MS_PORT_THREAD_TYPE_AVCU_WT:
	    return "AVCU_WT_THREAD";

	case E_MS_PORT_THREAD_TYPE_DECODER_WRITER:
	    return "DECODER_WRITER_THREAD";

	case E_MS_PORT_THREAD_TYPE_ABR_WT:
	    return "ABR_WT_THREAD";

	case E_MS_PORT_THREAD_TYPE_ABR_HTTP_WT:
	    return "ABR_HTTP_WT_THREAD";

	case E_MS_PORT_THREAD_TYPE_DLI_WT:
	    return "DLI_WT_THREAD";

	case E_MS_PORT_THREAD_TYPE_DRM_WT:
	    return "DRM_WT_THREAD";

#ifdef SYSTEM_TYPE_MOR_CDI
	case E_MS_PORT_THREAD_TYPE_MSCUNIT_LLT:
	    return "E_MS_PORT_THREAD_TYPE_MSCUNIT_LLT";
#endif /*SYSTEM_TYPE_MOR_CDI*/
#ifdef ENABLE_HTTP_SERVER_SIMULATOR
	case E_MS_PORT_THREAD_TYPE_HTTP_SERVER_SIMULATOR_WT:
		return "E_MS_PORT_THREAD_TYPE_HTTP_SERVER_SIMULATOR_WT";
#endif /*ENABLE_HTTP_SERVER_SIMULATOR*/
	case E_MS_PORT_THREAD_TYPE_LAST:
	    return "invalid thread name";
    }
    return "unknown thread name";
}

