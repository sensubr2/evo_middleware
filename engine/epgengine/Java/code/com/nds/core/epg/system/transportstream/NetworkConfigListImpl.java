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
 *  File Name           :  NetworkConfigListImpl.java                  			*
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
 *  $Revision:   1.1  $$Author:   surendras  $$Date:   Mar 16 2007 18:16:14  $ 	*
 *                                                                             	*
 ****************************************************************************** */
package com.nds.core.epg.system.transportstream;

import java.util.NoSuchElementException;

import com.nds.core.epg.appbase.ListIteratorImpl;
import com.nds.core.epg.system.persistentstore.PersistentStoreManagerImpl;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.appbase.JNI;
import com.nds.epg.system.persistentstore.PersistentStoreException;
import com.nds.epg.system.persistentstore.PersistentStoreManager;
import com.nds.epg.system.transportstream.NetworkConfig;
import com.nds.epg.system.transportstream.NetworkConfigList;

/**
 * <p>
 * NetworkConfigListImpl provides an interface to iterate through the list of
 * NetworkConfigList Configurations
 * </p>
 */
public class NetworkConfigListImpl extends ListIteratorImpl implements
		NetworkConfigList {

	/* To read the data from client configuration based selected country */
	private String country = null;

	/**
	 * Flag to read the data from client configuration.
	 */
	private boolean clientConfigReadFlag = false;

	/* To get network config list based on the country */
	public NetworkConfigListImpl(boolean clientConfigReadFlag, String country) {
		this.clientConfigReadFlag = clientConfigReadFlag;
		this.country = country;

		final int numOfNetworkConfig = natGetClientNetworkConfigListSizeByCountry(country);

		if (numOfNetworkConfig > 0) {
			for (int index = 0; index < numOfNetworkConfig; index++) {
				this.add(new Integer(index));
			}
			setCurrentIndex(0);
		} else {
			throw new IllegalArgumentException();
		}
	}

	/**
	 * 
	 * @param clientId
	 */
	public NetworkConfigListImpl(boolean clientConfigReadFlag) {
		this.clientConfigReadFlag = clientConfigReadFlag;
		int numOfNetworkConfig = 0;

		numOfNetworkConfig = natGetClientNetworkConfigListSize();

		if (numOfNetworkConfig > 0)
		{
			for (int index = 0; index < numOfNetworkConfig; index++) {
				this.add(new Integer(index));
			}
			setCurrentIndex(0);
		}
	}

	/**
	 * 
	 * @throws PersistentStoreException
	 */
	public NetworkConfigListImpl() throws PersistentStoreException {
		this.clientConfigReadFlag = false;
		final int numOfNetworkConfig = ((PersistentStoreManagerImpl) PersistentStoreManager
				.getInstance()).getNumberOfNetworkConfigSettings();
		
		if (numOfNetworkConfig > 0)
		{
			for (int index = 0; index < numOfNetworkConfig; index++) {
				this.add(new Integer(index));
			}
			setCurrentIndex(0);
		}
	}

	/**
	 * @see com.nds.epg.system.transportstream.NetworkConfigList
	 */
	public Object elementAt(int idx) throws IndexOutOfBoundsException,
			NoSuchElementException {
		final Integer indexObj = (Integer) super.elementAt(idx);
		return this.networkConfig(indexObj);
	}

	/**
	 * @see com.nds.epg.system.transportstream.NetworkConfigList
	 */
	public Object next() throws java.util.NoSuchElementException {
		final Integer indexObj = (Integer) super.next();
		return this.networkConfig(indexObj);
	}

	/**
	 * @see com.nds.epg.system.transportstream.NetworkConfigList
	 */
	public Object previous() throws java.util.NoSuchElementException {
		final Integer indexObj = (Integer) super.previous();
		return this.networkConfig(indexObj);
	}

	/**
	 * @see com.nds.epg.system.transportstream.NetworkConfigList
	 */
	public Object getCurrentElement() throws IndexOutOfBoundsException,
			NoSuchElementException {
		final Integer indexObj = (Integer) super.getCurrentElement();
		return this.networkConfig(indexObj);
	}

	/**
	 * 
	 * @param indexObj
	 * @return
	 * @throws NoSuchElementException
	 */
	private NetworkConfig networkConfig(Integer indexObj)
			throws NoSuchElementException {
		NetworkConfig networkConfig = null;

		try {
			if (this.country != null) {
				networkConfig = new NetworkConfigImpl(
						this.clientConfigReadFlag, this.country, indexObj
								.intValue());
			} else {
				networkConfig = new NetworkConfigImpl(
						this.clientConfigReadFlag, JNI.ERROR, indexObj
								.intValue());
			}
		} catch (PersistentStoreException e) {
			throw new NoSuchElementException();
		} catch (InvalidParameterException e) {
			throw new NoSuchElementException();
		}

		return networkConfig;
	}

	/**
	 * 
	 * @return
	 */
	 private static native int natGetClientNetworkConfigListSize();
	 
	 private static native int natGetClientNetworkConfigListSizeByCountry(
			String country);

}
