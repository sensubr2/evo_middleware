/* ******************************************************************************
 *           Copyright (c) 2007       : NDS - News Digital Systems             	*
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
 *  File Name           :  IPConfigControl.java                   				*
 *  Author              :  Saravanan R                                         	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Controls the IP Configuration                        *
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:   1.0  $$Author:   saravananr  $$Date:   Dec 05 2007 16:14:34  $ *
 *                                                                             	*
 ****************************************************************************** */

package com.nds.epg.system;

import java.net.InetAddress;

import com.nds.epg.appbase.InvalidParameterException;

/**
 * <code>IPConfigControl</code> sets up the IP Configuration for the device
 */
public interface IPConfigControl {

	/**
	 * IP Source - DHCP
	 * <p>
	 * DHCP will automatically detect for the settings and will try to connect
	 */
	public static final byte IP_SOURCE_DHCP = 0;

	/**
	 * IP Source - USER
	 * <p>
	 * DHCP will be disabled and manual settings has to be set by the user
	 */
	public static final byte IP_SOURCE_USER = 1;

	/**
	 * Stores only in local cache. Manager needs to call
	 * <code>setIPConfigControl</code> in <code>SystemManager</code> to save the
	 * changes to NVRAM
	 * 
	 * @param devType
	 *            should be one of
	 *            {@link com.nds.core.ip.IPManager#NW_DEV_TYPE_ETHERNET} or
	 *            {@link com.nds.core.ip.IPManager#NW_DEV_TYPE_WIFI} or
	 *            {@link com.nds.core.ip.IPManager#NW_DEV_TYPE_MOCA} or
	 *            {@link com.nds.core.ip.IPManager#NW_DEV_TYPE_BRIDGE}
	 * @throws IllegalArgumentException
	 *             If devType is neither
	 *             {@link com.nds.core.ip.IPManager#NW_DEV_TYPE_ETHERNET} nor
	 *             {@link com.nds.core.ip.IPManager#NW_DEV_TYPE_WIFI} nor
	 *             {@link com.nds.core.ip.IPManager#NW_DEV_TYPE_MOCA} nor
	 *             {@link com.nds.core.ip.IPManager#NW_DEV_TYPE_BRIDGE}
	 * 
	 */
	public void setDeviceType(byte devType) throws IllegalArgumentException;

	/**
	 * Get the Device Type.
	 * 
	 * @return {@link com.nds.core.ip.IPManager#NW_DEV_TYPE_ETHERNET} or
	 *         {@link com.nds.core.ip.IPManager#NW_DEV_TYPE_WIFI} or
	 *         {@link com.nds.core.ip.IPManager#NW_DEV_TYPE_MOCA} or
	 *         {@link com.nds.core.ip.IPManager#NW_DEV_TYPE_BRIDGE}
	 */
	public byte getDeviceType();

	/**
	 * Set the IP source.
	 * <p>
	 * IP_SOURCE_DHCP : Auto settings where system get the parameters
	 * dynamically
	 * <p>
	 * IP_SOURCE_USER : Manual settings where user needs to set the required
	 * parameters
	 * <p>
	 * Stores only in local cache. Manager needs to call
	 * <code>setIPConfigControl</code> in <code>SystemManager</code> to save
	 * the changes to NVRAM
	 *
	 * @param source
	 *            IP source, either <code>IP_SOURCE_DHCP</code> or
	 *            <code>IP_SOURCE_USER</code>
	 * @throws InvalidParameterException
	 *             If IP source is niether <code>IP_SOURCE_DHCP</code> nor
	 *             <code>IP_SOURCE_USER</code>
	 */
	public void setIPSource(byte source) throws InvalidParameterException;

	/**
	 * Get the IP source.
	 *
	 * @return <code>IP_SOURCE_DHCP</code> or <code>IP_SOURCE_USER</code>
	 */
	public byte getIPSource();

	/**
	 * Set the IP address for the Source - <code>IP_SOURCE_USER</code>
	 * <p>
	 * Stores IP address for source - <code>IP_SOURCE_USER</code> in
	 * persistent store. Throws an exception if called for sources other than
	 * <code>IP_SOURCE_USER</code>.
	 * <p>
	 * Stores only in local cache. Manager needs to call
	 * <code>setIPConfigControl</code> in <code>SystemManager</code> to save
	 * the changes to NVRAM
	 *
	 * @param InetAddress
	 *
	 * @throws InvalidParameterException
	 *             If parameter is null
	 * @throws UnsupportedOperationException
	 *             If called for IP sources other than
	 *             <code>IP_SOURCE_USER</code>
	 */
	public void setIPAddress(InetAddress address)
			throws InvalidParameterException, UnsupportedOperationException;

	/**
	 * Get the IP address
	 *
	 * @return InetAddress
	 *
	 * @throws ControlException
	 *             Thrown with message ID <code>DHCP_SERVER_NOT_AVAILABLE</code>
	 *             if DHCP server is not available to get IP Diagnostics
	 *
	 */
	public InetAddress getIPAddress() throws ControlException;

	/**
	 * Set the Subnet mask for the Source - <code>IP_SOURCE_USER</code>
	 * <p>
	 * Stores Subnet Mask for source - <code>IP_SOURCE_USER</code> in
	 * persistent store. Throws an exception if called for sources other than
	 * <code>IP_SOURCE_USER</code>.
	 * <p>
	 * Stores only in local cache. Manager needs to call
	 * <code>setIPConfigControl</code> in <code>SystemManager</code> to save
	 * the changes to NVRAM
	 *
	 * @param InetAddress
	 *
	 * @throws InvalidParameterException
	 *             If parameter is null
	 * @throws UnsupportedOperationException
	 *             If called for IP sources other than
	 *             <code>IP_SOURCE_USER</code>
	 */
	public void setSubnetMask(InetAddress subnet)
			throws InvalidParameterException, UnsupportedOperationException;

	/**
	 * Get the Subnet Mask
	 *
	 * @return InetAddress
	 *
	 * @throws ControlException
	 *             Thrown with message ID <code>DHCP_SERVER_NOT_AVAILABLE</code>
	 *             if DHCP server is not available to get IP Diagnostics
	 *
	 */
	public InetAddress getSubnetMask() throws ControlException;

	/**
	 * Set the Default Gateway for the Source - <code>IP_SOURCE_USER</code>
	 * <p>
	 * Stores Default Gateway for source - <code>IP_SOURCE_USER</code> in
	 * persistent store. Throws an exception if called for sources other than
	 * <code>IP_SOURCE_USER</code>.
	 * <p>
	 * Stores only in local cache. Manager needs to call
	 * <code>setIPConfigControl</code> in <code>SystemManager</code> to save
	 * the changes to NVRAM
	 *
	 * @param InetAddress
	 *
	 * @throws InvalidParameterException
	 *             If parameter is null
	 * @throws UnsupportedOperationException
	 *             If called for IP sources other than
	 *             <code>IP_SOURCE_USER</code>
	 */
	public void setDefaultGateway(InetAddress gateway)
			throws InvalidParameterException, UnsupportedOperationException;

	/**
	 * Get the Default Gateway
	 *
	 * @return InetAddress
	 *
	 * @throws ControlException
	 *             Thrown with message ID <code>DHCP_SERVER_NOT_AVAILABLE</code>
	 *             if DHCP server is not available to get IP Diagnostics
	 *
	 */
	public InetAddress getDefaultGateway() throws ControlException;

	/**
	 * Set the Primary DNS Server for the Source - <code>IP_SOURCE_USER</code>
	 * <p>
	 * Stores Primary DNS Server for source - <code>IP_SOURCE_USER</code> in
	 * persistent store. Throws an exception if called for sources other than
	 * <code>IP_SOURCE_USER</code>.
	 * <p>
	 * Stores only in local cache. Manager needs to call
	 * <code>setIPConfigControl</code> in <code>SystemManager</code> to save
	 * the changes to NVRAM
	 *
	 * @param InetAddress
	 *
	 * @throws InvalidParameterException
	 *             If parameter is null
	 * @throws UnsupportedOperationException
	 *             If called for IP sources other than
	 *             <code>IP_SOURCE_USER</code>
	 */
	public void setPrimaryDNSServer(InetAddress priDNS)
			throws InvalidParameterException, UnsupportedOperationException;

	/**
	 * Get the Primary DNS Server
	 *
	 * @return InetAddress
	 *
	 * @throws ControlException
	 *             Thrown with message ID <code>DHCP_SERVER_NOT_AVAILABLE</code>
	 *             if DHCP server is not available to get IP Diagnostics
	 *
	 */
	public InetAddress getPrimaryDNSServer() throws ControlException;

	/**
	 * Set the Secondary DNS Server for the Source - <code>IP_SOURCE_USER</code>
	 * <p>
	 * Stores Secondary DNS Server for source - <code>IP_SOURCE_USER</code> in
	 * persistent store. Throws an exception if called for sources other than
	 * <code>IP_SOURCE_USER</code>.
	 * <p>
	 * Stores only in local cache. Manager needs to call
	 * <code>setIPConfigControl</code> in <code>SystemManager</code> to save
	 * the changes to NVRAM
	 *
	 * @param InetAddress
	 *
	 * @throws InvalidParameterException
	 *             If parameter is null
	 * @throws UnsupportedOperationException
	 *             If called for IP sources other than
	 *             <code>IP_SOURCE_USER</code>
	 */
	public void setSecondaryDNSServer(InetAddress secDNS)
			throws InvalidParameterException, UnsupportedOperationException;

	/**
	 * Get the Secondary DNS Server
	 *
	 * @return InetAddress
	 *
	 * @throws ControlException
	 *             Thrown with message ID <code>DHCP_SERVER_NOT_AVAILABLE</code>
	 *             if DHCP server is not available to get IP Diagnostics
	 *
	 */
	public InetAddress getSecondaryDNSServer() throws ControlException;

}
