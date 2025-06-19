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
 *  Task/Module Name    :  com.nds.core.epg.metadata
 *  File Name           :  MetadataListImpl.java
 *  Author              :  Abhoy Goyal
 *  Originated          :
 *
 ******************************************************************************/
package com.nds.core.epg.metadata;

import java.util.Vector;

import com.nds.core.util.ListImpl;
import com.nds.core.util.OperationNotSupportedException;
import com.nds.core.util.PageConfig;
import com.nds.epg.metadata.MetadataException;
import com.nds.epg.metadata.MetadataList;
import com.nds.epg.metadata.MetadataPropertyType;
import com.nds.epg.metadata.RequestInfo;

public class MetadataListImpl extends ListImpl implements MetadataList {

	private Object[] metadataObjList;
	private long listHandle;
	private int totalSize;
	private int pageSize;
	private int pageStartIndex;
	private int propertyType;
	private int requestType;
	private int respHandle;

	/**
	 * Parameterized constructor.
	 *
	 * @param propertyType
	 *            Property type i.e. {@link MetadataPropertyType}.
	 * @param propertyHandle
	 *            Unique Handle for this property object.
	 * @param requestType
	 *            Request type can be any one of
	 *            {@link RequestInfo#CLASSIFICATION_DETAIL} -
	 *            {@link RequestInfo#CATALOGUE_ID}.
	 */
	protected MetadataListImpl(final int propertyType, final long propertyHandle,
			final int respHandle, final int requestType) throws MetadataException {
		// 1. Get the total number of items present in the list.
		this.totalSize = natGetMetadataListSize(propertyType, respHandle, propertyHandle,
				requestType);
		this.pageStartIndex = 0;
		this.pageSize = this.totalSize;
		this.listHandle = propertyHandle;
		this.propertyType = propertyType;
		this.requestType = requestType;
		this.respHandle = respHandle;


		if (this.totalSize > 0) {
			// 2. Add to the object vector, the object corresponding to the
			// property type.
			metadataObjList = new Object[this.totalSize];
			for (int count = 0; count < this.totalSize; count++) {
				metadataObjList[count] = getObject(propertyType);
			}

			// 3. Once added all objects to the vector, fill it in the
			// native.
			final int retVal = natGetMetadataPropertyList(this.metadataObjList,
					propertyType, this.pageStartIndex, this.totalSize,
					respHandle, propertyHandle, requestType);
			MetadataManagerImpl.throwMetadataExceptionFromReturnStatus(retVal);
		}
	}

	/**
	 * Parameterized constructor.
	 *
	 * @param propertyType
	 *            Property type i.e. {@link MetadataPropertyType}.
	 * @param propertyHandle
	 *            Unique Handle for this property object.
	 * @param pageConfig
	 *            Page configuration for getting the pagging support from the
	 *            lower layer itself..
	 */
	protected MetadataListImpl(final int propertyType, final long propertyHandle, final int respHandle,
			final PageConfig pageConfig, final int requestType) throws MetadataException {
		// 1. Get the total number of items present in the list.
		this.totalSize = natGetMetadataListSize(propertyType, respHandle, propertyHandle,
				requestType);
		this.listHandle = propertyHandle;
		this.propertyType = propertyType;
		this.requestType = requestType;

		if (this.totalSize > 0) {
			// Check the page config and return the objects only for that page
			// instead of complete list.
			this.pageSize = pageConfig.getSize();
			this.pageStartIndex = pageConfig.getStartIndex();

			int size = 0;

			if (this.pageStartIndex >= this.totalSize) {
				size = 0;
			}
			else if (this.totalSize >= (this.pageStartIndex + this.pageSize)) {
				size = this.pageSize;
			}

			if (size > 0) {
				// 2. Add to the object vector, the object corresponding to the
				// property type starting from the page start index and page
				// size.
				metadataObjList = new Object[size];
				for (int count = 0; count < size; count++) {
					metadataObjList[count] = getObject(propertyType);
				}

				// 3. Once added all objects to the vector, fill it in the
				// native.
				final int retVal = natGetMetadataPropertyList(this.metadataObjList,
						propertyType, this.pageStartIndex, size, respHandle, propertyHandle,
						requestType);
				MetadataManagerImpl
						.throwMetadataExceptionFromReturnStatus(retVal);
			}
		}
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.metadata.MetadataList#getTotalCount()
	 */
	public int getTotalCount() {
		return this.totalSize;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.core.util.PageList#getNextPage()
	 */
	public Vector getNextPage() {
		final Vector nextPage = new Vector();
		Object[] nextPageList = null;
		int count = 0;

		final int itemsLeftinList = this.totalSize
				- (this.pageStartIndex + this.pageSize);

		if (itemsLeftinList > 0) {
			final int size = (itemsLeftinList > this.pageSize) ? this.pageSize : itemsLeftinList;
			nextPageList = new Object[size];
			/* Items present in the list. */
			for (count = 0; (count < size); count++) {
				nextPageList[count] = getObject(propertyType);
				nextPage.addElement(nextPageList[count]);
			}

			natGetMetadataPropertyList(nextPageList, this.propertyType,
					this.pageStartIndex, count, this.respHandle, this.listHandle,
					this.requestType);
		} else {
			// If circular feature is required, it can be added here.
		}

		return nextPage;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.core.util.PageList#getPreviousPage()
	 */
	public Vector getPreviousPage() {
		final Vector prevPage = new Vector();
		Object[] prevPageList = null;
		int count = 0;

		final int itemsLeftinList = (this.pageStartIndex - this.pageSize);

		if (itemsLeftinList >= 0) {
			prevPageList = new Object[this.pageSize];
			/* Previous Items present in the list. */
			for (count = 0; count < this.pageSize; count++) {
				prevPageList[count] = getObject(propertyType);
				prevPage.addElement(prevPageList[count]);
			}

			natGetMetadataPropertyList(prevPageList, this.propertyType,
					itemsLeftinList, this.pageSize, this.respHandle, this.listHandle,
					this.requestType);
		} else {
			// If circular feature is required, it can be added here.
		}

		return prevPage;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.core.util.List#size()
	 */
	public int size() {
		return this.totalSize;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.core.util.List#get(int)
	 */
	public Object get(final int index) throws IndexOutOfBoundsException {
		if (index < 0 || index >= this.totalSize) {
			throw new IndexOutOfBoundsException("Invalid Index");
		}

		if (this.metadataObjList != null) {
			return metadataObjList[index];
		} else {
			return null;
		}
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.core.util.List#contains(java.lang.Object)
	 */
	public boolean contains(final Object object) {
		throw new OperationNotSupportedException(
				OperationNotSupportedException.OPERATION_NOT_SUPPORTED_ON_READ_ONLY_LIST);
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.core.util.List#destroy()
	 */
	public void destroy() {
		throw new OperationNotSupportedException(
				OperationNotSupportedException.OPERATION_NOT_SUPPORTED_ON_READ_ONLY_LIST);
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.core.util.List#add(java.lang.Object)
	 */
	public boolean add(final Object object) {
		throw new OperationNotSupportedException(
				OperationNotSupportedException.OPERATION_NOT_SUPPORTED_ON_READ_ONLY_LIST);
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.core.util.List#add(int, java.lang.Object)
	 */
	public void add(final int index, final Object object) {
		throw new OperationNotSupportedException(
				OperationNotSupportedException.OPERATION_NOT_SUPPORTED_ON_READ_ONLY_LIST);
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.core.util.List#set(int, java.lang.Object)
	 */
	public Object set(final int index, final Object object) {
		throw new OperationNotSupportedException(
				OperationNotSupportedException.OPERATION_NOT_SUPPORTED_ON_READ_ONLY_LIST);
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.core.util.List#remove(int)
	 */
	public Object remove(final int index) {
		throw new OperationNotSupportedException(
				OperationNotSupportedException.OPERATION_NOT_SUPPORTED_ON_READ_ONLY_LIST);
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.core.util.List#remove(java.lang.Object)
	 */
	public boolean remove(final Object object) {
		throw new OperationNotSupportedException(
				OperationNotSupportedException.OPERATION_NOT_SUPPORTED_ON_READ_ONLY_LIST);
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.core.util.List#removeAll()
	 */
	public boolean removeAll() {
		throw new OperationNotSupportedException(
				OperationNotSupportedException.OPERATION_NOT_SUPPORTED_ON_READ_ONLY_LIST);
	}

	/*
	 * As this is a common list serving different property types, this method
	 * returns the object corresponding to the property type passed.
	 */
	private Object getObject(final int propertyType) {
		Object obj = null;

		switch (propertyType) {
		case MetadataPropertyType.PROPERTY_AUDIO_LANG_LIST:
			obj = new AudioLangImpl();
			break;
		case MetadataPropertyType.PROPERTY_CLASSIFICATION_FILTERS:
		case MetadataPropertyType.PROPERTY_CONTENT_CLASSIFICATION_KEYS:
			obj = " ";
			break;
		case MetadataPropertyType.PROPERTY_RELATED_MATERIAL_LIST:
			obj = new RelatedMaterialImpl();
			break;
		case MetadataPropertyType.PROPERTY_SUBTITLE_LANGUAGE_LIST:
			obj = new SubtitleLangImpl();
			break;
		case MetadataPropertyType.PROPERTY_KEYWORD_LIST:
			obj = new KeywordImpl();
			break;
		case MetadataPropertyType.PROPERTY_AWARD_INFO_LIST:
			obj = new AwardInfoImpl();
			break;
		case MetadataPropertyType.PROPERTY_CRITICS_REVIEW_LIST:
			obj = new CriticsReviewImpl();
			break;
		case MetadataPropertyType.PROPERTY_CREDIT_LIST:
			obj = new CreditImpl();
			break;
		case MetadataPropertyType.PROPERTY_WEBKEY_LIST:
			obj = new WebKeyImpl();
			break;
		case MetadataPropertyType.PROPERTY_MEDIA_LIST:
		case MetadataPropertyType.PROPERTY_CREDIT_MEDIA_LIST:
		case MetadataPropertyType.PROPERTY_CLASSIFICATION_MEDIA_LIST:
			obj = new MediaImpl();
			break;
		case MetadataPropertyType.PROPERTY_GENRE_LIST:
			obj = new GenreImpl();
			break;
		case MetadataPropertyType.PROPERTY_EXTENDED_DESCRIPTION_LIST:
			obj = new ExtendedDescriptionImpl();
			break;
		case MetadataPropertyTypeEx.PROPERTY_CLASSIFICATION_NODE:
		    obj = new ClassificationNodeInfoImpl();
		    break;
		case MetadataPropertyType.PROPERTY_STAR_RATINGS:
			obj = new StarRatingsImpl();
			break;
		default:
			throw new IllegalArgumentException();
		}

		return obj;
	}

	/* Native Methods. */
	private static native int natGetMetadataListSize(int propertyType,
			int respHandle, long propertyHandle,int requestType);

	private static native int natGetMetadataPropertyList(
			Object[] listObjectArray, int propertyType, int startIndex,
			int numOfElements, int respHandle, long propertyHandle,int requestType);
}
//[FEATURE_RICH_METADATA_END]//
