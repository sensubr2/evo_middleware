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
 *  File Name           :  MoCADeviceStatusEvent.java
 *  Author              :  Jai Patel
 *  Originated          :  01/07/2018
 *
 ******************************************************************************/
package com.nds.epg.moca;

/**
 * <p>
 * <code>MoCADeviceStatusEvent</code> Provides Interface to get the
 * Device Event Info - Device event and the device data specific for the event.
 * </p>
 */

public interface MoCADeviceStatusEvent {

	/**
	 * Gives MoCA device status
	 * Ex. EVENT_NODE_JOINED, EVENT_NODE_DROPPED, EVENT_NETWORK_TOPOLOGY_CHANGED, EVENT_NETOWRK_NC_HANDOFF, etc.
	 * @see com.nds.epg.moca.MoCAEvent
	 * @return int Status Event
	 */
	public int getEvent();

	/**
	 * Method to get the object corresponding to the latest MoCADevice Status
	 * Returns data based on respective {@link #getEvent()}
	 */
	public Object getData();

}