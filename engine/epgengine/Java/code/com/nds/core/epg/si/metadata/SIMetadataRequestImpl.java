/****************************************************************************
 *  Copyright (c) 2012  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine
 *  Task/Module Name    :  com.nds.core.epg.si.metadata
 *  File Name           :  SIMetadataRequestImpl.java
 *  Author              :  Ravikumara Siddappa
 *  Originated          :
 *
 ******************************************************************************/
package com.nds.core.epg.si.metadata;

import java.util.Enumeration;
import java.util.Hashtable;

import com.nds.epg.si.event.DVBEventLocator;
import com.nds.epg.si.metadata.SIMetadataList;
import com.nds.epg.si.metadata.SIMetadataProvider;
import com.nds.epg.si.metadata.SIMetadataResponseEvent;
import com.nds.epg.si.metadata.SIMetadataRequestListener;
import com.nds.epg.si.metadata.SIMetadataRequest;
import com.nds.epg.appbase.JNI;
import com.nds.epg.si.metadata.SIMetadataException;

public class SIMetadataRequestImpl implements SIMetadataRequest {

	private Hashtable reqParams;

	private FilterData filter;

	private SIMetadataRequestListener listener;

	private SIMetadataRequestHandler handler;

	private int[] propetyArray;

	private long reqHandle;

	private int requestType;

	private boolean reqInProgress;

	protected SIMetadataRequestImpl() {
		/* Default Constructor */
	}
	
	/* constructor */
	protected SIMetadataRequestImpl(final int reqType, final Hashtable reqParams,
			final int[] property) throws IllegalArgumentException {
		this.reqParams = reqParams;
		this.listener = null;
		this.handler = null;
		this.reqHandle = SIMetadataProviderImpl.INVALID_HANDLE;
		this.filter = filterDataFromHashTable(reqParams);
		this.propetyArray = property;
		this.requestType = reqType;
		this.reqInProgress = false;
	}

	public void send() throws SIMetadataException {
		if (this.reqInProgress) {
			throw new SIMetadataException(
					SIMetadataException.REQUEST_IN_PROGRESS);
		}
		final int retVal = natSend();
		SIMetadataRequestImpl.throwSIMetadataExceptionFromReturnStatus(retVal);
		this.reqInProgress = true;
	}

	public void cancel() throws SIMetadataException {
		if (this.reqHandle == SIMetadataProviderImpl.INVALID_HANDLE) {
			throw new SIMetadataException(SIMetadataException.FAILED);
		}
		if (!this.reqInProgress) {
			throw new SIMetadataException(SIMetadataException.INVALID_OPERATION);
		}
		final int retVal = natCancel();
		SIMetadataRequestImpl.throwSIMetadataExceptionFromReturnStatus(retVal);
		
		this.reqInProgress = false;
	}

	public int getType() {
		return this.requestType;
	}

	public int[] getProperty() {
		return this.propetyArray;
	}

	public Hashtable getFilter() {
		return this.reqParams;
	}

	public void registerSIMetadataRequestListener(
			final SIMetadataRequestListener listener) throws IllegalArgumentException {
		if (listener == null) {
			throw new IllegalArgumentException();
		}
		this.handler = new SIMetadataRequestHandler();
		this.listener = listener;
	}

	private class SIMetadataRequestHandler {

		public void siMetadataResponse(final SIMetadataRequest requestor, final int status) {
			SIMetadataResponseEvent responseEvent = null;
			SIMetadataList metadataList = null;
			if (status == SIMetadataResponseEvent.SUCCESS) {
				metadataList = new SIMetadataListImpl(
						((SIMetadataRequestImpl) requestor).reqHandle,
						propetyArray.length, propetyArray);
			}
			responseEvent = new SIMetadataResponseEventImpl(requestor, status,
					metadataList);

			if (listener != null) {
				listener.notifySIMetadataResponse(responseEvent);
			}
			reqInProgress = false;
		}

		protected SIMetadataRequestHandler() {
			/* Default Constructor */
		}
	}

	private FilterData filterDataFromHashTable(final Hashtable table) {
		final int size = table.size();
		if (size == 0) {
			throw new IllegalArgumentException();
		}
		final FilterData data = new FilterData(size);
		final Enumeration keySet = table.keys();
		int count = 0;

		while (keySet.hasMoreElements()) {
			final Integer key = (Integer) keySet.nextElement();

			final Object value = table.get(key);
			if (isValidHashValue(key.intValue(), value)) {

				data.siFilterData[count] = value;
				data.siFilterType[count] = key.intValue();
			} else {
				throw new IllegalArgumentException();
			}

			count++;
		}
		return data;
	}

	private class FilterData {
		public Object[] siFilterData;

		public int[] siFilterType;

		public FilterData(final int numOfDataElements) {
			siFilterType = new int[numOfDataElements];
			siFilterData = new Object[numOfDataElements];
		}
	}

	protected static void throwSIMetadataExceptionFromReturnStatus(final int retVal)
			throws SIMetadataException {
		switch (retVal) {
		case JNI.OK:
			break;

		case SIMetadataException.INVALID_OPERATION:
		case SIMetadataException.MEMORY_UNAVAILABLE:
		case SIMetadataException.REQUEST_IN_PROGRESS:

			throw new SIMetadataException(retVal);
		case SIMetadataException.FAILED:
		default:
			throw new SIMetadataException(SIMetadataException.FAILED);
		}
	}

	private boolean isValidHashValue(final int key, final Object value) {

		boolean ret = false;
		switch (key) {
		case SIMetadataProvider.SI_METADATA_FILTER_LOCATOR:
			if (value instanceof DVBEventLocator) {
				ret = true;
			}
			break;
		case SIMetadataProvider.SI_METADATA_FILTER_DURATION:
		case SIMetadataProvider.SI_METADATA_FILTER_START_TIME:
			if (value instanceof Integer) {
				ret = true;
			}
			break;
		default:
			break;
		}
		return ret;
	}

	/* Native methods */
	private native int natSend();

	private native int natCancel();
}
