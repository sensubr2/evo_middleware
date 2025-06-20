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
 *  Task/Module Name    :  com.nds.epg.user										*
 *  File Name           :  OtherNetworkServiceList.java              			*
 *  Author              :  Ramaraj Bijur		                              	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with various Diseqc module        	*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:   1.3  $$Author:   raghug  $$Date:   03 Sep 2007 10:58:10  $ 	*
 *                                                                             	*
 ****************************************************************************** */
package com.nds.epg.user;

import java.util.NoSuchElementException;

import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.appbase.Locator;
import com.nds.epg.si.service.InvalidServiceException;
import com.nds.epg.si.service.ServiceList;

/**
 * OtherNetworkServiceList represents the ServiceList for the Services found in
 * Other Networks other than the Broadcaster Network
 * 
 */
public interface OtherNetworkServiceList extends ServiceList {

	/**
	 * Filter used to retreive the list of searched other network services.  
	 */
	public static final int SEARCH_LIST_TYPE = 0;

	/**
	 * Filter used to retreive the list of stored other network services
	 */
	public static final int STORE_LIST_TYPE = 1;

	/**
	 * Sets the given Service as OtherNetworkService at the slot identified by
	 * the specified slotNum.
	 * <p>
	 * NOTE: 1) This method ensures that the changes are made only in the local
	 * cache. The application needs to call commit from the User, to save the
	 * changes in persistent store. 2) Application can use this API only on the list 
	 * that is retreived using the USER_SERVICE_LIST_TYPE_MANUAL filter.
	 * </p>
	 * 
	 * @param serviceLocator
	 *            DVB Service Locator which is got from scanned OtherNetworkService.
	 * @param slotNum
	 *            slotNum at which the service is to be set as favourite
	 * @throws InvalidServiceException
	 *             if the service is invalid
	 * @throws IndexOutOfBoundsException
	 *             if the index at which the service is being set is out of
	 *             bounds
	 * 
	 */
	public void setService(Locator serviceLocator, int slotNum)
			throws InvalidServiceException, IndexOutOfBoundsException;

	/**
	 * Sets the given Service as OtherNetworkService
	 * <p>
	 * NOTE: This method ensures that the changes are made only in the local
	 * cache. The application needs to call commit from the User, to save the
	 * changes in persistent store.
	 * </p>
	 * 
	 * @param serviceLocator
	 *            DVB Service Locator which is got from scanned OtherNetworkService.
	 * @throws InvalidServiceException
	 *             if the service is invalid
	 * @throws IndexOutOfBoundsException
	 *             if the index at which the service is being set is out of
	 *             bounds
	 * @throws InvalidFilterException
	 *             if this method is operated on the list that was retrieved by
	 *             using the LIST_TYPE_FAVOURITE filter.
	 */
	public void setService(Locator serviceLocator)
			throws InvalidServiceException, IndexOutOfBoundsException;

	/**
	 * Removes the service from the list of OtherNetworkServices, which is at
	 * the given slotNum.
	 * <p>
	 * NOTE: This method ensures that the changes are made only in the local
	 * cache. The application needs to call commit from the User, to save the
	 * changes in persistent store.
	 * </p>
	 * 
	 * @param list_index
	 *            list_index at which the service is to be removed
	 * @throws NoSuchElementException
	 *             If there is no favourite service at the given index
	 * @throws IndexOutOfBoundsException
	 *             If the index is out of bounds of the size of the list
	 * 
	 */
	public void remove(int list_index) throws NoSuchElementException,
			IndexOutOfBoundsException;

	/**
	 * Removes a given service from the list of OtherNetworkServices.
	 * <p>
	 * NOTE: This method ensures that the changes are made only in the local
	 * cache. The application needs to call commit from the User, to save the
	 * changes in persistent store.
	 * <p>
	 * 
	 * @param serviceLocator
	 *            DVB Service Locator which is got from stored OtherNetworkService.
	 * @throws NoSuchElementException
	 *             If the service to be added is an invalid service
	 * @throws InvalidFilterException
	 *             if this method is operated on the list that was retrieved by
	 *             using an invalid filter.
	 */
	public void remove(Locator serviceLocator) throws NoSuchElementException,
			InvalidParameterException;

	/**
	 * Clears the ServiceList by removing all the services sorted as
	 * OtherNetworkServices in the list.
	 * <p>
	 * NOTE: This method ensures that the changes are made only in the local
	 * cache as well as in the PersistentStore. Hence, the application NEED NOT
	 * call commit to persistent store these changes.
	 * <p>
	 * 
	 * @throws IllegalStateException
	 *             If the operation failed
	 * @throws NoSuchElementException
	 *             If the list is already empty
	 */
	public void removeAll() throws IllegalStateException,
			NoSuchElementException;


	/**
	 * Sets the given Service as OtherNetworkService
	 * <p>
	 * NOTE: This method ensures that the changes are made only in the local
	 * cache. The application needs to call commit from the User, to save the
	 * changes in persistent store.
	 * </p>
	 * 
	 * @param svc_index
	 *             Index of the Service to be moved
	 * @param to_index
	 *             New index where the selected service has to be moved.
	 * @throws IndexOutOfBoundsException
	 *             if either of the incdices passed is out of bounds.
	 * 
	 */
	public void move(int svc_index, int to_index)
			throws IndexOutOfBoundsException;

	/**
	 * Sets the given Service as OtherNetworkService
	 * <p>
	 * NOTE: This method ensures that the changes are made only in the local
	 * cache. The application needs to call commit from the User, to save the
	 * changes in persistent store.
	 * </p>
	 * 
	 * @param svc_index1
	 *             First servide Index.
	 * @param svc_index2
	 *             Second Service Index.
	 * @throws IndexOutOfBoundsException
	 *             if either of the incdices passed is out of bounds.
	 * 
	 */
	public void swap(int svc_index1, int svc_index2)
			throws IndexOutOfBoundsException;


}
