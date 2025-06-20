//[FEATURE_RICH_METADATA_START]//
/****************************************************************************
 *  Copyright (c) 2011  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine
 *  Task/Module Name    :  com.nds.epg.metadata
 *  File Name           :  MetadataRequestImpl.java
 *  Author              :  Abhoy Goyal
 *  Originated          :
 ******************************************************************************/
package com.nds.core.epg.metadata;

import com.nds.epg.metadata.MetadataException;
import com.nds.epg.metadata.MetadataRequest;
import com.nds.epg.metadata.MetadataRequestListener;
import com.nds.epg.metadata.MetadataRequestStatus;
import com.nds.epg.metadata.MetadataResponseEvent;
import com.nds.epg.metadata.ParamBag;
import com.nds.epg.metadata.RequestInfo;

public class MetadataRequestImpl implements MetadataRequest {

	private RequestInfo reqInfo;
	private ParamBag paramBag;
	private MetadataRequestListener reqListener;
	private MetadataRequestHandler handler;
	private long reqHndl;
	private boolean reqInProgress;

	/**
	 * Parameterized constructor.
	 *
	 * @param reqInfo
	 *            Request Info.
	 * @param reqParamBag
	 *            Request param bag.
	 */
	protected MetadataRequestImpl(final RequestInfo reqInfo, final ParamBag reqParamBag)
			throws MetadataException {
		reqHndl = MetadataManagerImpl.INVALID_HANDLE;
		this.reqInfo = reqInfo;
		this.paramBag = reqParamBag;
		this.reqListener = null;
		this.handler = new MetadataRequestHandler();
		// 1. Create the request handle.
		int retVal = natCreateMetadataRequest();
		MetadataManagerImpl.throwMetadataExceptionFromReturnStatus(retVal);
		// 2. Configure the created request with the request type and the
		// dataset handle.
		retVal = natConfigureRequest(reqInfo.getRequestType());
		MetadataManagerImpl.throwMetadataExceptionFromReturnStatus(retVal);
		reqInProgress = false;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.metadata.MetadataRequest#updateRequestInfo(com.nds.epg
	 * .content.metadata.RequestInfo)
	 */
	public void updateRequestInfo(final RequestInfo reqInfo)
			throws IllegalArgumentException, MetadataException {
		if (reqInfo == null) {
			throw new IllegalArgumentException();
		}

		// Request type should be the same as stored previously while creating
		// this object.
		if ((this.reqInfo.getRequestType() != reqInfo.getRequestType())) {
			throw new MetadataException(MetadataException.INVALID_PARAMETER);
		}

		// Check whether previous request is completed or not?
		if (this.reqInProgress == false) {
			this.reqInfo = reqInfo;
		} else {
			throw new MetadataException(MetadataException.REQUEST_IN_PROGRESS);
		}
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.metadata.MetadataRequest#getRequestInfo()
	 */
	public RequestInfo getRequestInfo() {
		return this.reqInfo;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.metadata.MetadataRequest#updateParamBag(com.nds.epg.
	 * content.metadata.ParamBag)
	 */
	public void updateParamBag(final ParamBag reqParamBag)
			throws IllegalArgumentException, MetadataException {
		if (reqParamBag == null) {
			throw new IllegalArgumentException();
		}
		// Check whether previous request is completed or not?
		if (this.reqInProgress == false) {
			this.paramBag = reqParamBag;

			// Reconfigure the request.
			final int retVal = natConfigureRequest(reqInfo.getRequestType());
			MetadataManagerImpl.throwMetadataExceptionFromReturnStatus(retVal);
		} else {
			throw new MetadataException(MetadataException.REQUEST_IN_PROGRESS);
		}
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.metadata.MetadataRequest#getParamBag()
	 */
	public ParamBag getParamBag() {
		return this.paramBag;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.metadata.MetadataRequest#registerMetadataRequestListener(com.nds.epg.metadata
	 *      .MetadataRequestListener)
	 */
	public void registerMetadataRequestListener(final MetadataRequestListener reqListener)
			throws IllegalArgumentException {
		if (reqListener == null) {
			throw new IllegalArgumentException();
		}
		this.reqListener = reqListener;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.metadata.MetadataRequest#send()
	 */
	public void send() throws MetadataException {
		if (this.reqHndl == MetadataManagerImpl.INVALID_HANDLE) {
			throw new MetadataException(MetadataException.FAILED,
					"Request handle Invalid");
		}
		if (this.reqInProgress == true) {
			throw new MetadataException(MetadataException.REQUEST_IN_PROGRESS);
		}

		final int retVal = natSend();
		MetadataManagerImpl.throwMetadataExceptionFromReturnStatus(retVal);

		// Update the flag indicating that the request is in progress.
		this.reqInProgress = true;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.metadata.MetadataRequest#cancel()
	 */
	public void cancel() throws MetadataException {
		if (this.reqHndl == MetadataManagerImpl.INVALID_HANDLE) {
			throw new MetadataException(MetadataException.FAILED,
					"Request handle Invalid");
		}

		if (this.reqInProgress == false) {
			// Request already cancelled or completed, hence throw exception to
			// application.
			throw new MetadataException(MetadataException.INVALID_OPERATION);
		}

		final int retVal = natCancel();
		MetadataManagerImpl.throwMetadataExceptionFromReturnStatus(retVal);

		this.reqInProgress = false;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.metadata.MetadataRequest#destroy()
	 */
	public void destroy() throws MetadataException {
		if (this.reqHndl == MetadataManagerImpl.INVALID_HANDLE) {
			throw new MetadataException(MetadataException.FAILED,
					"Request handle Invalid");
		}

		final int retVal = natDestroy();
		MetadataManagerImpl.throwMetadataExceptionFromReturnStatus(retVal);

		this.reqHndl = MetadataManagerImpl.INVALID_HANDLE;
	}

	private class MetadataRequestHandler {

		public void requestStatus(final MetadataRequest requestor, final byte status,
				final int errCode, final int errSource, final String errDesc, final int reqType,
				final int rmdResponseHandle, final long respHandle) {

			MetadataResponseEvent statusEvent = null;

			// Create the error status object.
			final MetadataRequestStatus errorStatus = new MetadataRequestStatusImpl(
					status, errCode, errSource, errDesc);

			statusEvent = new MetadataResponseEventImpl(requestor, errorStatus,
					respHandle, rmdResponseHandle, reqType);

			// Update the request completed flag.
			reqInProgress = false;

			if (reqListener != null) {
				reqListener.notifyMetadataResponse(statusEvent);
			}
		}

		protected MetadataRequestHandler() {
			/* Default Constructor */
		}
	}

	/* Native functions. */
	private native int natConfigureRequest(int requestType);

	private native int natCreateMetadataRequest();

	private native int natSend();

	private native int natDestroy();

	private native int natCancel();
}
//[FEATURE_RICH_METADATA_END]//
