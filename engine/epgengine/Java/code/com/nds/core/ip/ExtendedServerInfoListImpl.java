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
 *  Project Name        :  VMEngine                                            	*
 *  Task/Module Name    :  com.nds.core.ip										*
 *  File Name           :  ExtendedServerInfoListImpl.java                     	*
 *  Author              :  Dipankar Dey                                       	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with server info from config doc	*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *                                                                             	*
 *                                                                             	*
 *                                                                             	*
 *                                                                             	*
 ****************************************************************************** */
package com.nds.core.ip;

import java.util.NoSuchElementException;
import java.util.Vector;

/**
 * @see com.nds.core.ip.ExtendedServerInfoList for more information
 */
class ExtendedServerInfoListImpl extends Vector implements
		ExtendedServerInfoList {
	/**
	 * Constant indicating ERROR status
	 */
	private static final int LIST_ERROR = -1;

	/**
	 * Current indexing cursor
	 */
	private int listIndex = 0;

	/**
	 * Index of element returned by most recent call to next or previous. Reset
	 * to -1 if this element is deleted by a call to remove.
	 */
	private int lastRet = 0;

	public ExtendedServerInfoListImpl() {
		super(0, 5);
		this.listIndex = 0;
		this.lastRet = 0;
	}

	public ExtendedServerInfoListImpl(int listType) throws IPException {
		int ret = natCreateExtendedServerInfoListCache(listType);

		if (ret > 0) {
			for (int i = 0; i < ret; i++) {
				try {
					this.addElement(new ExtendedServerInfoImpl());
				} catch (Exception e1) {
					ret = LIST_ERROR;
					break;
				}
			}
			ret = natGetExtendedServerInfoList(listType, super.elementData, 0,
					ret);
		}
		try {
			this.setCurrentIndex(0);
		} catch (IndexOutOfBoundsException e2) {
			ret = LIST_ERROR;
		}
		natDestoryExtendedServerInfoListCache(listType);

		if (LIST_ERROR == ret) {
			throw new IPException(0, "Unable to create List");
		}
	}

	public boolean hasPrevious() {
		boolean isPrevAvaliable = false;
		if (this.listIndex > 0) {
			isPrevAvaliable = true;
		}
		return isPrevAvaliable;
	}

	public Object previous() {
		ExtendedServerInfo obj = null;
		try {
			obj = (ExtendedServerInfo) super.elementAt(this.listIndex - 1);
		} catch (ArrayIndexOutOfBoundsException e) {
			throw new NoSuchElementException();
		}
		this.lastRet = this.listIndex;
		this.listIndex--;
		return obj;
	}

	public int nextIndex() {
		if (hasNext()) {
			return listIndex + 1;
		}
		throw new NoSuchElementException();
	}

	public int previousIndex() {
		if (hasPrevious()) {
			return listIndex - 1;
		}
		throw new NoSuchElementException();
	}

	public boolean hasNext() {
		boolean isNextAvaliable = false;
		if (this.lastRet < this.size()) {
			isNextAvaliable = true;
		}
		return isNextAvaliable;
	}

	public Object next() {
		ExtendedServerInfo obj = null;
		try {
			obj = (ExtendedServerInfo) super.elementAt(this.lastRet);
		} catch (ArrayIndexOutOfBoundsException e) {
			throw new NoSuchElementException();
		}
		this.listIndex = this.lastRet;
		this.lastRet++;
		return obj;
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
	 * @see com.nds.core.util.Iterator#remove() For the InetAddressList this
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
	 * @see com.nds.core.util.ListIterator#add() For the InetAddressList this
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
	 * @see com.nds.core.util.ListIterator#set() For the InetAddressList this
	 *      method is not supported
	 */
	public void set(Object obj) throws UnsupportedOperationException,
			IllegalStateException {
		throw new UnsupportedOperationException();
	}

	/**
	 * Method implementation specific to InetAdrressList class.
	 */
	public Object elementAt(int index) throws NoSuchElementException {
		ExtendedServerInfo obj = null;
		try {
			obj = (ExtendedServerInfo) (super.elementAt(index));
		} catch (ArrayIndexOutOfBoundsException e) {
			throw new NoSuchElementException();
		}
		return obj;
	}

	/**
	 * Method implementation specific to InetAdrressList class.
	 */
	public Object getCurrentElement() throws NoSuchElementException {
		ExtendedServerInfo obj = null;
		try {
			obj = (ExtendedServerInfo) (super.elementAt(this.listIndex));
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

	private static native int natCreateExtendedServerInfoListCache(int listType);

	private static native int natGetExtendedServerInfoList(int listType,
			Object obj[], int startIndex, int numItems);

	private static native int natDestoryExtendedServerInfoListCache(int listType);
}
//[FEATURE_IP_SUPPORT_END]//
