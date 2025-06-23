//[FEATURE_IP_SUPPORT_START]//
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
 *  Project Name        :  IPVOD & PDL                                            	
 *  Task/Module Name    :  com.nds.core.impl.ip							
 *  File Name           :  ServerInfoListImpl.java         						*
 *  Author              :  SHIV KEDIA                                       	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal Multiple Information for a server  *                      :                                                      	*
 *                                                                             	*
 ******************************************************************************* */

package com.nds.core.ip;

import java.util.NoSuchElementException;
import java.util.Vector;

/**
 * <p>
 * <code>ServerInfoListImpl</code> is the implementation class.
 * </p>
 * 
 * <p>
 * <code>ServerInfoListImpl</code> will implements the
 * <code>ServerInfoList</code> interface.
 * </p>
 */
class ServerInfoListImpl extends Vector implements ServerInfoList {

	/**
	 * Current indexing cursor
	 */
	private int listIndex = 0;

	/**
	 * Index of element returned by most recent call to next or previous. Reset
	 * to -1 if this element is deleted by a call to remove.
	 */
	private int lastRet = 0;

	private static final int LIST_ERROR = -1;

	/**
	 * protected constructor of the list InetAddressListImpl implementation.
	 * 
	 */
	protected ServerInfoListImpl() {
		super(0, 5);
		this.listIndex = 0;
		this.lastRet = 0;
	}

	/**
	 * Constructor of the ServerInfoList implementation.
	 * 
	 */
	protected ServerInfoListImpl(ServerInfoFilter filter) throws IPException {

		/* Create the server Info List Cache . */
		int listSize = natCreateServerInfoListCache(filter);

		if (listSize > 0) {
			for (int i = 0; i < listSize; i++) {
				try {
					this.addElement(new ServerInfoImpl());
				} catch (Exception e1) {
					listSize = LIST_ERROR;
					break;
				}
			}
			/**
			 * get the native data. Fill the Lsit from native
			 */
			listSize = natGetServerInfoList(filter, this.getListObjectArray(),
					0, listSize);
			try {
				this.setCurrentIndex(0);
			} catch (IndexOutOfBoundsException e2) {
				listSize = LIST_ERROR;
			}
		}
		natDestoryServerInfoListCache(filter);
		if (listSize <= LIST_ERROR) {
			throw new IPException(IPException.SERVER_INFO_LIST_CREATION_FALIED);
		}

	}

	private Object[] getListObjectArray() {
		return super.elementData;
	}

	/**
	 * Iterator interface method implementation.
	 * 
	 * @see com.nds.core.util.Iterator#hasNext() implementation of interface
	 *      methods.
	 */
	public boolean hasNext() {
		boolean isNextAvaliable = false;
		if (this.lastRet < this.size()) {
			isNextAvaliable = true;
		}
		return isNextAvaliable;
	}

	/**
	 * Iterator interface method implementation.
	 * 
	 * @see com.nds.core.util.Iterator#next()
	 */
	public Object next() throws NoSuchElementException {
		ServerInfo obj = null;
		try {
			obj = (ServerInfo) super.elementAt(this.lastRet);
		} catch (ArrayIndexOutOfBoundsException e) {
			throw new NoSuchElementException();
		}
		this.listIndex = this.lastRet;
		this.lastRet++;
		return obj;
	}

	/**
	 * ListIterator
	 * 
	 * @see com.nds.core.util interface method implementation.
	 * 
	 * @see com.nds.core.util.ListIterator#hasPrevious()
	 */

	public boolean hasPrevious() {
		boolean isPrevAvaliable = false;
		if (this.listIndex > 0) {
			isPrevAvaliable = true;
		}
		return isPrevAvaliable;
	}

	/**
	 * ListIterator
	 * 
	 * @see com.nds.core.util interface method implementation.
	 * 
	 * @see com.nds.core.util.ListIterator#previous()
	 */

	public Object previous() throws NoSuchElementException {
		ServerInfo obj = null;
		try {
			obj = (ServerInfo) super.elementAt(this.listIndex - 1);
		} catch (ArrayIndexOutOfBoundsException e) {
			throw new NoSuchElementException();
		}
		this.lastRet = this.listIndex;
		this.listIndex--;
		return obj;
	}

	/**
	 * ListIterator
	 * 
	 * @see com.nds.core.util interface method implementation. Returns the index
	 *      of the element that would be returned by a subsequent call to
	 *      next(). (Returns list size if the list iterator is at the end of the
	 *      list.)
	 * 
	 * @return the index of the element that would be returned by a subsequent
	 *         call to next(), or list size if list iterator is at end of list.
	 */

	public int nextIndex() throws NoSuchElementException {
		if (hasNext()) {
			return listIndex + 1;
		} else {
			throw new NoSuchElementException();
		}
	}

	/**
	 * ListIterator [@see com.nds.core.util] interface method implementation.
	 * Returns the index of the element that would be returned by a subsequent
	 * call to previous().(Returns -1 if the list iterator is at the beginning
	 * of the list.)
	 * 
	 * @return the index of the element that would be returned by a subsequent
	 *         call to previous(), or -1 if list iterator is at beginning of
	 *         list.
	 */

	public int previousIndex() throws NoSuchElementException {
		if (hasPrevious()) {
			return listIndex - 1;
		} else {
			throw new NoSuchElementException();
		}
	}

	/**
	 * Method implementation specific to InetAdrressList class.
	 */

	public Object elementAt(int index) throws NoSuchElementException {
		ServerInfo obj = null;
		try {
			obj = (ServerInfo) (super.elementAt(index));
		} catch (ArrayIndexOutOfBoundsException e) {
			throw new NoSuchElementException();
		}
		return obj;
	}

	/**
	 * Method implementation specific to InetAdrressList class.
	 */

	public Object getCurrentElement() throws NoSuchElementException {
		ServerInfo obj = null;
		try {
			obj = (ServerInfo) (super.elementAt(this.listIndex));
		} catch (ArrayIndexOutOfBoundsException e) {
			throw new NoSuchElementException();
		}
		return obj;
	}

	/**
	 * Method implementation specific to InetAdrressList class.
	 */

	public int getCurrentIndex() {
		return this.listIndex;
	}

	/**
	 * Method implementation specific to InetAdrressList class.
	 */

	public void setCurrentIndex(int index) throws IndexOutOfBoundsException {
		if (index < 0 || index >= this.size()) {
			throw new IndexOutOfBoundsException();
		}
		this.listIndex = index;
		this.lastRet = index;
	}

	/**
	 * Method implementation specific to InetAdrressList class.
	 */

	public int size() {
		return super.size();
	}

	/**
	 * Method implementation specific to InetAdrressList class.
	 */

	public boolean hasMoreElements() {
		return this.hasNext();
	}

	/**
	 * Method implementation specific to InetAdrressList class.
	 */

	public boolean isEmpty() {
		boolean isEmpty = false;
		if (this.size() == 0) {
			isEmpty = true;
		}
		return isEmpty;
	}

	/**
	 * ####### METHOD NOT SUPPORTED ########## Iterator interface method
	 * implementation.
	 * 
	 * @see com.nds.core.util.Iterator#remove() For the ServerInfoList this
	 *      method is not supported
	 */
	public void remove() throws UnsupportedOperationException,
			IllegalStateException {
		throw new UnsupportedOperationException();
	}

	/**
	 * ####### METHOD NOT SUPPORTED ########## Iterator interface method
	 * implementation.
	 * 
	 * @see com.nds.core.util interface method implementation.
	 * 
	 * @see com.nds.core.util.ListIterator#add() For the ServerInfoList this
	 *      method is not supported
	 */
	public void add(Object obj) throws UnsupportedOperationException,
			IllegalStateException {
		throw new UnsupportedOperationException();
	}

	/**
	 * ####### METHOD NOT SUPPORTED ########## ListIterator
	 * 
	 * @see com.nds.core.util interface method implementation.
	 * 
	 * @see com.nds.core.util.ListIterator#set() For the ServerInfoList this
	 *      method is not supported
	 */
	public void set(Object obj) throws UnsupportedOperationException,
			IllegalStateException {
		throw new UnsupportedOperationException();
	}

	/* implementation of native ServerInfoList list methods. */
	 private static native int natCreateServerInfoListCache(
			ServerInfoFilter filter);

	 private static native int natGetServerInfoList(
			ServerInfoFilter filter, Object[] Obj, int startIndex, int numItems);

	 private static native int natDestoryServerInfoListCache(
			ServerInfoFilter filter);

}
//[FEATURE_IP_SUPPORT_END]//
