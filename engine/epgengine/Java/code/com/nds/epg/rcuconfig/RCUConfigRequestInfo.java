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
 *  File Name           :  RCUConfigRequestInfo.java
 *  Author              :  Devendhiran Subbaiah
 *  Originated          :
 *
 *************************************************************************************/
package com.nds.epg.rcuconfig;

/**
 * <p>
 * <code>RCUConfigRequestInfo</code> interface used to hold the RCU Config
 * request related information
 * </p>
 */
public interface RCUConfigRequestInfo {

	/**
	 * Method to get the device type sets with the object.
	 * 
	 * @return deviceType one of {@link RCUConfigManager#DEVICE_TYPE_TV} or
	 *         {@link RCUConfigManager#DEVICE_TYPE_AMP}
	 */
	public int getDeviceType();

	/**
	 * Method to get the remote type which set on this object.
	 * 
	 * @return remote device type which can be
	 *         {@link RCUConfigManager#REMOTE_DEVICE_TYPE_RF4CE}.
	 */
	public int getRemoteType();

	/**
	 * Method to get the remote address sets with the object.
	 * 
	 * @return remote address, null if not sets.
	 */
	public byte[] getRemoteAddress();

	/**
	 * Method to get the device EDID info set with this object.
	 * 
	 * @return edid data. It will return null if not sets earlier with this
	 *         object.
	 */
	public byte[] getDeviceEDIDInfo();

	/**
	 * Method to set the device type to be configured.
	 * 
	 * @param deviceType
	 *            can be any of {@link RCUConfigManager#DEVICE_TYPE_TV} or #link
	 *            {@link RCUConfigManager#DEVICE_TYPE_AMP}
	 * 
	 * @throws IllegalArgumentException
	 *             when deviceType is other than
	 *             {@link RCUConfigManager#DEVICE_TYPE_TV} or #link
	 *             {@link RCUConfigManager#DEVICE_TYPE_AMP}
	 */
	public void setDeviceType(int deviceType);

	/**
	 * Method to set the device EDID data.
	 * 
	 * @param edid
	 *            edid data fetched from the connected device.
	 * 
	 * @throws IllegalArgumentException
	 *             when edid is null or length passed is zero.
	 */
	public void setDeviceEDIDInfo(byte[] edid);

	/**
	 * Method to set the remote type.
	 * 
	 * @param remoteType
	 *            which can be {@link RCUConfigManager#REMOTE_DEVICE_TYPE_RF4CE}
	 * 
	 * @throws IllegalArgumentException
	 *             if remoteType set other than
	 *             {@link RCUConfigManager#REMOTE_DEVICE_TYPE_RF4CE}
	 */
	public void setRemoteType(int remoteType);

	/**
	 * Method to set the remote address
	 * 
	 * Application can pass the address from {@link RF4CEDevice#getAddress()}
	 * and pass in case of RF4CE remote is used for QuickSet
	 * functionality/pairing.
	 * 
	 * @param address
	 *            address of the remote device
	 * 
	 * @throws IllegalArgumentException
	 *             when address is null or empty
	 */
	public void setRemoteAddress(byte[] address);
}
