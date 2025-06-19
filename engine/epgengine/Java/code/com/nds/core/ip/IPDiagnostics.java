/* ***************************************************************************
 *  Copyright (c) 2006  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine
 *  Task/Module Name    :  com.nds.core.ip
 *  File Name           :  IPDiagnostics.java
 *  Author              :  SHIV KEDIA
 *  Originated          :
 *
 ******************************************************************************
 *
 ******************************************************************************/

package com.nds.core.ip;

import java.net.InetAddress;
import java.net.UnknownHostException;

/**
 * The <code>IPDiagnostics</code> interface provides methods to get the IP
 * diagnostics information.<br>
 * </br>
 *
 * <pre>
 *         &lt;font color =&quot;blue&quot;&gt;
 *         Code example for IPDiagnostics [This is a sample code to show how to use]:
 *
 *         // Use all methods those are within a IPDiagnostics IPDiagnostics
 *         // Create the IPDiagnostics object
 *         // myIPManagerObj is an object of singleton class IPManager.
 *         // getIPDiagnostics()is method under IPManager class IPManager
 *
 *         IPDiagnostics myObj = myIPManagerObj.getIPDiagnostics();
 *         byte [MAX_SIZE]macAddr;
 *
 *         // If there are info under IPDiagnostics
 *         if (myObj != null)
 *         {
 *             // For example get the port information.
 *             try{
 *                   macAddr = myObj.getMACAddress(IpDiagnosticsType.STB_MAC_ADDRESS);
 *                       // as shown above we can access all methods of IPDiagnostics
 *                 }catch(IPException e1)
 *                    {
 *                   		// here user can handle IPException thrown by above method
 *                   		// for example print Stack trace &amp; print message
 *                      e1.printStackTrace();
 *                      e1.getmessage();
 *                     }
 *         	}
 *
 *         // END of Sample Code
 *
 *         &lt;/font&gt;
 * &lt;pre&gt;
 *
 *
 */
public interface IPDiagnostics {

	/**
	 * IP acquisition not initiated.
	 */
	public static final int IP_STATUS_UNKNOWN = 0;

	/**
	 * IP acquisition initiated.
	 */
	public static final int IP_STATUS_ACQUIRING = 1;

	/**
	 * IP acquired.
	 */
	public static final int IP_STATUS_SUCCESS = 2;

	/**
	 * IP acquiring failure.
	 */
	public static final int IP_STATUS_FAILED = 3;

	// Below are the constants for different network interface types
	/**
	 * STB default network interface would correspond to STB_IP_ADDRESS
	 */
	public static final int STB_DEFAULT_INTERFACE = 0;

	/**
	 * STB_ETHERNET_0 InterfaceType
	 */
	public static final int STB_ETHERNET_0 = 1;

	/**
	 * STB_ETHERNET_1 InterfaceType
	 */
	public static final int STB_ETHERNET_1 = 2;

	/**
	 * STB_CM_0 InterfaceType for cable modem
	 */
	public static final int STB_CM_0 = 3;

	/**
	 * Gives the physical address of passed parameters, this is an MAC address
	 * [6 byte / 48bits].
	 *
	 * @param diagType
	 *            parameter should be one of :
	 *            {@link com.nds.core.ip.IPDiagnosticsType#STB_MAC_ADDRESS} or
	 *            {@link com.nds.core.ip.IPDiagnosticsType#STB_CM_CMTS_MAC_ADDRESS}
	 *            or
	 *            {@link com.nds.core.ip.IPDiagnosticsType#DOCSIS_MAC_ADDRESS}
	 *            or
	 *            {@link com.nds.core.ip.IPDiagnosticsType#STB_CM_MAC_ADDRESS}.
	 *
	 * @return the physical address [MAC address] as an byte array of passed
	 *         parameter type.
	 * @throws IPException
	 *             Requested Diagnostics information is not available.
	 * @throws IllegalArgumentException
	 *             If passed parameter diagType is Invaild.
	 */
	public byte[] getMACAddress(int diagType) throws IPException,
			IllegalArgumentException;

	/**
	 * @deprecated : Please use {@link #getSTBInetAddress(int)} as this API
	 *             support only IPv4 address.<br>
	 *             Gives the STB IP Address. it can be either IPv4[32bits] or
	 *             IPv6[128 bits].
	 *
	 * @param diagType
	 *            parameter should be one of :
	 *            {@link com.nds.core.ip.IPDiagnosticsType#STB_IP_ADDRESS} or
	 *            {@link com.nds.core.ip.IPDiagnosticsType#STB_NI_IP_ADDRESS} or
	 *            {@link com.nds.core.ip.IPDiagnosticsType#STB_CM_IP_ADDRESS}.
	 *
	 * @return InetAddress - IP Address of STB [IPv4/IPv6]
	 * @throws IPException
	 *             Requested Diagnostics information is not available.
	 * @throws IllegalArgumentException
	 *             If passed parameter diagType is Invalid.
	 */

	public InetAddress getSTBIPAddress(int diagType) throws IPException,
			UnknownHostException, IllegalArgumentException;

	/**
	 * Gives the SubNet Mask Address based on the passed parameters.
	 *
	 * @param diagType
	 *            parameter should be one of :
	 *            {@link com.nds.core.ip.IPDiagnosticsType#DOCSIS_IP_SUBNET_MASK}
	 *            or
	 *            {@link com.nds.core.ip.IPDiagnosticsType#STB_CM_SUB_NET_MASK}
	 *            or
	 *            {@link com.nds.core.ip.IPDiagnosticsType#STB_NI_SUB_NET_MASK}.
	 *
	 * @return the subnetmask
	 * @throws IPException
	 *             Requested Diagnostics information is not available.
	 * @throws IllegalArgumentException
	 *             If passed parameter diagType is Invalid.
	 */
	public InetAddress getSubnetMask(int diagType) throws IPException,
			UnknownHostException, IllegalArgumentException;

	/**
	 * Gives the Default Gateway address
	 *
	 * @param diagType
	 *            parameter should be one of :
	 *            {@link com.nds.core.ip.IPDiagnosticsType#DOCSIS_IP_DEFAULT_GATEWAY}
	 *            or
	 *            {@link com.nds.core.ip.IPDiagnosticsType#STB_CM_DEFAULT_GATEWAY}
	 *            or
	 *            {@link com.nds.core.ip.IPDiagnosticsType#STB_NI_DEFAULT_GATEWAY}
	 *            .
	 * @return the default gateway address
	 * @throws IPException
	 *             Requested Diagnostics information is not available.
	 * @throws IllegalArgumentException
	 *             If passed parameter diagType is Invalid.
	 */
	public InetAddress getDefaultGateway(int diagType) throws IPException,
			IllegalArgumentException, UnknownHostException;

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
	 * @see : Inet4Address , Inet6Address.
	 * @throws IPException
	 *             Requested Diagnostics information is not available.
	 * @throws IllegalArgumentException
	 *             If passed parameter is Invalid.
	 */
	public InetAddressList getSTBInetAddress(int interfaceType)
			throws IPException, IllegalArgumentException;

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
			throws IPException, IllegalArgumentException;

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
			throws IPException, IllegalArgumentException;

	/**
	 * @deprecated : Please use {@link #getDNSInetAddress(int)} as this API
	 *             support only single IPv4 and IPv6 address.<br>
	 *             Gives the primary and secondary DNS server address
	 *
	 * @param diagType
	 *            parameter should be one of :
	 *            {@link com.nds.core.ip.IPDiagnosticsType#DOCSIS_IP_DNS_SERVER}
	 *            or {@link com.nds.core.ip.IPDiagnosticsType#STB_NI_DNS_SERVER}
	 *            .
	 * @return the DNS server address
	 * @throws IPException
	 *             Requested Diagnostics information is not available.
	 * @throws IllegalArgumentException
	 *             If passed parameter diagType is Invaild.
	 */
	public InetAddressList getDNSServer(int diagType) throws IPException,
			UnknownHostException, IllegalArgumentException;

	/**
	 * @deprecated : Please use {@link #getDHCPInetAddress(int)} as this API
	 *             support only IPv4 address.<br>
	 *
	 *             Gives the DHCP server address. DHCP server is responsible for
	 *             allocation
	 *
	 * @param diagType
	 *            parameter should be one of :
	 *            {@link com.nds.core.ip.IPDiagnosticsType#DOCSIS_IP_DHCP_SERVER}
	 *            or
	 *            {@link com.nds.core.ip.IPDiagnosticsType#STB_CM_DHCP_SERVER}
	 *            or
	 *            {@link com.nds.core.ip.IPDiagnosticsType#STB_NI_DHCP_SERVER}.
	 * @return the DHCPS server address
	 * @throws IPException
	 *             Requested Diagnostics information is not available.
	 * @throws IllegalArgumentException
	 *             If passed parameter diagType is Invaild.
	 */
	public InetAddress getDHCPServer(int diagType) throws IPException,
			IllegalArgumentException, UnknownHostException;

	/**
	 * Gives the list of multicast address. A multicast address is an address of
	 * Class D[like in IPV4:: 224.0.0.0 to 224.0.0.225].
	 *
	 * @param diagType
	 *            parameter should be :
	 *            {@link com.nds.core.ip.IPDiagnosticsType#STB_NI_MULTICAST}.
	 * @return the multicast address list
	 * @throws IPException
	 *             Requested Diagnostics information is not available.
	 * @throws IllegalArgumentException
	 *             If passed parameter diagType is Invalid.
	 */
	public InetAddressList getMulticastAddressList(int diagType)
			throws IPException, IllegalArgumentException, UnknownHostException;

	/**
	 * Gives the list of NMS [Network Management system] address.
	 *
	 * @param diagType
	 *            parameter should be:
	 *            {@link com.nds.core.ip.IPDiagnosticsType#LI_OOB_NMS_TABLE}.
	 * @return the NMS address list
	 * @throws IPException
	 *             Requested Diagnostics information is not available.
	 * @throws IllegalArgumentException
	 *             If passed parameter diagType is Invalid.
	 */
	public InetAddressList getNMSAddressList(int diagType) throws IPException,
			IllegalArgumentException, UnknownHostException;

	/**
	 * Interface getPacketsCount()will return the packet[UNICAST /
	 * MULTICAST]sent or recived by STB based on the parameters passed by
	 * application. Retrieves the number of packets transmitted/ Recived
	 *
	 * @param diagType
	 *            parameter should be:
	 *            {@link com.nds.core.ip.IPDiagnosticsType#DOCSIS_IP_UNI_TX_COUNT}
	 *            or
	 *            {@link com.nds.core.ip.IPDiagnosticsType#DOCSIS_IP_UNI_RX_COUNT}
	 *            or
	 *            {@link com.nds.core.ip.IPDiagnosticsType#STB_NI_UNI_TX_COUNT}
	 *            or
	 *            {@link com.nds.core.ip.IPDiagnosticsType#STB_NI_UNI_RX_COUNT}
	 *            or
	 *            {@link com.nds.core.ip.IPDiagnosticsType#STB_NI_MCAST_TX_COUNT}
	 *            or
	 *            {@link com.nds.core.ip.IPDiagnosticsType#STB_NI_MCAST_RX_COUNT}
	 *            or
	 *            {@link com.nds.core.ip.IPDiagnosticsType#STB_CM_UNI_TX_COUNT}
	 *            or
	 *            {@link com.nds.core.ip.IPDiagnosticsType#STB_CM_UNI_RX_COUNT}
	 *            or
	 *            {@link com.nds.core.ip.IPDiagnosticsType#STB_CM_MCAST_TX_COUNT}
	 *            or
	 *            {@link com.nds.core.ip.IPDiagnosticsType#STB_CM_MCAST_RX_COUNT}
	 *            .
	 * @return the number of packests sent/Recived based on the acquisation
	 *         source and packet count passed by Application
	 * @throws IPException
	 *             Requested Diagnostics information is not available.
	 * @throws IllegalArgumentException
	 *             If passed parameter diagType is Invaild.
	 */

	public int getPacketsCount(int diagType) throws IPException,
			IllegalArgumentException;

	/**
	 * Gives the configuration file of length 64 bytes ,for the passed
	 * diagnostics parameters type.
	 *
	 * @param diagType
	 *            parameter should be :
	 *            {@link com.nds.core.ip.IPDiagnosticsType#STB_CM_CONFIG_FILE}.
	 * @return the configuration file as an byte array.
	 * @throws IllegalArgumentException
	 *             If passed parameter diagType is Invaild.
	 * @throws IPException
	 *             Requested Diagnostics information is not available.
	 */
	public byte[] getConfigurationFileName(int diagType) throws IPException,
			IllegalArgumentException;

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
			throws IllegalArgumentException, IPException;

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
	public void setErrorInfo(int errorCode, int errorTime)
			throws IllegalArgumentException, IPException;

	/**
	 * Get the IP Connection status. <br>
	 * Application can call this method to get the IP address acquisition
	 * status.
	 *
	 * @throws IPException
	 *             when IP connection status was not successfully retrieved.
	 * @return IP Connection status.<br>
	 *         Presently status supported are {@link #IP_STATUS_UNKNOWN },
	 *         {@link #IP_STATUS_ACQUIRING }, {@link #IP_STATUS_SUCCESS },
	 *         {@link #IP_STATUS_FAILED }
	 */
	public int getIPConnectionStatus() throws IPException;

	/**
	 * Method can be used to get the currenly being used network informations.
	 * This will contain all the information related to STB newtork interface
	 * like return path interface name etc.
	 *
	 * @return {@link NetworkInterfaceInfo} object.
	 *
	 */
	public NetworkInterfaceInfo getNetworkInterfaceInfo();

	/**
	 * To get MulticastInfo object.<br>
	 * Application can call this method to know the MulticastInfo for input
	 * connection type and Stream Type.
	 *
	 * @param streamType
	 *            {@link com.nds.core.ip.IPStreamType#AV}
	 * @param connectionType
	 *            {@link com.nds.core.ip.IPConnectionType#LIVE}
	 *            {@link com.nds.core.ip.IPConnectionType#RECORDING}
	 * @throws IllegalArgumentException
	 *             If passed parameter is Invaild.
	 * @throws IPException
	 *             when MulticastInfo object was not successfully retrieved.
	 * @return {@link com.nds.core.ip.MulticastInfo}
	 */
	public MulticastInfo getMulticastInfo(int connectionType, int StreamType)
			throws IllegalArgumentException, IPException;
}
