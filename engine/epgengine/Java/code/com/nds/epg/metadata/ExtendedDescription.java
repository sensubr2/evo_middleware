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
 *  File Name           :  ExtendedDescription.java
 *  Author              :  Abhoy Goyal
 *  Originated          :  
 *
 ******************************************************************************/
package com.nds.epg.metadata;

/**
 * <code>ExtendedDescription</code> provides interface for application to access
 * the extended description of a content/offer/classification.
 * 
 * <p>
 * <strong>NOTE: </strong>This is used in project specific use cases where only
 * Application is aware what is the key and the corresponding value.
 * </p>
 * 
 * <p>
 * Application can get a list of <code>ExtendedDescription</code> object as part
 * of {@link MetadataList} through a previous query to
 * {@link MetadataDescriptor#getProperty(int)} corresponding to property type
 * {@link MetadataPropertyType#PROPERTY_EXTENDED_DESCRIPTION_LIST}
 * </p>
 */
public interface ExtendedDescription {

	/**
	 * Method to get the extended description key.
	 * 
	 * @return the descKey
	 */
	String getKey();

	/**
	 * Method to get the extended description value corresponding to the key
	 * returned by {@link #getKey()}.
	 * 
	 * @return the descValue
	 */
	String getValue();
}
//[FEATURE_RICH_METADATA_END]//
