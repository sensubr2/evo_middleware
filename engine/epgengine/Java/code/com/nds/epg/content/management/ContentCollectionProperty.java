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
 *  File Name           :  ContentCollectionProperty.java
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
import com.nds.core.epg.content.management.ContentCollectionPropertyImpl;
//[FEATURE_FOLDER_SUPPORT_END]//
import com.nds.core.FeatureNotSupportedException;

/**
 * <code>ContentCollectionProperty</code> provides methods to set and get Content
 * Collection properties.
 * 
 */

public abstract class ContentCollectionProperty {

	protected ContentCollectionProperty() {
		/*
		 * Protected constructor
		 */
	}

	/**
	 * Method to get the <code>ContentCollectionProperty</code> object with
	 * default values.
	 * 
	 * @return <code>ContentCollectionProperty</code> object.
	 * 
	 */
	public static ContentCollectionProperty getContentCollectionProperty() {
//[FEATURE_FOLDER_SUPPORT_START]//	
		if (FeatureNotSupportedException.featureEnabled){
			return new ContentCollectionPropertyImpl();
		}
		else
//[FEATURE_FOLDER_SUPPORT_END]//
		{
		throw new FeatureNotSupportedException(FeatureNotSupportedException.FEATURE_FOLDER_SUPPORT);
		}		
	}

	/**
	 * set Collection Property.
	 * 
	 * @param property
	 *            corresponds to the property type.
	 * @param value
	 *            Object associated with the property type
	 * @see {@link ContentCollectionPropertyType} for the valid combinations
	 * @throws IllegalArgumentException
	 *             if the property type and object are not a valid combination
	 * 
	 */
	public abstract void setProperty(int property, Object value);

	/**
	 * Method to get the property information.
	 * 
	 * @param property
	 *            the property type
	 * 
	 * @return Object associated with the property.
	 * @see {@link ContentCollectionPropertyType}
	 */
	public abstract Object getProperty(int property);

}
