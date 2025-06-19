/* **************************************************************************
 *  Copyright (c) 2013  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine
 *  Task/Module Name    :  com.nds.epg.rcm
 *  File Name           :  ConflictItemListImpl.java
 *  Author              :  CHINNU SAMY
 *  Originated          :  Implementation class for conflict item list interface 
 *
 ******************************************************************************/
package com.nds.core.epg.rcm;

import com.nds.core.util.ListImpl;
import com.nds.core.util.OperationNotSupportedException;
import com.nds.epg.appbase.JNI;
import com.nds.epg.rcm.ConflictItemList;

public class ConflictItemListImpl extends ListImpl implements ConflictItemList {
	private ConflictItemImpl [] conflictListItems = null;
	private int size = 0;

	/* 
	 * Default Constructor
	 */
	ConflictItemListImpl() {
		/* Default constructor */
	}

	/* Method to get the cached conflict item list from native */
	/* In case of items retrieval (Legacy XTVSI cases for local target)SET index is 0 always from URCM */	
	void addConflictItemsInList(final int requestTag, final int setIndex, final int count) {

		this.conflictListItems = new ConflictItemImpl[count];
		for (int i = 0; i < count; i++) {
			this.conflictListItems[i] = new ConflictItemImpl();
		}
		this.size = count;
		/* Get the native cache data.AppEngine cache data is destroy after this native call in native itself */
		if (JNI.OK != natRetrieveConflictItemList(requestTag, setIndex))
		{
			this.conflictListItems = null;
			this.size = 0;
		}
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.core.util.ListImpl#get(int)
	 */
	public Object get(final int index) throws IndexOutOfBoundsException {
		if ((index < 0) || (index >= this.size)) {
			throw new IndexOutOfBoundsException("Invalid Index");
		}

		if (this.conflictListItems == null) {
			return null;
		} else {
			return conflictListItems[index];
		}
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.core.util.ListImpl#size()
	 */
	public int size() {
		return this.size;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.core.util.ListImpl#add(java.lang.Object)
	 */
	public boolean add(final Object object) {
		throw new OperationNotSupportedException(
				OperationNotSupportedException.OPERATION_NOT_SUPPORTED_ON_READ_ONLY_LIST);
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.core.util.ListImpl#add(int, java.lang.Object)
	 */
	public void add(final int index, final Object object) {
		throw new OperationNotSupportedException(
				OperationNotSupportedException.OPERATION_NOT_SUPPORTED_ON_READ_ONLY_LIST);
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.core.util.ListImpl#contains(java.lang.Object)
	 */
	public boolean contains(final Object object) {
		throw new OperationNotSupportedException(
				OperationNotSupportedException.OPERATION_NOT_SUPPORTED_ON_READ_ONLY_LIST);
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.core.util.ListImpl#destroy()
	 */
	public void destroy() {
		throw new OperationNotSupportedException(
				OperationNotSupportedException.OPERATION_NOT_SUPPORTED_ON_READ_ONLY_LIST);
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.core.util.ListImpl#remove(int)
	 */
	public Object remove(final int index) {
		throw new OperationNotSupportedException(
				OperationNotSupportedException.OPERATION_NOT_SUPPORTED_ON_READ_ONLY_LIST);
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.core.util.ListImpl#remove(java.lang.Object)
	 */
	public boolean remove(final Object object) {
		throw new OperationNotSupportedException(
				OperationNotSupportedException.OPERATION_NOT_SUPPORTED_ON_READ_ONLY_LIST);
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.core.util.ListImpl#removeAll()
	 */
	public boolean removeAll() {
		throw new OperationNotSupportedException(
				OperationNotSupportedException.OPERATION_NOT_SUPPORTED_ON_READ_ONLY_LIST);
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.core.util.ListImpl#set(int, java.lang.Object)
	 */
	public Object set(final int index, final Object object) {
		throw new OperationNotSupportedException(
				OperationNotSupportedException.OPERATION_NOT_SUPPORTED_ON_READ_ONLY_LIST);
	}

	public native int natRetrieveConflictItemList(int userTag,
			int setIndex);
}
