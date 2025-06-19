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
 *  File Name           :  MetadataDescriptor.java
 *  Author              :  Abhoy Goyal
 *  Originated          :  
 *
 ******************************************************************************/
package com.nds.epg.metadata;

import java.util.Hashtable;
import com.nds.core.util.PageConfig;
import com.nds.epg.appbase.Locator;

/**
 * <code>MetadataDescriptor</code> interface provides application with the extra
 * metadata for a particular content/classification/offer.
 * 
 * <p>
 * This interface provides application to get the content/classification/offer
 * detailed properties like base properties, credit list, media list, critics
 * review list, awards info list, relevance score, synopsis etc. <br>
 * To get the content/classification/offer details application need to call
 * {@link #getProperty(int)} with the property types corresponding to
 * content/classification/offer. Below table indicates different properties that
 * can be requested for getting the detailed info.
 * </p>
 * <p>
 * <table border="2" bordercolor="#336699" cellpadding="2" cellspacing="2" * width="100%" summary="This table gives mapping between the propertyType * that if passed by application, would result in the the corresponding * object .">
 * <CAPTION><EM>This table gives mapping between the
 * propertyType that if passed by application, would result in the the
 * corresponding object.</EM></CAPTION>
 * <tr>
 * <th bgcolor="#cccccc">Content property Identifier</th>
 * <th bgcolor="#cccccc">Returned object</th>
 * </tr>
 * <tr>
 * <td>PROPERTY_BASE_CONTENT<br>
 * </td>
 * <td>{@link BaseContent}</td>
 * </tr>
 * <tr>
 * <td>PROPERTY_CONTENT_INSTANCE_DELIVERY<br>
 * </td>
 * <td>{@link ContentDelivery}</td>
 * </tr>
 * <tr>
 * <td>PROPERTY_CONTENT_DRM_FLAGS<br>
 * </td>
 * <td>{@link ContentDRMDetails}</td>
 * </tr>
 * <tr>
 * <td>PROPERTY_OFFER_DRM_FLAGS<br>
 * </td>
 * <td>{@link OfferDRMDetails}</td>
 * </tr>
 * <tr>
 * <td>PROPERTY_BASE_OFFER<br>
 * </td>
 * <td>{@link BaseOffer}</td>
 * </tr>
 * <tr>
 * <td>PROPERTY_OFFER_FECM<br>
 * PROPERTY_PURCHASE_PACKETS<br>
 * </td>
 * <td>{@link FECM}</td>
 * </tr>
 * <tr>
 * <td>PROPERTY_BASE_CLASSIFICATION<br>
 * </td>
 * <td>{@link Classification}</td>
 * </tr>
 * <tr>
 * <td>PROPERTY_CONTENT_ID_EXPIRY<br>
 * PROPERTY_SERIES_ID_EXPIRY<br>
 * PROPERTY_SCORE<br>
 * PROPERTY_ORDER_NUM<br>
 * PROPERTY_RECORDED_START_DATE_TIME<br>
 * PROPERTY_RECORDED_PROGRAM_DURATION<br>
 * PROPERTY_BOOKING_TIME<br>
 * PROPERTY_RECORDED_SIZE<br>
 * PROPERTY_RECORDED_DURATION<br>
 * PROPERTY_LAST_PLAYBACK_POSITION<br>
 * PROPERTY_ESTIMATED_DISK_SIZE<br>
 * PROPERTY_OFFER_LAST_BUY_DATE_TIME<br>
 * </td>
 * <td>{@link Long}</td>
 * </tr>
 * <tr>
 * <td>PROPERTY_COPY_PROTECTION<br>
 * PROPERTY_CONTENT_USAGE<br>
 * PROPERTY_CLASSIFICATION_NUM_OF_CONTENTS<br>
 * PROPERTY_OFFER_PRIORITY<br>
 * PROPERTY_CHANNEL_NUMBER<br>
 * PROPERTY_BOOKING_TYPE<br>
 * PROPERTY_RECORD_STATUS<br>
 * PROPERTY_RECORD_ERROR_CODE<br>
 * PROPERTY_CONTENT_STATUS<br>
 * PROPERTY_REMIND_STATUS<br>
 * PROPERTY_DOWNLOAD_STATUS<br>
 * PROPERTY_DOWNLOAD_ERROR_CODE<br>
 * PROPERTY_MANUAL_RECORD_FREQUENCY<br>
 * PROPERTY_SERVICE_TYPE<br>
 * PROPERTY_CONTENT_TYPE<br>
 * </td>
 * <td>{@link Integer}</td>
 * </tr>
 * <tr>
 * <td>PROPERTY_HDCP<br>
 * PROPERTY_MACROVISION<br>
 * PROPERTY_AUDIO_DESCRIPTION<br>
 * PROPERTY_MIX_CONTENT_ID<br>
 * PROPERTY_SUBTITLE_HOH<br>
 * PROPERTY_MIX_SOURCE<br>
 * PROPERTY_CLASSIFICATION_LEAF_INFORMATION<br>
 * PROPERTY_RESTRICTED_FLAG<br>
 * PROPERTY_PLAYING_FLAG<br>
 * PROPERTY_KEEP_FLAG<br>
 * PROPERTY_LOCKED_FLAG<br>
 * PROPERTY_VIEWED_FLAG<br>
 * PROPERTY_PLAYBACK_AVAILABLE_STATUS<br>
 * PROPERTY_IS_FULLY_VIEWED<br>
 * PROPERTY_IS_HEP_PURCHASED<br>
 * </td>
 * <td>{@link Boolean}</td>
 * </tr>
 * <tr>
 * <td>PROPERTY_SYNOPSIS <br>
 * PROPERTY_SHORT_SYNOPSIS<br>
 * PROPERTY_LONG_SYNOPSIS<br>
 * PROPERTY_MARKETING_MESSAGE<br>
 * PROPERTY_BROADCASTER<br>
 * PROPERTY_LOCATOR<br>
 * PROPERTY_COLLAPSING_LOCATOR<br>
 * PROPERTY_CLASSIFICATION_DESCRIPTION<br>
 * PROPERTY_CLASSIFICATION_SOFT_KEY_NAME<br>
 * PROPERTY_CONTENT_URI<br>
 * PROPERTY_CLASSIFICATION_ID<br>
 * PROPERTY_CATALOGUE_ID<br>
 * PROPERTY_CLASSIFICATION_ROOT_TYPE<br>
 * PROPERTY_OFFER_TITLE<br>
 * PROPERTY_OBJECT_ID<br>
 * PROPERTY_PDL_ASSET_ID<br>
 * PROPERTY_PDL_CATALOGUE_ID<br>
 * PROPERTY_PDL_GROUP_ID<br>
 * PROPERTY_PROGRAMME_ID<br>
 * PROPERTY_CHANNEL_NAME<br>
 * PROPERTY_DISK_QUOTA_NAME<br>
 * PROPERTY_OPPV_EVENT_IDENTIFIER<br>
 * PROPERTY_CONTENT_PROVIDER_NAME<br>
 * PROPERTY_SERVER_FRIENDLY_NAME<br>
 * </td>
 * <td>{@link String}</td>
 * </tr>
 * <tr>
 * <td>PROPERTY_SUBTITLE_LANGUAGE_LIST</td>
 * <td>{@link MetadataList} of {@link SubtitleLang}</td>
 * </tr>
 * <tr>
 * <td>PROPERTY_CREDIT_LIST<br>
 * </td>
 * <td>{@link MetadataList} of {@link Credit}</td>
 * </tr>
 * <tr>
 * <td>PROPERTY_WEBKEY_LIST<br>
 * </td>
 * <td>{@link MetadataList} of {@link WebKey}</td>
 * </tr>
 * <tr>
 * <td>PROPERTY_KEYWORD_LIST<br>
 * </td>
 * <td>{@link MetadataList} of {@link Keyword}</td>
 * </tr>
 * <tr>
 * <td>PROPERTY_AWARD_INFO_LIST<br>
 * </td>
 * <td>{@link MetadataList} of {@link AwardInfo}</td>
 * </tr>
 * <tr>
 * <td>PROPERTY_CRITICS_REVIEW_LIST<br>
 * </td>
 * <td>{@link MetadataList} of {@link CriticsReview}</td>
 * </tr>
 * <tr>
 * <td>PROPERTY_MEDIA_LIST<br>
 * PROPERTY_CREDIT_MEDIA_LIST<br>
 * PROPERTY_CLASSIFICATION_MEDIA_LIST<br>
 * </td>
 * <td>{@link MetadataList} of {@link Media}</td>
 * </tr>
 * <tr>
 * <td>PROPERTY_AUDIO_LANG_LIST<br>
 * </td>
 * <td>{@link MetadataList} of {@link AudioLang}</td>
 * </tr>
 * <tr>
 * <td>PROPERTY_GENRE_LIST<br>
 * </td>
 * <td>{@link MetadataList} of {@link Genre}</td>
 * </tr>
 * <tr>
 * <td>PROPERTY_RELATED_MATERIAL_LIST<br>
 * </td>
 * <td>{@link MetadataList} of {@link RelatedMaterial}</td>
 * </tr>
 * <tr>
 * <td>PROPERTY_CLASSIFICATION_FILTERS<br>
 * </td>
 * <td>{@link MetadataList} of {@link String}</td>
 * </tr>
 * <tr>
 * <td>
 * PROPERTY_EXTENDED_DESCRIPTION_LIST<br>
 * </td>
 * <td>{@link MetadataList} of {@link ExtendedDescription}</td>
 * </tr>
 * </table>
 * </p>
 * 
 * @see MetadataPropertyType
 */
public interface MetadataDescriptor {

	/**
	 * Constant to indicate the property data type is boolean.
	 * 
	 * <p>
	 * When queried with this data type in {@link #getProperty(String, int)},
	 * application will get {@link Boolean} object.
	 * </p>
	 */
	public static final int PROPERTY_DATA_TYPE_BOOLEAN = 0;

	/**
	 * Constant to indicate the property data type is integer.
	 * 
	 * <p>
	 * When queried with this data type in {@link #getProperty(String, int)},
	 * application will get {@link Integer} object.
	 * </p>
	 */
	public static final int PROPERTY_DATA_TYPE_INTEGER = 1;

	/**
	 * Constant to indicate the property data type is long.
	 * 
	 * <p>
	 * When queried with this data type in {@link #getProperty(String, int)},
	 * application will get {@link Long} object.
	 * </p>
	 */
	public static final int PROPERTY_DATA_TYPE_LONG = 2;

	/**
	 * Constant to indicate the property data type is string.
	 * 
	 * <p>
	 * When queried with this data type in {@link #getProperty(String, int)},
	 * application will get {@link String} object.
	 * </p>
	 */
	public static final int PROPERTY_DATA_TYPE_STRING = 3;

	/**
	 * Method to get the property object corresponding to the property type
	 * passed as the argument.
	 * 
	 * <p>
	 * Different property types are defined in {@link MetadataPropertyType}.
	 * Application need to cast the output object to the corresponding type
	 * before accessing.
	 * </p>
	 * 
	 * @param propertyType
	 *            Property identifier in which application is interested.
	 *            Different types of property are present in
	 *            {@link MetadataPropertyType}
	 * 
	 * @return the metadataObj.
	 * 
	 * @throws MetadataException
	 *             If trying to query the property which was not requested at
	 *             the time of creation of {@link MetadataDescriptor}.
	 * 
	 * @throws IllegalArgumentException
	 *             If passed parameter is other than the types present in
	 *             {@link MetadataPropertyType}
	 * 
	 * @see MetadataPropertyType
	 * @see MetadataManager
	 */
	public Object getProperty(int propertyType)
			throws IllegalArgumentException, MetadataException;

	/**
	 * Method to get the property object corresponding to the property name
	 * passed as the argument.
	 * 
	 * <p>
	 * This method provides flexibility to application in case a new property is
	 * added in the schema corresponding to existing property objects.
	 * </p>
	 * 
	 * @param propertyName
	 *            property name for the newly added property in the schema. This
	 *            string should follow
	 *            <b><i>BASE_OBJECT_NAME:PROPERTY_NAME</i></b>
	 * 
	 * @param propertyDataType
	 *            property data type for the newly added property in the schema.
	 *            Based on this type returned object will be created. Could be
	 *            any one {@link #PROPERTY_DATA_TYPE_BYTE} or
	 *            {@link #PROPERTY_DATA_TYPE_INTEGER} or
	 *            {@link #PROPERTY_DATA_TYPE_LONG} or
	 *            {@link #PROPERTY_DATA_TYPE_STRING}
	 * 
	 * @return the metadataObj.
	 * 
	 * @throws MetadataException
	 *             If trying to query the property which was not present in the
	 *             response.
	 * 
	 * @throws IllegalArgumentException
	 *             If passed parameter is null or if invalid values are passed.
	 * 
	 * @see MetadataManager
	 * @see ParamBag
	 */
	public Object getProperty(String propertyName, int propertyDataType)
			throws IllegalArgumentException, MetadataException;

	/**
	 * Method to get the property list object corresponding to the property type
	 * passed as the argument.
	 * 
	 * <p>
	 * Different list property types are defined in {@link MetadataPropertyType}
	 * . Application need to cast the output object to the corresponding type
	 * before accessing.
	 * </p>
	 * 
	 * @param propertyType
	 *            List property identifier in which application is interested.
	 *            Different types of property are present in
	 *            {@link MetadataPropertyType}
	 * @param pageConfig
	 *            Page configuration i.e. {@link PageConfig} for achieving
	 *            paging.
	 * @return the metadataListObj.
	 * 
	 * @throws MetadataException
	 *             If trying to query the property which was not requested at
	 *             the time of creation of {@link MetadataDescriptor}.
	 * 
	 * @throws IllegalArgumentException
	 *             If passed parameter is other than the list types present in
	 *             {@link MetadataPropertyType} or is null.
	 * 
	 * @throws FeatureNotSupportedException
	 *             If method is called when feature FEATURE_RICH_METADATA is not
	 *             defined.
	 * 
	 * @see MetadataPropertyType
	 */
	public MetadataList getPropertyList(int propertyType, PageConfig pageConfig)
			throws IllegalArgumentException, MetadataException;

	/**
	 * Method to get the property <code>Hashtable</code> corresponding to the
	 * property types passed.
	 * 
	 * <p>
	 * Different property types are defined in {@link MetadataPropertyType}.
	 * Application need to cast the output object to the corresponding type
	 * before accessing.
	 * </p>
	 * 
	 * @param propertyTypes
	 *            List of properties in which application is interested in.
	 *            Different types of property are present in
	 *            {@link MetadataPropertyType}
	 * 
	 * @return the propertyHashTable {@link Hashtable}. If invalid property was
	 *         present as part of input property array, the entry will not be
	 *         present in the returned <code>Hashtable</code>
	 * 
	 * @throws MetadataException
	 *             If some problem happened while requesting any property.
	 * 
	 * @throws IllegalArgumentException
	 *             If input array does not contain any element.
	 * 
	 * @see MetadataPropertyType
	 * @see MetadataManager
	 */
	public Hashtable getProperties(int[] propertyTypes)
			throws MetadataException;

	/**
	 * Method to get the locator, which is set by JEPG while making metadata
	 * request. for image content query.
	 * 
	 * @see ImageContentInput#setLocator(Locator).
	 * 
	 * @return the Locator.
	 */
	public Locator getLocator();
}
