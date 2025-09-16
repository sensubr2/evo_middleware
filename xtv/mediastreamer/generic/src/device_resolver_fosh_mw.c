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
#include "event_mgr.h"
#include "device_resolver_common.h"
#include "device_resolver.h"
#include "mcm_common.h"
#include "mdm_device.h"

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

PRVFUNC MDM_DEVICE_TYPE ConvertToMDMDevType(MS_DEVICE_TYPE dev_type);

/*****************************************************************************\
  \Public functions implementation
\*****************************************************************************/

/*============================================================================*/
PUBFUNC MS_STATUS HandleResolveDeviceRequest(
    XCONNECTION 	         xconnection,
    MS_DEVICE_TYPE          	 dev_type, 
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
	    return HandleResolveRegularDevice(xconnection,
					      dev_type,
					      p_dev_path, 
					      dev_path_max_len);
	    break;

	case E_MS_DEV_TYPE_CHUNK_INPUT:
	case E_MS_DEV_TYPE_DEMUX_OUTPUT:
	case E_MS_DEV_TYPE_REMUX:
	    return HandleResolveDemuxSubDevice(xconnection,
					       dev_type,
					       p_dev_path, 
					       dev_path_max_len);
	    break;

	case E_MS_DEV_TYPE_LAST:
	case E_MS_DEV_TYPE_INVALID:
	    XDEBUG_ASSERT_ZERO("Invalid device type");
	    break;
    }

    return MS_STATUS_ERROR;
}

/*****************************************************************************\
  \Private function implementation
\*****************************************************************************/

/**
 * @brief Handles a request to resolve the name of a regular device
 *        (Video decoder, audio decoder, clocksync)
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

    SYSTEM_STATUS mdm_stat;
	
	MDM_DEVICE_ID mdm_device_id;
    char *p_dev_path_format = 0;
    MS_STATUS status = MS_STATUS_OK;

    switch (dev_type)
    {
	case E_MS_DEV_TYPE_VIDEO_DECODER:
	    p_dev_path_format = "/dev/nds/videodecoder%d";
	    break;
	case E_MS_DEV_TYPE_AUDIO_DECODER:
	    p_dev_path_format = "/dev/nds/audiodecoder%d";
	    break;
	case E_MS_DEV_TYPE_CLOCK_SYNC:
	    p_dev_path_format = "/dev/nds/clocksync%d";
	    break;

	case E_MS_DEV_TYPE_CHUNK_INPUT:
	case E_MS_DEV_TYPE_DEMUX_OUTPUT:
	case E_MS_DEV_TYPE_REMUX:
	    XDEBUG_ASSERT_ZERO("Demux sub devices are not handled here");
	    break;

	case E_MS_DEV_TYPE_INVALID:
	case E_MS_DEV_TYPE_LAST:
	    XDEBUG_ASSERT_ZERO("Invalid dev type");
	    break;
    }
    
    if (strlen(p_dev_path_format) > dev_path_max_len)
    {
	XDEBUG_ASSERT_ZERO("Buffer is too small for device path");
	XERR_RAISE(status, MS_STATUS_ERROR);
    }
    
    mdm_stat = MDM_DEVICE_RequestDeviceInstanceID(
	xconnection,
	ConvertToMDMDevType(dev_type),
	&mdm_device_id);
    if (mdm_stat == MDM_STATUS_OK)
    {
	sprintf(p_dev_path,
		p_dev_path_format,
		mdm_device_id);
    }
    else
    {
	XDEBUG_ASSERT_ZERO("Failed to resolve device with MDM");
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


    char *p_dev_path_format = 0;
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
   	case E_MS_DEV_TYPE_CLOCK_SYNC:

	    XDEBUG_ASSERT_ZERO("only demux sub devices are handled here");
	    break;

	case E_MS_DEV_TYPE_INVALID:
	case E_MS_DEV_TYPE_LAST:
	    XDEBUG_ASSERT_ZERO("Invalid dev type");
	    break;
    }

    if (strlen(p_dev_path_format) > dev_path_max_len)
    {
	XDEBUG_ASSERT_ZERO("Buffer is too small for device path");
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
	XDEBUG_ASSERT_ZERO("Failed to resolve demux ID with MDM");
	XERR_RAISE(status, MS_STATUS_RESOLVE_DEVICE_ERROR);
	}
    }
    else
    {
	XDEBUG_ASSERT_ZERO("Failed to resolve demux sub device with MDM");
	XERR_RAISE(status, MS_STATUS_RESOLVE_DEVICE_ERROR);
    }

XDEBUG_EXIT_POINT:
    return status;
}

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

    XDEBUG_ASSERT(dev_type >= E_MS_DEV_TYPE_INVALID &&
		  dev_type <= E_MS_DEV_TYPE_LAST);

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

	case E_MS_DEV_TYPE_DEMUX_OUTPUT:
	    return MDM_DEVICE_DEMUX_OUTPUT;

	case E_MS_DEV_TYPE_REMUX:
	    return MDM_DEVICE_DEMUX_REMUX;

	case E_MS_DEV_TYPE_INVALID:
	case E_MS_DEV_TYPE_LAST:
	    XDEBUG_ASSERT_ZERO("Invalid device type");
	    break;
    }

    return MDM_DEVICE_ID_INVALID;
}

