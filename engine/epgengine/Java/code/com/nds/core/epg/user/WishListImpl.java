//[FEATURE_WISHLIST_START]//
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
 *  Project Name        :  NDS Core EPG Engine Implementation
 *  Task/Module Name    :  com.nds.core.epg.user
 *  File Name           :  WishListImpl.java
 *  Author              :  SuniKumar R
 *  Originated          :
 *
 ******************************************************************************/
package com.nds.core.epg.user;

import java.util.Vector;

import com.nds.core.util.ListImpl;
import com.nds.core.util.OperationNotSupportedException;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.appbase.JNI;
import com.nds.epg.appbase.Locator;
import com.nds.epg.user.WishList;
import com.nds.epg.user.WishListException;
import com.nds.epg.user.WishListItem;

public class WishListImpl extends ListImpl implements WishList {
	private Vector wishListItem;
	private int userId;

	/* Default constructor */
	public WishListImpl(final int userId) throws WishListException {
		int retVal = JNI.ERROR;
		Object[] wishListItemObj;

		this.userId = userId;
		this.wishListItem = new Vector(0, 1);

		// Get the list size of wish list content identifiers stored in NVRAM.
		final int currentWishListSize = natGetWishListSize();

		if (currentWishListSize > 0) {
			// Initialize the wishListItem vector.
			this.wishListItem = new Vector(0, currentWishListSize);
			Integer[] locTypes = new Integer[currentWishListSize];
			for (int i = 0; i < currentWishListSize; i++) {
				locTypes[i] = new Integer(0);
			}

			// Need to get the Locator type here and pass it to
			// WishListItemImpl constructor, so that Locator object can be
			// created accordingly..
			retVal = natGetWishListLocatorTypes(locTypes, currentWishListSize);
			if (retVal == JNI.OK) {
				for (int i = 0; i < currentWishListSize; i++) {
					try {
						wishListItem.addElement(new WishListItemImpl(locTypes[i].intValue()));
					} catch (UnsupportedOperationException e) {
						retVal = JNI.ERROR;
						break;
					} catch (IllegalStateException e) {
						retVal = JNI.ERROR;
						break;
					} catch (IllegalArgumentException e) {
						retVal = JNI.ERROR;
						break;
					}
				}

				if (retVal != JNI.ERROR) {
					wishListItemObj = getWishListObjectArray();
					retVal = natGetWishList(wishListItemObj, currentWishListSize);
				}

				if (retVal != JNI.OK) {
					UserManagerImpl
							.throwWishListException(WishListException.FAILED);
				}
			}
		}
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.core.util.ListImpl#add(java.lang.Object)
	 */
	public boolean add(final Object object) {
		boolean ret = false;
		boolean exist = false;

		if (object == null) {
			throw new IllegalArgumentException();
		}

		if ((object instanceof WishListItem) != true) {
			throw new ClassCastException();
		}

		exist = contains(object);
		if (exist != true) {
			wishListItem.addElement(object);
			ret = true;
		}

		return ret;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.core.util.ListImpl#add(int, java.lang.Object)
	 */
	public void add(final int index, final Object object) {
		boolean exist = false;
		if (object == null) {
			throw new IllegalArgumentException();
		}

		if ((object instanceof WishListItem) != true) {
			throw new ClassCastException();
		}

		if (index < 0 || index > this.wishListItem.size()) {
			throw new IndexOutOfBoundsException();
		}

		exist = contains(object);
		if (exist != true) {
			wishListItem.insertElementAt(object, index);
		}
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.core.util.ListImpl#get(int)
	 */
	public Object get(final int index) throws IndexOutOfBoundsException {
		if (index < 0 || index > this.wishListItem.size()) {
			throw new IndexOutOfBoundsException();
		}

		return this.wishListItem.elementAt(index);
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.core.util.ListImpl#isEmpty()
	 */
	public boolean isEmpty() {
		return (this.wishListItem.size() == 0? true : false);
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.core.util.ListImpl#remove(int)
	 */
	public Object remove(final int index) {
		if (index < 0 || index >= this.wishListItem.size()) {
			throw new IndexOutOfBoundsException();
		}

		final WishListItem object = (WishListItem) this.wishListItem.elementAt(index);
		this.wishListItem.removeElementAt(index);
		return object;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.core.util.ListImpl#remove(java.lang.Object)
	 */
	public boolean remove(final Object object) {
		int count = 0;
		boolean isRemoved = false;

		if (object == null) {
			throw new IllegalArgumentException();
		}

		if (!(object instanceof WishListItem)) {
			throw new ClassCastException();
		}

		final Locator locator = ((WishListItem) object).getLocator();
		if (locator == null || locator.getType() == Locator.LOCATOR_TYPE_UNKNOWN) {
			throw new IllegalArgumentException();
		}

		for (count = 0; count < wishListItem.size(); count++) {
			final WishListItem wlItem = (WishListItem) wishListItem.elementAt(count);

			try {
				if (locator.equal(wlItem.getLocator())) {
					remove(count);
					isRemoved = true;
					break;
				}
			} catch (InvalidLocatorException e) {
				isRemoved = false;
			}
		}
		return isRemoved;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.core.util.ListImpl#removeAll()
	 */
	public boolean removeAll() {
		this.wishListItem.removeAllElements();
		return true;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.core.util.ListImpl#size()
	 */
	public int size() {
		return this.wishListItem.size();
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.core.util.ListImpl#contains(java.lang.Object)
	 */
	public boolean contains(final Object object) {
		boolean contains = false;

		final Locator locator = ((WishListItem) object).getLocator();
		if (locator == null || locator.getType() == Locator.LOCATOR_TYPE_UNKNOWN) {
			throw new IllegalArgumentException();
		}

		for (int count = 0; count < wishListItem.size(); count++) {
			final WishListItem wlItem = (WishListItem) wishListItem.elementAt(count);

			try {
				if (locator.equal(wlItem.getLocator())) {
					contains = true;
					break;
				}
			} catch (InvalidLocatorException e) {
				contains = false;
			}
		}
		return contains;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.core.util.ListImpl#set(int, java.lang.Object)
	 */
	public Object set(final int index, final Object object) {
		throw new OperationNotSupportedException(
				OperationNotSupportedException.SET_OPERATION_NOT_SUPPORTED,
				"set at index operation is not supported ");
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.core.util.ListImpl#destroy()
	 */
	public void destroy() {
		throw new OperationNotSupportedException(
				OperationNotSupportedException.SET_OPERATION_NOT_SUPPORTED,
				"destroy operation is not supported ");

	}

	protected Object[] getWishListObjectArray() {
		Object[] obj = new WishListItem[wishListItem.size()];

		for (int idx = 0; idx < wishListItem.size(); idx++) {
			obj[idx] = wishListItem.elementAt(idx);
		}
		return obj;
	}


	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.user.WishList#getUserId()
	 */
	public int getUserId() {
		return this.userId;
	}

	/*
	 * Native Methods
	 */

	private static native int natGetWishListSize();

	private static native int natGetWishListLocatorTypes(Integer[] locType,
			int currentWishListSize);

	private static native int natGetWishList(Object[] wishListItem, int size);
}
//[FEATURE_WISHLIST_END]//
