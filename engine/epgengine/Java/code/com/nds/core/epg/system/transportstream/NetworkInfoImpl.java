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
import com.nds.epg.system.transportstream.NetworkInfo;
import com.nds.epg.system.transportstream.SatelliteNetworkInformation;

public class NetworkInfoImpl implements NetworkInfo {

	private SatelliteNetworkInformation satelliteNetworkInfo = null;

	/**
	 * 
	 * 
	 */
	public NetworkInfoImpl() {
		this.satelliteNetworkInfo = new SatelliteNetworkInformationImpl();
	}

	/**
	 * 
	 * @param lnbIndex
	 * @param lc
	 * @param nc
	 * @param dc
	 * @throws InvalidParameterException
	 */
	public NetworkInfoImpl(final int networkInfoIndex, final LNBConfig lc,
			final NetworkConfig nc, final DiSeqcConfig dc) throws InvalidParameterException {
		this.satelliteNetworkInfo = new SatelliteNetworkInformationImpl(
				networkInfoIndex, lc, nc, dc);
	}

	/**
	 * @see com.nds.epg.system.transportstream.NetworkInfo
	 */
	public LNBConfig getLNBConfig() {
		return this.satelliteNetworkInfo.getLNBConfig();
	}

	/**
	 * @see com.nds.epg.system.transportstream.NetworkInfo
	 */
	public void setLNBConfig(final LNBConfig config) throws InvalidParameterException {
		this.satelliteNetworkInfo.setLNBConfig(config);
	}

	/**
	 * @see com.nds.epg.system.transportstream.NetworkInfo
	 */
	public NetworkConfig getNetworkConfig() {
		return (this.satelliteNetworkInfo.getNetworkConfig());
	}

	/**
	 * @see com.nds.epg.system.transportstream.NetworkInfo
	 */
	public void setNetworkConfig(final NetworkConfig networkConfig)
			throws InvalidParameterException {
		this.satelliteNetworkInfo.setNetworkConfig(networkConfig);
	}

	/**
	 * @see com.nds.epg.system.transportstream.NetworkInfo
	 */
	public DiSeqcConfig getDiseqcConfig() {
		return this.satelliteNetworkInfo.getDiseqcConfig();
	}

	/**
	 * @see com.nds.epg.system.transportstream.NetworkInfo
	 */
	public void setDiseqcConfig(final DiSeqcConfig diseqc)
			throws InvalidParameterException {
		this.satelliteNetworkInfo.setDiseqcConfig(diseqc);
	}

	/**
	 * @see com.nds.epg.system.transportstream.NetworkInfo
	 */
	public int getNetworkInfoIndex() {
		return ((SatelliteNetworkInformationImpl) this.satelliteNetworkInfo)
				.getNetworkInfoIndex();
	}

	/**
	 * @see com.nds.epg.system.transportstream.NetworkInfo
	 */
	public void setNetworkInfoIndex(final int networkInfoIndex)
			throws InvalidParameterException {
		((SatelliteNetworkInformationImpl) this.satelliteNetworkInfo)
				.setNetworkInfoIndex(networkInfoIndex);
	}

	public void setSatelliteNetworkInfo(final SatelliteNetworkInformation satelliteNetworkInfo) {
		this.satelliteNetworkInfo = satelliteNetworkInfo;
	}
	
	public SatelliteNetworkInformation getSatelliteNetworkInfo() {
		return this.satelliteNetworkInfo;
	}
}
