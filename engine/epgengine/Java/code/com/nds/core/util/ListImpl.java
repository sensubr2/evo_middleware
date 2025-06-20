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
 *  Task/Module Name    :  com.nds.core.epg.si.service							*
 *  File Name           :  ListImpl.java                 						*
 *  Author              :  Surendra Singh                                       *
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with various SI module	          	*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:   1.1  $$Author:   surendras  $$Date:   Apr 26 2006 18:35:40  $ 	*
 *                                                                             	*
 ****************************************************************************** */
package com.nds.core.util;

import java.util.NoSuchElementException;

public abstract class ListImpl implements List {

	public abstract Object get(int index) throws 
			IndexOutOfBoundsException;

	public abstract boolean contains(Object object);

	public abstract void destroy();

	public abstract boolean add(Object object);

	public abstract void add(int index, Object object);

	public abstract Object set(int index, Object object);

	public abstract Object remove(int index);

	public abstract boolean remove(Object object);

	public abstract boolean removeAll();

	public ListIterator listIterator() {
		return new ListIteratorimpl(0, size());
	}

	public ListIterator listIterator(int index) {
		return new ListIteratorimpl(index, size());
	}

	public abstract int size();

	public boolean isEmpty() {
		return size() == 0;
	}

	private class ListIteratorimpl implements ListIterator {

		private int size = 0;

		private int lastRet = 0;

		private int listIndex = 0;

		ListIteratorimpl(int index, int size) {
			this.listIndex = index;
			this.lastRet = index;
			this.size = size;
		}

		public boolean hasNext() {
			return (this.lastRet < this.size) ? true : false;
		}

		public Object next() {
			Object object = null;
			object = get(this.lastRet);
			this.listIndex = this.lastRet;
			this.lastRet++;
			return object;
		}

		public boolean hasPrevious() {
			return (this.listIndex > 0) ? true : false;
		}

		public Object previous() {
			Object object = null;
			object = get(this.listIndex - 1);
			this.lastRet = this.listIndex;
			this.listIndex--;
			return object;
		}

		public int nextIndex() {
			if (hasNext()) {
				return listIndex + 1;
			} else {
				throw new NoSuchElementException();
			}
		}

		public int previousIndex() {
			if (hasPrevious()) {
				return listIndex - 1;
			} else {
				throw new NoSuchElementException();
			}
		}

		public int getCurrentIndex() {
			return this.listIndex;
		}
	}
}
