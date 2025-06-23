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
 *  Task/Module Name    :  com.nds.core.epg.appbase								*
 *  File Name           :  ListIteratorImpl.java                              	*
 *  Author              :  Ramaraj Bijur                                       	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with epg time utiliy function   	*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:   1.3  $$Author:   surendras  $$Date:   Jan 12 2007 10:50:14  $ 	*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.core.epg.appbase;

import java.util.NoSuchElementException;
import java.util.Vector;

import com.nds.epg.appbase.ListIterator;

/**
 * <p>
 * <code>ListIteratorImpl</code> is the implementation class.
 * </p>
 * 
 * <p>
 * <code>ListIteratorImpl</code> will implements the <code>ListIterator</code>
 * interface.
 * </p>
 */
/*
 * NOTE : we have the vector class depednecy in 1. ListIteratorImpl 2. elementAt
 * 3. size.
 */
public class ListIteratorImpl extends Vector implements ListIterator {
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
	 * protected constructor of the list iterator implementation.
	 * 
	 */
	protected ListIteratorImpl() {
		super(0, 5); // Temporary FIX
		this.listIndex = 0;
		this.lastRet = 0;
	}

	protected Object[] getListObjectArray() {
		return super.elementData;
	}

	// Iterator interface method implementation.
	// implementation of interface methods.
	public boolean hasNext() {
		boolean isNextAvaliable = false;
		if (this.lastRet < this.size()) {
			isNextAvaliable = true;
		}
		return isNextAvaliable;
	}

	// implementation of interface methods.
	public Object next() throws NoSuchElementException {
		Object obj = null;
		try {
			obj = super.elementAt(this.lastRet);
		} catch (ArrayIndexOutOfBoundsException e) {
			throw new NoSuchElementException();
		}
		this.listIndex = this.lastRet;
		this.lastRet++;
		return obj;
	}

	public void add(final Object obj) throws UnsupportedOperationException,
			IllegalStateException {
		super.addElement(obj);
	}

	// implementation of interface methods.
	public void remove() throws UnsupportedOperationException,
			IllegalStateException {
		throw new UnsupportedOperationException();
	}

	// List interface method implementation.
	// implementation of interface methods.
	public boolean hasMoreElements() {
		return this.hasNext();
	}

	// implementation of interface methods.
	public boolean hasPrevious() {
		boolean isPrevAvaliable = false;
		if (this.listIndex > 0) {
			isPrevAvaliable = true;
		}
		return isPrevAvaliable;
	}

	// implementation of interface methods.
	public Object previous() throws NoSuchElementException {
		Object obj = null;
		try {
			obj = super.elementAt(this.listIndex - 1);
		} catch (ArrayIndexOutOfBoundsException e) {
			throw new NoSuchElementException();
		}
		this.lastRet = this.listIndex;
		this.listIndex--;
		return obj;
	}

	// implementation of interface methods.
	public Object elementAt(final int index) throws NoSuchElementException {
		Object obj = null;
		try {
			obj = super.elementAt(index);
		} catch (ArrayIndexOutOfBoundsException e) {
			throw new NoSuchElementException();
		}
		return obj;
	}

	// implementation of interface methods.
	public Object getCurrentElement() throws NoSuchElementException {
		Object obj = null;
		try {
			obj = super.elementAt(this.listIndex);
		} catch (ArrayIndexOutOfBoundsException e) {
			throw new NoSuchElementException();
		}
		return obj;
	}

	// implementation of interface methods.
	public int getCurrentIndex() {
		return this.listIndex;
	}

	// implementation of interface methods.
	public void setCurrentIndex(final int index) throws IndexOutOfBoundsException {
		if (index < 0 || index >= this.size()) {
			throw new IndexOutOfBoundsException();
		}
		this.listIndex = index;
		this.lastRet = index;
	}

	// implementation of interface methods.
	public int size() {
		return super.size();
	}

	// implementation of interface methods.
	public boolean isEmpty() {
		boolean isEmpty = false;
		if (this.size() == 0) {
			isEmpty = true;
		}
		return isEmpty;
	}

}
