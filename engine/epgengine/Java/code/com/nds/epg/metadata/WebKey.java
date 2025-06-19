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
 *  File Name           :  WebKey.java
 *  Author              :  Abhoy Goyal
 *  Originated          :  
 *
 ******************************************************************************/
package com.nds.epg.metadata;

/**
 * <code>WebKey</code> provides interfaces to application for retrieving more
 * information on the content in web.
 * 
 * <p>
 * This is helpful in scenarios where the user can get more information for the
 * content in the internet database. For example, much more information for a
 * particular movie can be provided to user on internet at http://www.imdb.com
 * </p>
 * 
 * <p>
 * Application can get a list of <code>WebKey</code> object as part of
 * {@link MetadataList} through a previous query to
 * {@link MetadataDescriptor#getProperty(int)} corresponding to property type
 * {@link MetadataPropertyType#PROPERTY_WEBKEY_LIST}
 * </p>
 */
public interface WebKey {

	/**
	 * Method to get the web key.
	 * 
	 * @return the webKey.
	 */
	public String getKey();

	/**
	 * Method to get the source name associated with the content.
	 * 
	 * @return the sourceName.
	 */
	public String getSourceName();

	/**
	 * Method to get the source logo url associated with the content.
	 * 
	 * @return the sourceLogo.
	 */
	public String getSourceLogo();

	/**
	 * Method to get the source home page associated with the content.
	 * 
	 * @return the sourceHomePage.
	 */
	public String getSourceHomePage();

	/**
	 * Method to get the source uri associated with the content to access it on
	 * the web.
	 * 
	 * @return the sourceUri.
	 */
	public String getUri();
}
//[FEATURE_RICH_METADATA_END]//
