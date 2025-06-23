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
 *  File Name           :  NetworkConfigImpl.java  	                			*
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

import com.nds.core.epg.system.persistentstore.PersistentStoreManagerImpl;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.appbase.JNI;
import com.nds.epg.system.persistentstore.PersistentStoreException;
import com.nds.epg.system.persistentstore.PersistentStoreManager;
import com.nds.epg.system.transportstream.DeliveryDescriptor;
import com.nds.epg.system.transportstream.NetworkConfig;
import com.nds.epg.system.transportstream.TransportStream;
import com.nds.epg.system.transportstream.TransportStreamManager;

public class NetworkConfigImpl implements NetworkConfig {

	/**
	 * Stores the transport stream object
	 */
	private TransportStream transportStream = null;

	/**
	 * Stores the network name.
	 */
	private String networkName = null;

	/**
	 * Stores the network Id.
	 */
	private int networkId = JNI.ERROR;

	/**
	 * Stores the number of transport stream in the network.
	 */
	private int numOfTransportStream = JNI.ERROR;

	private int isHomeNw = JNI.FALSE;

	public NetworkConfigImpl(final TransportStream ts) {
		this.transportStream = ts;
		this.networkName = null;
		this.networkId = JNI.ERROR;
		this.numOfTransportStream = JNI.ERROR;
		this.isHomeNw = JNI.FALSE;
	}

	/**
	 * 
	 * @param networkId
	 * @param index
	 * @throws PersistentStoreException
	 * @throws InvalidParameterException
	 */
	public NetworkConfigImpl(final boolean readFromClient, final int networkId, final int index)
			throws PersistentStoreException, InvalidParameterException {
		int retValue = JNI.ERROR;
		NetworkConfig netConfig = null;

		if (readFromClient == true) {
			this.transportStream = ((TransportStreamManagerImpl) TransportStreamManager
					.getInstance()).constructEmptyTransportStream();
			retValue = natGetClientNetworkConfig(this.networkId, index, this);
			if (retValue != JNI.OK) {
				throw new InvalidParameterException(0,
						"Invalid transportStreamType");
			}

		} else {
			netConfig = ((PersistentStoreManagerImpl) (PersistentStoreManager
					.getInstance())).getNetworkConfigSettings(index);
			this.networkId = netConfig.getNetworkId();
			this.networkName = netConfig.getNetworkName();
			this.numOfTransportStream = netConfig.getNumberOfTransportStream();
			this.transportStream = ((NetworkConfigImpl) netConfig).transportStream;
			this.isHomeNw = netConfig.isHomeNetwork()?JNI.TRUE:JNI.FALSE;
		}
	}

	public NetworkConfigImpl(final boolean readFromClient, final String country, final int index)
			throws PersistentStoreException, IllegalArgumentException {
		int retValue = JNI.ERROR;

		if (country == null) {
			throw new NullPointerException();
		}

		if (readFromClient == true) {
			this.transportStream = ((TransportStreamManagerImpl) TransportStreamManager
					.getInstance()).constructEmptyTransportStream();
			retValue = natGetClientNetworkConfigByCountry(country, index, this);
			if (retValue != JNI.OK) {
				throw new IllegalArgumentException();
			}
		} else {
			throw new IllegalArgumentException();
		}
	}

	public NetworkConfigImpl() {
		this.transportStream = ((TransportStreamManagerImpl) TransportStreamManager
					.getInstance()).constructEmptyTransportStream();;
		this.networkName = null;
		this.networkId = JNI.ERROR;
		this.numOfTransportStream = JNI.ERROR;
		this.isHomeNw = JNI.FALSE;
	}

	/**
	 * @deprecated
	 * @see com.nds.epg.system.transportstream.NetworkConfig
	 */
	public DeliveryDescriptor getDeliveryDescriptor() {
		return transportStream.getDeliveryDescriptorEx();
	}

	/**
	 * @deprecated
	 * @see com.nds.epg.system.transportstream.NetworkConfig
	 */
	public void setDeliveryDescriptor(final DeliveryDescriptor descriptor)
			throws InvalidParameterException {
		transportStream.setDeliveryDescriptorEx(descriptor);
	}

	/**
	 * @see com.nds.epg.system.transportstream.NetworkConfig
	 */
	public TransportStream getTransportStream() {
		return this.transportStream;
	}

	/**
	 * @see com.nds.epg.system.transportstream.NetworkConfig
	 */
	public void setTransportStream(final TransportStream transportStream)
			throws InvalidParameterException {
		if (transportStream == null) {
			throw new InvalidParameterException(0,
					"NULL TransportStream object passed");
		}
		this.transportStream = transportStream;
	}

	/**
	 * @see com.nds.epg.system.transportstream.NetworkConfig
	 */
	public String getNetworkName() {
		return this.networkName;
	}

	/**
	 * @see com.nds.epg.system.transportstream.NetworkConfig
	 */
	public void setNetworkName(final String name) throws InvalidParameterException {
	}

	/**
	 * @see com.nds.epg.system.transportstream.NetworkConfig
	 */
	public int getNumberOfTransportStream() {
		return this.numOfTransportStream;
	}

	/**
	 * @see com.nds.epg.system.transportstream.NetworkConfig
	 */
	public void setNumberOfTransportStream(final int numTrasportStream)
			throws InvalidParameterException {
		if (numTrasportStream <= 0) {
			throw new InvalidParameterException(0,
					"Invalid number of TrasportStream");
		}
		this.numOfTransportStream = numTrasportStream;
	}

	/**
	 * @see com.nds.epg.system.transportstream.NetworkConfig
	 */
	public int getNetworkId() {
		return this.networkId;
	}

	/**
	 * @see com.nds.epg.system.transportstream.NetworkConfig
	 */
	public void setNetworkId(final int networkId) throws InvalidParameterException {
		if (networkId < 0) {
			throw new InvalidParameterException(0, "Invalid network id passed");
		}
		this.networkId = networkId;
	}

    public boolean isHomeNetwork() {
        boolean isHome = false;
        if (this.isHomeNw == JNI.TRUE)
        {
            isHome = true;
        }
        return isHome;
    }
	/**
	 * 
	 */
	private static native int natGetClientNetworkDeliveryDescriptorTypeEx(
			int networkId, int index);

	/**
	 * 
	 */
	private static native int natGetClientNetworkConfig(int networkId,
			int index, NetworkConfig networkConfig);

	private static native int natGetClientNetworkConfigByCountry(
			String country, int index, NetworkConfig networkConfig);

}
