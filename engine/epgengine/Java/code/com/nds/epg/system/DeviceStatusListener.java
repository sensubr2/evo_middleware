/* ***************************************************************************
*  Copyright (c) 2002  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  NDS Core EPG Engine
*  Task/Module Name    :  com.nds.epg.system
*  File Name           :  DeviceStatusListener.java
*  Author              :  Ramanan M.
*  Originated          :
*  Description         :  Interface to handle the various states of device
*
******************************************************************************/

package com.nds.epg.system;

/**
 * <p><CODE>DeviceStatusListener</CODE> interface for handling changes in varous status of
 * the device. This interface must be installed using <CODE>SystemMannager</CODE></p>
 */
public interface DeviceStatusListener
{
	/**
	 * This is the callback method by which EPG will get notified
	 * whenever the device status is getting changed. After getting
	 * the callback application should set the device status accordingly
	 *
	 * @param deviceStatusInfo
	 * 				---	Object of the class deviceStatusInfo
	 * Object will contain the below details
	 * device type
	 * 				---	Device type, on which application wants notification
	 * device id
	 * 				---	Device id, on which application wants notification
	 * status mode
	 * 				---	what kind of status to be notified to application
	 * current status
	 * 				---	current status of the given device
	 */
	public void deviceStatusChanged(DeviceStatusInfo deviceStatusInfo);
}

