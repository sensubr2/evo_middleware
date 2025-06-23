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
 *  File Name           :  AutoGroupCriteria.java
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
import com.nds.core.epg.content.management.AutoGroupCriteriaImpl;
//[FEATURE_FOLDER_SUPPORT_END]//
import com.nds.epg.si.event.EventCategory;
import com.nds.core.FeatureNotSupportedException;
/**
 * <p>
 * <code>AutoGroupCriteria</code> provides methods for setting the options for
 * automatic grouping of events to a particular content collection. Example: if
 * the automatic grouping for genre type is set for a folder, all events
 * belonging to that genre will automatically be presented under the folder
 * whenever booked or recorded. The AutoGroupCriteria is set as part of
 * {@link ContentCollectionProperty} associated with a folder.
 * </p>
 * 
 */

public abstract class AutoGroupCriteria {

	/*
	 * Protected constructor
	 */
	protected AutoGroupCriteria() {
		// TDB
	}

	/**
	 * Method returns the instance of AutoGroupCriteria with default values.
	 * 
	 * @return AutoGroupCriteria Object
	 */
	static public AutoGroupCriteria getAutoGroupCriteria() {
	
	//[FEATURE_FOLDER_SUPPORT_START]//
		if (FeatureNotSupportedException.featureEnabled){
			return new AutoGroupCriteriaImpl();
		}
		else
	//[FEATURE_FOLDER_SUPPORT_END]//
		{
			throw new FeatureNotSupportedException(FeatureNotSupportedException.FEATURE_FOLDER_SUPPORT);
		}
	}

	/**
	 * Enables the auto grouping by genre. If this is set for a particular
	 * {@link Folder}, events belonging to the genre will automatically get
	 * added to the folder when recorded.
	 * 
	 * @param evtCategory
	 *            Object representing the different genre to be set for this
	 *            criteria.
	 * 
	 * 
	 * 
	 * @throws IllegalArgumentException
	 *             If the EventCategory is not valid.
	 */
	public abstract void setEventCategory(EventCategory evtCategory);

	/**
	 * Gets the event category value, if set previously.
	 * 
	 * @returns EventCategory Value representing the different genre. If not set
	 *          previously it will return null.
	 * 
	 * 
	 */

	public abstract EventCategory getEventCategory();

	/**
	 * Method to set the auto grouping based on
	 * {@link com.nds.epg.xtvsi.XTVFilterType} Example : if the filter type is
	 * set as {@link com.nds.epg.xtvsi.XTVFilterType#IPPV} all items on disk and
	 * new recordings which are IPPV will be presented under the folder for
	 * which this is set.
	 * 
	 * @param eventFilterType
	 *            corresponds to {@link com.nds.epg.xtvsi.XTVFilterType}
	 * @throws IllegalArgumentException
	 *             if the filter type is not valid.
	 */
	public abstract void setEventFilterType(int eventFilterType);

	/**
	 * Method to get the bookingType set with this object. If not set previously
	 * it will return {@link com.nds.epg.xtvsi.XTVFilterType#NONE}
	 */
	public abstract int getEventFilterType();

}
