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
 *  File Name           :  RelatedMaterial.java
 *  Author              :  Abhoy Goyal
 *  Originated          :  
 *
 ******************************************************************************/
package com.nds.epg.metadata;

import com.nds.epg.appbase.Locator;

/**
 * <code>RelatedMaterial</code> represents the location and the type of any
 * related material that can be associated to a resource
 * 
 * <p>
 * <code>RelatedMaterial</code> is useful in scenarios where user may be
 * interested in the similar kind of contents or in simpler words <b>More Like
 * this...</b> contents.
 * </p>
 * 
 * <p>
 * Application can get a list of <code>RelatedMaterial</code> object as part of
 * {@link MetadataList} through a previous query to
 * {@link MetadataDescriptor#getProperty(int)} corresponding to property type
 * {@link MetadataPropertyType#PROPERTY_RELATED_MATERIAL_LIST}
 * </p>
 */
public interface RelatedMaterial {

	/**
	 * Constant to indicate that the material is of type trailer.
	 */
	public static final int MATERIAL_CLASSIFICATION_TYPE_TRAILER = 1;

	/**
	 * Constant to indicate that the material is of type Linked PVOD.
	 */
	public static final int MATERIAL_CLASSIFICATION_TYPE_LINKED_PVOD = 2;

	/**
	 * Constant to indicate that the material is of type Alternate PVOD.
	 */
	public static final int MATERIAL_CLASSIFICATION_TYPE_ALTERNATE_PVOD = 3;
	
	/**
	 * Constant to indicate that the material is of type help video
	 */
	public static final int MATERIAL_CLASSIFICATION_TYPE_HELP_VIDEO = 4;

	/**
	 * Constant to indicate that the material is of type Restart
	 */
	public static final int MATERIAL_CLASSIFICATION_TYPE_RESTART = 7;

	/**
      * Constant to indicate that the material is of type Catchup
      */
    public static final int MATERIAL_CLASSIFICATION_TYPE_CATCHUP = 8;
	
	/**
	 * Constant to indicate that the content type is selectable.
	 */
	public static final int MATERIAL_CONTENT_TYPE_SELECTABLE = 1;

	/**
	 * Constant to indicate that the content type is Supporting.
	 */
	public static final int MATERIAL_CONTENT_TYPE_SUPPORTING = 2;

	/**
	 * Method to return the material classification type.
	 * 
	 * <p>
	 * Material could be any of the below classification types:
	 * <ol>
	 * <li>{@link #MATERIAL_CLASSIFICATION_TYPE_TRAILER}</li>
	 * <li>{@link #MATERIAL_CLASSIFICATION_TYPE_LINKED_PVOD}</li>
	 * <li>{@link #MATERIAL_CLASSIFICATION_TYPE_ALTERNATE_PVOD}</li>
	 * <li>{@link #MATERIAL_CLASSIFICATION_TYPE_HELP_VIDEO}</li>
	 * </ol>
	 * </p>
	 * 
	 * @return the classificationType
	 */
	public int getClassificationType();

	/**
	 * Method to return the content type of the material.
	 * 
	 * <p>
	 * Material could be any of the below content types:
	 * <ol>
	 * <li>{@link #MATERIAL_CONTENT_TYPE_SELECTABLE}</li>
	 * <li>{@link #MATERIAL_CONTENT_TYPE_SUPPORTING}</li>
	 * </ol>
	 * </p>
	 * 
	 * @return the materialContentType
	 */
	public int getContentType();

	/**
	 * Method to get the locator, for identifying the Material content.
	 * 
	 * 
	 * @return the Locator.
	 */
	public Locator getLocator();
}
//[FEATURE_RICH_METADATA_END]//
