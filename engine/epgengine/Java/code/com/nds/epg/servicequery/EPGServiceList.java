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
 *  File Name           :  EPGServiceList.java    								*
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

import com.nds.core.util.CustomList;
import com.nds.epg.appbase.Locator;
import com.nds.epg.si.service.InvalidServiceException;
import com.nds.epg.si.service.Service;
import com.nds.epg.si.service.ServiceLocator;

/**
 * <p>
 * <code>EPGServiceList</code> is the basic list interface for list of services
 * retrieved from the System database.
 * </p>
 *
 * <p>
 * <code>EPGServiceList</code> extends <code>List</code>
 * </p>
 */
public interface EPGServiceList extends CustomList {
	/**
	 * Constant for list category type Generic.
	 */
	public static final int LIST_CATEGORY_GENERIC = 1;

	/**
	 * Constant for list category type Favourite.
	 */
	public static final int LIST_CATEGORY_FAVORITE = 2;

	/**
	 * Constant for list category type Block
	 */
	public static final int LIST_CATEGORY_BLOCK = 3;

	/**
	 * Constant for list category type Service Genery.
	 */
	public static final int LIST_CATEGORY_SERVICE_GENRE = 4;

	/**
	 * Constant for list category type Other Network Search.
	 */
	public static final int LIST_CATEGORY_OTHER_NETWORK_SEARCH = 5;

	/**
	 * Constant for list category type Other Network Stored.
	 */
	public static final int LIST_CATEGORY_OTHER_NETWORK_STORED = 6;

	/**
	 * Constant for list category type Auto Favourites.
	 */
	public static final int LIST_CATEGORY_AUTO_FAVORITES = 7;

	/**
	 * Constant for list category type Profile Services.
	 */
	public static final int LIST_CATEGORY_PROFILE_SERVICES = 8;

	/**
	 * Constant for list category type Skipped Service.
	 */
	public static final int LIST_CATEGORY_SKIPPED_SERVICES = 9;

	/**
	 * Copy only marked items.
	 */
	public static final int COPY_ONLY_MARKED = 0x01;

	/**
	 * Copy all items.
	 */
	public static final int COPY_ALL = 0x02;

	/**
	 * Copy only new items.
	 */
	public static final int COPY_UNIQUE = 0x04;

	/**
	 * Copy all items including duplicates.
	 */
	public static final int COPY_DUPLICATES = 0x08;

	/**
	 * Copy all and Hide not found services from service list.
	 */
	public static final int COPY_AND_HIDE_NOT_FOUND_SERVICES = 0x10;

            /**
	 * Method is used to get the list property.
	 * 
	 * @return the ListProperty contains list type, sub type and category.
	 */
	public ListProperty getListProperty();

	/**
	 * Method is used to get the index of the specified service in the list.
	 *
	 * @param service
	 *            Service to be searched in the list.
	 * @return the index of the element found on the service search.
	 *
	 * @throws InvalidServiceException
	 *             if Service is null.
	 */

	public int findService(Service service) throws InvalidServiceException;

	/**
	 * Method is used to get the index of the specified service in the list.
	 *
	 * @param serviceLocator
	 *            service Locator to be searched in the list.
	 * @return the index of the element found on the service search.
	 *
	 * @throws InvalidServiceException
	 *             if Service is null
	 */

	public int findService(ServiceLocator serviceLocator)
			throws InvalidServiceException;

	/**
	 * Method is used to get the index of the specified service (channel number)
	 * in the list.
	 *
	 * @param channelNumber
	 *            channel number which will be searched in the list.
	 * @return the index of the element found on the search.
	 */
	public int findService(int channelNumber);


	/**
	 * Move the Service from Source Index to Destination Index.
	 *
	 * @param fromIndex
	 *            Index of the Service to be moved
	 * @param toIndex
	 *            New index where the selected service has to be moved.
	 * @throws IndexOutOfBoundsException
	 *             if either of the indices passed is out of bounds.
	 *
	 * @return true if move operation is successful else false
	 */
	public boolean move(int fromIndex, int toIndex)
			throws IndexOutOfBoundsException;

	/**
	 * Method removes the holes present in the ServiceList/ Defragments the Service
	 * list.<br>
	 * Considering the servicelist to be in the order - <br>
	 * Index1-S1, Index2-S2, Index3 empty, Index4-S4, Index5 empty, Index6-S6. <br>
	 * After defragmentation, all holes will come down moving the services up in the
	 * list. So, the servicelist in the example would get rearranged as : <br>
	 * Index1-S1, Index2-S2, Index3-S4, Index4-S6, Index5-empty, Index6-empty.<br>
	 * If there are no holes in the service list, then "defragment" will not make
	 * any difference. If there are holes, then as seen in the example , the
	 * services will move up in the list leaving the holes at the end .Also, index
	 * of the services will get affected after defragmentation.
	 *
	 * @return true if defragmentation is successful.
	 */
	public boolean deFragment();

	/**
	 * Swap the Two Services.
	 *
	 * @param serviceIndex1
	 *            First Service Index.
	 * @param serviceIndex2
	 *            Second Service Index.
	 * @throws IndexOutOfBoundsException
	 *             if either of the indices passed is out of bounds.
	 *
	 * @return true if swap operation is successful else false
	 */
	public boolean swap(int serviceIndex1, int serviceIndex2)
			throws IndexOutOfBoundsException;

	/**
	 * Method return the first free slot in NVRAM. Application shall use this
	 * free slot to add the service as favorite in the list. This method will
	 * return invalid_index as -1 in case of if there is no free slot.
	 *
	 * @return free slot index
	 *
	 * @throws OperationNotSupportedException. This
	 *             method will work only on manual list.
	 */
	public int getFirstFreeSlot();

	/**
	 * In Manual list, the list size will be sum of num. of available free slot
	 * and num. of valid services. This method will return only num. of valid
	 * services in the list.
	 *
	 * @return number of valid services.
	 */
	public int numberOfValidServices();

    /**
	 * Method to perform the copy operation from a given list to the current
	 * list with certain criteria.
	 * During the copy operation, if the destination list become full, then the 
	 * operation stops till that point. The added services will not be removed. 
	 * Copy method will return the number of services copied, using which 
	 * application has to decide the success or failure of the operation. 
	 * Application can continue to commit the copied services or rollback to 
	 * the actual list based on the requirement.
	 * 
	 * @param operation
	 *          Copy Operation ID (mask of multiple operations).
	 *          <p>
	 *          Copy Operation can be combination of
	 *          </p>
	 *          <p>
	 *          1. Items to be copied - COPY_ONLY_MARKED or COPY_ALL.
	 *          </p>
	 *          <p>
	 *          2. Duplicates - COPY_UNIQUE or COPY_DUPLICATES.
	 *			COPY_DUPLICATES - is not supported.
	 *			COPY_UNIQUE	  - is a default param
	 *          </p>
	 *          <p>
	 *          3. Additional Operations - COPY_AND_HIDE_NOT_FOUND_SERVICES.
	 *			This is supported only for ONS
	 *          </p>
	 *			For example, If service list needs to copy all services with
	 *			copy and hide not found services then the parameter should be
	 *			[COPY_ALL|COPY_AND_HIDE_NOT_FOUND_SERVICES]. Otherwise if only
	 *			marked services only then the parameter should be
	 *			COPY_ONLY_MARKED|COPY_AND_HIDE_NOT_FOUND_SERVICES]
	 *
	 * @param list
	 *          Source Service List.
	 * 
	 * @return Number of services copied.
	 *
	 * @throws  NullPointerException
	 *          This exception will be thrown when the source list is null
	 * 
	 * @throws  IllegalArgumentException
	 *          This exeception will be thrown when the operation is not 
	 *			given as either COPY_ALL or COPY_ONLY_MARKED.
	 *
	 * @throws  UnsupportedOperationException
	 *          This exception will be thrown when the destination service
	 *			is read only list
	 *
	 * @constrains
	 *			1. source & destionation lists should not be same
	 *			2. destination list's list_access_mode should be 
	 *			   LIST_ACCESS_MODE_READ_WRITE
	 *			3. Both source & destination lists should not be a sorted list
	 *			4. Both source & destination list type (like Auto, Manual, etc)
	 *			   should be same type
	 *			5. If both source & destionation list are favourite then the 
	 *			   user_id of the lists should be different
	 *			6. In favourite list, both source & destination lists user_id
	 *			   should not be ALL_USER_ID
	 *			7. If source list is generic list then it should not have fav filter
	 */
	public int copy(int operation, EPGServiceList list)
			throws IllegalArgumentException, UnsupportedOperationException,
			NullPointerException;

	/**
	 * Method to mark the first 'n' items which are not stored in the list. This
	 * particular operation is applicable only to other network service search
	 * list.
	 * 
	 * @param size
	 *          Number of item which have to be marked in the list (value of
	 *          'n')
	 * 
	 * @throws  IllegalArgumentException
	 *          This exception will be thrown when the list size 'n' is either
	 *			-ve value or greate than search list size
	 * 
	 * @return  Number of marked services
	 *
	 * @constrains
	 *			1. The search list should not be a sorted list
	 */
	public int markFirstNNonStoredItems(int size)
			throws IllegalArgumentException;

	/**
	 * Method to append the DVBService object to the end of this list.
	 *
	 * @param object
	 *            to be added. Currently DVBServiceLocator is supported.
	 *
	 * @return <code>true</code> if the object is added <code>false</code> if
	 *         the object could not be added
	 *
	 * @throws UnsupportedOperationException. if the add method is not supported
	 *         by the list.
	 *
	 */
	public boolean add(Locator object);
}
