/* ***************************************************************************
 *  Copyright (c) 2002  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine
 *  Task/Module Name    :  com.nds.epg.content.management
 *  File Name           :  ContentCollectionFactory.java
 *  Author              :  Asha Thampi
 *  Originated          :  
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *  $Revision:     $$Author:     $$Date:   Oct 22 2012 12:00:02  $
 *
 ******************************************************************************/

package com.nds.epg.content.management;
//[FEATURE_FOLDER_SUPPORT_START]//
import com.nds.core.epg.content.management.ContentCollectionFactoryImpl;
//[FEATURE_FOLDER_SUPPORT_END]//
import com.nds.core.FeatureNotSupportedException;
/**
 * <p>
 * <code>ContentCollectionFactory</code> class is a singleton class that is used
 * to create different types of ContentCollection objects.
 * 
 * </p>
 */
public abstract class ContentCollectionFactory {

	/**
	 * Indicates the collection type is a virtual folder for grouping content.
	 */

	public static final int CONTENT_COLLECTION_TYPE_FOLDER = 1;

	private static ContentCollectionFactory _Instance = null;

	protected ContentCollectionFactory() {
		/*
		 * Protected constructor
		 */
	}

	/**
	 * Method returns Singleton ContentCollectionFactory.
	 * 
	 * @return an Instance of the ContentCollectionFactory.
	 */
	public static ContentCollectionFactory getInstance() {
	//[FEATURE_FOLDER_SUPPORT_START]//
		if (FeatureNotSupportedException.featureEnabled){
			if (_Instance == null) {
				_Instance = new ContentCollectionFactoryImpl();
			}
			return _Instance;
		}
		else
	//[FEATURE_FOLDER_SUPPORT_END]//
		{
			throw new FeatureNotSupportedException(FeatureNotSupportedException.FEATURE_FOLDER_SUPPORT);
		}
	}

	/**
	 * Method will return the Content collection which is created according to
	 * the ContentCollection properties set in the ContentCollectionProperty
	 * object.
	 * 
	 * @param collectionType
	 *            specify the type of collection.
	 * @param collectionProperty
	 *            Object containing the properties to be set for the collection
	 *            at time of creation.
	 * @return the ContentCollection created.
	 * @throws IllegalArgumentException
	 *             if the properties are not set correctly.
	 * @throws ContentCollectionException
	 *             if ContentCollection could not be created.
	 */
	public abstract ContentCollection createContentCollection(
			int collectionType, ContentCollectionProperty collectionProperty)
			throws ContentCollectionException;
}
