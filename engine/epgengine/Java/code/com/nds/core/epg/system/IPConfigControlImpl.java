//[FEATURE_IP_SUPPORT_START]//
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
 *  Task/Module Name    :  com.nds.core.epg.system								*
 *  File Name           :  IPConfigControlImpl.java                				*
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

package com.nds.core.epg.system;

import java.net.Inet4Address;
import java.net.Inet6Address;
import java.net.InetAddress;
import java.net.UnknownHostException;

import com.nds.core.ip.IPManager;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.appbase.JNI;
import com.nds.epg.system.ControlException;
import com.nds.epg.system.IPConfigControl;

/**
 * <code>IPConfigControlImpl</code> sets up the IP Configuration for the device
 */
public final class IPConfigControlImpl implements IPConfigControl {

	/**
	 * IP address (User setting)
	 */
	private byte[] address;

	/**
	 * Subnet Mask (User setting)
	 */
	private byte[] subnet;

	/**
	 * Default Gateway (User setting)
	 */
	private byte[] gateway;

	/**
	 * DNS Server - Primary (User setting)
	 */
	private byte[] priDNS;

	/**
	 * DNS Server - Secondary (User setting)
	 */
	private byte[] secDNS;

	/**
	 * IP address source ( <code>IP_SOURCE_DHCP</code> or
	 * <code>IP_SOURCE_USER</code> )
	 */
	private int source;

	/**
	 * IP Address Version ( <code>IP_VERSION_IPV4</code> or
	 * <code>IP_VERSION_IPV6</code> )
	 */
	private int ipVersion;
	/**
	 * Device Type should be one of
	 * {@link com.nds.core.ip.IPManager#NW_DEV_TYPE_ETHERNET} or
	 * {@link com.nds.core.ip.IPManager#NW_DEV_TYPE_WIFI} or
	 * {@link com.nds.core.ip.IPManager#NW_DEV_TYPE_MOCA} or
	 * {@link com.nds.core.ip.IPManager#NW_DEV_TYPE_BRIDGE}
	 */
	private int devType;

	/**
	 * IP Address Version - Version None
	 */
	public static int IP_VERSION_NONE = 0;

	/**
	 * IP Address Version - Version 4
	 */
	public static int IP_VERSION_IPV4 = 1;

	/**
	 * IP Address Version - Version 6
	 */
	public static int IP_VERSION_IPV6 = 2;

	/**
	 * IP Parameter - IP Address
	 */
	public static int IP_PARAM_ADDRESS = 0;

	/**
	 * IP Parameter - Subnet Mask
	 */
	public static int IP_PARAM_SUBNET_MASK = 1;

	/**
	 * IP Parameter - Default Gateway
	 */
	public static int IP_PARAM_DEFAULT_GATEWAY = 2;

	/**
	 * IP Parameter - Primary DNS Server
	 */
	public static int IP_PARAM_PRI_DNS_SERVER = 3;

	/**
	 * IP Parameter - Secondary DNS Server
	 */
	public static int IP_PARAM_SEC_DNS_SERVER = 4;

	/**
	 * Constucts a <code>IPConfigControlImpl</code> Object
	 */
	public IPConfigControlImpl() {
		/* Initialise attributes to default values */
		ipVersion = IP_VERSION_NONE;
		source = IP_SOURCE_DHCP;
		devType = IPManager.DEV_TYPE_INVALID;
		address = null;
		subnet = null;
		gateway = null;
		priDNS = null;
		secDNS = null;
	}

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
	 *             {@link com.nds.core.ip.IPManager#NW_DEV_TYPE_WIFI } nor
	 *             {@link com.nds.core.ip.IPManager#NW_DEV_TYPE_MOCA} nor
	 *             {@link com.nds.core.ip.IPManager#NW_DEV_TYPE_BRIDGE}
	 *
	 */
	public void setDeviceType(byte devType) throws IllegalArgumentException {
		if ((devType < IPManager.NW_DEV_TYPE_ETHERNET)
				|| (devType > IPManager.NW_DEV_TYPE_BRIDGE)) {
			throw new IllegalArgumentException();
		}
		this.devType = devType;
	}

	/**
	 * Get the Device Type.
	 *
	 * @return {@link com.nds.core.ip.IPManager#NW_DEV_TYPE_ETHERNET} or
	 *         {@link com.nds.core.ip.IPManager#NW_DEV_TYPE_WIFI} or
	 *         {@link com.nds.core.ip.IPManager#NW_DEV_TYPE_MOCA} or
	 *         {@link com.nds.core.ip.IPManager#NW_DEV_TYPE_BRIDGE}
	 */
	public byte getDeviceType() {
		return (byte) this.devType;
	}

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
	 * <code>setIPConfigControl</code> in <code>SystemManager</code> to save the
	 * changes to NVRAM
	 *
	 * @param source
	 *            IP source, either <code>IP_SOURCE_DHCP</code> or
	 *            <code>IP_SOURCE_USER</code>
	 * @throws InvalidParameterException
	 *             If IP source is niether <code>IP_SOURCE_DHCP</code> nor
	 *             <code>IP_SOURCE_USER</code>
	 */
	public void setIPSource(final byte source) throws InvalidParameterException {
		if ((source < IP_SOURCE_DHCP) || (source > IP_SOURCE_USER)) {
			throw new InvalidParameterException(0, "Invalid IP Source");
		}
		this.source = source;
	}

	/**
	 * Get the IP source.
	 *
	 * @return <code>IP_SOURCE_DHCP</code> or <code>IP_SOURCE_USER</code>
	 */
	public byte getIPSource() {
		return (byte) this.source;
	}

	/**
	 * Set the IP address for the Source - <code>IP_SOURCE_USER</code>
	 * <p>
	 * Stores IP address for source - <code>IP_SOURCE_USER</code> in persistent
	 * store. Throws an exception if called for sources other than
	 * <code>IP_SOURCE_USER</code>.
	 * <p>
	 * Stores only in local cache. Manager needs to call
	 * <code>setIPConfigControl</code> in <code>SystemManager</code> to save the
	 * changes to NVRAM
	 * <p>
	 * Based on the IP address decide the IP version, since this is the most
	 * required parameter for IP Configuration.
	 *
	 * @param InetAddress
	 *
	 * @throws InvalidParameterException
	 *             If parameter is null
	 * @throws UnsupportedOperationException
	 *             If called for IP sources other than
	 *             <code>IP_SOURCE_USER</code>
	 */
	public void setIPAddress(final InetAddress address)
			throws InvalidParameterException, UnsupportedOperationException {
		if (this.source != IP_SOURCE_USER) {
			throw (new UnsupportedOperationException(
					"Cannot set IP address for other sources"));
		}
		if (address == null) {
			throw (new InvalidParameterException(0,
					"IP Address can not be null"));
		}

		if ((address instanceof Inet4Address) == true) {
			this.ipVersion = IP_VERSION_IPV4;
		} else if ((address instanceof Inet6Address) == true) {
			this.ipVersion = IP_VERSION_IPV6;
		}

		this.address = address.getAddress();
	}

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
	public InetAddress getIPAddress() throws ControlException {
		int jRetValue = JNI.ERROR;
		// In case of DHCP, get the IP address from CORE
		if (this.source == IPConfigControl.IP_SOURCE_DHCP) {
			jRetValue = natGetIPParameter(this, IP_PARAM_ADDRESS);
			if (jRetValue != JNI.OK) {
				throw new ControlException(
						ControlException.DHCP_SERVER_NOT_AVAILABLE);
			}
		}
		InetAddress inet = null;
		try {
			inet = InetAddress.getByAddress(this.address);
		} catch (UnknownHostException e) {
			throw new ControlException(
					ControlException.DHCP_SERVER_NOT_AVAILABLE);
		}
		return inet;
	}

	/**
	 * Set the Subnet mask for the Source - <code>IP_SOURCE_USER</code>
	 * <p>
	 * Stores Subnet Mask for source - <code>IP_SOURCE_USER</code> in persistent
	 * store. Throws an exception if called for sources other than
	 * <code>IP_SOURCE_USER</code>.
	 * <p>
	 * Stores only in local cache. Manager needs to call
	 * <code>setIPConfigControl</code> in <code>SystemManager</code> to save the
	 * changes to NVRAM
	 *
	 * @param InetAddress
	 *
	 * @throws InvalidParameterException
	 *             If parameter is null
	 * @throws UnsupportedOperationException
	 *             If called for IP sources other than
	 *             <code>IP_SOURCE_USER</code>
	 */
	public void setSubnetMask(final InetAddress subnet)
			throws InvalidParameterException, UnsupportedOperationException {
		if (this.source != IP_SOURCE_USER) {
			throw (new UnsupportedOperationException(
					"Cannot set Subnet Mask for other sources"));
		}

		if (subnet == null) {
			throw (new InvalidParameterException(0,
					"Subnet Mask can not be null"));
		}

		this.subnet = subnet.getAddress();
	}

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
	public InetAddress getSubnetMask() throws ControlException {
		int jRetValue = JNI.ERROR;
		// In case of DHCP, get the subnet mask from CORE
		if (this.source == IPConfigControl.IP_SOURCE_DHCP) {
			jRetValue = natGetIPParameter(this, IP_PARAM_SUBNET_MASK);
			if (jRetValue != JNI.OK) {
				throw new ControlException(
						ControlException.DHCP_SERVER_NOT_AVAILABLE);
			}
		}
		InetAddress inet = null;
		try {
			inet = InetAddress.getByAddress(this.subnet);
		} catch (UnknownHostException e) {
			throw new ControlException(
					ControlException.DHCP_SERVER_NOT_AVAILABLE);
		}
		return inet;
	}

	/**
	 * Set the Default Gateway for the Source - <code>IP_SOURCE_USER</code>
	 * <p>
	 * Stores Default Gateway for source - <code>IP_SOURCE_USER</code> in
	 * persistent store. Throws an exception if called for sources other than
	 * <code>IP_SOURCE_USER</code>.
	 * <p>
	 * Stores only in local cache. Manager needs to call
	 * <code>setIPConfigControl</code> in <code>SystemManager</code> to save the
	 * changes to NVRAM
	 *
	 * @param InetAddress
	 *
	 * @throws InvalidParameterException
	 *             If parameter is null
	 * @throws UnsupportedOperationException
	 *             If called for IP sources other than
	 *             <code>IP_SOURCE_USER</code>
	 */
	public void setDefaultGateway(final InetAddress gateway)
			throws InvalidParameterException, UnsupportedOperationException {
		if (this.source != IP_SOURCE_USER) {
			throw (new UnsupportedOperationException(
					"Cannot set Default Gateway for other sources"));
		}

		if (gateway == null) {
			throw (new InvalidParameterException(0,
					"Default Gateway can not be null"));
		}

		this.gateway = gateway.getAddress();
	}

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
	public InetAddress getDefaultGateway() throws ControlException {
		int jRetValue = JNI.ERROR;
		// In case of DHCP, get the default gateway from CORE
		if (this.source == IPConfigControl.IP_SOURCE_DHCP) {
			jRetValue = natGetIPParameter(this, IP_PARAM_DEFAULT_GATEWAY);
			if (jRetValue != JNI.OK) {
				throw new ControlException(
						ControlException.DHCP_SERVER_NOT_AVAILABLE);
			}
		}
		InetAddress inet = null;
		try {
			inet = InetAddress.getByAddress(this.gateway);
		} catch (UnknownHostException e) {
			throw new ControlException(
					ControlException.DHCP_SERVER_NOT_AVAILABLE);
		}
		return inet;
	}

	/**
	 * Set the Primary DNS Server for the Source - <code>IP_SOURCE_USER</code>
	 * <p>
	 * Stores Primary DNS Server for source - <code>IP_SOURCE_USER</code> in
	 * persistent store. Throws an exception if called for sources other than
	 * <code>IP_SOURCE_USER</code>.
	 * <p>
	 * Stores only in local cache. Manager needs to call
	 * <code>setIPConfigControl</code> in <code>SystemManager</code> to save the
	 * changes to NVRAM
	 *
	 * @param InetAddress
	 *
	 * @throws InvalidParameterException
	 *             If parameter is null
	 * @throws UnsupportedOperationException
	 *             If called for IP sources other than
	 *             <code>IP_SOURCE_USER</code>
	 */
	public void setPrimaryDNSServer(final InetAddress priDNS)
			throws InvalidParameterException, UnsupportedOperationException {
		if (this.source != IP_SOURCE_USER) {
			throw (new UnsupportedOperationException(
					"Cannot set Primary DNS Server for other sources"));
		}

		if (priDNS == null) {
			throw (new InvalidParameterException(0,
					"Primary DNS Server can not be null"));
		}

		this.priDNS = priDNS.getAddress();
	}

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
	public InetAddress getPrimaryDNSServer() throws ControlException {
		int jRetValue = JNI.ERROR;
		// In case of DHCP, get the address from CORE
		if (this.source == IPConfigControl.IP_SOURCE_DHCP) {
			jRetValue = natGetIPParameter(this, IP_PARAM_PRI_DNS_SERVER);
			if (jRetValue != JNI.OK) {
				throw new ControlException(
						ControlException.DHCP_SERVER_NOT_AVAILABLE);
			}
		}
		InetAddress inet = null;
		try {
			inet = InetAddress.getByAddress(this.priDNS);
		} catch (UnknownHostException e) {
			throw new ControlException(
					ControlException.DHCP_SERVER_NOT_AVAILABLE);
		}
		return inet;
	}

	/**
	 * Set the Secondary DNS Server for the Source - <code>IP_SOURCE_USER</code>
	 * <p>
	 * Stores Secondary DNS Server for source - <code>IP_SOURCE_USER</code> in
	 * persistent store. Throws an exception if called for sources other than
	 * <code>IP_SOURCE_USER</code>.
	 * <p>
	 * Stores only in local cache. Manager needs to call
	 * <code>setIPConfigControl</code> in <code>SystemManager</code> to save the
	 * changes to NVRAM
	 *
	 * @param InetAddress
	 *
	 * @throws InvalidParameterException
	 *             If parameter is null
	 * @throws UnsupportedOperationException
	 *             If called for IP sources other than
	 *             <code>IP_SOURCE_USER</code>
	 */
	public void setSecondaryDNSServer(final InetAddress secDNS)
			throws InvalidParameterException, UnsupportedOperationException {
		if (this.source != IP_SOURCE_USER) {
			throw (new UnsupportedOperationException(
					"Cannot set Secondary DNS Server for other sources"));
		}

		if (secDNS == null) {
			throw (new InvalidParameterException(0,
					"Secondary DNS Server can not be null"));
		}

		this.secDNS = secDNS.getAddress();
	}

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
	public InetAddress getSecondaryDNSServer() throws ControlException {
		int jRetValue = JNI.ERROR;
		// In case of DHCP, get the address from CORE
		if (this.source == IPConfigControl.IP_SOURCE_DHCP) {
			jRetValue = natGetIPParameter(this, IP_PARAM_SEC_DNS_SERVER);
			if (jRetValue != JNI.OK) {
				throw new ControlException(
						ControlException.DHCP_SERVER_NOT_AVAILABLE);
			}
		}
		InetAddress inet = null;
		try {
			inet = InetAddress.getByAddress(this.secDNS);
		} catch (UnknownHostException e) {
			throw new ControlException(
					ControlException.DHCP_SERVER_NOT_AVAILABLE);
		}
		return inet;
	}

	/*
	 * **************** Native functions ****************
	 */

	/*
	 * Get the required IP parameter from Native
	 */
	private static native int natGetIPParameter(
			IPConfigControl ipConfigControl, int parameter);

}
//[FEATURE_IP_SUPPORT_END]//

