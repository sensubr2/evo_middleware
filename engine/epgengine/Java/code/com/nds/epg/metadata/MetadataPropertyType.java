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
 *  File Name           :  MetadataPropertyType.java
 *  Author              :  Abhoy Goyal
 *  Originated          :  
 *
 ******************************************************************************/
package com.nds.epg.metadata;

import com.nds.epg.si.service.DVBService;
import com.nds.epg.xtvsi.BookingType;
import com.nds.epg.xtvsi.ContentStatus;
import com.nds.epg.xtvsi.DownloadReasonCode;
import com.nds.epg.xtvsi.DownloadStatus;
import com.nds.epg.xtvsi.IPEventContentType;
import com.nds.epg.xtvsi.ManualRecordFrequency;
import com.nds.epg.xtvsi.RecordReasonCode;
import com.nds.epg.xtvsi.RemindStatus;
import com.nds.epg.xtvsi.RecordStatus;

/**
 * <code>MetadataPropertyType</code> provides constants to application which
 * they can utilise while requesting the rich metadata.
 * 
 * <p>
 * Application can provide these properties to get the corresponding object in
 * {@link MetadataDescriptor#getProperty(int)}.
 * </p>
 * 
 * @see MetadataDescriptor
 */
public interface MetadataPropertyType {

	/* NOTE: THESE CONSTANTS NEEDS TO HAVE THE SAME VALUE AS DEFINED IN APIMDM.C */
	/* PROPERTY_START = 0 */
	/**
	 * Property identifier constant for getting the base content.
	 * 
	 * <p>
	 * When queried with this property identifier, Application will get a
	 * {@link BaseContent} object.
	 * </p>
	 */
	public static final int PROPERTY_BASE_CONTENT = 1;

	/**
	 * Property identifier constant for getting the content synopsis.
	 * 
	 * <p>
	 * When queried with this property identifier, Application will get a
	 * {@link String} object.
	 * </p>
	 */
	public static final int PROPERTY_SYNOPSIS = 2;

	/**
	 * Property identifier constant for getting the content short synopsis.
	 * 
	 * <p>
	 * When queried with this property identifier, Application will get a
	 * {@link String} object.
	 * </p>
	 */
	public static final int PROPERTY_SHORT_SYNOPSIS = 3;

	/**
	 * Property identifier constant for getting the content extended synopsis.
	 * 
	 * <p>
	 * When queried with this property identifier, Application will get a
	 * {@link String} object.
	 * </p>
	 */
	public static final int PROPERTY_LONG_SYNOPSIS = 4;

	/**
	 * Property identifier constant for getting the content marketing message.
	 * 
	 * <p>
	 * When queried with this property identifier, Application will get a
	 * {@link String} object.
	 * </p>
	 */
	public static final int PROPERTY_MARKETING_MESSAGE = 5;

	/**
	 * Property identifier constant for getting the content broadcaster.
	 * 
	 * <p>
	 * When queried with this property identifier, Application will get a
	 * {@link String} object.
	 * </p>
	 */
	public static final int PROPERTY_BROADCASTER = 6;

	/**
	 * Property identifier constant for getting the content subtitle language
	 * list.
	 * 
	 * <p>
	 * When queried with this property identifier, Application will get a
	 * {@link MetadataList} of {@link SubtitleLang} objects.
	 * </p>
	 */
	public static final int PROPERTY_SUBTITLE_LANGUAGE_LIST = 7;

	/**
	 * Property identifier constant for getting the content keyword list.
	 * 
	 * <p>
	 * When queried with this property identifier, Application will get a
	 * {@link MetadataList} of {@link Keyword} objects.
	 * </p>
	 */
	public static final int PROPERTY_KEYWORD_LIST = 8;

	/**
	 * Property identifier constant for getting the content award info list.
	 * 
	 * <p>
	 * When queried with this property identifier, Application will get a
	 * {@link MetadataList} of {@link AwardInfo} objects.
	 * </p>
	 */
	public static final int PROPERTY_AWARD_INFO_LIST = 9;

	/**
	 * Property identifier constant for getting the content critic review list.
	 * 
	 * <p>
	 * When queried with this property identifier, Application will get a
	 * {@link MetadataList} of {@link CriticsReview} objects.
	 * </p>
	 */
	public static final int PROPERTY_CRITICS_REVIEW_LIST = 10;

	/**
	 * Property identifier constant for getting the content copy protection.
	 * 
	 * <p>
	 * When queried with this property identifier, Application will get a
	 * {@link Integer} object.
	 * </p>
	 * 
	 * @see CopyProtectionTypes
	 */
	public static final int PROPERTY_COPY_PROTECTION = 11;

	/**
	 * Property identifier constant for getting the content hdcp.
	 * 
	 * <p>
	 * When queried with this property identifier, Application will get a
	 * {@link Boolean} object.
	 * </p>
	 */
	public static final int PROPERTY_HDCP = 12;

	/**
	 * Property identifier constant for getting the content macrovision.
	 * 
	 * <p>
	 * When queried with this property identifier, Application will get a
	 * {@link Boolean} object.
	 * </p>
	 */
	public static final int PROPERTY_MACROVISION = 13;

	/**
	 * Property identifier constant for getting the content audio list.
	 * 
	 * <p>
	 * When queried with this property identifier, Application will get a
	 * {@link MetadataList} of {@link AudioLang} object.
	 * </p>
	 */
	public static final int PROPERTY_AUDIO_LANG_LIST = 14;

	/**
	 * Property identifier constant for getting the content drm flags.
	 * 
	 * <p>
	 * When queried with this property identifier, Application will get a
	 * {@link ContentDRMDetails} object.
	 * </p>
	 */
	public static final int PROPERTY_CONTENT_DRM_FLAGS = 15;

	/**
	 * Property identifier constant for getting the content audio description
	 * availability.
	 * 
	 * <p>
	 * When queried with this property identifier, Application will get a
	 * {@link Boolean} object.
	 * </p>
	 */
	public static final int PROPERTY_AUDIO_DESCRIPTION = 16;

	/**
	 * Property identifier constant for getting the media list corresponding to
	 * a credit.
	 * 
	 * <p>
	 * When queried with this property identifier, Application will get a
	 * {@link MetadataList} of {@link Media} objects.
	 * </p>
	 * 
	 * <p>
	 * <B>NOTE:</B> This property will facilitate applications to decide whether
	 * or not to retrieve the media list for the credits. Presently used
	 * internally by {@link Credit#getMediaList()}.
	 * </p>
	 */
	public static final int PROPERTY_CREDIT_MEDIA_LIST = 17;

	/**
	 * Property identifier constant for getting the content relevance score.
	 * 
	 * <p>
	 * When queried with this property identifier, Application will get a
	 * {@link Long} object.
	 * </p>
	 */
	public static final int PROPERTY_SCORE = 18;

	/**
	 * Property identifier constant for getting the content locator.
	 * 
	 * <p>
	 * When queried with this property identifier, Application will get a
	 * {@link String} object.
	 * </p>
	 */
	public static final int PROPERTY_LOCATOR = 19;

	/**
	 * Property identifier constant for getting the content id expiry details.
	 * 
	 * <p>
	 * When queried with this property identifier, Application will get a
	 * {@link Long} object.
	 * </p>
	 */
	public static final int PROPERTY_CONTENT_ID_EXPIRY = 20;

	/**
	 * Property identifier constant for getting the series id expiry details.
	 * 
	 * <p>
	 * When queried with this property identifier, Application will get a
	 * {@link Long} object.
	 * </p>
	 */
	public static final int PROPERTY_SERIES_ID_EXPIRY = 21;

	/**
	 * Property identifier constant for getting the content mix source.
	 * 
	 * <p>
	 * When queried with this property identifier, Application will get a
	 * {@link Boolean} object.
	 * </p>
	 */
	public static final int PROPERTY_MIX_SOURCE = 22;

	/**
	 * Property identifier constant for getting the content mix id.
	 * 
	 * <p>
	 * When queried with this property identifier, Application will get a
	 * {@link Boolean} object.
	 * </p>
	 */
	public static final int PROPERTY_MIX_CONTENT_ID = 23;

	/**
	 * Property identifier constant for getting the content credit list.
	 * 
	 * <p>
	 * When queried with this property identifier, Application will get a
	 * {@link MetadataList} of {@link Credit} objects.
	 * </p>
	 */
	public static final int PROPERTY_CREDIT_LIST = 24;

	/**
	 * Property identifier constant for getting the content web key list.
	 * 
	 * <p>
	 * When queried with this property identifier, Application will get a
	 * {@link MetadataList} of {@link WebKey} objects.
	 * </p>
	 */
	public static final int PROPERTY_WEBKEY_LIST = 25;

	/**
	 * Property identifier constant for getting the media list.
	 * 
	 * <p>
	 * When queried with this property identifier, Application will get a
	 * {@link MetadataList} of {@link Media} objects corresponding to the
	 * content for which this was requested. <br>
	 * </p>
	 */
	public static final int PROPERTY_MEDIA_LIST = 26;

	/**
	 * Property identifier constant for getting the content collapsing locator
	 * details.
	 * 
	 * <p>
	 * When queried with this property identifier, Application will get a
	 * {@link String} object.
	 * </p>
	 */
	public static final int PROPERTY_COLLAPSING_LOCATOR = 27;

	/**
	 * Property identifier constant for getting the genre list.
	 * 
	 * <p>
	 * When queried with this property identifier, Application will get a
	 * {@link MetadataList} of {@link Genre} objects. <br>
	 * </p>
	 */
	public static final int PROPERTY_GENRE_LIST = 28;

	/**
	 * Property identifier constant for getting the content related material
	 * details.
	 * 
	 * <p>
	 * When queried with this property identifier, Application will get a
	 * {@link MetadataList} of {@link RelatedMaterial} object.
	 * </p>
	 */
	public static final int PROPERTY_RELATED_MATERIAL_LIST = 29;

	/**
	 * Property identifier constant for getting the content order number or rank
	 * details.
	 * 
	 * <p>
	 * When queried with this property identifier, Application will get a
	 * {@link Long} object.
	 * </p>
	 */
	public static final int PROPERTY_ORDER_NUM = 30;

	/**
	 * Property identifier constant for getting the content detail for Hard of
	 * Hearing subtitle availability.
	 * 
	 * <p>
	 * When queried with this property identifier, Application will get a
	 * {@link Boolean} object.
	 * </p>
	 */
	public static final int PROPERTY_SUBTITLE_HOH = 31;

	/**
	 * Property identifier constant for getting the content usage detail.
	 * 
	 * <p>
	 * When queried with this property identifier, Application will get a
	 * {@link Integer} object.
	 * </p>
	 * 
	 * @see UsageTypes
	 */
	public static final int PROPERTY_CONTENT_USAGE = 32;

	/**
	 * Property identifier constant for getting the list of content instance
	 * deliveries associated with the content instance for the offer.
	 * 
	 * <p>
	 * When queried with this property identifier, Application will get a
	 * {@link ContentDelivery} object.
	 * </p>
	 */
	public static final int PROPERTY_CONTENT_INSTANCE_DELIVERY = 33;

	/**
	 * Property identifier constant for getting the base offer properties.
	 * 
	 * <p>
	 * Application can set this property in the {@link ParamBag}, for the
	 * request types {@link RequestInfo#CONTENT_OFFER_LIST} or
	 * {@link RequestInfo#CONTENT_OFFER_PROPERTY}. <br>
	 * When queried with this property identifier, Application will get a
	 * {@link BaseOffer} object.
	 * </p>
	 */
	public static final int PROPERTY_BASE_OFFER = 34;

	/**
	 * Property identifier constant for getting the FECM details.
	 * 
	 * <p>
	 * Application can set this property in the {@link ParamBag}, for the
	 * request types {@link RequestInfo#CONTENT_OFFER_LIST} or
	 * {@link RequestInfo#CONTENT_OFFER_PROPERTY}. <br>
	 * When queried with this property identifier, Application will get a
	 * {@link FECM} objects.
	 * </p>
	 */
	public static final int PROPERTY_OFFER_FECM = 35;

	/**
	 * Property identifier constant for getting the classification detail for
	 * the passed classification id.
	 * 
	 * <p>
	 * Application can set this property in the {@link ParamBag}, for the
	 * request types {@link RequestInfo#CLASSIFICATION_DETAIL} or
	 * {@link RequestInfo#CLASSIFICATION_HIERARCHY}. <br>
	 * When queried with this property identifier, Application will get a
	 * {@link Classification} object.
	 * </p>
	 */
	public static final int PROPERTY_BASE_CLASSIFICATION = 36;

	/**
	 * Property identifier constant for getting the classification description.
	 * 
	 * <p>
	 * Application can set this property in the {@link ParamBag}, for the
	 * request types {@link RequestInfo#CLASSIFICATION_DETAIL} or
	 * {@link RequestInfo#CLASSIFICATION_HIERARCHY}. <br>
	 * When queried with this property identifier, Application will get a
	 * {@link String} object.
	 * </p>
	 */
	public static final int PROPERTY_CLASSIFICATION_DESCRIPTION = 37;

	/**
	 * Property identifier constant for getting the classification soft key
	 * name.
	 * 
	 * <p>
	 * Application can set this property in the {@link ParamBag}, for the
	 * request types {@link RequestInfo#CLASSIFICATION_DETAIL} or
	 * {@link RequestInfo#CLASSIFICATION_HIERARCHY}. <br>
	 * When queried with this property identifier, Application will get a
	 * {@link String} object.
	 * </p>
	 */
	public static final int PROPERTY_CLASSIFICATION_SOFT_KEY_NAME = 38;

	/**
	 * Property identifier constant for getting the classification filters.
	 * 
	 * <p>
	 * Application can set this property in the {@link ParamBag}, for the
	 * request types {@link RequestInfo#CLASSIFICATION_DETAIL} or
	 * {@link RequestInfo#CLASSIFICATION_HIERARCHY}. <br>
	 * When queried with this property identifier, Application will get a
	 * {@link MetadataList} of {@link String} objects.
	 * </p>
	 */
	public static final int PROPERTY_CLASSIFICATION_FILTERS = 39;

	/**
	 * @deprecated replaced of {@link #PROPERTY_MEDIA_LIST}.
	 *             <p>
	 *             Property identifier constant for getting the classification
	 *             media list.
	 * 
	 *             <p>
	 *             When queried with this property identifier, Application will
	 *             get a {@link MetadataList} of {@link Media} objects.
	 *             </p>
	 *             </p>
	 * 
	 *             <p>
	 *             <B>NOTE:</B> This property will facilitate applications to
	 *             decide whether or not to retrieve the media list for the
	 *             classifications. Presently used internally by
	 *             {@link Classification#getMediaList()}.
	 *             </p>
	 */
	public static final int PROPERTY_CLASSIFICATION_MEDIA_LIST = 40;

	/**
	 * Property identifier constant for getting the DRM flas for offer.
	 * 
	 * <p>
	 * Application can set this property in the {@link ParamBag}, for the
	 * request types {@link RequestInfo#CONTENT_OFFER_PROPERTY} or
	 * {@link RequestInfo#CONTENT_OFFER_LIST}. <br>
	 * When queried with this property identifier, Application will get a
	 * {@link OfferDRMDetails} objects.
	 * </p>
	 */
	public static final int PROPERTY_OFFER_DRM_FLAGS = 41;

	/**
	 * Property identifier constant for getting the Offer FECM Length.
	 * 
	 * <p>
	 * <B>NOTE:</B> Property not supported
	 * </p>
	 */
	public static final int PROPERTY_OFFER_FECM_LENGTH = 42;

	/**
	 * Property identifier constant for getting the content/download uri.
	 * 
	 * <p>
	 * When queried with this property identifier, Application will get a
	 * {@link String} object.
	 * </p>
	 */
	public static final int PROPERTY_CONTENT_URI = 43;

	/**
	 * Property identifier constant for getting the classification identifier
	 * i.e. the location of the classification (node) within the tree (i.e. this
	 * is the classification node identifier).
	 * 
	 * <p>
	 * Application can set this property in the {@link ParamBag}, for the
	 * request type {@link RequestInfo#CLASSIFICATION_HIERARCHY}. <br>
	 * When queried with this property identifier, Application will get a
	 * {@link String} object.
	 * </p>
	 */
	public static final int PROPERTY_CLASSIFICATION_ID = 44;

	/**
	 * Property identifier constant for getting the number of contents
	 * associated with this classification identifier.
	 * 
	 * <p>
	 * Application can set this property in the {@link ParamBag}, for the
	 * request type {@link RequestInfo#CLASSIFICATION_HIERARCHY}. <br>
	 * When queried with this property identifier, Application will get a
	 * {@link Integer} object.
	 * </p>
	 */
	public static final int PROPERTY_CLASSIFICATION_NUM_OF_CONTENTS = 45;

	/**
	 * Property identifier constant for getting the leaf information for this
	 * classification identifier i.e. whether there are sub-classifications for
	 * this classification or not.
	 * 
	 * <p>
	 * Application can set this property in the {@link ParamBag}, for the
	 * request type {@link RequestInfo#CLASSIFICATION_HIERARCHY}. <br>
	 * When queried with this property identifier, Application will get a
	 * {@link Boolean} object.
	 * </p>
	 */
	public static final int PROPERTY_CLASSIFICATION_LEAF_INFORMATION = 46;

	/**
	 * Property identifier constant for getting the catalogue identifier to
	 * which viewer is subscribed to.
	 * 
	 * <p>
	 * Application can set this property in the {@link ParamBag}, for the
	 * request type {@link RequestInfo#CATALOGUE_ID}. <br>
	 * When queried with this property identifier, Application will get a
	 * {@link String} object.
	 * </p>
	 */
	public static final int PROPERTY_CATALOGUE_ID = 47;

	/**
	 * Property identifier constant for getting the classification root
	 * information for this classification identifier.
	 * 
	 * <p>
	 * Application can set this property in the {@link ParamBag}, for the
	 * request type {@link RequestInfo#CLASSIFICATION_HIERARCHY}. <br>
	 * When queried with this property identifier, Application will get a
	 * {@link String} object.
	 * </p>
	 */
	public static final int PROPERTY_CLASSIFICATION_ROOT_TYPE = 48;

	/**
	 * Property identifier constant for getting the extended description list.
	 * 
	 * <p>
	 * When queried with this property identifier, Application will get a
	 * {@link MetadataList} of {@link ExtendedDescription} objects.
	 * </p>
	 */
	public static final int PROPERTY_EXTENDED_DESCRIPTION_LIST = 49;

	/**
	 * Property identifier constant for getting offer title
	 * 
	 * <p>
	 * Application can set this property in the {@link ParamBag}, for the
	 * request types {@link RequestInfo#CONTENT_OFFER_LIST} or
	 * {@link RequestInfo#CONTENT_OFFER_PROPERTY}. <br>
	 * When queried with this property identifier, Application will get a
	 * {@link String} object.
	 * </p>
	 */
	public static final int PROPERTY_OFFER_TITLE = 50;

	/**
	 * Property identifier constant for getting priority type of offers
	 * 
	 * <p>
	 * Application can set this property in the {@link ParamBag}, for the
	 * request types {@link RequestInfo#CONTENT_OFFER_LIST} or
	 * {@link RequestInfo#CONTENT_OFFER_PROPERTY}. <br>
	 * When queried with this property identifier, Application will get a
	 * {@link Integer} object.
	 * </p>
	 */
	public static final int PROPERTY_OFFER_PRIORITY = 51;

	/**
	 * Property identifier constant for getting the classification keys 
	 * associated with this content.
	 * 
	 * <p>
	 * When queried with this property identifier, Application will get a
	 * {@link MetadataList} of {@link String} objects corresponding to the
	 * content for which this was requested. <br>
	 * </p>
	 */
	public static final int PROPERTY_CONTENT_CLASSIFICATION_KEYS = 52;

	/**
	 * Property identifier constant for getting the sub classification content.
	 * public static final int PROPERTY_CLASSIFICATION_OBJECT = 53;
	 * <p>
	 * This property type is not supposed to exposed to Application, for abstraction 
	 * it is defined in MetadataPropertyTypeImpl.java extends MetadataPropertyType.java.
	 * So value for constant = 53 should not be used for any other property type in future.
	 * </p>
	 */	

	/**
	 * Property identifier constants.
	 * public static final int PROPERTY_ONDEMAND_SERVER_OBJECT = 54;
	 * public static final int PROPERTY_ONDEMAND_OOB_CONFIG_SERVER = 55;
	 * public static final int PROPERTY_SERVICE_OBJECT = 56;
	 * <p>
	 * These property types is not supposed to exposed to Application,
	 * So the above constants should not be used for any other property type in future.
	 * </p>
	 **/

	/**
	 * Property identifier constant for getting the content provider name.
	 * 
	 * <p>
	 * When queried with this property identifier, Application will get a
	 * {@link String} object.
	 * </p>
	 */
	public static final int PROPERTY_CONTENT_PROVIDER_NAME = 57;

	/**
	 * Property identifier constant for indicating the last date and time
	 * after which the asset cannot be purchased.
	 * 
	 * <p>
	 * Application can set this property in the {@link ParamBag}, for the
	 * request type {@link RequestInfo#CONTENT_OFFER_LIST} or
	 * {@link RequestInfo#CONTENT_OFFER_PROPERTY}. <br>
	 * When queried with this property identifier, Application will get a
	 * {@link Long} object.
	 * </p>
	 */
	public static final int PROPERTY_OFFER_LAST_BUY_DATE_TIME = 58;

	/** Property identifier constant for getting classification node details
	 *
	 * <p>
	 * Application can set this property in the {@link ParamBag}, for the
	 * request type {{@link RequestInfo#CLASSIFICATION_ID_LOOKUP}}. <br>
	 * When queried with this property identifier, Application will get an
	 * {@link MetadataList} of {@link ClassificationIDMap} objects.
	 * </p>
	 */
	public static final int PROPERTY_CLASSIFICATION_ID_MAP = 59;
	
	/**
	 * Property identifier constants.
	 * public static final int PROPERTY_CLASSIFICATION_NODE = 60;
	 * <p>
	 * These property types is not supposed to exposed to Application,
	 * So the above constants should not be used for any other property type in future.
	 * </p>
	 **/
	
	/**
	 * Property identifier constant for getting the content locator for season of a series.
	 * 
	 * <p>
	 * When queried with this property identifier, Application will get a
	 * {@link String} object.
	 * </p>
	 */
	public static final int PROPERTY_SERIES_SEASON_LOCATOR = 61;
	
	/**
	 * Property identifier constant for getting the content locator for episode of a season.
	 * 
	 * <p>
	 * When queried with this property identifier, Application will get a
	 * {@link String} object.
	 * </p>
	 */
	public static final int PROPERTY_SERIES_SEASON_EPISODE_LOCATOR = 62;
	
	/**
	 * Property identifier constant for getting the star rating list.
	 * 
	 * <p>
	 * When queried with this property identifier, Application will get a
	 * {@link MetadataList} of {@link StarRatings} objects.
	 * </p>
	 */
	public static final int PROPERTY_STAR_RATINGS = 63;
	
	/* NOTE: THESE CONSTANTS DOES NOT HAVE MAPPING WITH APIMDM.C */
	/* THESE CONSTANTS ARE DEFIEND FOR CACHE META DATA */
	/* This property is defined for Image caching feature */
	/* Feature diversity is FEATURE_METADATA_IMAGE_CACHING */

	/**
	 * Property identifier constant for getting the Image data.
	 *
	 * <p>
	 * When queried with this property identifier, Application will get a
	 * {@link Canvas} object.
	 * </p>
	 */
	public static final int PROPERTY_IMAGE_DATA = 101;

	/* NOTE: THESE CONSTANTS DOES NOT HAVE MAPPING WITH APIMDM.C */
	/* THESE CONSTANTS ARE DEFIEND FOR DATAPROVIDER */
	/* This property is defined for vod phase3 feature */
	/* Feature diversity is FEATURE_VOD_PHASE3 */

	/**
	 * Property of an Content to get the some fields availability information in
	 * Server.
	 * 
	 * NOTE:Data can be fetched only if the project is using a database cache
	 * mechanism.<br>
	 * Ex: Possible content fields information are Critics Review, Synopsis,
	 * Star cast ...
	 * <p>
	 * Application can set this property in the {@link ParamBag}, for the
	 * request type {@link RequestInfo#CONTENT_DETAIL}. <br>
	 * When queried with this property type, Application will get a
	 * {@link Integer} object.
	 * </p>
	 */
	public static final int PROPERTY_CONTENT_AVAILABILITY_FLAGS = 201;
	
	// MRDVR specific properties to added below. CMDC specific properties should
	// be added above.
	/**
	 * Property identifier constant for getting the container object id. This
	 * property is required by application for uniquely identifying this content
	 * in Home Network
	 * 
	 * <p>
	 * Application can set this property in the {@link ParamBag}, for the
	 * request type {@link RequestInfo#CONTENT_DETAIL}. <br>
	 * When queried with this property identifier, Application will get a
	 * {@link String} object.
	 * </p>
	 */
	public static final int PROPERTY_OBJECT_ID = 1001;

	/**
	 * Property identifier constant for getting the asset id of the downloaded
	 * content.
	 * 
	 * <p>
	 * Application can set this property in the {@link ParamBag}, for the
	 * request type {@link RequestInfo#CONTENT_DETAIL}. <br>
	 * When queried with this property identifier, Application will get a
	 * {@link String} object.
	 * </p>
	 */
	public static final int PROPERTY_PDL_ASSET_ID = 1002;

	/**
	 * Property identifier constant for getting the catalogue id of the
	 * downloaded content.
	 * 
	 * <p>
	 * Application can set this property in the {@link ParamBag}, for the
	 * request type {@link RequestInfo#CONTENT_DETAIL}. <br>
	 * When queried with this property identifier, Application will get a
	 * {@link String} object.
	 * </p>
	 */
	public static final int PROPERTY_PDL_CATALOGUE_ID = 1003;

	/**
	 * Property identifier constant for getting the group id of the downloaded
	 * content.
	 * 
	 * <p>
	 * Application can set this property in the {@link ParamBag}, for the
	 * request type {@link RequestInfo#CONTENT_DETAIL}. <br>
	 * When queried with this property identifier, Application will get a
	 * {@link String} object.
	 * </p>
	 */
	public static final int PROPERTY_PDL_GROUP_ID = 1004;

	/**
	 * Property identifier constant for getting the program event reference.
	 * 
	 * <p>
	 * Application can set this property in the {@link ParamBag}, for the
	 * request type {@link RequestInfo#CONTENT_DETAIL}. <br>
	 * When queried with this property identifier, Application will get a
	 * {@link String} object.
	 * </p>
	 */
	public static final int PROPERTY_PROGRAMME_ID = 1005;

	/**
	 * Property identifier constant for getting the channel number.
	 * 
	 * <p>
	 * Application can set this property in the {@link ParamBag}, for the
	 * request type {@link RequestInfo#CONTENT_DETAIL}. <br>
	 * When queried with this property identifier, Application will get an
	 * {@link Integer} object.
	 * </p>
	 */
	public static final int PROPERTY_CHANNEL_NUMBER = 1006;

	/**
	 * Property identifier constant for getting the channel name.
	 * 
	 * <p>
	 * Application can set this property in the {@link ParamBag}, for the
	 * request type {@link RequestInfo#CONTENT_DETAIL}. <br>
	 * When queried with this property identifier, Application will get a
	 * {@link String} object.
	 * </p>
	 */
	public static final int PROPERTY_CHANNEL_NAME = 1007;

	/**
	 * Property identifier constant for getting the actual recording start date
	 * and time in UTC i.e. number of seconds from 1st Jan 1970.
	 * 
	 * <p>
	 * Application can set this property in the {@link ParamBag}, for the
	 * request type {@link RequestInfo#CONTENT_DETAIL}. <br>
	 * When queried with this property identifier, Application will get an
	 * {@link Long} object.
	 * </p>
	 */
	public static final int PROPERTY_RECORDED_START_DATE_TIME = 1008;

	/**
	 * Property identifier constant for getting the content status.
	 * 
	 * <p>
	 * Application can set this property in the {@link ParamBag}, for the
	 * request type {@link RequestInfo#CONTENT_DETAIL}. <br>
	 * When queried with this property identifier, Application will get an
	 * {@link Integer} object with one of the value from {@link ContentStatus}.
	 * </p>
	 * 
	 * @see ContentStatus
	 */
	public static final int PROPERTY_CONTENT_STATUS = 1009;

	/**
	 * Property identifier constant for getting the booking type.
	 * 
	 * <p>
	 * Application can set this property in the {@link ParamBag}, for the
	 * request type {@link RequestInfo#CONTENT_DETAIL}. <br>
	 * When queried with this property identifier, Application will get an
	 * {@link Integer} object with one of the values from {@link BookingType}.
	 * </p>
	 * 
	 * @see BookingType
	 */
	public static final int PROPERTY_BOOKING_TYPE = 1010;

	/**
	 * Property identifier constant for getting the record status.
	 * 
	 * <p>
	 * Application can set this property in the {@link ParamBag}, for the
	 * request type {@link RequestInfo#CONTENT_DETAIL}. <br>
	 * When queried with this property identifier, Application will get an
	 * {@link Integer} object with one of the values from {@link RecordStatus}.
	 * </p>
	 * 
	 * @see RecordStatus
	 */
	public static final int PROPERTY_RECORD_STATUS = 1011;

	/**
	 * Property identifier constant for getting the booking time in seconds from
	 * 1st January 1970.
	 * 
	 * <p>
	 * Application can set this property in the {@link ParamBag}, for the
	 * request type {@link RequestInfo#CONTENT_DETAIL}. <br>
	 * When queried with this property identifier, Application will get an
	 * {@link Long} object.
	 * </p>
	 */
	public static final int PROPERTY_BOOKING_TIME = 1012;

	/**
	 * Property identifier constant for getting the content recorded size in
	 * bytes.
	 * 
	 * <p>
	 * Application can set this property in the {@link ParamBag}, for the
	 * request type {@link RequestInfo#CONTENT_DETAIL}. <br>
	 * When queried with this property identifier, Application will get a
	 * {@link Long} object.
	 * </p>
	 */
	public static final int PROPERTY_RECORDED_SIZE = 1013;

	/**
	 * Property identifier constant for getting the actual recorded duration of
	 * content in seconds.
	 * 
	 * <p>
	 * <strong>NOTE: </strong> This property returns the actual
	 * recorded/downloaded duration of the content i.e. if an event is
	 * broadcasted from 10 AM to 2 PM, and is recorded from 11 AM to 2 PM, in
	 * that case this property will return 10800 seconds(3 hrs).
	 * </p>
	 * 
	 * <p>
	 * Application can set this property in the {@link ParamBag}, for the
	 * request type {@link RequestInfo#CONTENT_DETAIL}. <br>
	 * When queried with this property identifier, Application will get an
	 * {@link Long} object.
	 * </p>
	 */
	public static final int PROPERTY_RECORDED_DURATION = 1014;

	/**
	 * Property identifier constant for getting the last playback position for
	 * recorded/downloaded content. Playback position is offset within file
	 * reached during the last playback.
	 * 
	 * <p>
	 * Application can set this property in the {@link ParamBag}, for the
	 * request type {@link RequestInfo#CONTENT_DETAIL}. <br>
	 * When queried with this property identifier, Application will get a
	 * {@link Long} object.
	 * </p>
	 */
	public static final int PROPERTY_LAST_PLAYBACK_POSITION = 1015;

	/**
	 * Property identifier constant for getting the recording error codes if
	 * content has failed to record or is partially recorded.
	 * 
	 * <p>
	 * Application can set this property in the {@link ParamBag}, for the
	 * request type {@link RequestInfo#CONTENT_DETAIL}. <br>
	 * When queried with this property identifier, Application will get an
	 * {@link Integer} object with one of the value from
	 * {@link RecordReasonCode}.
	 * </p>
	 * 
	 * @see RecordReasonCode
	 */
	public static final int PROPERTY_RECORD_ERROR_CODE = 1016;

	/**
	 * Property identifier constant for getting the reminder status is the
	 * content is booked for remind.
	 * 
	 * <p>
	 * Application can set this property in the {@link ParamBag}, for the
	 * request type {@link RequestInfo#CONTENT_DETAIL}. <br>
	 * When queried with this property identifier, Application will get an
	 * {@link Integer} object with one of the value from {@link RemindStatus}.
	 * </p>
	 * 
	 * @see RemindStatus
	 */
	public static final int PROPERTY_REMIND_STATUS = 1017;

	/**
	 * Property identifier constant for getting the disk quota name where the
	 * content is stored.
	 * 
	 * <p>
	 * Application can set this property in the {@link ParamBag}, for the
	 * request type {@link RequestInfo#CONTENT_DETAIL}. <br>
	 * When queried with this property identifier, Application will get an
	 * {@link String} object.
	 * </p>
	 */
	public static final int PROPERTY_DISK_QUOTA_NAME = 1018;

	/**
	 * Property identifier constant for getting the restricted property i.e.
	 * whether the content is restricted content or not.
	 * 
	 * <p>
	 * Application can set this property in the {@link ParamBag}, for the
	 * request type {@link RequestInfo#CONTENT_DETAIL}. <br>
	 * When queried with this property identifier, Application will get a
	 * {@link Boolean} object.
	 * </p>
	 */
	public static final int PROPERTY_RESTRICTED_FLAG = 1019;

	/**
	 * Property identifier constant for getting the playing property i.e.
	 * whether the content is currently playing or not.
	 * 
	 * <p>
	 * Application can set this property in the {@link ParamBag}, for the
	 * request type {@link RequestInfo#CONTENT_DETAIL}. <br>
	 * When queried with this property identifier, Application will get a
	 * {@link Boolean} object.
	 * </p>
	 */
	public static final int PROPERTY_PLAYING_FLAG = 1020;

	/**
	 * Property identifier constant for getting the keep property i.e. whether
	 * the content is a resident content or not.
	 * 
	 * <p>
	 * Application can set this property in the {@link ParamBag}, for the
	 * request type {@link RequestInfo#CONTENT_DETAIL}. <br>
	 * When queried with this property identifier, Application will get a
	 * {@link Boolean} object.
	 * </p>
	 */
	public static final int PROPERTY_KEEP_FLAG = 1021;

	/**
	 * Property identifier constant for getting the locked property i.e. whether
	 * the content is locked or not.
	 * 
	 * <p>
	 * Application can set this property in the {@link ParamBag}, for the
	 * request type {@link RequestInfo#CONTENT_DETAIL}. <br>
	 * When queried with this property identifier, Application will get a
	 * {@link Boolean} object.
	 * </p>
	 */
	public static final int PROPERTY_LOCKED_FLAG = 1022;

	/**
	 * Property identifier constant for getting the viewed property i.e. whether
	 * the content is viewed content or not.
	 * 
	 * <p>
	 * Application can set this property in the {@link ParamBag}, for the
	 * request type {@link RequestInfo#CONTENT_DETAIL}. <br>
	 * When queried with this property identifier, Application will get a
	 * {@link Boolean} object.
	 * </p>
	 */
	public static final int PROPERTY_VIEWED_FLAG = 1023;

	/**
	 * Property identifier constant for getting the download status.
	 * 
	 * <p>
	 * Application can set this property in the {@link ParamBag}, for the
	 * request type {@link RequestInfo#CONTENT_DETAIL}. <br>
	 * When queried with this property identifier, Application will get a
	 * {@link Integer} object with one of the value from {@link DownloadStatus}.
	 * </p>
	 * 
	 * @see DownloadStatus
	 */
	public static final int PROPERTY_DOWNLOAD_STATUS = 1024;

	/**
	 * Property identifier constant for getting the playback available status.
	 * 
	 * <p>
	 * Application can set this property in the {@link ParamBag}, for the
	 * request type {@link RequestInfo#CONTENT_DETAIL}. <br>
	 * When queried with this property identifier, Application will get a
	 * {@link Boolean} object.
	 * </p>
	 */
	public static final int PROPERTY_PLAYBACK_AVAILABLE_STATUS = 1025;

	/**
	 * Property identifier constant for getting the downloading error codes if
	 * content has failed to download.
	 * 
	 * <p>
	 * Application can set this property in the {@link ParamBag}, for the
	 * request type {@link RequestInfo#CONTENT_DETAIL}. <br>
	 * When queried with this property identifier, Application will get an
	 * {@link Integer} object with one of the value from
	 * {@link DownloadReasonCode}.
	 * </p>
	 * 
	 * @see DownloadReasonCode
	 */
	public static final int PROPERTY_DOWNLOAD_ERROR_CODE = 1026;

	/**
	 * Property identifier constant for getting the FECM payload associated with
	 * this downloaded/recorded content.
	 * 
	 * <p>
	 * Application can set this property in the {@link ParamBag}, for the
	 * request type {@link RequestInfo#CONTENT_DETAIL}. <br>
	 * When queried with this property identifier, Application will get an
	 * {@link FECM} object.
	 * </p>
	 */
	public static final int PROPERTY_PURCHASE_PACKETS = 1027;

	/**
	 * Property identifier constant for getting the estimated disk size for this
	 * downloaded/recorded content in KB.
	 * 
	 * <p>
	 * Application can set this property in the {@link ParamBag}, for the
	 * request type {@link RequestInfo#CONTENT_DETAIL}. <br>
	 * When queried with this property identifier, Application will get an
	 * {@link Long} object.
	 * </p>
	 */
	public static final int PROPERTY_ESTIMATED_DISK_SIZE = 1028;

	/**
	 * Property identifier constant for getting the fully viewed flag.
	 * 
	 * <p>
	 * Application can set this property in the {@link ParamBag}, for the
	 * request type {@link RequestInfo#CONTENT_DETAIL}. <br>
	 * When queried with this property identifier, Application will get an
	 * {@link Boolean} object.
	 * </p>
	 */
	public static final int PROPERTY_IS_FULLY_VIEWED = 1029;

	/**
	 * Property identifier constant for getting the manual record frequency.
	 * 
	 * <p>
	 * Application can set this property in the {@link ParamBag}, for the
	 * request type {@link RequestInfo#CONTENT_DETAIL}. <br>
	 * When queried with this property identifier, Application will get an
	 * {@link Integer} object with one of the values specified in
	 * {@link ManualRecordFrequency}.
	 * </p>
	 * 
	 * @see ManualRecordFrequency
	 */
	public static final int PROPERTY_MANUAL_RECORD_FREQUENCY = 1030;

	/**
	 * Property identifier constant for getting the oppv event identifier for
	 * this downloaded/recorded content.
	 * 
	 * <p>
	 * Application can set this property in the {@link ParamBag}, for the
	 * request type {@link RequestInfo#CONTENT_DETAIL}. <br>
	 * When queried with this property identifier, Application will get an
	 * {@link String} object.
	 * </p>
	 */
	public static final int PROPERTY_OPPV_EVENT_IDENTIFIER = 1031;

	/**
	 * Property identifier constant for getting the service type for recorded
	 * content.
	 * 
	 * <p>
	 * Application can set this property in the {@link ParamBag}, for the
	 * request type {@link RequestInfo#CONTENT_DETAIL}. <br>
	 * When queried with this property identifier, Application will get an
	 * {@link Integer} object with one of the value from {@link DVBService}
	 * </p>
	 * 
	 * @see DVBService
	 */
	public static final int PROPERTY_SERVICE_TYPE = 1032;

	/**
	 * Property identifier constant for getting the content type for downloaded
	 * content.
	 * 
	 * <p>
	 * Application can set this property in the {@link ParamBag}, for the
	 * request type {@link RequestInfo#CONTENT_DETAIL}. <br>
	 * When queried with this property identifier, Application will get an
	 * {@link Integer} object with one of the value from
	 * {@link IPEventContentType}
	 * </p>
	 * 
	 * @see IPEventContentType
	 */
	public static final int PROPERTY_CONTENT_TYPE = 1033;

	/**
	 * Property identifier constant for getting the server friendly name.
	 * 
	 * <p>
	 * Application can set this property in the {@link ParamBag}, for the
	 * request type {@link RequestInfo#CONTENT_DETAIL}. <br>
	 * When queried with this property identifier, Application will get an
	 * {@link String} object.
	 * </p>
	 */
	public static final int PROPERTY_SERVER_FRIENDLY_NAME = 1035;

	/**
	 * Property identifier constant for getting the HEP flag.
	 * 
	 * <p>
	 * Application can set this property in the {@link ParamBag}, for the
	 * request type {@link RequestInfo#CONTENT_DETAIL}. <br>
	 * When queried with this property identifier, Application will get a
	 * {@link Boolean} object.
	 * </p>
	 */
	public static final int PROPERTY_IS_HEP_PURCHASED = 1037;
}
