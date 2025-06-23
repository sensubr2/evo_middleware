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
 *  File Name           :  MetadataDescriptorImpl.java
 *  Author              :  Abhoy Goyal
 *  Originated          :
 *
 ******************************************************************************/
package com.nds.core.epg.metadata;

import java.util.Hashtable;

import com.nds.core.FeatureNotSupportedException;
//[FEATURE_UNIFIED_CONTENT_IDENTIFIER_START]//
import com.nds.core.epg.appbase.ContentUtilImpl;
//[FEATURE_UNIFIED_CONTENT_IDENTIFIER_END]//
import com.nds.core.util.PageConfig;
import com.nds.epg.appbase.JNI;
import com.nds.epg.appbase.Locator;
import com.nds.epg.metadata.MetadataDescriptor;
import com.nds.epg.metadata.MetadataException;
import com.nds.epg.metadata.MetadataList;
import com.nds.epg.metadata.MetadataPropertyType;
import com.nds.epg.metadata.RequestInfo;

public class MetadataDescriptorImpl implements MetadataDescriptor {

	public static final int OPERATION_TYPE_ASYNCH = 0;
	public static final int OPERATION_TYPE_SYNCH = 1;

	private Object[] metadataObj;
	private int[] propertyType;
	private Object metadata;
	private RequestInfo requestInfo;
	private String contentIdentifier;
	private long objHandle;
	private int rmdResponseHandle;
	private int requestType;
	private int operationType;

	// Asynchronous or Synchronous.

	/*
	 * Default constructor
	 */
	private MetadataDescriptorImpl() {

	}

	/*
	 * Default constructor
	 */
	protected MetadataDescriptorImpl(final int requestType) {
		this.objHandle = MetadataManagerImpl.INVALID_HANDLE;
		contentIdentifier = null;
		metadata = null;
		this.requestType = requestType;
		operationType = OPERATION_TYPE_ASYNCH;
	}

//[FEATURE_RICH_METADATA_START]//
	/*
	 * Default constructor
	 */
	protected MetadataDescriptorImpl(final int[] propertyArr, final RequestInfo reqInfo)
			throws MetadataException {
		this.objHandle = MetadataManagerImpl.INVALID_HANDLE;
		contentIdentifier = null;
		metadata = null;

		operationType = OPERATION_TYPE_SYNCH;
		this.requestType = reqInfo.getRequestType();
		this.requestInfo=reqInfo;
		metadataObj = new Object[propertyArr.length];
		propertyType = propertyArr;

		// Create the empty object for the passed property array.
		for (int count = 0; count < propertyArr.length; count++) {
			metadataObj[count] = getObject(propertyType[count]);
		}
	}
//[FEATURE_RICH_METADATA_END]//

//[FEATURE_METADATA_IMAGE_CACHING_START]//
	protected void setMetadata(final Object metaData) {
		this.metadata = metaData;
	}
//[FEATURE_METADATA_IMAGE_CACHING_END]//

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.metadata.MetadataDescriptor#getProperty(int)
	 */
    public Object getProperty(final int propertyType)
            throws IllegalArgumentException, MetadataException {
        boolean callNative = true;

		/**
		 * For async flow, we are not supporting season and episode locator
		 * property fetch. This needs to be enhanced once requirement comes and
		 * this has to be supported via full stack.
		 */
        if (operationType == OPERATION_TYPE_ASYNCH) {
            if ((propertyType < MetadataPropertyType.PROPERTY_BASE_CONTENT)
                    || ((propertyType > MetadataPropertyType.PROPERTY_STAR_RATINGS) && (propertyType < MetadataPropertyType.PROPERTY_OBJECT_ID))
                    || (propertyType > MetadataPropertyType.PROPERTY_IS_HEP_PURCHASED)) {
                if (propertyType != MetadataPropertyType.PROPERTY_IMAGE_DATA) {
                    throw new IllegalArgumentException();
                }
            }

            if (propertyType != MetadataPropertyType.PROPERTY_IMAGE_DATA) {
                metadata = getObject(propertyType);

                // If it is a list property native will be called from
                // MetadataList() itself.
                //[FEATURE_RICH_METADATA_START]//
                if (isListProperty(propertyType)) {
                    callNative = false;
                }
                //[FEATURE_RICH_METADATA_END]//
            } else {
                callNative = false;
            }

            if (callNative == true) {
                //[FEATURE_RICH_METADATA_START]//
                final int retVal = natGetProperty(propertyType,
                        this.rmdResponseHandle, this.objHandle,
                        this.requestType);
                MetadataManagerImpl
                        .throwMetadataExceptionFromReturnStatus(retVal);
                //[FEATURE_RICH_METADATA_END]//
            }
        } else {
            //[FEATURE_RICH_METADATA_START]//
            /*
             * Iterate through the property array and if a property match found,
             * return corresponding object.
             */
            for (int count = 0; count < this.propertyType.length; count++) {
                if (this.propertyType[count] == propertyType) {
                    getMetadataObject(propertyType, count);
                    break;
                }
            }
            //[FEATURE_RICH_METADATA_END]//
        }

        return metadata;
    }

//[FEATURE_RICH_METADATA_START]//
    private void getMetadataObject(final int propertyType, int count) {
        switch (propertyType) {
        case MetadataPropertyType.PROPERTY_SERIES_SEASON_LOCATOR:
        case MetadataPropertyType.PROPERTY_SERIES_SEASON_EPISODE_LOCATOR:
            metadata = ContentUtilImpl
                    .getLocator((String) this.metadataObj[count]);
            break;

        default:
            metadata = this.metadataObj[count];
            break;
        }
    }
//[FEATURE_RICH_METADATA_END]//
	
	/*
	 * (non-Javadoc)
	 *
	 * @see
	 * com.nds.epg.metadata.MetadataDescriptor#getProperty(java.lang.String,
	 * int)
	 */
	public Object getProperty(final String propertyName, final int propertyDataType)
			throws IllegalArgumentException, MetadataException {
//[FEATURE_RICH_METADATA_START]//
		if (FeatureNotSupportedException.featureEnabled) {
			if (operationType == OPERATION_TYPE_ASYNCH) {
				if (propertyName == null) {
					throw new IllegalArgumentException();
				}

				if ((propertyDataType < MetadataDescriptor.PROPERTY_DATA_TYPE_BOOLEAN)
						|| (propertyDataType > MetadataDescriptor.PROPERTY_DATA_TYPE_STRING)) {
					throw new IllegalArgumentException();
				}

				switch (propertyDataType) {
				case MetadataDescriptor.PROPERTY_DATA_TYPE_BOOLEAN:
					metadata = new Boolean(false);
					break;
				case MetadataDescriptor.PROPERTY_DATA_TYPE_INTEGER:
					metadata = new Integer(0);
					break;
				case MetadataDescriptor.PROPERTY_DATA_TYPE_LONG:
					metadata = new Long(0);
					break;
				case MetadataDescriptor.PROPERTY_DATA_TYPE_STRING:
					metadata = new String();
					break;
				default:
					throw new IllegalArgumentException();
				}

				final int retVal = natGetPropertyByName(this.rmdResponseHandle, this.objHandle,propertyName,
						propertyDataType);
				MetadataManagerImpl.throwMetadataExceptionFromReturnStatus(retVal);
				return metadata;
			} else {
				throw new MetadataException(MetadataException.OPERATION_NOT_SUPPORTED);
			}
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
	 * @see com.nds.epg.metadata.MetadataDescriptor#getPropertyList(int,
	 * com.nds.core.util.PageConfig)
	 */
	public MetadataList getPropertyList(final int propertyType, final PageConfig pageConfig)
			throws IllegalArgumentException, MetadataException {
//[FEATURE_RICH_METADATA_START]//
		if (FeatureNotSupportedException.featureEnabled) {
			if (operationType == OPERATION_TYPE_ASYNCH) {
				MetadataListImpl mdList = null;

				if (pageConfig == null) {
					throw new IllegalArgumentException();
				}

				if (isListProperty(propertyType)) {
					mdList = new MetadataListImpl(propertyType, this.objHandle, this.rmdResponseHandle,
							pageConfig, this.requestType);
				} else {
					throw new IllegalArgumentException();
				}

				return mdList;
			} else {
				throw new MetadataException(MetadataException.OPERATION_NOT_SUPPORTED);
			}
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
	 * @see com.nds.epg.metadata.MetadataDescriptor#getProperties(int[])
	 */

	public int getResponseHandle(){
	    return this.rmdResponseHandle;
	}


	public Hashtable getProperties(final int[] propertyTypes)
			throws MetadataException {
//[FEATURE_RICH_METADATA_START]//
		if (FeatureNotSupportedException.featureEnabled) {
			if (operationType == OPERATION_TYPE_ASYNCH) {
				if (propertyTypes.length == 0) {
					throw new IllegalArgumentException();
				}

				int validPropertyCount = 0;

				for (int count = 0; count < propertyTypes.length; count++) {
					if ((propertyTypes[count] < MetadataPropertyType.PROPERTY_BASE_CONTENT)
							|| ((propertyTypes[count] > MetadataPropertyType.PROPERTY_OFFER_LAST_BUY_DATE_TIME) && (propertyTypes[count] < MetadataPropertyType.PROPERTY_OBJECT_ID))
							|| (propertyTypes[count] > MetadataPropertyType.PROPERTY_IS_HEP_PURCHASED)) {
						//Not a valid property. Hence skip it.
					} else {
						validPropertyCount++;
					}
				}

				int[] properties = new int[validPropertyCount];
				int counter = 0;
				for (int count = 0; count < validPropertyCount; count++) {
					if ((propertyTypes[count] < MetadataPropertyType.PROPERTY_BASE_CONTENT)
							|| ((propertyTypes[count] > MetadataPropertyType.PROPERTY_OFFER_LAST_BUY_DATE_TIME) && (propertyTypes[count] < MetadataPropertyType.PROPERTY_OBJECT_ID))
							|| (propertyTypes[count] > MetadataPropertyType.PROPERTY_IS_HEP_PURCHASED)) {
						//Not a valid property. Hence skip it.
					} else {
						properties[counter] = propertyTypes[count];
						counter++;
					}
				}

				int nonListPropertyCount = 0;

				for (int i = 0; i < properties.length; i++) {
					if (!isListProperty(properties[i])) {
						nonListPropertyCount++;
					}
				}

				final Hashtable propertyTable = new Hashtable(properties.length);
				int[] propArr = new int[nonListPropertyCount];
				counter = 0;
				metadataObj = new Object[nonListPropertyCount];

				for (int count = 0; count < properties.length; count++) {
					if (isListProperty(properties[count])) {
						// For list properties still go to MetadataListImpl and then
						// add object into hashtable.
						propertyTable.put(new Integer(properties[count]),
								getObject(properties[count]));
					} else {
						metadataObj[counter] = getObject(properties[count]);
						propArr[counter] = properties[count];
						counter++;
					}
				}

				if (counter > 0) {
					// Pass the object array and the property array to native for
					// getting the data filled.
					final int retVal = natGetProperties(propArr,this.rmdResponseHandle, this.objHandle,
							this.requestType);
					if (retVal != JNI.OK) {
						this.metadataObj = null;
					}
					MetadataManagerImpl
							.throwMetadataExceptionFromReturnStatus(retVal);

					for (counter = 0; counter < nonListPropertyCount; counter++) {
						if (metadataObj[counter] != null) {
							propertyTable.put(new Integer(propArr[counter]),
									metadataObj[counter]);
						}
					}
				}

				return propertyTable;
			} else {
				final Hashtable propertyTable = new Hashtable(this.propertyType.length);

				for (int counter = 0; counter < this.propertyType.length; counter++) {
					if (metadataObj[counter] != null) {
						propertyTable.put(new Integer(this.propertyType[counter]),
								metadataObj[counter]);
					}
				}

				return propertyTable;
			}
		} else
//[FEATURE_RICH_METADATA_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_RICH_METADATA);
		}
	}

	private Object getObject(final int propertyType)
			throws IllegalArgumentException, MetadataException {
		Object mdObj = null;
		switch (propertyType) {
//[FEATURE_RICH_METADATA_START]//
		case MetadataPropertyType.PROPERTY_BASE_CONTENT:
			mdObj = new BaseContentImpl();
			break;
		case MetadataPropertyType.PROPERTY_CONTENT_DRM_FLAGS:
			mdObj = new ContentDRMDetailsImpl();
			break;
		case MetadataPropertyType.PROPERTY_OFFER_DRM_FLAGS:
			mdObj = new OfferDRMDetailsImpl();
			break;
		case MetadataPropertyType.PROPERTY_BASE_OFFER:
			mdObj = new BaseOfferImpl();
			break;
		case MetadataPropertyType.PROPERTY_OFFER_FECM:
		case MetadataPropertyType.PROPERTY_PURCHASE_PACKETS:
			mdObj = new FECMImpl();
			break;
		case MetadataPropertyType.PROPERTY_BASE_CLASSIFICATION:
			mdObj = new ClassificationImpl(this);
			break;
		case MetadataPropertyType.PROPERTY_CLASSIFICATION_ID_MAP:
			mdObj = new ClassificationIDMapImpl();
			break;
		case MetadataPropertyType.PROPERTY_SYNOPSIS:
		case MetadataPropertyType.PROPERTY_SHORT_SYNOPSIS:
		case MetadataPropertyType.PROPERTY_LONG_SYNOPSIS:
		case MetadataPropertyType.PROPERTY_MARKETING_MESSAGE:
		case MetadataPropertyType.PROPERTY_BROADCASTER:
		case MetadataPropertyType.PROPERTY_LOCATOR:
		case MetadataPropertyType.PROPERTY_COLLAPSING_LOCATOR:
		case MetadataPropertyType.PROPERTY_CLASSIFICATION_DESCRIPTION:
		case MetadataPropertyType.PROPERTY_CLASSIFICATION_SOFT_KEY_NAME:
		case MetadataPropertyType.PROPERTY_CONTENT_URI:
		case MetadataPropertyType.PROPERTY_CLASSIFICATION_ID:
		case MetadataPropertyType.PROPERTY_CATALOGUE_ID:
		case MetadataPropertyType.PROPERTY_CLASSIFICATION_ROOT_TYPE:
		case MetadataPropertyType.PROPERTY_OBJECT_ID:
		case MetadataPropertyType.PROPERTY_PDL_ASSET_ID:
		case MetadataPropertyType.PROPERTY_PDL_CATALOGUE_ID:
		case MetadataPropertyType.PROPERTY_PDL_GROUP_ID:
		case MetadataPropertyType.PROPERTY_PROGRAMME_ID:
		case MetadataPropertyType.PROPERTY_CHANNEL_NAME:
		case MetadataPropertyType.PROPERTY_DISK_QUOTA_NAME:
		case MetadataPropertyType.PROPERTY_OPPV_EVENT_IDENTIFIER:
		case MetadataPropertyType.PROPERTY_OFFER_TITLE:
		case MetadataPropertyType.PROPERTY_CONTENT_PROVIDER_NAME:
		case MetadataPropertyType.PROPERTY_SERVER_FRIENDLY_NAME:
		case MetadataPropertyType.PROPERTY_SERIES_SEASON_LOCATOR:
		case MetadataPropertyType.PROPERTY_SERIES_SEASON_EPISODE_LOCATOR:
			mdObj = new String();
			break;
		case MetadataPropertyType.PROPERTY_COPY_PROTECTION:
		case MetadataPropertyType.PROPERTY_CONTENT_USAGE:
		case MetadataPropertyType.PROPERTY_CLASSIFICATION_NUM_OF_CONTENTS:
		case MetadataPropertyType.PROPERTY_CHANNEL_NUMBER:
		case MetadataPropertyType.PROPERTY_BOOKING_TYPE:
		case MetadataPropertyType.PROPERTY_RECORD_STATUS:
		case MetadataPropertyType.PROPERTY_RECORD_ERROR_CODE:
		case MetadataPropertyType.PROPERTY_CONTENT_STATUS:
		case MetadataPropertyType.PROPERTY_REMIND_STATUS:
		case MetadataPropertyType.PROPERTY_DOWNLOAD_STATUS:
		case MetadataPropertyType.PROPERTY_DOWNLOAD_ERROR_CODE:
		case MetadataPropertyType.PROPERTY_MANUAL_RECORD_FREQUENCY:
		case MetadataPropertyType.PROPERTY_OFFER_PRIORITY:
		case MetadataPropertyType.PROPERTY_CONTENT_AVAILABILITY_FLAGS:
			mdObj = new Integer(0);
			break;
		case MetadataPropertyType.PROPERTY_SCORE:
		case MetadataPropertyType.PROPERTY_ORDER_NUM:
		case MetadataPropertyType.PROPERTY_CONTENT_ID_EXPIRY:
		case MetadataPropertyType.PROPERTY_SERIES_ID_EXPIRY:
		case MetadataPropertyType.PROPERTY_RECORDED_START_DATE_TIME:
		case MetadataPropertyType.PROPERTY_BOOKING_TIME:
		case MetadataPropertyType.PROPERTY_RECORDED_SIZE:
		case MetadataPropertyType.PROPERTY_RECORDED_DURATION:
		case MetadataPropertyType.PROPERTY_LAST_PLAYBACK_POSITION:
		case MetadataPropertyType.PROPERTY_ESTIMATED_DISK_SIZE:
		case MetadataPropertyType.PROPERTY_OFFER_LAST_BUY_DATE_TIME:
			mdObj = new Long(0);
			break;
		case MetadataPropertyType.PROPERTY_MIX_SOURCE:
		case MetadataPropertyType.PROPERTY_HDCP:
		case MetadataPropertyType.PROPERTY_MACROVISION:
		case MetadataPropertyType.PROPERTY_AUDIO_DESCRIPTION:
		case MetadataPropertyType.PROPERTY_MIX_CONTENT_ID:
		case MetadataPropertyType.PROPERTY_SUBTITLE_HOH:
		case MetadataPropertyType.PROPERTY_CLASSIFICATION_LEAF_INFORMATION:
		case MetadataPropertyType.PROPERTY_RESTRICTED_FLAG:
		case MetadataPropertyType.PROPERTY_PLAYING_FLAG:
		case MetadataPropertyType.PROPERTY_KEEP_FLAG:
		case MetadataPropertyType.PROPERTY_LOCKED_FLAG:
		case MetadataPropertyType.PROPERTY_VIEWED_FLAG:
		case MetadataPropertyType.PROPERTY_PLAYBACK_AVAILABLE_STATUS:
		case MetadataPropertyType.PROPERTY_IS_FULLY_VIEWED:
		case MetadataPropertyType.PROPERTY_IS_HEP_PURCHASED:
			mdObj = new Boolean(false);
			break;
		case MetadataPropertyType.PROPERTY_CONTENT_INSTANCE_DELIVERY:
			mdObj = new ContentDeliveryImpl();
			break;
		case MetadataPropertyType.PROPERTY_SUBTITLE_LANGUAGE_LIST:
		case MetadataPropertyType.PROPERTY_CREDIT_LIST:
		case MetadataPropertyType.PROPERTY_CREDIT_MEDIA_LIST:
		case MetadataPropertyType.PROPERTY_CLASSIFICATION_MEDIA_LIST:
		case MetadataPropertyType.PROPERTY_WEBKEY_LIST:
		case MetadataPropertyType.PROPERTY_KEYWORD_LIST:
		case MetadataPropertyType.PROPERTY_AWARD_INFO_LIST:
		case MetadataPropertyType.PROPERTY_CRITICS_REVIEW_LIST:
		case MetadataPropertyType.PROPERTY_AUDIO_LANG_LIST:
		case MetadataPropertyType.PROPERTY_MEDIA_LIST:
		case MetadataPropertyType.PROPERTY_GENRE_LIST:
		case MetadataPropertyType.PROPERTY_RELATED_MATERIAL_LIST:
		case MetadataPropertyType.PROPERTY_CLASSIFICATION_FILTERS:
		case MetadataPropertyType.PROPERTY_EXTENDED_DESCRIPTION_LIST:
		case MetadataPropertyType.PROPERTY_CONTENT_CLASSIFICATION_KEYS:
		case MetadataPropertyType.PROPERTY_STAR_RATINGS:
			mdObj = new MetadataListImpl(propertyType, this.objHandle, this.rmdResponseHandle,
					this.requestType);
			break;
//[FEATURE_RICH_METADATA_END]//

//[FEATURE_METADATA_IMAGE_CACHING_START]//
		case MetadataPropertyType.PROPERTY_IMAGE_DATA:
			break;
//[FEATURE_METADATA_IMAGE_CACHING_END]//
		default:
			break;
		}

		return mdObj;
	}

//[FEATURE_RICH_METADATA_START]//
	protected int getRequestType() {
		return this.requestType;
	}

	protected int getOperationType() {
		return this.operationType;
	}

	protected int[] getPropertyArray() {
		return this.propertyType;
	}

	protected RequestInfo getRequestInfo() {
		return requestInfo;
	}

	private boolean isListProperty(final int propertyType) {
		boolean isList = false;

		switch (propertyType) {

			case MetadataPropertyType.PROPERTY_SUBTITLE_LANGUAGE_LIST:
			case MetadataPropertyType.PROPERTY_CREDIT_LIST:
			case MetadataPropertyType.PROPERTY_CREDIT_MEDIA_LIST:
			case MetadataPropertyType.PROPERTY_CLASSIFICATION_MEDIA_LIST:
			case MetadataPropertyType.PROPERTY_WEBKEY_LIST:
			case MetadataPropertyType.PROPERTY_KEYWORD_LIST:
			case MetadataPropertyType.PROPERTY_AWARD_INFO_LIST:
			case MetadataPropertyType.PROPERTY_CRITICS_REVIEW_LIST:
			case MetadataPropertyType.PROPERTY_AUDIO_LANG_LIST:
			case MetadataPropertyType.PROPERTY_MEDIA_LIST:
			case MetadataPropertyType.PROPERTY_GENRE_LIST:
			case MetadataPropertyType.PROPERTY_RELATED_MATERIAL_LIST:
			case MetadataPropertyType.PROPERTY_CLASSIFICATION_FILTERS:
			case MetadataPropertyType.PROPERTY_EXTENDED_DESCRIPTION_LIST:
			case MetadataPropertyType.PROPERTY_CONTENT_CLASSIFICATION_KEYS:
			case MetadataPropertyType.PROPERTY_STAR_RATINGS:
				isList = true;
				break;
			default:
				break;
		}

		return isList;
	}
	
//[FEATURE_RICH_METADATA_END]//

	public Locator getLocator(){
		Locator loc = null;
//[FEATURE_UNIFIED_CONTENT_IDENTIFIER_START]//
		loc = ContentUtilImpl.getLocator(this.contentIdentifier);
//[FEATURE_UNIFIED_CONTENT_IDENTIFIER_END]//
		return loc;
	}

//[FEATURE_RICH_METADATA_START]//

	/* Native functions. */
	private native int natGetProperty(int propertyType, int rmdResponseHandle,long objHandle,
			int requestType);

	private native int natGetPropertyByName(int rmdResponseHandle,long objHandle,String propertyName, int propertyDataType);

	private native int natGetProperties(int[] propertyArr,int rmdResponseHandle, long objHandle,
			int requestType);
//[FEATURE_RICH_METADATA_END]//
}
