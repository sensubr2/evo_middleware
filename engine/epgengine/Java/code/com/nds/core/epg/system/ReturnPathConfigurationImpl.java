/* ******************************************************************************
 *           Copyright (c) 2009       : NDS - News Digital Systems             	*
 *                                                                             	*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              	*
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       	*
 * without whose prior written permission its contents must not be published,  	*
 * adapted or reproduced in any form or disclosed or issued to any third party.	*
 ********************************************************************************
 *                                                                             	*
 *  Project Name        :  EPG Engine                                           *
 *  Task/Module Name    :  com.nds.core.epg.system								*
 *  File Name           :  ReturnPathConfigurationImpl.java                   	*
 *  Author              :  SHIV KEDIA                                         	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Configure the return path.                           *
 *                                                                             	*
 ****************************************************************************** */
//[FEATURE_SELECT_NETWORK_INTERFACE_START]// || //[FEATURE_DYNAMIC_RETURNPATH_START]// || //[FEATURE_NW_USER_PREF_WITHOUT_REBOOT_START]//

package com.nds.core.epg.system;

import com.nds.epg.system.ReturnPathConfiguration;

/**
 * <code>ReturnPathConfigurationImpl</code> sets up the return path
 * configuration parameters. Application needs to use
 * <code>setReturnPathConfiguration</code> in <code>SystemManager</code> to save
 * the changes to NVRAM. <code>getReturnPathConfiguration</code> in
 * <code>SystemManager</code> can be used to get the configuration from NVRAM.
 */
public class ReturnPathConfigurationImpl implements ReturnPathConfiguration {

	/* Port Index */
	private int portIndex;

	/* Network device type */
	private byte networkDeviceType;

	/**
	 * Set the Network device Type.
	 * <p>
	 * {@link ReturnPathConfiguration#NETWORK_DEVICE_TYPE_ETHERNET}: Network
	 * device type is Ethernet.
	 * <p>
	 * {@link ReturnPathConfiguration#NETWORK_DEVICE_TYPE_USB_ETHERNET}: Network
	 * device type is USB Ethernet.
	 * <p>
	 * {@link ReturnPathConfiguration#NETWORK_DEVICE_TYPE_WIFI}: Network device
	 * type is WIFI. <code>setReturnPathConfiguration</code> in
	 * <code>SystemManager</code> to save the changes to NVRAM.
	 * 
	 * @param networkDeviceType
	 *            - Network device type, either
	 *            <code>NETWORK_DEVICE_TYPE_ETHERNET</code> or
	 *            <code>NETWORK_DEVICE_TYPE_USB_ETHERNET</code> or
	 *            <code>NETWORK_DEVICE_TYPE_WIFI</code>
	 * @throws IllegalArgumentException
	 *             If networkDeviceType is niether
	 *             <code>NETWORK_DEVICE_TYPE_ETHERNET</code> nor
	 *             <code>NETWORK_DEVICE_TYPE_USB_ETHERNET</code> or
	 *             <code>NETWORK_DEVICE_TYPE_WIFI</code>.
	 */
	public void setDeviceType(final byte networkDeviceType)
			throws IllegalArgumentException {
		if (networkDeviceType < NETWORK_DEVICE_TYPE_ETHERNET
				|| networkDeviceType > NETWORK_DEVICE_TYPE_WIFI) {
			throw new IllegalArgumentException("Invalid Network Device Type ");
		}
		this.networkDeviceType = networkDeviceType;
	}

	/**
	 * Get the Network Device Type.
	 * 
	 * @return <code>NETWORK_DEVICE_TYPE_ETHERNET</code> or
	 *         <code>NETWORK_DEVICE_TYPE_USB_ETHERNET</code> or
	 *         <code>NETWORK_DEVICE_TYPE_WIFI</code>.
	 */
	public byte getDeviceType() {
		return this.networkDeviceType;
	}

	/**
	 * Set the port Index. <code>setReturnPathConfiguration</code> in
	 * <code>SystemManager</code> to save the changes to NVRAM.
	 * 
	 * @param portIndex
	 *            - port index.
	 * 
	 * @throws IllegalArgumentException
	 *             If parameter is lessthen 0.
	 */
	public void setPortIndex(final int portIndex)
			throws IllegalArgumentException {
		if (portIndex < 0) {
			throw new IllegalArgumentException("Invalid Port Index ");
		}
		this.portIndex = portIndex;
	}

	/**
	 * Get the port Index.
	 * 
	 * @return portIndex
	 * 
	 */
	public int getPortIndex() {
		return this.portIndex;
	}
}
//[FEATURE_SELECT_NETWORK_INTERFACE_END]// || //[FEATURE_DYNAMIC_RETURNPATH_END]// || //[FEATURE_NW_USER_PREF_WITHOUT_REBOOT_END]//