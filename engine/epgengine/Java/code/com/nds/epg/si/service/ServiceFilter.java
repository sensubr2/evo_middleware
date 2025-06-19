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
 *  File Name           :  ServiceFilter.java    								*
 *  Author              :  Ramaraj Bijur                                       	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with various SI module	          	*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:   1.6  $$Author:   ruchid  $$Date:   Apr 30 2007 12:28:18  $ 	*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.epg.si.service;

import com.nds.epg.appbase.InvalidParameterException;

// import com.nds.epg.appbase.InvalidParameterException;

/**
 * <p>
 * Service Filter interface provides various types of service filters, that can
 * be used while retrieving the services from a ServiceList. This interface will
 * be extened by the <code>DVBServiceFilter</code> interface for DVB specific
 * services.
 * </p>
 */
public interface ServiceFilter {
	//
	// /**
	// * Method returns the maximum channel can be reteriewed from this filter.
	// *
	// * @return the max service can be reteriewed.
	// */
	// public int getServiceFilterMaxService();
	//
	// /**
	// * Method set the max service in the filter.
	// *
	// * @param maxService
	// * sets max service reterieval count.
	// * @throws InvalidParameterException
	// */
	// public void setServiceFilterMaxService(int maxService)
	// throws InvalidParameterException;

	 /**
	 * Method returns the service filter start channel number in the ServiceList.
	 *
	 * @return the start channel set in the service filter
	 */
	 public int getServiceFilterStartChannelNumber();

	 /**
	 * Method set the Service filter start channel number in the ServiceList.
	 *
	 * @param channelNumber
	 * @throws InvalidParameterException
	 */
	 public void setServiceFilterStartChannelNumber(int channelNumber)
	 throws InvalidParameterException;

	 /**
	 * Method returns the service filter end channel number in the ServiceList.
	 *
	 * @return the end channel number set in the service filter
	 */
	 public int getServiceFilterEndChannelNumber();

	 /**
	 * Method returns the service filter end channel number in the ServiceList.
	 *
	 * @param channelNumber
	 * @throws InvalidParameterException
	 */
	 public void setServiceFilterEndChannelNumber(int channelNumber)
	 throws InvalidParameterException;

	/**
	 * Method is used to get the service filter ServiceCategory in the search.
	 *
	 * @return service filter ServiceCategory in the search.
	 */
	public ServiceCategory getServiceFilterServiceCategory();

	/**
	 * Method is used to set the service filter ServiceCategory in the search.
	 *
	 * @param category
	 *            service filter ServiceCategory in the search.
	 * @throws InvalidParameterException
	 */
	public void setServiceFilterServiceCategory(ServiceCategory category)
			throws InvalidParameterException;

	//
	// /**
	// *
	// * @param groupSortId
	// * @throws InvalidParameterException
	// */
	// public void setServiceFilterGroupSort(int groupSortId)
	// throws InvalidParameterException;
	//
	// /**
	// *
	// * @return
	// */
	// public int getServiceFilterEndGroupSort();
}
