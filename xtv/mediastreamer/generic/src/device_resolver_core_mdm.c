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
 * @file   device_resolver_f2_mdm.c
 * @author Gal Moshitch
 * @date   Thu Jul 27 11:46:09 2006
 * 
 * @brief Implements the call to resolve a device in core project.
 *        This is done through the core mdm_device API.
 * 
 */


/*****************************************************************************\
  \Include files
\*****************************************************************************/

#include <stdio.h>
#include "ms_types.h"
#include "ms_xdebug.h"
#include "event_mgr.hpp"
#include "device_resolver_common.h"
#include "mdm_device.h"
#include "ms_port.h" /* for MS_PRINT */

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/* XDEBUG file id - for filtering of debug output for this source file */
XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_MS_POSITIONER_FILE_ID, 
			"DEVRESOLVER_CORE_MDM");

/*****************************************************************************\
  \Private Functions prototypes
\*****************************************************************************/


PRVFUNC MDM_DEVICE_TYPE ConvertToMDMDevType(MS_DEVICE_TYPE dev_type);

/*****************************************************************************\
  \Public functions implementation 
\*****************************************************************************/


/*****************************************************************************\
  \Core MDM stub 
\*****************************************************************************/

/*============================================================================*/
PUBFUNC MS_STATUS HandleResolveDeviceRequest(
    XCONNECTION 	         xconnection,
    MS_DEVICE_TYPE         	 dev_type, 
    char                        *p_dev_path,
    uint32_t                     dev_path_max_len)
{    
    XDEBUG_DEFINE_FUNC_INFO("HandleResolveDeviceRequest");

    if (iMDM_DEVICE_ResolveName(xconnection, 
				ConvertToMDMDevType(dev_type),
				p_dev_path) == 0)
    {
	return MS_STATUS_OK;
    }
    else 
    {
	return MS_STATUS_RESOLVE_DEVICE_ERROR;
    }
} 

/*****************************************************************************\
  \Private function implementation 
\*****************************************************************************/


/** 
 * @brief Converts the device resolver device type to core
 *        MDM device type.
 * 
 * @param dev_type device type to convert to core MDM device type
 * 
 * @return The MDM core device type.
 */
PRVFUNC MDM_DEVICE_TYPE ConvertToMDMDevType(MS_DEVICE_TYPE dev_type)
{
    XDEBUG_DEFINE_FUNC_INFO("ConvertToMDMDevType");

    MS_ASSERT((dev_type >= E_MS_DEV_TYPE_INVALID) &&
		  (dev_type <= E_MS_DEV_TYPE_LAST));

    switch (dev_type)
    {
	case E_MS_DEV_TYPE_VIDEO_DECODER:
	    return MDM_DEVICE_VIDEO_DECODER;

	case E_MS_DEV_TYPE_AUDIO_DECODER:
	    return MDM_DEVICE_AUDIO_DECODER;

	case E_MS_DEV_TYPE_CHUNK_INPUT:
	    return MDM_DEVICE_DEMUX_CHUNK_INPUT;

	case E_MS_DEV_TYPE_DEMUX_OUTPUT:
	    return MDM_DEVICE_DEMUX_OUTPUT;
	    
	case E_MS_DEV_TYPE_REMUX:
	    return MDM_DEVICE_DEMUX_REMUX;

	case E_MS_DEV_TYPE_IP_FRONTEND:
	    return MDM_DEVICE_IP_FRONTEND;
	    
	case E_MS_DEV_TYPE_IP_DGREADER:
	    return MDM_DEVICE_IP_DGREADER;
	    
	case E_MS_DEV_TYPE_CLOCK_SYNC:
	    return MDM_DEVICE_CLOCK_SYNC;
	    
#ifdef MS_ENABLE_DRM_WITH_GPDMA
	case E_MS_DEV_TYPE_GPDMA:
	    return MDM_DEVICE_MEMORY_GPDMA;
	case E_MS_DEV_TYPE_GPDMA_CHANNEL:
	    return MDM_DEVICE_MEMORY_GPDMA_CHANNEL;
    case E_MS_DEV_TYPE_CMD:
        return MDM_DEVICE_MEMORY_CMD;
#else
	case E_MS_DEV_TYPE_GPDMA:
	case E_MS_DEV_TYPE_GPDMA_CHANNEL:
    case E_MS_DEV_TYPE_CMD:
	    MS_ASSERT_ZERO("Invalid device type");
	    break;
#endif /* MS_ENABLE_DRM_WITH_GPDMA */
#ifdef ENABLE_TRANSCODING
	case E_MS_DEV_TYPE_VIDEO_ENCODER:
		return MDM_DEVICE_VIDEO_ENCODER;   /*!< Video Encoder*/
	case E_MS_DEV_TYPE_AUDIO_ENCODER:
		return MDM_DEVICE_AUDIO_ENCODER;   /*!< Audio Encoder*/
	case E_MS_DEV_TYPE_MUXER:
		return MDM_DEVICE_MUXER;  /*!< Muxer*/  
	case E_MS_DEV_TYPE_TRANSCODER:
		return MDM_DEVICE_TRANSCODE_OUTPUT_BUFFER; /*!< Transcode Output buffer*/
#else
	case E_MS_DEV_TYPE_VIDEO_ENCODER:
	case E_MS_DEV_TYPE_AUDIO_ENCODER:
	case E_MS_DEV_TYPE_MUXER:
	case E_MS_DEV_TYPE_TRANSCODER:
		MS_ASSERT_ZERO("Invalid device type");
        break;
#endif /*ENABLE_TRANSCODING*/

	case E_MS_DEV_TYPE_IPTV_INPUT:
	    MS_ASSERT_ZERO("IPTV Input are not supported in mor");
        break;
	case E_MS_DEV_TYPE_SUBTITLES_DECODER:
        return MDM_DEVICE_TTML_SUBTITLE_DECODER;
#ifdef MS_ENABLE_USB_CAM_LIVE
    case E_MS_DEV_TYPE_DVB_CI_CONTROLLER:
        return MDM_DEVICE_DVBCI_CONTROLLER;
#endif
	case E_MS_DEV_TYPE_INVALID:
	case E_MS_DEV_TYPE_LAST:
	    MS_ASSERT_ZERO("Invalid device type");
	    break;
    }

    return MDM_DEVICE_UNKNOWN;
}

