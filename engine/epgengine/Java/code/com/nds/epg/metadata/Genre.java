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
 *  File Name           :  Genre.java
 *  Author              :  Abhoy Goyal
 *  Originated          :  
 *
 ******************************************************************************/
package com.nds.epg.metadata;

import com.nds.epg.si.event.DVBEventCategory;
import com.nds.epg.si.event.EventCategory;

/**
 * <code>Genre</code> provides interface to application for accessing the genre
 * related information.
 * 
 * <p>
 * Application can get a list of <code>Genre</code> object as part of
 * {@link MetadataList} through a previous query to
 * {@link MetadataDescriptor#getProperty(int)} corresponding to property type
 * {@link MetadataPropertyType#PROPERTY_GENRE_LIST}
 * </p>
 */
public interface Genre {

	/**
	 * Method to get the category object.
	 * 
	 * @return the contentCategory.
	 * @see EventCategory
	 * @see DVBEventCategory
	 */
	public EventCategory getCategory();

	/**
	 * Method to get the genre name.
	 * 
	 * <p>
	 * This is the broadcaster defined genre string for it to be displayed to
	 * the viewer.
	 * </p>
	 * 
	 * @return the type.
	 */
	public String getName();
}
//[FEATURE_RICH_METADATA_END]//
