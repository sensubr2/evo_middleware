/*****************************************************************************
 *  Copyright (c) 2008  : NDS Ltd
 *
 *  P R O P R I E T A R Y    &    C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  MOR
 *  Task/Module Name    :  HDI to CDI Conversion Layer
 *  File Name           :  shim_switch.c
 *  Author               :  
 *  Originated          :  16/10/2008
 *
 *  Description         :  Implementation of Switch device 
 *
 ******************************************************************************
 *  Modification History  (Ref. CVS for Modification History)
 *  ---------------------------------------------------------------------------
 *  $Revision:   1.0  $$Author:                             $$Date:                                    $
 *  $Revision:   1.1  $$Author:   Sridhar Gaddam  $$Date:   Oct 16 2008 19:09:29  $
 *******************************************************************************/
/*CQ=>ULive00621527--SHIM 2.0:: Feature diversity changes to be implemented in main stream*/
/*CQ=>ULive00761304:compilation error when user IO switch support is enabled for the project-v1.46*/
/*CQ=>ULive00863867 -Compatibility of SHIM code for both Little and big endian - v1.76 */
/*CQ=>ULive00870451-Enhance the SHIM2 debugs for more loglevels and support for induvidually enabling more log levels v1.81 */
/*CQ=>ULive01502019-Implement the Passive Standby Suspend feature CI_509*/

 #include "shim_usrio_priv.h"

/******************************************************************************
 *  Variable declaration
 *******************************************************************************/
#ifdef SHIM_CONFIG_USR_IO_SWITCH_SUPPORT
enum
{
	SWITCH_POSITION_0 =0,
	SWITCH_POSITION_1,
	SWITCH_POSITION_2,
	SWITCH_POSITION_3,
	SWITCH_POSITION_4,
	SWITCH_POSITION_5
};
#ifdef SHIM_PASSIVE_STANDBY_SUSPEND_SUPPORT
#define MAX_SWITCH_DEVICES ( 1 + 1 /*For FiFo*/ )
#else
#define MAX_SWITCH_DEVICES 1
#endif /*SHIM_PASSIVE_STANDBY_SUSPEND_SUPPORT*/

SHIM_USERIO_SWITCH_DEVICE gSwitch;
static int f_SwitchFifoReadFd = -1; /* hdmi_fifo read fd */
static int f_SwitchFifoWriteFd = -1;  /* hdmi_fifo write fd */
#ifdef SHIM_CONFIG_POWER_HELPER_SUPPORT
	extern OS_EVENT *power_sem;
#endif /*SHIM_CONFIG_POWER_HELPER_SUPPORT*/
#ifdef SHIM_PASSIVE_STANDBY_SUSPEND_SUPPORT
static int	OpenFifo( char *filename,int *read_fd, int *write_fd);
static HDI_STATUS SHIM_SWITCH_ReadFifo ( char acSwitch_Fifo_buf[ ] );
HDI_STATUS SHIM_SWITCH_WriteFifo (char acSwitch_Fifo_buf[]);
HDI_STATUS CloseSwitchDevice(void);
#endif /*SHIM_PASSIVE_STANDBY_SUSPEND_SUPPORT*/

/******************************************************************************
 *  Function Prototypes
 *******************************************************************************/
HDI_STATUS OpenSwitchDevice();
void  SHIMSwitchMonitorTask(void *pdata);

/******************************************************************************
 * Function:      OpenSwitchDevice()
 * Inputs:         None
 * Ouputs:        switchFD
 * Returns:       HDI status code
 * Description:  Open the switch device and store its fd in switchFD.
 ******************************************************************************/
HDI_STATUS OpenSwitchDevice()
{
	HDI_STATUS status = OK;

	USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_FUNCTION_ENTRY," ");

	/* Open the switch device. Currently there is only one switch device */
	gSwitch.fd = USERIO_OPEN(SWITCH_DEVICE,O_RDONLY);
	if (gSwitch.fd == -1)
	{   
		USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_ERROR,"Open OpenSwitchDevice (%s) failed. errno = %d ",SWITCH_DEVICE, errno);
		status=NOT_OK;
	}
	else
	{
		USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_DEBUG_MSG,"Successfully opened Switch device (%s) ",SWITCH_DEVICE);
	}

	USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_DEBUG_MSG,"Status: %d ",status);

	/* Initialize the gSwitch structure with the version info */
	gSwitch.switchCapsEx.version = SWITCH_CAP_V0;
	gSwitch.switchCapsEx.capability = &gSwitch.switchCapsV0;
	gSwitch.switchCapsEx.capabilitySize = sizeof(gSwitch.switchCapsV0);

	USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_FUNCTION_EXIT,"Status: %d ",status);
	return status;
}

/******************************************************************************
 * Function:	  CloseSwitchDevice()
 * Inputs:		   IR which has to be closed.
 * Ouputs:		  None
 * Returns:		  HDI status code
 * Description:	 Close the IR device.
 ******************************************************************************/
#ifdef SHIM_PASSIVE_STANDBY_SUSPEND_SUPPORT
HDI_STATUS CloseSwitchDevice(void)
{
	HDI_STATUS status = OK;
	int rval;
	
#ifdef	  SHIM_CONFIG_POWER_HELPER_SUPPORT
	UBYTE err;
#endif /*SHIM_CONFIG_POWER_MANAGEMENT_SUPPORT*/

	USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_FUNCTION_ENTRY,"");	  

	SHIM_SWITCH_WriteFifo(SHIM_POLL_SUSPEND);
	
#ifdef SHIM_CONFIG_POWER_HELPER_SUPPORT
	   OSSemPend(power_sem,OS_NO_TIMEOUT,&err);
	   if(err!=OS_NO_ERR)
	{
		USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"Failed to acqurie semaphore");
		return NOT_OK;
	   }
	   else
	   {
		USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_DEBUG_MSG," irkeys pwr sem locked");
	   }
#endif /*SHIM_CONFIG_POWER_HELPER_SUPPORT*/

	/* Close the IR device */	 
	rval = USERIO_SWITCH_CLOSE(gSwitch.fd);
	if(rval == -1)
	{
		USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_ERROR,"IR Device Close Failed. errno = %d ", errno);
		status = NOT_OK;
	}
	else
	{
		USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"IR Device Close success!");
		gSwitch.fd = -1;
	}

		USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_FUNCTION_EXIT,"Status: %d ",status);
	return status;
}
#endif /*SHIM_PASSIVE_STANDBY_SUSPEND_SUPPORT*/
/* Function:      switchMonitorTask()
 * Inputs:         None.
 * Ouputs:        None
 * Returns:       None
 * Description:  Task to monitor switch events
 ******************************************************************************/
void  SHIMSwitchMonitorTask(void *pdata)
{
	struct pollfd pollfds[MAX_SWITCH_DEVICES];
	int pollval = POLL_UNTIL_KEY_PRESSED;
	int rval =0;
	int switch_events =0;
	uint8_t pos =0;
	UBYTE os_err;
#ifdef SHIM_PASSIVE_STANDBY_SUSPEND_SUPPORT
	unsigned int nfds;
	SHIM_POLL_MODE SwitchPollState = POLL_NORMAL;
#endif /* SHIM_PASSIVE_STANDBY_SUSPEND_SUPPORT */

	OSSemPend(driver_sync_sem, OS_NO_TIMEOUT, &os_err);
	OSSemPost(driver_sync_sem);

	USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_FUNCTION_ENTRY," ");

	/* Fill the poll structure */
#ifndef SHIM_PASSIVE_STANDBY_SUSPEND_SUPPORT
	pollfds[0].fd = gSwitch.fd;
	pollfds[0].events = POLLPRI;
	pollfds[0].revents = 0;
#endif /* !SHIM_PASSIVE_STANDBY_SUSPEND_SUPPORT */

	/* Get the capabilities supported by the switch */
	if (USERIO_SWITCH_IOCTL (gSwitch.fd, SWITCH_GET_CAPS_EX,&gSwitch.switchCapsEx)== -1)
	{
		USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_ERROR,"Failure in getting the switch capabilities (SWITCH_GET_CAPS_EX). errno = %d ",errno);
	}

	USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_DEBUG_MSG,"Number of positions supported in switch are %d ",gSwitch.switchCapsV0.numPositions);

	/* Get the current switch position */
	if(USERIO_SWITCH_IOCTL(gSwitch.fd,SWITCH_GET_POSITION,&pos)== -1)
	{
		USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_DEBUG_MSG,"SWITCH_GET_POSITION FAILED. errno = %d ",errno);
	}
	else
	{
		USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_DEBUG_MSG,"Current position is %d",pos);
	}

	/* Make sure we keep in sink with the actual switch position irrespective of the EPG Settings. */
	if (SWITCH_POSITION_0 == pos)
	{
		HDISetScartVideoFormat(V_COMPOSITE_AND_RGB,V_COMPOSITE_AND_RGB);
	}
	else if (SWITCH_POSITION_1 == pos)
	{
		HDISetScartVideoFormat(V_COMPOSITE_ONLY,V_COMPOSITE_ONLY);
	}
	else
	{
		USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_ERROR,"Invalid Switch position ");
	}

	/* Subscribe for the position changed event */
	if(USERIO_SWITCH_IOCTL (gSwitch.fd, SWITCH_SUBSCRIBE_EVENTS,SWITCH_EVENT_POSITION_CHANGED) == -1)
	{
		USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_ERROR,"SWITCH_SUBSCRIBE_EVENTS FAILED. errno = %d ",errno);
	}
	else
	{
		USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_DEBUG_MSG,"Successfully subscribed to SWITCH_SUBSCRIBE_EVENTS ");
	}

	while (TRUE)
	{
#ifdef SHIM_PASSIVE_STANDBY_SUSPEND_SUPPORT
		if( POLL_SUSPEND == SwitchPollState )
		{			 
			pollfds[0].fd = f_SwitchFifoReadFd;
			pollfds[0].events = POLLIN |POLLNVAL;
			pollfds[0].revents = 0;
			nfds = 1;			
#ifdef SHIM_CONFIG_POWER_HELPER_SUPPORT
			  OSSemPost(power_sem);
#endif/*SHIM_CONFIG_POWER_HELPER_SUPPORT*/
			USERIO_DBG(FEATURE_USERIO_REST_ALL,SHIM_LOG_DEBUG_HIGH,"<Suspend> SHIM_HDMI_EventHandlerTask");
		}
		else
		{  
			pollfds[0].fd = f_SwitchFifoReadFd;
			pollfds[0].events = POLLIN |POLLNVAL;
			pollfds[0].revents = 0;
			pollfds[1].fd = gSwitch.fd;
			pollfds[1].events = POLLPRI;
			pollfds[1].revents = 0;
			nfds = MAX_SWITCH_DEVICES;
		}
#endif /* SHIM_PASSIVE_STANDBY_SUSPEND_SUPPORT */
		pollval = poll(pollfds, MAX_SWITCH_DEVICES, POLL_UNTIL_KEY_PRESSED);

#ifdef SHIM_PASSIVE_STANDBY_SUSPEND_SUPPORT
			if((pollfds[0].revents & POLLIN) != 0)
			{
				 int usRetVal;
				char acSwitch_Fifo_buf[SHIM_POLL_FIFO_BUF_MAX] = {0}; 
				usRetVal = SHIM_SWITCH_ReadFifo( acSwitch_Fifo_buf );
				if(usRetVal != OK)
				{
					USERIO_DBG(FEATURE_USERIO_REST_ALL,SHIM_LOG_ERROR,"SHIM_HDMI_ReadFifo failed %d", usRetVal);
				}
				if( 0 == strcmp(acSwitch_Fifo_buf,	SHIM_POLL_SUSPEND) )
				{
					USERIO_DBG(FEATURE_USERIO_REST_ALL,SHIM_LOG_DEBUG_HIGH," HDMI POLL SUSPEND [%s]", acSwitch_Fifo_buf);						
					SwitchPollState = POLL_SUSPEND;
				}	
				else if( 0 == strcmp(acSwitch_Fifo_buf,	 SHIM_POLL_RE_START) )
				{
					USERIO_DBG(FEATURE_USERIO_REST_ALL,SHIM_LOG_DEBUG_HIGH," HDMI POLL RE_START [%s]", acSwitch_Fifo_buf);
					SwitchPollState = POLL_NORMAL;						
#ifdef ENABLE_DRIVER_SYNC
					 OSSemPend(driver_sync_sem, OS_NO_TIMEOUT, &os_err);
						OSSemPost(driver_sync_sem);						
#endif /* #ifdef ENABLE_DRIVER_SYNC */
				}	   
				continue;
			}
#endif /*SHIM_PASSIVE_STANDBY_SUSPEND_SUPPORT*/
#ifdef SHIM_PASSIVE_STANDBY_SUSPEND_SUPPORT
		if ((pollval > 0) && ((pollfds[1].revents & POLLPRI) != 0))
#else
		if ((pollval > 0) && ((pollfds[0].revents & POLLPRI) != 0))
#endif /* SHIM_PASSIVE_STANDBY_SUSPEND_SUPPORT */
		{
			pollfds[0].revents = 0;
			switch_events = 0;

			USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_DEBUG_MSG,"Got an event on the Switch device ");

			/* Get the events reported by the switch */
			USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_DEBUG_MSG,"Now retrieving the SWITCH events ");

			rval = USERIO_SWITCH_IOCTL (gSwitch.fd, SWITCH_GET_EVENTS, &switch_events);
			if (rval == 0)
			{
				/* Check if the event was a key position changed event */
				if ((switch_events & SWITCH_EVENT_POSITION_CHANGED) != 0)
				{
					/* Get the current key position */
					rval=USERIO_SWITCH_IOCTL(gSwitch.fd,SWITCH_GET_POSITION,&pos);
					if (rval == 0)
					{
						if (SWITCH_POSITION_0 == pos)
						{
							HDISetScartVideoFormat(V_COMPOSITE_AND_RGB,V_COMPOSITE_AND_RGB);
						}
						else if (SWITCH_POSITION_1 == pos)
						{
							HDISetScartVideoFormat(V_COMPOSITE_ONLY,V_COMPOSITE_ONLY);
						}
						else
						{
							USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_ERROR,"Invalid Switch position. pos = 0x%x ",pos);
						}
					}
				}
			}
			else
			{
				USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_ERROR,"SWITCH_GET_EVENTS returned error = %d ",errno);
			}
		}
	}
}

#ifdef SHIM_PASSIVE_STANDBY_SUSPEND_SUPPORT
/******************************************************************************
 * Function	   :  OpenFifo
 * Description :  This API setup the HDMI Fifo
 * Inputs	   :  None
 * Ouputs	   :  None
 * Returns	   :  0 on Success
 *		-1 on Failure
 ******************************************************************************/
static int	OpenFifo( char *filename,int *read_fd, int *write_fd)
{
	int iRetVal=-1;
	
	USERIO_DBG(FEATURE_USERIO_REST_ALL,SHIM_LOG_INTERNAL_ENTRY, "Entering OpenFifo function");	 

	iRetVal = mkfifo((char *)filename, S_IRWXU);
	*read_fd	= open((char*)filename, O_NONBLOCK|O_RDONLY);
	*write_fd	= open((char*)filename, O_WRONLY);
	unlink((char*)filename);
	
	USERIO_DBG(FEATURE_USERIO_REST_ALL,SHIM_LOG_INTERNAL_EXIT, "Status:%d",iRetVal);
	
	return (iRetVal);
}
static HDI_STATUS SHIM_SWITCH_ReadFifo ( char acSwitch_Fifo_buf[ ] )
{
	int iRetVal = -1;
	HDI_STATUS usRetVal=NOT_OK;
	
	USERIO_DBG(FEATURE_USERIO_REST_ALL,SHIM_LOG_INTERNAL_ENTRY,"");
	
	iRetVal = read (f_SwitchFifoReadFd, acSwitch_Fifo_buf, SHIM_POLL_FIFO_BUF_MAX);

	if (iRetVal > 0)
	{
		USERIO_DBG(FEATURE_USERIO_REST_ALL,SHIM_LOG_DEBUG_HIGH,"%d bytes read, Data: < %s >", iRetVal, acSwitch_Fifo_buf);
		usRetVal=OK;
	}
	else
	{
		USERIO_DBG(FEATURE_USERIO_REST_ALL,SHIM_LOG_ERROR," Read failed and retval :%d Error message :: %s (errno = %d) ",iRetVal,strerror(errno),errno);
	}
	
	USERIO_DBG(FEATURE_USERIO_REST_ALL,SHIM_LOG_INTERNAL_EXIT,"");
	
	return usRetVal;
}
HDI_STATUS SHIM_SWITCH_WriteFifo (char acSwitch_Fifo_buf[])
{
	int iRetVal = -1;
	HDI_STATUS usRetVal=NOT_OK;

	USERIO_DBG(FEATURE_USERIO_REST_ALL,SHIM_LOG_INTERNAL_ENTRY,"");
	iRetVal = write (f_SwitchFifoWriteFd, acSwitch_Fifo_buf, strlen(acSwitch_Fifo_buf));

	if (iRetVal > 0)
	{
		USERIO_DBG(FEATURE_USERIO_REST_ALL,SHIM_LOG_DEBUG_HIGH,"%d bytes written, Data: < %s >", iRetVal, acSwitch_Fifo_buf);
		usRetVal=OK;
	}
	else
	{
		USERIO_DBG(FEATURE_USERIO_REST_ALL,SHIM_LOG_ERROR," No data was written, Error message :: %s (errno = %d) ",iRetVal, strerror(errno),errno);
	}
	USERIO_DBG(FEATURE_USERIO_REST_ALL,SHIM_LOG_INTERNAL_EXIT,"");
	return usRetVal;
}
#endif /*SHIM_PASSIVE_STANDBY_SUSPEND_SUPPORT*/
#endif	  /* SHIM_CONFIG_USR_IO_SWITCH_SUPPORT */
