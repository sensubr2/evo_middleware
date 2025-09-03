/*****************************************************************************
*  Copyright (c) 2004  : NDS Limited
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name             :
*  Task/Module Name         :
*  File Name                : cdi_proxy.h
*  Author                   :
*  Originated               :
*
*  Description              : Header file for CDI_proxy interface.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:   ravis  $$Date:   Nov 10 2006 13:20:12  $
*
******************************************************************************/
/* ULive00677406 => CDI Proxy support for notifying a client when other client  performs an interested ioctl operation v1.28 */
/*CQ=>ULive00874945 - Compilation warnings Removal in cdi_proxy component - v1.29 */
/*CQ=>ULive01149800 - Support for auto activating the events for specific devices v1.32 */
/*CQ=>ULive01506569-Transcoding support in CDI Proxy CI_006*/

#ifndef I_CDI_PROXY_H
#define I_CDI_PROXY_H
#include <common.h>

/* This the call back function prototype which should be registered with the CDI-Proxy
	to get event notification from the device. */
typedef void(*fp_DEVICE_EVENT_HANDLER)(int h_device, void *p_user_data,int events);

/******************************************************************************
	Different state of the device
******************************************************************************/

#define DEVICE_CLOSED				0x00000000
#define DEVICE_OPEN					0x00000001
#define DEVICE_CONFIGURED			0x00000002
#define DEVICE_CONFIG_ERROR		0x00000004
#define DEVICE_MMAPED				0x00000008
#define DEVICE_UNMAPED				0x00000010
#define DEVICE_SOURCE_ATTACHED	0x00000020
#define DEVICE_SINK_ATTACHED		0x00000040
#define DEVICE_RUNNING				0x00000080
#define DEVICE_STOPPED				0x00000100
#define DEVICE_EVENT_SUBSCRIBED	0x00000200
#define DEVICE_DECODING			0x00000400
#define DEVICE_ENCODING			0x00000400 /*New device state added for encoder*/
#define DEVICE_MUXING			   0x00000400 /*New device state added for muxer*/

#define DEVICE_STOPPED_TONE		0x00000800
#define DEVICE_DECODING_TONE		0x00001000
#define DEVICE_STEP_DECODING		0x00001000
#ifdef FEATURE_USB_CAM
#define DEVICE_EMPTY       0x00000040
#define DEVICE_PUSHING      0x00000080
#endif

/* Return values from CDI-Proxy. */
#define CDIP_OK						0
#define CDIP_NOT_OK					-1
#define CDIP_ERR_DEVICE_IN_USE 	-2

/* Used for notifying the client that handler removed successfully. */
#define EVENT_HANDLER_REMOVED	0x0FFFFFFF


/* These are the diffrenet type of the device that will be supported by cdiProxy. */
typedef enum device_type
{
    DEVICE_FRONT_END_SAT,
    DEVICE_FRONT_END_DSS_SAT,
    DEVICE_FRONT_END_CABLE,
    DEVICE_AUDIO_DECODER,
    DEVICE_VIDEO_DECODER,
    DEVICE_CLOCK_SYNC,
    DEVICE_DEMUX_REMUX,
    DEVICE_LNB,
    DEVICE_FRONT_END_IP,
    DEVICE_VIDEO_ENCODER,
    DEVICE_AUDIO_ENCODER,
    DEVICE_MUXER,
    DEVICE_TRANSCODE_OUTPUT_BUFFER,
    DEVICE_CMD_BUFFER,
    DEVICE_SUBTITLE_FIFO,
#ifdef FEATURE_USB_CAM
    DEVICE_DVBCI_CONTROLLER,
#endif
    DEVICE_UNKNOWN
}DEVICE_TYPE;

/*******************************************************************************
 *
 *  Function Name : CDIP_Init
 *  Description   : This function will intialise all data structure of CDI-Proxy.
 *  Parameters    :  None.
 *  Changes       : none
 *  Returns       : int handle
 *
 ******************************************************************************/
void CDIP_Init(void);

/*******************************************************************************
 *
 *  Function Name : iCDIP_open
 *  Description   : Opens the device and returns an  integer greater than zero
 *                  on success. On failure to open the device zero will be
 *                  returned. Upon success the client can assume the device
 *                  is opened.
 *  Parameters    : pathname : Path to the CDI Device
 *                : flags    : Flags passed onto the open call
 *  Changes       : none
 *  Returns       : int handle
 *
 ******************************************************************************/
int iCDIP_open (const char *pathname, int flags);


/*******************************************************************************
 *
 *  Function Name : iCDIP_close
 *  Description   : Closes a previously opened device and returns zero on
 *                  success otherwise -1 is returned.
 *  Parameters    : h_device : handle to CDI device returned by iCDIP_Open()
 *  Changes       : none
 *  Returns       : 0 on success, -1 otherwise
 *
 ******************************************************************************/
int iCDIP_close (int h_device);


/*******************************************************************************
 *
 *  Function Name : iCDIP_ioctl_immediate
 *  Description   : Executes the CDI ioctl command on the device specified.
 *                  This call will instruct the CDI proxy to try and immediately
 *                  attempt to execute the ioctl call.
 *                  i.e. this call may fail if there is currently other
 *                  thread/process accessing the same device.
 *  Parameters    : h_device : handle to CDI device returned by iCDIP_Open()
 *                  request  : selects the control function to be performed
 *                  data     : additional information - on pro rata basis
 *  Changes       : none
 *  Returns       : 0 on success, -1 otherwise
 *
 ******************************************************************************/
int iCDIP_ioctl_immediate (int h_device, int request, void *data);


/*******************************************************************************
 *
 *  Function Name : iCDIP_ioctl_wait
 *  Description   : Executes the CDI ioctl command on the device specified in
 *                  h_device. This call will instruct the CDI proxy to queue
 *                  the ioctl call with requests from other CDI proxy clients.
 *  Parameters    : h_device : handle to CDI device returned by iCDIP_Open()
 *                  request  : selects the control function to be performed
 *                  data     : additional information - on pro rata basis
 *  Changes       : none
 *  Returns       : 0 on success, -1 otherwise
 *
 ******************************************************************************/
int iCDIP_ioctl_wait (int h_device, int request, void *data);


/*******************************************************************************
 *
 *  Function Name : iCDIP_GetFD
 *  Description   : This function will update the function parameter with the
 *  		    file descriptor information. if the device is supported
 *  		    CDI proxy. If device is not supported by CDI-Proxy then
 *  		    this function returns with the error response.
 *  Parameters    : h_device  : handle to CDI device returned by iCDIP_Open()
 *                  device_fd : out parameter which will be updated with the
 *                  file descriptor if device is supported.
 *  Changes       : none
 *  Returns       : 0 on success, -1 otherwise
 *
 ******************************************************************************/
int iCDIP_GetFD (int  h_device, int *device_fd);


/*******************************************************************************
 *
 *  Function Name : iCDIP_SetDeviceState
 *  Description   : This function will update the current state of the device to the given value
 *  		    this should be called by the function which changes the device state by
 *  		    performing any operation on the device.
 *  Parameters    : h_device  : handle to CDI device returned by iCDIP_Open()
 *                  state : Device State
 *  Changes       : none
 *  Returns       : 0 on success, -1 otherwise
 *
 ******************************************************************************/
int iCDIP_SetDeviceState(int h_device,int state);


/*******************************************************************************
 *
 *  Function Name : iCDIP_SetDeviceState
 *  Description   : This function will return the current device state.
 *  Parameters    : h_device  : handle to CDI device returned by iCDIP_Open()
 *  Changes       : none
 *  Returns       : 0 on success, -1 otherwise
 *
 ******************************************************************************/
int iCDIP_GetDeviceState(int h_device);


/*******************************************************************************
 *
 *  Function Name : iCDIP_AddDeviceMonitor
 *  Description   : Add a CDI device to be monitored. It allows clients to
 *                  use the CDI proxy to poll for Posix devices in
 *                  conjunction with other clients.
 *  Parameters    : h_device : file descriptor and
 *                  events   : event mask of device to be monitored
 *                  priority : not used - reserved for future use - set to zero
 *                  handler  : handler called when specified Posix poll()
 *                             detects event signalled in 'pollfd'
 *  Changes       : none
 *  Returns       : 0 on success, error code otherwise
 *
 ******************************************************************************/
int iCDIP_AddDeviceMonitor (int h_device,int events,void *p_user_data,
                            const uint32_t priority,fp_DEVICE_EVENT_HANDLER handler);

/*******************************************************************************
 *
 *  Function Name : iCDIP_AddDeviceMonitorEx
 *  Description   : Add a CDI device to be monitored. It allows clients to
 *                  use the CDI proxy to poll for Posix devices in
 *                  conjunction with other clients.
 *  Parameters    : device   : file descriptor and event mask of
 *                             device to be monitored
 *                  priority : not used - reserved for future use - set to zero
 *                  auto_activate_events - Activate the events automatically
 *                  handler  : handler called when specified Posix poll()
 *                             detects event signalled in 'pollfd'
 *  Changes       : none
 *  Returns       : 0 on success, error code otherwise
 ******************************************************************************/
int iCDIP_AddDeviceMonitorEx (int h_device,
                            int events,void *p_user_data,
                            const uint32_t priority,
                            int auto_activate_events,
                            fp_DEVICE_EVENT_HANDLER handler);


/*******************************************************************************
 *
 *  Function Name : iCDIP_RemoveDeviceMonitor
 *  Description   : Removes a CDI device currently being  monitored. It allows
 *                  clients to use the CDI proxy to stop polling for Posix
 *                  devices in conjunction with other clients
 *  Parameters    : h_device : handle to CDI device returned by iCDIP_Open()
 *  Changes       : none
 *  Returns       : 0 on success, error code otherwise
 *
 ******************************************************************************/
int iCDIP_RemoveDeviceMonitor (int  h_device);

/*******************************************************************************
 *
 *  Function Name : CDIP_ActivateMonitor
 *  Description   : Handles any events for a CDIP device. if there is an event it will be
 *				notified by calling the registered function.
 *  Parameters    : h_device
 *  Changes       : If there is any event it will call the handler registered with the event information,
 *				otheerwise set the global to call handler ASAP when event occurs.
 *  Returns       : CDIP_OK on success, CDIP_NOT_OK otherwise
 *
 ******************************************************************************/
int iCDIP_ActivateMonitor(int h_device);

/*******************************************************************************
 *
 *  Function Name : CDIP_DeActivateMonitor
 *  Description   : This will allow client to unregister for events which was registered through
 *				iCDIP_ActivateMonitor., it is ensured that the registered function will not be called
 * 				any more, after this call.
 *  Parameters    : h_device
 *  Changes       : This will disable calling of the handler registered when there is event information,
 *  Returns       : CDIP_OK on success, CDIP_NOT_OK otherwise
 *
 ******************************************************************************/
int iCDIP_DeActivateMonitor(int h_device);

/*******************************************************************************
 *
 *  Function Name : iCDIP_CleanEvents
 *  Description   : This will call the get events ioctl and checks whether is there any event if it present
 *                  then if any client  has requested for event it will be notified, apart from the current calling
 * 			client.
 *  Parameters    : h_device : handle to CDI device returned by iCDIP_Open()
 *			    : int *events : This will be updated with the event information.
 *  Changes       : This will read events from the device, and notify clients accordingly.
 *  Returns       : 0 on success, -1 otherwise
 ******************************************************************************/
int iCDIP_CleanEvents(int h_device,int *events);

/*******************************************************************************
 *
 *  Function Name : iCDIP_UnSubscribeEvent
 *  Description   : This function will allow client to un-subscribe for events from the device.it will clear
 *                  		the evnt information in the CDI-Proxy data structur also.
 *
 *  Parameters    : h_device : handle to CDI device returned by iCDIP_Open()
 *  Changes       : This will un-subscribe events with the device.
 *  Returns       : 0 on success, -1 otherwise
 ******************************************************************************/
int iCDIP_SubscribeEvent(int h_device,int events);

/*******************************************************************************
 *
 *  Function Name : iCDIP_AddClientIoctCb
 *  Description   : This function allows a client to register a notification function for a specific ioctl
 *                  The registered notification will be invoked whenever other clients invoke the same ioctl.
 *
 *  Parameters    : h_device : handle to CDI device returned by iCDIP_Open()
 *                  requestIoctl :  ioctl that has to be registered
 *                  IoctCb  : Callback for the requested ioctl
 *  Changes       : This will subscribe events with the device.
 *  Returns       : 0 on success, -1 otherwise
 ******************************************************************************/
int iCDIP_AddClientIoctCb(int h_device, int requestIoctl, void * IoctCb );

/*******************************************************************************
 *
 *  Function Name : iCDIP_RemoveClientIoctCb
 *  Description   : This function allows a client to de-register the notification function earlier registered
 *  Parameters    : h_device : handle to CDI device returned by iCDIP_Open()
 *                  requestIoctl :  ioctl  that is to be unsubscribed
 *  Changes       : This will un-subscribe events with the device.
 *  Returns       : 0 on success, -1 otherwise
 ******************************************************************************/
int iCDIP_RemoveClientIoctCb (int h_device, int requestIoctl );



/*******************************************************************************
 *
 *  Function Name : iCDIP_ResetEvent
 *  Description   : Resets the specific event for a CDIP device.
 *  Parameters    : h_device
                            event_to_reset  : Events that needs to be cleared
 *  Changes       : none
 *  Returns       : CDIP_OK on success, CDIP_NOT_OK otherwise
 *
 ******************************************************************************/
int iCDIP_ResetEvent(int h_device, int event_to_reset);


/*******************************************************************************
 *
 *  Function Name : iCDIP_ManageDeviceInstance
 *  Description   : It is used to allocate or free a device instance for a particular device. Currently it is supported only for Contiguous memory device.
 *  Parameters    : DEVICE_TYPE devtype
                            char* devname => Should be passed by user always, should not be null, Length of string should be NDS_MAX_DEV_LENGTH
                            bool bCreate
 *  Changes       : none
 *  Returns       : CDIP_OK on success, CDIP_NOT_OK otherwise
 *
 ******************************************************************************/
int iCDIP_ManageDeviceInstance( DEVICE_TYPE devtype, char* devname,unsigned char bCreate );

/*******************************************************************************
 *
 *  Function Name : iCDIP_GetPipeSize
 *  Description   : It is used to get the Pipe's total capacity.
 *  Parameters    : h_device : handle to CDI device returned by iCDIP_Open()
 *  Returns       : Total capacity of the pipe.
 *
 ******************************************************************************/
int iCDIP_GetPipeSize(int  h_device);

/*******************************************************************************
 *
 *  Function Name : iCDIP_GetPipeCurrentLevel
 *  Description   : It is used to get the current used size of the Pipe.
 *  Parameters    : h_device : handle to CDI device returned by iCDIP_Open()
 *  Changes       : none
 *  Returns       : Current used size of the pipe.
 *
 ******************************************************************************/
int iCDIP_GetPipeCurrentLevel(int  h_device);

/*******************************************************************************
 *
 *  Function Name : iCDIP_GetFDFromDevName
 *  Description   : It is used to get the proxy fd from device name.
 *  Parameters    : device_name(in) : device name to get the fd
                  : p_dev_fd(out) : proxy fd of device name.
 *  Changes       : none
 *  Returns       : CDIP_OK on success, CDIP_NOT_OK otherwise
 *
 ******************************************************************************/
int iCDIP_GetFDFromDevName (char *device_name, int *p_dev_fd);

#endif  /* I_CDI_PROXY_H */

