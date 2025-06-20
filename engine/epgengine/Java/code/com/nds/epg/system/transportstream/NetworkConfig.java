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
 *  Task/Module Name    :  com.nds.epg.system.transportstream					*
 *  File Name           :  NetworkConfig.java                                  	*
 *  Author              :  Ramaraj Bijur                              			*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with various other network service *
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:   1.1  $$Author:   satisha  $$Date:   Apr 27 2007 18:24:08  $ 	*
 *                                                                             	*
 ****************************************************************************** */
package com.nds.epg.system.transportstream;

import com.nds.epg.appbase.InvalidParameterException;

/**
 * NetworkConfig provides the information about the Network. It could be
 * Satellite, Cable, Terestial Network
 */
public interface NetworkConfig {
	
	/**
	* Network Configuration type Home
	* <p>
	*/

	public static final int NETWORK_TYPE_HOME = 0X01;

	/**
	* Network configuration type Other network
	* <p>
	*/

	public static final int NETWORK_TYPE_OTHER = 0X02;

	/**
	 * @deprecated replaced by {@link #getTransportStream()}
	 * 
	 * <li>use TransportStream object to get getDeliveryDescriptorEx() </li> 
	 * 
	 * @return Delievery Desciptor
	 */
	public DeliveryDescriptor getDeliveryDescriptor();

	/**
	 * @deprecated replaced by {@link #getTransportStream()}
	 * 
	 * <li>use TransportStream object to get setDeliveryDescriptorEx(DeliveryDescriptor) </li>
	 * 
	 * @param descriptor
	 * 
	 * @throws InvalidParameterException 
	 */
	public void setDeliveryDescriptor(DeliveryDescriptor descriptor)
			throws InvalidParameterException;

	/**
	 * Get the entry Transport Stream of the Network Configuration
	 * 
	 * @return TransportStream Object
	 */
	public TransportStream getTransportStream();

	/**
	 * Set the entry Transport Stream of the Network Configuration.
	 * 
	 * @param TransportStream
	 *            Object
	 * 
	 * @throws InvalidParameterException - if the transportsStream object is null
	 */
	public void setTransportStream(TransportStream transportStream)
			throws InvalidParameterException;

	/**
	 * Set the network name of the Network Configuration.
	 * 
	 * @return the string having network name
	 */
	public String getNetworkName();

	/**
	 * Set the network name of the Network Configuration.
	 * 
	 * @param name
	 *            Network name
	 * @throws InvalidParameterException
	 */
	public void setNetworkName(String name) throws InvalidParameterException;

	/**
	 * Gets the number of trasport stream in the Network Configuration.
	 * 
	 * @return integer having number of transport stream
	 */
	public int getNumberOfTransportStream();

	/**
	 * Sets the number of trasport stream in the Network Configuration. 
	 * 
	 * @param numTransportStream
	 * 
	 * @throws InvalidParameterException
	 * 
	 */
	public void setNumberOfTransportStream(int numTrasportStream)
			throws InvalidParameterException;

	/**
	 * Get the network id of Network Configuration.
	 * 
	 * @return networkId
	 */
	public int getNetworkId();

	/**
	 * Sets the network id in the Network Configuration.
	 * 
	 * @param networkId
	 * @throws InvalidParameterException
	 */
	public void setNetworkId(int networkId) throws InvalidParameterException;

    /**
    * Method to identify whether this network information corresponds to the
    * home satellite network. This is identified by client macro
    * CLIENT_HOME_NETWORK_INFO_INDEX.
    * 
    * @return true - if this network information belongs to home satellite
    *         network else false
    */
    public boolean isHomeNetwork();
	
}
