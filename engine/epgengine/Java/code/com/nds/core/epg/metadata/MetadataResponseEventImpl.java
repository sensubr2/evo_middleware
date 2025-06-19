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
 *  Task/Module Name    :  com.nds.core.epg.metadata
 *  File Name           :  MetadataResponseEventImpl.java
 *  Author              :  Abhoy Goyal
 *  Originated          :
 *
 *
 ******************************************************************************/
package com.nds.core.epg.metadata;

import com.nds.core.FeatureNotSupportedException;
import com.nds.epg.metadata.MetadataDescriptorList;
import com.nds.epg.metadata.MetadataException;
import com.nds.epg.metadata.MetadataRequest;
import com.nds.epg.metadata.MetadataRequestStatus;
import com.nds.epg.metadata.MetadataResponseEvent;
import com.nds.epg.metadata.RequestInfo;

public class MetadataResponseEventImpl implements MetadataResponseEvent {

	private MetadataRequest requestor;
	private MetadataRequestStatus reqStatus;
	private MetadataDescriptorList mdDescriptorList;
	private long responseHandle;
	private int rmdResponseHandle;

	private int reqType;

	/**
	 * Parameterized constructor.
	 *
	 * @param requestor
	 *            Requestor for which this response belongs to.
	 * @param reqStatus
	 *            Request status event.
	 * @param respHandle
	 *            Response handle.
	 */
	protected MetadataResponseEventImpl(final MetadataRequest requestor,
			final MetadataRequestStatus reqStatus, final long respHandle, final int rmdResponseHandle, final int reqType) {
		this.responseHandle = respHandle;

		this.requestor = requestor;
		this.reqStatus = reqStatus;
		this.reqType = reqType;
		this.mdDescriptorList = null;
		this.rmdResponseHandle = rmdResponseHandle;
	}

	protected MetadataResponseEventImpl(final MetadataRequest requestor,
			final MetadataRequestStatus reqStatus,final int reqType, final MetadataDescriptorList list) {
		this.responseHandle = MetadataManagerImpl.INVALID_HANDLE;
		this.requestor = requestor;
		this.reqStatus = reqStatus;
		this.reqType = reqType;
		this.mdDescriptorList = list;
	}
	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.metadata.MetadataResponseEvent#getRequestor()
	 */
	public MetadataRequest getRequest() {
		return this.requestor;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.metadata.MetadataResponseEvent#getRequestStatus ()
	 */
	public MetadataRequestStatus getRequestStatus() {
		return this.reqStatus;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.metadata.MetadataResponseEvent#getDescriptorList()
	 */
	public MetadataDescriptorList getDescriptorList() {
//[FEATURE_RICH_METADATA_START] || [FEATURE_METADATA_IMAGE_CACHING_START]//
		if (FeatureNotSupportedException.featureEnabled) {
			if ((reqStatus.getStatus() == MetadataRequestStatus.SUCCESS)
					&& (mdDescriptorList == null)) {
				// Create the Metadata Descriptor list based on the number
				// returned
				// in the callback.
				if (reqType != RequestInfo.IMAGE_CONTENT_QUERY) {
					try {
						mdDescriptorList = new MetadataDescriptorListImpl(
								rmdResponseHandle, reqType, responseHandle);
					} catch (MetadataException e) {
						e.printStackTrace();
					}
				}
			}
			return this.mdDescriptorList;
		} else
//[FEATURE_RICH_METADATA_END] || [FEATURE_METADATA_IMAGE_CACHING_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_RICH_METADATA);
		}
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.metadata.MetadataResponseEvent#destroy()
	 */
	public void destroy() {
		if (this.reqType != RequestInfo.IMAGE_CONTENT_QUERY) {
//[FEATURE_RICH_METADATA_START]//
			if (this.responseHandle != MetadataManagerImpl.INVALID_HANDLE) {
				if(this.rmdResponseHandle != 0)
				{
					natDestroyResponse(this.rmdResponseHandle);
				}
				else
				{
					natDestroyResponse(this.responseHandle);
				}
				this.responseHandle = MetadataManagerImpl.INVALID_HANDLE;
			}
//[FEATURE_RICH_METADATA_END]//
		}
	}

	/* Native methods. */
//[FEATURE_RICH_METADATA_START]//
	private static native int natDestroyResponse(long responseHandle);
//[FEATURE_RICH_METADATA_END]//
}

