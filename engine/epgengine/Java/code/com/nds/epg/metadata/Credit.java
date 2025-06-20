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
 *  File Name           :  Credit.java
 *  Author              :  Abhoy Goyal
 *  Originated          :  
 *
 ******************************************************************************/
package com.nds.epg.metadata;

/**
 * <code>Credit</code> provides interface to application for getting the credit
 * related information present in the content like actor/director name, person
 * given name, list of media associated with this credit etc.
 * 
 * <p>
 * Application can get a list of <code>Credit</code> object as part of
 * {@link MetadataList} through a previous query to
 * {@link MetadataDescriptor#getProperty(int)} corresponding to property type
 * {@link MetadataPropertyType#PROPERTY_CREDIT_LIST}
 * </p>
 */
public interface Credit {

	/**
	 * Constant to indicate that the credit is of type Actor.
	 */
	public static final int ACTOR = 1;

	/**
	 * Constant to indicate that the credit is of type Director.
	 */
	public static final int DIRECTOR = 2;

	/**
	 * Constant to indicate that the credit is of type producer.
	 */
	public static final int PRODUCER = 3;

	/**
	 * Constant to indicate that the credit is of type writer.
	 */
	public static final int WRITER = 4;

	/**
	 * Constant to indicate that the credit is of type music group.
	 */
	public static final int MUSIC_GROUP = 5;

	/**
	 * Constant to indicate that the credit is of type editor in chief.
	 */
	public static final int EDITOR_IN_CHIEF = 6;

	/**
	 * Constant to indicate that the credit is of type cinematography.
	 */
	public static final int CINEMATOGRAPHY = 7;

	/**
	 * Constant to indicate that the credit is of type screenplay.
	 */
	public static final int SCREENPLAY = 8;

	/**
	 * Constant to indicate that the credit is of type production company.
	 */
	public static final int PRODUCTION_COMPANY = 9;

	/**
	 * Constant to indicate that the credit is of type assistant Director.
	 */
	public static final int ASSISTANT_DIRECTOR = 10;

	/**
	 * Constant to indicate that the credit is of type guest.
	 */
	public static final int GUEST = 11;

	/**
	 * Method to get the credit type.
	 * 
	 * <p>
	 * Credits are of following types:
	 * <ol>
	 * <li>{@link #ACTOR}</li>
	 * <li>{@link #DIRECTOR}</li>
 	 * <li>{@link #PRODUCER}</li>
	 * <li>{@link #WRITER}</li>
 	 * <li>{@link #MUSIC_GROUP}</li>
	 * <li>{@link #EDITOR_IN_CHIEF}</li>
 	 * <li>{@link #CINEMATOGRAPHY}</li>
	 * <li>{@link #SCREENPLAY}</li>
 	 * <li>{@link #PRODUCTION_COMPANY}</li>
	 * <li>{@link #ASSISTANT_DIRECTOR}</li>
 	 * <li>{@link #GUEST}</li>
	 * </ol>
	 * </p>
	 * 
	 * @return the creditType
	 */
	public int getType();

	/**
	 * Method to get the person title.
	 * 
	 * @return the personTitle
	 */
	public String getPersonTitle();

	/**
	 * Method to get the person given name.
	 * 
	 * @return the personGivenName
	 */
	public String getPersonGivenName();

	/**
	 * Method to get the person family name.
	 * 
	 * @return the personFamilyName
	 */
	public String getPersonFamilyName();

	/**
	 * Method to get the credit organisation name.
	 * 
	 * @return the organisationName.
	 */
	public String getOrganisationName();

	/**
	 * Method to get the list of media associated with this credit.
	 * 
	 * @return the mediaList.
	 * @throws MetadataException
	 *             If getting the list fails.
	 * @see MetadataList
	 */
	public MetadataList getMediaList() throws MetadataException;
}
//[FEATURE_RICH_METADATA_END]//
