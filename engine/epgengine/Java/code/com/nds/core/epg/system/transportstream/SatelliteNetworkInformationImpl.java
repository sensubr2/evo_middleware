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
 *  File Name           :  NetworkInfoImpl.java                     			*
 *  Author              :  Ramaraj Bijur                                       	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with various TransportStream module*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:   1.0  $$Author:   ramarajb  $$Date:   24 Nov 2006 02:17:38  $ 	*
 *                                                                             	*
 ****************************************************************************** */
package com.nds.core.epg.system.transportstream;

import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.system.transportstream.DiSeqcConfig;
import com.nds.epg.system.transportstream.LNBConfig;
import com.nds.epg.system.transportstream.NetworkConfig;
import com.nds.epg.system.transportstream.SatelliteNetworkInformation;
import com.nds.epg.system.transportstream.TransportStreamException;
import com.nds.epg.system.transportstream.TransportStreamList;
import com.nds.epg.system.transportstream.TransportStreamManager;

public class SatelliteNetworkInformationImpl extends NetworkInformationImpl implements
		SatelliteNetworkInformation {

	/**
	 * Stores the Diseqc Mode
	 * 
	 */
	private DiSeqcConfigImpl diseqcConfig = null;

	/**
	 * Stores the network configuration information.
	 */
	private NetworkConfigImpl networkConfig = null;

	/**
	 * Stores the lnb configuration information.
	 */
	private LNBConfigImpl lnbConfig = null;

	/**
	 * Stores the index of the associated LNB
	 */
	private int networkInfoIndex = 0;

	/**
	 * Stores the number of transport stream in the network.
	 */
	private int numOfTrasportStream = 0;

	/**
	 * 
	 * 
	 */
	public SatelliteNetworkInformationImpl() {
		super(NETWORK_INFO_TYPE_SATELLITE);

		networkInfoIndex = 0;
		diseqcConfig = new DiSeqcConfigImpl();
		lnbConfig = new LNBConfigImpl();
		networkConfig = new NetworkConfigImpl(
				((TransportStreamManagerImpl) TransportStreamManager
						.getInstance()).constructEmptyTransportStream());
		numOfTrasportStream = 0;
	}

	/**
	 * 
	 * @param lnbIndex
	 * @param lc
	 * @param nc
	 * @param dc
	 * @throws InvalidParameterException
	 */
	public SatelliteNetworkInformationImpl(final int networkInfoIndex, final LNBConfig lc,
			final NetworkConfig nc, final DiSeqcConfig dc) throws InvalidParameterException {
		super(NETWORK_INFO_TYPE_SATELLITE);

		if (lc == null || nc == null || dc == null) {
			throw new InvalidParameterException(0, "error");
		}
		this.networkInfoIndex = networkInfoIndex;
		this.diseqcConfig = (DiSeqcConfigImpl) dc;
		this.lnbConfig = (LNBConfigImpl) lc;
		this.networkConfig = (NetworkConfigImpl) nc;
		this.numOfTrasportStream = 0;
	}

	/**
	 * @see com.nds.epg.system.transportstream.NetworkInfo
	 */
	public LNBConfig getLNBConfig() {
		return this.lnbConfig;
	}

	/**
	 * @see com.nds.epg.system.transportstream.NetworkInfo
	 */
	public void setLNBConfig(final LNBConfig config) throws InvalidParameterException {
		if (config == null) {
			throw new InvalidParameterException(0,
					"NULL LNBConfig object passed");
		}
		this.lnbConfig = (LNBConfigImpl) config;
	}

	/**
	 * @see com.nds.epg.system.transportstream.NetworkInfo
	 */
	public NetworkConfig getNetworkConfig() {
		return this.networkConfig;
	}

	/**
	 * @see com.nds.epg.system.transportstream.NetworkInfo
	 */
	public void setNetworkConfig(final NetworkConfig networkConfig)
			throws InvalidParameterException {
		if (networkConfig == null) {
			throw new InvalidParameterException(0,
					"NULL NetworkConfig object passed");
		}
		this.networkConfig = (NetworkConfigImpl) networkConfig;
	}

	/**
	 * @see com.nds.epg.system.transportstream.NetworkInfo
	 */
	public DiSeqcConfig getDiseqcConfig() {
		return this.diseqcConfig;
	}

	/**
	 * @see com.nds.epg.system.transportstream.NetworkInfo
	 */
	public void setDiseqcConfig(final DiSeqcConfig diseqc)
			throws InvalidParameterException {
		if (diseqc == null) {
			throw new InvalidParameterException(0,
					"NULL DiSeqcConfig object passed");
		}
		this.diseqcConfig = (DiSeqcConfigImpl) diseqc;
	}

	/**
	 * @see com.nds.epg.system.transportstream.NetworkInfo
	 */
	public int getNetworkInfoIndex() {
		return this.networkInfoIndex;
	}

	/**
	 * @see com.nds.epg.system.transportstream.NetworkInfo
	 */
	public void setNetworkInfoIndex(final int networkInfoIndex)
			throws InvalidParameterException {
		if (networkInfoIndex < 0) {
			throw new InvalidParameterException(0,
					"Invalid network Info Index passed");
		}
		this.networkInfoIndex = networkInfoIndex;
	}

	public TransportStreamList getClientNetworkTransportStreamList()
			throws TransportStreamException {
		return new TransportStreamListImpl(true, networkConfig.getNetworkId());
	}

	public void setNumberOfTransportStreamToScan(final int numOfTrasportStream)
			throws InvalidParameterException {
		if (numOfTrasportStream < 0) {
			throw new InvalidParameterException(0,
					"Invalid network Info Index passed");
		}
		this.numOfTrasportStream = numOfTrasportStream;
	}

	/**
	 * This is added to remove the warning - numOfTrasportStream field is not
	 * read locally
	 * 
	 * @return
	 */
	public int getNumberOfTransportStreamToScan() {
		return this.numOfTrasportStream;
	}
}
