//[FEATURE_IP_SUPPORT_START]//
/* ******************************************************************************
 *           Copyright (c) 2008       : NDS - News Digital Systems             	*
 *                                                                             	*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              	*
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       	*
 * without whose prior written permission its contents must not be published,  	*
 * adapted or reproduced in any form or disclosed or issued to any third party.	*
 ********************************************************************************
 *                                                                             	*
 *  Project Name        :  IP Package	                                        *  	
 *  Task/Module Name    :  com.nds.core.impl.ip									*
 *  File Name           :  ErrorInfoListImpl.java           					*
 *  Author              :  SHIV KEDIA                                       	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with Ip diagnostics error info		*
 *  					   for different error grup type						*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 ****************************************************************************** */

package com.nds.core.ip;

import java.util.NoSuchElementException;
import java.util.Vector;

/**
 * <p>
 * <code>ErrorInfoList</code> is the implementation class.
 * </p>
 * 
 * <p>
 * <code>ErrorInfoListImpl</code> will extends Vector and implements the
 * <code>ErrorInfoList</code> interface.
 * </p>
 */
class ErrorInfoListImpl extends Vector implements ErrorInfoList {

	/**
	 * Current indexing cursor
	 */
	private int listIndex = 0;

	/**
	 * Index of element returned by most recent call to next or previous. Reset
	 * to -1 if this element is deleted by a call to remove.
	 */
	private int lastRet = 0;

	/**
	 * protected constructor of the list ErrorInfoListimpl implementation.
	 * 
	 */
	protected ErrorInfoListImpl() {
		super(0, 5); 
		this.listIndex = 0;
		this.lastRet = 0;
	}

	/**
	 * Constructor of the ErrorInfo list implementation.
	 * 
	 */
	protected ErrorInfoListImpl(int errorGroupType) throws IPException {
		/* Create the Error info cache list. */
		int ret = natCreateDiagErrorInfoListCache(errorGroupType);

		if (ret > 0) {
			for (int i = 0; i < ret; i++) {
				try {
					this.addElement(new ErrorInfoImpl());
				} catch (Exception e1) {
					ret = -1;
					break;
				}
			}
			ret = natGetDiagErrorInfoList(this.getListObjectArray(),
					errorGroupType, 0, ret);
		}
		try {
			this.setCurrentIndex(0);
		} catch (IndexOutOfBoundsException e2) {
			ret = -1;
		}
		natDestoryDiagErrorInfoListCache(errorGroupType);

		if (ret <= -1) {
			throw new IPException(IPException.LIST_CREATION_FAILED);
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
		ErrorInfo obj = null;
		try {
			obj = (ErrorInfo) super.elementAt(this.lastRet);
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
		ErrorInfo obj = null;
		try {
			obj = (ErrorInfo) super.elementAt(this.listIndex - 1);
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
	 * Method implementation specific to ErrorInfoList class.
	 */
	public Object elementAt(int index) throws NoSuchElementException {
		ErrorInfo errorInfo = null;
		try {
			errorInfo = (ErrorInfo) (super.elementAt(index));
		} catch (ArrayIndexOutOfBoundsException e) {
			throw new NoSuchElementException();
		}
		return errorInfo;
	}

	/**
	 * Method implementation specific to ErrorInfoList class.
	 */
	public Object getCurrentElement() throws NoSuchElementException {
		ErrorInfo errorInfo = null;
		try {
			errorInfo = (ErrorInfo) (super.elementAt(this.listIndex));
		} catch (ArrayIndexOutOfBoundsException e) {
			throw new NoSuchElementException();
		}
		return errorInfo;
	}

	/**
	 * Method implementation specific to ErrorInfoList class.
	 */
	public int getCurrentIndex() {
		return this.listIndex;
	}

	/**
	 * Method implementation specific to ErrorInfoList class.
	 */
	public void setCurrentIndex(int index) throws IndexOutOfBoundsException {
		if (index < 0 || index >= this.size()) {
			throw new IndexOutOfBoundsException();
		}
		this.listIndex = index;
		this.lastRet = index;
	}

	/**
	 * Method implementation specific to ErrorInfoList class.
	 */
	public int size() {
		return super.size();
	}

	/**
	 * Method implementation specific to ErrorInfoList class.
	 */
	public boolean hasMoreElements() {
		return this.hasNext();
	}

	/**
	 * Method implementation specific to ErrorInfoList class.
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
	 * @see com.nds.core.util.Iterator#remove() For the ErrorInfoList this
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
	 * @see com.nds.core.util.ListIterator#add() For the ErrorInfoList this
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
	 * @see com.nds.core.util.ListIterator#set() For the ErrorInfoList this
	 *      method is not supported
	 */
	public void set(Object obj) throws UnsupportedOperationException,
			IllegalStateException {
		throw new UnsupportedOperationException();
	}

	/* implementation of native ErrorInfo list methods. */
	private static native int natCreateDiagErrorInfoListCache(int errorGroupType);

	private static native int natGetDiagErrorInfoList(Object obj[],
			int errorGroupType, int startIndex, int numItems);

	private static native int natDestoryDiagErrorInfoListCache(int errorGroupType);
}
//[FEATURE_IP_SUPPORT_END]//

