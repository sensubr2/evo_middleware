/* ******************************************************************************
 *           Copyright (c) 2015       : Cisco Systems Pvt Ltd	            	*
 *                                                                             	*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              	*
 ********************************************************************************
 * The copyright of this document is vested in Cisco Systems Pvt Ltd.       	*
 * without whose prior written permission its contents must not be published,  	*
 * adapted or reproduced in any form or disclosed or issued to any third party.	*
 ********************************************************************************
 *                                                                             	*
 *  Project Name        :  EPGEngine                                            *
 *  Task/Module Name    :  com.nds.core.epg.system.TransportStream				*
 *  File Name           :  IPNetworkInformation.java                     		*
 *  Author              :  Sunil Sasanapuri                                    	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with IP TransportStream module.	*
 * 								                                            	*
 *******************************************************************************/

package com.nds.epg.system.transportstream;

/**
 * Interface <CODE>IPNetworkInformation</CODE> provides user to retrieve
 * statically defined IP network info and list of TransportStream in client
 * configuration and using this, application can perform network scan on these
 * TransportStream.
 * 
 */
public interface IPNetworkInformation extends NetworkInformation {
	/**
	 * Method to set the TransportStream object (Inclusive) from where the
	 * scanning will be started within the static transport stream list.
	 * 
	 * @param transportStream
	 * 
	 * @throws IllegalArgumentException
	 *             if transportStream is null.
	 * 
	 *  NOTE: It is a mandatory to set with default value or else
	 *        Transportstream Exception will be given. But this
	 *        functionality is not supported as of now, need to enhance in
	 *        APPEngine level to support this functionality.
	 */
	public void setTransportStreamToScanFrom(TransportStream transportStream);

	/**
	 * Method to get the TransportStream object, from where the scanning will be
	 * started within the static transport stream list.
	 * 
	 * @return TransportStream object
	 */
	public TransportStream getTransportStreamToScanFrom();

	/**
	 * Method to set the number of transport stream to be scanned.
	 * 
	 * @param numOfTransportStream
	 * 
	 * @throws IllegalArgumentException
	 *             if numOfTrasportStream is less than 0.
	 */
	public void setNumberOfTransportStreamToScan(int numOfTrasportStream);

	/**
	 * Method to retrieve number of TransportStream to Scan set by user
	 * 
	 * @return - numOfTrasportStream, number of IP address to scan
	 */
	public int getNumberOfTransportStreamToScan();

	/**
	 * Method to Get the list of transport stream belongs to this network info
	 * 
	 * @return
	 * @throws TransportStreamException
	 */
	public TransportStreamList getTransportStreamList()
			throws TransportStreamException;

}
