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
 *  Task/Module Name    :  com.nds.epg.system.transportstream			*
 *  File Name           :  NetworkInformationListImpl.java    	                *
 *  Author              :  Dipankar Dey                              		*
 *  Originated          :							*
 *                                                                             	*
 *  Description         :  Interface to deal with various other network service *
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

import java.util.NoSuchElementException;

import com.nds.core.epg.system.persistentstore.PersistentStoreManagerImpl;
import com.nds.core.util.ListImpl;
import com.nds.core.util.OperationNotSupportedException;
import com.nds.epg.system.persistentstore.PersistentStoreException;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.system.persistentstore.PersistentStoreManager;
import com.nds.epg.system.transportstream.NetworkInformation;
import com.nds.epg.system.transportstream.NetworkInformationList;

public class NetworkInformationListImpl extends ListImpl implements
		NetworkInformationList {

	private int nwInfoType = NetworkInformation.NETWORK_INFO_TYPE_SATELLITE;

	private int listSize;

	/**
	 * 
	 * @param clientId
	 */
	public NetworkInformationListImpl(final int nwInfoType)
			throws PersistentStoreException {
		this.listSize = ((PersistentStoreManagerImpl) PersistentStoreManager
				.getInstance()).getNumberOfNetworkInfoSettings(nwInfoType);
		this.nwInfoType = nwInfoType;
	}

	/**
	 * 
	 * @throws PersistentStoreException
	 */
	public NetworkInformationListImpl() throws PersistentStoreException {
		this.listSize = ((PersistentStoreManagerImpl) PersistentStoreManager
				.getInstance()).getNumberOfNetworkInfoSettings(nwInfoType);
	}

	public Object get(final int index) throws IndexOutOfBoundsException {
		if (index < 0 || index >= this.listSize) {
			throw new IndexOutOfBoundsException("Invalid Index");
		}

		return this.getNetworkInfo(index);
	}

	/**
	 * @see com.nds.epg.system.transportstream.NetworkInfoList
	 */
	public Object set(final int index, final Object object) {
		Object ret = object;
		if ((index < 0) || (index > this.size())) {
			throw new IndexOutOfBoundsException("Invalid Index");
		}
		if ((object instanceof NetworkInformation)
				&& (this.nwInfoType == ((NetworkInformationImpl) object).networkInfoType)) {
			try {
				((PersistentStoreManagerImpl) PersistentStoreManager
						.getInstance()).setNetworkInfoSettings(index,
						(NetworkInformation) object);
			} catch (PersistentStoreException e){
				ret = null;
			} catch (InvalidParameterException e){
                ret = null;
			}
		}
		return ret;
	}

	public int size() {
		return this.listSize;
	}

	public boolean contains(final Object object) {
		boolean ret = false;
		for (int index = 0; index < this.listSize; index++) {
			if (this.get(index) == object) {
				ret = true;
				break;
			}
		}

		return ret;
	}

	public boolean add(final Object object) {
		throw new OperationNotSupportedException(
				OperationNotSupportedException.OPERATION_NOT_SUPPORTED_ON_READ_ONLY_LIST,
				"add operation is not supported on read only list");
	}

	public void add(final int index, final Object object) {
		throw new OperationNotSupportedException(
				OperationNotSupportedException.OPERATION_NOT_SUPPORTED_ON_READ_ONLY_LIST,
				"add operation is not supported on read only list");
	}

	public Object remove(final int index) {
		throw new OperationNotSupportedException(
				OperationNotSupportedException.OPERATION_NOT_SUPPORTED_ON_READ_ONLY_LIST,
				"remove operation is not supported on read only list");
	}

	public boolean remove(final Object object) {
		throw new OperationNotSupportedException(
				OperationNotSupportedException.OPERATION_NOT_SUPPORTED_ON_READ_ONLY_LIST,
				"remove operation is not supported on read only list");
	}

	public boolean removeAll() {
		throw new OperationNotSupportedException(
				OperationNotSupportedException.OPERATION_NOT_SUPPORTED_ON_READ_ONLY_LIST,
				"removeAll operation is not supported on read only list");
	}

	public void destroy() {
	}

	/**
	 * 
	 * @param indexObj
	 * @return
	 * @throws NoSuchElementException
	 */
	private NetworkInformation getNetworkInfo(final int indexObj)
			throws NoSuchElementException {
		NetworkInformation networkInfo = null;
		try {
			networkInfo = ((PersistentStoreManagerImpl) PersistentStoreManager
					.getInstance()).getNetworkInfoSettings(this.nwInfoType,
					indexObj);
		} catch (PersistentStoreException e) {
			throw new NoSuchElementException(
					"elementAt: No such element in NetworkInformationList");
		}
		return networkInfo;
	}
}
