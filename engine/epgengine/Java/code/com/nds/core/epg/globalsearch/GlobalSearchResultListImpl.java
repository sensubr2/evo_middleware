/* ***************************************************************************
 *  Copyright (c) 2008  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  EPG Engine
 *  Task/Module Name    :  com.nds.core.epg.globalsearch
 *  File Name           :  GlobalSearchResultListImpl.java
 *  Author              :  Abhoy Goyal
 *  Originated          :
 *
 ******************************************************************************/
//[FEATURE_GLOBAL_SEARCH_START]//
package com.nds.core.epg.globalsearch;

import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.appbase.JNI;
import com.nds.epg.appbase.Locator;
import com.nds.core.epg.appbase.ListIteratorImpl;
import com.nds.core.epg.xtvsi.IPEventImpl;
import com.nds.core.epg.si.event.GroupContentImpl;
import com.nds.epg.globalsearch.GlobalSearchException;
import com.nds.epg.globalsearch.GlobalSearchFilter;
import com.nds.epg.globalsearch.GlobalSearchResultList;
import com.nds.epg.globalsearch.SearchFilter;
import com.nds.epg.si.service.ServiceNotFoundException;
import com.nds.core.content.ContentSourceType;
import com.nds.core.epg.metadata.ExtendedDescriptionImpl;

public class GlobalSearchResultListImpl extends ListIteratorImpl implements
		GlobalSearchResultList {

	/* Property identifier constant for getting the classification key list */
	public static final int PROPERTY_CLASSIFICATION_KEY_LIST 	= 1;

	/* Property identifier constant for getting the extended description list */
	public static final int PROPERTY_EXTENDED_DESCRIPTION_LIST 	= 2;

	/*
	 * protected constructor.
	 */
	protected GlobalSearchResultListImpl() {
		/* Default Constructor */
	}

	/*
	 * Default constructor that returns the <code>GlobalSearchResultList</code>
	 * object.
	 *
	 * @throws GlobalSearchException If the list size is less than 0.
	 */
	protected GlobalSearchResultListImpl(final long sessionHdl,
			final GlobalSearchFilter filter) throws GlobalSearchException {
		int retVal = JNI.ERROR;

		if (filter.getResultElementType() == SearchFilter.RESULT_ELEMENT_TYPE_GRID_ITEM) {
			retVal = createSearchResultGridItems(sessionHdl, filter);
		} else {
			retVal = createSearchResultItems(sessionHdl, filter);
		}

		if (retVal != JNI.OK) {
			throw new GlobalSearchException(
					GlobalSearchException.RESULT_LIST_CREATION_FAILED);
		}
	}

	/*
	 * Internal method creates Search Result objects.
	 */
	int createSearchResultItems(long sessionHdl, GlobalSearchFilter filter) {
		int retVal = JNI.OK;
		int resultSourceType;
		int resultItemType = 0;
		boolean collapsed;

		// Create the event Cache list.
		final int size = natGetSearchEventListCacheSize(sessionHdl);

		// If list size is greater than 0, then only add the info objects.
		if (size > 0) {
			Integer[] sourceTypes = new Integer[size];
			Integer[] itemType = new Integer[size];
			Boolean[] collapsedArr = new Boolean[size];
			for (int i = 0; i < size; i++) {
				sourceTypes[i] = new Integer(0);
				itemType[i] = new Integer(0);
				collapsedArr[i] = new Boolean(false);
			}

			// Need to get the Content source type here and pass it to
			// SearchResultItemImpl constructor, so that Content object can be
			// created
			// accordingly..
			retVal = natGetResultSourceType(sessionHdl, sourceTypes,
					collapsedArr, itemType, size);
			if (retVal == JNI.OK) {
				for (int i = 0; i < size; i++) {
					try {
						resultSourceType = sourceTypes[i].intValue();
						resultItemType = itemType[i].intValue();
						collapsed = collapsedArr[i].booleanValue();
						if (retVal == JNI.OK) {
							// create SearchResultItem
							this.add(new SearchResultItemImpl(resultSourceType,
									collapsed, resultItemType));
						}
					} catch (UnsupportedOperationException e) {
						retVal = JNI.ERROR;
						break;
					} catch (IllegalStateException e) {
						retVal = JNI.ERROR;
						break;
					} catch (IllegalArgumentException e) {
						retVal = JNI.ERROR;
						break;
					}
				} /* End for Lopp */

				int[] classificationKeysCount = natGetAggregateSize(sessionHdl, PROPERTY_CLASSIFICATION_KEY_LIST);

				if (classificationKeysCount != null) {
					for (int i = 0; i < classificationKeysCount.length; i++) {
						if (classificationKeysCount[i] > 0) {
							if ((sourceTypes[i].intValue() == ContentSourceType.TYPE_CATCHUP_TV)
								|| (sourceTypes[i].intValue() == ContentSourceType.TYPE_PDL)
								|| (sourceTypes[i].intValue() == ContentSourceType.TYPE_RESTART_TV)
								|| (sourceTypes[i].intValue() == ContentSourceType.TYPE_VOD)) {
								((IPEventImpl) ((SearchResultItemImpl) this.elementAt(i))
										.getContent()).classificationKeys = new String[classificationKeysCount[i]];
							}
							else if (sourceTypes[i].intValue() == ContentSourceType.TYPE_GROUP) {
								((GroupContentImpl) ((SearchResultItemImpl) this.elementAt(i))
										.getContent()).classificationKeys = new String[classificationKeysCount[i]];
							}
						}
					}
				}

//[FEATURE_RICH_METADATA_START]//
				/* extended description list size per event */
				int[] extDescriptionlistSize = natGetAggregateSize(sessionHdl, PROPERTY_EXTENDED_DESCRIPTION_LIST);

				if (extDescriptionlistSize != null) {
					for (int i = 0; i < extDescriptionlistSize.length; i++) {
						if (extDescriptionlistSize[i] > 0) {
							if (sourceTypes[i].intValue() == ContentSourceType.TYPE_GROUP) {
								((GroupContentImpl) ((SearchResultItemImpl) this.elementAt(i))
										.getContent()).extDescriptions = new Object[extDescriptionlistSize[i]];
								for (int j = 0; j < extDescriptionlistSize[i]; j++) {
									((GroupContentImpl) ((SearchResultItemImpl) this.elementAt(i))
										.getContent()).extDescriptions[j] = new ExtendedDescriptionImpl();
								}
							}
						}
					}
				}
//[FEATURE_RICH_METADATA_END]//

				// get the list from native.
				retVal = natGetResultList(this.getListObjectArray(), size,
						sessionHdl);

				try {
					this.setCurrentIndex(0);
				} catch (IndexOutOfBoundsException e2) {
					retVal = JNI.ERROR;
				}
			}
		}
		return retVal;
	}

	int createSearchResultGridItems(long sessionHdl, GlobalSearchFilter filter) {
		int retVal = JNI.OK;

		// Service list size
		final int size = filter.getLocators().length;
		Locator serviceLocators[] = filter.getLocators();

		for (int i = 0; i < size; i++) {
			try {
				this.add(new SearchResultGridItemImpl(sessionHdl,
						serviceLocators[i], i));
			} catch (InvalidLocatorException e) {
				retVal = JNI.ERROR;
				break;
			} catch (IllegalArgumentException e) {
				retVal = JNI.ERROR;
				break;
			} catch (ServiceNotFoundException e) {
				retVal = JNI.ERROR;
				break;
			}
		}

		try {
			this.setCurrentIndex(0);
		} catch (IndexOutOfBoundsException e2) {
			retVal = JNI.ERROR;
		}

		return retVal;
	}

	/* Native Functions */
	private static native int natGetSearchEventListCacheSize(long sessionHandle);

	private static native int natGetResultList(Object obj[], int listSize,
			long sessionHdl);

	private static native int natGetResultSourceType(long sessionHandle,
			Integer[] sourceTypes, Boolean[] collapsedArr, Integer[] itemType,
			int size);
	private static native int[] natGetAggregateSize(long sessionHandle, int property);

}
//[FEATURE_GLOBAL_SEARCH_END]//
