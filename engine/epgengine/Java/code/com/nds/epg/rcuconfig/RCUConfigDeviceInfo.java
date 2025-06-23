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
 *  Task/Module Name    :  com.nds.core.rcuconfig
 *  File Name           :  RCUConfigDeviceInfo.java
 *  Author              :  Devendhiran Subbaiah
 *  Originated          :
 *
 *************************************************************************************/
package com.nds.epg.rcuconfig;

/**
 * <p>
 * <code>RCUConfigDeviceInfo</code> interface used to hold the RCU Config device
 * related information
 * </p>
 */
public interface RCUConfigDeviceInfo {

	/**
	 * Method to get the device type.
	 * 
	 * @return one of {@link RCUConfigManager#DEVICE_TYPE_TV} or
	 *         {@link RCUConfigManager#DEVICE_TYPE_AMP}
	 */
	public int getDeviceType();

	/**
	 * Method to get the device name.
	 * 
	 * @return String - name of the device
	 */
	public String getDeviceName();
}
