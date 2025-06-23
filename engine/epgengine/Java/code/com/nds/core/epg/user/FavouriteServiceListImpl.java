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
 *  Task/Module Name    :  com.nds.core.epg.user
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

package com.nds.core.epg.user;

import java.util.NoSuchElementException;

import com.nds.core.epg.si.service.DVBServiceImpl;
import com.nds.core.epg.si.service.ServiceListImpl;
import com.nds.core.epg.system.persistentstore.PersistentStoreManagerImpl;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.appbase.JNI;
import com.nds.epg.si.SIManager;
import com.nds.epg.si.service.DVBService;
import com.nds.epg.si.service.InvalidServiceException;
import com.nds.epg.si.service.Service;
import com.nds.epg.si.service.ServiceList;
import com.nds.epg.si.service.ServiceLocator;
import com.nds.epg.si.service.ServiceNotFoundException;
import com.nds.epg.system.persistentstore.PersistentStoreException;
import com.nds.epg.system.persistentstore.PersistentStoreManager;
import com.nds.epg.user.FavouriteServiceList;
import com.nds.epg.user.FavouriteServiceListFilter;
import com.nds.epg.user.InvalidFilterException;
import com.nds.epg.user.UserException;
import com.nds.epg.user.UserManager;

/**
 * FavouriteServiceListImpl helps to iterate through the FavouriteServiceList
 * and add services to the list
 * 
 */
public class FavouriteServiceListImpl extends ServiceListImpl implements
		FavouriteServiceList {

	/**
	 * The favourite user ID with whom this list is associated
	 */

	private FavouriteServiceListFilter filter;

	private int userID;

	public static final int ILLEGAL_SERVICE = 0xfffe;

	/**
	 * Constructs a FavouriteServiceListImpl object
	 */
	public FavouriteServiceListImpl(final int userID,
			final FavouriteServiceListFilter filter) throws PersistentStoreException {

		final int filterType = filter.getFilterType();

		// Get the number of services set as favourite
		final int favServiceListSize = natGetFavouriteServiceListSize(userID,
				filterType);

		if (favServiceListSize == JNI.ERROR) {

			throw new PersistentStoreException(
					PersistentStoreException.NVRAM_GET_FAILED,
					"Unable to get the FavouriteServiceList");
		}

		for (int i = 0; i < favServiceListSize; i++) {
			this.add(new FavouriteServiceImpl());
		}

		// Get from PersistentStore the service list
		super.elementData = ((PersistentStoreManagerImpl) PersistentStoreManager
				.getInstance()).getFavouriteServiceList(userID,
				favServiceListSize, filterType);

		this.filter = filter;
		this.userID = userID;

		if (favServiceListSize > 0) {
			this.setCurrentIndex(0);
		}
	}

	/**
	 * Get the list element at the given index (zero based) NOTE: Do not rely on
	 * a reference to another element in the same list as the implementation of
	 * ListIterator objects allows for the underlying object fields to be
	 * changed (e.g. each element is the same object)
	 * 
	 * @param index
	 *            The index to get
	 * 
	 * @throws IndexOutOfBoundsException
	 *             if index is invalid
	 * @see java.util.Vector#elementAt(int)
	 */
	public Object elementAt(final int idx) throws IndexOutOfBoundsException,
			NoSuchElementException {
		return getFavouriteService((FavouriteServiceImpl) super.elementAt(idx));
	}

	/**
	 * Returns the next element in the list NOTE: Do not rely on a reference to
	 * another element in the same list as the implementation of
	 * SimpleListIterator objects allows for the underlying object fields to be
	 * changed (e.g. each element is the same object)
	 * 
	 * @throws java.util.NoSuchElementException
	 *             if at end of list already
	 */
	public Object next() throws java.util.NoSuchElementException {
		return getFavouriteService((FavouriteServiceImpl) super.next());
	}

	/**
	 * Returns the previous element in the list NOTE: Do not rely on a reference
	 * to another element in the same list as the implementation of
	 * SimpleListIterator objects allows for the underlying object fields to be
	 * changed (e.g. each element is the same object)
	 * 
	 * @throws java.util.NoSuchElementException
	 *             if at start of list already
	 */
	public Object previous() throws java.util.NoSuchElementException {
		return getFavouriteService((FavouriteServiceImpl) super.previous());
	}

	/**
	 * Gets the current Object.
	 * 
	 * @see com.nds.epg.appbase.ListIterator#getCurrentElement()
	 */
	public Object getCurrentElement() throws NoSuchElementException {
		return getFavouriteService((FavouriteServiceImpl) super
				.getCurrentElement());
	}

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
	public void remove(final Service service) throws NoSuchElementException,
			InvalidFilterException {

		int index = JNI.ERROR;

		if (filter.getFilterType() == FavouriteServiceListFilter.LIST_TYPE_FAVOURITE_UNIQUE) {
			throw new InvalidFilterException(
					InvalidFilterException.INVALID_FILTER_TYPE,
					"Incorrect usage of LIST_TYPE_FAVOURITE_UNIQUE filter");
		} else if (userID == UserManager.ALL_USER	) {
			// removes all the occurrences of the service from the list.
			removeAll(service.getServiceLocator());
		} else if(filter.getFilterType() == FavouriteServiceListFilter.LIST_TYPE_FAVOURITE) {
			try
			{
				index = findService(service.getServiceLocator());
				removeElementAt(index);
			}
			catch (InvalidLocatorException e) {
				e.printStackTrace();
			}
				catch (ServiceNotFoundException e) {
				e.printStackTrace();
			}
		}

	}

	/**
	 * Removes the service from the list of favourite services, which is at the
	 * given index. NOTE: This method ensures that the changes are made only in
	 * the local cache. The application needs to call commit from the User, to
	 * save the changes in persistent store.
	 * 
	 * @param slotNum
	 *            slotNum at which the service is to be removed
	 * @throws NoSuchElementException
	 *             If there is no favourite service at the given index
	 * @throws IndexOutOfBoundsException
	 *             If the index is out of bounds of the size of the list
	 * @throws InvalidFilterException
	 *             if this method is operated on the list that was retrieved by
	 *             using an invalid filter.
	 */
	public void remove(final int slotNum) throws NoSuchElementException,
			IndexOutOfBoundsException, InvalidFilterException {

		if (userID == UserManager.ALL_USER) {
			if (filter.getFilterType() == FavouriteServiceListFilter.LIST_TYPE_FAVOURITE
					|| filter.getFilterType() == FavouriteServiceListFilter.LIST_TYPE_FAVOURITE_UNIQUE) {
				throw new InvalidFilterException(
						InvalidFilterException.INVALID_FILTER_TYPE,
						"Incorrect usage of filterType");
		}

		// If the list is not empty remove the channel from the given index
		if (isEmpty()) {
			throw new NoSuchElementException();
		}

		// check for index
		if ((slotNum < 0) || (slotNum > size())) {
			throw new IndexOutOfBoundsException("Invalid index");
		}
		final FavouriteServiceImpl favouriteServiceInfo = new FavouriteServiceImpl();
		// remove from local cache as well
			setElementAt(favouriteServiceInfo, slotNum);
		} else {
			throw new InvalidFilterException(
					InvalidFilterException.OPERATION_NOT_ALLOWED_FOR_THIS_USER,
					"This user is not a super user of all favourite service list");
		}
	}

	/**
	 * Removes the current element in the list. This call ensures that the entry
	 * in the NVRAM is also cleared for the current index. Hence, the call to
	 * commit method is not required after this.
	 * 
	 * @see com.nds.epg.appbase.Iterator#remove()
	 */
	public void remove() throws IllegalStateException, NoSuchElementException {
		int currentIndex = 0;

		if (userID == UserManager.ALL_USER) {
		// Remove the element at the current index
		try {
				currentIndex = getCurrentIndex();
				remove(currentIndex);
		} catch (InvalidFilterException e) {
			throw new IllegalStateException(e.getMessage());
		}
		} else {
			throw new IllegalStateException(
					"super user with all favourite service list only can access this");
		}
	}

	/**
	 * Sets the service as favourite at the first available empty slot. NOTE:
	 * This method ensures that the changes are made only in the local cache.
	 * The application needs to call commit from the User, to save the changes
	 * in persistent store. There will be no duplicate entries in the list of
	 * favourite services.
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
	 * @throws InvalidParameterException
	 *             if other than super user with all favourite service list is
	 *             accessed, then this exception will be thrown
	 */
	public void SetFavouriteService(final Service favService)
			throws InvalidServiceException, IndexOutOfBoundsException,
			InvalidFilterException {

		final int filterType = filter.getFilterType();

		if (filterType == FavouriteServiceListFilter.LIST_TYPE_ALL) {
			// Set the service as fav at the first empty slot
			SetFavouriteService(favService, getFirstEmptySlot());

		} else if (filterType == FavouriteServiceListFilter.LIST_TYPE_FAVOURITE) {

			final int channelNum = ((DVBServiceImpl) favService)
					.getServiceChannelNumber();

			if (channelNum == ILLEGAL_SERVICE) {
				throw new InvalidServiceException(0, "Invalid Channel Number");
			}

			if ((userID == UserManager.ALL_USER && size() >= natGetMaxListSizeAllUsers())
					|| (userID != UserManager.ALL_USER && size() >= natGetMaxListSize())) {
				throw new IndexOutOfBoundsException("List already full");
			}

			if (favService == null) {
				throw new InvalidServiceException(0, "Null service object");
			}

			final FavouriteServiceImpl favouriteServiceInfo = new FavouriteServiceImpl(
					channelNum, userID);

			// Add the service to the list if its not there

			final int serviceIndex = indexOf(favouriteServiceInfo, 0);

			if (serviceIndex == JNI.ERROR) {
				add(favouriteServiceInfo);
			}
		} else if (filterType == FavouriteServiceListFilter.LIST_TYPE_FAVOURITE_UNIQUE) {
			throw new InvalidFilterException(
					InvalidFilterException.INVALID_FILTER_TYPE,
					"Incorrect usage of filterType");
		}
	}

	/**
	 * Sets the given Service as favourite at the slot identified by the
	 * specified index. Individual user can also reorder the auto favourilte list.
	 * NOTE: This method ensures that the changes are made only
	 * in the local cache. The application needs to call commit from the User,
	 * to save the changes in persistent store. There will be no duplicate
	 * entries in the list of favourite services.
	 * 
	 * @param favService
	 *            DVB service which is to be set as favourite
	 * @param slotNum
	 *            index at which the service is to be set as favourite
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
	 */
	public void SetFavouriteService(final Service favService, final int slotNum)
			throws InvalidServiceException, IndexOutOfBoundsException,
			InvalidFilterException {

		// Only super user has the privilege to set the favourite service at a
		// given index.
		// Individual user can only reorder the favourilte list

		final int channelNum = ((DVBServiceImpl) favService)
					.getServiceChannelNumber();

			if (channelNum == ILLEGAL_SERVICE) {
				throw new InvalidServiceException(0, "Invalid Channel Number");
			}


		// Is index valid
		if ((slotNum < 0) || (slotNum > size())) {
			throw new IndexOutOfBoundsException("Invalid slot index");
		}

			// Is service valid
			if (favService == null) {
				throw new InvalidServiceException(0, "Null DVBService Object");
			}

			final int filterType = filter.getFilterType();

		final FavouriteServiceImpl favouriteServiceInfo = new FavouriteServiceImpl(
					channelNum, userID);

		final int serviceIndex = indexOf(favouriteServiceInfo, 0);

		if (filterType == FavouriteServiceListFilter.LIST_TYPE_ALL) {
			if (userID == UserManager.ALL_USER) {
			if (serviceIndex == JNI.ERROR) {
				setElementAt(favouriteServiceInfo, slotNum);
			}
		} else {
			throw new InvalidFilterException(
					InvalidFilterException.OPERATION_NOT_ALLOWED_FOR_THIS_USER,
					"This user is not a super user of all favourite service list");
		}
		} else if (filterType == FavouriteServiceListFilter.LIST_TYPE_FAVOURITE) {
			if (serviceIndex == JNI.ERROR) {
				throw new InvalidFilterException(
						InvalidFilterException.INVALID_FILTER_TYPE,
						"SlotNumber can not be used for Filter Type LIST_FAVOURITES");
			} else {
				removeElementAt(serviceIndex);
				insertElementAt(favouriteServiceInfo, slotNum);
			}
		} else {
			throw new InvalidFilterException(
					InvalidFilterException.INVALID_FILTER_TYPE,
					" Filter Type used is Invalid");
		}

	}

	private int indexOf(final FavouriteServiceImpl favouriteServiceInfo, int index) {

		int foundIndex = JNI.ERROR;

		if (index < 0)
			index = 0;

		if (favouriteServiceInfo != null) {
			for (int i = index; i < elementCount; i++) {
				if (favouriteServiceInfo
						.isEqualTo((FavouriteServiceImpl) elementData[i])) {
					foundIndex = i;
					break;
				}
			}
		}
		return foundIndex;
	}

/*	private int indexOf(int channelNum, int index) {

		int foundIndex = JNI.ERROR;

		if (index < 0)
			index = 0;

		if (channelNum != ILLEGAL_SERVICE) {
			FavouriteServiceImpl favouriteServiceImpl = new FavouriteServiceImpl();
			favouriteServiceImpl.setChannelNum(channelNum);
			for (int i = index; i < elementCount; i++) {
				if (favouriteServiceImpl
						.isEqaulChannelNum((FavouriteServiceImpl) elementData[i])) {
					foundIndex = i;
					break;
				}
		}
	}
		return foundIndex;
	}*/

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
	 */
	public void removeAll() throws IllegalStateException,
			NoSuchElementException, InvalidFilterException {

		// If list is empty throw exception
		if (isEmpty()) {
			throw new NoSuchElementException();
		}

		if (filter.getFilterType() == FavouriteServiceListFilter.LIST_TYPE_FAVOURITE) {
			removeAllElements();
		} else if (filter.getFilterType() == FavouriteServiceListFilter.LIST_TYPE_ALL) {
			// Remove all entries from local cache as well

			final FavouriteServiceImpl favouriteServiceInfo = new FavouriteServiceImpl();
			for (int index = 0; index < size(); index++) {
				setElementAt(favouriteServiceInfo, index);
			}
		} else if (filter.getFilterType() == FavouriteServiceListFilter.LIST_TYPE_FAVOURITE_UNIQUE) {
			throw new InvalidFilterException(
					InvalidFilterException.OPERATION_NOT_ALLOWED_FOR_THIS_USER,
					"removeAll cannt be done with LIST_TYPE_FAVOURITE_UNIQUE filter type");
		}
	}

	/**
	 * Gets the index at which the current service is in the list
	 * 
	 * @see com.nds.epg.si.service.ServiceList#findService(com.nds.epg.si.service.ServiceLocator)
	 */
	public int findService(final ServiceLocator svcLoc)
			throws InvalidLocatorException, ServiceNotFoundException {

		if (svcLoc == null) {
			throw new InvalidLocatorException(0, "Null Locator Object");
		}

		ServiceLocator tempSvcLoc = null;
		FavouriteServiceImpl favouriteServiceInfo = null;

		int index = 0;
		final SIManager sIManager = SIManager.getInstance();
		// linear search in the list for finding the service
		for (index = 0; index < size(); index++) {

			try {
				favouriteServiceInfo = (FavouriteServiceImpl) super
						.elementAt(index);

				tempSvcLoc = (ServiceLocator) sIManager
								.getServiceLocator(favouriteServiceInfo
										.getChannelNum());
			} catch (NoSuchElementException e) {
				// continue the for loop if no element is found
				continue;
			} catch (InvalidParameterException e) {
				// continue the for loop if no element is found
				continue;
			}

			// check if the servicelocator obtained from native for the channel no in the list is matching  the given service locator	
			if ((tempSvcLoc != null)
					&& (tempSvcLoc.compareLocator(svcLoc))) {
				break;
			}
		}

		if (index >= size()) {
			throw new ServiceNotFoundException(0, "Unable to find service");
		}
		return index;
	}

	/**
	 * @param index
	 * @return
	 * @throws NoSuchElementException
	 */
	private Service getFavouriteService(
			final FavouriteServiceImpl favouriteServiceInfo)
			throws NoSuchElementException {

		final SIManager sIManager = SIManager.getInstance();
		ServiceLocator serviceLocator = null;
		Service service = null;

		final int channelNum = favouriteServiceInfo.getChannelNum();
		if (channelNum != ILLEGAL_SERVICE) {

			try {
				// Get the locator from the channel number
				serviceLocator = (ServiceLocator) sIManager
						.getServiceLocator(channelNum);
				// Get the service reference from the service lcoator
				service = sIManager.getService(serviceLocator);

			} catch (InvalidLocatorException e) {
				throw new NoSuchElementException("Invalid Locator");
			} catch (InvalidParameterException e) {
				throw new NoSuchElementException("Invalid Service Object");
			}
		}
		// No service set as favourite at the given index
		if (service == null && 
				filter.getFilterType() == FavouriteServiceListFilter.LIST_TYPE_FAVOURITE) {
			throw new NoSuchElementException(
					"No element found at the given index");
		}
		return service;

	}

	/**
	 * Gets the index at the first empty slot
	 * 
	 * @return
	 */
	private int getFirstEmptySlot() {

		int slotIndex = JNI.ERROR;

		FavouriteServiceImpl favouriteServiceInfo = new FavouriteServiceImpl();
		for (slotIndex = 0; slotIndex < size(); slotIndex++) {
			favouriteServiceInfo = (FavouriteServiceImpl) super
					.elementAt(slotIndex);
			if (favouriteServiceInfo.getChannelNum() == ILLEGAL_SERVICE) {
				break;
			}
		}
		return slotIndex;
	}

	/**
	 * Gets the list of channel numbers and stores them as array of integers
	 * 
	 * @return
	 */
	public Object[] getFavouriteServicesArray() {
		return super.elementData;
	}

	/**
	 * Gets the filter used to retrive the list
	 * 
	 * @return FavouriteServiceListFilter Object
	 */
	public FavouriteServiceListFilter getFilter() {
		return filter;
	}

	/**
	 * @see ServiceList <code>ServiceList</code> for more information.
	 */
	public int findService(final int channelNumber) throws ServiceNotFoundException {
		int index = JNI.ERROR;
		ServiceLocator svcLoc = null;
		try {
			svcLoc = (ServiceLocator) (SIManager.getInstance()
					.getServiceLocator(channelNumber));
			index = this.findService(svcLoc);
		} catch (InvalidParameterException e) {
			throw new ServiceNotFoundException(0, "Service not found");
		} catch (InvalidLocatorException e) {
			throw new ServiceNotFoundException(0, "Service not found");
		}
		return index; 
	}

	/**
	 * @throws InvalidParameterException
	 * @see ServiceList <code>ServiceList</code> for more information.
	 */
	public ServiceLocator getServiceLocatorAt(final int index)
			throws IndexOutOfBoundsException, InvalidParameterException {

		final SIManager sIManager = SIManager.getInstance();
		final FavouriteServiceImpl favouriteServiceImpl = (FavouriteServiceImpl) super
				.elementAt(index);

		return ((ServiceLocator) sIManager
				.getServiceLocator(favouriteServiceImpl.getChannelNum()));
	}

	/**
	 * Assign the favourite service in the currently active favourite service
	 * list to the given User. There will be no duplicate in the target user ID.
	 * Using this API, assignment will be done on the currently selected
	 * favourite service. [Note] :: This fecility is given to only Super User,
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
	 */
	public void assignToUser(final int userID) throws InvalidParameterException,
			IndexOutOfBoundsException, PersistentStoreException, UserException {
		assignToUser(userID, super.getCurrentIndex());
	}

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
	 */
	public void assignToUser(final int userID, final int slotNumber)
			throws InvalidParameterException, IndexOutOfBoundsException,
			UserException {

		int toUserID = UserManagerImpl.ILLEGAL_USER;
		if (this.userID == UserManager.ALL_USER) {
			toUserID = SuperUserImpl.SUPER_USER;
		} else {
			toUserID = userID;
		}

		if ((slotNumber < 0) || (slotNumber > size())) {
			throw new InvalidParameterException(0, "Invalid Index");
		}

		final FavouriteServiceImpl favouriteServiceImpl = (FavouriteServiceImpl) super
				.elementAt(slotNumber);

		final int size = natGetMaxListSize();

		if (getFavouriteServiceListSize(toUserID) >= size) {
			throw new IndexOutOfBoundsException("List already full");
		}

		DVBService service = null;
		try {
			service = (DVBService) SIManager.getInstance().getService(
					SIManager.getInstance().getServiceLocator(
							favouriteServiceImpl.getChannelNum()));
		} catch (InvalidLocatorException e) {
			e.printStackTrace();
		} catch (InvalidParameterException e) {
			e.printStackTrace();
		}
		final boolean isFavourite = UserManager.getInstance().isFavouriteChannel(
				toUserID, service);

		if (isFavourite == false) {
			favouriteServiceImpl.setUserID(toUserID);
			setElementAt(favouriteServiceImpl, slotNumber);
		} else {
			throw new UserException(UserException.OPERATION_FAILED,
					"this service is already present in that user");
		}
	}

	/**
	 * Returns the number of favourite services set by the user
	 * 
	 * @param userID
	 * @return the size of the favourite service list
	 * @throws PersistentStoreException
	 *             If NVRAM read failed
	 */
	private int getFavouriteServiceListSize(final int userID) {

		int favServiceListSize = 0;
		int listCount = 0;

		listCount = super.size();
		for (int i = 0; i < listCount; i++) {
			if (((FavouriteServiceImpl) super.elementData[i]).getUserID() == userID) {
				favServiceListSize++;
			}
		}
		return favServiceListSize;
	}

	public void setUserID(final int userID) {
		this.userID = userID;
	}

	/**
	 * Removes all the occurrences of the given service number in the list. 
	 * NOTE: This method ensures that the changes are made only in
	 * the local cache. It needs to call commit from the User, to
	 * save the changes in persistent store.
	 */
	private void removeAll(final ServiceLocator serviceLocator) throws NoSuchElementException,
			InvalidFilterException{

		ServiceLocator svcLoc = null;
		FavouriteServiceImpl favouriteServiceInfo = null;

		// If list is empty throw exception
		if (isEmpty()) {
			throw new NoSuchElementException();
		}
		
		for(int channel_index = 0; channel_index < size(); channel_index++ )
		{
			try {
				favouriteServiceInfo = (FavouriteServiceImpl) super
						.elementAt(channel_index);
				 
				svcLoc =  SIManager.getInstance()
						.getServiceLocator(favouriteServiceInfo
								.getChannelNum());
				
			} catch (NoSuchElementException e) {
				// continue the for loop if no element is found
				continue;
			} catch (InvalidParameterException e) {
				// continue the for loop if no element is found
				continue;
			}
			try
			{
				// check if the service in the list matches the given service
				if ((svcLoc != null) && svcLoc.compareLocator(serviceLocator)){						
						 //remove the element at the index
					switch(filter.getFilterType()){
					  	case FavouriteServiceListFilter.LIST_TYPE_ALL:
						 //remove the element at the index
						 remove(channel_index);
						 break;
						case FavouriteServiceListFilter.LIST_TYPE_FAVOURITE:
						 //removes the element from the vector
						 removeElementAt(channel_index);
						 channel_index--;//elements have been pre-aligned. So this extra-fix.
						break;
					default:
						break;
					 }
				}
			}
			catch ( InvalidLocatorException e )
			{
				e.printStackTrace();
			}
		}
	}
	
	/* Native Functions */

	private static native int natGetFavouriteServiceListSize(int user,
			int filter);

	private static native int natGetMaxListSizeAllUsers();

	private static native int natGetMaxListSize();
}