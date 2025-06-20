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
 *  Project Name        :  NDS Core EPG Engine
 *  Task/Module Name    :  com.nds.core.epg.service.BlockedChannel
 *  File Name           :  BlockedChannelsList.java
 *  Author              :  LatishG
 *  Originated          :
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *  $Revision:   1.6  $$Author:   santoshk  $$Date:   Jun 11 2007 15:13:32  $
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
import com.nds.epg.si.service.InvalidServiceException;
import com.nds.epg.si.service.Service;
import com.nds.epg.si.service.ServiceList;
import com.nds.epg.si.service.ServiceLocator;
import com.nds.epg.si.service.ServiceNotFoundException;
import com.nds.epg.system.persistentstore.PersistentStoreException;
import com.nds.epg.user.BlockedServiceList;
import com.nds.epg.user.BlockedServiceListFilter;
import com.nds.epg.user.InvalidFilterException;

public class BlockedServiceListImpl extends ServiceListImpl implements
		BlockedServiceList {

	private static final int ILLEGAL_SERVICE = 0xfffe;

	private BlockedServiceListFilter filter;

	private int maxListSize;

	public BlockedServiceListImpl(final BlockedServiceListFilter filter)
			throws PersistentStoreException {

		final int filterType = filter.getFilterType();
		int blockedListSize = JNI.ERROR;

		maxListSize = natGetMaxListSize();

		if (filterType == BlockedServiceListFilter.LIST_TYPE_BLOCKED) {
			blockedListSize = natGetBlockedListSize();
		} else if (filterType == BlockedServiceListFilter.LIST_TYPE_ALL) {
			blockedListSize = maxListSize;
		}

		if (blockedListSize == JNI.ERROR) {
			throw new PersistentStoreException();
		}

		// Initialise the empty list
		for (int index = 0; index < blockedListSize; index++) {
			this.add(new Integer(ILLEGAL_SERVICE));
		}

		// Get the complete list from PersistentStore - todo
		super.elementData = ((PersistentStoreManagerImpl) PersistentStoreManagerImpl
				.getInstance()).getBlockedServiceList(blockedListSize,
				filterType);

		this.filter = filter;

		if (blockedListSize > 0) {
			setCurrentIndex(0);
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

		final Integer Index = (Integer) super.elementAt(idx);
		return getBlockedService(Index);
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

		final Integer Index = (Integer) super.next();
		return getBlockedService(Index);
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

		final Integer Index = (Integer) super.previous();
		return getBlockedService(Index);
	}

	/**
	 * Gets the current Object
	 * 
	 * @see com.nds.epg.appbase.ListIterator#getCurrentElement()
	 */
	public Object getCurrentElement() throws NoSuchElementException {

		final Integer Index = (Integer) super.getCurrentElement();
		return getBlockedService(Index);
	}

	/**
	 * Sets a given service as a blocked services at the first available empty
	 * slot. There will be no duplicate entries in the list of blocked services.
	 * Note: The changes made are only reflected in the Local Cache, and the
	 * application should call commit from the SuperUser to save the changes
	 * permanently.
	 * 
	 * @param service
	 *            The service which has to be added to the list
	 * @throws InvalidServiceException
	 *             If the service to be added is an invalid service
	 */
	public void setBlockedService(final Service service)
			throws InvalidServiceException, InvalidFilterException {

		final int filterType = filter.getFilterType();

		if (filterType == BlockedServiceListFilter.LIST_TYPE_ALL) {
			// block the service by getting the first empty slot as the index
			setBlockedService(service, getFirstEmptySlot());

		} else if (filterType == BlockedServiceListFilter.LIST_TYPE_BLOCKED) {

			if (size() >= maxListSize) {
				throw new IndexOutOfBoundsException("List already full");
			}

			if (service == null) {
				throw new InvalidServiceException(0, "Null service object");
			}

			// Get the service channel number
			final Integer serviceChNum = new Integer(((DVBServiceImpl) service)
					.getServiceChannelNumber());

			// Add the service to the list if its not there
			if (!contains(serviceChNum)) {
				add(serviceChNum);
			}
		}
	}

	/**
	 * Sets the given service as blocked in the list of blocked services at the
	 * given index. There will be no duplicate entries in the list of blocked
	 * services. Note: The changes made are reflected only in the local cache
	 * and the application will have to call commit from the SuperUser to save
	 * the changes permanently.
	 * 
	 * @param service
	 *            The service which has to be added to the list
	 * @param slotNum
	 *            Index at which the blocked service is to be added
	 * 
	 * @throws InvalidServiceException
	 *             If the service to be added is an invalid service
	 */
	public void setBlockedService(final Service service, final int slotNum)
			throws InvalidServiceException, IndexOutOfBoundsException,
			InvalidFilterException {

		final int filterType = filter.getFilterType();

		if (filterType == BlockedServiceListFilter.LIST_TYPE_BLOCKED) {
			throw new InvalidFilterException(
					InvalidFilterException.INVALID_FILTER_TYPE,
					"SlotNumber can not be used for Filter Type LIST_BLOCKED");
		}

		// Is DVBService Null
		if (service == null) {
			throw new InvalidServiceException(0, "Null Service Object");
		}

		// check for bounds
		if ((slotNum < 0) || (slotNum > size())) {
			throw new IndexOutOfBoundsException("Invalid Index");
		}

		// Store the service channel number of the service in the list
		final Integer channelNum = new Integer(((DVBServiceImpl) service)
				.getServiceChannelNumber());

		// If filter type is LIST_ALL then, set the service at the given slot
		if ((filterType == BlockedServiceListFilter.LIST_TYPE_ALL)
				&& (!contains(channelNum))) {
			setElementAt(channelNum, slotNum);
		}
	}

	/**
	 * Removes a given service from the list of blocked services. Note: The
	 * changes made are reflected only in the local cache and the application
	 * will have to call commit from the SuperUser to save the changes
	 * permanently.
	 * 
	 * @param service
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

		try {
			index = findService(service.getServiceLocator());
		} catch (InvalidLocatorException e) {
			throw new NoSuchElementException("Invalid Locator");
		} catch (ServiceNotFoundException e) {
			throw new NoSuchElementException("Service Not found");
		}

		if (filter.getFilterType() == BlockedServiceListFilter.LIST_TYPE_ALL) {
			// Remove the service in the list at the found slot
			remove(index);
		} else if (filter.getFilterType() == BlockedServiceListFilter.LIST_TYPE_BLOCKED) {
			// Remove the element from the Vector
			removeElementAt(index);
		}
	}

	/**
	 * Removes the service from the list of Blocked services, which is at the
	 * given slotNum. Note: The changes made are reflected only in the local
	 * cache and the application will have to call commit from the SuperUser to
	 * save the changes permanently.
	 * 
	 * @param slotNum
	 *            slotNum at which the service is to be removed
	 * @throws NoSuchElementException
	 *             If there is no service blocked at the given index
	 * @throws IndexOutOfBoundsException
	 *             If the index is out of bounds of the size of the list
	 * @throws InvalidFilterException
	 *             if this method is operated on the list that was retrieved by
	 *             using an invalid filter.
	 */
	public void remove(final int slotNum) throws NoSuchElementException,
			IndexOutOfBoundsException, InvalidFilterException {

		if (filter.getFilterType() == BlockedServiceListFilter.LIST_TYPE_BLOCKED) {
			throw new InvalidFilterException(
					InvalidFilterException.INVALID_FILTER_TYPE,
					"Incorrect usage of LIST_TYPE_BLOCKED filter");
		}

		DVBServiceImpl blockedService = null;

		// Check for index being within the bounds of List
		if ((slotNum < 0) || (slotNum > size())) {
			throw new IndexOutOfBoundsException("Invalid Index");
		}

		// If the list is not empty remove the channel from the given index
		if (isEmpty()) {
			throw new NoSuchElementException("List Empty");
		}

		// If there is no service at the given index, then throw exception
		blockedService = (DVBServiceImpl) elementAt(slotNum);
		if (blockedService == null) {
			throw new NoSuchElementException("No Service at the given index");
		}

		// Remove the service at the given index in the local object (cache)
		setElementAt(new Integer(ILLEGAL_SERVICE), slotNum);
	}

	/**
	 * Removes the current element in the list.
	 * 
	 * @see com.nds.epg.appbase.Iterator#remove()
	 */
	public void remove() throws IllegalStateException, NoSuchElementException {
		// Remove the element at the current index
		try {
			remove(getCurrentIndex());
		} catch (InvalidFilterException e) {
			throw new IllegalStateException(e.getMessage());
		}
	}

	/**
	 * This method clears the list of the blocked services, such that none of
	 * the services are blocked. Note: The changes made are reflected only in
	 * the local cache and the application will have to call commit from the
	 * SuperUser to save the changes permanently.
	 */
	public void removeAll() throws IllegalStateException,
			NoSuchElementException {

		// If list is empty throw exception
		if (isEmpty()) {
			throw new NoSuchElementException("List Empty");
		}

		if (filter.getFilterType() == BlockedServiceListFilter.LIST_TYPE_BLOCKED) {
			// Remove from the Vector
			removeAllElements();
		} else if (filter.getFilterType() == BlockedServiceListFilter.LIST_TYPE_ALL) {
			// Set Illegal service at all slots
			for (int index = 0; index < size(); index++) {
				setElementAt(new Integer(ILLEGAL_SERVICE), index);
			}
		}
	}

	/**
	 * Gets the blocked service from the list at the given index
	 * 
	 * @param Index
	 * @return
	 * @throws NoSuchElementException
	 */
	private Service getBlockedService(final Integer Index)
			throws NoSuchElementException {

		final SIManager sIManager = SIManager.getInstance();
		ServiceLocator serviceLocator = null;
		Service service = null;

		if (Index.intValue() != ILLEGAL_SERVICE) {

			try {
				// Get the locator from the channel number
				serviceLocator = (ServiceLocator) sIManager
						.getServiceLocator(Index.intValue());

				// Get the service reference from the service lcoator
				service = sIManager.getService(serviceLocator);

			} catch (InvalidLocatorException e) {
				throw new NoSuchElementException("Invalid Locator");
			} catch (InvalidParameterException e) {
				throw new NoSuchElementException("Invalid Service Object");
			}
		}

		if (service == null) {
			throw new NoSuchElementException(
					"No element found at the given index");
		}

		// Return the service
		return service;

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

		int index = 0;
		ServiceLocator tempSvcLoc = null;
		final SIManager sIManager = SIManager.getInstance();
		// linear search in the list for finding the service
		for (index = 0; index < size(); index++) {

			try {
				final Integer ChannelNo = (Integer) super.elementAt(index);

				tempSvcLoc = (ServiceLocator) sIManager.getServiceLocator(ChannelNo.intValue());
			} catch (NoSuchElementException e) {
				// continue the for loop if no element is found
				continue;
			} catch (InvalidParameterException e) {
				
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
	 * Gets the first empty slot at which the service can be set as blocked
	 * 
	 * @return the index of the first empty slot
	 */
	private int getFirstEmptySlot() {

		Integer channelNum = null;
		int slotIndex = JNI.ERROR;

		// Iterate through the list to get the first empty slot
		for (slotIndex = 0; slotIndex < size(); slotIndex++) {

			channelNum = (Integer) super.elementAt(slotIndex);
			if (channelNum.intValue() == ILLEGAL_SERVICE) {
				break;
			}
		}
		return slotIndex;
	}

	/**
	 * Gets the list of blocked channels as an integer array
	 * 
	 * @return
	 */
	public int[] getBlockedChannelNumArray() {

		int[] blockedChannel = new int[size()];
		final Object[] oA = super.getListObjectArray();

		for (int i = 0; i < size(); i++) {
			blockedChannel[i] = ((Integer) oA[i]).intValue();
		}
		return blockedChannel;
	}

	/**
	 * GEts the filter type used to retrieve the list
	 * 
	 * @return
	 */
	public BlockedServiceListFilter getFilter() {
		return this.filter;
	}

	/**
	 * @see ServiceList <code>ServiceList</code> for more information.
	 */
	public int findService(final int channelNumber) throws ServiceNotFoundException {
		int index = -1;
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
		final Integer ChannelNo = (Integer) super.elementAt(index);

		return (sIManager.getServiceLocator(ChannelNo
					.intValue()));

	}
	
	/* Native Functions */
	private native static int natGetBlockedListSize();

	private native static int natGetMaxListSize();

}
