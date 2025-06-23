/* ******************************************************************************
 *           Copyright (c) 2006       : NDS - News Digital Systems             	*
 *                                                                             	*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              	*
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       	*
 * without whose prior written permission its contents must not be published,  	*
 * adapted or reproduced in any form or disclosed or issued to any third party.	*
 ********************************************************************************
 *                                                                             	*
 *  Project Name        :  VMEngine                                            	*
 *  Task/Module Name    :  com.nds.core.ip										*
 *  File Name           :  IPProvisionInfo.java                     			*
 *  Author              :  Dipankar Dey                                       	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with IP provisioning 				*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *                                                                             	*
 *                                                                             	*
 *                                                                             	*
 *                                                                             	*
 ****************************************************************************** */
package com.nds.core.ip;

/**
 * Interface <CODE>IPProvisionInfo</CODE>, handles verious kind of IP
 * provisioning activity. Application can use this interface to query for
 * operator id region id etc.
 * 
 * The instance of this interface can be acquired from
 * com.nds.core.ip.IPManager#getIPProvisionInfo()
 */
public interface IPProvisionInfo {
	/**
	 * Method to get the Region Id
	 * 
	 * @return byte array refering to an operator
	 * 
	 * @throws IPException
	 */
	public byte[] getOperatorId() throws IPException;

	/**
	 * Method to get the Region ID
	 * 
	 * @return region id
	 * @throws IPException
	 */
	public int getRegionId() throws IPException;

	/**
	 * Method to get the relative path to EPG resource package
	 *
	 * @throws IPException
	 *				- If unable to acquire
	 */
	public String getResourcePath() throws IPException;

	/**
	 * Method to get reference to an list of objects <code>IP ServerInfo</code>
	 * class <br>
	 * As soon as application will receive a new OCT event they should update
	 * their Server information.
	 * 
	 * @param filter
	 *            is an object of ServerInfoFilter class. Application need to
	 *            set the filter before calling this Interface. filter contains
	 *            server info type .{@link com.nds.core.ip.ServerInfoType }
	 * @return List of ServerInfo object {@link com.nds.core.ip.ServerInfo}
	 * @throws IPException
	 *             Requested Serevr information is not available.
	 * @throws IllegalArgumentException
	 *             whenever passed parameters are not valid.
	 */
	public ServerInfoList getServerInfoList(ServerInfoFilter filter)
			throws IPException;

	/**
	 * Method to get reference to an list of <code>InetAddress</code> class
	 * The supported Server Info Types are SI_IP_GROUP_TAG_INFO,
	 * CA_DSG_GROUP_TAG_INFO
	 * 
	 * @return List of Multicast IP address
	 * @throws IPException
	 *             Requested IP group info is not available.
	 */
	public ExtendedServerInfoList getIPAddressList(ServerInfoFilter filter)
			throws IPException;
}
