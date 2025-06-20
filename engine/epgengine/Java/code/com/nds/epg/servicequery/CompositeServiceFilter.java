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
 *  File Name           :  CompsiteServiceFilter.java    						*
 *  Author              :  Surendra Singh                                       *
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with various SI module	          	*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:   1.5  $$Author:   surendras  $$Date:   Apr 30 2007 12:28:18  $ 	*
 *                                                                             	*
 ****************************************************************************** */
package com.nds.epg.servicequery;

import com.nds.core.FeatureNotSupportedException;
import com.nds.epg.si.service.ServiceFilter;
//[FEATURE_OPTIMIZED_SERVICE_LIST_START]//
import com.nds.core.epg.servicequery.CompositeServiceFilterImpl;
//[FEATURE_OPTIMIZED_SERVICE_LIST_END]//

/**
 * <p>
 * <code>CompositeServiceFilter</code> is the Filter interface for the DVB
 * Service database.
 * </p>
 * 
 * <p>
 * The application should add the required filter in CompositeServiceFilter to
 * create EPGServiceList.
 * </p>
 */
public abstract class CompositeServiceFilter {
	private static final boolean featureEnabled = true;

	/**
	 * Method to get the CompositeServiceFilter object.
	 * 
	 * @return CompositeServiceFilter object.
	 */
	static public CompositeServiceFilter getCompositeServiceFilter() {
		//[FEATURE_OPTIMIZED_SERVICE_LIST_START]//
		if (featureEnabled) {
			return new CompositeServiceFilterImpl();
		} else
		//[FEATURE_OPTIMIZED_SERVICE_LIST_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_OPTIMIZED_SERVICE_LIST);
		}
	}

	/**
	 * Method to Add the Service Filter in Composite Service Filter. Application
	 * should set unique ServiceFilter for each network type.
	 * 
	 * @param filter
	 *            ServiceFilter
	 * @throws IllegalArgumentException
	 *             Exception if more than one Network Type is set in the Service
	 *             Filter
	 * @return true if successfully added else false
	 */
	public abstract boolean add(ServiceFilter filter);
}
