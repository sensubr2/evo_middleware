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
 *  File Name           :  SatelliteFrontEndParam.java                        	*
 *  Author              :  Prasad Joshi                                       	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Class to deal with various TransportStream module    *
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:   1.1  $$Author:   PrasadJ  $$Date:   01 Apr 2015 02:12:28  $ 	*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.epg.system.transportstream;

/**
 * <code> SatelliteFrontEndParam </code> used to set FrontEnd Retrieval Source
 * as SATELLITE and network Id
 */
public class SatelliteFrontEndParam implements FrontEndParam {

	/** The retrieval source like {@link FrontEndParam} */
	private int retrievalSource;

	/** The network id. */
	private int networkId;

	/*
	 * (non-Javadoc)
	 * 
	 * @see
	 * com.nds.epg.system.transportstream.FrontEndParam#setRetrievalSource(int)
	 */
	public void setRetrievalSource(int source) {
		if ((source < FrontEndParam.RETRIEVAL_SOURCE_PERSISTANCE)
				|| (source > FrontEndParam.RETRIEVAL_SOURCE_NIT)) {
			throw new IllegalArgumentException();
		}
		this.retrievalSource = source;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see
	 * com.nds.epg.system.transportstream.FrontEndParam#getRetrievalSource()
	 */
	public int getRetrievalSource() {
		return retrievalSource;
	}

	/**
	 * Method to Sets the network id.
	 * 
	 * @param networkId
	 *            the new network id
	 */
	public void setNetworkId(int networkId) {
		this.networkId = networkId;
	}

	/**
	 * Method to Gets the network id.
	 * 
	 * @return the network id
	 */
	public int getNetworkId() {
		return networkId;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.system.transportstream.FrontEndParam#getType()
	 */
	public int getType() {
		return FrontEndType.SATELLITE;
	}
}
