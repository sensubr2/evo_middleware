//[FEATURE_METADATA_IMAGE_CACHING_START]//
/****************************************************************************
 *  Copyright (c) 2012  : NDS Ltd.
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
 *  File Name           :  ImagePropertyID.java
 *  Author              :  Surendra Singh
 *  Originated          :  
 *
 * Description          : Interface for Image property ID
 ******************************************************************************/
package com.nds.epg.metadata;

/**
 * <p>
 * <code>ImagePropertyID</code> is interface to provide the constants which
 * Application uses to get data from database.
 * </p>
 * This interface provides set and get methods to application for querying data.
 * If application sets {@link MetadataFilterTypes} of {@link IMAGE_PROPERTY_ID}
 * then needs to pass Integer object with one value as {@link ImagePropertyID} as value for it.
 */
public interface ImagePropertyID {

	/**
	 * Constant for property ID channel Logo.
	 */
	public static final int CHANNEL_LOGO = 1;

	/**
	 * Constant for property ID Credit Logo
	 */
	public static final int CREDITS_LOGO = 2;

	/**
	 * Constant for property ID Thumbnail.
	 */
	public static final int THUMBNAIL = 3;

	/**
	 * Constant for property ID Poster.
	 */
	public static final int POSTER = 4;

}
//[FEATURE_METADATA_IMAGE_CACHING_END]//