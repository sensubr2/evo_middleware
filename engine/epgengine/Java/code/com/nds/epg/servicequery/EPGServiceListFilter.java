/* ******************************************************************************
 *           Copyright (c) 2006       : NDS - News Digital Systems             	*
 *                                                                             	*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              	*
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       	*
 * without whose prior written permission its contents must not be published,  	*
 * adapted or reproduced in any form or disclosed or issued to any third party.	*
 ********************************************************************************
 *                                                                             	*
 *  Project Name        :  VMEngine                                            	*
 *  Task/Module Name    :  com.nds.epg.si.service								*
 *  File Name           :  EPGServiceListFilter.java             				*
 *  Author              :  Surendra Singh                                      	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with various Service List module   *
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:   1.4  $$Author:   surendras  $$Date:   13 March 2009 13:22:18  $*
 *                                                                             	*
 ****************************************************************************** */
package com.nds.epg.servicequery;

import com.nds.core.FeatureNotSupportedException;
//[FEATURE_OPTIMIZED_SERVICE_LIST_START]//
import com.nds.core.epg.servicequery.EPGServiceListFilterImpl;
//[FEATURE_OPTIMIZED_SERVICE_LIST_END]//
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.si.service.ServiceFilter;

/**
 * <p>
 * <code>EPGServiceListFilter</code> is the Service Filter interface for the
 * EPGService List.
 * </p>
 * 
 * <p>
 * EPGServiceListFilter will provide the various types of service filtering
 * functionality for the EPG Service List.
 * </p>
 */
public abstract class EPGServiceListFilter extends EnhancedServiceFilter {
	private static final boolean featureEnabled = true;
	/**
	 * 
	 * The list retrieved by using this list type does not contain any empty
	 * slots.
	 */
	public static final int LIST_TYPE_AUTO = 1;

	/**
	 * 
	 * The list retrieved by using this list type neither contains any empty
	 * slots nor duplicate services.
	 */
	public static final int LIST_TYPE_UNIQUE = 2;

	/**
	 * Filter used to get the entire service list. This list may contain the
	 * empty slots based on how the application is using the favourite service
	 * list.
	 */
	public static final int LIST_TYPE_MANUAL = 3;

    /**
     * Filter used to get only valid service list, which found in last scan.
     * Services that are not found in last scan but stored in database
     * will not be given.
     */
    public static final int LIST_SUB_TYPE_VALID = 1;
    
    /**
     * Filter used to get all services. This list will include not found
     * services also.
     */
    public static final int LIST_SUB_TYPE_ALL = 2;

	/**
	 * Filter used to get only invalid services. Services that are not found in
	 * last scan but stored in database will be given.
	 */
	public static final int LIST_SUB_TYPE_INVALID = 3;

	/**
	 * Creates the service filter object. Note: The application should set the
	 * required filter values, to create a service filter with a valid filter.
	 */
	static public ServiceFilter getEPGServiceListFilter() {
		//[FEATURE_OPTIMIZED_SERVICE_LIST_START]//
		if (featureEnabled) {
			return new EPGServiceListFilterImpl();
		} else
		//[FEATURE_OPTIMIZED_SERVICE_LIST_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_OPTIMIZED_SERVICE_LIST);
		}
	}

	/**
	 * Get the List Type for filter.
	 * 
	 * @return the list type value.
	 */
	public abstract int getListType();

	/**
	 * Set the List Type for filter..
	 * 
	 * @param listType
	 *            List Type to set.
	 * 
	 * @throws InvalidParameterException
	 *             if the List Type is invalid
	 */
	public abstract void setListType(int listType)
			throws InvalidParameterException;

	/**
	 * Get the List Sub Type for filter.
	 * 
	 * @return the list sub type value.
	 */
	public abstract int getListSubType();

	/**
	 * Set the List Sub Type for filter..
	 * 
	 * @param listSubType
	 *            List Sub Type to set.
	 * 
	 * @throws InvalidParameterException
	 *             if the List Type is invalid
	 */
	public abstract void setListSubType(int listSubType)
			throws InvalidParameterException;
}
