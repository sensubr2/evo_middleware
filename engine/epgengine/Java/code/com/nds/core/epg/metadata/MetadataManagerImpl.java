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
 *  File Name           :  MetadataManagerImpl.java
 *  Author              :  Abhoy Goyal
 *  Originated          :
 *
 ******************************************************************************/
package com.nds.core.epg.metadata;

import com.nds.core.FeatureNotSupportedException;
import com.nds.epg.appbase.JNI;
//[FEATURE_METADATA_IMAGE_CACHING_START]//
import com.nds.epg.metadata.ImagePropertyID;
//[FEATURE_METADATA_IMAGE_CACHING_END]//
import com.nds.epg.metadata.MetadataDatabaseRequestListener;
import com.nds.epg.metadata.MetadataDescriptorList;
import com.nds.epg.metadata.MetadataException;
import com.nds.epg.metadata.MetadataManager;
import com.nds.epg.metadata.MetadataRequest;
import com.nds.epg.metadata.ParamBag;
import com.nds.epg.metadata.RequestInfo;

public class MetadataManagerImpl extends MetadataManager {

//[FEATURE_VOD_PHASE3_START]//
	MetadataDatabaseRequest metadataDatabseRequest = null;
//[FEATURE_VOD_PHASE3_END]//
	
	public static final long INVALID_HANDLE = 0xFFFFFFFF;

	public static final int RICH_METADATA_PROPERTY = 0x1;

	public static final int IMAGE_CONTENT_PROPERTY = 0x2;

	public MetadataManagerImpl() {
//[FEATURE_VOD_PHASE3_START]//
		metadataDatabseRequest = new MetadataDatabaseRequest();
//[FEATURE_VOD_PHASE3_END]//
	}
	
	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.metadata.MetadataManager#createRequestInfo()
	 */
	public RequestInfo createRequestInfo() {
//[FEATURE_METADATA_IMAGE_CACHING_START] || [FEATURE_RICH_METADATA_START]//
		if (FeatureNotSupportedException.featureEnabled) {
			return new RequestInfoImpl();
		} else 
//[FEATURE_METADATA_IMAGE_CACHING_END] || [FEATURE_RICH_METADATA_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_RICH_METADATA);
		}
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.metadata.MetadataManager#createParamBag(int[])
	 */
	public ParamBag createParamBag(final int[] params)
			throws IllegalArgumentException, MetadataException {
//[FEATURE_METADATA_IMAGE_CACHING_START] || [FEATURE_RICH_METADATA_START]//
		if (FeatureNotSupportedException.featureEnabled) {
			return new ParamBagImpl(params);
		} else 
//[FEATURE_METADATA_IMAGE_CACHING_END] || [FEATURE_RICH_METADATA_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_RICH_METADATA);
		}
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.metadata.MetadataManager#createParamBag(int[],
	 *      java.lang.String[])
	 */
	public ParamBag createParamBag(final int[] intParams,
			final String[] strParams) throws IllegalArgumentException,
			MetadataException {
//[FEATURE_RICH_METADATA_START]//
		if (FeatureNotSupportedException.featureEnabled) {
			return new ParamBagImpl(intParams, strParams);
		} else 
//[FEATURE_RICH_METADATA_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_RICH_METADATA);
		}
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.metadata.MetadataManager#createParamBag(java.lang.String[])
	 */
	public ParamBag createParamBag(final String[] strParams)
			throws IllegalArgumentException, MetadataException {
//[FEATURE_RICH_METADATA_START]//
		if (FeatureNotSupportedException.featureEnabled) {
			return new ParamBagImpl(strParams);
		} else 
//[FEATURE_RICH_METADATA_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_RICH_METADATA);
		}
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.metadata.MetadataManager#createMetadataRequest(com
	 *      .nds.epg.content.metadata.RequestInfo,
	 *      com.nds.epg.metadata.ParamBag)
	 */
	public MetadataRequest createMetadataRequest(final RequestInfo reqInfo,
			final ParamBag reqParamBag) throws IllegalArgumentException,
			MetadataException {
		if ((reqInfo == null) || (reqParamBag == null)) {
			throw new IllegalArgumentException();
		}

		if (reqInfo.getRequestType() == RequestInfo.IMAGE_CONTENT_QUERY) {
//[FEATURE_METADATA_IMAGE_CACHING_START]//
			if (FeatureNotSupportedException.featureEnabled) {
				return new ImageContentRequestImpl(reqInfo, reqParamBag);
			} else
//[FEATURE_METADATA_IMAGE_CACHING_END]//
			{
				throw new FeatureNotSupportedException(
						FeatureNotSupportedException.FEATURE_METADATA_IMAGE_CACHING);
			}
		} else {
//[FEATURE_RICH_METADATA_START]//
			if (FeatureNotSupportedException.featureEnabled) {
				return new MetadataRequestImpl(reqInfo, reqParamBag);
			} else
//[FEATURE_RICH_METADATA_END]//
			{
				throw new FeatureNotSupportedException(
						FeatureNotSupportedException.FEATURE_RICH_METADATA);
			}
		}
	}

//[FEATURE_METADATA_IMAGE_CACHING_START] || [FEATURE_RICH_METADATA_START]//
	/*
	 * Method to throw the appropriate MetadataException corresponding to the
	 * return status returned from the native.
	 */
	protected static void throwMetadataExceptionFromReturnStatus(
			final int retVal) throws MetadataException {
		switch (retVal) {
		case JNI.OK:
			break;
		case MetadataException.INVALID_PARAMETER:
		case MetadataException.OPERATION_NOT_SUPPORTED:
		case MetadataException.REQUEST_IN_PROGRESS:
		case MetadataException.MEMORY_UNAVAILABLE:
		case MetadataException.INVALID_OPERATION:
			throw new MetadataException(retVal);
		case MetadataException.FAILED:
		default:
			throw new MetadataException(MetadataException.FAILED);
		}
	}
//[FEATURE_METADATA_IMAGE_CACHING_END] || [FEATURE_RICH_METADATA_END]//

	public int getDatabaseLoadStatus(final int contentType, final int propertyID)
			throws IllegalArgumentException, MetadataException {
//[FEATURE_METADATA_IMAGE_CACHING_START]//
		if (FeatureNotSupportedException.featureEnabled) {
			if (((contentType < MetadataManager.CONTENT_TYPE_IMAGE) 
					|| (contentType > MetadataManager.CONTENT_TYPE_METADATA))
					|| ((propertyID < ImagePropertyID.CHANNEL_LOGO) 
					|| ((propertyID > ImagePropertyID.POSTER) 
						&& (propertyID != PROPERTY_ID_ASSET_METADATA)))) {
				throw new IllegalArgumentException();
			}
			final Integer loadStatus = new Integer(0);
			MetadataManagerImpl
					.throwMetadataExceptionFromReturnStatus(natGetDataBaseLoadStatus(
							contentType, propertyID, loadStatus));
			return loadStatus.intValue();
		} else
//[FEATURE_METADATA_IMAGE_CACHING_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_METADATA_IMAGE_CACHING);
		}
	}

	public void requestDatabaseLoad(final int contentType, final int propertyID,
			final MetadataDatabaseRequestListener listener) throws MetadataException {
//[FEATURE_VOD_PHASE3_START]//
		if (FeatureNotSupportedException.featureEnabled) {
			metadataDatabseRequest.requestDatabaseDownload(contentType, propertyID, listener);
		} else
//[FEATURE_VOD_PHASE3_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_VOD_PHASE3_SUPPORT);
		}

	}

	public void cancelDatabaseLoadRequest(
			final MetadataDatabaseRequestListener listener)
			throws MetadataException {
//[FEATURE_VOD_PHASE3_START]//
		if (FeatureNotSupportedException.featureEnabled) {
			metadataDatabseRequest.cancelDatabaseDownloadRequest(listener);
		} else
//[FEATURE_VOD_PHASE3_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_VOD_PHASE3_SUPPORT);
		}
	}
	
	/*
	 * (non-Javadoc)
	 * 
	 * @see
	 * com.nds.epg.metadata.MetadataManager#getSpaceAvailabilityForCaching()
	 */
	public int getSpaceAvailabilityForCaching(final int contentType, final int propertyID)
			throws MetadataException {
//[FEATURE_METADATA_IMAGE_CACHING_START]//
		if (FeatureNotSupportedException.featureEnabled) {
			if ((contentType != MetadataManager.CONTENT_TYPE_IMAGE)
					|| (propertyID < ImagePropertyID.CHANNEL_LOGO)
					|| (propertyID > ImagePropertyID.POSTER)) {
				throw new IllegalArgumentException();
			}
			final Integer spaceStatus = new Integer(0);
			MetadataManagerImpl
					.throwMetadataExceptionFromReturnStatus(natGetSpaceAvailableStatusForCaching(
							contentType, propertyID, spaceStatus));
			return spaceStatus.intValue();
		} else
//[FEATURE_METADATA_IMAGE_CACHING_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_METADATA_IMAGE_CACHING);
		}
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see
	 * com.nds.epg.metadata.MetadataManager#getDescriptorList(com.nds.epg.metadata
	 * .RequestInfo, int[])
	 */
	public MetadataDescriptorList getDescriptorList(final RequestInfo reqInfo,
			final int[] propertyArr) throws MetadataException {
		if ((reqInfo == null) || (propertyArr == null) || (propertyArr.length == 0)) {
			throw new IllegalArgumentException();
		}
		
//[FEATURE_RICH_METADATA_START]//
		if (FeatureNotSupportedException.featureEnabled) {
			if (reqInfo.getRequestType() == RequestInfo.IMAGE_CONTENT_QUERY) {
				throw new IllegalArgumentException();
			}
			
			return new MetadataDescriptorListImpl(reqInfo, propertyArr);
		} else 
//[FEATURE_RICH_METADATA_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_RICH_METADATA);
		}
	}
	
//[FEATURE_METADATA_IMAGE_CACHING_START]//
	private static native int natGetDataBaseLoadStatus(int contentType,
			int propertyID, Integer loadStatus);

	private static native int natGetSpaceAvailableStatusForCaching(
			int contentType, int propertyID, Integer availableStatus);
//[FEATURE_METADATA_IMAGE_CACHING_END]//
}
