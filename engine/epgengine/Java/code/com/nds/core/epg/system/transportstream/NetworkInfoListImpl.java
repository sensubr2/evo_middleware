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
 *  File Name           :  NetworkInfoListImpl.java                     		*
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

import java.util.NoSuchElementException;

import com.nds.core.epg.appbase.ListIteratorImpl;
import com.nds.core.util.ListIterator;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.system.persistentstore.PersistentStoreException;
import com.nds.epg.system.transportstream.NetworkInfo;
import com.nds.epg.system.transportstream.NetworkInfoList;
import com.nds.epg.system.transportstream.SatelliteNetworkInformation;

/**
 * <p>
 * NetworkInfoListImpl provides an interface to iterate through the list of
 * NetworkInfo Configurations
 * </p>
 */
public class NetworkInfoListImpl extends ListIteratorImpl implements
		NetworkInfoList {

	private NetworkInformationListImpl networkInformationList = null;

	private ListIterator listIterator = null;

	/**
	 * 
	 * @param clientId
	 */
	public NetworkInfoListImpl(final int nwInfoType) throws PersistentStoreException {
		this.networkInformationList = new NetworkInformationListImpl(nwInfoType);
		this.listIterator = this.networkInformationList.listIterator();
	}

	/**
	 * 
	 * @throws PersistentStoreException
	 */
	public NetworkInfoListImpl() throws PersistentStoreException {
		this.networkInformationList = new NetworkInformationListImpl();
		this.listIterator = this.networkInformationList.listIterator();
	}

	/**
	 * @see com.nds.epg.system.transportstream.NetworkInfoList
	 */
	public Object elementAt(final int idx) throws IndexOutOfBoundsException,
			NoSuchElementException {
		return getNetworkInfo(this.networkInformationList.get(idx));
	}

	/**
	 * @see com.nds.epg.system.transportstream.NetworkInfoList
	 */
	public Object next() throws java.util.NoSuchElementException {
		return getNetworkInfo(this.listIterator.next());
	}

	/**
	 * @see com.nds.epg.system.transportstream.NetworkInfoList
	 */
	public Object previous() throws java.util.NoSuchElementException {
		return getNetworkInfo(this.listIterator.previous());
	}

	/**
	 * @see com.nds.epg.system.transportstream.NetworkInfoList
	 */
	public Object getCurrentElement() throws IndexOutOfBoundsException,
			NoSuchElementException {
		return getNetworkInfo(this.networkInformationList.get(this.listIterator
				.getCurrentIndex()));
	}

	/**
	 * @see com.nds.epg.system.transportstream.NetworkInfoList
	 */
	public void setNetworkInfo(final NetworkInfo networkInfo, final int slotNum)
			throws InvalidParameterException, PersistentStoreException {
		this.networkInformationList.set(slotNum,
				((NetworkInfoImpl) networkInfo).getSatelliteNetworkInfo());
	}

	/** ************** Override all the API of ListIterator ************** */
	public boolean hasNext() {
		return this.listIterator.hasNext();
	}

	public void add(final Object obj) throws UnsupportedOperationException,
			IllegalStateException {
		this.networkInformationList.add(obj);
	}

	public void remove() throws UnsupportedOperationException,
			IllegalStateException {
		this.networkInformationList.removeAll();
	}

	public boolean hasMoreElements() {
		return this.hasNext();
	}

	// implementation of interface methods.
	public boolean hasPrevious() {
		return this.listIterator.hasPrevious();
	}

	public int getCurrentIndex() {
		return this.listIterator.getCurrentIndex();
	}

	// implementation of interface methods.
	public void setCurrentIndex(final int index) throws IndexOutOfBoundsException {
		if (index < 0 || index >= this.size()) {
			throw new IndexOutOfBoundsException();
		}
		this.listIterator = this.networkInformationList.listIterator(index);
	}

	// implementation of interface methods.
	public int size() {
		return this.networkInformationList.size();
	}

	// implementation of interface methods.
	public boolean isEmpty() {
		return this.networkInformationList.isEmpty();
	}

	/** ******************************* END ************************************* */

	/**
	 * 
	 * @param indexObj
	 * @return
	 * @throws NoSuchElementException
	 */
	private NetworkInfo getNetworkInfo(final Object obj)
			throws NoSuchElementException {
		final NetworkInfoImpl info = new NetworkInfoImpl();
		info.setSatelliteNetworkInfo((SatelliteNetworkInformation) obj);

		return info;
	}
}
