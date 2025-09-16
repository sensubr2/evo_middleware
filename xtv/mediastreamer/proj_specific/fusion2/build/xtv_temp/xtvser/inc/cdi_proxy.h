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
*  Project Name             : CMP-P
*  Task/Module Name         : SMP
*  File Name                : iSMP_CDIP.h
*  Author                   : Nigel Rudgley
*  Originated               :
*
*  Description              : Header file for iSMP_CDIP interface.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision: 1.1 $$Author: rudgleyn $$Date: 2005/06/09 10:09:34 $
*
******************************************************************************/
#ifndef I_CDI_PROXY_H
#define I_CDI_PROXY_H




/* semaphore initialisation value */
#define CDIP_SEM_INIT                1



typedef void(*fp_DEVICE_EVENT_HANDLER)(int h_device, int events);

#define CDIP_ERR_DEVICE_IN_USE (-2)


/*******************************************************************************
 *
 *  Hooks for device_monitor.c
 *
 ******************************************************************************/
void CDIP_HandleEvent(int fd);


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
int iCDIP_AddDeviceMonitor (int h_device, int events, const uint32_t priority,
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

#endif  /* I_SMP_CDIP_H */

