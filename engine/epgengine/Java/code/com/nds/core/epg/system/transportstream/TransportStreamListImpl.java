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
 *  File Name           :  TransportStreamListImpl.java                     	*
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
 *  $Revision:   1.3  $$Author:   ramarajb  $$Date:   24 Nov 2006 02:12:28  $ 	*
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
import com.nds.epg.system.transportstream.DVBDeliveryDescriptor;
import com.nds.epg.system.transportstream.DeliveryDescriptor;
import com.nds.epg.system.transportstream.FrontEndParam;
import com.nds.epg.system.transportstream.FrontEndType;
import com.nds.epg.system.transportstream.SatelliteFrontEndParam;
import com.nds.epg.system.transportstream.TransportStream;
import com.nds.epg.system.transportstream.TransportStreamException;
import com.nds.epg.system.transportstream.TransportStreamList;
import com.nds.epg.system.transportstream.TransportStreamFilter;
import com.nds.epg.system.transportstream.TransportStreamManager;

/**
 * <p>
 * TransportStreamList interface
 * </p>
 * class for handling list of TransportStreams (for storing Entry point values)
 */
public class TransportStreamListImpl extends ListIteratorImpl implements
		TransportStreamList {

	/**
	 * Object of the class TransportStreamFilter to cache the filter data .
	 * @see  com.nds.epg.system.transportstream TransportStreamFilter
	 */
	private TransportStreamFilter tsFilterObj = null;

	/**
	 * Network id of the TransportStreamList.
	 */
	private int networkId = JNI.ERROR;

	/**
	 * Flag to Read the data from client configuration.
	 */
	private boolean readFromTheClient = false;

	/**
	 * @see com.nds.epg.system.transportstream.TransportStreamList
	 */
	public TransportStreamListImpl(boolean readFromTheClient, int networkId)
			throws TransportStreamException {
		this.networkId = networkId;
		this.readFromTheClient = readFromTheClient;
		final int size = natGetClientNetworkTransportStreamListSize(networkId);
		if (size < JNI.OK) {
			throw new TransportStreamException(0, "Invalid Size");
		}
		for (int index = 0; index < size; index++) {
			this.add(new Integer(index));
		}
		setCurrentIndex(0);
	}

	/**
	 *
	 * @throws PersistentStoreException
	 */
	public TransportStreamListImpl() throws PersistentStoreException {
		this.networkId = JNI.ERROR;
		final int numberOfTransportStream = ((PersistentStoreManagerImpl) PersistentStoreManager
				.getInstance()).getNumberOfTransportStream();
		for (int index = 0; index < numberOfTransportStream; index++) {
			this.add(new Integer(index));
		}
		setCurrentIndex(0);
	}

	/**
	 * This will cache the Transport Stream Filter Data and also fetch the No. of TS based on filters
	 * @throws IllegalArgumentException
	 *             - If input are invalid
	 * @throws TransportStreamException 
	 *             - If Transport Stream Data are invalid(Ex- size of TS)
	 */
	public TransportStreamListImpl(TransportStreamFilter tsFilter) throws TransportStreamException {
		tsFilterObj = tsFilter;
		final int numberOfTransportStream = natGetFilteredTransportStreamListSize(tsFilter);
		if (numberOfTransportStream < JNI.OK) {
			throw new TransportStreamException(0, "Invalid Size");
		}
		for (int index = 0; index < numberOfTransportStream; index++) {
			this.add(new Integer(index));
		}
		setCurrentIndex(0);
	}

	/**
	 * @see com.nds.epg.system.transportstream.TransportStreamList
	 */
	public Object elementAt(int idx) throws IndexOutOfBoundsException,
			NoSuchElementException {
		final Integer indexObj = (Integer) super.elementAt(idx);
		return this.getTransportStream(indexObj);
	}

	/**
	 * @see com.nds.epg.system.transportstream.TransportStreamList
	 */
	public Object next() throws java.util.NoSuchElementException {
		final Integer indexObj = (Integer) super.next();
		return this.getTransportStream(indexObj);
	}

	/**
	 * @see com.nds.epg.system.transportstream.TransportStreamList
	 */
	public Object previous() throws java.util.NoSuchElementException {
		final Integer indexObj = (Integer) super.previous();
		return this.getTransportStream(indexObj);
	}

	/**
	 * @see com.nds.epg.system.transportstream.TransportStreamList
	 */
	public Object getCurrentElement() throws NoSuchElementException {
		final Integer indexObj = (Integer) super.getCurrentElement();
		return this.getTransportStream(indexObj);
	}

	/**
	 *
	 * @param indexObj
	 * @param networkId
	 * @return
	 * @throws PersistentStoreException
	 * @throws InvalidParameterException
	 */
	private TransportStream getClientTransportStream(Integer indexObj)
			throws InvalidParameterException {
		TransportStreamImpl tsObj = null;
		int retValue = JNI.ERROR;
		final int index = indexObj.intValue();

		tsObj = new TransportStreamImpl(index);
		final int type = ((PersistentStoreManagerImpl) PersistentStoreManager
				.getInstance()).getEntryType();

		switch (type) {
		case TransportStream.TS_TYPE_SATELLITE:
			tsObj.setDeliveryDescriptor(new SatelliteDeliveryDescriptorImpl());
			break;

		case TransportStream.TS_TYPE_CABLE:
			tsObj.setDeliveryDescriptor(new CableDeliveryDescriptorImpl());
			break;

		default:
			break;
		}
		retValue = natGetClientNetworkTransportStream(this.networkId, index,
				tsObj);
		if (retValue < JNI.OK) {
			throw new InvalidParameterException(0,
					"Invalid Transport Stream read");
		}

		return tsObj;
	}

	/*
	 *
	 * @param indexObj
	 * @return
	 */
	private TransportStream getTransportStream(Integer indexObj) {
		TransportStream tsObj = null;

		/* Continue to Fetching the TransportStream in old way without TS Filtering. Hence tsFilterObj null check added */	
		if (tsFilterObj == null) {
			final int frontEndType = ((TransportStreamManagerImpl) (TransportStreamManager
					.getInstance())).getFrontEndType();
			try {
				if (this.readFromTheClient == true) {
					tsObj = getClientTransportStream(indexObj);
				} else {
					tsObj = ((PersistentStoreManagerImpl) PersistentStoreManager
							.getInstance()).getTransportStream(indexObj.intValue(),
							TransportStreamManager.ENTRY_POINT_LIST_SRC_NVRAM,
							frontEndType);
				}
			} catch (PersistentStoreException e) {
				throw new NoSuchElementException(
						"elementAt: No Such Element in TransportStreamList");
			} catch (InvalidParameterException e) {
				throw new IndexOutOfBoundsException(
						"elementAt: Index out of bounds ");
			}
		} else {
			/* Retrieve the transport stream Data based on the TS Filter object */
			try {
				tsObj = getFilteredTransportStream(indexObj.intValue());
			}catch (InvalidParameterException e) {
				throw new IndexOutOfBoundsException(
				"elementAt: Index out of bounds ");
			}
		}
		return tsObj;
	}
	
	private TransportStream getFilteredTransportStream(
			final int index)
			throws InvalidParameterException {
		TransportStreamImpl TSObj = null;
		DeliveryDescriptor deliveryDesc = null;

		switch (tsFilterObj.getFrontEndType()) {

		case FrontEndType.SATELLITE:
			deliveryDesc = new SatelliteDeliveryDescriptorImpl();
			break;

		case FrontEndType.CABLE:
			deliveryDesc = new CableDeliveryDescriptorImpl();
			break;

		case FrontEndType.IP:
			try {
				deliveryDesc = new IPDeliveryDescriptorImpl(index);
			} catch (PersistentStoreException e) {
				throw new NoSuchElementException(
						"No Such Element in TransportStreamList");
			}
			break;

		case FrontEndType.TERRESTRIAL:
			int deliveryTag = natGetDeliveryTagAtIndex(index);
			  
			if (deliveryTag == TransportStream.TS_TYPE_TERRESTRIAL) {
				deliveryDesc = new TerrestrialDeliveryDescriptorImpl();
			} else if (deliveryTag == TransportStream.TS_TYPE_TERRESTRIAL_2) {
				deliveryDesc = new Terrestrial2DeliveryDescriptorImpl();
			}
			break;

		default:
			throw new InvalidParameterException(0,
					"Invalid transportStreamType");
		}
		TSObj = new TransportStreamImpl(index);

		TSObj.setDeliveryDescriptorEx(deliveryDesc);

		if (natGetFilteredTransportStream(index, tsFilterObj,TSObj) != JNI.OK) {
			throw new NoSuchElementException("Invalid Transport Stream Data ");
		}

		return TSObj;
	}

	/* Native Function */
	 private static native int natGetClientNetworkTransportStreamListSize(
			int networkId);

	 private static native int natGetClientNetworkTransportStream(
			int networkId, int tsIndex, TransportStreamImpl TSObj);

	 private static native int natGetClientNetworkDeliveryDescriptor(
			int networkId, int tsIndex, DVBDeliveryDescriptor deliveryDesc);

	 private static native int natGetClientNetworkDeliveryDescriptorType(
			int networkId, int tsIndex);

	 private static native int natGetFilteredTransportStreamListSize(TransportStreamFilter tsFilter);

	 private static native int natGetFilteredTransportStream(int index,
				TransportStreamFilter tsFiltObj,TransportStreamImpl TSObj ) ;

	 private static native int natGetDeliveryTagAtIndex(int index);
}
