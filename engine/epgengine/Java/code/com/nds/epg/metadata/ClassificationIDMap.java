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
 *  Task/Module Name    :  com.nds.core.epg.metadata
 *  File Name           :  ClassificationIDMap.java
 *  Author              :  Basavant
 *  Originated          :
 *
 ******************************************************************************/
package com.nds.epg.metadata;

/**
 * <code>ClassificationIDMap</code> provides interface to application for getting node
 * list belongs to a classification. 
 * 
 * <p>
 * Application can get <code>ClassificationIDMap</code> object through a previous query to
 * {@link MetadataDescriptor#getProperty(int)} corresponding to property type
 * {@link MetadataPropertyType#PROPERTY_CLASSIFICATION_ID_MAP}
 * </p>
 */
public interface ClassificationIDMap {

	/**
	 * Method to get the classificationkey associated with RequestInfo#CLASSIFICATION_ID_LOOKUP query.
	 * 
	 * @return the vod classification key.
	 */
    public String getClassificationKey();

	/**
	 * Method to get the list of nodes associated with this classificationkey.
	 * 
	 * @return the MetadataList of type ClassificationNode.
	 * @throws MetadataException
	 *             If getting the list fails.
	 * @see MetadataList
	 */
	public MetadataList getClassificationNodes() throws MetadataException;
}
//[FEATURE_RICH_METADATA_END]//
