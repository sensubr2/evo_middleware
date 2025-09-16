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
 * @file   device_resolver_test_chain.c
 * @author Gal Moshitch
 * @date   Thu Jul 27 11:46:09 2006
 *
 * @brief Implements the call to resolve a device when running with
 *        test_chain
 *
 * @note  This module assumes that the xconnection number is the demux
 *        number in use.
 *
 */

/*****************************************************************************\
  \Include files
\*****************************************************************************/

#include <stdio.h>
#include "ms_xdebug.h"
#include "xtvtypes.h"
#include "device_resolver_stub.h"
#include "device_resolver_common.h"


/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/* XDEBUG file id - for filtering of debug output for this source file */
XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_MS_POSITIONER_FILE_ID,
			"DEVRESOLVER_TEST_CHAIN");


#define VIDEO_DECODER_DEV_FORMAT "/dev/nds/videodecoder%d"
#define AUDIO_DECODER_DEV_FORMAT "/dev/nds/audiodecoder%d"
#define CHUNK_INPUT_DEV_FORMAT   "/dev/nds/demux%d/chunkinput%d"
#define DEMUX_INPUT_DEV_FORMAT   "/dev/nds/demux%d/input%d"
#define DEMUX_OUTPUT_DEV_FORMAT  "/dev/nds/demux%d/output%d"
#define REMUX_DEV_FORMAT         "/dev/nds/demux%d/remux%d"

/*****************************************************************************\
  \Private Functions prototypes
\*****************************************************************************/

PRVFUNC STUB_DEVICE_TYPE ConvertFromDevTypeToStubType(MS_DEVICE_TYPE dev_type);

/*****************************************************************************\
  \Public functions implementation
\*****************************************************************************/

/*============================================================================*/
PUBFUNC MS_STATUS HandleResolveDeviceRequest(
    XCONNECTION 	         xconnection,
    MS_DEVICE_TYPE         	 dev_type, 
    char                        *p_dev_path,
    uint32_t                     dev_path_max_len)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleResolveDeviceRequest");

    DEV_RESOLVER_STUB_ResolveDevicePath(
	xconnection,
	ConvertFromDevTypeToStubType(dev_type),
	p_dev_path);
    
    XDEBUG_TRACE1_3("xcon = %d, dev_type = %s, dev_path = %s",
		    xconnection,
		    DEVRESOLVER_DevTypeToString(dev_type),
		    p_dev_path);

    return MS_STATUS_OK;
}


/** 
 * @brief 
 * 
 * @param dev_type 
 * 
 * @return 
 */
PRVFUNC STUB_DEVICE_TYPE ConvertFromDevTypeToStubType(MS_DEVICE_TYPE dev_type)
{
    XDEBUG_DEFINE_FUNC_INFO("ConvertFromDevTypeToStubType");

    MS_ASSERT(dev_type >= E_MS_DEV_TYPE_INVALID &&
		  dev_type <= E_MS_DEV_TYPE_LAST);

    switch (dev_type)
    {
	case E_MS_DEV_TYPE_VIDEO_DECODER:
	    return E_STUB_DEV_TYPE_VIDEO_DECODER;

	case E_MS_DEV_TYPE_AUDIO_DECODER:
	    return E_STUB_DEV_TYPE_AUDIO_DECODER;

	case E_MS_DEV_TYPE_CHUNK_INPUT:
	    return E_STUB_DEV_TYPE_CHUNK_INPUT;

	case E_MS_DEV_TYPE_DEMUX_OUTPUT:
	    return E_STUB_DEV_TYPE_DEMUX_OUTPUT;
	    
	case E_MS_DEV_TYPE_REMUX:
	    return E_STUB_DEV_TYPE_REMUX;
	    
	default:
	    return E_STUB_DEV_TYPE_INVALID;
	    break;
    }
    
    return E_STUB_DEV_TYPE_INVALID;
}
