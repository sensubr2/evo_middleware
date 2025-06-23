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
 *  Project Name        :  NDS Core EPG Engine                                            	*
 *  Task/Module Name    :  com.nds.core.si.event									*
 *  File Name           :  iEventListImpl.java          							*
 *  Author              :                                        	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with various SI module	          	*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:   1.5  $$Author:   ramarajb  $$Date:   Apr 27 2006 12:47:42  $ 	*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.core.si.event.internal;

//[FEATURE_IXTV_START]//
import java.util.Vector;
import com.nds.core.si.event.IEventList;
import com.nds.core.si.event.IEventLocator;
import com.nds.core.si.event.IEventNotFoundException;
import com.nds.core.util.InvalidLocatorException;
/**
 * <p>
 * <code>iEventListImpl</code> is the implementation class.
 * </p>
 *
 * <p>
 * <code>iEventListImpl</code> will implements the <code>iEventList</code>
 * interface.
 * </p>
 */
public class IEventListImpl extends Vector implements IEventList {


	/**
	 * Current indexing cursor
	 */
	private int listIndex = -1;




	/**
	 * Index of element returned by most recent call to next or previous. Reset
	 * to -1 if this element is deleted by a call to remove.
	 */
	private int lastRet = 0;


	/**
	 * @see iEventList <code>iEventList</code> for more information.
	 */
	public int findEvent(IEventLocator evtLoc) throws InvalidLocatorException,
				IEventNotFoundException {
			int i = 0;
			final int sz = super.size();
			boolean found = false;
			IEventLocator indexedEvtloc = null;

			try {
				while (i < sz) {
				indexedEvtloc = (IEventLocator) (super.elementAt(i));
				found = indexedEvtloc.equal(evtLoc);
					if (found == true) {
						break;
					}
					i++;
				}
			} catch (IndexOutOfBoundsException e) {
				throw new IEventNotFoundException(0, "Service not found exception");
			}

			if (found == false) {
				throw new IEventNotFoundException(0, "Event not found exception");
			}
			return i;
		}



	/**
	 * @see iEventList <code>iEventList</code> for more information.
	 */

	public IEventLocator getEventLocatorAt(int index)
			throws IndexOutOfBoundsException {
		return ((IEventLocator) (super.elementAt(index)));
	}


	// implementation of interface methods.
	public int getCurrentIndex() {
		return this.listIndex;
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
	public int previousIndex() {
		if (hasPrevious()) {
			return listIndex - 1;
		} else {
		return -1;
		}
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
	public int nextIndex(){
		if (hasNext()) {
			return listIndex + 1;
		} else {
			return -1;
		}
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
	public Object previous() {
		Object obj = null;
		try {
			obj = super.elementAt(this.listIndex - 1);
			this.lastRet = this.listIndex;
			this.listIndex--;
		} catch (ArrayIndexOutOfBoundsException e) {

				obj = null;
		}
		return obj;
	}
// implementation of interface methods.
	public boolean hasNext() {
		boolean isNextAvaliable = false;
		if (this.lastRet < this.size()) {
			isNextAvaliable = true;
		}
		return isNextAvaliable;
	}


// implementation of interface methods.
	public Object next(){
		Object obj = null;
		try {
			obj = super.elementAt(this.lastRet);
			this.listIndex = this.lastRet;
			this.lastRet++;

		} catch (ArrayIndexOutOfBoundsException e) {
			obj = null;
		}
		return obj;
	}


	public void add(Object obj) throws UnsupportedOperationException,
			IllegalStateException {
		super.addElement(obj);
	}


	protected Object[] getListObjectArray() {
		return super.elementData;
	}



	public void setCurrentIndex(int index) throws IndexOutOfBoundsException {
	if (index < 0 || index >= this.size()) {
		throw new IndexOutOfBoundsException();
	}
		this.listIndex = index;
		this.lastRet = index;
	}

}
//[FEATURE_IXTV_END]//
