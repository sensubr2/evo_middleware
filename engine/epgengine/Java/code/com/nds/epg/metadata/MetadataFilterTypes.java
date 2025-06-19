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
 *  File Name           :  MetadataFilterTypes.java
 *  Author              :  Abhoy Goyal
 *  Originated          :
 *
 ******************************************************************************/
package com.nds.epg.metadata;

import com.nds.epg.appbase.ISO639Lang;
import com.nds.epg.appbase.Locator;

/**
 * <code>MetadataFilterTypes</code> provides different filter types to
 * application for requesting the metadata for.
 */
public interface MetadataFilterTypes {

	/* NOTE: THESE CONSTANTS NEEDS TO HAVE THE SAME VALUE AS DEFINED IN APIMDM.C */
	/**
	 * @deprecated replaced by {@link #LOCATOR}
	 *             <P>
	 *             Constant to indicate that the filter type is content id.
	 * 
	 *             <p>
	 *             When application is setting this as the filter type, they
	 *             need to pass {@link String} object as the corresponding value
	 *             for it.
	 *             </p>
	 * 
	 *             <p>
	 *             When set application will get the metadata corresponding to
	 *             the content indicated by the value provided with this filter.
	 *             </p>
	 *             </P>
	 */
	public static final int CONTENT_ID = 0;

	/**
	 * @deprecated replaced by {@link #LOCATOR}
	 *             <P>
	 *             Constant to indicate that the filter type is content instance
	 *             id.
	 * 
	 *             <p>
	 *             When application is setting this as the filter type, they
	 *             need to pass {@link String} object as the corresponding value
	 *             for it.
	 *             </p>
	 * 
	 *             <p>
	 *             When set application will get the metadata corresponding to
	 *             the content indicated by the value provided with this filter.
	 *             </p>
	 *             </P>
	 */
	public static final int CONTENT_INSTANCE_ID = 1;

	/**
	 * Constant to indicate that the filter type is offer id.
	 *
	 * <p>
	 * When application is setting this as the filter type, they need to pass
	 * {@link Long} object as the corresponding value for it.
	 * </p>
	 *
	 * <p>
	 * When set application will get the metadata corresponding to the offer
	 * indicated by the value provided with this filter.
	 * </p>
	 */
	public static final int OFFER_ID = 2;

	/**
	 * @deprecated replaced by {@link #LOCATOR}
	 *             <P>
	 *             Constant to indicate that the filter type is group id.
	 *
	 *             <p>
	 *             When application is setting this as the filter type, they need to pass
	 *             {@link String} object as the corresponding value for it.
	 *             </p>
	 *
	 *             <p>
	 *             When set application will get the metadata corresponding to the group
	 *             indicated by the value provided with this filter.
	 *             </p>
	 *             </P>
	 */
	public static final int GROUP_ID = 3;

	/**
	 * Constant to indicate that the filter type is language.
	 *
	 * <p>
	 * When application is setting this as the filter type, they need to pass
	 * {@link ISO639Lang} object as the corresponding value for it.
	 * </p>
	 *
	 * <p>
	 * When set application will get the metadata encoded corresponding to the
	 * value provided with this filter.
	 * </p>
	 */
	public static final int LANGUAGE = 4;

	/**
	 * Constant to indicate that the filter type is currency.
	 *
	 * <p>
	 * When application is setting this as the filter type, they need to pass
	 * {@link String} object as the corresponding value for it.
	 * </p>
	 *
	 * <p>
	 * When set application will get the metadata corresponding to the offer
	 * indicated by the value provided with this filter.
	 * </p>
	 */
	public static final int CURRENCY = 5;

	/**
	 * Constant to indicate that the filter type is ca system id.
	 *
	 * <p>
	 * When application is setting this as the filter type, they need to pass
	 * {@link Long} object as the corresponding value for it.
	 * </p>
	 *
	 * <p>
	 * When set application will get the metadata corresponding to the offer
	 * indicated by the value provided with this filter.
	 * </p>
	 */
	public static final int CA_SYSTEM_ID = 6;

	/**
	 * Constant to indicate that the filter type is classification id.
	 *
	 * <p>
	 * When application is setting this as the filter type, they need to pass
	 * {@link String} object as the corresponding value for it.
	 * </p>
	 *
	 * <p>
	 * When set application will get the metadata corresponding to the
	 * classification indicated by the value provided with this filter.
	 * </p>
	 */
	public static final int CLASSIFICATION_ID = 7;

	/**
	 * Constant to indicate that the filter type is skip index.
	 *
	 * <p>
	 * When application is setting this as the filter type, they need to pass
	 * {@link Integer} object as the corresponding value for it.
	 * </p>
	 */
	public static final int SKIP_INDEX = 8;

	/**
	 * Constant to indicate that the filter type is count.
	 *
	 * <p>
	 * When application is setting this as the filter type, they need to pass
	 * {@link Integer} object as the corresponding value for it.
	 * </p>
	 */
	public static final int COUNT = 9;

	/**
	 * Constant to indicate that the filter type is locator.
	 * 
	 * <p>
	 * When application is setting this as the filter type, they need to pass
	 * {@link Locator} object as the corresponding value for it.
	 * </p>
	 * 
	 * <p>
	 * When set application will get the metadata corresponding to the content
	 * indicated by the value provided with this filter.
	 * </p>
	 * 
	 * @see RequestInfo
	 */
	public static final int LOCATOR = 10;

	/**
	 * Constant to indicate that the filter type is adult filter.
	 *
	 * <p>
	 * When application is setting this as the filter type, they need to pass
	 * {@link Boolean} object as the corresponding value for it.
	 * </p>
	 *
	 * <p>
	 * When set application will get the metadata corresponding to the adult
	 * field indicated by the value provided with this filter.
	 * </p>
	 */
	public static final int TYPE_ADULT_FLAG = 11;

	/**
	 * Constant to indicate that the filter type is parental rating.
	 *
	 * <p>
	 * When application is setting this as the filter type, they need to pass
	 * {@link Integer} object as the corresponding value for it.
	 * </p>
	 *
	 * <p>
	 * When set application will get the metadata corresponding to the parental
	 * rating indicated by the value provided with this filter.
	 * </p>
	 */
	public static final int TYPE_PARENTAL_RATING = 12;

	/**
	 * Constant to indicate that the filter type is catalogue id.
	 *
	 * <p>
	 * When application is setting this as the filter type, they need to pass
	 * {@link String} object as the corresponding value for it.
	 * </p>
	 *
	 * <p>
	 * When set application will get the metadata corresponding to the catalogue
	 * indicated by the value provided with this filter.
	 * </p>
	 */
	public static final int TYPE_CATALOGUE_ID = 13;

	/**
	 * Constant to indicate that the filter type is expand levels.
	 *
	 * <p>
	 * When application is setting this as the filter type, they need to pass
	 * {@link Integer} object as the corresponding value for it.
	 * </p>
	 */
	public static final int TYPE_EXPAND_LEVELS = 14;

	/**
	 * Constant to indicate that the filter type is profile id.
	 *
	 * <p>
	 * When application is setting this as the filter type, they need to pass
	 * {@link String} object as the corresponding value for it. <br>
	 * When provided, filtered contents based on this specific profile.
	 * </p>
	 */
	public static final int TYPE_PROFILE_ID = 15;

	/**
	 * Constant to indicate that the filter type is region id.
	 *
	 * <p>
	 * When application is setting this as the filter type, they need to pass
	 * {@link String} object as the corresponding value for it. <br>
	 * When provided, filtered contents based on this specific region.
	 * </p>
	 */
	public static final int REGION_ID = 16;

	/**
	 * Constant to indicate that the filter type is classification key.
	 *
	 * <p>
	 * When application is setting this as the filter type, they need to pass
	 * {@link String} object as the corresponding value for it.
	 * </p>
	 *
	 * <p>
	 * When set application will get the metadata corresponding to the
	 * classification indicated by the value provided with this filter.
	 * </p>
	 */
	public static final int CLASSIFICATION_KEY = 17;

	/**
	 * Constant to indicate that the filter type is version.
	 * 
	 * <p>
	 * When application is setting this as the filter type, they need to pass
	 * {@link String} object as the corresponding value for it.
	 * </p>
	 * 
	 * <p>
	 * This filter shall be used with {@link RequestInfo#CATALOGUE_ID} request
	 * type only. Application can use this filter to manage different catalogue
	 * ID to avoid the conflict between two different version of software like
	 * CMDC and OIG.
	 * </p>
	 * 
	 * @see RequestInfo
	 */
	public static final int VERSION = 18;

    /** These type constants are not exposed to EPG as they are not required as of now
    * 
    * public static final int OTHER_IDENTIFIER		= 19;
    * public static final int CONTENT_IDENTIFIER	= 20;
    * 
    * These are being used by MDM in _API_MDM_FILTER_TYPE_
    */

	/**
	 * Constant to indicate that the filter type is to set filter type for
	 * dynamic classification.
	 * 
	 * <p>
	 * When application is setting this as the filter type, they need to pass
	 * array of {@link Integer} objects as the corresponding value for it. <br>
	 * When provided, filtered contents based on this CLASSIFICATION_TYPE.
	 * </p>
	 */
	public static final int CLASSIFICATION_TYPE = 21;

	/* NOTE: Filter type 19 and 20 cannot be exposed to application as they are internal to Engine.*/
	/**
	 * Constant to indicate that the filter type is purchasable.
	 * 
	 * <p>
	 * When application is setting this as the filter type, they need to pass
	 * {@link Boolean} object as the corresponding value for it.
	 * </p>
	 * 
	 * <p>
	 * When set application will get the metadata corresponding to the
	 * purchaseable field indicated by the value provided with this filter.
	 * </p>
	 */
	public static final int IS_PURCHASEABLE = 22;

	/* NOTE: Filter type 23 cannot be exposed to application as they are internal to Engine.*/
	/**
	 * Constant to indicate that the filter type is to set source type for
	 * dynamic classification.
	 * 
	 * <p>
	 * When application is setting this as the filter type, they need to pass
	 * {@link Integer} object with value on this SourceType.
	 * Metadata source could be <br>
	 * 			{@link MetadataOrigin#DEFAULT_ORIGIN}
	 * 			{@link MetadataOrigin#CACHED_PERSONALIZED_RECOMMENDATION}
	 * </p>
	 */
	public static final int METADATA_ORIGIN = 24;
	/**
	 * Constant to indicate that the filter type is classification search string.
	 *
	 * <p>
	 * When application is setting this as the filter type, they need to pass
	 * {@link String} object as the corresponding value for it.
	 * </p>
	 *
	 * <p>
	 * When set application will get the metadata corresponding to the
	 * classification indicated by the string provided with this filter.
	 * When set, CLASSIFICATION_SEARCH_FIELD_TYPE is mandatory.
	 * </p>
	 */
	public static final int CLASSIFICATION_SEARCH_STRING = 25;
	/**
	 * Constant to indicate that the filter type is classification search field type.
	 *
	 * <p>
	 * When application is setting this as the filter type, they need to
	 * pass one of the values from {@link ClassificationSearchFields} interface
	 * corresponding value for it.
	 * </p>
	 */
	public static final int CLASSIFICATION_SEARCH_FIELD_TYPE = 26;

	/**
	 * Constant to indicate that the filter type is classification search prefix type.
	 *
	 * <p>
	 * When application is setting this as the filter type, they need to pass one of the
	 * values from {@link ClassificationSearchPrefixes} object as the corresponding value for it.
	 * </p>
	 */
	public static final int CLASSIFICATION_SEARCH_PREFIX_MATCH = 27;


	/* NOTE: THESE CONSTANTS DOES NOT HAVE MAPPING WITH APIMDM.C */
	/* THESE CONSTANTS ARE DEFIEND FOR CACHE META DATA */
	/**
	 * Constant to indicate that the filter type is Acquire on demand.
	 *
	 * <p>
	 * When application is setting this as the filter type, they need to pass
	 * {@link Integer} object (with value 0 or 1) as the corresponding value for
	 * it. <br>
	 * When provided, if Image data is not cached then Middleware will query the
	 * Image data on demand.
	 * </p>
	 */
	public static final int ACQUIRE_ON_DEMAND = 101;

	/**
	 * Constant to indicate that the filter type is to indicate whether the
	 * image data need to be persisted or not
	 * 
	 * <p>
	 * When application is setting this as the filter type, they need to pass
	 * {@link Integer} object (with value 0 or 1)as the corresponding value for
	 * it. <br>
	 * When provided, if Image data is not cached and application has set
	 * {@link #ACQUIRE_ON_DEMAND} the then middleware will query Image data on
	 * demand and will persist.
	 * </p>
	 */
	public static final int TO_BE_PERSIST = 102;

	/**
	 * Constant to indicate that the filter type is Image Mask.
	 *
	 *
	 * <p>
	 * When application is setting this as the filter type, they need to pass
	 * {@link Integer} object as the corresponding value for it. <br>
	 * Example: 1 - SD Image, 2 HD Image. value of Image mask will be project
	 * specific. When provided, filtered contents based on this Image Mask.
	 * </p>
	 */
	public static final int IMAGE_MASK = 104;

	/**
	 * Constant to indicate that the filter type is Image Property ID.
	 *
	 * <p>
	 * When application is setting this as the filter type, they need to pass
	 * {@link Integer} object (with value as {@link ImagePropertyID})as the
	 * corresponding value for it. <br>
	 * When provided, filtered contents based on Image Property ID.
	 * </p>
	 */
	public static final int IMAGE_PROPERTY_ID = 105;

	/**
	 * Constant to indicate that the filter type is Image Content input.
	 *
	 * <p>
	 * When application is setting this as the filter type, they need to pass
	 * array of {@link ImageContentInput} object as the corresponding value for
	 * it. <br>
	 * When provided, filtered contents based on this.CONTENT ID and URL
	 * </p>
	 */
	public static final int IMAGE_CONTENT_INPUT = 106;
}
