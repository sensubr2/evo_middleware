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

/*
 * Simulator of Fusion2 MDM component.
 * the simulator assumes that the xconnection number is always
 * the number of demux in use in that xconnection.
 * This works the mediastreamer internal test application (test_chain)
 */

#include "mdm_device.h"
#include "mpm_device.h"
#include "demuxcommon.h"
#include "device_resolver_stub.h"
#include "cdi_proxy_stub.h"
#include "ms_xdebug.h"    /* for XDEBUG      */
#include <sys/types.h>  /* for open() */
#include <sys/stat.h>   /* for open() */
#include <fcntl.h>      /* for open() */
#include <unistd.h>     /* for close() and page size */
#include "CDL_external_api.h"  /* for ES filter , change later */

/* this define is used to cause to work always on demux0 */
/* #define SINGLE_DEMUX */


#define VIDEO_DECODER_DEV_FORMAT "/dev/nds/videodecoder%d"
#define AUDIO_DECODER_DEV_FORMAT "/dev/nds/audiodecoder%d"
#define REMUX_DECODER_DEV_FORMAT "/dev/nds/demux%d/remux%d"


PRVFUNC STUB_DEVICE_TYPE ConvertFromMDMDevType(MDM_DEVICE_TYPE mdm_dev_type);
PRVFUNC STUB_DEVICE_TYPE ConvertFromMPMDevType(MPM_DEVICE_TYPE mpm_dev_type);


static MPM_DEVICE_MONITOR_INFO device_step_info;

/*===========================================================================*/
/*    MDM_Device API
 */
/*===========================================================================*/

/*===========================================================================*/
/**  @brief Initialises the MDM Device client library.
  *  @return #MDM_STATUS_OK upon successful completion.
  *  @return #MDM_STATUS_NOT_OK on any error.
  */
/*===========================================================================*/
SYSTEM_STATUS MDM_DEVICE_Init(void)
{
    return MDM_STATUS_OK;
}

/*===========================================================================*/
/**  @brief Terminates the MDM Device client library.
  *  @return #MDM_STATUS_OK upon successful completion.
  *  @return #MDM_STATUS_NOT_OK on any error.
 */
/*===========================================================================*/
SYSTEM_STATUS MDM_DEVICE_Term(void)
{
    return MDM_STATUS_OK;
}

/*===========================================================================*/
/**  @brief Allows MDM clients to request a device instance (device id) for a
  *  device type on a media connection. The client calls this method for each
  *  of the devices that it configures when preparing its part of the specified
  *  media connection in order to discover the id's of the devices that it must
  *  use.
  *
  *  @param[in]  h_media_connection The media connection handle.
  *  @param[in]  device_type The type of device requested.
  *  @param[out] device_instance The id of the requested device.
  *
  *  @return #MDM_STATUS_OK upon successful completion.
  *  @return #MDM_STATUS_NOT_OK on any error.
  *
  *  @pre  One or more of the device type must have been registered with MDM.
  *  @post If successful, MDM has identified an available device and returned
  *        its id.
  *  @sa   MDM_DEVICE_RegisterCapabilities().
  */
/*===========================================================================*/
SYSTEM_STATUS MDM_DEVICE_RequestDeviceInstanceID(
    MCM_MEDIACONN_HANDLE h_media_connection,
    MDM_DEVICE_TYPE device_type,
    MDM_DEVICE_ID* device_instance)
{
    MDM_STATUS status = MDM_STATUS_OK;

    switch (device_type)
    {
        case MDM_DEVICE_DEMUX_REMUX:
        case MDM_DEVICE_DEMUX_INPUT:
        case MDM_DEVICE_DEMUX_OUTPUT:
        case MDM_DEVICE_DEMUX_CHUNK_INPUT:
        case MDM_DEVICE_DEMUX_RASP:
        case MDM_DEVICE_DEMUX_RASP_GROUP:
            *device_instance =
                DEV_RESOLVER_STUB_ResolveDeviceID(
                    h_media_connection,
                    ConvertFromMDMDevType(device_type));
            break;
	    
        case MDM_DEVICE_DEMUX_CONTROL:
#ifdef SINGLE_DEMUX
            *device_instance = 0;
#else
            *device_instance =
                DEV_RESOLVER_STUB_ResolveDeviceID(
                    h_media_connection,
                    ConvertFromMDMDevType(device_type));
#endif
            break;

        default:
            *device_instance = -1;
            status = MDM_STATUS_NOT_OK;
            break;
    }
    return status;
}

/*===========================================================================*/
/**  @brief Allows MDM Clients to register a device and its capabilities with
  *  MDM.
  *
  *  @param[in] device_type The type of device being registered.
  *  @param[in] capabilities Pointer to the struct representing the device's
  *             capabilities.
  *
  *  @return #MDM_STATUS_OK upon successful completion.
  *  @return #MDM_STATUS_NOT_OK on any error.
  *
  *  @pre  None.
  *  @post If successful, MDM has registered the device and its capabilities in
  *        its internal store.
  */
/*===========================================================================*/
SYSTEM_STATUS MDM_DEVICE_RegisterCapabilities(MDM_DEVICE_TYPE device_type,
                                              const void* capabilities)
{
    return MDM_STATUS_NOT_IMPLEMENTED;
}

/*===========================================================================*/
/**  @brief Allows MDM clients to request an instance of a pooled device type.
  *  Pooled devices are allocated on a demux-wide basis and, though they may be
  *  used by any of the media connections that utilise the host demux, they do
  *  not belong to individual media connections and they are not automatically
  *  freed when the parent media connection is destroyed. Currently, tpid
  *  filters are the only devices that are accessed in this way.
  *
  *  Though all tpid filters are the same they are requested using two
  *  different device type identifiers, #MDM_DEVICE_DEMUX_TPIDFILTER_MPM and
  *  #MDM_DEVICE_DEMUX_TPIDFILTER_SFM, which identify the intended usage of the
  *  filter. MPM needs a single filter for each of the basic components of a tv
  *  service: video, audio, subtitles, etc. SFM, on the other hand, uses a
  *  large number of filters to acquire SI data as fast as possible. Whereas
  *  SFM can cope with having fewer filters than it would like, MPM can not.
  *  Consequently, if MDM is unable to find a free tpid filter for MPM usage,
  *  then it will instruct SFM to release one via a callback function that SFM
  *  must have already registered.
  *
  *  @param[in]  demux_id The demux from which the device is sought.
  *  @param[in]  device_type The type of pooled device requested.
  *  @param[out] device_id The pooled device that the client may use.
  *MS_CDI_PROXY_ioctl_wait(video_decoder_fd,
				       VIDEO_DECODER_START, 0)
  *  @return #MDM_STATUS_OK on success.
  *  @return #MDM_STATUS_NOT_OK otherwise.
  *
  *  @pre  The client should have first registered the required callback
  *        functions with #MDM_DEVICE_RegisterPooledDeviceNotification().
  *  @post If successful, MDM has marked the device as being in use.
  *  @sa   MDM_DEVICE_ReleasedDemuxPooledDevice()
  *  @sa   MDM_DEVICE_RegisterPooledDeviceNotification()
 */
/*===========================================================================*/
SYSTEM_STATUS MDM_DEVICE_RequestDemuxPooledDevice(MDM_DEVICE_ID demux_id,
                                                  MDM_DEVICE_TYPE device_type,
                                                  MDM_DEVICE_ID *device_id)
{
    return MDM_STATUS_NOT_IMPLEMENTED;
}

/*===========================================================================*/
/**  @brief Allows MDM clients to inform MDM that a particular instance of a
  *  pooled device has been released. The client should use this method when it
  *  voluntarily relinquishes control of a device that is no longer needed.
  *  Currently, the only devices that are pooled are tpid filters.
  *
  *  @param[in] demux_id The demux on which the device is located.
  *  @param[in] device_type The type of pooled device.
  *  @param[in] device_id The pooled device that has been released.
  *
  *  @return #MDM_STATUS_OK on success.
  *  @return #MDM_STATUS_NOT_OK otherwise.
  *
  *  @pre  The device should be marked as in use.
  *  @post If successful, MDM has marked the device as being free.
  *  @sa   MDM_DEVICE_RequestDemuxPooledDevice()
  *  @sa   MDM_DEVICE_RegisterPooledDeviceNotification()
 */
/*===========================================================================*/
SYSTEM_STATUS MDM_DEVICE_ReleasedDemuxPooledDevice(MDM_DEVICE_ID demux_id,
                                                   MDM_DEVICE_TYPE device_type,
                                                   MDM_DEVICE_ID device_id)
{
    return MDM_STATUS_NOT_IMPLEMENTED;
}

/*===========================================================================*/
/**  @brief Allows MDM clients to register a pair of callback functions that
  *  are used by MDM to demand that the client release a pooled device and to
  *  inform the client that more free devices are available.
  *
  *  @param[in] release_device_listener A pointer to a callback function used
  *             to instruct the client to release a device of a specific type.
  *  @param[in] new_device_listener A pointer to a callback function used to
  *             notify the client that a device of a specific type has become
  *             available.
  *
  *  @return #MDM_STATUS_OK on success.
  *  @return #MDM_STATUS_NOT_OK otherwise.
  *
  *  @sa   MDM_DEVICE_RequestDemuxPooledDevice()
  *  @sa   MDM_DEVICE_ReleasedDemuxPooledDevice()
  *  @sa   MDM_DEVICE_RELEASE_DEVICE_LISTENER
  *  @sa   MDM_DEVICE_NEW_INSTANCE_LISTENER
 */
/*===========================================================================*/
SYSTEM_STATUS MDM_DEVICE_RegisterPooledDeviceNotification(
    MDM_DEVICE_RELEASE_DEVICE_LISTENER release_device_listener,
    MDM_DEVICE_NEW_INSTANCE_LISTENER new_device_listener)
{
    return MDM_STATUS_NOT_IMPLEMENTED;
}

/*===========================================================================*/
/**  @brief Allows MDM clients to request a capability of the specified demux
  *  control device. As there is only one control device per demux, the id of
  *  the control device is identical to the id of the demux.
  *
  *  @param[in]  demux_id The id of the demux control device whose capability
  *              is to be retrieved.
  *  @param[in]  capability The type of capability to be retrieved.
  *  @param[out] value The value of the capability.
  *
  *  @return #MDM_STATUS_OK if the capability is retrieved ok.
  *  @return #MDM_STATUS_NOT_SUPPORTED if the capability type is valid but not
  *          supported.
  *  @return #MDM_STATUS_NOT_OK otherwise.
 */
/*===========================================================================*/
SYSTEM_STATUS MDM_DEVICE_GetDemuxControlCapUint32(MDM_DEVICE_ID demux_id,
                                                  MDM_DEVICE_DEMUX_CAP capability,
                                                  uint32_t *value)
{
    return MDM_STATUS_NOT_IMPLEMENTED;
}

/*===========================================================================*/
/**  @brief Allows MDM clients to register an
  *  #MDM_DEVICE_RESOLVE_CARRIER_NETWORK_ID callback function. Only one
  *  #MDM_DEVICE_RESOLVE_CARRIER_NETWORK_ID function may be registered,
  *  registering more than once will result in the existing function being
  *  overwritten by the new one.
  *
  *  @param[in] cn_resolve_fn #MDM_DEVICE_RESOLVE_CARRIER_NETWORK_ID callback
  *                           function.
  *
  *  @return #MDM_STATUS_OK if the function is registered, else
  *  #MDM_STATUS_NOT_OK.
  *
  *  @sa MDM_DEVICE_RESOLVE_CARRIER_NETWORK_ID
 */
/*===========================================================================*/
SYSTEM_STATUS MDM_DEVICE_RegisterCarrierNetworkResolver(
    MDM_DEVICE_RESOLVE_CARRIER_NETWORK_ID cn_resolve_fn)
{
    return MDM_STATUS_NOT_IMPLEMENTED;
}

/*===========================================================================*/
/**  @brief Allows MDM clients to register an
  *  #MDM_DEVICE_RESOLVE_INPUT_CONNECTION_LOCATOR callback function. Only one
  *  #MDM_DEVICE_RESOLVE_INPUT_CONNECTION_LOCATOR function may be registered,
  *  registering more than once will result in the existing function being
  *  overwritten by the new one.
  *
  *  @param[in] ic_locator_resolve_fn #MDM_DEVICE_RESOLVE_INPUT_CONNECTION_LOCATOR
  *                                   callback function.
  *
  *  @return #MDM_STATUS_OK if the function is registered, else
  *  #MDM_STATUS_NOT_OK.
  *
  *  @sa MDM_DEVICE_RESOLVE_INPUT_CONNECTION_LOCATOR
 */
/*===========================================================================*/
SYSTEM_STATUS MDM_DEVICE_RegisterInputConnectionLocatorResolver(
    MDM_DEVICE_RESOLVE_INPUT_CONNECTION_LOCATOR ic_locator_resolve_fn)
{
    return MDM_STATUS_NOT_IMPLEMENTED;
}





/*===========================================================================*/
/*    MPM_Device API
 */
/*===========================================================================*/

/*===========================================================================*/
/**  @brief Initialises the MPM Device client library.
  *  @return #MPM_STATUS_OK upon successful completion.
  *  @return #MPM_STATUS_NOT_OK on any error.
  */
/*===========================================================================*/
SYSTEM_STATUS MPM_DEVICE_Init(void)
{
    return MPM_STATUS_OK;
}

/*===========================================================================*/
/**  @brief Terminates the MPM Device client library.
  *  @return #MPM_STATUS_OK upon successful completion.
  *  @return #MPM_STATUS_NOT_OK on any error.
  */
/*===========================================================================*/
SYSTEM_STATUS MPM_DEVICE_Term(void)
{
    return MPM_STATUS_OK;
}

/*===========================================================================*/
/**  @brief Add an MPM device to be monitored. This allows clients to use the
  *  MPM to poll Posix devices in conjunction with other clients. To modify an
  *  existing monitor, this function should be called with the existing device
  *  and callback, and a new mask. The new mask will replace the previous one.
  *
  *  The MPM will call back the handler using the generated
  *  MPM_DEVICE_MONITOR_MPM_HANDLE and the supplied MPM_DEVICE_MONITOR_USER_HANDLE
  *  as parameters.
  *  A new MPM_DEVICE_MONITOR_MPM_HANDLE value will be generated for each call to
  *  MPM_DEVICE_AddDeviceMonitor, even if the call is just to modify the event
  *  mask to be monitored.
  *
  *  @param[in] h_media_connection Handle of the connection on which the device
  *             to be monitored is used.
  *  @param[in] device_type The type of device that events are to be monitored for.
  *  @param[in] monitor_info Structure containing information necessary to add
  *             the device monitor to the MPM.
  *  @param[in,out] h_monitor Handle used to identify the addition of the
  *             device monitor.
  *
  *  @return #MPM_STATUS_NOT_OK if the device monitor could not be added.
  *  @return #MPM_STATUS_OK if successful.
  */
/*===========================================================================*/
SYSTEM_STATUS MPM_DEVICE_AddDeviceMonitor(
    MCM_MEDIACONN_HANDLE h_media_connection,
    MPM_DEVICE_TYPE device_type,
    MPM_DEVICE_MONITOR_INFO monitor_info,
    MPM_DEVICE_MONITOR_MPM_HANDLE * h_monitor)
{
    return MPM_STATUS_NOT_SUPPORTED;
}

/*===========================================================================*/
/**  @brief Removes a CDI device currently being monitored. This allows clients
  *  to use the MPM to stop polling for Posix devices.
  *
  *  @param[in] h_media_connection Handle of the connection from which the device
  *             monitor is to be removed.
  *  @param[in] device The type of device that event monitoring is to be removed
  *             for.
  *  @param[in] handler Callback function to be removed.
  *
  *  @return #MPM_STATUS_OK on success.
  *  @return #MPM_STATUS_NOT_OK otherwise.
  */
/*===========================================================================*/
SYSTEM_STATUS MPM_DEVICE_RemoveDeviceMonitor(
    MPM_DEVICE_MONITOR_MPM_HANDLE h_monitor)
{
    return MPM_STATUS_NOT_SUPPORTED;
}

/*===========================================================================*/
/**  @brief Start the indicated device on the Media Connection.
  *
  *  If the MPM is in the middle of reconfiguring the device (e.g. in the case
  *  of PMT change) the caller will be blocked until the reconfiguration has
  *  has completed, at which point the caller's request will be processed.
  *  If the MPM has removed the device as a result of reconfiguration, the caller
  *  will be returned an error code.
  *  If the MPM has been blocking the caller for longer than a (configurable) timeout
  *  period (e.g. in the case of loss of CA permissions) the caller will be
  *  returned an error code.
  *
  *  @param[in] h_media_connection Handle of the connection on which the device
  *             should be started.
  *  @param[in] device The type of device that should be started.
  *
  *  @return #MPM_STATUS_OK on success.
  *  @return #MPM_STATUS_NO_DEVICE if the device has been removed, or if the
  *         device has not been allocated.
  *  @return #MPM_STATUS_INVALID_MC if access to the device is not allowed on
  *         this type of Media Connection.
  *  @return #MPM_STATUS_DEVICE_TIMEOUT if the call has been blocked for longer
  *         than the allowed timeout period (e.g. due to CA permission loss)
  *  @return #MPM_STATUS_NOT_OK otherwise.
  */
/*===========================================================================*/
SYSTEM_STATUS MPM_DEVICE_StartDevice(
    MCM_MEDIACONN_HANDLE h_media_connection,
    MPM_DEVICE_TYPE device_type)
{
    XDEBUG_DEFINE_FUNC_INFO("MPM_DEVICE_StartDevice");

    int                device_id;
    char               dev_path[NDS_MAX_DEV_LENGTH]; 
    int                device_fd;
    int                retval;
    MDM_DEVICE_ID demux_sub_dev_id;

    dev_path[0] = 0;

    if(device_type == 	MPM_DEVICE_DECODE_AUDIO_ES_FILTER)
    {
	if( CDL_StartAudioESFilter(h_media_connection) == 0 ) 
	{
	    return MPM_STATUS_OK; 
	}
	return MPM_STATUS_NOT_OK; 
    }
    else if (device_type == MPM_DEVICE_DECODE_VIDEO_ES_FILTER)
    {
	if( CDL_StartVideoESFilter(h_media_connection) == 0 ) 
	{
	    return MPM_STATUS_OK; 
	}
	return MPM_STATUS_NOT_OK; 
    }
    else if( device_type == MPM_DEVICE_DECODE_REMUX)
    {
	device_id =
                DEV_RESOLVER_STUB_ResolveDeviceID(
                    h_media_connection,
                    ConvertFromMDMDevType( MDM_DEVICE_DEMUX_CONTROL));

	demux_sub_dev_id = DEV_RESOLVER_STUB_ResolveDeviceID(
		h_media_connection,
		ConvertFromMDMDevType(MDM_DEVICE_DEMUX_REMUX));
	    
	if ((device_type != 0) && (demux_sub_dev_id !=0) )
	{
	    sprintf(dev_path,
		    REMUX_DECODER_DEV_FORMAT,
		    device_id,
		    demux_sub_dev_id);
	}
    }
    
    else if(device_type == MPM_DEVICE_DECODE_VIDEO_DECODER)
    {
	device_id =
	    DEV_RESOLVER_STUB_ResolveDeviceID(
		h_media_connection,
		ConvertFromMPMDevType(device_type));
	
	sprintf(dev_path,
		VIDEO_DECODER_DEV_FORMAT,
		device_id);
    }
    else if(device_type == MPM_DEVICE_DECODE_AUDIO_DECODER)
    {
	device_id =
	    DEV_RESOLVER_STUB_ResolveDeviceID(
		h_media_connection,
		ConvertFromMPMDevType(device_type));
	    sprintf(dev_path,
		    AUDIO_DECODER_DEV_FORMAT,
		    device_id);
    }
    else
    {
	XDEBUG_ASSERT_ZERO("unsupported device type");
	return MPM_STATUS_NOT_OK;
    }

    if (dev_path[0] != 0)
    {
	XDEBUG_TRACE1_1("trying to retrieve dev path ", dev_path); 
	device_fd = CDI_PROXY_STUB_Open(dev_path, O_RDWR);
	if (device_fd < 0)
	{
	    XDEBUG_ASSERT_ZERO("couldn't get fd");
	    return MPM_STATUS_NOT_OK;
	}
    }

    switch (device_type)
    {
	case MPM_DEVICE_DECODE_VIDEO_DECODER:
	    retval = CDI_PROXY_STUB_IoctlWait(device_fd, VIDEO_DECODER_START, 0);
	    break;
	case MPM_DEVICE_DECODE_AUDIO_DECODER:
	    retval = CDI_PROXY_STUB_IoctlWait(device_fd, AUDIO_DECODER_START_EX, 0);
	    break;
	case MPM_DEVICE_DECODE_REMUX:
	    retval = CDI_PROXY_STUB_IoctlWait(device_fd, DEMUX_START, 0);
	    break;
	default:
	    XDEBUG_ASSERT_ZERO("unsupported device type");
	    break;
    } 
     
    if (retval < 0)
    {
	XDEBUG_ASSERT_ZERO("couldn't start device");
	return MPM_STATUS_NOT_OK;
    } 
    return MPM_STATUS_OK;
}

/*===========================================================================*/
/**  @brief Stop the indicated device on the Media Connection.
  *
  *  If the MPM is in the middle of reconfiguring the device (e.g. in the case
  *  of PMT change) the caller will be blocked until the reconfiguration has
  *  has completed, at which point the caller's request will be processed.
  *  If the MPM has removed the device as a result of reconfiguration, the caller
  *  will be returned an error code.
  *  If the MPM has been blocking the caller for longer than a (configurable) timeout
  *  period (e.g. in the case of loss of CA permissions) the caller will be
  *  returned an error code.
  *
  *  @param[in] h_media_connection Handle of the connection on which the device
  *             should be stopped.
  *  @param[in] device The type of device that should be stopped.
  *
  *  @return #MPM_STATUS_OK on success.
  *  @return #MPM_STATUS_NO_DEVICE if the device has been removed, or if the
  *         device has not been allocated.
  *  @return #MPM_STATUS_INVALID_MC if access to the device is not allowed on
  *         this type of Media Connection.
  *  @return #MPM_STATUS_DEVICE_TIMEOUT if the call has been blocked for longer
  *         than the allowed timeout period (e.g. due to CA permission loss)
  *  @return #MPM_STATUS_NOT_OK otherwise.
  */
/*===========================================================================*/
SYSTEM_STATUS MPM_DEVICE_StopDevice(MCM_MEDIACONN_HANDLE h_media_connection,
                                    MPM_DEVICE_TYPE device_type)

{
    int                device_id;
    char               dev_path[NDS_MAX_DEV_LENGTH]; 
    int                device_fd;
    int                retval;

    XDEBUG_DEFINE_FUNC_INFO("MPM_DEVICE_StopDevice");
    if( device_type == MPM_DEVICE_DECODE_AUDIO_ES_FILTER)
    {
	if(CDL_StopAudioESFilter(h_media_connection) == 0 )
	{
	    return MPM_STATUS_OK; 
	}		
	return MPM_STATUS_NOT_OK; 
    }
    else if ( device_type == MPM_DEVICE_DECODE_VIDEO_ES_FILTER)
    {
	if(CDL_StopVideoESFilter(h_media_connection) == 0 )
	{
	    return MPM_STATUS_OK; 
	}		
	return MPM_STATUS_NOT_OK; 
    }
    else 
    {
	XDEBUG_TRACE2_0("not ES type ");
    }

    dev_path[0] = 0;
    device_id =
	DEV_RESOLVER_STUB_ResolveDeviceID(
	    h_media_connection,
	    ConvertFromMPMDevType(device_type));
    
    switch (device_type)
    {
	case MPM_DEVICE_DECODE_VIDEO_DECODER:
	    sprintf(dev_path,
		    VIDEO_DECODER_DEV_FORMAT,
		    device_id);
	    break;
	case MPM_DEVICE_DECODE_AUDIO_DECODER:
	    sprintf(dev_path,
		    AUDIO_DECODER_DEV_FORMAT,
		    device_id);	    
	    break;
	default:
	    XDEBUG_ASSERT_ZERO("unsupported device type");
	    break;
    }
    
    if (dev_path[0] != 0)
    {
	XDEBUG_TRACE1_1("trying to retrieve fd of %s", dev_path); 
	device_fd = CDI_PROXY_STUB_Open(dev_path, O_RDWR);
	if (device_fd < 0)
	{
	    XDEBUG_ASSERT_ZERO("couldn't get fd");
	    return MPM_STATUS_NOT_OK;
	}
    }
    
	switch (device_type)
	{
	    case MPM_DEVICE_DECODE_VIDEO_DECODER:
		retval = CDI_PROXY_STUB_IoctlWait(device_fd, VIDEO_DECODER_STOP, 0);
		break;
	    case MPM_DEVICE_DECODE_AUDIO_DECODER:
		retval = CDI_PROXY_STUB_IoctlWait(device_fd, AUDIO_DECODER_STOP, 0);
		break;
	    default:
		XDEBUG_ASSERT_ZERO("unsupported device type");
		break;
	}
	
	if (retval < 0)
	{
	    XDEBUG_ASSERT_ZERO("couldn't stop device");
	    return MPM_STATUS_NOT_OK;
	} 
	return MPM_STATUS_OK;
}
    
/*===========================================================================*/
/**  @brief Flush the video decoder rate buffer on the Media Connection.
  *
  *  If the MPM is in the middle of reconfiguring the device (e.g. in the case
  *  of PMT change) the caller will be blocked until the reconfiguration has
  *  has completed, at which point the caller's request will be processed.
  *  If the MPM has removed the device as a result of reconfiguration, the caller
  *  will be returned an error code.
  *  If the MPM has been blocking the caller for longer than a (configurable) timeout
  *  period (e.g. in the case of loss of CA permissions) the caller will be
  *  returned an error code.
  *
  *  @param[in] h_media_connection Handle of the connection on which the video
  *             decoder rate buffer should be flushed.
  *
  *  @return #MPM_STATUS_OK on success.
  *  @return #MPM_STATUS_NO_DEVICE if the device has been removed, or if the
  *         device has not been allocated.
  *  @return #MPM_STATUS_INVALID_MC if access to the device is not allowed on
  *         this type of Media Connection.
  *  @return #MPM_STATUS_DEVICE_TIMEOUT if the call has been blocked for longer
  *         than the allowed timeout period (e.g. due to CA permission loss)
  *  @return #MPM_STATUS_NOT_OK otherwise.
  */
/*===========================================================================*/
SYSTEM_STATUS MPM_DEVICE_FlushVideoDecoderRateBuffer(
    MCM_MEDIACONN_HANDLE h_media_connection)
{
    int                device_id ;
    int                retval;
    char               dev_path[NDS_MAX_DEV_LENGTH]; 
    int                video_decoder_fd;

    XDEBUG_DEFINE_FUNC_INFO("MPM_DEVICE_FlushVideoDecoderRateBuffer");
    device_id =
	DEV_RESOLVER_STUB_ResolveDeviceID(
	    h_media_connection,
	    ConvertFromMPMDevType(MPM_DEVICE_DECODE_VIDEO_DECODER));

    sprintf(dev_path,
	    VIDEO_DECODER_DEV_FORMAT,
	    device_id);

    video_decoder_fd = CDI_PROXY_STUB_Open(dev_path, O_RDWR);
    if (video_decoder_fd < 0)
    {
	XDEBUG_ASSERT_ZERO("couldn't get video decoder fd");
	return MPM_STATUS_NOT_OK;
    }

    retval = CDI_PROXY_STUB_IoctlWait(
	video_decoder_fd, 
	VIDEO_DECODER_FLUSH_RATE_BUFFER, 
	0);

    if (retval < 0)
    {
	XDEBUG_ASSERT_ZERO("couldn't flush video dec rate buf");
	return MPM_STATUS_NOT_OK;
    } 
    return MPM_STATUS_OK;
}

/*===========================================================================*/
/**  @brief Get the video decoder rate buffer state on the Media Connection.
  *
  *  If the MPM is in the middle of reconfiguring the device (e.g. in the case
  *  of PMT change) the caller will be blocked until the reconfiguration has
  *  has completed, at which point the caller's request will be processed.
  *  If the MPM has removed the device as a result of reconfiguration, the caller
  *  will be returned an error code.
  *  If the MPM has been blocking the caller for longer than a (configurable) timeout
  *  period (e.g. in the case of loss of CA permissions) the caller will be
  *  returned an error code.
  *
  *  @param[in] h_media_connection Handle of the connection on which the video
  *             decoder rate buffer state should be fetched.
  *  @param[out] buffer_state The current buffer state of the device.
  *
  *  @return #MPM_STATUS_OK on success.
  *  @return #MPM_STATUS_NO_DEVICE if the device has been removed, or if the
  *         device has not been allocated.
  *  @return #MPM_STATUS_INVALID_MC if access to the device is not allowed on
  *         this type of Media Connection.
  *  @return #MPM_STATUS_DEVICE_TIMEOUT if the call has been blocked for longer
  *         than the allowed timeout period (e.g. due to CA permission loss)
  *  @return #MPM_STATUS_NOT_OK otherwise.
  */
/*===========================================================================*/
SYSTEM_STATUS MPM_DEVICE_GetVideoDecoderRateBuffer(
    MCM_MEDIACONN_HANDLE h_media_connection, 
    VideoDecoderRateBufferState * buffer_state)
{
    XDEBUG_DEFINE_FUNC_INFO("MPM_DEVICE_GetVideoDecoderRateBuffer");
    int                device_id;
    int                retval;
    char               dev_path[NDS_MAX_DEV_LENGTH]; 
    int                video_decoder_fd;

    device_id =
	DEV_RESOLVER_STUB_ResolveDeviceID(
	    h_media_connection,
	    ConvertFromMPMDevType(MPM_DEVICE_DECODE_VIDEO_DECODER));

    sprintf(dev_path,
	    VIDEO_DECODER_DEV_FORMAT,
	    device_id);

    video_decoder_fd = CDI_PROXY_STUB_Open(dev_path, O_RDWR);
    if (video_decoder_fd < 0)
    {
	XDEBUG_ASSERT_ZERO("couldn't get video decoder fd");
	return MPM_STATUS_NOT_OK;
    }

    retval = CDI_PROXY_STUB_IoctlWait(
	video_decoder_fd, 
	VIDEO_DECODER_GET_RATE_BUFFER_STATE,
	buffer_state);
    if (retval < 0)
    {
	XDEBUG_ASSERT_ZERO("couldn't get video dec rate buf");
	return MPM_STATUS_NOT_OK;
    } 
    return MPM_STATUS_OK;
}

/*===========================================================================*/
/**  @brief Get the video decoder modes that are supported by the video decoder
  *  allocated to the Media Connection.
  *
  *  If the MPM is in the middle of reconfiguring the device (e.g. in the case
  *  of PMT change) the caller will be blocked until the reconfiguration has
  *  has completed, at which point the caller's request will be processed.
  *  If the MPM has removed the device as a result of reconfiguration, the caller
  *  will be returned an error code.
  *  If the MPM has been blocking the caller for longer than a (configurable) timeout
  *  period (e.g. in the case of loss of CA permissions) the caller will be
  *  returned an error code.
  *
  *  @param[in] h_media_connection Handle of the connection on which the video
  *             decoder rate buffer state should be fetched.
  *  @param[out] decoder_modes The decoder modes that are supported by the
  *             video decoder allocated to the Media Connection.
  *
  *  @return #MPM_STATUS_OK on success.
  *  @return #MPM_STATUS_NO_DEVICE if the device has been removed, or if the
  *         device has not been allocated.
  *  @return #MPM_STATUS_INVALID_MC if access to the device is not allowed on
  *         this type of Media Connection.
  *  @return #MPM_STATUS_DEVICE_TIMEOUT if the call has been blocked for longer
  *         than the allowed timeout period (e.g. due to CA permission loss)
  *  @return #MPM_STATUS_NOT_OK otherwise.
  */
/*===========================================================================*/
SYSTEM_STATUS MPM_DEVICE_GetVideoDecoderSupportedModes(
    MCM_MEDIACONN_HANDLE h_media_connection, 
    uint32_t * decoder_modes)
{
    XDEBUG_DEFINE_FUNC_INFO("MPM_DEVICE_GetVideoDecoderSupportedModes");
    int                device_id;
    char               dev_path[NDS_MAX_DEV_LENGTH]; 
    int                video_decoder_fd;

    uint32_t                video_dec_caps_version;
    VideoDecoderCapsEx      video_decoder_caps;
    VideoDecoderCapsV1      caps_v0;
    VideoDecoderCapsV1      caps_v1;

    device_id =
	DEV_RESOLVER_STUB_ResolveDeviceID(
	    h_media_connection,
	    ConvertFromMPMDevType(MPM_DEVICE_DECODE_VIDEO_DECODER));

    sprintf(dev_path,
	    VIDEO_DECODER_DEV_FORMAT,
	    device_id);

    video_decoder_fd = CDI_PROXY_STUB_Open(dev_path, O_RDWR);
    if (video_decoder_fd < 0)
    {
	XDEBUG_ASSERT_ZERO("couldn't get video decoder fd");
	return MPM_STATUS_NOT_OK;
    }

    /* first, retrieve the cap versions available in the decoder */
    if (CDI_PROXY_STUB_IoctlWait(
	    video_decoder_fd,
	    VIDEO_DECODER_GET_CAPS_EX_VERSIONS,
	    &video_dec_caps_version) == 0)
    {
	if (video_dec_caps_version & VIDEO_DECODER_CAP_V1)
	{
	    video_decoder_caps.version = VIDEO_DECODER_CAP_V1;
	    video_decoder_caps.capability = &caps_v1;
	    video_decoder_caps.capabilitySize = sizeof(caps_v1);
	    
	    if (CDI_PROXY_STUB_IoctlWait(
		    video_decoder_fd,
		    VIDEO_DECODER_GET_CAPS_EX,
		    &video_decoder_caps) == 0)
	    {
		*decoder_modes = caps_v1.decodingModes;		
	    }
	    else
	    {
		XDEBUG_ASSERT_ZERO("Failed to get video decoder V1 caps");
		*decoder_modes = VIDEO_DECODER_SKIP_NONE;
	    }
	}
	else /* caps V0 */
	{
	    video_decoder_caps.version = VIDEO_DECODER_CAP_V0;
	    video_decoder_caps.capability = &caps_v0;
	    video_decoder_caps.capabilitySize = sizeof(caps_v0);

	    if (CDI_PROXY_STUB_IoctlWait(
		    video_decoder_fd,
		    VIDEO_DECODER_GET_CAPS_EX,
		    &video_decoder_caps) == 0)
	    {
		*decoder_modes = caps_v0.decodingModes;
	    }
	    else
	    {
		XDEBUG_ASSERT_ZERO("Failed to get video decoder V0 caps");
		*decoder_modes = VIDEO_DECODER_SKIP_NONE;
	    }
	}
    }
    else
    {
	XDEBUG_WARN1_0("VIDEO_DECODER_GET_CAPS_EX_VERSIONS failed");
	*decoder_modes = VIDEO_DECODER_SKIP_NONE;	    
    }    
    return MPM_STATUS_OK;
}

/*===========================================================================*/
/**  @brief Set the video decoder mode that is to be used by the video decoder
  *  allocated to the Media Connection.
  *
  *  If the MPM is in the middle of reconfiguring the device (e.g. in the case
  *  of PMT change) the caller will be blocked until the reconfiguration has
  *  has completed, at which point the caller's request will be processed.
  *  If the MPM has removed the device as a result of reconfiguration, the caller
  *  will be returned an error code.
  *  If the MPM has been blocking the caller for longer than a (configurable) timeout
  *  period (e.g. in the case of loss of CA permissions) the caller will be
  *  returned an error code.
  *
  *  @param[in] h_media_connection Handle of the connection on which the video
  *             decoder rate buffer state should be fetched.
  *  @param[in] decoder_mode The decoder mode that is to be set for the
  *             video decoder allocated to the Media Connection.
  *
  *  @return #MPM_STATUS_OK on success.
  *  @return #MPM_STATUS_NO_DEVICE if the device has been removed, or if the
  *         device has not been allocated.
  *  @return #MPM_STATUS_INVALID_MC if access to the device is not allowed on
  *         this type of Media Connection.
  *  @return #MPM_STATUS_DEVICE_TIMEOUT if the call has been blocked for longer
  *         than the allowed timeout period (e.g. due to CA permission loss)
  *  @return #MPM_STATUS_NOT_OK otherwise.
  */
/*===========================================================================*/
SYSTEM_STATUS MPM_DEVICE_SetVideoDecoderMode(
    MCM_MEDIACONN_HANDLE h_media_connection, 
    uint32_t decoder_mode)
{
    XDEBUG_DEFINE_FUNC_INFO("MPM_DEVICE_SetVideoDecoderMode");
    int                device_id;
    int                retval;
    char               dev_path[NDS_MAX_DEV_LENGTH]; 
    int                video_decoder_fd;

    device_id =
	DEV_RESOLVER_STUB_ResolveDeviceID(
	    h_media_connection,
	    ConvertFromMPMDevType(MPM_DEVICE_DECODE_VIDEO_DECODER));

    sprintf(dev_path,
	    VIDEO_DECODER_DEV_FORMAT,
	    device_id);

    video_decoder_fd = CDI_PROXY_STUB_Open(dev_path, O_RDWR);
    if (video_decoder_fd < 0)
    {
	XDEBUG_ASSERT_ZERO("couldn't get video decoder fd");
	return MPM_STATUS_NOT_OK;
    }

    retval = CDI_PROXY_STUB_IoctlWait(
	video_decoder_fd, 
	VIDEO_DECODER_SET_DECODING_MODE, 
	(void*)decoder_mode);
    if (retval < 0)
    {
	XDEBUG_ASSERT_ZERO("couldn't set mode!!!!!!");
	return MPM_STATUS_NOT_OK;
    } 
    return MPM_STATUS_OK;
}

/*===========================================================================*/
/**  @brief Set the video decoder speed that is to be used by the video decoder
  *  allocated to the Media Connection.
  *
  *  If the MPM is in the middle of reconfiguring the device (e.g. in the case
  *  of PMT change) the caller will be blocked until the reconfiguration has
  *  has completed, at which point the caller's request will be processed.
  *  If the MPM has removed the device as a result of reconfiguration, the caller
  *  will be returned an error code.
  *  If the MPM has been blocking the caller for longer than a (configurable) timeout
  *  period (e.g. in the case of loss of CA permissions) the caller will be
  *  returned an error code.
  *
  *  @param[in] h_media_connection Handle of the connection on which the video
  *             decoder rate buffer state should be fetched.
  *  @param[in] display_speed The decoder speed that is to be set for the
  *             video decoder allocated to the Media Connection.
  *
  *  @return #MPM_STATUS_OK on success.
  *  @return #MPM_STATUS_NO_DEVICE if the device has been removed, or if the
  *         device has not been allocated.
  *  @return #MPM_STATUS_INVALID_MC if access to the device is not allowed on
  *         this type of Media Connection.
  *  @return #MPM_STATUS_DEVICE_TIMEOUT if the call has been blocked for longer
  *         than the allowed timeout period (e.g. due to CA permission loss)
  *  @return #MPM_STATUS_NOT_OK otherwise.
  */
/*===========================================================================*/
SYSTEM_STATUS MPM_DEVICE_SetVideoDecoderDisplaySpeed(
    MCM_MEDIACONN_HANDLE h_media_connection, 
    uint32_t display_speed)
{
    XDEBUG_DEFINE_FUNC_INFO("MPM_DEVICE_SetVideoDecoderDisplaySpeed");
    int                device_id;
    int                retval;
    char               dev_path[NDS_MAX_DEV_LENGTH]; 
    int                video_decoder_fd;

    device_id =
	DEV_RESOLVER_STUB_ResolveDeviceID(
	    h_media_connection,
	    ConvertFromMPMDevType(MPM_DEVICE_DECODE_VIDEO_DECODER));

    sprintf(dev_path,
	    VIDEO_DECODER_DEV_FORMAT,
	    device_id);

    video_decoder_fd = CDI_PROXY_STUB_Open(dev_path, O_RDWR);
    if (video_decoder_fd < 0)
    {
	XDEBUG_ASSERT_ZERO("couldn't get video decoder fd");
	return MPM_STATUS_NOT_OK;
    }

    retval = CDI_PROXY_STUB_IoctlWait(
	video_decoder_fd, 
	VIDEO_DECODER_SET_DISPLAY_SPEED, 
	(void*)display_speed);
    if (retval < 0)
    {
	XDEBUG_ASSERT_ZERO("couldn't set speed!!!!!!");
	return MPM_STATUS_NOT_OK;
    } 
    return MPM_STATUS_OK;
}

/*===========================================================================*/
/**  @brief Step the video decoder to the next frame of the specified type.
  *
  *  The MPM will register the supplied device event handler to the
  *  VIDEO_DECODER_FRAME_DECODED event, and will call back the handler once the
  *  event has been received. The handler will be called back using the generated
  *  MPM_DEVICE_MONITOR_MPM_HANDLE and the supplied MPM_DEVICE_MONITOR_USER_HANDLE
  *  as parameters.
  *  A new MPM_DEVICE_MONITOR_MPM_HANDLE value will be generated for each call to
  *  MPM_DEVICE_VideoDecoderStep. In this way the client will be able to determine
  *  when the step event has succeeded.
  *
  *  If the MPM is in the middle of reconfiguring the device (e.g. in the case
  *  of PMT change) the caller will be blocked until the reconfiguration has
  *  has completed, at which point the caller's request will be processed.
  *  If the MPM has removed the device as a result of reconfiguration, the caller
  *  will be returned an error code.
  *  If the MPM has been blocking the caller for longer than a (configurable) timeout
  *  period (e.g. in the case of loss of CA permissions) the caller will be
  *  returned an error code.
  *
  *  @param[in] h_media_connection Handle of the connection on which the video
  *             decoder rate buffer state should be fetched.
  *  @param[in] step_info Structure containing information necessary to register
  *             event callback for step completion. The @p events member of the
  *             structure should be set to either VIDEO_DECODER_NEXT_FRAME or
  *             VIDEO_DECODER_NEXT_I_FRAME depending on the type of step that is
  *             required.
  *  @parar[in/out] monitor_handle Handle to identify the "Step" call that generated
  *             a callback.
  *
  *  @return #MPM_STATUS_OK if successful.
  *  @return #MPM_STATUS_NO_DEVICE if the device has been removed, or if the
  *         device has not been allocated.
  *  @return #MPM_STATUS_INVALID_MC if access to the device is not allowed on
  *         this type of Media Connection.
  *  @return #MPM_STATUS_DEVICE_TIMEOUT if the call has been blocked for longer
  *         than the allowed timeout period (e.g. due to CA permission loss)
  *  @return #MPM_STATUS_NOT_OK otherwise.
  */
/*===========================================================================*/
SYSTEM_STATUS MPM_DEVICE_VideoDecoderStep(
    MCM_MEDIACONN_HANDLE h_media_connection,
    MPM_DEVICE_MONITOR_INFO step_info,
    MPM_DEVICE_MONITOR_MPM_HANDLE * monitor_handle)
{
    int                device_id;
    int                retval;
    char               dev_path[NDS_MAX_DEV_LENGTH]; 
    int                video_decoder_fd;

    XDEBUG_DEFINE_FUNC_INFO("MPM_DEVICE_VideoDecoderStep");
    device_step_info = step_info;
    device_id =
	DEV_RESOLVER_STUB_ResolveDeviceID(
	    h_media_connection,
	    ConvertFromMPMDevType(MPM_DEVICE_DECODE_VIDEO_DECODER));

    sprintf(dev_path,
	    VIDEO_DECODER_DEV_FORMAT,
	    device_id);

    video_decoder_fd = CDI_PROXY_STUB_Open(dev_path, O_RDWR);
    if (video_decoder_fd < 0)
    {
	XDEBUG_ASSERT_ZERO("couldn't get video decoder fd");
	return MPM_STATUS_NOT_OK;
    }

    retval = CDI_PROXY_STUB_IoctlWait(
	video_decoder_fd, 
	VIDEO_DECODER_STEP_EX, 
	(void*)VIDEO_DECODER_NEXT_I_FRAME);
    if (retval < 0)
    {
	XDEBUG_ASSERT_ZERO("couldn't STEP!!!!!!!!!!!!");
	return MPM_STATUS_NOT_OK;
    } 

    /*
     *  The lines below simulates a case in which the callback
     *  returs synchronously.
     */
#if 0 
    usleep(105000); 
    device_step_info.handler(monitor_handle,
			     device_step_info.h_user,
			     VIDEO_DECODER_EVENT_FRAME_DECODED);
#endif
    return MPM_STATUS_OK;
}


/*===========================================================================*/
/**  @brief Abort a previous step of the video decoder.
  *
  *  If a call had been made to #MPM_DEVICE_VideoDecoderStep:
  *     - The MPM will unsubscribe to the VIDEO_DECODER_FRAME_DECODED
  *     event on media connection @p h_media_connection.
  *     - The MPM will stop the video decoder.
  *     - The MPM will call back the registered event handler with the event
  *     #MPM_DEVICE_EVENT_VIDEO_STEP_ABORT.
  *     .
  *  If a call had not been made to #MPM_DEVICE_VideoDecoderStep an error will be
  *  generated.
  *
  *  If the MPM is in the middle of reconfiguring the device (e.g. in the case
  *  of PMT change) the caller will be blocked until the reconfiguration has
  *  has completed, at which point the caller's request will be processed.
  *  If the MPM has removed the device as a result of reconfiguration, the caller
  *  will be returned an error code.
  *  If the MPM has been blocking the caller for longer than a (configurable) timeout
  *  period (e.g. in the case of loss of CA permissions) the caller will be
  *  returned an error code.
  *
  *  @param[in] h_media_connection Handle of the connection on which the video
  *             decoder rate buffer state should be fetched.
  *  @parar[in] monitor_handle Handle to identify the "Step" call that generated
  *             a callback.
  *
  *  @return #MPM_STATUS_OK if successful.
  *  @return #MPM_STATUS_NO_DEVICE if the device has been removed, or if the
  *         device has not been allocated.
  *  @return #MPM_STATUS_INVALID_MC if access to the device is not allowed on
  *         this type of Media Connection.
  *  @return #MPM_STATUS_DEVICE_TIMEOUT if the call has been blocked for longer
  *         than the allowed timeout period (e.g. due to CA permission loss)
  *  @return #MPM_STATUS_NOT_OK otherwise.
  */
/*===========================================================================*/
SYSTEM_STATUS MPM_DEVICE_VideoDecoderAbortStep(
    MCM_MEDIACONN_HANDLE h_media_connection,
    MPM_DEVICE_MONITOR_MPM_HANDLE monitor_handle)
{
    int                device_id;
    int                retval;
    char               dev_path[NDS_MAX_DEV_LENGTH]; 
    int                video_decoder_fd;

    XDEBUG_DEFINE_FUNC_INFO("MPM_DEVICE_VideoDecoderAbortStep");
    device_id =
	DEV_RESOLVER_STUB_ResolveDeviceID(
	    h_media_connection,
	    ConvertFromMPMDevType(MPM_DEVICE_DECODE_VIDEO_DECODER));

    sprintf(dev_path,
	    VIDEO_DECODER_DEV_FORMAT,
	    device_id);

    video_decoder_fd = CDI_PROXY_STUB_Open(dev_path, O_RDWR);
    if (video_decoder_fd < 0)
    {
	XDEBUG_ASSERT_ZERO("couldn't get video decoder fd");
	return MPM_STATUS_NOT_OK;
    }

    retval = CDI_PROXY_STUB_IoctlWait(
	video_decoder_fd, 
	VIDEO_DECODER_STOP, 
	0);
    if (retval < 0)
    {
	XDEBUG_WARN1_0("couldn't stop video dec");
    } 	    
    
    device_step_info.handler(monitor_handle,
			 device_step_info.h_user,
			 MPM_DEVICE_EVENT_VIDEO_STEP_ABORT);
    return MPM_STATUS_OK;
}


/*===========================================================================*/
/**  @brief Tell the video decoder that the next data to be injected contains
  *  a discontinuity from the data currently in the rate buffer.
  *
  *  If the MPM is in the middle of reconfiguring the device (e.g. in the case
  *  of PMT change) the caller will be blocked until the reconfiguration has
  *  has completed, at which point the caller's request will be processed.
  *  If the MPM has removed the device as a result of reconfiguration, the caller
  *  will be returned an error code.
  *  If the MPM has been blocking the caller for longer than a (configurable) timeout
  *  period (e.g. in the case of loss of CA permissions) the caller will be
  *  returned an error code.
  *
  *  @param[in] h_media_connection Handle of the connection on which the video
  *             decoder rate buffer state should be fetched.
  *
  *  @return #MPM_STATUS_OK on success.
  *  @return #MPM_STATUS_NO_DEVICE if the device has been removed, or if the
  *         device has not been allocated.
  *  @return #MPM_STATUS_INVALID_MC if access to the device is not allowed on
  *         this type of Media Connection.
  *  @return #MPM_STATUS_DEVICE_TIMEOUT if the call has been blocked for longer
  *         than the allowed timeout period (e.g. due to CA permission loss)
  *  @return #MPM_STATUS_NOT_OK otherwise.
  */
/*===========================================================================*/
SYSTEM_STATUS MPM_DEVICE_VideoDecoderInjectionDiscontinuity(
    MCM_MEDIACONN_HANDLE h_media_connection)
{
    int                device_id;
    int                retval;
    char               dev_path[NDS_MAX_DEV_LENGTH]; 
    int                video_decoder_fd;
    XDEBUG_DEFINE_FUNC_INFO("MPM_DEVICE_VideoDecoderInjectionDiscontinuity");
    
    device_id =
	DEV_RESOLVER_STUB_ResolveDeviceID(
	    h_media_connection,
	    ConvertFromMPMDevType(MPM_DEVICE_DECODE_VIDEO_DECODER));
    
    sprintf(dev_path,
	    VIDEO_DECODER_DEV_FORMAT,
	    device_id);
    
    video_decoder_fd = CDI_PROXY_STUB_Open(dev_path, O_RDWR);
    if (video_decoder_fd < 0)
    {
	XDEBUG_ASSERT_ZERO("couldn't get video decoder fd");
	return MPM_STATUS_NOT_OK;
    }
    
    retval = CDI_PROXY_STUB_IoctlWait(
	video_decoder_fd, VIDEO_DECODER_INJECTION_DISCONTINUITY, 
	0);
    if (retval < 0)
    {
	XDEBUG_ASSERT_ZERO("couldn't inject discont");
	return MPM_STATUS_NOT_OK;
    } 
    return MPM_STATUS_OK;

}

/*===========================================================================*/
/**  @brief Flush the audio decoder rate buffer on the Media Connection.
  *
  *  If the MPM is in the middle of reconfiguring the device (e.g. in the case
  *  of PMT change) the caller will be blocked until the reconfiguration has
  *  has completed, at which point the caller's request will be processed.
  *  If the MPM has removed the device as a result of reconfiguration, the caller
  *  will be returned an error code.
  *  If the MPM has been blocking the caller for longer than a (configurable) timeout
  *  period (e.g. in the case of loss of CA permissions) the caller will be
  *  returned an error code.
  *
  *  @param[in] h_media_connection Handle of the connection on which the audio
  *             decoder rate buffer should be flushed.
  *
  *  @return #MPM_STATUS_OK on success.
  *  @return #MPM_STATUS_NO_DEVICE if the device has been removed, or if the
  *         device has not been allocated.
  *  @return #MPM_STATUS_INVALID_MC if access to the device is not allowed on
  *         this type of Media Connection.
  *  @return #MPM_STATUS_DEVICE_TIMEOUT if the call has been blocked for longer
  *         than the allowed timeout period (e.g. due to CA permission loss)
  *  @return #MPM_STATUS_NOT_OK otherwise.
  */
/*===========================================================================*/
SYSTEM_STATUS MPM_DEVICE_FlushAudioDecoderRateBuffer(
    MCM_MEDIACONN_HANDLE h_media_connection)
{
    int                device_id;
    int                retval;
    char               dev_path[NDS_MAX_DEV_LENGTH]; 
    int                audio_decoder_fd;
    XDEBUG_DEFINE_FUNC_INFO("MPM_DEVICE_FlushAudioDecoderRateBuffer");

    device_id =
	DEV_RESOLVER_STUB_ResolveDeviceID(
	    h_media_connection,
	    ConvertFromMPMDevType(MPM_DEVICE_DECODE_AUDIO_DECODER));

    sprintf(dev_path,
	    AUDIO_DECODER_DEV_FORMAT,
	    device_id);

    audio_decoder_fd = CDI_PROXY_STUB_Open(dev_path, O_RDWR);
    if (audio_decoder_fd < 0)
    {
	XDEBUG_ASSERT_ZERO("couldn't get audio decoder fd");
	return MPM_STATUS_NOT_OK;
    }

    retval = CDI_PROXY_STUB_IoctlWait(audio_decoder_fd, AUDIO_DECODER_FLUSH_RATE_BUFFER, 0);
    if (retval < 0)
    {
	XDEBUG_ASSERT_ZERO("couldn't flush audio dec rate bufs");
	return MPM_STATUS_NOT_OK;
    } 
    return MPM_STATUS_OK;
}

/*===========================================================================*/
/**  @brief Get the audio decoder rate buffer state on the Media Connection.
  *
  *  If the MPM is in the middle of reconfiguring the device (e.g. in the case
  *  of PMT change) the caller will be blocked until the reconfiguration has
  *  has completed, at which point the caller's request will be processed.
  *  If the MPM has removed the device as a result of reconfiguration, the caller
  *  will be returned an error code.
  *  If the MPM has been blocking the caller for longer than a (configurable) timeout
  *  period (e.g. in the case of loss of CA permissions) the caller will be
  *  returned an error code.
  *
  *  @param[in] h_media_connection Handle of the connection on which the audio
  *             decoder rate buffer state should be fetched.
  *  @param[out] buffer_state The current buffer state of the device.
  *
  *  @return #MPM_STATUS_OK on success.
  *  @return #MPM_STATUS_NO_DEVICE if the device has been removed, or if the
  *         device has not been allocated.
  *  @return #MPM_STATUS_INVALID_MC if access to the device is not allowed on
  *         this type of Media Connection.
  *  @return #MPM_STATUS_DEVICE_TIMEOUT if the call has been blocked for longer
  *         than the allowed timeout period (e.g. due to CA permission loss)
  *  @return #MPM_STATUS_NOT_OK otherwise.
  */
/*===========================================================================*/
SYSTEM_STATUS MPM_DEVICE_GetAudioDecoderRateBuffer(
    MCM_MEDIACONN_HANDLE h_media_connection, 
    AudioDecoderRateBufferState * buffer_state)
{
    int                device_id;
    int                retval;
    char               dev_path[NDS_MAX_DEV_LENGTH]; 
    int                audio_decoder_fd;

    XDEBUG_DEFINE_FUNC_INFO("MPM_DEVICE_GetAudioDecoderRateBuffer");
    device_id =
	DEV_RESOLVER_STUB_ResolveDeviceID(
	    h_media_connection,
	    ConvertFromMPMDevType(MPM_DEVICE_DECODE_AUDIO_DECODER));

    sprintf(dev_path,
	    AUDIO_DECODER_DEV_FORMAT,
	    device_id);

    audio_decoder_fd = CDI_PROXY_STUB_Open(dev_path, O_RDWR);
    if (audio_decoder_fd < 0)
    {
	XDEBUG_ASSERT_ZERO("couldn't get audio decoder fd");
	return MPM_STATUS_NOT_OK;
    }

    retval = CDI_PROXY_STUB_IoctlWait(
	audio_decoder_fd, 
	AUDIO_DECODER_GET_RATE_BUFFER_STATE,
	buffer_state);
    if (retval < 0)
    {
	XDEBUG_ASSERT_ZERO("couldn't get audio dec rate buf");
	return MPM_STATUS_NOT_OK;
    } 
    return MPM_STATUS_OK;

}




/*===========================================================================*/
/*    Private
 */
/*===========================================================================*/

PRVFUNC STUB_DEVICE_TYPE ConvertFromMDMDevType(MDM_DEVICE_TYPE mdm_dev_type)
{
    switch (mdm_dev_type)
    {
	case MDM_DEVICE_DEMUX_CHUNK_INPUT:
	    return E_STUB_DEV_TYPE_CHUNK_INPUT;

	case MDM_DEVICE_DEMUX_OUTPUT:
	    return E_STUB_DEV_TYPE_DEMUX_OUTPUT;

	case MDM_DEVICE_DEMUX_CONTROL:
	    return E_STUB_DEV_TYPE_DEMUX_CONTROL;

	case MDM_DEVICE_DEMUX_REMUX:
	    return E_STUB_DEV_TYPE_REMUX;

	case MDM_DEVICE_DEMUX_RASP:
	case MDM_DEVICE_DEMUX_RASP_GROUP:
	    return E_STUB_DEV_TYPE_RASP;

	case MDM_DEVICE_DEMUX_INPUT: /* not supported anymore */
	    return E_STUB_DEV_TYPE_INVALID;

	default:
	    return E_STUB_DEV_TYPE_INVALID;
	    break;
    }

    return E_STUB_DEV_TYPE_INVALID;
}

PRVFUNC STUB_DEVICE_TYPE ConvertFromMPMDevType(MPM_DEVICE_TYPE mpm_dev_type)
{
    switch (mpm_dev_type)
    {
	case MPM_DEVICE_DECODE_VIDEO_DECODER:
	    return E_STUB_DEV_TYPE_VIDEO_DECODER;

	case MPM_DEVICE_DECODE_AUDIO_DECODER:
	    return E_STUB_DEV_TYPE_AUDIO_DECODER;

	default:
	    return E_STUB_DEV_TYPE_INVALID;
	    break;
    }

    return E_STUB_DEV_TYPE_INVALID;
}

