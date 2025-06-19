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
 *  File Name           :  Classification.java
 *  Author              :  Abhoy Goyal
 *  Originated          :  
 *
 ******************************************************************************/
package com.nds.epg.metadata;

/**
 * <code>Classification</code> provides interface for application to access
 * different properties.
 * 
 * <p>
 * Application can get a list of <code>Classification</code> object as part of
 * {@link MetadataList} through a previous query to
 * {@link MetadataDescriptor#getProperty(int)} corresponding to property type
 * {@link MetadataPropertyType#PROPERTY_BASE_CLASSIFICATION} for request type
 * {@link RequestInfo#CLASSIFICATION_HIERARCHY} <br>
 * or <br>
 * <code>Classification</code> object through a previous query to
 * {@link MetadataDescriptor#getProperty(int)} corresponding to property type
 * {@link MetadataPropertyType#PROPERTY_BASE_CLASSIFICATION} for request type
 * {@link RequestInfo#CLASSIFICATION_DETAIL}
 * </p>
 */
public interface Classification {

	/**
	 * Method to get the classification key.
	 * 
	 * @return the classificationKey.
	 */
	public String getClassificationKey();

	/**
	 * Method to get the classification name.
	 * 
	 * @return the classificationName.
	 */
	public String getName();

	/**
	 * Method to return the short name for this classification.
	 * 
	 * @return the shortClassificationName
	 */
	public String getShortName();

	/**
	 * Method to get the classification type.
	 * 
	 * <p>
	 * Well known classification types are:
	 * <ol>
	 * <li>{@link ClassificationTypes#GENRE}</li>
	 * <li>{@link ClassificationTypes#LABEL}</li>
	 * <li>{@link ClassificationTypes#EDITORIALLY_CONTROLLED}</li>
	 * <li>{@link ClassificationTypes#ASK_PARENT}</li>
	 * <li>{@link ClassificationTypes#RECOMMENDATIONS}</li>
	 * <li>{@link ClassificationTypes#BARKER}</li>
	 * <li>{@link ClassificationTypes#PROMOTIONS}</li>
	 * </ol>
	 * </p>
	 * 
	 * @return the classificationType
	 * @see ClassificationTypes
	 */
	public int getType();

	/**
	 * Method to get the parental rating associated with this classification.
	 * 
	 * @return the parentalRating.
	 */
	public int getParentalRating();

	/**
	 * Method to return whether this classification is an adult classification
	 * or not.
	 * 
	 * <p>
	 * <strong>NOTE:</strong> This field is independent of
	 * {@link #getParentalRating()} return value. Server is responsible for
	 * filling this information and return it as part of response. This value
	 * will not be determined at the client STBs.
	 * </p>
	 * 
	 * @return true/false.
	 */
	public boolean isAdult();

	/**
	 * Method to return whether this classification should be displayed to
	 * viewer or not.
	 * 
	 * <p>
	 * <strong>NOTE:</strong> Server is responsible for filling this information
	 * and return it as part of response. This value will not be determined at
	 * the client STBs.
	 * </p>
	 * 
	 * @return true/false.
	 */
	public boolean isHidden();

	/**
	 * Method to return whether this classification is default peer
	 * classification or not.
	 * 
	 * @return true/false.
	 */
	public boolean isDefault();

	/**
	 * Method to get the media list associated with this classification.
	 * 
	 * @return the mediaList.
	 * @throws MetadataException
	 *             If getting the list fails.
	 * @see MetadataList
	 */
	public MetadataList getMediaList() throws MetadataException;
	
	/**
	 * Method to get the sub classification list associated with this classification.
	 * 
	 * @return the MetadataDescriptorList.
	 * @throws MetadataException
	 *             If getting the list fails.
	 * @see MetadataDescriptorList
	 */
	public MetadataDescriptorList getSubClassificationList() throws MetadataException;
	
	/**
	 * Method to get the recommendation attributes for this classification.
	 * 
	 * <p>
	 * This property will be useful in case of CONTEXTUAL RECOMMENDATIONS where
	 * application shall pass back this property back to the server for getting
	 * recommendations for this classification.
	 * </p>
	 * 
	 * @return the recAttributes
	 */
	public String getRecommendationAttributes();
}
//[FEATURE_RICH_METADATA_END]//
