//[FEATURE_METADATA_IMAGE_CACHING_START]//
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
 *  Task/Module Name    :  com.nds.core.epg.metadata
 *  File Name           :  ImageContentRequestImpl.java
 *  Author              :  Ravikumara Siddappa
 *  Originated          :
 *
 ******************************************************************************/
package com.nds.core.epg.metadata;

import com.nds.epg.metadata.MetadataDescriptorList;
import com.nds.epg.metadata.MetadataException;
import com.nds.epg.metadata.MetadataRequest;
import com.nds.epg.metadata.MetadataRequestListener;
import com.nds.epg.metadata.MetadataRequestStatus;
import com.nds.epg.metadata.MetadataResponseEvent;
import com.nds.epg.metadata.ParamBag;
import com.nds.epg.metadata.RequestInfo;

public class ImageContentRequestImpl implements MetadataRequest {

	private RequestInfo reqInfo;

	private ParamBag paramBag;

	private MetadataRequestListener reqListener;

	private ImageContentRequestHandler handler;

	private long reqHndl;

	private boolean reqInProgress;

	protected ImageContentRequestImpl(final RequestInfo reqInfo, final ParamBag reqParamBag)
			throws MetadataException {
		reqHndl = MetadataManagerImpl.INVALID_HANDLE;
		this.reqInfo = reqInfo;
		this.paramBag = reqParamBag;
		this.reqListener = null;
		this.handler = new ImageContentRequestHandler();

		reqInProgress = false;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.metadata.MetadataRequest#updateRequestInfo(com.nds.epg
	 *      .content.metadata.RequestInfo)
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
	 *      content.metadata.ParamBag)
	 */
	public void updateParamBag(final ParamBag reqParamBag)
			throws IllegalArgumentException, MetadataException {
		if (reqParamBag == null) {
			throw new IllegalArgumentException();
		}
		// Check whether previous request is completed or not?
		if (this.reqInProgress == false) {
			this.paramBag = reqParamBag;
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
	public void registerMetadataRequestListener(
			final MetadataRequestListener reqListener)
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
		if (this.reqInProgress == true) {
			throw new MetadataException(MetadataException.REQUEST_IN_PROGRESS);
		}

		final int retVal = natSendImageContentRequest();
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

		this.reqInProgress = false;
		final int retVal = natCancelImageContentRequest();
		MetadataManagerImpl.throwMetadataExceptionFromReturnStatus(retVal);
	}
	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.metadata.MetadataRequest#destroy()
	 */
	public void destroy() throws MetadataException {
		if (this.reqHndl == MetadataManagerImpl.INVALID_HANDLE) {
			throw new MetadataException(MetadataException.FAILED, "Request handle Invalid");
		}
		final int retVal = natCancelImageContentRequest();
		MetadataManagerImpl.throwMetadataExceptionFromReturnStatus(retVal);

		this.reqHndl = MetadataManagerImpl.INVALID_HANDLE;
		this.reqInProgress = false;
	}

	private class ImageContentRequestHandler {
		public void requestStatus(final MetadataRequest requestor, byte status,
				final int errCode, final int errSource, final String errDesc, final int reqType,
				final int listSize) {
			MetadataResponseEvent responseEvent = null;
			MetadataDescriptorList list = null;

			if (status == MetadataRequestStatus.SUCCESS) {
				try {
					list = new MetadataDescriptorListImpl(
							((ImageContentRequestImpl) requestor).reqHndl,
							reqType, listSize);
				} catch (MetadataException e) {
					status = MetadataRequestStatus.FAILURE;
				}
			}
			// Create the error status object.
			final MetadataRequestStatus requestStatus = new MetadataRequestStatusImpl(
					status, errCode, errSource, errDesc);

			responseEvent = new MetadataResponseEventImpl(requestor,
					requestStatus, reqType, list);

			reqInProgress = false;

			if (reqListener != null) {
				reqListener.notifyMetadataResponse(responseEvent);
			}
		}

		protected ImageContentRequestHandler() {
			/* Default Constructor */
		}
	}

	/* Native functions. */

	private native int natSendImageContentRequest();

	private native int natCancelImageContentRequest();
}
//[FEATURE_METADATA_IMAGE_CACHING_END]//
