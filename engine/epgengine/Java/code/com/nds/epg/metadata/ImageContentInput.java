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
 *  File Name           :  ImageContentInput.java
 *  Author              :  Surendra Singh
 *  Originated          :
 *
 * Description          : Class to provide data input
 ******************************************************************************/
package com.nds.epg.metadata;

import com.nds.core.FeatureNotSupportedException;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.appbase.Locator;

/**
 * <p>
 * <code>ImageContentInput</code> is interface to provide the methods and constants to
 * application for quering data.
 * </p>
 * This interface provides set and get methods to application for querying data.
 * If application sets {@link MetadataFilterTypes} of {@link IMAGE_CONTENT_INPUT}
 * then needs to pass array of ImageContentInput object as value for filter.
 */
public class ImageContentInput {
	private Locator locator;

	private String dataURL;

	public ImageContentInput() {
//[FEATURE_METADATA_IMAGE_CACHING_START]//
		if (FeatureNotSupportedException.featureEnabled) {
			this.dataURL = null;
			this.locator = null;
		} else
//[FEATURE_METADATA_IMAGE_CACHING_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_METADATA_IMAGE_CACHING);
		}
	}

	/**
	 * Method to get set locator.
	 * 
	 * @throws IllegalArgumentException
	 *             if locator is null
	 * @throws InvalidLocatorException
	 *             if locator type is LOCATOR_TYPE_UNKNOWN or
	 *             LOCATOR_TYPE_LINK_EVENT
	 * @return void.
	 */
	public void setLocator(Locator locator) throws InvalidLocatorException {
		if (locator == null) {
			throw new IllegalArgumentException();
		}
		switch (locator.getType()) {
		case Locator.LOCATOR_TYPE_DVB_SERVICE:
		case Locator.LOCATOR_TYPE_DVB_REF_SERVICE:
		case Locator.LOCATOR_TYPE_DVB_TS_SERVICE:
		case Locator.LOCATOR_TYPE_DVB_EVENT:
		case Locator.LOCATOR_TYPE_DVB_REF_EVENT:
		case Locator.LOCATOR_TYPE_DVB_TS_EVENT:
		case Locator.LOCATOR_TYPE_XTV_EVENT:
		case Locator.LOCATOR_TYPE_IP_EVENT:
		case Locator.LOCATOR_TYPE_HND_OBJECT:
		case Locator.LOCATOR_TYPE_GROUP_CONTENT:
			this.locator = locator;
			break;
		default:
			throw new InvalidLocatorException(0, "Invalid Locator Type.");
		}
	}

	/**
	 * Method to get the locator, for identifying this content.
	 *
	 * @return the Locator.
	 */
	public Locator getLocator() {
		return this.locator;
	}
	/**
	 * This method will return proper content id only if set previously using
	 * setUrl() function. Hence this is not a mandatory function call and this
	 * will be set only if Application has set the value previously.
	 *
	 * @return dataURL
	 */
	public String getUrl() {
		return this.dataURL;
	}

	/**
	 * Method to set URL to query data from Cache Data base. this is an optional
	 * field to query chache data. this property will be used if Application
	 * sets Acquire on demand property
	 * {@link MetadataFilterTypes#ACQUIRE_ON_DEMAND} and data is not available
	 * in cache.
	 *
	 * @param url
	 * @throws NullPointerException
	 *             if string object is null.
	 */
	public void setUrl(String url) throws NullPointerException {
		if (url != null) {
			this.dataURL = url;
		} else {
			throw new NullPointerException();
		}
	}
}
