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
 *  Task/Module Name    :  com.nds.epg.metadata
 *  File Name           :  ContentDRMDetails.java
 *  Author              :  Abhoy Goyal
 *  Originated          :  
 *
 ******************************************************************************/
package com.nds.epg.metadata;

/**
 * <code>ContentDRMDetails</code> provides interface for application to access
 * the various DRM attributes of a content like is content free, or subscription
 * or price of the content if it a paid content etc.
 * 
 * <p>
 * Application can get <code>ContentDRMDetails</code> object through a previous
 * query to {@link MetadataDescriptor#getProperty(int)} corresponding to
 * property type {@link MetadataPropertyType#PROPERTY_CONTENT_DRM_FLAGS}
 * </p>
 */
public interface ContentDRMDetails {

	/**
	 * Method to get the DRM detail for this content.
	 * 
	 * @return the drmDetail object i.e. {@link DRMDetails}
	 */
	public DRMDetails getDRMDetails();

	/**
	 * Method to return the end date and time of the latest current offer
	 * associated with the content.
	 * 
	 * @return the offerEndDateTime
	 */
	public long getOfferEndDateTime();
}
//[FEATURE_RICH_METADATA_END]//
