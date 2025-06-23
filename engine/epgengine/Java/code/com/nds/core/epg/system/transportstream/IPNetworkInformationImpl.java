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
 *  Project Name        :  EPGEngine                                           	*
 *  Task/Module Name    :  com.nds.core.epg.system.TransportStream				*
 *  File Name           :  IPNetworkInformationImpl.java                     	*
 *  Author              :  Sunil Sasanapuri                                    	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Class to deal with IP TransportStream module			*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.core.epg.system.transportstream;

import com.nds.epg.system.transportstream.FrontEndParam;
import com.nds.epg.system.transportstream.FrontEndType;
import com.nds.epg.system.transportstream.IPFrontEndParam;
import com.nds.epg.system.transportstream.IPNetworkInformation;
import com.nds.epg.system.transportstream.TransportStream;
import com.nds.epg.system.transportstream.TransportStreamException;
import com.nds.epg.system.transportstream.TransportStreamFilter;
import com.nds.epg.system.transportstream.TransportStreamList;

public class IPNetworkInformationImpl extends NetworkInformationImpl implements
		IPNetworkInformation {

	/**
	 * Stores the transport stream in the network to start the scan.
	 */
	private TransportStream transportStream = null;

	/**
	 * Stores the number of transport stream in the network.
	 */
	private int numOfTrasportStream = 0;

	public IPNetworkInformationImpl() {
		super(NETWORK_INFO_TYPE_IP);
		this.numOfTrasportStream = 0;
		this.transportStream = null;
	}

	public void setNumberOfTransportStreamToScan(int numOfTrasportStream) {
		// If the input is invalid please throw IllegalArgumentException, it is
		// a RuntimeException so please do not add this exception in throws
		// clause
		if (numOfTrasportStream < 0) {
			throw new IllegalArgumentException();
		}
		this.numOfTrasportStream = numOfTrasportStream;
	}

	public int getNumberOfTransportStreamToScan() {
		return this.numOfTrasportStream;
	}

	public TransportStreamList getTransportStreamList()
			throws TransportStreamException {

		TransportStreamFilter tsFilter = TransportStreamFilter
				.getTransportStreamFilter(FrontEndType.IP);

		IPFrontEndParam frontEndParam = new IPFrontEndParam();
		frontEndParam.setRetrievalSource(FrontEndParam.RETRIEVAL_SOURCE_CLIENT);
		tsFilter.setFrontEndParam(frontEndParam);

		return new TransportStreamListImpl(tsFilter);
	}

	public void setTransportStreamToScanFrom(TransportStream transportStream) {
		if ((transportStream == null)
				|| (transportStream.getTransportStreamType() != TransportStream.TS_TYPE_IP)) {
			throw new IllegalArgumentException();
		}
		this.transportStream = (TransportStream) transportStream;
	}

	public TransportStream getTransportStreamToScanFrom() {
		return this.transportStream;
	}
}
