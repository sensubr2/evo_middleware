//[FEATURE_IP_SUPPORT_START]//
/* ***************************************************************************
 *  Copyright (c) 2008  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name	 :  NDS Core EPG Engine
 *  Task/Module Name     :  com.nds.core.ip.IPdiagnosticsImpl
 *  File Name            :  IPDiagnosticsImpl.java
 *  Auth                 :  SHIV KEDIA
 *  Originated           :
 *
 ******************************************************************************
 *
 ******************************************************************************/

package com.nds.core.ip;

import java.net.InetAddress;
import java.net.UnknownHostException;

/**
 * The implemenation of <code>IPDiagnostics</code> interface provides methods to
 * get all the diagnostics information related to IP diganostics.
 */
final class IPDiagnosticsImpl implements IPDiagnostics {
	/**
	 * Constant to identify the Inet address List
	 */
	/**
	 * List type DNS server
	 */
	private static final int LIST_TYPE_DNS = 0;

	/**
	 * List type Milticast address list
	 */

	private static final int LIST_TYPE_MULTICAST = 1;

	/**
	 * List type NMS [network management system] address list
	 */

	private static final int LIST_TYPE_NMS = 2;

	/**
	 * List type indexed STB IP
	 */
	private static final int LIST_TYPE_INDEXED_STB_INET = 6;

	/**
	 * List type indexed DNS server
	 */
	private static final int LIST_TYPE_INDEXED_DNS = 7;

	/**
	 * List type indexed DHCP server
	 */
	private static final int LIST_TYPE_INDEXED_DHCP = 8;

	/* Physical Address Lenght [MAC Address] */
	private static final int MAC_ADDRESS_LENGTH = 6;

	/* Configuration file length */
	private static final int CONFIG_FILE_SIZE = 64;

	/* Constants used locally to map the Error code from JNI return */

	private static final int JNI_ERROR = -1;

	/* Diagnostic Type that gives the STB IP address based on index */
	private static final int STB_INDEXED_IP_ADDRESS = 122;

	/* Diagnostic Type that gives the DNS address based on index */
	private static final int STB_INDEXED_DNS_ADDRESS = 123;

	/* Diagnostic Type that gives the DHCP address based on index */
	private static final int STB_INDEXED_DHCP_ADDRESS = 124;
	
	/*
	 * Constant indicates the invalid network device type Constant used as
	 * Default device type to create the IPDiagnostics object for the active
	 * interface
	 */

	private static final int NW_DEV_TYPE_INVALID = 0x7f;
	
	/* DeviceType to be set to query for the interface specific diagnostic data */
	private int deviceType;

	/**
	 * Native method that gets the <code>IPDiagnosticsImpl</code> related
	 * information
	 */

	private static native int natGetPhysicalAddress(int diagnosticsInfoType,
			byte[] physicalAddr,IPDiagnostics ipdiag);

	private static native int natGetIPAddress(int diagnosticsInfoType,
			InetAddress object,IPDiagnostics ipdiag);

	private static native int natGetPacketsCount(int packetInfoType);

	private static native int natGetConfigurationFileName(byte[] configFile);

	/**
	 * Constructs an <code>IPDiagnosticsImpl</code>
	 */
	 
	protected IPDiagnosticsImpl() {
		/* Default constructor */
		this.deviceType = NW_DEV_TYPE_INVALID;
	}
	
	/*
	 * Constructs an <code>IPDiagnosticsImpl(int)</code>
	 */
	
	protected IPDiagnosticsImpl(int deviceType) {
		this.deviceType = deviceType;
	}

	/**
	 * Gives the physical address of passed parameters, this is an MAC address
	 * [6 byte / 48bits].
	 *
	 * @param diagType
	 *            source for address . parameter should be one of
	 *            [STB_MAC_ADDRESS
	 *            /STB_CM_CMTS_MAC_ADDRESS/DOCSIS_MAC_ADDRESS/STB_CM_MAC_ADDRESS
	 *            ] {@link com.nds.core.ip.IPDiagnosticsType}for more details.
	 *
	 * @return the physical address [MAC address] as an byte array of passed
	 *         parameter type.
	 * @throws IPException
	 *             Requested Diagnostics information is not available.
	 * @throws IllegalArgumentException
	 *             If passed parameter diagType is Invaild.
	 */
	public byte[] getMACAddress(int diagType) throws IPException {
		final byte[] physicalAddress = new byte[MAC_ADDRESS_LENGTH];
		if ((diagType != IPDiagnosticsType.STB_MAC_ADDRESS)
				&& (diagType != IPDiagnosticsType.STB_CM_CMTS_MAC_ADDRESS)
				&& (diagType != IPDiagnosticsType.DOCSIS_MAC_ADDRESS)
				&& (diagType != IPDiagnosticsType.STB_CM_MAC_ADDRESS)) {
			throw new IllegalArgumentException("Invalid MAC address type ");
		}
		if (JNI_ERROR == natGetPhysicalAddress(diagType, physicalAddress,this)) {
			throw new IPException(IPException.DIAGNOSTICS_INFO_NOT_AVAILABLE);
		}
		return (physicalAddress);
	}

	/**
	 * Gives the STB IP Address based.
	 *
	 * @param diagType
	 *            parameter should be one of [STB_IP_ADDRESS /STB_NI_IP_ADDRESS
	 *            /STB_CM_IP_ADDRESS] the parameter
	 *            {@link com.nds.core.ip.IPDiagnosticsType}for more details.
	 * @return InetAddress - IP Address of STB[IPv4/IPv6]
	 * @throws IPException
	 * @throws UnknownHostException
	 */
	public InetAddress getSTBIPAddress(int diagType) throws IPException,
			UnknownHostException, IllegalArgumentException {
		InetAddress iNETAddress, stbIPAddress = null;
		iNETAddress = new InetAddress();

		if ((diagType != IPDiagnosticsType.STB_IP_ADDRESS)
				&& (diagType != IPDiagnosticsType.STB_NI_IP_ADDRESS)
				&& (diagType != IPDiagnosticsType.STB_CM_IP_ADDRESS)) {
			throw new IllegalArgumentException("Invalid IPAddress Type");
		} else {
			if (JNI_ERROR == natGetIPAddress(diagType, iNETAddress,this)) {
				throw new IPException(
						IPException.DIAGNOSTICS_INFO_NOT_AVAILABLE);
			} else {
				stbIPAddress = InetAddress.getByAddress(iNETAddress
						.getAddress());
			}
		}
		return (stbIPAddress);
	}

	/**
	 * Gives the list of STB IP address.
	 *
	 * @param interfaceType
	 *            : Network interfaceType should be one of :
	 *            {@link com.nds.core.ip.IPDiagnostics#STB_DEFAULT_INTERFACE} or
	 *            {@link com.nds.core.ip.IPDiagnostics#STB_ETHERNET_0} or
	 *            {@link com.nds.core.ip.IPDiagnostics#STB_ETHERNET_1} or
	 *            {@link com.nds.core.ip.IPDiagnostics#STB_CM_0}
	 *
	 * @return InetAddressList which contains {@link InetAddress} objects. This
	 *         list will contain IPv4 and IPv6 STB IP addresses for queried
	 *         interface type.
	 *
	 * @see : Inet4Address , Inet6Address.
	 *
	 * @throws IPException
	 *             Requested Diagnostics information is not available.
	 *
	 * @throws IllegalArgumentException
	 *             If passed parameter is Invalid.
	 */
	public InetAddressList getSTBInetAddress(int interfaceType)
			throws IPException, IllegalArgumentException {

		InetAddressList stbInetAddressList = null;
		if ((interfaceType != IPDiagnostics.STB_DEFAULT_INTERFACE)
				&& (interfaceType != IPDiagnostics.STB_ETHERNET_0)
				&& (interfaceType != IPDiagnostics.STB_ETHERNET_1)
				&& (interfaceType != IPDiagnostics.STB_CM_0)) {
			throw new IllegalArgumentException("Invalid interfaceType");
		}
		stbInetAddressList = new InetAddressListImpl(
				LIST_TYPE_INDEXED_STB_INET, STB_INDEXED_IP_ADDRESS,
				interfaceType,this.deviceType);

		return (stbInetAddressList);
	}

	/**
	 * Gives the SubNet Mask
	 *
	 * @param diagType
	 *            should be one of [DOCSIS_IP_SUBNET_MASK /STB_CM_SUB_NET_MASK
	 *            /STB_NI_SUB_NET_MASK] the parameter from
	 *            {@link com.nds.core.ip.IPDiagnosticsType}for more details.
	 * @return the subnetmask [IPv4/IPv6]
	 * @throws IPException
	 */
	public InetAddress getSubnetMask(int diagType) throws IPException,
			UnknownHostException, IllegalArgumentException {
		InetAddress iNETAddress, subnetMask = null;
		iNETAddress = new InetAddress();

		if ((diagType != IPDiagnosticsType.DOCSIS_IP_SUBNET_MASK)
				&& (diagType != IPDiagnosticsType.STB_NI_SUB_NET_MASK)
				&& (diagType != IPDiagnosticsType.STB_CM_SUB_NET_MASK)) {
			throw new IllegalArgumentException("Invalid Subnet Mask Type");
		} else {
			if (JNI_ERROR == natGetIPAddress(diagType, iNETAddress,this)) {
				throw new IPException(
						IPException.DIAGNOSTICS_INFO_NOT_AVAILABLE);
			} else {
				subnetMask = InetAddress.getByAddress(iNETAddress.getAddress());
			}
		}
		return (subnetMask);
	}

	/**
	 * Gives the Default Gateway address
	 *
	 * @param diagType
	 *            should be one of [DOCSIS_IP_DEFAULT_GATEWAY
	 *            /STB_CM_DEFAULT_GATEWAY /STB_NI_DEFAULT_GATEWAY] the parameter
	 *            {@link com.nds.core.ip.IPDiagnosticsType}for more details.
	 * @return the default gateway address[IPv4/IPv6]
	 * @throws IPException
	 */
	public InetAddress getDefaultGateway(int diagType) throws IPException,
			UnknownHostException, IllegalArgumentException {
		InetAddress iNETAddress, defaultGateway = null;
		iNETAddress = new InetAddress();

		if ((diagType != IPDiagnosticsType.DOCSIS_IP_DEFAULT_GATEWAY)
				&& (diagType != IPDiagnosticsType.STB_NI_DEFAULT_GATEWAY)
				&& (diagType != IPDiagnosticsType.STB_CM_DEFAULT_GATEWAY)) {
			throw new IllegalArgumentException("Invalid Default Gateway Type");
		} else {
			if (JNI_ERROR == natGetIPAddress(diagType, iNETAddress,this)) {
				throw new IPException(
						IPException.DIAGNOSTICS_INFO_NOT_AVAILABLE);
			} else {
				defaultGateway = InetAddress.getByAddress(iNETAddress
						.getAddress());
			}
		}
		return (defaultGateway);
	}

	/**
	 * Gives the DHCP server address
	 *
	 * @param diagType
	 *            should be one of [DOCSIS_IP_DHCP_SERVER /STB_CM_DHCP_SERVER
	 *            /STB_NI_DHCP_SERVER] the parameter from
	 *            {@link com.nds.core.ip.IPDiagnosticsType}for more details.
	 * @return the DHCPS server address
	 * @throws IPException
	 */
	public InetAddress getDHCPServer(int diagType) throws IPException,
			UnknownHostException, IllegalArgumentException {
		InetAddress iNETAddress, dhcpServerAddress = null;
		iNETAddress = new InetAddress();

		if ((diagType != IPDiagnosticsType.DOCSIS_IP_DHCP_SERVER)
				&& (diagType != IPDiagnosticsType.STB_NI_DHCP_SERVER)
				&& (diagType != IPDiagnosticsType.STB_CM_DHCP_SERVER)) {
			throw new IllegalArgumentException(
					"Invalid DHCP Server Address Type");
		} else {
			if (JNI_ERROR == natGetIPAddress(diagType, iNETAddress,this)) {
				throw new IPException(
						IPException.DIAGNOSTICS_INFO_NOT_AVAILABLE);
			} else {
				dhcpServerAddress = InetAddress.getByAddress(iNETAddress
						.getAddress());
			}
		}
		return (dhcpServerAddress);
	}

	/**
	 * Gives the list of DHCP server address.
	 *
	 * @param interfaceType
	 *            : Network interfaceType should be one of :
	 *            {@link com.nds.core.ip.IPDiagnostics#STB_DEFAULT_INTERFACE} or
	 *            {@link com.nds.core.ip.IPDiagnostics#STB_ETHERNET_0} or
	 *            {@link com.nds.core.ip.IPDiagnostics#STB_ETHERNET_1} or
	 *            {@link com.nds.core.ip.IPDiagnostics#STB_CM_0}
	 *
	 * @return InetAddressList : which contains {@link InetAddress} objects.
	 *         This list will contain IPv4 and IPv6 DHCP IP addresses for
	 *         queried interface type.
	 *
	 * @see : Inet4Address , Inet6Address.
	 *
	 * @throws IPException
	 *             Requested Diagnostics information is not available.
	 * @throws IllegalArgumentException
	 *             If passed parameter is Invalid.
	 */
	public InetAddressList getDHCPInetAddress(int interfaceType)
			throws IPException, IllegalArgumentException {
		InetAddressList dhcpInetAddress = null;

		if ((interfaceType != IPDiagnostics.STB_DEFAULT_INTERFACE)
				&& (interfaceType != IPDiagnostics.STB_ETHERNET_0)
				&& (interfaceType != IPDiagnostics.STB_ETHERNET_1)
				&& (interfaceType != IPDiagnostics.STB_CM_0)) {
			throw new IllegalArgumentException("Invalid interfaceType");
		} else {
			dhcpInetAddress = new InetAddressListImpl(LIST_TYPE_INDEXED_DHCP,
					STB_INDEXED_DHCP_ADDRESS, interfaceType, this.deviceType);
		}
		return (dhcpInetAddress);
	}

	/**
	 * Gives the list of DNS IP address.
	 *
	 * @param interfaceType
	 *            : Network interfaceType should be one of :
	 *            {@link com.nds.core.ip.IPDiagnostics#STB_DEFAULT_INTERFACE} or
	 *            {@link com.nds.core.ip.IPDiagnostics#STB_ETHERNET_0} or
	 *            {@link com.nds.core.ip.IPDiagnostics#STB_ETHERNET_1} or
	 *            {@link com.nds.core.ip.IPDiagnostics#STB_CM_0}
	 *
	 * @return InetAddressList : which contains {@link InetAddress} objects.
	 *         This list will contain IPv4 and IPv6 DNS IP addresses for queried
	 *         interface type.
	 *
	 * @see : Inet4Address , Inet6Address.
	 *
	 * @throws IPException
	 *             Requested Diagnostics information is not available.
	 * @throws IllegalArgumentException
	 *             If passed parameter is Invalid.
	 */
	public InetAddressList getDNSInetAddress(int interfaceType)
			throws IPException, IllegalArgumentException {
		InetAddressList dnsInetAddress = null;

		if ((interfaceType != IPDiagnostics.STB_DEFAULT_INTERFACE)
				&& (interfaceType != IPDiagnostics.STB_ETHERNET_0)
				&& (interfaceType != IPDiagnostics.STB_ETHERNET_1)
				&& (interfaceType != IPDiagnostics.STB_CM_0)) {
			throw new IllegalArgumentException("Invalid interfaceType");
		} else {
			dnsInetAddress = new InetAddressListImpl(LIST_TYPE_INDEXED_DNS,
					STB_INDEXED_DNS_ADDRESS, interfaceType, this.deviceType);
		}
		return (dnsInetAddress);
	}

	/**
	 * Gives the primary and secondary DNS server address
	 *
	 * @param diagType
	 *            should be one of [DOCSIS_IP_DNS_SERVER /STB_NI_DNS_SERVER] the
	 *            parameter from {@link com.nds.core.ip.IPDiagnosticsType}for
	 *            more details.
	 * @return the DNS server address
	 * @throws IPException
	 */
	public InetAddressList getDNSServer(int diagType) throws IPException,
			IllegalArgumentException {
		InetAddressList dnsServerAddress = null;

		switch (diagType) {
		case IPDiagnosticsType.DOCSIS_IP_DNS_SERVER:
			break;
		case IPDiagnosticsType.STB_NI_DNS_SERVER:
			break;
		default:
			throw new IllegalArgumentException("Invalid DNS Server Type");
		}
		dnsServerAddress = new InetAddressListImpl(LIST_TYPE_DNS, diagType,
				IPDiagnostics.STB_DEFAULT_INTERFACE,this.deviceType);
		return (dnsServerAddress);
	}

	/**
	 * Gives the list of multicast address
	 *
	 * @param diagType
	 *            should be [STB_NI_MULTICAST ] the parameter from
	 *            {@link com.nds.core.ip.IPDiagnosticsType}for more details.
	 * @return the multicast address list
	 * @throws IPException
	 */
	public InetAddressList getMulticastAddressList(int diagType)
			throws IPException, IllegalArgumentException {
		InetAddressList listOfMulticast = null;

		if (diagType != IPDiagnosticsType.STB_NI_MULTICAST) {
			throw new IllegalArgumentException("Invalid Multicast Address Type");
		} else {
			listOfMulticast = new InetAddressListImpl(LIST_TYPE_MULTICAST,
					diagType, IPDiagnostics.STB_DEFAULT_INTERFACE,this.deviceType);
		}
		return (listOfMulticast);
	}

	/**
	 * Gives the list of NMS address.
	 *
	 * @param diagType
	 *            :parameter should be LI_OOB_NMS_TABLE. diagType:
	 *            {@link com.nds.core.ip.IPDiagnosticsType}for more details.
	 * @return the NMS address list
	 * @throws IPException
	 *             Requested Diagnostics information is not available.
	 * @throws IllegalArgumentException
	 *             If passed parameter diagType is Invaild.
	 */
	public InetAddressList getNMSAddressList(int diagType) throws IPException,
			IllegalArgumentException, UnknownHostException {
		InetAddressList listOfNMS = null;

		if (diagType != IPDiagnosticsType.LI_OOB_NMS_TABLE) {
			throw new IllegalArgumentException("Invalid Diagnostics Type");
		} else {
			listOfNMS = new InetAddressListImpl(LIST_TYPE_NMS, diagType,
					IPDiagnostics.STB_DEFAULT_INTERFACE,this.deviceType);
		}
		return (listOfNMS);
	}

	/**
	 * Retrieves the number of packets received/Sent by STB base on passed
	 * diagnostics type
	 *
	 * @param diagType
	 *            should be [DOCSIS_IP_UNI_TX_COUNT/DOCSIS_IP_UNI_RX_COUNT/
	 *            STB_NI_UNI_TX_COUNT/STB_NI_UNI_RX_COUNT/STB_NI_MCAST_TX_COUNT/
	 *            STB_NI_MCAST_RX_COUNT/STB_CM_UNI_TX_COUNT/STB_CM_UNI_RX_COUNT
	 *            /STB_CM_MCAST_TX_COUNT/STB_CM_MCAST_RX_COUNT ] the parameter
	 *            from {@link com.nds.core.ip.IPDiagnosticsType}for more
	 *            details.
	 * @returns the number of packests count for stb base on packetCount type
	 *          [Sent/ Recive]
	 * @throws IPException
	 *             Requested Diagnostics information is not available.
	 */
	public int getPacketsCount(int diagType) throws IPException,
			IllegalArgumentException {
		int ipPacketsCount = 0;

		if ((diagType < IPDiagnosticsType.DOCSIS_IP_UNI_TX_COUNT)
				|| (diagType > IPDiagnosticsType.STB_CM_MCAST_RX_COUNT)) {
			throw new IllegalArgumentException("Invalid Packet Count Type");
		} else {
			ipPacketsCount = natGetPacketsCount(diagType);
			if (JNI_ERROR == ipPacketsCount) {
				throw new IPException(
						IPException.DIAGNOSTICS_INFO_NOT_AVAILABLE);
			}
		}
		return ipPacketsCount;
	}

	/**
	 * Gives the configuration file of length 64 bytes ,for the passed
	 * diagnostics parameters type.
	 *
	 * @param diagType
	 *            parameter should be [STB_CM_CONFIG_FILE] the parameter from
	 *            diagType:{@link com.nds.core.ip.IPDiagnosticsType}for more
	 *            details.
	 * @return the configuration file as an byte array.
	 * @throws IllegalArgumentException
	 *             If passed parameter diagType is Invaild.
	 * @throws IPException
	 *             Requested Diagnostics information is not available.
	 */
	public byte[] getConfigurationFileName(int diagType) throws IPException,
			IllegalArgumentException {
		byte[] configFile;

		if (diagType != IPDiagnosticsType.STB_CM_CONFIG_FILE) {
			throw new IllegalArgumentException(
					"Invalid Configuration File Type");
		}
		configFile = new byte[CONFIG_FILE_SIZE];
		if (JNI_ERROR == natGetConfigurationFileName(configFile)) {
			throw new IPException(IPException.DIAGNOSTICS_INFO_NOT_AVAILABLE);
		}
		return (configFile);
	}

	/**
	 * Method can be used to get the diagnostic error information list [error
	 * code and time] from the system. The error group type for which the error
	 * information is required should be specified as the input parameter.
	 *
	 * @param errorGroupType
	 *            Type of the error group, like
	 *            {@link com.nds.core.ip.IPDiagErrorGroupType#OCT_ACQUISITION}
	 *
	 *            If last error is SRM or VOD Server error, and not the error of
	 *            {@link com.nds.core.ip.IPDiagErrorCode#SRM_SESSION_FAILURE},
	 *            {@link com.nds.core.ip.IPDiagErrorCode#SRM_PARAM_ERROR},
	 *            {@link com.nds.core.ip.IPDiagErrorCode#SRM_INVALID_REQUEST},
	 *            {@link com.nds.core.ip.IPDiagErrorCode#SRM_NOT_SUPPORTED},
	 *            {@link com.nds.core.ip.IPDiagErrorCode#VOD_SERVER_SESSION_FAILURE},
	 *            {@link com.nds.core.ip.IPDiagErrorCode#VOD_SERVER_PARAM_ERROR},
	 *            {@link com.nds.core.ip.IPDiagErrorCode#VOD_SERVER_INVALID_REQUEST},
	 *            {@link com.nds.core.ip.IPDiagErrorCode#VOD_SERVER_NOT_SUPPORTED},
	 *            {@link com.nds.core.ip.IPDiagErrorCode#VOD_SERVER_INVALID_RANGE},            
	 *            {@link com.nds.core.ip.IPDiagErrorCode#VOD_SERVER_UNREACHABLE},
	 *            then pass {@link com.nds.core.ip.IPDiagErrorGroupType#RTSP_GENERAL} 
	 *            as parameter to get the raw RTSP error code in VOD feature.
	 * @returns the error Info list for the specified error group type.
	 *          application can iterate through list inorder to get different
	 *          error code at different error time for passed error group type
	 * @throws IllegalArgumentException
	 *             If passed parameter errorGroupType is Invaild [i.e: other
	 *             then types defined at{@link com.nds.core.ip.IPDiagErrorGroupType].
	 * @throws IPException
	 *             Requested Diagnostics Error information is not available.
	 */
	public ErrorInfoList getErrorInfoList(int errorGroupType)
			throws IllegalArgumentException, IPException {

		if ((errorGroupType < IPDiagErrorGroupType.OCT_ACQUISITION)
				|| (errorGroupType > IPDiagErrorGroupType.RTSP_GENERAL)) {
			throw new IllegalArgumentException("Invalid Error Group Type");
		}
		return new ErrorInfoListImpl(errorGroupType);
	}

	/**
	 * Method can be used to set the diagnostic error information [error code
	 * and time] in the system.
	 *
	 * @param errorCode
	 *            Error code that need to set with CORE SNMP client. It should
	 *            be one of the {@link com.nds.core.ip.IPDiagErrorCode}
	 * @param errorTime
	 *            Error time that need to set with CORE SNMP client. It should
	 *            be ANSI time.
	 * @throws IllegalArgumentException
	 *             If passed parameter is Invaild.
	 * @throws IPException
	 *             Set Diagnostics Error information goes failed.
	 */
	/**
	 * The validation checks only for the bounds of error group. Since the group
	 * is not having continous error code values, its possible for application
	 * to pass invalid error codes.This validation is take care by lower layer
	 * and application will get the IPException for the same.
	 */
	public void setErrorInfo(int errorCode, int errorTime)
			throws IllegalArgumentException, IPException {

		if ((errorCode < IPDiagErrorCode.OCT_ACQUISITION)
				|| (errorCode > IPDiagErrorCode.NETWORK_COMM_DHCP_PARAM_MISSING)) {
			throw new IllegalArgumentException("Invalid Error Diag Code Type");
		}
		new ErrorInfoImpl(errorCode, errorTime);
	}

	/**
	 * Method can be used to get the currenly being used network informations.
	 * This will contain all the information related to STB newtork interface
	 * like return path interface name etc.
	 *
	 * @return {@link NetworkInterfaceInfoImpl} object.
	 *
	 */
	public NetworkInterfaceInfo getNetworkInterfaceInfo() {
		return new NetworkInterfaceInfoImpl();
	}

	/* method the get the IP connection status */
	public int getIPConnectionStatus() throws IPException {
		int ipConnectionStatus = -1;
		ipConnectionStatus = natGetIPConnectionStatus();
		if ((ipConnectionStatus < IP_STATUS_UNKNOWN)
				|| (ipConnectionStatus > IP_STATUS_FAILED))
			throw new IPException(IPException.DIAGNOSTICS_INFO_NOT_AVAILABLE);
		return ipConnectionStatus;
	}

	/* method the get the Multicast Info */
	public MulticastInfo getMulticastInfo(int connectionType, int StreamType)
			throws IllegalArgumentException, IPException {
		ExtendedServerInfoImpl serverInfo = null;
		MulticastInfo infoObject = null;
		if ((StreamType != IPStreamType.AV)
				|| (connectionType < IPConnectionType.LIVE)
				|| (connectionType > IPConnectionType.RECORDING))
			throw new IllegalArgumentException(
					"Invalid Connection or Stream type");
		serverInfo = new ExtendedServerInfoImpl();
		if (natGetMulticastGroupAddress(connectionType, StreamType, serverInfo) == JNI_ERROR)
			throw new IPException(IPException.DIAGNOSTICS_INFO_NOT_AVAILABLE);
		infoObject = new MulticastInfo(serverInfo.getAddress(), serverInfo
				.getPort());
		return infoObject;
	}

	/* Native method to get the IP Connection status */
	private static native int natGetIPConnectionStatus();

	/* Native method to get the MulticastGroupAddress */
	private static native int natGetMulticastGroupAddress(int connectionType,
			int StreamType, ExtendedServerInfoImpl serverInfo);

}/* IPDiagnosticsImpl */
//[FEATURE_IP_SUPPORT_END]//

