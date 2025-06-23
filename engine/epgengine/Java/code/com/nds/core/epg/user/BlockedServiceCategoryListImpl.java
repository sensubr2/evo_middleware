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
 *  File Name           :  BlockedServiceCategoryListImpl.java
 *  Author              :  Vgonupal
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

import com.nds.core.epg.system.persistentstore.PersistentStoreManagerImpl;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.si.service.ServiceCategory;
import com.nds.epg.appbase.JNI;
import com.nds.epg.system.persistentstore.PersistentStoreException;
import com.nds.epg.user.BlockedServiceCategoryList;
import com.nds.core.epg.appbase.ListIteratorImpl;
import com.nds.core.epg.si.service.DVBServiceCategoryImpl;


public class BlockedServiceCategoryListImpl extends ListIteratorImpl implements
		BlockedServiceCategoryList {

	private int maxListSize;

	public BlockedServiceCategoryListImpl()
			throws PersistentStoreException {

		int blockedServiceCategoryListSize = JNI.ERROR;
		int blockedListSize = JNI.ERROR;

		maxListSize = natGetMaxBlockedServiceCategoryListSize();
		
		blockedListSize = natGetBlockedServiceCategoryListSize();

		if (blockedListSize == JNI.ERROR) {
			throw new PersistentStoreException();
		}

		// Initialise the empty list
		for (int index = 0; index < blockedListSize; index++) {
			this.add(new DVBServiceCategoryImpl());
		}

		// Get the complete list from PersistentStore - todo
		super.elementData = ((PersistentStoreManagerImpl) PersistentStoreManagerImpl
				.getInstance()).getBlockedServiceCategoryList(blockedListSize);
		


		if (blockedServiceCategoryListSize > 0) {
			setCurrentIndex(0);
		}
	}

	/**
	 * Sets a given service category as a blocked at the first available empty
	 * slot. There will be no duplicate entries in the list of blocked service categories.
	 * Note: The changes made are only reflected in the Local Cache, and the
	 * application should call commit from the SuperUser to save the changes
	 * permanently.
	 * 
	 * @param service category
	 *            The service category which has to be added to the list
	 * @throws InvalidParameterException
	 *             If the service category to be added is empty
	 * @throws IndexOutOfBoundsException
	 *             If the list is full
	 */
	public void setBlockedServiceCategory(ServiceCategory serviceCategory)
			throws InvalidParameterException,IndexOutOfBoundsException {


		if (size() >= maxListSize) {
			throw new IndexOutOfBoundsException("List already full");
		}

		if (serviceCategory == null) {
			throw new InvalidParameterException(0, "Null servicecategory object");
		}

		final int servicecategoryIndex = indexOf((DVBServiceCategoryImpl)serviceCategory, 0);

		// Add the service categoy to the list if its not there
		if (servicecategoryIndex == JNI.ERROR) {
			add(serviceCategory);
		}
	}
	
	/**
	 * Removes a given service category from the list of blocked service categories.
	 * Note: The changes made are reflected only in the local cache and the application
	 * will have to call commit from the SuperUser to save the changes
	 * permanently.
	 *
	 * @param service category
	 *            The service category which has to be added to the list
	 * @throws NoSuchElementException
	 *             If the service category to be added is an invalid 
	 */
	public void remove(final ServiceCategory serviceCategory) throws NoSuchElementException {

		final int servicecategoryIndex = indexOf((DVBServiceCategoryImpl)serviceCategory, 0);

		if (servicecategoryIndex == JNI.ERROR) {
			throw new NoSuchElementException("Unable to find service category");
		}
		
		// Remove the element from the Vector
		removeElementAt(servicecategoryIndex);

	}
	
	/**
	 * This method clears the list of the blocked service cateogries, such that none of
	 * the service cateogries are blocked. Note: The changes made are reflected only in
	 * the local cache and the application will have to call commit from the
	 * SuperUser to save the changes permanently.
	 *
	 * @throws IllegalStateException
	 *             If the operation failed
	 * @throws NoSuchElementException
	 *             If the list is already empty
	 */
	public void removeAll() throws IllegalStateException,
			NoSuchElementException {

		// If list is empty throw exception
		if (isEmpty()) {
			throw new NoSuchElementException("List Empty");
		}

		removeAllElements();		
	}
	
	private int indexOf(final DVBServiceCategoryImpl dvbServiceCategory, int index) {

		int foundIndex = JNI.ERROR;

		if (index < 0)
			index = 0;

		if (dvbServiceCategory != null) {
			for (int i = index; i < size(); i++) {
				if (dvbServiceCategory.isEqualTo((DVBServiceCategoryImpl) super.elementAt(i))) {
					foundIndex = i;
					break;
				}
			}
		}
		return foundIndex;
	}

	/**
	 * Gets the list of blocked service categories as an object array
	 * 
	 * @return
	 */
	public Object[] getServiceCategoryObjectArray() {

		return super.getListObjectArray();
	}

	/* Native Functions */
	private native static int natGetMaxBlockedServiceCategoryListSize();

	private native static int natGetBlockedServiceCategoryListSize();
	
}

