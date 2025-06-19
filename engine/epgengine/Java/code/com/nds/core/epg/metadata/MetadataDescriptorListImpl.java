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
 *  File Name           :  MetadataDescriptorListImpl.java
 *  Author              :  Abhoy Goyal
 *  Originated          :
 *
 ******************************************************************************/
package com.nds.core.epg.metadata;

import com.nds.core.daVinci.NativeImageData;
import com.nds.core.epg.appbase.ListIteratorImpl;
import com.nds.epg.appbase.JNI;
import com.nds.epg.metadata.MetadataDescriptorList;
import com.nds.epg.metadata.MetadataException;
import com.nds.epg.metadata.MetadataPropertyType;
import com.nds.epg.metadata.RequestInfo;

public class MetadataDescriptorListImpl extends ListIteratorImpl implements
		MetadataDescriptorList {

	private long respHandle;

	private int numOfElements;


	/*
	 * Parameterized constructor.
	 */
	protected MetadataDescriptorListImpl(final int propertyType, final long propertyHandle,
			final int rmdResponseHandle, final int requestType) throws MetadataException {
	//[FEATURE_RICH_METADATA_START]//
		getDescriptorList(propertyType, propertyHandle, rmdResponseHandle, requestType);
	//[FEATURE_RICH_METADATA_END]//
	}

	/*
	 * Parameterized constructor.
	 */
	protected MetadataDescriptorListImpl(final int propertyType, final long propertyHandle,
			final int requestType) throws MetadataException {
	//[FEATURE_RICH_METADATA_START]//
		getDescriptorList(propertyType, propertyHandle, requestType);
	//[FEATURE_RICH_METADATA_END]//
	}

	/*
	 * Parameterized constructor.
	 */
	public MetadataDescriptorListImpl(final RequestInfo reqInfo,
			final int[] propertyArr) throws MetadataException {
	//[FEATURE_RICH_METADATA_START]//
		getDescriptorListSync(reqInfo, propertyArr);
	//[FEATURE_RICH_METADATA_END]//
	}

	/*
	 * Parameterized constructor.
	 */
	protected MetadataDescriptorListImpl(final int rmdResponseHandle,
	            final int requestType, final long respHandle)
			throws MetadataException {
	//[FEATURE_RICH_METADATA_START]//
		final int propertyType = getPropertyType(requestType);
		getDescriptorList(propertyType, respHandle, rmdResponseHandle, requestType);


	//[FEATURE_RICH_METADATA_END]//
	}

//[FEATURE_METADATA_IMAGE_CACHING_START]//
	protected MetadataDescriptorListImpl(final long requestHandle, final int requestType,
			final int listSize) throws MetadataException {
		MetadataDescriptorImpl metaDataDesc = null;
		int ret = JNI.ERROR;
		for (int i = 0; i < listSize; i++) {
			metaDataDesc = new MetadataDescriptorImpl(requestType);
			try {
				this.add(metaDataDesc);
			} catch (Exception e) {
				ret = JNI.ERROR;
				break;
			}
			final NativeImageData imageData = new NativeImageData();
			ret = natGetImageContentData(requestHandle, i, metaDataDesc,
					imageData);

			if (ret == JNI.OK) {
				metaDataDesc.setMetadata(imageData);
			}
		}
	}
//[FEATURE_METADATA_IMAGE_CACHING_END]//

		/*
		 * For fetching the object handles, MDM expects the base property types
		 * to be passed hence this method will return the property type
		 * corresponding to the input request type.
		 */

//[FEATURE_RICH_METADATA_START]//
	private int getPropertyType(final int requestType) {
		int reqType;

		switch (requestType) {
		case RequestInfo.CLASSIFICATION_DETAIL:
		case RequestInfo.CLASSIFICATION_HIERARCHY:
		case RequestInfo.CLASSIFICATION_SEARCH:
			reqType = MetadataPropertyType.PROPERTY_BASE_CLASSIFICATION;
			break;
		case RequestInfo.CONTENT_DELIVERY:
			reqType = MetadataPropertyType.PROPERTY_CONTENT_INSTANCE_DELIVERY;
			break;
		case RequestInfo.CONTENT_DETAIL:
			reqType = MetadataPropertyType.PROPERTY_BASE_CONTENT;
			break;
		case RequestInfo.CONTENT_OFFER_LIST:
		case RequestInfo.CONTENT_OFFER_PROPERTY:
			reqType = MetadataPropertyType.PROPERTY_BASE_OFFER;
			break;
		case RequestInfo.CATALOGUE_ID:
			reqType = MetadataPropertyType.PROPERTY_CATALOGUE_ID;
			break;
	    case RequestInfo.CLASSIFICATION_ID_LOOKUP:
	        reqType = MetadataPropertyType.PROPERTY_CLASSIFICATION_ID_MAP;
	        break;
		default:
			throw new IllegalArgumentException();
		}

		return reqType;
	}

	private void getDescriptorListSync(final RequestInfo reqInfo,
			final int[] propertyArr) throws MetadataException {
		// 1. Get the count of locations where the content is available.
		final Long responseHandle = new Long(0);
		numOfElements = natGetDescriptorListCount(reqInfo, propertyArr, responseHandle);
		this.respHandle = responseHandle.longValue();
		int ret = JNI.OK;

		//Create the memory and get the properties filled in the temporary array from native.
		if (numOfElements > 0) {
			// 2. Create an array of MetadataDescriptor objects and get the
			// object handles inside.
			for (int count = 0; count < numOfElements; count++) {
				try {
					this.add(new MetadataDescriptorImpl(propertyArr, reqInfo));
				} catch (Exception e) {
					ret = JNI.ERROR;
					break;
				}
			}

			// 3. Fill the Object array and get the object handles from
			// native.
			ret = natFillDescriptors(this.respHandle, this.getListObjectArray());

			if (ret == JNI.OK) {
				try {
					this.setCurrentIndex(0);
				} catch (IndexOutOfBoundsException e2) {
					ret = JNI.ERROR;
				}
			}
		}

		natDestroyRequestSync(this.respHandle);

		if (ret != JNI.OK) {
			throw new MetadataException(MetadataException.FAILED);
		}
	}

	private void getDescriptorList(final int propertyType,
			final long propertyHandle, final int rmdResponseHandle, final int requestType)
			throws MetadataException {
		int ret = JNI.ERROR;
		int count = 0;

		this.respHandle = propertyHandle;

		// 1. get the number of elements.
		final int numOfElements = natGetDescriptorListSize(rmdResponseHandle, respHandle,
				propertyType, requestType);

		if (numOfElements > 0) {
			this.numOfElements = numOfElements;

			// 2. Create an array of MetadataDescriptor objects and get the
			// object handles inside.
			for (count = 0; count < numOfElements; count++) {
				try {
					this.add(new MetadataDescriptorImpl(requestType));
				} catch (Exception e) {
					ret = JNI.ERROR;
					break;
				}
			}

			// 3. Fill the Object array and get the object handles from
			// native.
			ret = natGetDatasetHandles(this.getListObjectArray(),
					numOfElements, rmdResponseHandle, respHandle, propertyType, requestType);

			if (ret == JNI.OK) {
				try {
					this.setCurrentIndex(0);
				} catch (IndexOutOfBoundsException e2) {
					ret = JNI.ERROR;
				}
			}

			if (ret != JNI.OK) {
				throw new MetadataException(MetadataException.FAILED);
			}
		}
	}

	private void getDescriptorList(final int propertyType,
				final long propertyHandle, final int requestType)
				throws MetadataException {
			int ret = JNI.ERROR;
			int count = 0;
			int dummyHandle = 0;

			this.respHandle = propertyHandle;

			// 1. get the number of elements.
			final int numOfElements = natGetDescriptorListSize(dummyHandle, respHandle,
					propertyType, requestType);

			if (numOfElements > 0) {
				this.numOfElements = numOfElements;

				// 2. Create an array of MetadataDescriptor objects and get the
				// object handles inside.
				for (count = 0; count < numOfElements; count++) {
					try {
						this.add(new MetadataDescriptorImpl(requestType));
					} catch (Exception e) {
						ret = JNI.ERROR;
						break;
					}
				}

				// 3. Fill the Object array and get the object handles from
				// native.
				ret = natGetDatasetHandles(this.getListObjectArray(),
						numOfElements, dummyHandle, respHandle, propertyType, requestType);

				if (ret == JNI.OK) {
					try {
						this.setCurrentIndex(0);
					} catch (IndexOutOfBoundsException e2) {
						ret = JNI.ERROR;
					}
				}

				if (ret != JNI.OK) {
					throw new MetadataException(MetadataException.FAILED);
				}
			}
		}

	/* Native methods. */
	private static native int natGetDescriptorListSize(int rmdResponseHandle,
			long respHandle, int propertyType, int requestType);

	private static native int natGetDatasetHandles(Object[] obj, int listSize,
			int rmdResponseHandle,long respHdl, int propertyType, int requestType);

	private static native int natGetDescriptorListCount(RequestInfo reqInfo,
	        int[] propertyArr, Long responseHandle);

	private static native int natFillDescriptors(long respHandle,
			Object[] metadataDescriptorArr);

	private static native int natDestroyRequestSync(long reqHandle);

//[FEATURE_RICH_METADATA_END]//

//[FEATURE_METADATA_IMAGE_CACHING_START]//
	private static native int natGetImageContentData(long requestHandle,
			int index, MetadataDescriptorImpl metaDataDesc,
			NativeImageData imageData);
//[FEATURE_METADATA_IMAGE_CACHING_END]//
}

