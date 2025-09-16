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
 * @file   device_resolver_stub.c
 * @author Gal Moshitch
 * @date   Thu Jul 27 11:46:09 2006
 * 
 * @brief Implements the call to resolve a device
 *
 * 
 */

/*****************************************************************************\
  \Include files
\*****************************************************************************/

#include <stdio.h>
#include <string.h>
#include "ms_xdebug.h"
#include "xcon.h"
#include "device_resolver_stub.h"


/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/* XDEBUG file id - for filtering of debug output for this source file */
XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_SMP_STUB_DEV_RES_FILE_ID, 
			"DEVRESOLVER_STUB");

#define VIDEO_DECODER_DEV_FORMAT  "/dev/nds/videodecoder%d"
#define AUDIO_DECODER_DEV_FORMAT  "/dev/nds/audiodecoder%d"
#define CHUNK_INPUT_DEV_FORMAT    "/dev/nds/demux%d/chunkinput%d"
#define DEMUX_INPUT_DEV_FORMAT    "/dev/nds/demux%d/input%d"
#define DEMUX_OUTPUT_DEV_FORMAT   "/dev/nds/demux%d/output%d"
#define DEMUX_CONTROL_DEV_FORMAT  "/dev/nds/demux%d/control"
#define REMUX_DEV_FORMAT          "/dev/nds/demux%d/remux%d"
#define RASP_DEV_FORMAT           "/dev/nds/demux%d/rasp%d"
#define IP_FRONTEND_DEV_FORMAT    "/dev/nds/ipfrontend%d"
#define IP_DGREADER_DEV_FORMAT    "/dev/nds/idatagramreader%d"

/*****************************************************************************\
  \Private Functions prototypes
\*****************************************************************************/

/*****************************************************************************\
  \Public functions implementation 
\*****************************************************************************/

/*============================================================================*/
PUBFUNC int DEV_RESOLVER_STUB_ResolveDeviceID(int 		xcon,
					      STUB_DEVICE_TYPE 	dev_type)
{
    XDEBUG_DEFINE_FUNC_INFO("DEV_RESOLVER_STUB_RequestDeviceInstanceID");
    int dev_id = -1;
    
    switch (dev_type)
    {
	case E_STUB_DEV_TYPE_VIDEO_DECODER:
	case E_STUB_DEV_TYPE_AUDIO_DECODER:
	case E_STUB_DEV_TYPE_CHUNK_INPUT:
	case E_STUB_DEV_TYPE_DEMUX_OUTPUT:
	case E_STUB_DEV_TYPE_DEMUX_CONTROL:
	case E_STUB_DEV_TYPE_REMUX:
	case E_STUB_DEV_TYPE_RASP:
	case E_STUB_DEV_TYPE_IP_FRONTEND:
	case E_STUB_DEV_TYPE_IP_DGREADER:
	    dev_id = XCON_GetDemuxInstance(xcon);
	    break;

	case E_STUB_DEV_TYPE_LAST:
	case E_STUB_DEV_TYPE_INVALID:
	    XDEBUG_ASSERT_ZERO("Invalid device type");
	    dev_id = -1;
	    break;
    }
    XDEBUG_TRACE1_3("xcon = %d, dev_type = %s, dev_id = %d",
		    xcon, DEV_RESOLVER_STUB_DevTypeToString(dev_type) ,dev_id);
    return dev_id;
}


/*============================================================================*/
PUBFUNC void DEV_RESOLVER_STUB_ResolveDevicePath(
    int 	 xcon,
    STUB_DEVICE_TYPE  	 dev_type,
    char 		*dev_path)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleResolveDeviceRequest");
   
    switch (dev_type)
    {
	case E_STUB_DEV_TYPE_VIDEO_DECODER:
	    sprintf(dev_path, VIDEO_DECODER_DEV_FORMAT,
		    DEV_RESOLVER_STUB_ResolveDeviceID(xcon, dev_type));
	    break;
	case E_STUB_DEV_TYPE_AUDIO_DECODER:
	    sprintf(dev_path, AUDIO_DECODER_DEV_FORMAT,
		    DEV_RESOLVER_STUB_ResolveDeviceID(xcon, dev_type));
	    break;
	case E_STUB_DEV_TYPE_CHUNK_INPUT:
	    sprintf(dev_path, 
		    CHUNK_INPUT_DEV_FORMAT,
		    DEV_RESOLVER_STUB_ResolveDeviceID(
			xcon,
			E_STUB_DEV_TYPE_DEMUX_CONTROL),
		    DEV_RESOLVER_STUB_ResolveDeviceID(xcon, dev_type));
	    break;
	case E_STUB_DEV_TYPE_DEMUX_OUTPUT:
	    sprintf(dev_path, 
		    DEMUX_OUTPUT_DEV_FORMAT,
		    DEV_RESOLVER_STUB_ResolveDeviceID(
			xcon,
			E_STUB_DEV_TYPE_DEMUX_CONTROL),
		    DEV_RESOLVER_STUB_ResolveDeviceID(xcon, dev_type));
	    break;
	case E_STUB_DEV_TYPE_DEMUX_CONTROL:
	    sprintf(dev_path, 
		    DEMUX_CONTROL_DEV_FORMAT,
		    DEV_RESOLVER_STUB_ResolveDeviceID(xcon, dev_type));
	    break;
	case E_STUB_DEV_TYPE_REMUX:
	    sprintf(dev_path, 
		    REMUX_DEV_FORMAT,
		    DEV_RESOLVER_STUB_ResolveDeviceID(
			xcon,
			E_STUB_DEV_TYPE_DEMUX_CONTROL),
		    DEV_RESOLVER_STUB_ResolveDeviceID(xcon, dev_type));
	    break;
	case E_STUB_DEV_TYPE_RASP:
	    sprintf(dev_path, 
		    RASP_DEV_FORMAT,
		    DEV_RESOLVER_STUB_ResolveDeviceID(
			xcon,
			E_STUB_DEV_TYPE_DEMUX_CONTROL),
		    DEV_RESOLVER_STUB_ResolveDeviceID(xcon, dev_type));
	    break;
	case E_STUB_DEV_TYPE_IP_FRONTEND:
	    sprintf(dev_path, 
		    IP_FRONTEND_DEV_FORMAT,
		    DEV_RESOLVER_STUB_ResolveDeviceID(xcon, dev_type));
	    break;	   
	case E_STUB_DEV_TYPE_IP_DGREADER:
	    sprintf(dev_path, 
		    IP_DGREADER_DEV_FORMAT,
		    DEV_RESOLVER_STUB_ResolveDeviceID(xcon, dev_type));
	    break;

	case E_STUB_DEV_TYPE_LAST:
	case E_STUB_DEV_TYPE_INVALID:
	    XDEBUG_ASSERT_ZERO("Invalid device type");
	    strcpy(dev_path, "invalid device type"); 
	    break;
    }

    XDEBUG_TRACE1_3("xcon = %d, dev_type = %s, dev_path = %s",
		    xcon, DEV_RESOLVER_STUB_DevTypeToString(dev_type),
		    dev_path);
}


/*============================================================================*/
PUBFUNC char* DEV_RESOLVER_STUB_DevTypeToString(STUB_DEVICE_TYPE dev_type)
{
    switch (dev_type)
    {
	case E_STUB_DEV_TYPE_INVALID:
	    return "E_STUB_DEV_TYPE_IVALID";
	case E_STUB_DEV_TYPE_VIDEO_DECODER:
	    return "E_STUB_DEV_TYPE_VIDEO_DECODER";
	case E_STUB_DEV_TYPE_AUDIO_DECODER:
	    return "E_STUB_DEV_TYPE_AUDIO_DECODER";
	case E_STUB_DEV_TYPE_CHUNK_INPUT:
	    return "E_STUB_DEV_TYPE_CHUNK_INPUT";
	case E_STUB_DEV_TYPE_DEMUX_OUTPUT:
	    return "E_STUB_DEV_TYPE_DEMUX_OUTPUT";
	case E_STUB_DEV_TYPE_DEMUX_CONTROL:
	    return "E_STUB_DEV_TYPE_DEMUX_CONTROL";
	case E_STUB_DEV_TYPE_REMUX:
	    return "E_STUB_DEV_TYPE_REMUX";
	case E_STUB_DEV_TYPE_RASP:
	    return "E_STUB_DEV_TYPE_RASP";
	case E_STUB_DEV_TYPE_LAST:
	    return "E_STUB_DEV_TYPE_LAST";
    }
    return "";
}
