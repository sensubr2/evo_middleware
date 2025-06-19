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
 *  File Name           :  StarRatings.java
 *  Author              :  Prakash Kumar
 *  Originated          :  
 *
 ******************************************************************************/
package com.nds.epg.metadata;

/**
 * <code>StarRatings</code> provides interface for application to access
 * the star rating values of a content/offer/classification.
 * 
 * <p>
 * <strong>NOTE: </strong>This is used in project specific use cases where only
 * Application is aware what is the key and the corresponding value.
 * </p>
 * 
 * <p>
 * Application can get a list of <code>StarRatings</code> object as part
 * of {@link MetadataList} through a previous query to
 * {@link MetadataDescriptor#getProperty(int)} corresponding to property type
 * {@link MetadataPropertyType#PROPERTY_STAR_RATINGS}
 * </p>
 */
public interface StarRatings {

	/**
	 * Method to get the star ratings key.
	 * 
	 * @return the descKey
	 */
	String getKey();

	/**
	 * Method to get the star ratings value corresponding to the key
	 * returned by {@link #getKey()}.
	 * 
	 * @return the descValue
	 */
	int getValue();
}
//[FEATURE_RICH_METADATA_END]//
