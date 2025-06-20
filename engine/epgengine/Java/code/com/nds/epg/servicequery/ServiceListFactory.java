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
 *  Task/Module Name    :  com.nds.epg.servicequery								*
 *  File Name           :  ServiceListFactory.java    							*
 *  Author              :  Surendra Singh                                       *
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to get list from System Database	        *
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
import com.nds.core.ObjectNotCreatedException;
//[FEATURE_OPTIMIZED_SERVICE_LIST_START]//
import com.nds.core.epg.servicequery.GenericServiceListImpl;
import com.nds.core.epg.servicequery.ListPropertyImpl;
import com.nds.core.epg.servicequery.ModifiableServiceListImpl;
import com.nds.epg.appbase.JNI;
//[FEATURE_OPTIMIZED_SERVICE_LIST_END]//


/**
 * <p>
 * <code>ServiceListFactory</code> class is a singleton class that manages the
 * EPGServiceList.
 * </p>
 */
public class ServiceListFactory {
	private static ServiceListFactory _Instance = null;

	private static final boolean featureEnabled = true;

	private static final int READ_ONLY_LIST = 1;

	private static final int READ_WRITE_LIST = 2;

	private ServiceListFactory() {

	}

	/**
	 * Method returns Singleton ServiceListFactory.
	 * 
	 * @return an Instance of the ServiceListFactory.
	 */
	public static ServiceListFactory getInstance() {
		//[FEATURE_OPTIMIZED_SERVICE_LIST_START]//
		if (featureEnabled) {
			if (_Instance == null) {
				_Instance = new ServiceListFactory();
			}
			return _Instance;
		} else
		//[FEATURE_OPTIMIZED_SERVICE_LIST_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_OPTIMIZED_SERVICE_LIST);
		}
	}

	/**
	 * Method will return the EPGService list which is filtered according to
	 * Composite Service Filter.
	 * 
	 * @param filter
	 *            CompositeServiceFilter for the service list creation.
	 * @return returns the service list created after applying the filter.
	 * @throws ObjectNotCreatedException
	 *             thrown if EPGServiceList could not be created.
	 */
	public EPGServiceList getEPGServiceList(final CompositeServiceFilter filter)
			throws ObjectNotCreatedException {
		EPGServiceList epgSvList = null;
//[FEATURE_OPTIMIZED_SERVICE_LIST_START]//
		final SortCriteria criteria = new SortCriteria();

		epgSvList = getEPGServiceList(filter, criteria);
		
//[FEATURE_OPTIMIZED_SERVICE_LIST_END]// 
		return epgSvList;
	}

	/**
	 * Method will return the EPGService list which is filtered according to
	 * Composite Service Filter and Sort Criteria.
	 * 
	 * @param filter
	 *            CompositeServiceFilter for the service list creation.
	 * 
	 * @param criteria
	 *            Criteria to sort the created service list. If Application
	 *            tries to Sort before getting ‘SDT_ALL_TABLE_ID_MASK’
	 *            notification, complete services are not guaranteed in the
	 *            list.
	 * 
	 * @return returns the service list created after applying the filter.
	 * @throws ObjectNotCreatedException
	 *             thrown if EPGServiceList could not be created.
	 */
	public EPGServiceList getEPGServiceList(final CompositeServiceFilter filter, final SortCriteria criteria)
			throws ObjectNotCreatedException {
		EPGServiceList epgSvList = null;
//[FEATURE_OPTIMIZED_SERVICE_LIST_START]//
		int ret = JNI.ERROR;
		final ListPropertyImpl listProperty = new ListPropertyImpl();

		ret = natGetEPGServiceList(filter, listProperty, criteria);
        
		if (ret == JNI.OK) {
			switch (listProperty.listAccessMode) {
			case READ_ONLY_LIST:
				epgSvList = new GenericServiceListImpl(listProperty);
				break;

			case READ_WRITE_LIST:
				epgSvList = new ModifiableServiceListImpl(listProperty);
				break;
            default:
                ret = JNI.ERROR;    
			}
		}

		if (ret != JNI.OK)
			throw new ObjectNotCreatedException(ret);
//[FEATURE_OPTIMIZED_SERVICE_LIST_END]// 
		return epgSvList;
	}

	

//[FEATURE_OPTIMIZED_SERVICE_LIST_START]//
	private static native int natGetEPGServiceList(
			CompositeServiceFilter filter, ListProperty listProperty, SortCriteria criteria);
//[FEATURE_OPTIMIZED_SERVICE_LIST_END]//
}
