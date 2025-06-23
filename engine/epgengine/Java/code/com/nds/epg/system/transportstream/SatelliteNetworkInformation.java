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
 *  File Name           :  SatelliteNetworkInformation.java     	                         	*
 *  Author              :  Dipankar Dey                              			*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with satellite other network service *
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:   1.1  $$Author:   satisha  $$Date:   Apr 27 2007 18:24:34  $ 	*
 *                                                                             	*
 ****************************************************************************** */
package com.nds.epg.system.transportstream;

import com.nds.epg.appbase.InvalidParameterException;

public interface SatelliteNetworkInformation extends NetworkInformation {

	/**
	 * Method to return the LNB configuration associated with the network.
	 * 
	 * @return LNBConfig
	 * 
	 * @throws PersistentStoreException
	 */
	public LNBConfig getLNBConfig();

	/**
	 * Method to set the LNB configuration associated with the network.
	 * 
	 * @param config
	 * @throws InvalidParameterException
	 */
	public void setLNBConfig(LNBConfig config) throws InvalidParameterException;

	/**
	 * Method to return the network configuration associated with the network.
	 * 
	 * @return Network Config
	 */
	public NetworkConfig getNetworkConfig();

	/**
	 * Method to set the network configuration associated with the network.
	 * 
	 * @param config
	 * @throws InvalidParameterException
	 */
	public void setNetworkConfig(NetworkConfig config)
			throws InvalidParameterException;

	/**
	 * Method to return the diseqc configuration associated with the network.
	 * 
	 * @return DiSeqcConfig
	 */
	public DiSeqcConfig getDiseqcConfig();

	/**
	 * Method to set the diseqc configuration associated with the network.
	 * 
	 * @param config
	 * @throws InvalidParameterException
	 */
	public void setDiseqcConfig(DiSeqcConfig config)
			throws InvalidParameterException;

	/**
	 * Returns the list of Transport Stream for the given Network
	 * 
	 * @return
	 * @throws TransportStreamException
	 */
	public TransportStreamList getClientNetworkTransportStreamList()
			throws TransportStreamException;

	/**
	 * The scan will be done on this number of Transport streams.
	 * 
	 * @param numOfTransportStream
	 * @throws InvalidParameterException
	 */
	public void setNumberOfTransportStreamToScan(int numberOfTransportStream)
			throws InvalidParameterException;
}
