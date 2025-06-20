/* ***************************************************************************
 *  Copyright (c) 2005  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine - Implementation
 *  Task/Module Name    :  com.nds.epg.user
 *  File Name           :  FavouriteServiceList.java
 *  Author              :  LatishG
 *  Originated          :
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *
 ******************************************************************************/

package com.nds.epg.user;

import java.util.NoSuchElementException;

import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.si.service.InvalidServiceException;
import com.nds.epg.si.service.Service;
import com.nds.epg.si.service.ServiceList;
import com.nds.epg.system.persistentstore.PersistentStoreException;

/**
 * The FavouriteServiceList holds the list of services, which are stored as
 * favourites. There will be no duplicate entries in the list of favourite
 * services. It also allows the application to iterate through the favourite
 * service list and perform operations like setting, removing and updating the
 * list.
 * 
 */
public interface FavouriteServiceList extends ServiceList {

	/**
	 * Sets the service as favourite at the first available empty slot. NOTE:
	 * 
	 * <p>
	 * This method ensures that the changes are made only in the local cache.
	 * The application needs to call commit from the User, to save the changes
	 * in persistent store. There will be no duplicate entries in the list of
	 * favourite services.
	 * </p>
	 * <p>
	 * NOTE: 1) Only a super user can set a service as favourite when the
	 * favourite service list retrieved using the filter LIST_TYPE_ALL. For all
	 * other users InvalidFilterException is thrown with the message ID
	 * OPERATION_NOT_ALLOWED_FOR_THIS_USER. 2) However, all users can set
	 * services as favourite when the favourite service list is retrieved using
	 * the filter LIST_TYPE_FAVOURITE.
	 * </p>
	 * 
	 * @param favService
	 *            DVB service which is to be set as favourite
	 * @throws InvalidServiceException
	 *             if the service is invalid
	 * @throws IndexOutOfBoundsException
	 *             if the index at which the service is being set is out of
	 *             bounds. this will be thrown in two different situations.
	 *             first one is when the maximum favourite services is exceeded
	 *             under super user. next one is when the individual user's
	 *             (other than super user) limit of adding favourite services is
	 *             bounds
	 * @throws InvalidFilterException
	 *             if this method is operated on the list that was retrieved by
	 *             using an invalid filter.
	 *             user with all favourite service list accessed.
	 */
	public void SetFavouriteService(Service favService)
			throws InvalidServiceException, IndexOutOfBoundsException,
			InvalidFilterException;

	/**
	 * <p>
	 * Sets the given Service as favourite at the slot identified by the
	 * specified slotNum.Individual user can also reorder the auto favourilte list.
	 * </p>
	 * <p>
	 * NOTE: This method ensures that the changes are made only
	 * in the local cache. The application needs to call commit from the User,
	 * to save the changes in persistent store. There will be no duplicate
	 * entries in the list of favourite services.
	 * </p>
	 * <p>
	 * NOTE: Only a super user can set a service as favourite when the favourite
	 * service list is retrieved using the filter LIST_TYPE_ALL. For all other
	 * users InvalidFilterException is thrown with the message ID
	 * OPERATION_NOT_ALLOWED_FOR_THIS_USER.
	 * </p>
	 * 
	 * @param favService
	 *            DVB service which is to be set as favourite
	 * @param slotNum
	 *            slotNum at which the service is to be set as favourite
	 * @throws InvalidServiceException
	 *             if the service is invalid
	 * @throws IndexOutOfBoundsException
	 *             if the index at which the service is being set is out of
	 *             bounds. this will be thrown in two different situations.
	 *             first one is when the maximum favourite services is exceeded
	 *             under super user. next one is when the individual user's
	 *             (other than super user) limit of adding favourite services is
	 *             bounds
	 * @throws InvalidFilterException
	 *             if this method is operated on the list that was retrieved by
	 *             using the LIST_TYPE_FAVOURITE filter.
	 *             user with all favourite service list accessed.
	 */
	public void SetFavouriteService(Service favService, int slotNum)
			throws InvalidServiceException, IndexOutOfBoundsException,
			InvalidFilterException;

	/**
	 * Removes the service from the list of favourite services, which is at the
	 * given slotNum. NOTE: This method ensures that the changes are made only in
	 * the local cache. The application needs to call commit from the User, to
	 * save the changes in persistent store.
	 * 
	 * @param slotNum
	 *            slotNum at which the service is to be removed
	 * @throws NoSuchElementException
	 *             If there is no favourite service at the given index
	 * @throws InvalidFilterException
	 *             if this method is operated on the list that was retrieved by
	 *             using the LIST_TYPE_FAVOURITE filter.
	 */
	public void remove(int slotNum) throws NoSuchElementException,
			InvalidFilterException;

	/**
	 * Removes a given service from the list of favourite services. NOTE: This
	 * method ensures that the changes are made only in the local cache. The
	 * application needs to call commit from the User, to save the changes in
	 * persistent store.
	 * 
	 * @param favService
	 *            The service which has to be removed from the list
	 * @throws NoSuchElementException
	 *             If the service to be added is an invalid service
	 * @throws InvalidFilterException
	 *             if this method is operated on the list that was retrieved by
	 *             using an invalid filter.
	 */
	public void remove(Service favService) throws NoSuchElementException,
			InvalidFilterException;

	/**
	 * Clears the ServiceList by removing all the services sorted as favourite
	 * in the list. NOTE: This method ensures that the changes are made only in
	 * the local cache. The application needs to call commit from the User, to
	 * save the changes in persistent store.
	 * 
	 * @throws IllegalStateException
	 *             If the operation failed
	 * @throws NoSuchElementException
	 *             If the list is already empty
	 * @throws InvalidFilterException
	 *          if this method is operated on the list that was retrieved by
	 *             using an invalid filter.   
	 */
	public void removeAll() throws IllegalStateException,
			NoSuchElementException, InvalidFilterException;

	/**
	 * Assign the favourite service in the currently active favourite service
	 * list to the given User. There will be no duplicate in the target user ID.
	 * Using this API, assignment will be done on the currently selected
	 * favourite service. [Note] :: This facility is given to only Super User,
	 * not for other users. This method ensures that the changes are made only
	 * in the local cache. The application needs to call commit from the User,
	 * to save the changes in persistent store.
	 * 
	 * @param userID
	 *            Target user ID to which the favourite service is going to be
	 *            set.
	 * @throws InvalidParameterException
	 *             Validate the parameter. This exception will be thrown when
	 *             index is invalid
	 * @throws IndexOutOfBoundsException
	 *             If the number of favourite services added in the destination
	 *             user crosses the limit of that user then this exception is
	 *             thrown
	 * @throws PersistentStoreException
	 *             If the service is already in that target user's list or
	 *             unable to assign the user id
	 * @throws UserException
	 *             If other than super user with all favourite service list
	 *             access this
	 */
	public void assignToUser(int userID) throws InvalidParameterException,
			IndexOutOfBoundsException, PersistentStoreException, UserException;

	/**
	 * Assign the favourite service of the particular slot to the given User ID.
	 * There will be no duplicate in the target user ID. [Note] :: This facility
	 * is given to only Super User not for other users. This method ensures that
	 * the changes are made only in the local cache. The application needs to
	 * call commit from the User, to save the changes in persistent store.
	 * 
	 * @param userID
	 *            Target user ID to which the favourite service is going to be
	 *            set.
	 * 
	 * @param slotNumber
	 *            Index of the desired favourite service.
	 * @throws InvalidParameterException
	 *             Validate the parameter. This exception will be thrown when
	 *             index is invalid
	 * @throws IndexOutOfBoundsException
	 *             If the number of favourite services added in the destination
	 *             user crosses the limit of that user then this exception is
	 *             thrown
	 * @throws PersistentStoreException
	 *             If the service is already in that target user's list or
	 *             unable to assign the user id
	 * @throws UserException
	 *             If other than super user with all favourite service list
	 *             access this
	 */
	public void assignToUser(int userID, int slotNumber)
			throws InvalidParameterException, IndexOutOfBoundsException,
			PersistentStoreException, UserException;

}