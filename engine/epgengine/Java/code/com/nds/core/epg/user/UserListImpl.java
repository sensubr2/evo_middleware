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
 *  Task/Module Name    :  com.nds.core.epg.user
 *  File Name           :  FavouriteChannelsList.java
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

import com.nds.core.epg.appbase.ListIteratorImpl;
import com.nds.core.epg.system.persistentstore.PersistentStoreManagerImpl;
import com.nds.epg.appbase.JNI;
import com.nds.epg.system.persistentstore.PersistentStoreException;
import com.nds.epg.system.persistentstore.PersistentStoreManager;
import com.nds.epg.user.User;
import com.nds.epg.user.UserList;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.user.UserManager;

public class UserListImpl extends ListIteratorImpl implements UserList {

	private static final int ILLEGAL_USER = 0xffff;

	/**
	 * Constructs a UserImpl
	 */
	public UserListImpl() throws PersistentStoreException {
		final int userListSize = natGetUserListSize();

		if (userListSize == JNI.ERROR) {
			throw new PersistentStoreException(
					PersistentStoreException.NVRAM_GET_FAILED,
					"Unable to get the FavouriteServiceList");
		}

		for (int index = 0; index < userListSize; index++) {
			// create a new favourite user with a valid entry
			this.add(new Integer(index));
		}

		// Set index
		if(userListSize > 0) {
			setCurrentIndex(0);
		}
	}

	/*
		consturcts a favourite user list for the given channel number. 
	*/
	public UserListImpl(final int channelNum) throws InvalidParameterException,NoSuchElementException
						,PersistentStoreException
			 {
		int[] usersArray = null;
		
		if (channelNum == FavouriteServiceListImpl.ILLEGAL_SERVICE) {
			throw new InvalidParameterException(0, "Null Service object");
		}
		usersArray = ((PersistentStoreManagerImpl) PersistentStoreManager
				.getInstance()).getUserIdsOfFavCh( channelNum );
		
			
		for (int userIndex = 0; userIndex < usersArray.length; userIndex++) {
			this.add(new Integer(usersArray[userIndex]));
		}
		if (usersArray.length > 0)
			setCurrentIndex(0);
	}

	/**
	 * Get the list element at the given currentUserIndex (zero based) NOTE: Do
	 * not rely on a reference to another element in the same list as the
	 * implementation of ListIterator objects allows for the underlying object
	 * fields to be changed (e.g. each element is the same object)
	 * 
	 * @param currentUserIndex
	 *            The currentUserIndex to get
	 * 
	 * @throws IndexOutOfBoundsException
	 *             if currentUserIndex is invalid
	 */
	public Object elementAt(final int idx) throws IndexOutOfBoundsException,
			NoSuchElementException {
		// Get the User object at the given index
		final Integer Index = (Integer) super.elementAt(idx);
		return getUser(Index.intValue());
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
		return getUser(Index.intValue());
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
		return getUser(Index.intValue());
	}

	/**
	 * Gets the current Object
	 * 
	 * @see com.nds.epg.appbase.ListIterator#getCurrentElement()
	 */
	public Object getCurrentElement() throws NoSuchElementException {
		final Integer Index = (Integer) super.getCurrentElement();
		return getUser(Index.intValue());
	}

	/**
	 * Sets the user in the UserList to Null, indicating that the slot
	 * is empty. It should be noted that this call ensures the entry in NVRAM is
	 * also invalidated, hence it is not required to call committ after the
	 * remove method is called.
	 * 
	 * @see com.nds.epg.appbase.Iterator#remove()
	 */
	public void remove() throws IllegalStateException, NoSuchElementException {

		if (isEmpty()) {
			throw new NoSuchElementException("List Empty");
		}

		// Invalidate the user at the current index - Local Cache
		this.setElementAt(new Integer(ILLEGAL_USER), this.getCurrentIndex());

		// Remove the user from NVRAM - Persistent Store
		try {
			final User user = (User)this.getCurrentElement();
			((PersistentStoreManagerImpl) PersistentStoreManager.getInstance())
					.removeUser(this.getCurrentIndex(), user.getID());
		} catch (PersistentStoreException e) {
			throw new IllegalStateException();
		}
	}

	/**
	 * Gets the user at the given index
	 * 
	 * @param index
	 *            from which to retrieve the User Object
	 * @return the User at the given index
	 * @throws NoSuchElementException
	 */
private User getUser(int index) throws NoSuchElementException {

		UserImpl favUserImpl = null;

		// User has been removed at this index
		if (index == ILLEGAL_USER) {
			throw new NoSuchElementException();
		}
		
		/*
		 * For user type ALL_USER Engine need to change the index to get the
		 * user at 0 and then change the user id to ALL_USER
		 */
		if(index == UserManager.ALL_USER)
		{   
			index = 0;
			try {
				favUserImpl = (UserImpl) ((PersistentStoreManagerImpl) PersistentStoreManager
					.getInstance()).getUser(index);
			} catch (PersistentStoreException psE) {
			      throw new NoSuchElementException(psE.getMessage());
			}
			favUserImpl.setID(UserManager.ALL_USER);
		}else{
		// Get the favourite user from the NVRAM
		try {
			favUserImpl = (UserImpl) ((PersistentStoreManagerImpl) PersistentStoreManager
					.getInstance()).getUser(index);
		} catch (PersistentStoreException psE) {
			throw new NoSuchElementException(psE.getMessage());
		}
		}
		// return the favourite user
		return (User) favUserImpl;
		
	}
	/* Native Functions */

	private static native int natGetUserListSize();

}
