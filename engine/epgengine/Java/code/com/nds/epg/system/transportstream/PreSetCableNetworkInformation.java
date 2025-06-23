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
 *  Task/Module Name    :  com.nds.core.epg.system.TransportStream				*
 *  File Name           :  PreSetCableNetworkInformation.java                     		*
 *  Author              :  Dipankar Dey                                       	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with various TransportStream module*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *                                                                             	*
 *                                                                             	*
 *                                                                             	*
 *                                                                             	*
 ****************************************************************************** */
package com.nds.epg.system.transportstream;

import com.nds.epg.appbase.InvalidParameterException;

/**
 * Interface <CODE>PreSetCableNetworkInformation</CODE> provides user to retrieve
 * statically defined cable network info and list of TransportStream in client
 * configuration and using this, application can perform network scan on these
 * TransportStream.
 * 
 */
public interface PreSetCableNetworkInformation extends NetworkInformation {

	/**
	 * Method to set the TransportStream object (Inclusive) from where the
	 * scanning will be started within the static transport stream list.
	 * 
	 * @param transportStream
	 */
	public void setTransportStreamToScanFrom(TransportStream transportStream) throws InvalidParameterException;

	/**
	 * Method to get the TransportStream object, from where the scanning will be
	 * started within the static transport stream list.
	 * 
	 * @return TransportStream object
	 */
	public TransportStream getTransportStreamToScanFrom();

	/**
	 * Method to set the number of transportstream to be scanned.
	 * 
	 * @param numOfTransportStream
	 * @throws InvalidParameterException - If numOfTrasportStream is less than 0
	 */
	public void setNumberOfTransportStreamToScan(int numOfTrasportStream) throws InvalidParameterException;

	/**
	 * Method to retrieve number of TransportStream to Scan set by user
	 * 
	 * @return - int, number of TS list to scan
	 */
	public int getNumberOfTransportStreamToScan();

	/**
	 * Method to Get the list of transportstream belongs to this network info
	 * 
	 * @return
	 * @throws TransportStreamException
	 */
	public TransportStreamList getTransportStreamList()
			throws TransportStreamException;
}

