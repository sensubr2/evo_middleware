//[FEATURE_METADATA_IMAGE_CACHING_START] || [FEATURE_RICH_METADATA_START]//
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
 *  File Name           :  RequestInfoImpl.java
 *  Author              :  Abhoy Goyal
 *  Originated          :
 *
 ******************************************************************************/
package com.nds.core.epg.metadata;

import java.util.Enumeration;
import java.util.Hashtable;

import com.nds.core.epg.appbase.LocatorImpl;
import com.nds.core.epg.si.event.DVBEventLocatorImpl;
import com.nds.core.epg.si.event.IPEventLocatorImpl;
import com.nds.core.epg.xtvsi.XTVEventLocatorImpl;
import com.nds.epg.metadata.ImageContentInput;
import com.nds.epg.metadata.MetadataFilterTypes;
import com.nds.epg.metadata.MetadataSortCriteria;
import com.nds.epg.metadata.RequestInfo;

public class RequestInfoImpl implements RequestInfo {

	private Hashtable reqDataTable;
	private FilterData filter;
	private MetadataSortCriteria sortCriteria;
	private int requestType;
	private int filterMask = 0x0;
	/*
	 * Default constructor.
	 */
	protected RequestInfoImpl() {
		this.reqDataTable = null;
		this.filter = null;
		this.sortCriteria = null;
		this.requestType = -1;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.metadata.RequestInfo#setRequestData(int,
	 * java.util.Hashtable)
	 */
	public void setRequestData(final int requestType, final Hashtable reqTable)
			throws IllegalArgumentException {
		if ((requestType < RequestInfo.CLASSIFICATION_DETAIL)
				|| (requestType > RequestInfo.CLASSIFICATION_SEARCH)) {
			throw new IllegalArgumentException();
		}
		if (reqTable == null) {
			throw new IllegalArgumentException();
		}

		// Copy the object references from the HashTable and store it an array
		// for it to get passed to the native layer.
		// 1. Get the Hastable size.
		final int size = reqTable.size();

		// Throw exception if the hashtable does not contain any element.
		if (size == 0)
			throw new IllegalArgumentException();

		// 2. Create the FilterData object
		this.filter = new FilterData(size);

		// 3. Copy the filter type and data object corresponding to that in the
		// above created FilterData object.
		int count = 0;
		final Enumeration keySet = reqTable.keys();

		while (keySet.hasMoreElements()) {
			final Integer key = (Integer) keySet.nextElement();

			// 4. Get the value corresponding to this key.
			final Object value = reqTable.get(key);

			// validate the value and key passed.
			boolean idFilterSet = false;
			
			if (validateHashValue(key.intValue(), value) == true) {
				if ((key.intValue() == MetadataFilterTypes.CONTENT_ID) ||
						(key.intValue() == MetadataFilterTypes.CONTENT_INSTANCE_ID) ||
						(key.intValue() == MetadataFilterTypes.GROUP_ID)) {
					idFilterSet = true;
				}
				
				// 5. Save these values in the array.
				this.filter.filterType[count] = key.intValue();
				this.filter.filterData[count] = value;
				count++;  
			} else {
				throw new IllegalArgumentException();
			}
			
			if (idFilterSet) {
				throw new IllegalArgumentException();
			}
		}

		this.requestType = requestType;
		this.reqDataTable = reqTable;
	}

	/*
	 * (non-Javadoc)
	 * @see com.nds.epg.metadata.RequestInfo#setSortCriteria(com.nds.epg.metadata.SortCriteria)
	 */
	public void setSortCriteria(final MetadataSortCriteria sortCriteria)
			throws IllegalArgumentException {

		if (sortCriteria == null) {
			throw new IllegalArgumentException();
		}
		this.sortCriteria = sortCriteria;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.metadata.RequestInfo#getRequestType()
	 */
	public int getRequestType() {
		return this.requestType;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.metadata.RequestInfo#getRequestData()
	 */
	public Hashtable getRequestData() {
		return this.reqDataTable;
	}

	/*
	 * (non-Javadoc)
	 * @see com.nds.epg.metadata.RequestInfo#getSortCriteria()
	 */
	public MetadataSortCriteria getSortCriteria() {
		return this.sortCriteria;
	}

	/*
	 * Method to validate the key value pair passed by application.
	 */
	private boolean validateHashValue(final int key, final Object value) {
		boolean retVal = false;

		switch (key) {
		case MetadataFilterTypes.LANGUAGE:
		case MetadataFilterTypes.CLASSIFICATION_ID:
		case MetadataFilterTypes.TYPE_CATALOGUE_ID:
		case MetadataFilterTypes.TYPE_PROFILE_ID:
		case MetadataFilterTypes.REGION_ID:
		case MetadataFilterTypes.CLASSIFICATION_KEY:
		case MetadataFilterTypes.VERSION:
		case MetadataFilterTypes.CURRENCY:
		case MetadataFilterTypes.CLASSIFICATION_SEARCH_STRING:
			if (value instanceof String) {
				retVal = true;
				this.filterMask |= MetadataManagerImpl.RICH_METADATA_PROPERTY;
			}
			break;
		case MetadataFilterTypes.SKIP_INDEX:
		case MetadataFilterTypes.COUNT:
		case MetadataFilterTypes.TYPE_PARENTAL_RATING:
		case MetadataFilterTypes.TYPE_EXPAND_LEVELS:
		case MetadataFilterTypes.METADATA_ORIGIN:
		case MetadataFilterTypes.CLASSIFICATION_SEARCH_FIELD_TYPE:
		case MetadataFilterTypes.CLASSIFICATION_SEARCH_PREFIX_MATCH:
			if (value instanceof Integer) {
				retVal = true;
				this.filterMask |= MetadataManagerImpl.RICH_METADATA_PROPERTY;
			}
			break;

		case MetadataFilterTypes.CLASSIFICATION_TYPE:
			if (value instanceof Integer[]) {
				retVal = true;
				this.filterMask |= MetadataManagerImpl.RICH_METADATA_PROPERTY;
			}
			break;

		case MetadataFilterTypes.OFFER_ID:
		case MetadataFilterTypes.CA_SYSTEM_ID:
			if (value instanceof Long) {
				retVal = true;
				this.filterMask |= MetadataManagerImpl.RICH_METADATA_PROPERTY;
			}
			break;
		case MetadataFilterTypes.TYPE_ADULT_FLAG:
		case MetadataFilterTypes.IS_PURCHASEABLE:
			if (value instanceof Boolean) {
				retVal = true;
				this.filterMask |= MetadataManagerImpl.RICH_METADATA_PROPERTY;
			}
			break;
		case MetadataFilterTypes.IMAGE_CONTENT_INPUT:
			if (value instanceof ImageContentInput[]) {
				retVal = true;
				this.filterMask |= MetadataManagerImpl.IMAGE_CONTENT_PROPERTY;
			}
			break;
		case MetadataFilterTypes.ACQUIRE_ON_DEMAND:
		case MetadataFilterTypes.TO_BE_PERSIST:
		case MetadataFilterTypes.IMAGE_MASK:
		case MetadataFilterTypes.IMAGE_PROPERTY_ID:
			if (value instanceof Integer) {
				retVal = true;
				this.filterMask |= MetadataManagerImpl.IMAGE_CONTENT_PROPERTY;
			}
			break;
		case MetadataFilterTypes.LOCATOR:
			if ((value instanceof IPEventLocatorImpl) ||
					(value instanceof DVBEventLocatorImpl) ||
					(value instanceof XTVEventLocatorImpl) ||
					(value instanceof LocatorImpl)) {
				retVal = true;
				this.filterMask |= MetadataManagerImpl.RICH_METADATA_PROPERTY;
			}
			break;
		default:
			break;
		}

		if (this.filterMask == (MetadataManagerImpl.RICH_METADATA_PROPERTY | MetadataManagerImpl.IMAGE_CONTENT_PROPERTY)) {
			retVal = false;
		}
		return retVal;
	}

	/*
	 * Private class for storing the key and object array passed as part of
	 * {@link #setRequestData(int, Hashtable)} API.
	 */
	private class FilterData {
		public Object[] filterData;
		public int[] filterType;

		public FilterData(final int numOfDataElements) {
			filterType = new int[numOfDataElements];
			filterData = new Object[numOfDataElements];
		}
	}
}
//[FEATURE_METADATA_IMAGE_CACHING_END] || [FEATURE_RICH_METADATA_END]//