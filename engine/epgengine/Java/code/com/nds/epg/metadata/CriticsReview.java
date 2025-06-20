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
 *  File Name           :  CriticsReview.java
 *  Author              :  Abhoy Goyal
 *  Originated          :  
 *  Description         :  This class represents critics review string.	
 *
 *
 ******************************************************************************/
package com.nds.epg.metadata;

/**
 * <code>CriticsReview</code> provides interface to application for accessing
 * the critics review and comments for the selected content.
 * 
 * <p>
 * Application can get a list of <code>CriticsReview</code> object as part of
 * {@link MetadataList} through a previous query to
 * {@link MetadataDescriptor#getProperty(int)} corresponding to property type
 * {@link MetadataPropertyType#PROPERTY_CRITICS_REVIEW_LIST}
 * </p>
 * <p>
 * <strong>NOTE:</strong> Critics review is represented as plain text stored in
 * the server with no manipulation performed at the STB end.
 * </p>
 */
public interface CriticsReview {

	/**
	 * Method returns the critics review string.
	 * 
	 * @return the criticsReview
	 */
	public String getCriticsReview();
}
//[FEATURE_RICH_METADATA_END]//
