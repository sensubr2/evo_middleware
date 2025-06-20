/*****************************************************************************
 *  
 *  Copyright (c) 2013  : Cisco Video Technologies India Pvt Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in Cisco Video Technologies India Pvt Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 *****************************************************************************
 *
 *  Project Name        :  EPG Engine
 *  Task/Module Name    :  com.nds.epg.moca
 *  File Name           :  MoCADeviceStatusEventListener.java
 *  Author              :  Jai Patel
 *  Originated          :  01/07/2018
 *
 ******************************************************************************/
package com.nds.epg.moca;

/**
 * <p>
 * <code>MoCADeviceStatusListener</code> Interface to provide method to notify
 * Application about MoCA Device Status Events.
 * </p>
 *
 * @see MoCAManager#addDeviceStatusListener(MoCADeviceStatusListener, eventMask).
 * @see MoCAManager#removeDeviceStatusListener(MoCADeviceStatusListener).
 */
public interface MoCADeviceStatusListener {

	/**
	 * Method to notify the MoCA device status event.
	 * <code>MoCADeviceStatusEvent</code> internally has methods to get the object for the
	 * event received from MoCA Device
	 *
	 * @param event
	 *            {@link MoCADeviceStatusEvent}
	 */
	public void handleDeviceStatus(MoCADeviceStatusEvent deviceStatus);

}
