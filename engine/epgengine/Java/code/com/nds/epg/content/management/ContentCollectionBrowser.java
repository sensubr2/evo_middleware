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
 *  File Name           :  ContentCollectionBrowser.java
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
import com.nds.core.epg.content.management.ContentCollectionBrowserImpl;
//[FEATURE_FOLDER_SUPPORT_END]//
import com.nds.core.FeatureNotSupportedException;
/**
 * The ContentCollectionBrowser provides methods for browsing through the list
 * of ContentCollection available on the STB. It provides a list iterator
 * interface for getting the ContentCollection information
 * 
 * 
 */
public abstract class ContentCollectionBrowser {

    private static ContentCollectionBrowser _Instance = null;
		
	protected ContentCollectionBrowser() {
		/*
		 * Protected constructor
		 */
	}		
	/**
	 * Method to get instance of singleton <code>ContentCollectionBrowser</code>
	 * class
	 * 
	 * <p>
	 * <code>ContentCollectionBrowser</code> is a singleton class which manage
	 * access to content collections available to user.
	 * </p>
	 * 
	 * @return the instance of <code>ContentCollectionBrowser</code>.
	 */
	public static ContentCollectionBrowser getInstance() {
		//[FEATURE_FOLDER_SUPPORT_START]//
		if (FeatureNotSupportedException.featureEnabled){
			if (_Instance == null) {
				_Instance = new ContentCollectionBrowserImpl();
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
	 * Method will return an iterator for iterating through the list of
	 * available content collections based on a given filter criteria.
	 * 
	 * @param ContentCollectionFilter
	 *            the filter specifying the criteria for querying the content
	 *            collection list.
	 * 
	 * @return ContentIterator.
	 * @throws IllegalArgumentException
	 * 			if the collectionFilter is null.
	 */
	public abstract ContentIterator getContentIterator(
			ContentCollectionFilter collectionFilter);

}
