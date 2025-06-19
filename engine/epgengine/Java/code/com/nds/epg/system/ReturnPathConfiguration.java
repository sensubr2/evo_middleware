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
 *  Task/Module Name    :  com.nds.epg.system									*
 *  File Name           :  ReturnPathConfiguration.java                   		*
 *  Author              :  SHIV KEDIA                                         	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Configure the return path.                           *
 *                                                                             	*
 ****************************************************************************** */

package com.nds.epg.system;

/**
 * <code>ReturnPathConfiguration</code> sets up the return path configuration parameters.
 *Application needs to use <code>setReturnPathConfiguration</code> in <code>SystemManager</code> to
 * save the changes to NVRAM. <code>getReturnPathConfiguration</code> in
 * <code>SystemManager</code> can be used to get the configuration from NVRAM.
 */
public interface ReturnPathConfiguration {

	/**
	 * Network device type Ethernet.
	 */
	public static final byte NETWORK_DEVICE_TYPE_ETHERNET = 0;

	/**
	 * Network device type WIFI.
	 */
	public static final byte NETWORK_DEVICE_TYPE_WIFI = 1;

	/**
	 * Network device type USB Ethernet.
	 */
	public static final byte NETWORK_DEVICE_TYPE_USB_ETHERNET = 2;

    /**
	 * Network device type Invalid.
	 */
    public static final byte NETWORK_DEVICE_TYPE_NONE = 127;

	/**
	 * Set the Network device Type.
	 * <p>
	 * {@link ReturnPathConfiguration#NETWORK_DEVICE_TYPE_ETHERNET}: Network
	 * device type is Ethernet.
	 * <p>
	 * {@link ReturnPathConfiguration#NETWORK_DEVICE_TYPE_USB_ETHERNET}:
	 * Network device type is USB Ethernet.
	 * <p>
	 * {@link ReturnPathConfiguration#NETWORK_DEVICE_TYPE_WIFI}: Network device
	 * type is WIFI.
	 <p>
	 * {@link ReturnPathConfiguration#NETWORK_DEVICE_TYPE_NONE}: Network device
	 * type is NONE.<code>setReturnPathConfiguration</code> in
	 * <code>SystemManager</code> to save the changes to NVRAM.
	 * 
	 * @param networkDeviceType -
	 *            Network device type, either
	 *            <code>NETWORK_DEVICE_TYPE_ETHERNET</code> or
	 *            <code>NETWORK_DEVICE_TYPE_USB_ETHERNET</code> or
	 *            <code>NETWORK_DEVICE_TYPE_WIFI</code>.or
	 *            <code>NETWORK_DEVICE_TYPE_NONE</code>
	 * @throws IllegalArgumentException
	 *             If networkDeviceType is niether
	 *             <code>NETWORK_DEVICE_TYPE_ETHERNET</code> nor
	 *             <code>NETWORK_DEVICE_TYPE_USB_ETHERNET</code> or
	 *             <code>NETWORK_DEVICE_TYPE_WIFI</code>.or
	  *             <code>NETWORK_DEVICE_TYPE_NONE</code>.
	 */
	public void setDeviceType(byte networkDeviceType)
			throws IllegalArgumentException;

	/**
	 * Get the Network Device Type.
	 * 
	 * @return <code>NETWORK_DEVICE_TYPE_ETHERNET</code> or
	 *         <code>NETWORK_DEVICE_TYPE_USB_ETHERNET</code> or
	 *         <code>NETWORK_DEVICE_TYPE_WIFI</code>.or
	  *         <code>NETWORK_DEVICE_TYPE_NONE</code>.
	 */
	public byte getDeviceType();

	/**
	 * Set the port Index. <code>setReturnPathConfiguration</code> in
	 * <code>SystemManager</code> to save the changes to NVRAM.
	 * 
	 * @param portIndex -
	 *            port index.
	 * 
	 * @throws IllegalArgumentException
	 *             If parameter is lessthen 0.
	 */
	public void setPortIndex(int portIndex) throws IllegalArgumentException;

	/**
	 * Get the port Index.
	 * 
	 * @return portIndex
	 * 
	 */
	public int getPortIndex();
}
