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
 *  File Name           :  PreSetCableNetworkInformationImpl.java                     	*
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
package com.nds.core.epg.system.transportstream;

import com.nds.epg.system.SystemManager;
import com.nds.epg.system.persistentstore.PersistentStoreException;
import com.nds.epg.system.transportstream.PreSetCableNetworkInformation;
import com.nds.epg.system.transportstream.TransportStream;
import com.nds.epg.system.transportstream.TransportStreamException;
import com.nds.epg.system.transportstream.TransportStreamList;
import com.nds.epg.appbase.InvalidParameterException;

public class PreSetCableNetworkInformationImpl extends NetworkInformationImpl implements
		PreSetCableNetworkInformation {

	private TransportStream transportStream = null;

	private int networkId;
	
	/**
	 * Stores the number of transport stream in the network.
	 */
	private int numOfTrasportStream = 0;

	public PreSetCableNetworkInformationImpl() {
		super(NETWORK_INFO_TYPE_CABLE_PRESET);
		this.numOfTrasportStream = 0;
		this.transportStream = null;
		this.networkId = -1;
	}

	public void setNumberOfTransportStreamToScan(int numOfTrasportStream) throws InvalidParameterException {
		// If the input is invalid please throw IllegalArgumentException, it is
		// a RuntimeException so please do not add this exception in throws
		// clause
		if (numOfTrasportStream < 0) {
			throw new InvalidParameterException(0,	"Invalid network Info Index passed");
		}
		this.numOfTrasportStream = numOfTrasportStream;
	}

	public int getNumberOfTransportStreamToScan() {
		return this.numOfTrasportStream;
	}

	public TransportStreamList getTransportStreamList()
			throws TransportStreamException {
			
		if (this.networkId == -1) {
    		try {
    			this.networkId = SystemManager
    					.getInstance().getBroadcasterNetworkId();
    		} catch (PersistentStoreException e) {
    		}
	    }
		return new TransportStreamListImpl(true, this.networkId);
	}

	public void setTransportStreamToScanFrom(TransportStream transportStream) throws InvalidParameterException {
		if (transportStream == null) {
			throw new InvalidParameterException(0, "NULL NetworkConfig object passed");
		}
		this.transportStream = (TransportStream) transportStream;
	}

	public TransportStream getTransportStreamToScanFrom() {
		return this.transportStream;
	}

}
