/************************************************************************************
 *  Copyright (c)  : CISCO  Video technologies India Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in CISCO  Video technologies India Ltd.
 *  without whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ************************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine - Core 4.2 Implementation
 *  Task/Module Name    :  com.nds.epg.system.remoteaction
 *  File Name           :  RemoteActionDeviceInfo.java
 *  Author              :  Nagalakshmi Dosakalaya
 *  Originated          :
 *
 *************************************************************************************/
package com.nds.epg.system.remoteaction;

/**
 * The <code>RemoteActionDeviceInfo</code> provides input data from remote requests
 * to do actions on getting device information.
 */
public interface RemoteActionDeviceInfo {
	/**
	 * Device info type catalog id.
	 */
	public static final int CATALOG_ID = 0x01;

	/**
	 * Method to get the type of device info requested from the remote device.
	 * 
	 * @return can be {@link #CATALOG_ID}
	 */
	public int getType();

	/**
	 * Method to get the data set with the object via {@link #setValue(Object)}
	 * 
	 * @return null if not set earlier.
	 */
	public Object getValue();

	/**
	 * Method to set data requested in response specific to type.
	 * 
	 * @param object
	 *            The type of the object depends on the {@link #getType()} <br>
	 * 			(ex: Integer for {@link #CATALOG_ID})
	 * 
	 * @throws IllegalArgumentException
	 *             If object is null.
	 */
	public void setValue(Object object);
}
