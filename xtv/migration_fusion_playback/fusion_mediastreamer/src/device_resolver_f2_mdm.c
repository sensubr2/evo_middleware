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
 * @brief Implements the call to resolve a device in Fusion 2 projects.
 *        This is done through the mdm_device API.
 *
 */

/*****************************************************************************\
  \Include files
\*****************************************************************************/

#include <string.h>

#include "ms_types.h"
#include "ms_xdebug.h"
#include "event_mgr.hpp"
#include "device_resolver_common.h"
#include "mcm_common.h"
#include "mdm_device.h"
#include "mpm_device.h"


/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/* XDEBUG file id - for filtering of debug output for this source file */
XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_MS_POSITIONER_FILE_ID, "DEVRESOLVER_F2_MSM");

/*****************************************************************************\
  \Private Functions prototypes
\*****************************************************************************/

PUBFUNC MS_STATUS HandleResolveRegularDevice(
        XCONNECTION 		 xconnection,
        MS_DEVICE_TYPE    		 dev_type,
        char                        *p_dev_path,
        uint32_t                     dev_path_max_len);

PRVFUNC MS_STATUS HandleResolveDemuxSubDevice(
        XCONNECTION 		 xconnection,
        MS_DEVICE_TYPE    		 dev_type,
        char                        *p_dev_path,
        uint32_t                     dev_path_max_len);

PRVFUNC MS_STATUS HandleResolveIPTVInputDevice(
    XCONNECTION 		 xconnection,
    MS_DEVICE_TYPE    		 dev_type,
    char                        *p_dev_path,
    uint32_t                     dev_path_max_len);

#ifdef MS_ENABLE_DRM_WITH_GPDMA	
PRVFUNC MS_STATUS HandleResolveGpdmaChannelDevice(
        XCONNECTION 		 xconnection,
        MS_DEVICE_TYPE    		 dev_type,
        char                        *p_dev_path,
        uint32_t                     dev_path_max_len);

#endif /* MS_ENABLE_DRM_WITH_GPDMA	 */

#if defined(MS_ENABLE_DRM) || defined(ENABLE_STREAM_TO_NETWORK)
PRVFUNC MS_STATUS HandleResolveCMDDevice(
        XCONNECTION 		 xconnection,
        MS_DEVICE_TYPE    		 dev_type,
        char                        *p_dev_path,
        uint32_t                     dev_path_max_len);
#endif /* MS_ENABLE_DRM */


#ifdef ENABLE_TRANSCODING
PRVFUNC MS_STATUS HandleResolveTranscodingDevice(
	XCONNECTION 		 xconnection,
	MS_DEVICE_TYPE    	 dev_type,
	char                *p_dev_path,
	uint32_t             dev_path_max_len);
#endif

PRVFUNC MDM_DEVICE_TYPE ConvertToMDMDevType(MS_DEVICE_TYPE dev_type);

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

    /* some of the paramemters are just returned */
    switch (dev_type)
    {
	case E_MS_DEV_TYPE_VIDEO_DECODER:
	case E_MS_DEV_TYPE_AUDIO_DECODER:
	case E_MS_DEV_TYPE_CLOCK_SYNC:
	case E_MS_DEV_TYPE_IP_FRONTEND:
	case E_MS_DEV_TYPE_IP_DGREADER:
	case E_MS_DEV_TYPE_SUBTITLES_DECODER:
	    return HandleResolveRegularDevice(xconnection,
					      dev_type,
					      p_dev_path,
					      dev_path_max_len);
	    

	case E_MS_DEV_TYPE_TRANSCODER:
	case E_MS_DEV_TYPE_MUXER:
	case E_MS_DEV_TYPE_AUDIO_ENCODER:
	case E_MS_DEV_TYPE_VIDEO_ENCODER:
#ifdef ENABLE_TRANSCODING /*@todo transcoding*/
        return HandleResolveTranscodingDevice(xconnection,
                dev_type,
                p_dev_path,
                dev_path_max_len);
#else
	    MS_ASSERT_ZERO("Resolving transcoding devices not supported in this build");
		break;
#endif

	case E_MS_DEV_TYPE_CHUNK_INPUT:
	case E_MS_DEV_TYPE_DEMUX_OUTPUT:
	case E_MS_DEV_TYPE_REMUX:
	    return HandleResolveDemuxSubDevice(xconnection,
					       dev_type,
					       p_dev_path,
					       dev_path_max_len);
#ifdef MS_ENABLE_DRM_WITH_GPDMA
	case E_MS_DEV_TYPE_GPDMA:
	    MS_ASSERT_ZERO("Use E_MS_DEV_TYPE_GPDMA_CHANNEL in order to resolve a GPDMA instance");
	    return MS_STATUS_ERROR;
	case E_MS_DEV_TYPE_GPDMA_CHANNEL:
	    return HandleResolveGpdmaChannelDevice(xconnection,
						   dev_type,
						   p_dev_path,
						   dev_path_max_len);
#else /* MS_ENABLE_DRM_WITH_GPDMA */
	case E_MS_DEV_TYPE_GPDMA_CHANNEL:
	case E_MS_DEV_TYPE_GPDMA:
	    return MS_STATUS_ERROR;
#endif /* MS_ENABLE_DRM_WITH_GPDMA */

#if defined (MS_ENABLE_DRM) || defined(ENABLE_STREAM_TO_NETWORK)
	case E_MS_DEV_TYPE_CMD:
	    return HandleResolveCMDDevice(xconnection,
					  dev_type,
					  p_dev_path,
					  dev_path_max_len);
#else  /* MS_ENABLE_DRM */
	case E_MS_DEV_TYPE_CMD:
	    return MS_STATUS_ERROR;
#endif /* MS_ENABLE_DRM */
	case E_MS_DEV_TYPE_IPTV_INPUT:
	    return HandleResolveIPTVInputDevice(xconnection,
						dev_type,
						p_dev_path,
						dev_path_max_len);	    
	case E_MS_DEV_TYPE_LAST:
	case E_MS_DEV_TYPE_INVALID:
	    MS_ASSERT_ZERO("Invalid device type");
	    break;
    }
    
    return MS_STATUS_ERROR;
}

/*****************************************************************************\
  \Private function implementation
\*****************************************************************************/

/**
 * @brief Handles a request to resolve the name of a regular device
 *        (Video decoder, audio decoder)
 *
 * @param[in] xconnection The id of the connectino for which the device
 *                        should be resolved.
 * @param[in] dev_type The type of the device to resolve.
 * @param[out] p_dev_path Buffer to store the device path in
 * @param[out] dev_path_max_len Max length of the path
 *
 * @return the result of the requst to resolve
 */
PUBFUNC MS_STATUS HandleResolveRegularDevice(
    XCONNECTION 		 xconnection,
    MS_DEVICE_TYPE    		 dev_type,
    char                        *p_dev_path,
    uint32_t                     dev_path_max_len)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleResolveRegularDevice");
    
    SYSTEM_STATUS mpm_stat = MPM_STATUS_OK;
    MPM_DEVICE_ID mpm_device_file_handle = 0 ;
    char *p_dev_path_format = " ";
    MS_STATUS status = MS_STATUS_OK;
    
    switch (dev_type)
    {
	case E_MS_DEV_TYPE_VIDEO_DECODER:
	    p_dev_path_format = "/dev/nds/videodecoder%d";
	    break;
	case E_MS_DEV_TYPE_AUDIO_DECODER:
	    p_dev_path_format = "/dev/nds/audiodecoder%d";
	    break;
	case E_MS_DEV_TYPE_SUBTITLES_DECODER:
	    p_dev_path_format = "/no/such/decoder/subs%d";
	    break;
	    
	case E_MS_DEV_TYPE_CLOCK_SYNC:
	    p_dev_path_format = "/dev/nds/clocksync%d";
	    break;
	case E_MS_DEV_TYPE_IP_FRONTEND:
	    p_dev_path_format = "/dev/nds/ipfrontend%d";
	    break;
	case E_MS_DEV_TYPE_IP_DGREADER:
	    p_dev_path_format = "/dev/nds/ipdatagramreader%d";
	    break;

	case E_MS_DEV_TYPE_IPTV_INPUT:
	    MS_ASSERT_ZERO("IPTVInput devices are not handled here");
            break;	  	    
	case E_MS_DEV_TYPE_CHUNK_INPUT:
	case E_MS_DEV_TYPE_DEMUX_OUTPUT:
	case E_MS_DEV_TYPE_REMUX:
	    MS_ASSERT_ZERO("Demux sub devices are not handled here");
	    break;
	case E_MS_DEV_TYPE_GPDMA_CHANNEL:
	case E_MS_DEV_TYPE_GPDMA:
	case E_MS_DEV_TYPE_CMD:
	    MS_ASSERT_ZERO("Memory devices are not handled here");
	    break;	    
	
	case E_MS_DEV_TYPE_TRANSCODER:
	    p_dev_path_format = "/dev/nds/transcodeoutput%d";
	    break;
	case E_MS_DEV_TYPE_MUXER:
	    p_dev_path_format = "/dev/nds/muxer%d";
	    break;
	case E_MS_DEV_TYPE_AUDIO_ENCODER:
		p_dev_path_format="/dev/nds/audioencoder";
		break;
	case E_MS_DEV_TYPE_VIDEO_ENCODER:
		p_dev_path_format="/dev/nds/videoencoder";
		break;
	case E_MS_DEV_TYPE_INVALID:
	case E_MS_DEV_TYPE_LAST:
	    MS_ASSERT_ZERO("Invalid dev type");
	    break;
    }
    
    if (strlen(p_dev_path_format) > dev_path_max_len)
    {
        MS_ASSERT_ZERO("Buffer is too small for device path");
        XERR_RAISE(status, MS_STATUS_ERROR);
    }
    /*
     * In Fusion , there is no actual need to resolve the decoders' ID
     * as there is no need to open it...
     */ 
    
    if (mpm_stat == MPM_STATUS_OK)
    {
        sprintf(p_dev_path,
                p_dev_path_format,
                mpm_device_file_handle);
    }
    else
    {
        MS_ASSERT_ZERO("Failed to resolve device with MDM");
        XERR_RAISE(status, MS_STATUS_RESOLVE_DEVICE_ERROR);
    }

    XDEBUG_EXIT_POINT:
    return status;
}

/**
 * @brief Handles a request to resolve the name of a demux sub device
 *        (demux chunk, demux output, remux, etc.)
 *
 * @param xconnection The id of the connectino for which the device
 *                    should be resolved.
 * @param dev_type The type of the device to resolve.
 * @param p_response Pointer to the response wrapper.
 *
 * @return the result of the requst to resolve
 */
PRVFUNC MS_STATUS HandleResolveDemuxSubDevice(
        XCONNECTION 		 xconnection,
        MS_DEVICE_TYPE    		 dev_type,
        char                        *p_dev_path,
        uint32_t                     dev_path_max_len)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleResolveDemuxSubDevice");

    SYSTEM_STATUS mdm_stat;
    MDM_DEVICE_ID demux_id;
    MDM_DEVICE_ID demux_sub_dev_id;
    MS_STATUS status = MS_STATUS_OK;


    char *p_dev_path_format = " ";
    switch (dev_type)
    {
	case E_MS_DEV_TYPE_CHUNK_INPUT:
	    p_dev_path_format = "/dev/nds/demux%d/chunkinput%d";
	    break;
	case E_MS_DEV_TYPE_DEMUX_OUTPUT:
	    p_dev_path_format = "/dev/nds/demux%d/output%d";
	    break;
	case E_MS_DEV_TYPE_REMUX:
	    p_dev_path_format = "/dev/nds/demux%d/remux%d";
	    break;
	    
	case E_MS_DEV_TYPE_VIDEO_DECODER:
	case E_MS_DEV_TYPE_AUDIO_DECODER:
	case E_MS_DEV_TYPE_SUBTITLES_DECODER:
	case E_MS_DEV_TYPE_CLOCK_SYNC:
	case E_MS_DEV_TYPE_IP_FRONTEND:
	case E_MS_DEV_TYPE_IP_DGREADER:
	case E_MS_DEV_TYPE_GPDMA_CHANNEL:
	case E_MS_DEV_TYPE_GPDMA:
	case E_MS_DEV_TYPE_CMD:
	case E_MS_DEV_TYPE_IPTV_INPUT:
		case E_MS_DEV_TYPE_TRANSCODER: 
		case E_MS_DEV_TYPE_MUXER: 
		case E_MS_DEV_TYPE_VIDEO_ENCODER: 
		case E_MS_DEV_TYPE_AUDIO_ENCODER:
	    MS_ASSERT_ZERO("only demux sub devices are handled here");
	    break;
	    
	case E_MS_DEV_TYPE_INVALID:
	case E_MS_DEV_TYPE_LAST:
	    MS_ASSERT_ZERO("Invalid dev type");
	    break;
    }

    if (strlen(p_dev_path_format) > dev_path_max_len)
    {
        MS_ASSERT_ZERO("Buffer is too small for device path");
        XERR_RAISE(status, MS_STATUS_ERROR);
    }


    mdm_stat = MDM_DEVICE_RequestDeviceInstanceID(
            xconnection,
            MDM_DEVICE_DEMUX_CONTROL,
            &demux_id);
    if (mdm_stat == MDM_STATUS_OK)
    {
        mdm_stat = MDM_DEVICE_RequestDeviceInstanceID(
                xconnection,
                ConvertToMDMDevType(dev_type),
                &demux_sub_dev_id);

        if (mdm_stat == MDM_STATUS_OK)
        {
            sprintf(p_dev_path,
                    p_dev_path_format,
                    demux_id,
                    demux_sub_dev_id);
        }
        else
        {
            MS_ASSERT_ZERO("Failed to resolve demux ID with MDM");
            XERR_RAISE(status, MS_STATUS_RESOLVE_DEVICE_ERROR);
        }
    }
    else
    {
        MS_ASSERT_ZERO("Failed to resolve demux sub device with MDM");
        XERR_RAISE(status, MS_STATUS_RESOLVE_DEVICE_ERROR);
    }

    XDEBUG_EXIT_POINT:
    return status;
}

/**
 * @brief Handles a request to resolve the name of a IPTVInput device
 *
 * @param xconnection The id of the connectino for which the device
 *                    should be resolved.
 * @param dev_type The type of the device to resolve.
 * @param p_response Pointer to the response wrapper.
 *
 * @return the result of the requst to resolve
 */
PRVFUNC MS_STATUS HandleResolveIPTVInputDevice(
    XCONNECTION 		 xconnection,
    MS_DEVICE_TYPE    		 dev_type,
    char                        *p_dev_path,
    uint32_t                     dev_path_max_len)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleResolveIPTVInputDevice");
    XDEBUG_TRACE1_0("In");

    SYSTEM_STATUS mdm_stat = MDM_STATUS_OK;
    MDM_DEVICE_ID iptv_input_dev_id = 0;
    MS_STATUS status = MS_STATUS_OK;


    char *p_dev_path_format = " ";
    if(dev_type == E_MS_DEV_TYPE_IPTV_INPUT )
    {
	p_dev_path_format = MS_IPTV_INPUT_DEV_PATH_FORMAT;
    }
    else
    {
	MS_ASSERT_ZERO("only IPTVInput devices are handled here");
	XERR_RAISE(status, MS_STATUS_RESOLVE_DEVICE_ERROR);
    }

    if (strlen(p_dev_path_format) > dev_path_max_len)
    {
        MS_ASSERT_ZERO("Buffer is too small for device path");
        XERR_RAISE(status, MS_STATUS_ERROR);
    }
#ifndef ENABLE_IPTV_LIVE_HIJACKS
    mdm_stat = MDM_DEVICE_RequestDeviceInstanceID(
	xconnection,
	ConvertToMDMDevType(dev_type),
	&iptv_input_dev_id);
#endif
    if (mdm_stat == MDM_STATUS_OK)
    {
	sprintf(p_dev_path,
		p_dev_path_format,
		iptv_input_dev_id);
    }
    else
    {
	MS_ASSERT_ZERO("Failed to resolve IPTVInput ID with MDM");
	XERR_RAISE(status, MS_STATUS_RESOLVE_DEVICE_ERROR);
    }
    XDEBUG_TRACE1_2("Resolved IPTVInput: %s, xcon: %d", p_dev_path, xconnection);
XDEBUG_EXIT_POINT:
    return status;
}

#ifdef MS_ENABLE_DRM_WITH_GPDMA	
PRVFUNC MS_STATUS HandleResolveGpdmaChannelDevice(
        XCONNECTION 		 xconnection,
        MS_DEVICE_TYPE    		 dev_type,
        char                        *p_dev_path,
        uint32_t                     dev_path_max_len)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleResolveGpdmaChannelDevice");

    SYSTEM_STATUS mdm_stat;
    MDM_DEVICE_ID device_id;
    MDM_DEVICE_ID channel_id;
    MS_STATUS status = MS_STATUS_OK;


    char *p_dev_path_format = " ";
    switch (dev_type)
    {
	case E_MS_DEV_TYPE_GPDMA_CHANNEL:
	    p_dev_path_format = "/dev/nds/gpdma%d/channel%d";
	    break;
	case E_MS_DEV_TYPE_GPDMA:
	case E_MS_DEV_TYPE_CMD:
	case E_MS_DEV_TYPE_DEMUX_OUTPUT:
	case E_MS_DEV_TYPE_REMUX:
	case E_MS_DEV_TYPE_CHUNK_INPUT:
	case E_MS_DEV_TYPE_VIDEO_DECODER:
	case E_MS_DEV_TYPE_AUDIO_DECODER:
	case E_MS_DEV_TYPE_SUBTITLES_DECODER:
	case E_MS_DEV_TYPE_CLOCK_SYNC:
	case E_MS_DEV_TYPE_IP_FRONTEND:
	case E_MS_DEV_TYPE_IP_DGREADER:
	case E_MS_DEV_TYPE_IPTV_INPUT:	   
		case E_MS_DEV_TYPE_TRANSCODER:
		case E_MS_DEV_TYPE_MUXER:
		case E_MS_DEV_TYPE_VIDEO_ENCODER:
		case E_MS_DEV_TYPE_AUDIO_ENCODER:

	    MS_ASSERT_ZERO("only GPDMA channel devices are handled here");
	    break;
	    
	case E_MS_DEV_TYPE_INVALID:
	case E_MS_DEV_TYPE_LAST:
	    MS_ASSERT_ZERO("Invalid dev type");
	    break;
    }

    if (strlen(p_dev_path_format) > dev_path_max_len)
    {
        MS_ASSERT_ZERO("Buffer is too small for device path");
        XERR_RAISE(status, MS_STATUS_ERROR);
    }

    mdm_stat = MDM_DEVICE_RequestDeviceInstanceID(
            xconnection,
            MDM_DEVICE_MEMORY_GPDMA,
            &device_id);

    if (mdm_stat != MDM_STATUS_OK)
    {
        MS_ASSERT_ZERO("Failed to resolve gpdma sub device with MDM");
        XERR_RAISE(status, MS_STATUS_RESOLVE_DEVICE_ERROR);
    }
    mdm_stat = MDM_DEVICE_RequestDeviceInstanceID(
            xconnection,
            MDM_DEVICE_MEMORY_GPDMA_CHANNEL,
            &channel_id);

    if (mdm_stat == MDM_STATUS_OK)
    {
        sprintf(p_dev_path,
                p_dev_path_format,
                device_id,
                channel_id);
    }
    else
    {
        MS_ASSERT_ZERO("Failed to resolve gpdma sub device with MDM");
        XERR_RAISE(status, MS_STATUS_RESOLVE_DEVICE_ERROR);
    }
    XDEBUG_TRACE1_2("Resolved GPDMA channel: %s, xcon: %d", p_dev_path, xconnection);

    XDEBUG_EXIT_POINT:
    return status;
}

#endif /* MS_ENABLE_DRM_WITH_GPDMA */

#if defined(MS_ENABLE_DRM) || defined(ENABLE_STREAM_TO_NETWORK)
PRVFUNC MS_STATUS HandleResolveCMDDevice(
        XCONNECTION 		 xconnection,
        MS_DEVICE_TYPE    		 dev_type,
        char                        *p_dev_path,
        uint32_t                     dev_path_max_len)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleResolveCMDDevice");
    XDEBUG_TRACE1_0("In");
    SYSTEM_STATUS mdm_stat;
    MDM_DEVICE_ID channel_id;
    MS_STATUS status = MS_STATUS_OK;


    char *p_dev_path_format = " ";
    switch (dev_type)
    {
	case E_MS_DEV_TYPE_CMD:
	    p_dev_path_format = "/dev/nds/contiguousmemory%d";
   
	    break;
	case E_MS_DEV_TYPE_GPDMA:
	case E_MS_DEV_TYPE_GPDMA_CHANNEL:
	case E_MS_DEV_TYPE_DEMUX_OUTPUT:
	case E_MS_DEV_TYPE_REMUX:
	case E_MS_DEV_TYPE_CHUNK_INPUT:
	case E_MS_DEV_TYPE_VIDEO_DECODER:
	case E_MS_DEV_TYPE_AUDIO_DECODER:
	case E_MS_DEV_TYPE_SUBTITLES_DECODER:
	case E_MS_DEV_TYPE_CLOCK_SYNC:
	case E_MS_DEV_TYPE_IP_FRONTEND:
	case E_MS_DEV_TYPE_IP_DGREADER:
	case E_MS_DEV_TYPE_IPTV_INPUT:	    
		case E_MS_DEV_TYPE_TRANSCODER:
		case E_MS_DEV_TYPE_MUXER:
		case E_MS_DEV_TYPE_VIDEO_ENCODER:
		case E_MS_DEV_TYPE_AUDIO_ENCODER:

	    MS_ASSERT_ZERO("only CMD  devices are handled here");
	    break;
	    
	case E_MS_DEV_TYPE_INVALID:
	case E_MS_DEV_TYPE_LAST:
	    MS_ASSERT_ZERO("Invalid dev type");
	    break;
    }
    
    if (strlen(p_dev_path_format) > dev_path_max_len)
    {
        MS_ASSERT_ZERO("Buffer is too small for device path");
        XERR_RAISE(status, MS_STATUS_ERROR);
    }


    /*    mdm_stat = MDM_DEVICE_RequestDeviceInstanceID(
	xconnection,
 	MDM_DEVICE_MEMORY_CMD,
		&channel_id);
     */
    /*TODO: Erez remove the following two lines*/
    mdm_stat = MDM_STATUS_OK;
    channel_id = 0;

    if (mdm_stat == MDM_STATUS_OK)
    {
        sprintf(p_dev_path,
                p_dev_path_format,
                channel_id);
    }
    else
    {
        MS_ASSERT_ZERO("Failed to resolve cmd device with MDM");
        XERR_RAISE(status, MS_STATUS_RESOLVE_DEVICE_ERROR);
    }
    XDEBUG_TRACE1_2("p_dev_path; %s, channel_id %d",p_dev_path, channel_id);
    XDEBUG_EXIT_POINT:
    return status;
}
#endif /* MS_ENABLE_DRM */



#ifdef ENABLE_TRANSCODING
PRVFUNC MS_STATUS HandleResolveTranscodingDevice(
        XCONNECTION 		 xconnection,
        MS_DEVICE_TYPE    	 dev_type,
        char                 *p_dev_path,
        uint32_t             dev_path_max_len)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleResolveTranscodingDevice");

    SYSTEM_STATUS mpm_stat;
    MPM_DEVICE_ID device_id;
	MPM_DEVICE_TYPE mpm_type; /*@todo function like mdm*/
    MS_STATUS status = MS_STATUS_OK;


    char *p_dev_path_format = " ";
    switch (dev_type)
    {
		case E_MS_DEV_TYPE_TRANSCODER:
			p_dev_path_format = "/dev/nds/transcodeoutput%d";
			mpm_type = MPM_DEVICE_OUTPUT_MUXER_TRANSCODE_OUTPUT; /*why not MPM_DEVICE_OUTPUT_TRANSCODE_OUTPUT? ask Israel F.*/;
			break;
		case E_MS_DEV_TYPE_MUXER:
			p_dev_path_format = "/dev/nds/muxer%d";
			mpm_type = MPM_DEVICE_ENCODE_MUXER;
			break;
		case E_MS_DEV_TYPE_VIDEO_ENCODER:
			p_dev_path_format = "/dev/nds/videoencoder%d";
			mpm_type = MPM_DEVICE_ENCODE_VIDEO_ENCODER;
			break;
		case E_MS_DEV_TYPE_AUDIO_ENCODER:
			p_dev_path_format = "/dev/nds/audioencoder%d";
			mpm_type = MPM_DEVICE_ENCODE_AUDIO_ENCODER;
			break;
	case E_MS_DEV_TYPE_GPDMA_CHANNEL:
	case E_MS_DEV_TYPE_GPDMA:
	case E_MS_DEV_TYPE_CMD:
	case E_MS_DEV_TYPE_DEMUX_OUTPUT:
	case E_MS_DEV_TYPE_REMUX:
	case E_MS_DEV_TYPE_CHUNK_INPUT:
	case E_MS_DEV_TYPE_VIDEO_DECODER:
	case E_MS_DEV_TYPE_AUDIO_DECODER:
	case E_MS_DEV_TYPE_SUBTITLES_DECODER:
	case E_MS_DEV_TYPE_CLOCK_SYNC:
	case E_MS_DEV_TYPE_IP_FRONTEND:
	case E_MS_DEV_TYPE_IP_DGREADER:
	case E_MS_DEV_TYPE_IPTV_INPUT:	   

	    MS_ASSERT_ZERO("only Transcoding devices are handled here");
	    break;
	    
	case E_MS_DEV_TYPE_INVALID:
	case E_MS_DEV_TYPE_LAST:
	    MS_ASSERT_ZERO("Invalid dev type");
	    break;
    }

    if (strlen(p_dev_path_format) > dev_path_max_len)
    {
        MS_ASSERT_ZERO("Buffer is too small for device path");
        XERR_RAISE(status, MS_STATUS_ERROR);
    }

	mpm_stat = MPM_DEVICE_RequestDeviceInstanceID(
		xconnection,
		mpm_type,
		&device_id);
	
	if (mpm_stat == MPM_STATUS_OK)
	{
		sprintf(p_dev_path,
				p_dev_path_format,
				device_id);
	}
    else 
    {
        MS_ASSERT_ZERO("Failed to resolve transcoding devices with MPM");
        XERR_RAISE(status, MS_STATUS_RESOLVE_DEVICE_ERROR);
    }
	
    XDEBUG_TRACE1_2("Resolved transcoding device: %s, xcon: %d", p_dev_path, xconnection);

XDEBUG_EXIT_POINT:
    return status;
}
#endif /*ENABLE_TRANSCODING*/


/**
 * @brief Converts the device resolver device type to Fusion 2
 *        MDM device type.
 *
 * @param dev_type device type to convert to F2 MDM device type
 *
 * @return The MDM F2 device type.
 */
PRVFUNC MDM_DEVICE_TYPE ConvertToMDMDevType(MS_DEVICE_TYPE dev_type)
{
    XDEBUG_DEFINE_FUNC_INFO("ConvertToMDMDevType");

    MS_ASSERT((dev_type >= E_MS_DEV_TYPE_INVALID) &&
            (dev_type <= E_MS_DEV_TYPE_LAST));

    switch (dev_type)
    {
	case E_MS_DEV_TYPE_VIDEO_DECODER:
	    return MDM_DEVICE_DECODE_VIDEO_DECODER;
	    
	case E_MS_DEV_TYPE_AUDIO_DECODER:
	    return MDM_DEVICE_DECODE_AUDIO_DECODER;
	    
	case E_MS_DEV_TYPE_CLOCK_SYNC:
	    return MDM_DEVICE_DECODE_CLOCK_SYNC;
	    
	case E_MS_DEV_TYPE_CHUNK_INPUT:
	    return MDM_DEVICE_DEMUX_CHUNK_INPUT;
	    
#ifdef MS_ENABLE_DRM_WITH_GPDMA
	case E_MS_DEV_TYPE_GPDMA_CHANNEL:
	    return MDM_DEVICE_MEMORY_GPDMA_CHANNEL;
	case E_MS_DEV_TYPE_GPDMA:
	    return MDM_DEVICE_MEMORY_GPDMA;
#else /* MS_ENABLE_DRM_WITH_GPDMA */
	case E_MS_DEV_TYPE_GPDMA_CHANNEL:
	case E_MS_DEV_TYPE_GPDMA:
	    return MDM_DEVICE_ID_INVALID;
#endif /* MS_ENABLE_DRM_WITH_GPDMA */

#if defined(MS_ENABLE_DRM) || defined(ENABLE_STREAM_TO_NETWORK)
	case E_MS_DEV_TYPE_CMD:
	    return MDM_DEVICE_MEMORY_CMD;
#else /* MS_ENABLE_DRM */
	case E_MS_DEV_TYPE_CMD:
	    return MDM_DEVICE_ID_INVALID;
#endif /* MS_ENABLE_DRM */
    case E_MS_DEV_TYPE_DEMUX_OUTPUT:
        return MDM_DEVICE_DEMUX_OUTPUT;
	case E_MS_DEV_TYPE_IPTV_INPUT:
	    return MDM_DEVICE_MISC_IPTV;

	case E_MS_DEV_TYPE_IP_FRONTEND:
	case E_MS_DEV_TYPE_IP_DGREADER:
	case E_MS_DEV_TYPE_SUBTITLES_DECODER:
#if 1 /*ilya come here @todo MDM devices*/
	case E_MS_DEV_TYPE_VIDEO_ENCODER:
	case E_MS_DEV_TYPE_AUDIO_ENCODER:
#endif
	case E_MS_DEV_TYPE_INVALID:
	case E_MS_DEV_TYPE_LAST:
	    MS_ASSERT_ZERO("Invalid device type");
	    break;
    
    
 	/* @hack: use demux_output until transcoder has been added to MDM */
    case E_MS_DEV_TYPE_TRANSCODER:
        return MDM_DEVICE_DEMUX_OUTPUT;

    case E_MS_DEV_TYPE_REMUX:
        return MDM_DEVICE_DEMUX_REMUX;

 	/* @hack: use remux until muxer has been added to MDM */
    case E_MS_DEV_TYPE_MUXER:
        return MDM_DEVICE_DEMUX_REMUX;
	}
    return MDM_DEVICE_ID_INVALID;
}

